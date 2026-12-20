#ifndef FOLD_LJ_H
#define FOLD_LJ_H
#include <stddef.h>

/* Offline Lennard-Jones 12-6 cluster kernel in reduced units (sigma=1,
   epsilon=1, mass=1).  This is real classical molecular-dynamics math used
   to validate CPU numerics on PS4/emulator targets.  It is NOT a
   Folding@home core, protocol implementation or work-unit runner. */
typedef struct {
    int atoms;
    unsigned steps;
    double dt;
    double dimer_energy_error;
    double dimer_force_error;
    double fd_force_max_rel;
    double net_force;
    double initial_energy;
    double final_energy;
    double max_rel_drift;
    double restart_position_error;
    double restart_energy_error;
    double seconds;
    int passed;
} FoldLjResult;

double fold_lj_energy(const double *pos, int n);
void fold_lj_energy_forces(const double *pos, int n, double *energy, double *forces);
void fold_lj_icosahedron(double *pos, double edge);
void fold_lj_selfcheck(FoldLjResult *r);
int fold_lj_report(const FoldLjResult *r, char *buf, size_t size);
#endif
