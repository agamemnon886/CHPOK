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
# The Makefiles are written for GNU Make 3.81 (that of macOS) and later.

# The top-level directory: this file is in misc/make.
ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))../..)

# The board: a directory of kernel/bsps, whose bsp.mk gives its architecture
# (ARCH) and how QEMU runs it (QEMU).
BSP ?= x86_64-qemu
BSPS := $(sort $(patsubst $(ROOT)/kernel/bsps/%/bsp.mk,%, \
	$(wildcard $(ROOT)/kernel/bsps/*/bsp.mk)))
ifeq ($(filter $(BSP),$(BSPS)),)
$(error Unknown BSP=$(BSP); use one of: $(BSPS))
endif
include $(ROOT)/kernel/bsps/$(BSP)/bsp.mk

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

# The directories of headers of each component (misc/toolchain.py has their
# options and macros). coverage: tests/coverage/coverage.c, which is linked into
# the kernel.
HEADERS_kernel := $(addprefix $(ROOT)/,kernel/include \
	kernel/csps/$(ARCH)/include kernel/bsps/$(BSP)/include \
	include include/csps/$(ARCH) include/bsps/$(BSP) posix/include)
HEADERS_coverage := $(HEADERS_kernel)
HEADERS_hypervisor := $(addprefix $(ROOT)/,hypervisor/core/include \
	hypervisor/csps/$(ARCH)/include \
	include include/csps/$(ARCH) include/bsps/$(BSP) posix/include)
HEADERS_user := $(addprefix $(ROOT)/,libpok/include posix/include \
	libpok/arch/$(ARCH)/include)
HEADERS_partition := $(HEADERS_user)
# The header that every file of a partition includes first.
FIRST_partition := -include $(ROOT)/libpok/include/config.h

# The libraries of the kernel, in the order in which it is linked, and their
# directories. Then those of the partitions; syspart is only for x86_64.
KERNEL_LIBS := kernel csp_$(ARCH) bsp_$(BSP) common
KERNEL_DIRS := kernel kernel/csps/$(ARCH) kernel/bsps/$(BSP) common
USER_LIBS := pok
USER_DIRS := libpok $(if $(filter x86_64,$(ARCH)),syspart)

# The scripts of the build. toolchain.py runs the tools of LLVM.
MISC := $(ROOT)/misc
TOOL := python3 $(MISC)/toolchain.py --arch=$(ARCH) \
	$(if $(filter 1,$(SANITIZE)),--sanitize) \
	$(if $(filter 1,$(COVERAGE)),--coverage)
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
