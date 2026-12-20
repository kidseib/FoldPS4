#include "lj.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

/* Same Orbis clock-id note as in probe.c: OpenOrbis musl exposes Linux clock
   ids, Orbis clock_gettime expects ORBIS_CLOCK_MONOTONIC == 4. */
#ifdef FOLD_PS4
#define FOLD_CLOCK_MONOTONIC 4
#else
#define FOLD_CLOCK_MONOTONIC CLOCK_MONOTONIC
#endif

#define LJ_ATOMS 13
#define LJ_STEPS 20000u
#define LJ_DT 0.00005
#define LJ_EDGE 1.13
#define LJ_R_EQ 1.122462048309373 /* 2^(1/6) */
#define LJ_PHI 1.618033988749895

static double absd(double x) { return x < 0 ? -x : x; }

static int finite_d(double x) { return x == x && x - x == 0.0; }

void fold_lj_energy_forces(const double *pos, int n, double *energy, double *forces) {
    double e = 0.0;
    if (forces) memset(forces, 0, sizeof(double) * 3 * (size_t)n);
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            double dx = pos[3 * i] - pos[3 * j];
            double dy = pos[3 * i + 1] - pos[3 * j + 1];
            double dz = pos[3 * i + 2] - pos[3 * j + 2];
            double r2 = dx * dx + dy * dy + dz * dz;
            double inv2 = 1.0 / r2;
            double inv6 = inv2 * inv2 * inv2;
            double inv12 = inv6 * inv6;
            e += 4.0 * (inv12 - inv6);
            if (forces) {
                double f = 24.0 * (2.0 * inv12 - inv6) * inv2;
                forces[3 * i] += f * dx;
                forces[3 * i + 1] += f * dy;
                forces[3 * i + 2] += f * dz;
                forces[3 * j] -= f * dx;
                forces[3 * j + 1] -= f * dy;
                forces[3 * j + 2] -= f * dz;
            }
        }
    }
    if (energy) *energy = e;
}

double fold_lj_energy(const double *pos, int n) {
    double e = 0.0;
    fold_lj_energy_forces(pos, n, &e, NULL);
    return e;
}

void fold_lj_icosahedron(double *pos, double edge) {
    static const double unit[12][3] = {
        {0, 1, LJ_PHI}, {0, -1, LJ_PHI}, {0, 1, -LJ_PHI}, {0, -1, -LJ_PHI},
        {1, LJ_PHI, 0}, {-1, LJ_PHI, 0}, {1, -LJ_PHI, 0}, {-1, -LJ_PHI, 0},
        {LJ_PHI, 0, 1}, {-LJ_PHI, 0, 1}, {LJ_PHI, 0, -1}, {-LJ_PHI, 0, -1}};
    double scale = edge * 0.5;
    pos[0] = pos[1] = pos[2] = 0.0;
    for (int k = 0; k < 12; k++) {
        pos[3 * (k + 1)] = unit[k][0] * scale;
        pos[3 * (k + 1) + 1] = unit[k][1] * scale;
        pos[3 * (k + 1) + 2] = unit[k][2] * scale;
    }
}

/* Acceleration for NVE integration using the same pair kernel. */
static void accelerations(const double *pos, int n, double *acc) {
    fold_lj_energy_forces(pos, n, NULL, acc); /* mass = 1: a = F */
}

