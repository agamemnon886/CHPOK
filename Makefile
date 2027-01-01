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
# Builds, tests and documents JetOS and its hypervisor. Everything that needs
# the tools of the build runs in a Docker container (misc/docker/Dockerfile).
# The host only needs Docker, any make, which starts the container, and QEMU to
# run the images.
#
# Usage:
#   make / make all      # build JetOS with its examples, the hypervisor and the
#                        # tests, but not the benchmarks
#   make jetos           # build only the directory jetos/
#   make hypervisor      # build only the directory hypervisor/
#   make <name>          # build jetos/examples/<name> (e.g. make memblocks)
#   make clean           # remove everything that was built (build/)
#   make clean-<name>    # clean jetos/examples/<name> only
#   make list            # list available example names
#   make benchmarks      # build all benchmarks under jetos/benchmark/
#   make clean-benchmarks # clean all benchmarks
#   make tests           # build all tests under tests/
#   make run             # build and run all tests in QEMU on the host
#   make run-<name>      # build and run tests/<name> only (e.g. make run-mutex)
#   make config-test     # check that a wrong config.xml stops the build
#   make clean-tests     # clean all tests
#   make docker-image    # (re)build the Docker build image only
#   make hv              # build the hypervisor and the images of HV
#   make run-hv          # build and run the hypervisor in QEMU
#   make BSP=arm64-qemu run-hv  # the same on arm64 (BSP= works for every
#                        # hypervisor target)
#   make hv-test         # run the hypervisor tests (tests/hypervisor)
#   make clean-hv        # clean the hypervisor builds
#   make docs            # build the documentation of the C functions, two
#                        # PDFs for each package and library (a component):
#                        # build/docs/<component>_SRD.pdf (the requirements)
#                        # and build/docs/<component>_SDD.pdf (the design),
#                        # from the Doxyfiles in its directory docs,
#                        # and the system requirements documents
#                        # build/docs/JetOS_SRQs.pdf, Hypervisor_SRQs.pdf,
#                        # Libc_SRQs.pdf and Libm_SRQs.pdf (DocBook 5)
#   make docs-<name>     # build build/docs/<name>.pdf only
#                        # (e.g. make docs-kernel_SRD)
#   make docs-<component> # build both documents of a component
#                        # (e.g. make docs-kernel)
#   make docs-srqs       # build the system requirements documents only
#   make docs-trace      # check the traceability SRQ - HLR - LLR
#   make coverage        # measure what the tests run of the kernel and of
#                        # the libraries (statements, branches, MC/DC);
#                        # TESTS=<name> for only one test
#   make coverage-report LOGS="<file> ..."
#                        # the same for tests that have run elsewhere (on a
#                        # board): LOGS are the texts of their consoles
#   make objlist         # write the machine code of every image that is
#                        # built under LIST (jetos/examples by default) with
#                        # its source: <image>.lst
#   make stack-report    # work out how much of its stacks every image that is
#                        # built under LIST needs at most: <image>.stack
#   make clean-docs      # remove the documentation
#   make help            # show this help
#
# make also works in every directory below jetos/, hypervisor/ and tests/ that
# has a Makefile: it builds only that directory, after the libraries that its
# images need (make run runs an example, a test or a benchmark, see
# misc/make/RULES.project).
#
# Variables:
#   BSP=<board>          # target board: x86_64-qemu (default) or arm64-qemu
#   VERBOSE=0            # make run: show only the result of each test, not
#                        # the output of the running test (VERBOSE=1, default)
#   V=1                  # show the commands of the compiler and of the linker
#   JOBS=<number>        # commands at a time in Docker (by default as many as
#                        # its processors)
#   SANITIZE=1           # the C code traps on undefined behaviour
#                        # (-fsanitize=undefined, for testing only)
#   COVERAGE=1           # the code of the kernel and of the libraries counts
#                        # what runs of it (make coverage sets it)
#   HV=<name>            # hypervisor configuration
#                        # hypervisor/examples/<name>/config.xml (default
#                        # hv-two-vms); HV_CONFIG=<file> gives any other one
#                        # in the repository (Docker mounts only that), next
#                        # to a Makefile like that of hv-two-vms
#
# What is built is in build/<board>/, for SANITIZE=1 in build/<board>-sanitize/
# and for COVERAGE=1 in build/<board>-coverage/: the image of
# jetos/examples/mutex is build/x86_64-qemu/jetos/examples/mutex/pok.elf.
# Nothing is written into the sources (Docker mounts them read-only).
#
# Modified by Kirill Brazhnikov, 2026-11-01: added the tests, run,
# run-<name> and clean-tests targets for the tests under tests/; make run
# shows the output of the running tests (VERBOSE).
#
# Modified by Kirill Brazhnikov, 2026-11-04: the gdb-test target runs
# tests/gdbserver with GDB.
#
# Modified by Kirill Brazhnikov, 2026-11-05: gdb-test works on both boards.
#
# Modified by Kirill Brazhnikov, 2026-11-06: hv, run-hv, hv-test and
# clean-hv targets for the hypervisor under hypervisor/; make clean also
# cleans the hypervisor builds.
#
# Modified by Kirill Brazhnikov, 2026-11-07: the hypervisor configurations
# are taken from examples/ (default hv-two-vms).
#
# Modified by Kirill Brazhnikov, 2026-11-08: the hypervisor is built for
# BSP too (x86_64-qemu or arm64-qemu), with its images, into build/<BSP>/
# next to the configuration; the usage and make help show
# make BSP=arm64-qemu run-hv. The docs and clean-docs targets build and
# remove the function documentation.
#
# Modified by Kirill Brazhnikov, 2026-11-10: make clean also cleans the
# tests, the benchmarks and the documentation, and removes every Python
# __pycache__ directory.
#
# Modified by Kirill Brazhnikov, 2026-11-11: the documentation is built in
# the build image (misc/docker/Dockerfile); make docs shows the progress of
# Doxygen and pdflatex, the warnings and a summary.
#
# Modified by Kirill Brazhnikov, 2026-11-12: make docs builds one document
# per component, docs/<name>.pdf (misc/docs/Doxyfile.<name>), instead of
# jetos_functions.pdf; make docs-<name> builds one of them.
#
# Modified by Kirill Brazhnikov, 2026-11-13: make docs also counts the types
# and macros, which may be none.
#
# Modified by Kirill Brazhnikov, 2026-11-15: make docs also builds the
# system requirements documents docs/JetOS_SRQs.pdf and
# docs/Hypervisor_SRQs.pdf from their DocBook 5 sources in docs/SRQs
# (make docs-srqs, make docs-<name>); make clean-docs keeps docs/.
# docs/shared.pdf documents the library that the kernel and the
# hypervisor share (common/ and include/). make clean no longer looks for
# boards/ (the board support packages are in kernel/bsps).
#
# Modified by Kirill Brazhnikov, 2026-11-16: make docs-trace (also run by make
# docs) checks the traceability between the system requirements and the high
# and low level requirements in the function headers; every function and every
# SRQ must be covered (TRACE_STRICT=1), except the SRQs marked "Not
# applicable"; and that every step of @design is linked to an LLR of its
# function (itself or through an enclosing step) and every LLR to a step. The
# SRQ books get the list of the HLRs and their documents, for the links.
#
# Modified by Kirill Brazhnikov, 2026-11-18: JETOS_FEATURES lists the features
# of the kernel (those that kernel/include/config.h and dependencies.h define);
# Doxygen predefines only them for the kernel and boards documents.
#
# Modified by Kirill Brazhnikov, 2026-11-19: make docs-trace accepts a function
# that is not compiled (None. in @hlr, @llr and @design) and lists it. The
# traceability check is misc/docs/trace.py (it replaces the awk programs and
# the shell commands of make docs-trace, and lists the HLRs for the links of
# the SRQ books); the documents are built by their tools' own commands,
# without timings, progress or summaries: Doxygen fails on any warning, and
# make prints the overfull lines of each document. LIBPOK_FEATURES lists the
# features of libpok, which the libpok document predefines.
#
# Modified by Kirill Brazhnikov, 2026-12-05: the document of each component,
# docs/<component>.pdf, is split into docs/<component>_SRD.pdf, the Software
# Requirements Document (the description, the parameters and the high level
# requirements of the functions), and docs/<component>_SDD.pdf, the Software
# Design Document (everything but the high level requirements); make
# docs-<component> builds both.
#
# Modified by Kirill Brazhnikov, 2026-12-06: make docs also builds the
# system requirements documents of libpok's C library and mathematical
# library, docs/Libc_SRQs.pdf and docs/Libm_SRQs.pdf (POSIX.1-2024).
# LIBPOK_FEATURES no longer lists POK_NEEDS_LIBMATH,
# POK_CONFIG_NEEDS_FUNC_STRNCASECMP and POK_CONFIG_NEEDS_FUNC_UDIVDI3, which
# libpok no longer has.
#
# Modified by Kirill Brazhnikov, 2026-12-13: all code is built with -Werror;
# SANITIZE=1 builds the C code with the trapping checks of
# -fsanitize=undefined.
#
# Modified by Kirill Brazhnikov, 2026-12-24: the build uses LLVM
# (misc/toolchain.py), one compiler for both boards, so there is no toolchain
# prefix (PREFIX) any more.
#
# Modified by Kirill Brazhnikov, 2026-12-25: make objlist writes the machine
# code of the images with its source; make coverage measures what the tests run
# of the kernel and of libpok; make stack-report works out what the images need
# of their stacks.
#
# Modified by Kirill Brazhnikov, 2026-12-26: everything is built with make (each
# library and each project has a Makefile, whose common parts are in misc/make)
# instead of scons, into build/; the builds of both boards, with SANITIZE=1 and
# with COVERAGE=1 are next to each other. The source tree has no generated files
# any more. The documents are in build/docs, their rules in misc/make/docs.mk.
# V=1 and JOBS are new; the directories of the new source tree (jetos/,
# hypervisor/, misc/scripts/); the target library may have several directories;
# the documents are those of the directories docs.
#
# Modified by Kirill Brazhnikov, 2026-12-27: everything is built in Docker: the
# build on the host (NATIVE=1) is removed. The options of the compiler and of
# the linker are here; they were in misc/scripts/toolchain/options.py and
# haven't changed. make builds the directories jetos, hypervisor and tests, not
# only the examples; every directory between them and the projects has a
# Makefile (misc/make/projects.mk is removed). make config-test checks that a
# wrong config.xml stops the build. LIBPOK_FEATURES is renamed LIBS_FEATURES.
# COVERAGE=1 wraps jet_console_write_partition() instead of jet_console_write().
#
# Modified by Kirill Brazhnikov, 2027-01-01: no code may use the builtins of the
# compiler (FORBIDDEN_BUILTINS, BUILTINS_IN_USE).

