# Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
#
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
#
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
# "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
# LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
# A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
# HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
# SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
# LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
# DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
# THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
# (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#
# What every Makefile of the build needs to know: the board, the directories,
# the libraries, and how the rules show what they do. The top-level Makefile and
# the rules include this file.
#
# The rules are for the GNU Make of the build image (4.3). The make of the host
# only starts the container, so it may be any other: it reads this file, but not
# what is behind IN_DOCKER in the files that include it.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the directories of the new source
# tree; the files that the kernel and the hypervisor share are in libkernel.a,
# no longer in a library of their own; libpok.a is four libraries now; the
# scripts are in directories by their purpose; the objects also depend on
# misc/scripts/common/settings.py, and the images on elf_file.py there.
#
# Modified by Kirill Brazhnikov, 2026-12-27: the rules no longer have to work
# with the make of the host (GNU Make 3.81 of macOS): everything is built in
# Docker. The options and the directories of headers are in the top-level
# Makefile; csps/common and the parts of the hypervisor are libraries of their
# own. The directories of the libraries are named by the Makefiles above them.
#
# Modified by Kirill Brazhnikov, 2027-01-01: FORBIDDEN_BUILTINS and COMPILER. The
# library libface.

# The top-level directory: this file is in misc/make.
ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))../..)

# The board: a directory of jetos/bsps, whose bsp.mk gives its architecture
# (ARCH) and how QEMU runs it (QEMU).
BSP ?= x86_64-qemu
BSPS := $(sort $(patsubst $(ROOT)/jetos/bsps/%/bsp.mk,%, \
	$(wildcard $(ROOT)/jetos/bsps/*/bsp.mk)))
ifeq ($(filter $(BSP),$(BSPS)),)
$(error Unknown BSP=$(BSP); use one of: $(BSPS))
endif
include $(ROOT)/jetos/bsps/$(BSP)/bsp.mk

# SANITIZE=1: the C code traps on undefined behaviour. COVERAGE=1: the code of
# the kernel and of the libraries counts what runs of it. They are builds of
# their own, next to the one that is delivered.
SANITIZE ?= 0
COVERAGE ?= 0
ifeq ($(SANITIZE)$(COVERAGE),11)
$(error SANITIZE=1 and COVERAGE=1 are two different builds)
endif
SUFFIX := $(if $(filter 1,$(SANITIZE)),-sanitize)
SUFFIX := $(SUFFIX)$(if $(filter 1,$(COVERAGE)),-coverage)

# Everything that a build makes is in OUT: the libraries in lib/, the rest in
# the directory that its source has in the source tree. (A project with a kernel
# of its own gives another OUT for it, see RULES.project.)
OUT ?= $(ROOT)/build/$(BSP)$(SUFFIX)
LIB = $(OUT)/lib

# The directory of the Makefile, as it is seen from the top-level directory, and
# where everything goes that is made of its files.
HERE := $(CURDIR:$(ROOT)/%=%)
OBJ := $(OUT)/$(HERE)

# All libraries for the board, in the order in which the images are linked with
# them: those of the kernel, those of a partition (syspart, which is only for
# x86_64, is left out if the partition doesn't use it) and those of the
# hypervisor.
KERNEL_LIBS := kernel csp_$(ARCH) csp_common bsp_$(BSP)
USER_LIBS := $(if $(filter x86_64,$(ARCH)),syspart) face arinc653 core c m
HV_LIBS := hv_core hv_csp_$(ARCH) hv_csp_common hv_bsp_$(BSP)

# The scripts of the build. constructs.py checks the C files of each library and
# of each image, elfcheck.py the machine code of each image. If one of these
# scripts changes (CHECKS), the images are made and checked again.
SCRIPTS := $(ROOT)/misc/scripts
CONSTRUCTS := python3 $(SCRIPTS)/check_source/constructs.py
ELFCHECK := python3 $(SCRIPTS)/check_image/elfcheck.py
ELFCHECK_FLAGS := $(if $(filter 1,$(SANITIZE)),--sanitize) \
	$(if $(filter 1,$(COVERAGE)),--coverage)
CHECKS := $(SCRIPTS)/check_source/constructs.py \
	$(wildcard $(SCRIPTS)/check_image/*.py $(SCRIPTS)/common/*.py)
# Python keeps its compiled scripts here, not next to the scripts.
export PYTHONPYCACHEPREFIX := $(ROOT)/build/pycache

# The options that forbid the builtins of the compiler. COMPILER stands for the
# compiler among the options that $(call keep) writes down: its version, and the
# checksum of this file, so that every file is compiled again if it changes.
FORBIDDEN_BUILTINS := $(ROOT)/misc/configs/build/forbidden_builtins.cfg
COMPILER = $(LLVM_VERSION) $(shell cksum < $(FORBIDDEN_BUILTINS))

# V=1 shows the commands. Without it, there is a short line for each file:
# $(call say,CC,file).
V ?= 0
export V
ifeq ($(V),1)
Q :=
say =
else
Q := @
say = @printf '  %-7s %s\n' $(1) $(patsubst $(ROOT)/%,%,$(2))
endif

# $(call keep,text): writes a text into the file $@, but only if it has changed.
# What depends on the file is made again when, for example, an option changes or
# a source is removed.
keep = @mkdir -p $(@D); echo '$(1)' | cmp -s - $@ || echo '$(1)' > $@

# $(call link,files): the command that links the image $@. The linker runs in
# the top-level directory and gets every name as it is seen from there, so the
# map of the image doesn't depend on the place of the source tree. An image also
# depends on its linker script, which LDFLAGS names (-T).
link = cd $(ROOT) && $(LD) $(LDFLAGS) \
	$(patsubst $(ROOT)/%,%,-Map $@.map -o $@ $(1))
LDSCRIPT = $(addprefix $(ROOT)/,$(filter %.lds,$(LDFLAGS)))

.PHONY: FORCE
FORCE:

# A file whose command fails, also only a check at its end, isn't kept.
.DELETE_ON_ERROR:
.SUFFIXES:
MAKEFLAGS += --no-builtin-rules --no-print-directory