void fold_lj_selfcheck(FoldLjResult *r) {
    memset(r, 0, sizeof(*r));
    r->atoms = LJ_ATOMS;
    r->steps = LJ_STEPS;
    r->dt = LJ_DT;

    /* 1. Dimer analytic checks. */
    double dimer[6] = {0, 0, 0, LJ_R_EQ, 0, 0};
    double e = 0.0, f[6];
    fold_lj_energy_forces(dimer, 2, &e, f);
    r->dimer_energy_error = absd(e - (-1.0));
    double fmag = 0.0;
    for (int k = 0; k < 3; k++) fmag += f[3 + k] * f[3 + k];
    fmag = __builtin_sqrt(fmag);
    r->dimer_force_error = absd(fmag);

    dimer[3] = 1.0;
    fold_lj_energy_forces(dimer, 2, &e, f);
    fmag = __builtin_sqrt(f[3] * f[3] + f[4] * f[4] + f[5] * f[5]);
    double dimer_force_at_one_error = absd(fmag - 24.0) + absd(e - 0.0);
    if (dimer_force_at_one_error > r->dimer_force_error)
        r->dimer_force_error = dimer_force_at_one_error;

    /* 2. Cluster setup and analytic vs central-difference force check. */
    double pos[3 * LJ_ATOMS], forces[3 * LJ_ATOMS];
    fold_lj_icosahedron(pos, LJ_EDGE);
    fold_lj_energy_forces(pos, LJ_ATOMS, &r->initial_energy, forces);
    double net = 0.0;
    for (int k = 0; k < 3; k++) {
        double s = 0.0;
        for (int i = 0; i < LJ_ATOMS; i++) s += forces[3 * i + k];
        net += s * s;
    }
    r->net_force = __builtin_sqrt(net);

    const double h = 1e-6;
    double maxrel = 0.0;
    for (int i = 0; i < LJ_ATOMS; i++) {
        for (int k = 0; k < 3; k++) {
            double save = pos[3 * i + k];
            pos[3 * i + k] = save + h;
            double ep = fold_lj_energy(pos, LJ_ATOMS);
            pos[3 * i + k] = save - h;
            double em = fold_lj_energy(pos, LJ_ATOMS);
            pos[3 * i + k] = save;
            double fd = -(ep - em) / (2.0 * h);
            double denom = absd(forces[3 * i + k]);
            if (denom < 1.0) denom = 1.0;
            double rel = absd(fd - forces[3 * i + k]) / denom;
            if (!(rel >= 0.0 && rel < 1e300)) rel = 1e300; /* non-finite guard */
            if (rel > maxrel) maxrel = rel;
        }
    }
    r->fd_force_max_rel = maxrel;

    /* 3. Bounded NVE velocity-Verlet integration, zero initial velocities. */
    double vel[3 * LJ_ATOMS], acc[3 * LJ_ATOMS];
    memset(vel, 0, sizeof(vel));
    accelerations(pos, LJ_ATOMS, acc);
    double maxdrift = 0.0;
    double total = r->initial_energy;
    int finite = 1;
    struct timespec t0 = {0}, t1 = {0};
    int clock_ok = clock_gettime(FOLD_CLOCK_MONOTONIC, &t0) == 0;
    unsigned executed = 0;
    for (unsigned step = 0; step < LJ_STEPS; step++) {
        double half = 0.5 * LJ_DT;
        for (int d = 0; d < 3 * LJ_ATOMS; d++) {
            vel[d] += half * acc[d];
            pos[d] += LJ_DT * vel[d];
        }
        fold_lj_energy_forces(pos, LJ_ATOMS, &e, acc);
        double maxv = 0.0;
        double kinetic = 0.0;
        for (int d = 0; d < 3 * LJ_ATOMS; d++) {
            vel[d] += half * acc[d];
            double av = absd(vel[d]);
            if (av > maxv) maxv = av;
            kinetic += 0.5 * vel[d] * vel[d];
        }
        executed = step + 1;
        total = e + kinetic; /* conserved total energy (mass = 1) */
        if (!finite_d(total) || !finite_d(maxv) || maxv > 1e6) {
            finite = 0;
            break;
        }
        double drift = absd(total - r->initial_energy) / absd(r->initial_energy);
        if (drift > maxdrift) maxdrift = drift;
    }
    if (clock_gettime(FOLD_CLOCK_MONOTONIC, &t1) == 0 && clock_ok)
        r->seconds = (double)(t1.tv_sec - t0.tv_sec) +
                     (double)(t1.tv_nsec - t0.tv_nsec) * 1e-9;
    r->final_energy = total;
    r->max_rel_drift = maxdrift;
    r->steps = executed;

    r->passed = finite && executed == LJ_STEPS &&
                r->dimer_energy_error < 1e-12 &&
                r->dimer_force_error < 1e-12 &&
                r->fd_force_max_rel < 1e-4 &&
                r->net_force < 1e-9 &&
                r->max_rel_drift >= 0.0 && r->max_rel_drift < 1e-4;
}

int fold_lj_report(const FoldLjResult *r, char *buf, size_t size) {
    return snprintf(buf, size,
        "FoldPS4 offline physics kernel check - Lennard-Jones 12-6 (reduced units)\n"
        "Not a Folding@home core, work unit, or scientific submission.\n"
        "Dimer equilibrium energy error: %.9g\n"
        "Dimer force error: %.9g\n"
        "Finite-difference force max rel error: %.9g\n"
        "Net force magnitude: %.9g\n"
        "Atoms: %d | Steps: %u | dt: %.5f\n"
        "Initial energy: %.12g\n"
        "Final energy: %.12g\n"
        "Max relative energy drift: %.9g\n"
        "Elapsed: %.3f s\n"
        "Result: %s\n"
        "No network, work units, or scientific submissions.\n",
        r->dimer_energy_error, r->dimer_force_error, r->fd_force_max_rel,
        r->net_force, r->atoms, r->steps, r->dt, r->initial_energy,
        r->final_energy, r->max_rel_drift, r->seconds,
        r->passed ? "PASS" : "FAIL");
}
