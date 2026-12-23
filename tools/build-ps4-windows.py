#!/usr/bin/env python3
"""Build the FoldPS4 native stages on Windows with LLVM + OpenOrbis v0.5.4.

This is the Windows port of the Makefile PS4 targets. It uses the official
LLVM clang/ld.lld and the OpenOrbis release archive (which ships Windows
tools in bin/windows). Generated files stay under build/ and are not tracked.

Required environment:
  OO_PS4_TOOLCHAIN  OpenOrbis PS4Toolchain root (or pass --sdk)
  --llvm-bin / LLVM_BIN  directory that contains clang and ld.lld
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys

CPU_FLAGS = ["-march=x86-64", "-mtune=btver2"]
TITLE = "FoldPS4 Diagnostic"
TITLE_ID = "FOLD00001"
CONTENT_ID = "IV0000-FOLD00001_00-FOLDPS4ALPHA0001"
VERSION = "01.00"
# Full base app metadata; project release number is independent of SFO version.
SAMPLE_MODULES = ("sce_module/libc.prx", "sce_module/libSceFios2.prx")
PAID = "0x3800000000000011"


def run(cmd, env=None, cwd=None):
    print("+", " ".join(str(c) for c in cmd), flush=True)
    result = subprocess.run([str(c) for c in cmd], env=env, cwd=cwd)
    if result.returncode != 0:
        raise SystemExit(f"command failed with exit code {result.returncode}")


def tool_path(directory, name):
    for candidate in (directory / (name + ".exe"), directory / name):
        if candidate.is_file():
            return candidate
    raise SystemExit(f"missing tool {name} in {directory}")


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--sdk", default=os.environ.get("OO_PS4_TOOLCHAIN", ""))
    parser.add_argument("--llvm-bin", default=os.environ.get("LLVM_BIN", ""))
    parser.add_argument("--pkg", action="store_true",
                        help="also build the installable diagnostic PKG")
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[1]
    sdk = Path(args.sdk).resolve() if args.sdk else None
    if not sdk or not (sdk / "link.x").is_file() or not (sdk / "lib/crt1.o").is_file():
        parser.error("set OO_PS4_TOOLCHAIN or --sdk to the OpenOrbis toolchain root")
    llvm_bin = Path(args.llvm_bin).resolve() if args.llvm_bin else None
    if not llvm_bin or not llvm_bin.is_dir():
        parser.error("set LLVM_BIN or --llvm-bin to the directory with clang and ld.lld")
    clang = tool_path(llvm_bin, "clang")
    lld = tool_path(llvm_bin, "ld.lld")
    tools = sdk / "bin" / ("windows" if os.name == "nt" else "linux")
    create_fself = tool_path(tools, "create-fself")

    build = root / "build"
    build.mkdir(exist_ok=True)
    env = os.environ.copy()
    env["OO_PS4_TOOLCHAIN"] = str(sdk)
    env["DOTNET_ROLL_FORWARD"] = "Major"
    env["DOTNET_SYSTEM_GLOBALIZATION_INVARIANT"] = "1"
    env["DOTNET_CLI_TELEMETRY_OPTOUT"] = "1"

    def pkgtool(*tool_args):
        # The Windows release ships PkgTool.Core targeting .NET Core 3.0;
        # roll forward to the installed .NET runtime instead of changing it.
        if tools.name == "windows":
            run(["dotnet", tools / "PkgTool.Core.dll", *tool_args], env=env, cwd=root)
        else:
            run([tools / "PkgTool.Core", *tool_args], env=env, cwd=root)

    cflags = CPU_FLAGS + ["-DFOLD_CONSERVATIVE", "--target=x86_64-pc-freebsd12-elf", "-fPIC",
                          "-funwind-tables", "-O2", "-ffp-contract=off",
                          "-fno-fast-math", "-DFOLD_PS4=1",
                          "-isysroot", str(sdk), "-isystem", str(sdk / "include")]
    sources = {"probe": root / "src/probe.c", "ps4": root / "src/ps4.c",
               "ps4log": root / "src/ps4log.c",
               "shad_smoke": root / "src/shad_smoke.c"}
    if (root / "src/lj.c").is_file():
        sources["lj"] = root / "src/lj.c"
    if (root / "src/shad_physics.c").is_file():
        sources["shad_physics"] = root / "src/shad_physics.c"
    for name, source in sources.items():
        run([clang, *cflags, "-c", source, "-o", build / f"{name}.o"], env=env)

    link_common = [lld, "-m", "elf_x86_64", "-pie", "--script", sdk / "link.x",
                   "--eh-frame-hdr", f"-L{sdk / 'lib'}"]

    def link(output, objects, libs):
        run([*link_common, *[build / f"{name}.o" for name in objects], *libs,
             sdk / "lib/crt1.o", "-o", build / output], env=env)

    link("fold.elf", ["probe", "ps4", "ps4log"],
         ["-lc", "-lkernel", "-lSceVideoOut", "-lScePad", "-lSceUserService",
          "-lSceSysmodule", "-lSceSystemService"])
    link("smoke.elf", ["probe", "shad_smoke"], ["-lc", "-lkernel"])
    if "lj" in sources and "shad_physics" in sources:
        link("physics.elf", ["lj", "shad_physics"], ["-lc", "-lkernel"])

    def fself(elf, oelf, self_path):
        run([create_fself, f"-in={build / elf}", f"-out={build / oelf}",
             f"--eboot={self_path}", f"--paid={PAID}"], env=env, cwd=root)

    fself("fold.elf", "fold.oelf", build / "fold.self")
    fself("smoke.elf", "smoke.oelf", build / "smoke.self")
    if (build / "physics.elf").is_file():
        fself("physics.elf", "physics.oelf", build / "physics.self")

    # SFO (generated, git-ignored).
    sfo = root / "sce_sys/param.sfo"
    sfo.unlink(missing_ok=True)
    pkgtool("sfo_new", "sce_sys/param.sfo")
    entries = [
        ("APP_TYPE", "Integer", 4, "1"), ("APP_VER", "Utf8", 8, VERSION),
        ("ATTRIBUTE", "Integer", 4, "0"), ("CATEGORY", "Utf8", 4, "gd"),
        ("CONTENT_ID", "Utf8", 48, CONTENT_ID),
        ("DOWNLOAD_DATA_SIZE", "Integer", 4, "0"), ("SYSTEM_VER", "Integer", 4, "0"),
        ("TITLE", "Utf8", 128, TITLE), ("TITLE_ID", "Utf8", 12, TITLE_ID),
        ("VERSION", "Utf8", 8, VERSION),
    ]
    for key, kind, size, value in entries:
        pkgtool("sfo_setentry", "sce_sys/param.sfo", key, "--type", kind,
                "--maxsize", str(size), "--value", value)

    stages = [("shad", "fold.oelf"), ("shad-smoke", "smoke.oelf")]
    if (build / "physics.oelf").is_file():
        stages.append(("shad-physics", "physics.oelf"))
    for stage_name, oelf in stages:
        stage = build / stage_name / TITLE_ID
        (stage / "sce_sys").mkdir(parents=True, exist_ok=True)
        shutil.copyfile(build / oelf, stage / "eboot.bin")
        for child in ("param.sfo", "icon0.png"):
            shutil.copyfile(root / "sce_sys" / child, stage / "sce_sys" / child)
        print(f"staged {stage}")

    if args.pkg:
        right = root / "sce_sys/about/right.sprx"
        right.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(sdk / "samples/dialogs/sce_sys/about/right.sprx", right)
        for module in SAMPLE_MODULES:
            target = root / module
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(sdk / "samples/dialogs" / module, target)
        shutil.copyfile(build / "fold.self", root / "eboot.bin")
        create_gp4 = tool_path(tools, "create-gp4")
        files = " ".join(["eboot.bin", "sce_sys/about/right.sprx",
                          "sce_sys/param.sfo", "sce_sys/icon0.png",
                          *SAMPLE_MODULES])
        run([create_gp4, "-out", "pkg.gp4", f"--content-id={CONTENT_ID}",
             "--files", files], env=env, cwd=root)
        pkgtool("pkg_build", "pkg.gp4", ".")
        print(f"built {root / (CONTENT_ID + '.pkg')}")
    print("Windows PS4 stage build OK")


if __name__ == "__main__":
    sys.exit(main())
