CC_HOST ?= cc
PS4_CC ?= clang
PS4_LD ?= ld.lld
SDK := $(OO_PS4_TOOLCHAIN)
BIN := $(SDK)/bin/linux
TITLE := FoldPS4 Diagnostic
TITLE_ID := FOLD00001
CONTENT_ID := IV0000-FOLD00001_00-FOLDPS4ALPHA0001
VERSION := 00.01
CFLAGS_PS4 := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -ffp-contract=off -fno-fast-math -isysroot $(SDK) -isystem $(SDK)/include
.PHONY: host test ps4 clean
host: build/probe
build/probe: src/host.c src/probe.c src/probe.h
	mkdir -p build
	$(CC_HOST) -std=gnu11 -O2 -ffp-contract=off -Wall -Wextra -Werror src/host.c src/probe.c -o $@
test: host
	./build/probe
ps4: $(CONTENT_ID).pkg
build/probe.o: src/probe.c src/probe.h
	mkdir -p build
	$(PS4_CC) $(CFLAGS_PS4) -c $< -o $@
build/ps4.o: src/ps4.c src/probe.h
	mkdir -p build
	$(PS4_CC) $(CFLAGS_PS4) -c $< -o $@
build/fold.elf: build/probe.o build/ps4.o
	$(PS4_LD) -m elf_x86_64 -pie --script $(SDK)/link.x --eh-frame-hdr -L$(SDK)/lib $^ -lc -lkernel -lSceMsgDialog -lSceCommonDialog -lSceSysmodule $(SDK)/lib/crt1.o -o $@
eboot.bin: build/fold.elf
	$(BIN)/create-fself -in=$< -out=build/fold.oelf --eboot eboot.bin --paid 0x3800000000000011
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
pkg.gp4: eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png
	$(BIN)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"
$(CONTENT_ID).pkg: pkg.gp4
	$(BIN)/PkgTool.Core pkg_build $< .
clean:
	rm -rf build eboot.bin pkg.gp4 sce_sys/param.sfo sce_sys/about/right.sprx $(CONTENT_ID).pkg