include misc/make/config.mk

.DEFAULT_GOAL := all

# ----------------------------------------------------------------------------
# The options of the compiler and of the linker
# ----------------------------------------------------------------------------
#
# All of them are here. A component puts its own together from them, in one line
# of its Makefile:
#
#   the kernel, its csps and bsps     $(COMMON_CFLAGS) $(JETOS_CFLAGS)
#   the libraries of the partitions   $(COMMON_CFLAGS) $(LIBS_CFLAGS)
#   tests, examples and benchmarks    $(COMMON_CFLAGS) $(PARTITION_CFLAGS)
#   the hypervisor                    $(COMMON_CFLAGS) $(HV_CFLAGS)
#
# README.md ("Building") has a table of them. No option of the -ffast-math
# family, no -mfpmath=, no processor of the build machine (-march=native) and no
# optimization belongs here.

# The tools, and the release of LLVM that the images are built and tested with.
# misc/docker/Dockerfile installs it, and the build stops with any other one.
LLVM_VERSION := 23.1.8
CC := clang
AR := llvm-ar
LD := ld.lld
OBJCOPY := llvm-objcopy

# The target of the C and assembly files, for each architecture: a bare-metal
# triple, and the processor, the code model and the ABI by their names, so that
# nothing is left to a default. The atomic operations of arm64 are instructions,
# not calls of a run-time library, and no instruction is added for the
# protection of branches (endbr64 on x86_64, PAC and BTI on arm64).
TARGET_x86_64 := --target=x86_64-unknown-none-elf -march=x86-64 \
	-mtune=generic -mcmodel=small -fcf-protection=none
