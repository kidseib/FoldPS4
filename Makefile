CC_HOST ?= cc
PS4_CC ?= clang
PS4_LD ?= ld.lld
SDK := $(OO_PS4_TOOLCHAIN)
BIN := $(SDK)/bin/linux
TITLE := FoldPS4 Diagnostic
TITLE_ID := FOLD00001
CONTENT_ID := IV0000-FOLD00001_00-FOLDPS4ALPHA0001
VERSION := 01.00
# Full base app metadata; project release number is independent of SFO version.
SAMPLE_MODULES := sce_module/libc.prx sce_module/libSceFios2.prx
# Baseline x86-64 ISA lets the probe check OS AVX support before future optional dispatch.
CPU_FLAGS := -march=x86-64 -mtune=btver2
PYTHON ?= python3
QEMU ?= qemu-x86_64
CFLAGS_PS4 := -DFOLD_CONSERVATIVE -DFOLD_PS4=1 $(CPU_FLAGS) --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -ffp-contract=off -fno-fast-math -isysroot $(SDK) -isystem $(SDK)/include
.PHONY: host test test-conservative test-qemu test-tools test-ui test-log test-lj ps4 shad-stage shad-smoke-stage shad-physics-stage clean
host: build/probe
build/probe: src/host.c src/probe.c src/probe.h Makefile
	mkdir -p build
	$(CC_HOST) $(CPU_FLAGS) -std=gnu11 -O2 -ffp-contract=off -Wall -Wextra -Werror src/host.c src/probe.c -o $@
test: host
	./build/probe
test-conservative:
	mkdir -p build
	$(CC_HOST) $(CPU_FLAGS) -DFOLD_CONSERVATIVE -std=gnu11 -O2 -ffp-contract=off -Wall -Wextra -Werror src/host.c src/probe.c -o build/probe-conservative
	./build/probe-conservative > build/probe-conservative.txt
	cat build/probe-conservative.txt
	grep -q 'CPU flags / AVX OS support: deferred' build/probe-conservative.txt
	grep -q 'Velocity-Verlet local test: PASS' build/probe-conservative.txt
	$(PYTHON) -c "import runpy; runpy.run_path('tools/test-shadps4.py')['validate_report'](open('build/probe-conservative.txt').read())"
test-ui:
	mkdir -p build
	$(CC_HOST) -std=c11 -Wall -Wextra -Werror tests/recovery_ui_test.c -o build/recovery-ui-test
	./build/recovery-ui-test
build/log-host: src/ps4log.c src/ps4log.h tests/host_log.c Makefile
	mkdir -p build
	$(CC_HOST) $(CPU_FLAGS) -std=gnu11 -O2 -Wall -Wextra -Werror -Isrc src/ps4log.c tests/host_log.c -o $@
