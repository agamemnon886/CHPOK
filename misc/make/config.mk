# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
# What every Makefile of the build needs: the board, the directories, the
# headers of each component, and how the tools are run. library.mk, project.mk
# and hypervisor.mk include it.
#
# The rules are for the GNU Make of the build image (4.3). The make of the host
# only starts the container, so it may be any other: it doesn't read what is
# behind READY in the files that include this one.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the directories of the new source
# tree; the files that the kernel and the hypervisor share are in libkernel.a,
# no longer in a library of their own; libpok.a is four libraries now; the
# scripts are in directories by their purpose; the objects also depend on
# misc/scripts/common/settings.py, and the images on elf_file.py there.
#
# Modified by Kirill Brazhnikov, 2026-12-27: the rules no longer have to work
# with the make of the host (GNU Make 3.81 of macOS): everything is built in
# Docker.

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
# of its own gives another OUT for it, see project.mk.)
OUT ?= $(ROOT)/build/$(BSP)$(SUFFIX)
LIB = $(OUT)/lib

# The directories of headers of each component (misc/scripts/toolchain has
# their options and macros). coverage: jetos/kernel/coverage/coverage.c, which
# is linked into the kernel. Of the headers of the libraries, the kernel sees
# only the directory posix: others have the same names as its own (types.h,
# config.h).
HEADERS_kernel := $(addprefix $(ROOT)/jetos/,kernel/include \
	csps/$(ARCH)/include bsps/$(BSP)/include libs/include/posix)
HEADERS_coverage := $(HEADERS_kernel)
HEADERS_hypervisor := $(addprefix $(ROOT)/hypervisor/,include \
	csps/$(ARCH)/include bsps/$(BSP)/include)
HEADERS_user := $(addprefix $(ROOT)/jetos/libs/,include include/posix \
	include/$(ARCH))
HEADERS_partition := $(HEADERS_user)
# The header that every file of a partition includes first.
FIRST_partition := -include $(ROOT)/jetos/libs/include/config.h

# The libraries of the kernel, in the order in which it is linked, and their
# directories. Then those of the partitions; syspart is only for x86_64.
KERNEL_LIBS := kernel csp_$(ARCH) bsp_$(BSP)
KERNEL_DIRS := jetos/kernel jetos/csps/$(ARCH) jetos/bsps/$(BSP)
USER_LIBS := arinc653 core c m
USER_DIRS := $(USER_LIBS:%=jetos/libs/lib%) \
	$(if $(filter x86_64,$(ARCH)),jetos/syspart)

# The scripts of the build. toolchain.py runs the tools of LLVM.
SCRIPTS := $(ROOT)/misc/scripts
TOOL := python3 $(SCRIPTS)/toolchain/toolchain.py --arch=$(ARCH) \
	$(if $(filter 1,$(SANITIZE)),--sanitize) \
	$(if $(filter 1,$(COVERAGE)),--coverage)
# What an object depends on, and what an image also depends on: if one of these
# scripts changes, the objects or the images are made again.
TOOLCHAIN := $(wildcard $(SCRIPTS)/toolchain/*.py) \
	$(SCRIPTS)/common/settings.py
CHECKS := $(TOOLCHAIN) $(SCRIPTS)/check_source/constructs.py \
	$(wildcard $(SCRIPTS)/check_image/*.py) $(SCRIPTS)/common/elf_file.py
# Python keeps its compiled scripts here, not next to the scripts.
export PYTHONPYCACHEPREFIX := $(ROOT)/build/pycache

# V=1 shows the commands of the tools.
V ?= 0
export V

# $(call COMPILE,component,directories of headers,macros): the command that
# makes an object ($@) of its source ($<).
COMPILE = $(TOOL) cc $(1) $(FIRST_$(1)) $(addprefix -I,$(2) $(HEADERS_$(1))) \
	$(addprefix -D,$(3)) -o $@ $(abspath $<)

# $(eval $(call KEPT,file,text)): a file with a text, written only when the text
# has changed. What depends on the file is then made again when, for example, a
# source is removed or a macro is added.
define KEPT
$(1): FORCE
	@mkdir -p $$(@D)
	@echo '$(2)' | cmp -s - $$@ || echo '$(2)' > $$@
endef

.PHONY: FORCE
FORCE:

# A file whose command fails, also only a check at its end, isn't kept.
.DELETE_ON_ERROR:
.SUFFIXES:
MAKEFLAGS += --no-builtin-rules --no-print-directory