TARGET_arm64 := --target=aarch64-unknown-none-elf -mcpu=cortex-a53 \
	-mtune=cortex-a53 -mabi=aapcs -mcmodel=small -mno-outline-atomics \
	-mbranch-protection=none
COMMON_CFLAGS := $(TARGET_$(ARCH))

# The language: C17 for all code, with no other extensions than those that have
# a reserved name (__asm__, __attribute__, ...), and every warning is an error.
# __DATE__, __TIME__ and arrays of variable length are errors, too. The code is
# freestanding: no header of the compiler or of the build machine is found, and
# no function is taken for the one of the standard library that has its name.
COMMON_CFLAGS += -std=c17 -pedantic-errors -Wall -Wextra -Werror \
	-Wdate-time -Wvla -ffreestanding -fno-builtin -nostdinc

# No code uses a builtin of the compiler (__builtin_bswap32(), ...): a file has
# an option -D__builtin_<name>=ERROR_<name>_forbidden for each of them.
COMMON_CFLAGS += --config=$(FORBIDDEN_BUILTINS)

# The layout of the data that the C standard leaves to the implementation. A
# plain char is signed on both architectures (the default of arm64 is unsigned).
COMMON_CFLAGS += -fsigned-char -fno-short-enums -fno-short-wchar \
	-fsigned-bitfields

# The generated code follows the source: no optimization, every call is a call
# that returns, every function has a frame, and a switch is made of comparisons
# and branches instead of a table of addresses.
COMMON_CFLAGS += -O0 -fno-inline -fno-optimize-sibling-calls \
	-fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fno-jump-tables

# What the compiler must not take for granted: that pointers to different types
# point to different objects, that a signed operation doesn't overflow (it
# wraps), and that an address which is used isn't null.
COMMON_CFLAGS += -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks

# Floating-point operations are those of the source, in its order: a*b+c isn't
# joined into one operation, and nothing of the -ffast-math family is on.
COMMON_CFLAGS += -ffp-contract=off -fno-fast-math -fsigned-zeros \
	-fno-associative-math -fno-reciprocal-math

# Nothing is added that the source doesn't ask for: no tables for exceptions, no
# checks of the stack, no indirection for code that can be moved, no sections
# for the linker's optimizations. An object that is defined twice is an error.
COMMON_CFLAGS += -fno-common -fno-exceptions -fno-rtti \
	-fno-use-cxa-atexit -fno-stack-protector -fno-pic -fno-pie \
	-fno-asynchronous-unwind-tables -fno-unwind-tables -fno-addrsig

# The debug information, which isn't loaded. It has /src instead of the real
# name of the top-level directory (MAPPED_ROOT in misc/scripts/common/
# settings.py). The rules give the sources by their absolute names, so the
# directory of the compilation doesn't matter: the debug information always has
# the same one.
DEBUG := -g -gdwarf-5 -ffile-prefix-map=$(ROOT)/=/src/ \
	-ffile-compilation-dir=/src
COMMON_CFLAGS += $(DEBUG)

# Two files next to each object, which have no effect on the code. The .su file
# has the stack that each function uses: misc/scripts/stack_usage works out from
# it and from the machine code what a whole image needs of its stacks. The .d
# file has the names of the headers: make compiles the file again when one of
# them changes, and the check for constructs (constructs.py) reads them.
HEADERS := -MMD -MP
COMMON_CFLAGS += -fstack-usage $(HEADERS)