test-log: build/log-host
	mkdir -p build/log-test
	rm -rf build/log-test/* build/log-test/.[!.]* 2>/dev/null || true
	./build/log-host build/log-test
test-tools:
	$(PYTHON) -m unittest discover -s tests -p 'test_*.py'
build/lj-host: src/host_lj.c src/lj.c src/lj.h Makefile
	mkdir -p build
	$(CC_HOST) $(CPU_FLAGS) -std=gnu11 -O2 -ffp-contract=off -Wall -Wextra -Werror src/host_lj.c src/lj.c -o $@ -lm
test-lj: build/lj-host
	./build/lj-host > build/lj-host.txt
	$(PYTHON) tools/test-lj.py --report build/lj-host.txt
build/probe-qemu: src/host.c src/probe.c src/probe.h Makefile
	mkdir -p build
	$(CC_HOST) $(CPU_FLAGS) -static -std=gnu11 -O2 -ffp-contract=off -Wall -Wextra -Werror src/host.c src/probe.c -o $@
test-qemu: build/probe-qemu test-tools
	$(PYTHON) tools/test-qemu.py --qemu "$(QEMU)" --binary build/probe-qemu
ps4: $(CONTENT_ID).pkg
build/probe.o: src/probe.c src/probe.h Makefile
	mkdir -p build
	$(PS4_CC) $(CFLAGS_PS4) -c $< -o $@
build/ps4log.o: src/ps4log.c src/ps4log.h Makefile
	mkdir -p build
	$(PS4_CC) $(CFLAGS_PS4) -c $< -o $@
build/ps4.o: src/ps4.c src/probe.h src/ps4log.h src/recovery_ui.h Makefile
	mkdir -p build
	$(PS4_CC) $(CFLAGS_PS4) -c $< -o $@
build/fold.elf: build/probe.o build/ps4.o build/ps4log.o
	$(PS4_LD) -m elf_x86_64 -pie --script $(SDK)/link.x --eh-frame-hdr -L$(SDK)/lib $^ -lc -lkernel -lSceVideoOut -lScePad -lSceUserService -lSceSysmodule -lSceSystemService $(SDK)/lib/crt1.o -o $@
eboot.bin build/fold.oelf &: build/fold.elf
	$(BIN)/create-fself -in=$< -out=build/fold.oelf --eboot eboot.bin --paid 0x3800000000000011
# Developer-only emulator stage, not a new PKG.
shad-stage: build/fold.oelf sce_sys/param.sfo sce_sys/icon0.png
	mkdir -p build/shad/FOLD00001/sce_sys
	cp build/fold.oelf build/shad/FOLD00001/eboot.bin
	cp sce_sys/param.sfo sce_sys/icon0.png build/shad/FOLD00001/sce_sys/
build/shad_smoke.o: src/shad_smoke.c src/probe.h Makefile
	mkdir -p build
	$(PS4_CC) $(CFLAGS_PS4) -c $< -o $@
build/smoke.elf: build/probe.o build/shad_smoke.o
	$(PS4_LD) -m elf_x86_64 -pie --script $(SDK)/link.x --eh-frame-hdr -L$(SDK)/lib $^ -lc -lkernel $(SDK)/lib/crt1.o -o $@
build/smoke.oelf: build/smoke.elf
	mkdir -p build/shad-smoke/FOLD00001
	$(BIN)/create-fself -in=$< -out=$@ --eboot build/shad-smoke/FOLD00001/smoke.self --paid 0x3800000000000011
shad-smoke-stage: build/smoke.oelf sce_sys/param.sfo sce_sys/icon0.png
	mkdir -p build/shad-smoke/FOLD00001/sce_sys
	cp build/smoke.oelf build/shad-smoke/FOLD00001/eboot.bin
	cp sce_sys/param.sfo sce_sys/icon0.png build/shad-smoke/FOLD00001/sce_sys/
build/lj.o: src/lj.c src/lj.h Makefile
	mkdir -p build
	$(PS4_CC) $(CFLAGS_PS4) -c $< -o $@
build/shad_physics.o: src/shad_physics.c src/lj.h Makefile
	mkdir -p build
	$(PS4_CC) $(CFLAGS_PS4) -c $< -o $@
build/physics.elf: build/lj.o build/shad_physics.o
	$(PS4_LD) -m elf_x86_64 -pie --script $(SDK)/link.x --eh-frame-hdr -L$(SDK)/lib $^ -lc -lkernel $(SDK)/lib/crt1.o -o $@
build/physics.oelf: build/physics.elf
	mkdir -p build/shad-physics/FOLD00001
	$(BIN)/create-fself -in=$< -out=$@ --eboot build/shad-physics/FOLD00001/physics.self --paid 0x3800000000000011
shad-physics-stage: build/physics.oelf sce_sys/param.sfo sce_sys/icon0.png
	mkdir -p build/shad-physics/FOLD00001/sce_sys
	cp build/physics.oelf build/shad-physics/FOLD00001/eboot.bin
	cp sce_sys/param.sfo sce_sys/icon0.png build/shad-physics/FOLD00001/sce_sys/
sce_sys/about/right.sprx:
	mkdir -p sce_sys/about
	cp $(SDK)/samples/dialogs/sce_sys/about/right.sprx $@
sce_sys/param.sfo: Makefile
	$(BIN)/PkgTool.Core sfo_new $@
	$(BIN)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(BIN)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(BIN)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(BIN)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value gd
	$(BIN)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(BIN)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(BIN)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(BIN)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(BIN)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(BIN)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'
sce_module/%.prx: Makefile
	mkdir -p sce_module
	cp $(SDK)/samples/dialogs/sce_module/$*.prx $@
pkg.gp4: eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png $(SAMPLE_MODULES)
	$(BIN)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"
$(CONTENT_ID).pkg: pkg.gp4
	$(BIN)/PkgTool.Core pkg_build $< .
clean:
	rm -rf build eboot.bin pkg.gp4 sce_sys/param.sfo sce_sys/about/right.sprx $(SAMPLE_MODULES) $(CONTENT_ID).pkg
