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
# Builds the examples under examples/ with scons. By default each build
# runs inside a Docker container (see misc/docker/Dockerfile), so the
# only host requirements are make and Docker. Works on macOS and Linux.
#
# Usage:
#   make / make all      # build all examples
#   make <name>          # build examples/<name> only (e.g. make memblocks)
#   make clean           # clean all builds: examples, tests, benchmarks,
#                        # hypervisor and documentation
#   make clean-<name>    # clean examples/<name> only
#   make list            # list available example names
#   make benchmarks      # build all benchmarks under benchmark/
#   make clean-benchmarks # clean all benchmarks
#   make tests           # build all tests under tests/
#   make run             # build and run all tests in QEMU on the host
#   make run-<name>      # build and run tests/<name> only (e.g. make run-mutex)
#   make clean-tests     # clean all tests
#   make docker-image    # (re)build the Docker build image only
#   make hv              # build the hypervisor and the images of HV
#   make run-hv          # build and run the hypervisor in QEMU
#   make BSP=arm64-qemu run-hv  # the same on arm64 (BSP= works for every
#                        # hypervisor target)
#   make hv-test         # run the hypervisor tests (tests/hypervisor)
#   make clean-hv        # clean the hypervisor builds
#   make docs            # build the documentation of the C functions, two
#                        # PDFs per component (boards, kernel, shared,
#                        # libpok, syspart, hypervisor):
#                        # docs/<component>_SRD.pdf (the requirements) and
#                        # docs/<component>_SDD.pdf (the design)
#                        # (misc/docs, in Docker)
#                        # and the system requirements documents
#                        # docs/JetOS_SRQs.pdf, Hypervisor_SRQs.pdf,
#                        # Libc_SRQs.pdf and Libm_SRQs.pdf
#                        # (docs/SRQs, DocBook 5)
#   make docs-<name>     # build docs/<name>.pdf only
#                        # (e.g. make docs-kernel_SRD)
#   make docs-<component> # build both documents of a component
#                        # (e.g. make docs-kernel)
#   make docs-srqs       # build the system requirements documents only
#   make docs-trace      # check the traceability SRQ - HLR - LLR
#   make coverage        # measure what the tests run of the kernel and of
#                        # libpok (statements, branches, MC/DC); TESTS=<name>
#                        # for only one test
#   make coverage-report LOGS="<file> ..."
#                        # the same for tests that have run elsewhere (on a
#                        # board): LOGS are the texts of their consoles
#   make objlist         # write the machine code of every image that is
#                        # built under LIST (examples/ by default) with its
#                        # source: <image>.lst
#   make stack-report    # work out how much of its stacks every image that is
#                        # built under LIST needs at most: <image>.stack
#   make clean-docs      # remove the documentation build and the PDFs
#   make help            # show this help
#
# Variables:
#   BSP=<board>          # target board: x86_64-qemu (default) or arm64-qemu
#   NATIVE=1             # skip Docker, run scons directly on the host, with
#                        # the LLVM on PATH, which must be the version of
#                        # misc/toolchain.py
#   VERBOSE=0            # make run: show only the result of each test, not
#                        # the output of the running test (VERBOSE=1, default)
#   SANITIZE=1           # the C code traps on undefined behaviour
#                        # (-fsanitize=undefined, for testing only; the
#                        # objects are rebuilt when it changes)
#   COVERAGE=1           # the code of the kernel and of libpok counts what
#                        # runs of it (make coverage sets it)
#   HV=<name>            # hypervisor configuration
#                        # examples/<name>/config.xml (default
#                        # hv-two-vms); HV_CONFIG=<file> gives any other one
#                        # in the repository (Docker mounts only that)
#
# The syspart-* examples use x86_64-only drivers (PCI, virtio-net), so they
# are not built for arm64-qemu.
#
# POK_PATH, required by every example's SConstruct, is derived from this
# Makefile's location.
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