# The most bytes of the stack that a function itself may use: one that uses more
# is an error. The largest frames are 288 bytes in the kernel, 1568 in the
# libraries (powl() of arm64) and 2184 in the partitions (tests/libm); the main
# process of a partition has 8192 for all its functions together. The checks and
# counters of SANITIZE=1 and COVERAGE=1 make the frames up to ten times as
# large.
KERNEL_FRAME := 512
LIBS_FRAME := 2048
PARTITION_FRAME := 4096
ifneq ($(filter 1,$(SANITIZE) $(COVERAGE)),)
KERNEL_FRAME := 4096
LIBS_FRAME := 4096
endif

# The code of the kernel and of the hypervisor. They don't save the
# floating-point registers on entry, so they must not use them. On x86_64, their
# interrupts are taken on the same stack, so there is no red zone. On arm64, the
# early boot code runs with the MMU off, where unaligned accesses fault.
PRIVILEGED_x86_64 := -mgeneral-regs-only -mno-red-zone
PRIVILEGED_arm64 := -mgeneral-regs-only -mstrict-align
PRIVILEGED := $(PRIVILEGED_$(ARCH)) -Wframe-larger-than=$(KERNEL_FRAME)

# The builtins that are not in FORBIDDEN_BUILTINS, because older code of the
# partitions still uses them: <math.h>, <float.h>, jetos/libs/libm and
# tests/libm. The kernel and the hypervisor don't, and may not. A name whose
# last use is replaced goes from here into that file.
BUILTINS_IN_USE := clz clzll ctzll expect flt_rounds fma huge_val huge_valf \
	huge_vall inf inff infl isgreater isgreaterequal isless islessequal \
	islessgreater isunordered nan nanf nanl nans nansf nansl
PRIVILEGED += $(foreach name,$(BUILTINS_IN_USE), \
	-D__builtin_$(name)=ERROR_$(name)_forbidden)

# The kernel, with its CPU and board support packages. __JETOS_KERNEL__ tells
# the shared headers that they are compiled for the kernel (<errno.h> then has
# no errno: only the libraries define it). Of the headers of the libraries, the
# kernel sees only the directory posix: others have the same names as its own
# (types.h, config.h).
JETOS_CFLAGS := $(PRIVILEGED) -D__JETOS_KERNEL__ \
	$(addprefix -I$(ROOT)/jetos/,kernel/include csps/$(ARCH)/include \
	bsps/$(BSP)/include libs/include/posix)

# The hypervisor, with its packages.
HV_CFLAGS := $(PRIVILEGED) $(addprefix -I$(ROOT)/hypervisor/,include \
	csps/$(ARCH)/include bsps/$(BSP)/include)

# The code that runs in the partitions. Its floating-point operations keep the
# rounding direction and the exceptions that the environment asks for (without
# -ffp-model=strict, clang computes constant expressions itself). This option
# also stands for those of COMMON_CFLAGS for floating-point operations, and
# gives them the same values. The operations are computed in the format of their
# type (FLT_EVAL_METHOD is 0).
# __STDC_NO_COMPLEX__ and __STDC_NO_THREADS__ say that the C library provides
# neither <complex.h> nor <threads.h>; the compiler doesn't define them by
# itself.
UNPRIVILEGED := -ffp-model=strict -ffp-eval-method=source \
	-D__STDC_NO_COMPLEX__=1 -D__STDC_NO_THREADS__=1 \
	$(addprefix -I$(ROOT)/jetos/libs/,include include/posix \
	include/$(ARCH))

# The libraries of the partitions (jetos/libs) and jetos/syspart. Then the
# partitions themselves: each of their files includes config.h first.
LIBS_CFLAGS := $(UNPRIVILEGED) -Wframe-larger-than=$(LIBS_FRAME)
PARTITION_CFLAGS := $(UNPRIVILEGED) -Wframe-larger-than=$(PARTITION_FRAME) \
	-include $(ROOT)/jetos/libs/include/config.h

# The assembly files. They have no section .note.GNU-stack, without which a
# linker may take the stack to be executable.
COMMON_ASFLAGS := $(TARGET_$(ARCH)) -Wall -Wextra -Werror -nostdinc \
	$(DEBUG) -Wa,--fatal-warnings -Wa,--noexecstack $(HEADERS)

# The images (pok.elf, part.elf, hv.elf). The linker is called directly, never
# through the compiler, so that it adds no file and no library. It changes no
# instruction (--no-relax). The linker scripts give every segment and the place
# of every section: a section that they don't name is an error
# (--orphan-handling=error). The map of the image, which is written next to it,
# also has the objects that use each symbol (--cref).
EMULATION_x86_64 := elf_x86_64
EMULATION_arm64 := aarch64elf
COMMON_LDFLAGS := -m $(EMULATION_$(ARCH)) -static -nostdlib --no-pie \
	--no-relax -z norelro -z noexecstack -z max-page-size=4096 \
	--build-id=none --orphan-handling=error --fatal-warnings --cref

# The linker script of each of them, from the top-level directory.
JETOS_LDFLAGS := -T jetos/bsps/$(BSP)/ldscripts/kernel.lds
PARTITION_LDFLAGS := -T jetos/bsps/$(BSP)/ldscripts/partition.lds
HV_LDFLAGS := -T hypervisor/bsps/$(BSP)/ldscripts/hv.lds

# SANITIZE=1: the C code checks for undefined behaviour (signed overflow,
# shifts, bounds, null and misaligned pointers, conversions of floating-point
# numbers, ...). A failed check executes a trapping instruction (ud2 on x86_64,
# brk on arm64), which the kernel reports as an exception of the kernel or of
# the partition: there is no run-time library to print a message. The code grows
# by about three times. This is a build for testing only, not the one that is
# delivered. With -fwrapv, the group "undefined" has no check of signed
# overflow, which is asked for by its name. -fno-delete-null-pointer-checks is
# left out: with it, null would be an address like any other, and the check of
# what is added to a pointer wouldn't notice it.
ifeq ($(SANITIZE),1)
COMMON_CFLAGS := $(filter-out -fno-delete-null-pointer-checks, \
	$(COMMON_CFLAGS)) -fsanitize=undefined \
	-fsanitize=signed-integer-overflow -fsanitize-trap=undefined
endif

# COVERAGE=1: the code of the kernel and of the libraries counts how often each
# part of it runs, and notes how the conditions of each decision come out
# (MC/DC). The counters are raised with atomic operations: an interrupt between
# reading and writing a counter would lose counts. The calls of five functions
# of the kernel go through functions of jetos/kernel/coverage/coverage.c, which
# adds up and prints the counters (--wrap): so the objects of the kernel are the
# same as without it. This is a build for measuring only, not the one that is
# delivered.
ifeq ($(COVERAGE),1)
COUNTERS := -fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc \
	-fprofile-update=atomic
JETOS_CFLAGS += $(COUNTERS)
LIBS_CFLAGS += $(COUNTERS)
JETOS_LDFLAGS += $(addprefix --wrap=,pok_sched_start jet_loader_elf_load \
	jet_console_write_partition jet_on_tick pok_fatal)
endif

# The functions of the kernel need larger stacks in both builds (<asp/arch.h>).
ifneq ($(filter 1,$(SANITIZE) $(COVERAGE)),)
JETOS_CFLAGS += -DKERNEL_STACK_SIZE_DEFAULT=32768
endif

# The Makefiles of the components and the rules get them in the environment.
OPTIONS := LLVM_VERSION CC AR LD OBJCOPY COMMON_CFLAGS JETOS_CFLAGS \
	LIBS_CFLAGS PARTITION_CFLAGS HV_CFLAGS COMMON_ASFLAGS COMMON_LDFLAGS \
	JETOS_LDFLAGS PARTITION_LDFLAGS HV_LDFLAGS
export $(OPTIONS)

# Nobody changes them from outside: "make CFLAGS=-O2" stops the build ...
CHANGED := $(strip $(foreach v,CFLAGS ASFLAGS LDFLAGS $(OPTIONS), \
	$(if $(filter command line,$(origin $(v))),$(v))))
ifneq ($(CHANGED),)
$(error $(CHANGED): only the top-level Makefile sets the options)
endif
# ... and so does a Makefile that sets one (SETS_OPTION) in any other way than
# by the line of its component (OPTION_LINE). The target tools looks for them,
# with these two regular expressions. SETS_OPTION finds the name of a variable
# with options or of a tool that has =, :=, +=, ?=, != or nothing (define) after
# it.
SETS_OPTION := (^|[^A-Za-z_])([A-Z_]*FLAGS|CC|AR|LD|OBJCOPY)[[:space:]]*
SETS_OPTION := $(SETS_OPTION)([:+?!]*=|$$)
OPTION_LINE := CFLAGS := \$$\(COMMON_CFLAGS\) \
	\$$\((JETOS|LIBS|PARTITION|HV)_CFLAGS\)$$

# The examples and the tests: the directories with a Makefile. make run doesn't
# run those in tests/hypervisor, make hv-test does.
projects = $(patsubst %/Makefile,%,$(sort $(wildcard $(1))))
EXAMPLES := $(patsubst jetos/examples/%,%, \
	$(call projects,jetos/examples/*/Makefile))
TESTS := $(filter-out hypervisor,$(patsubst tests/%,%, \
	$(call projects,tests/*/Makefile)))

# The build runs as the host user so that, on Linux, its files are not owned by
# root. The source tree has the same path inside the container, so the names in
# the messages are right on the host too. It is mounted read-only, except for
# build/.
DOCKER ?= docker
DOCKER_IMAGE := chpok-build
DOCKER_DIR := misc/docker
DOCKER_RUN = $(DOCKER) run --rm --user $(shell id -u):$(shell id -g) \
	-w "$(ROOT)" -v "$(ROOT):$(ROOT):ro" -v "$(ROOT)/build:$(ROOT)/build"
export BSP SANITIZE COVERAGE JOBS

# $(INSIDE) '<command>': a command of the shell in the build image.
PREPARE := build-image build-directory
INSIDE = $(DOCKER_RUN) $(DOCKER_IMAGE) sh -ec

# Every build brings the image up to date first, which takes no time if nothing
# has changed. The first time, it shows the progress: it takes several minutes.
.PHONY: docker-image build-image build-directory
docker-image:
	$(DOCKER) build -t $(DOCKER_IMAGE) $(DOCKER_DIR)
build-image:
	@if $(DOCKER) image inspect $(DOCKER_IMAGE) > /dev/null 2>&1; then \
		$(DOCKER) build -q -t $(DOCKER_IMAGE) $(DOCKER_DIR) \
			> /dev/null; \
	else $(DOCKER) build -t $(DOCKER_IMAGE) $(DOCKER_DIR); fi