POK_PATH := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
export POK_PATH

EXAMPLES_DIR := examples
EXAMPLES := $(sort $(notdir $(patsubst %/,%,$(dir $(wildcard $(EXAMPLES_DIR)/*/SConstruct)))))

# Benchmark projects under benchmark/: directories with an SConstruct but
# no SConscript (their partition directories have both).
BENCH_DIR := benchmark
BENCH_SCONSTRUCTS := $(wildcard $(BENCH_DIR)/*/SConstruct $(BENCH_DIR)/*/*/SConstruct \
	$(BENCH_DIR)/*/*/*/SConstruct)
BENCH_PARTITIONS := $(dir $(wildcard $(BENCH_DIR)/*/*/SConscript \
	$(BENCH_DIR)/*/*/*/SConscript $(BENCH_DIR)/*/*/*/*/SConscript))
BENCHMARKS := $(sort $(patsubst %/,%,$(filter-out $(BENCH_PARTITIONS),$(dir $(BENCH_SCONSTRUCTS)))))

# Tests under tests/: one project per directory, run in QEMU by
# tests/run_test.sh (see tests/README).
TESTS_DIR := tests
TESTS := $(sort $(notdir $(patsubst %/,%,$(dir $(wildcard $(TESTS_DIR)/*/SConstruct)))))

SCONS := scons
BSPS := x86_64-qemu arm64-qemu
BSP ?= x86_64-qemu
# SANITIZE=1: the C code traps on undefined behaviour (misc/SConscript,
# hypervisor/SConstruct).
SANITIZE ?= 0
# COVERAGE=1: the code of the kernel and of the libraries counts what runs of it
# (make coverage).
COVERAGE ?= 0
SCONS_ARGS := bsp=$(BSP) sanitize=$(SANITIZE) coverage=$(COVERAGE)

# Examples built by `make all` for the selected board.
ifeq ($(BSP),arm64-qemu)
BSP_EXAMPLES := $(filter-out syspart-%,$(EXAMPLES))
else
BSP_EXAMPLES := $(EXAMPLES)
endif

DOCKER ?= docker
DOCKER_IMAGE := chpok-build
DOCKER_DIR := misc/docker

# The source tree is mounted at the same path inside the container, so
# absolute paths recorded by scons stay valid for native builds too. The
# build runs as the host user so that, on Linux, generated files are not
# owned by root.
DOCKER_RUN := $(DOCKER) run --rm \
	--user $(shell id -u):$(shell id -g) \
	-v "$(POK_PATH):$(POK_PATH)" \
	-e POK_PATH="$(POK_PATH)" \
	$(DOCKER_IMAGE)

# All examples compile the kernel and libpok into the same shared
# $(POK_PATH)/build/ directory, so example builds must not run
# concurrently.
.NOTPARALLEL:

.PHONY: all clean list help docker-image benchmarks clean-benchmarks \
	tests run gdb-test coverage coverage-report clean-tests \
	$(addprefix run-,$(TESTS)) \
	$(EXAMPLES) $(addprefix clean-,$(EXAMPLES))

all: $(BSP_EXAMPLES)

help:
	@echo "Usage:"
	@echo "  make / make all      Build all examples"
	@echo "  make <name>          Build one example (e.g. make memblocks)"
	@echo "  make clean           Clean all builds (examples, tests,"
	@echo "                       benchmarks, hypervisor, docs)"
	@echo "  make clean-<name>    Clean one example"
	@echo "  make list            List available example names"
	@echo "  make benchmarks      Build all benchmarks (benchmark/)"
	@echo "  make clean-benchmarks Clean all benchmarks"
	@echo "  make tests           Build all tests (tests/)"
	@echo "  make run             Build and run all tests in QEMU"
	@echo "  make run-<name>      Build and run one test (e.g. make run-mutex)"
	@echo "  make gdb-test        Run tests/gdbserver with GDB"
	@echo "  make coverage        Measure what the tests run of the kernel"
	@echo "                       and of libpok (MC/DC): build/coverage;"
	@echo "                       TESTS=<name> for only one test"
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
	@echo "                       component: docs/<component>_SRD.pdf"
	@echo "                       (requirements) and _SDD.pdf (design),"
	@echo "                       and the system requirements:"
	@echo "                       docs/JetOS_SRQs.pdf,"
	@echo "                       Hypervisor_SRQs.pdf, Libc_SRQs.pdf"
	@echo "                       and Libm_SRQs.pdf"
	@echo "  make docs-<name>     Build one of them"
	@echo "                       (e.g. make docs-kernel_SRD)"
	@echo "  make docs-<component> Build both documents of a component"
	@echo "                       (e.g. make docs-kernel)"
	@echo "  make docs-srqs       Build the system requirements only"
	@echo "  make docs-trace      Check the traceability of the"
	@echo "                       requirements"
	@echo "  make clean-docs      Remove the documentation build and PDFs"
	@echo "  make objlist         List the machine code of the images under"
	@echo "                       LIST with its source (<image>.lst)"
	@echo "  make stack-report    Show what the images under LIST need of"
	@echo "                       their stacks (<image>.stack)"
	@echo "  make help            Show this help"
	@echo ""
	@echo "Variables:"
	@echo "  BSP=<board>          Target board: x86_64-qemu (default) or arm64-qemu"
	@echo "  NATIVE=1             Run scons on the host instead of in Docker"
	@echo "  VERBOSE=0            make run: show only the test results"
	@echo "  SANITIZE=1           C code traps on undefined behaviour"
	@echo "  HV=<name>            Hypervisor config (default hv-two-vms)"
	@echo "  LIST=<directory>     Projects of objlist and stack-report"
	@echo "                       (default examples)"
	@echo ""
	@echo "Examples:"
	@for e in $(EXAMPLES); do echo "  $$e"; done
	@echo ""
	@echo "Tests:"
	@for t in $(TESTS); do echo "  $$t"; done

ifdef NATIVE
$(EXAMPLES):
	cd $(EXAMPLES_DIR)/$@ && $(SCONS) $(SCONS_ARGS)
else
$(EXAMPLES): docker-image
ifeq ($(filter $(BSP),$(BSPS)),)
	$(error Unknown BSP=$(BSP); use x86_64-qemu or arm64-qemu)
endif
	$(DOCKER_RUN) sh -c 'cd "$(POK_PATH)/$(EXAMPLES_DIR)/$@" && $(SCONS) $(SCONS_ARGS)'
endif

# Benchmarks are built one after another, in one container, stopping at
# the first failure.
BENCH_BUILD := set -e; for b in $(BENCHMARKS); do \
	echo "== $$b"; (cd "$(POK_PATH)/$$b" && $(SCONS) $(SCONS_ARGS)); done

ifdef NATIVE
benchmarks:
	$(BENCH_BUILD)
else
benchmarks: docker-image
ifeq ($(filter $(BSP),$(BSPS)),)
	$(error Unknown BSP=$(BSP); use x86_64-qemu or arm64-qemu)
endif
	$(DOCKER_RUN) sh -c '$(BENCH_BUILD)'
endif

# The images that are built for BSP under a directory.
LIST ?= $(EXAMPLES_DIR)
IMAGES := cd "$(POK_PATH)" && find $(LIST) \
	-path "*/build/$(BSP)/pok.elf" -o -path "*/build/$(BSP)/part.elf" -o \
	-path "*/build/$(BSP)/hv.elf" | sort

# Their machine code with the lines of its source (misc/elfcheck.py), next to
# each image.
OBJLIST := $(IMAGES) | xargs python3 misc/elfcheck.py --list \
	$(if $(filter 1,$(SANITIZE)),--sanitize) \
	$(if $(filter 1,$(COVERAGE)),--coverage)

# How much of its stacks each of them needs (misc/stack_usage.py).
STACK_REPORT := $(IMAGES) | xargs python3 misc/stack_usage.py

.PHONY: objlist stack-report
ifdef NATIVE
objlist:
	$(OBJLIST)

stack-report:
	@$(STACK_REPORT)
else
objlist: docker-image
	$(DOCKER_RUN) sh -c '$(OBJLIST)'

stack-report: docker-image
	@$(DOCKER_RUN) sh -c '$(STACK_REPORT)'
endif

# Tests are built like the benchmarks, in one container; running them
# needs qemu-system-x86_64 / qemu-system-aarch64 on the host.
VERBOSE ?= 1
RUN_TEST := VERBOSE=$(VERBOSE) COVERAGE=$(COVERAGE) $(TESTS_DIR)/run_test.sh
RUN_GDB_TEST = VERBOSE=$(VERBOSE) COVERAGE=$(COVERAGE) NATIVE=$(NATIVE) \
	BSP=$(BSP) $(TESTS_DIR)/gdbserver/run_gdb_test.sh

TEST_BUILD = set -e; for t in $(1); do \
	echo "== building $(TESTS_DIR)/$$t"; (cd "$(POK_PATH)/$(TESTS_DIR)/$$t" && $(SCONS) $(SCONS_ARGS)); done

ifdef NATIVE
tests:
	$(call TEST_BUILD,$(TESTS))

$(addprefix run-,$(TESTS)):
	$(call TEST_BUILD,$(patsubst run-%,%,$@))
	$(RUN_TEST) $(patsubst run-%,%,$@) $(BSP)
else
tests: docker-image
ifeq ($(filter $(BSP),$(BSPS)),)
	$(error Unknown BSP=$(BSP); use x86_64-qemu or arm64-qemu)
endif
	$(DOCKER_RUN) sh -c '$(call TEST_BUILD,$(TESTS))'

$(addprefix run-,$(TESTS)): docker-image
ifeq ($(filter $(BSP),$(BSPS)),)
	$(error Unknown BSP=$(BSP); use x86_64-qemu or arm64-qemu)
endif
	$(DOCKER_RUN) sh -c '$(call TEST_BUILD,$(patsubst run-%,%,$@))'
	$(RUN_TEST) $(patsubst run-%,%,$@) $(BSP)
endif

# Runs every test, also after a failure, and fails if any test failed.
run: tests
	@status=0; for t in $(TESTS); do \
		$(RUN_TEST) $$t $(BSP) || status=1; done; exit $$status

# What the tests run of the kernel and of libpok (tests/coverage): builds them
# with COVERAGE=1 and runs them, tests/gdbserver also with GDB; the kernel then
# prints its counters on the console. The report is made from that text (LOGS,
# in the repository: only that is mounted in Docker), in build/coverage/<BSP>.
WITH_GDB := $(filter gdbserver,$(TESTS))
LOGS ?= $(foreach t,$(TESTS),$(TESTS_DIR)/$(t)/build/$(BSP)/test.log) \
	$(WITH_GDB:%=$(TESTS_DIR)/%/build/$(BSP)/gdb-test.log)

coverage: COVERAGE = 1
coverage:
	$(MAKE) BSP=$(BSP) COVERAGE=1 run
	$(if $(WITH_GDB),$(RUN_GDB_TEST))
	$(MAKE) BSP=$(BSP) coverage-report

COVERAGE_REPORT = cd "$(POK_PATH)" && \
	python3 $(TESTS_DIR)/coverage/report.py $(BSP) $(LOGS)
coverage-report:
	$(if $(NATIVE),$(COVERAGE_REPORT),\
		$(DOCKER_RUN) sh -c '$(COVERAGE_REPORT)')

# The GDB server test: GDB (in the build image, or on the host with
# NATIVE=1) debugs tests/gdbserver while it runs in QEMU.
ifneq ($(filter $(BSP),x86_64-qemu arm64-qemu),)
gdb-test: run-gdbserver
	$(RUN_GDB_TEST)
else
gdb-test:
	$(error Unknown BSP=$(BSP); use x86_64-qemu or arm64-qemu)
endif

# The hypervisor (see README.md), for BSP: make hv builds the JetOS images
# that the configuration names (the projects in front of their /build/
# directories, {bsp} replaced by BSP) for BSP, then hv.elf and qemu.sh in
# build/<BSP>/ next to the configuration file. In Docker, only the
# repository is mounted, so the configuration and its images must be in
# it.
HV ?= hv-two-vms
HV_CONFIG ?= $(EXAMPLES_DIR)/$(HV)/config.xml
HV_CONFIG_PATH = $(abspath $(HV_CONFIG))
HV_BUILD_DIR = $(dir $(HV_CONFIG_PATH))build/$(BSP)
HV_TESTS_DIR := $(TESTS_DIR)/hypervisor
HV_TEST_CONFIGS := $(abspath $(wildcard $(HV_TESTS_DIR)/*/config.xml))

# Shell commands that build the configurations $(1) (absolute paths):
# the projects of their images, each once, then the hypervisor of each.
# The project list is assigned first, so that set -e stops on an error.
HV_BUILD = set -e; cd "$(POK_PATH)"; projects=; \
	for c in $(1); do \
		p=$$(python3 hypervisor/hvconfig.py --bsp $(BSP) \
			--projects "$$c"); \
		projects="$$projects $$p"; \
	done; \
	for p in $$(printf "%s\n" $$projects | sort -u); do \
		echo "== building $$p"; \
		(cd "$$p" && $(SCONS) $(SCONS_ARGS)); \
	done; \
	cd hypervisor; \
	for c in $(1); do \
		echo "== building the hypervisor for $$c"; \
		$(SCONS) config="$$c" $(SCONS_ARGS); \
	done

ifdef NATIVE
HV_RUN_BUILD = $(call HV_BUILD,$(1))
HV_DOCKER_IMAGE :=
else
HV_RUN_BUILD = $(DOCKER_RUN) sh -c '$(call HV_BUILD,$(1))'
HV_DOCKER_IMAGE := docker-image
endif

.PHONY: hv run-hv hv-test clean-hv

hv: $(HV_DOCKER_IMAGE)
ifeq ($(filter $(BSP),$(BSPS)),)
	$(error Unknown BSP=$(BSP); use x86_64-qemu or arm64-qemu)
endif
	$(call HV_RUN_BUILD,$(HV_CONFIG_PATH))

run-hv: hv
	sh "$(HV_BUILD_DIR)/qemu.sh"

# Builds every configuration under tests/hypervisor (in one container),
# then runs them.
hv-test: $(HV_DOCKER_IMAGE)
ifeq ($(filter $(BSP),$(BSPS)),)
	$(error Unknown BSP=$(BSP); use x86_64-qemu or arm64-qemu)
endif
	$(call HV_RUN_BUILD,$(HV_TEST_CONFIGS))
	BSP=$(BSP) VERBOSE=$(VERBOSE) NATIVE=$(NATIVE) \
		$(HV_TESTS_DIR)/run_hv_test.sh

clean-hv:
	rm -rf $(EXAMPLES_DIR)/hv-*/build $(HV_TESTS_DIR)/*/build \
		hypervisor/__pycache__
	if [ -d hypervisor ]; then \
		find hypervisor -name '.sconsign*' -delete; fi

docker-image:
	$(DOCKER) build -t $(DOCKER_IMAGE) $(DOCKER_DIR)

# The documentation (README.md: "Function documentation", "System
# requirements", "Requirements traceability"), in docs/. make docs-<name>
# builds docs/<name>.pdf in the build image (with NATIVE=1, on the host),
# with its logs in build/docs/<name>:
# - for a component of DOCS, Doxygen (1.18 or later) reads
#   misc/docs/Doxyfile.<name>, shows its progress and fails on any warning
#   (warnings.log), and the Makefile of the LaTeX output that it writes
#   makes the PDF;
# - for a book of SRQS (docs/SRQs/<name>.xml), xmllint checks it against
#   the DocBook 5 schema SRQS_RNG and resolves its XIncludes,
#   misc/docs/trace.py lists the HLRs and their documents for its links,
#   and dblatex (settings in misc/docs/srqs.xsl) makes the PDF.
# Each prints the number of its overfull lines. make docs-trace checks the
# traceability with misc/docs/trace.py, on the host (with TRACE_STRICT=0,
# functions without requirements and SRQs without HLRs aren't errors).
# make docs builds every document, then checks the traceability. Each
# component of DOC_COMPONENTS has two documents, made from the same
# headers: its Software Requirements Document, <component>_SRD (the
# description, the parameters and the high level requirements of the
# functions), and its Software Design Document, <component>_SDD
# (everything but the high level requirements); make docs-<component>
# builds both.
DOC_COMPONENTS := boards kernel shared libpok syspart hypervisor
DOCS := $(foreach c,$(DOC_COMPONENTS),$(c)_SRD $(c)_SDD)
SRQS := JetOS_SRQs Hypervisor_SRQs Libc_SRQs Libm_SRQs
DOCS_TARGETS := $(addprefix docs-,$(DOCS))
COMPONENT_TARGETS := $(addprefix docs-,$(DOC_COMPONENTS))
SRQS_TARGETS := $(addprefix docs-,$(SRQS))
DOCS_OUT := build/docs
SRQS_RNG ?= /usr/share/xml/docbook/schema/rng/5.0/docbook.rng
TRACE_STRICT ?= 1
# The features of the kernel (POK_NEEDS_*): those that kernel/include/config.h
# and dependencies.h define, written out here; keep the list equal to them.
# Code under any other feature (also POK_NEEDS_WAIT_FOR_GDB, the debug option
# that an example adds with -D) has no requirements and no design, and the
# kernel and boards documents don't show it (their Doxyfiles predefine only
# these features). The list is used only for the documents: the kernel is
# built with the features of the headers and of -D.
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
# The features of libpok (POK_NEEDS_*, POK_CONFIG_NEEDS_*,
# POK_CONFIG_OPTIMIZE_FOR_GENERATED_CODE): those that
# libpok/include/config.h and libpok/include/core/dependencies.h define,
# written out here; keep the list equal to them. Code under any other
# feature has no design, and the libpok documents don't show it (their
# Doxyfiles predefine only these features). The list is used only for the
# documents: libpok is built with the features of the headers.
LIBPOK_FEATURES := \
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

ifdef NATIVE
DOCS_RUN = cd "$(POK_PATH)" &&
DOCS_DOCKER_IMAGE :=
else
DOCS_RUN = $(DOCKER) run --rm \
	--user $(shell id -u):$(shell id -g) \
	-v "$(POK_PATH):$(POK_PATH)" -w "$(POK_PATH)" \
	$(DOCKER_IMAGE)
DOCS_DOCKER_IMAGE := docker-image
endif

.PHONY: docs docs-srqs docs-trace clean-docs $(DOCS_TARGETS) \
	$(SRQS_TARGETS) $(COMPONENT_TARGETS)

docs: $(SRQS_TARGETS) $(DOCS_TARGETS)
	@$(MAKE) --no-print-directory docs-trace

docs-srqs: $(SRQS_TARGETS)

$(COMPONENT_TARGETS): docs-%: docs-%_SRD docs-%_SDD

$(DOCS_TARGETS): docs-%: $(DOCS_DOCKER_IMAGE)
	@$(DOCS_RUN) sh -ec 'o=$(DOCS_OUT)/$*; rm -rf $$o; mkdir -p $$o docs; \
	echo "==== docs/$*.pdf"; \
	JETOS_FEATURES="$(JETOS_FEATURES)" \
		LIBPOK_FEATURES="$(LIBPOK_FEATURES)" \
		doxygen misc/docs/Doxyfile.$*; \
	make -C $$o/latex > $$o/latex.log 2>&1 || \
		{ tail -20 $$o/latex.log; exit 1; }; \
	cp $$o/latex/refman.pdf docs/$*.pdf; \
	echo "  $$(grep -c ^Overfull $$o/latex/refman.log) overfull lines"'

$(SRQS_TARGETS): docs-%: $(DOCS_DOCKER_IMAGE)
	@$(DOCS_RUN) sh -ec 'o=$(DOCS_OUT)/$*; rm -rf $$o; mkdir -p $$o docs; \
	echo "==== docs/$*.pdf"; \
	xmllint --xinclude --noout --relaxng $(SRQS_RNG) docs/SRQs/$*.xml; \
	xmllint --xinclude --output $$o/$*.xml docs/SRQs/$*.xml; \
	python3 misc/docs/trace.py --hlrdocs $$o/hlrdocs.xml; \
	dblatex -d --tmpdir=$$o/tex -p misc/docs/srqs.xsl \
		-P jetos.hlrdocs=$$PWD/$$o/hlrdocs.xml -o docs/$*.pdf \
		$$o/$*.xml > $$o/dblatex.log 2>&1 || \
		{ tail -20 $$o/dblatex.log; exit 1; }; \
	echo "  $$(grep -c ^Overfull $$o/tex/$*.log) overfull lines"'

docs-trace:
	@python3 misc/docs/trace.py --check \
		$(if $(filter 0,$(TRACE_STRICT)),--no-strict)

# docs/ also holds the sources of the system requirements (docs/SRQs),
# so only the PDFs are removed.
clean-docs:
	rm -rf $(DOCS_OUT)
	rm -f $(addprefix docs/,$(addsuffix .pdf,$(DOCS) $(SRQS)))

# Remove build artifacts directly instead of running `scons -c`: scons
# has to locate the compiler before it can compute what to clean, and
# cleaning should work without a toolchain or Docker. Everything removed
# here is untracked and covered by .gitignore.

# Besides every example, test, benchmark, the hypervisor builds and the
# documentation, also removes what the examples share: the kernel/libpok
# objects under build/ and the scons/Python state that the builds and
# scripts scatter across the source tree.
clean: $(addprefix clean-,$(EXAMPLES)) clean-tests clean-benchmarks \
		clean-hv clean-docs
	rm -rf build
	find . -path ./.git -prune -o -type d -name __pycache__ -prune \
		-exec rm -rf {} +
	find kernel libpok syspart misc -name '.sconsign*' -delete
	find kernel libpok syspart -name '*.o' -delete

$(addprefix clean-,$(EXAMPLES)):
	$(eval EX := $(patsubst clean-%,%,$@))
	rm -rf $(EXAMPLES_DIR)/$(EX)/build $(EXAMPLES_DIR)/$(EX)/*/build
	rm -f $(EXAMPLES_DIR)/$(EX)/sizes.c $(EXAMPLES_DIR)/$(EX)/*/deployment.c
	rm -f $(EXAMPLES_DIR)/$(EX)/scons_build.log
	find $(EXAMPLES_DIR)/$(EX) -name '.sconsign*' -delete

clean-benchmarks:
	find $(BENCH_DIR) -type d -name build -prune -exec rm -rf {} +
	find $(BENCH_DIR) \( -name '.sconsign*' -o -name scons_build.log \) -delete

clean-tests:
	find $(TESTS_DIR) -type d -name build -prune -exec rm -rf {} +
	find $(TESTS_DIR) \( -name '.sconsign*' -o -name scons_build.log \) -delete

list:
	@echo $(EXAMPLES)