# Docker would make it as root.
build-directory:
	@mkdir -p build

# Every directory says in its Makefile what is below it or what it builds
# (misc/make/RULES), so make -C builds all of it. This happens in the build
# image, where make reads this file again, with IN_DOCKER. It has two targets
# there:
#   all     the directories jetos (but not its benchmarks), hypervisor and tests
#   build   only the directories DIRS, after the libraries that they need. Each
#           target below builds something with it, and so does make in any
#           directory.
# ARGUMENTS are variables for the Makefiles of the directories DIRS.
$(foreach d,$(DIRS),$(if $(wildcard $(d)/Makefile),, \
	$(error $(d) has no Makefile)))
.PHONY: all build
ifdef IN_DOCKER
all: tools
	@$(MAKE) -C jetos
	@$(MAKE) -C hypervisor
	@$(MAKE) -C tests

BUILD := $(DIRS:%=directory/%)
.PHONY: tools libraries $(BUILD)
build: $(BUILD)
$(BUILD): directory/%: libraries
	@$(MAKE) -C $* $(ARGUMENTS)

# The images of JetOS are linked with its libraries: the examples, the
# benchmarks, the tests, and the virtual machines of the hypervisor. The images
# of the hypervisor are also linked with its own libraries.
libraries: tools
	$(if $(filter jetos/examples% jetos/benchmark% tests% hypervisor \
		hypervisor/examples%,$(DIRS)),@$(MAKE) -C jetos libraries)
	$(if $(filter tests tests/hypervisor% hypervisor/examples%,$(DIRS)), \
		@$(MAKE) -C hypervisor libraries)

# A wrong config.xml has to stop the build. This needs no image, only the
# scripts and the compiler.
config-test: tools
	@VERBOSE=$(VERBOSE) python3 tests/config/config_test.py \
		--run $(OUT)/tests/config

# Before anything is built: no other Makefile sets an option in its own way, and
# the tools are the right ones.
tools:
	@lines=$$(grep -rnE --include=Makefile --include='*.mk' \
		'$(SETS_OPTION)' jetos hypervisor tests) || exit 1; \
	! printf '%s\n' "$$lines" | grep -vE ':[0-9]+:$(OPTION_LINE)' >&2 \
		|| { echo "A Makefile sets its options only by the line" \
		'CFLAGS := $$(COMMON_CFLAGS) $$(<component>_CFLAGS)' >&2; \
		exit 1; }
	@for tool in $(CC) $(LD); do $$tool --version | \
		grep -qE '(clang version|LLD) $(LLVM_VERSION) ' || { \
		echo "$$tool isn't of LLVM $(LLVM_VERSION), which JetOS is" \
		"built with" >&2; exit 1; }; done
else
# On the host: starts the build image, which has a command for each of its
# processors. Two builds of the same files would disturb each other, so the
# second one waits until the lock is free (file 9, which make keeps open).
LOCK := build/$(BSP)$(SUFFIX).lock
all build config-test: $(PREPARE)
	@$(DOCKER_RUN) $(foreach v,BSP SANITIZE COVERAGE V VERBOSE JOBS DIRS \
		ARGUMENTS,-e $(v)) $(DOCKER_IMAGE) sh -c 'exec 9> $(LOCK); \
		flock -n 9 || { echo "  waits for another build"; flock 9; }; \
		exec make IN_DOCKER=1 -j$${JOBS:-$$(nproc)} \
		--output-sync=target $@'
endif

.PHONY: jetos hypervisor tests benchmarks $(EXAMPLES) run $(TESTS:%=run-%) \
	config-test gdb-test coverage coverage-run coverage-report hv run-hv \
	hv-test objlist stack-report clean $(EXAMPLES:%=clean-%) \
	clean-benchmarks clean-tests clean-hv list help

jetos hypervisor tests:
	@$(MAKE) build DIRS=$@
benchmarks:
	@$(MAKE) build DIRS=jetos/benchmark
$(EXAMPLES):
	@$(MAKE) build DIRS=jetos/examples/$@

# The images that are built for BSP under a directory of the source tree. The
# test of the image check makes a damaged copy of one (corrupt).
LIST ?= jetos/examples
IMAGES := find $(patsubst $(ROOT)/%,%,$(LIST:%=$(OUT)/%)) \
	-name corrupt -prune -o -name pok.elf -print -o -name part.elf \
	-print -o -name hv.elf -print | sort

# Their machine code with the lines of its source (misc/scripts/check_image),
# next to each image.
objlist: $(PREPARE)
	@$(INSIDE) '$(IMAGES) | xargs \
		python3 misc/scripts/check_image/elfcheck.py --list \
		$(if $(filter 1,$(SANITIZE)),--sanitize) \
		$(if $(filter 1,$(COVERAGE)),--coverage)'

# How much of its stacks each of them needs (misc/scripts/stack_usage).
stack-report: $(PREPARE)
	@$(INSIDE) '$(IMAGES) | xargs \
		python3 misc/scripts/stack_usage/stack_usage.py'

# Running the tests needs qemu-system-x86_64 / qemu-system-aarch64 on the host.
VERBOSE ?= 1
RUN_TEST := OUT=$(OUT) VERBOSE=$(VERBOSE) COVERAGE=$(COVERAGE) tests/run_test.sh
RUN_GDB_TEST := OUT=$(OUT) BSP=$(BSP) VERBOSE=$(VERBOSE) \
	COVERAGE=$(COVERAGE) tests/gdbserver/run_gdb_test.sh

# Runs every test, also after a failure, and fails if any test failed.
run:
	@$(MAKE) build DIRS="$(TESTS:%=tests/%)"
	@status=0; for t in $(TESTS); do \
		$(RUN_TEST) $$t $(BSP) || status=1; done; exit $$status

$(TESTS:%=run-%): run-%:
	@$(MAKE) build DIRS=tests/$*
	@$(RUN_TEST) $* $(BSP)

# The GDB server test: GDB (in the build image) debugs tests/gdbserver while it
# runs in QEMU.
gdb-test: run-gdbserver
	@$(RUN_GDB_TEST)

# What the tests run of the kernel and of the libraries (jetos/kernel/coverage):
# builds them with COVERAGE=1 and runs them, tests/gdbserver also with GDB; the
# kernel then prints its counters on the console. The report is made from that
# text (LOGS, in the repository: only that is mounted in Docker), in
# build/coverage/<BSP>.
WITH_GDB := $(filter gdbserver,$(TESTS))
COVERAGE_OUT := build/$(BSP)-coverage
LOGS ?= $(TESTS:%=$(COVERAGE_OUT)/tests/%/test.log) \
	$(WITH_GDB:%=$(COVERAGE_OUT)/tests/%/gdb-test.log)
coverage:
	@$(MAKE) COVERAGE=1 coverage-run
	@$(MAKE) coverage-report
coverage-run: run
	$(if $(WITH_GDB),@$(RUN_GDB_TEST))
coverage-report: $(PREPARE)
	@$(INSIDE) 'python3 misc/scripts/coverage/coverage_report.py $(BSP) \
		$(LOGS)'

# The hypervisor (see README.md), for BSP: make hv builds the directory of a
# configuration, HV_DIR: the JetOS systems that the configuration names, then
# hv.elf and qemu.sh.
HV ?= hv-two-vms
HV_CONFIG ?= hypervisor/examples/$(HV)/config.xml
HV_DIR := $(patsubst $(ROOT)/%,%,$(abspath $(dir $(HV_CONFIG))))
hv:
	@$(MAKE) build DIRS=$(HV_DIR) \
		ARGUMENTS=HV_CONFIG=$(notdir $(HV_CONFIG))
run-hv: hv
	sh $(OUT)/$(HV_DIR)/qemu.sh

# Builds every configuration under tests/hypervisor, then runs them.
hv-test:
	@$(MAKE) build DIRS=tests/hypervisor
	@OUT=$(OUT) BSP=$(BSP) VERBOSE=$(VERBOSE) \
		tests/hypervisor/run_hv_test.sh

# The features of the kernel (POK_NEEDS_*): those that
# jetos/kernel/include/config.h and dependencies.h define, written out here;
# keep the list equal to them. Code under any other feature (also
# POK_NEEDS_WAIT_FOR_GDB, the debug option that an example adds with -D) has no
# requirements and no design, and the documents of the kernel, of the csps and
# of the bsps don't show it (their Doxyfiles predefine only these features). The
# list is used only for the documents: the kernel is built with the features of
# the headers and of -D.
JETOS_FEATURES := \
	POK_NEEDS_BLACKBOARDS \
	POK_NEEDS_BUFFERS \
	POK_NEEDS_CONSOLE \
	POK_NEEDS_DEBUG \
	POK_NEEDS_ERROR_HANDLING \
	POK_NEEDS_EVENTS \
	POK_NEEDS_GDB \
	POK_NEEDS_GETTICK \
	POK_NEEDS_MONITOR \
	POK_NEEDS_PARTITIONS \
	POK_NEEDS_PORTS_QUEUEING \
	POK_NEEDS_PORTS_SAMPLING \
	POK_NEEDS_SCHED \
	POK_NEEDS_SCHED_STOP_SELF \
	POK_NEEDS_THREADS \
	POK_NEEDS_THREAD_SLEEP \
	POK_NEEDS_THREAD_SUSPEND \
	POK_NEEDS_TIME
# The features of the libraries (POK_NEEDS_*, POK_CONFIG_NEEDS_*,
# POK_CONFIG_OPTIMIZE_FOR_GENERATED_CODE): those that
# jetos/libs/include/config.h and jetos/libs/include/core/dependencies.h define,
# written out here; keep the list equal to them. Code under any other
# feature has no design, and the documents of the libraries don't show it (their
# Doxyfiles predefine only these features). The list is used only for the
# documents: the libraries are built with the features of the headers.
LIBS_FEATURES := \
	POK_CONFIG_OPTIMIZE_FOR_GENERATED_CODE \
	POK_NEEDS_ARINC653_BLACKBOARD \
	POK_NEEDS_ARINC653_BUFFER \
	POK_NEEDS_ARINC653_ERROR \
	POK_NEEDS_ARINC653_EVENT \
	POK_NEEDS_ARINC653_MUTEX \
	POK_NEEDS_ARINC653_PARTITION \
	POK_NEEDS_ARINC653_PROCESS \
	POK_NEEDS_ARINC653_QUEUEING \
	POK_NEEDS_ARINC653_SAMPLING \
	POK_NEEDS_ARINC653_SEMAPHORE \
	POK_NEEDS_ARINC653_TIME \
	POK_NEEDS_BLACKBOARDS \
	POK_NEEDS_BUFFERS \
	POK_NEEDS_CONSOLE \
	POK_NEEDS_DEBUG \
	POK_NEEDS_ERROR_HANDLING \
	POK_NEEDS_EVENTS \
	POK_NEEDS_FUNCTION_TIME_GETTICK \
	POK_NEEDS_MIDDLEWARE \
	POK_NEEDS_PARTITIONS \
	POK_NEEDS_PORTS_QUEUEING \
	POK_NEEDS_PORTS_SAMPLING \
	POK_NEEDS_THREAD_SLEEP \
	POK_NEEDS_THREADS

include misc/make/docs.mk

# Everything that was built, for every board. The other targets only remove
# their part of it.
clean:
	rm -rf build
$(EXAMPLES:%=clean-%): clean-%:
	rm -rf build/*/jetos/examples/$*
clean-benchmarks:
	rm -rf build/*/jetos/benchmark
clean-tests:
	rm -rf build/*/tests
clean-hv:
	rm -rf build/*/hypervisor build/*/lib/libhv_*.a build/*/tests/hypervisor

list:
	@echo $(EXAMPLES)

help:
	@echo "Usage:"
	@echo "  make / make all      Build JetOS with its examples, the"
	@echo "                       hypervisor and the tests"
	@echo "  make jetos           Build only the directory jetos"
	@echo "  make hypervisor      Build only the directory hypervisor"
	@echo "  make <name>          Build one example (e.g. make memblocks)"
	@echo "  make clean           Remove everything that was built (build/)"
	@echo "  make clean-<name>    Clean one example"
	@echo "  make list            List available example names"
	@echo "  make benchmarks      Build all benchmarks (jetos/benchmark)"
	@echo "  make clean-benchmarks Clean all benchmarks"
	@echo "  make tests           Build all tests (tests/)"
	@echo "  make run             Build and run all tests in QEMU"
	@echo "  make run-<name>      Build and run one test"
	@echo "                       (e.g. make run-mutex)"
	@echo "  make config-test     Check that a wrong config.xml stops the"
	@echo "                       build (tests/config)"
	@echo "  make gdb-test        Run tests/gdbserver with GDB"
	@echo "  make coverage        Measure what the tests run of the kernel"
	@echo "                       and of the libraries (MC/DC), in"
	@echo "                       build/coverage; TESTS=<name> for only"
	@echo "                       one test"
	@echo "  make coverage-report LOGS=<files>"
	@echo "                       The report from the console output of"
	@echo "                       tests that have run on a board"
	@echo "  make clean-tests     Clean all tests"
	@echo "  make docker-image    (Re)build the Docker build image"
	@echo "  make hv              Build the hypervisor (configuration HV)"
	@echo "  make run-hv          Build and run the hypervisor in QEMU"
	@echo "  make BSP=arm64-qemu run-hv"
	@echo "                       The same on arm64 (any hv target)"
	@echo "  make hv-test         Run the hypervisor tests"
	@echo "  make clean-hv        Clean the hypervisor builds"
	@echo "  make docs            Build the function docs, two per"
	@echo "                       component: build/docs/<component>_SRD.pdf"
	@echo "                       (requirements) and _SDD.pdf (design),"
	@echo "                       and the system requirements:"
	@echo "                       build/docs/JetOS_SRQs.pdf,"
	@echo "                       Hypervisor_SRQs.pdf, Libc_SRQs.pdf"
	@echo "                       and Libm_SRQs.pdf"
	@echo "  make docs-<name>     Build one of them"
	@echo "                       (e.g. make docs-kernel_SRD)"
	@echo "  make docs-<component> Build both documents of a component"
	@echo "                       (e.g. make docs-kernel); components:"
	@for c in $(DOC_COMPONENTS); do \
		echo "                         $$c"; done
	@echo "  make docs-srqs       Build the system requirements only"
	@echo "  make docs-trace      Check the traceability of the"
	@echo "                       requirements"
	@echo "  make clean-docs      Remove the documentation"
	@echo "  make objlist         List the machine code of the images under"
	@echo "                       LIST with its source (<image>.lst)"
	@echo "  make stack-report    Show what the images under LIST need of"
	@echo "                       their stacks (<image>.stack)"
	@echo "  make help            Show this help"
	@echo ""
	@echo "Variables:"
	@echo "  BSP=<board>          Target board: $(BSPS)"
	@echo "                       (default x86_64-qemu)"
	@echo "  VERBOSE=0            make run: show only the test results"
	@echo "  V=1                  Show the commands of the tools"
	@echo "  JOBS=<number>        Commands at a time in Docker"
	@echo "  SANITIZE=1           C code traps on undefined behaviour"
	@echo "  HV=<name>            Hypervisor config (default hv-two-vms)"
	@echo "  LIST=<directory>     Projects of objlist and stack-report"
	@echo "                       (default jetos/examples)"
	@echo ""
	@echo "What is built is in build/<board>, e.g."
	@echo "  build/x86_64-qemu/jetos/examples/mutex/pok.elf"
	@echo ""
	@echo "Examples:"
	@for e in $(EXAMPLES); do echo "  $$e"; done
	@echo ""
	@echo "Tests:"
	@for t in $(TESTS); do echo "  $$t"; done
