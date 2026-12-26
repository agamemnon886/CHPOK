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
# Builds, tests and documents JetOS and its hypervisor. By default, everything
# that needs the tools of the build runs in a Docker container (see
# misc/docker/Dockerfile), so the only host requirements are make and Docker,
# and QEMU to run the images. Works on macOS and Linux.
#
# Usage:
#   make / make all      # build all examples
#   make <name>          # build jetos/examples/<name> (e.g. make memblocks)
#   make clean           # remove everything that was built (build/)
#   make clean-<name>    # clean jetos/examples/<name> only
#   make list            # list available example names
#   make benchmarks      # build all benchmarks under jetos/benchmark/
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
#   make regenerate      # make the generated files of the source tree again
#                        # after a change of their sources or templates
#   make check-generated # check that they are what these give (every build
#                        # does it first)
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
#                        # libpok (statements, branches, MC/DC); TESTS=<name>
#                        # for only one test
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
# make also works in the directory of an example, a test, a benchmark or a
# library: it builds only that (make run runs it, see misc/make/project.mk).
#
# Variables:
#   BSP=<board>          # target board: x86_64-qemu (default) or arm64-qemu
#   NATIVE=1             # skip Docker, run everything on the host, with the
#                        # LLVM on PATH, which must be the version of
#                        # misc/scripts/toolchain.py
#   VERBOSE=0            # make run: show only the result of each test, not
#                        # the output of the running test (VERBOSE=1, default)
#   V=1                  # show the commands of the compiler and of the linker
#   JOBS=<number>        # commands at a time in Docker (by default as many as
#                        # its processors)
#   SANITIZE=1           # the C code traps on undefined behaviour
#                        # (-fsanitize=undefined, for testing only)
#   COVERAGE=1           # the code of the kernel and of libpok counts what
#                        # runs of it (make coverage sets it)
#   HV=<name>            # hypervisor configuration
#                        # hypervisor/examples/<name>/config.xml (default
#                        # hv-two-vms); HV_CONFIG=<file> gives any other one
#                        # in the repository (Docker mounts only that)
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
# with COVERAGE=1 are next to each other. make regenerate and make
# check-generated are for the generated files of the source tree. The documents
# are in build/docs, their rules in misc/make/docs.mk. V=1 and JOBS are new; the
# directories of the new source tree (jetos/, hypervisor/, misc/scripts/); the
# target library may have several directories; the documents are those of the
# directories docs.

include misc/make/config.mk

.DEFAULT_GOAL := all

# The projects: the directories with a Makefile.
projects = $(patsubst %/Makefile,%,$(sort $(wildcard $(1))))
EXAMPLES := $(patsubst jetos/examples/%,%, \
	$(call projects,jetos/examples/*/Makefile))
TESTS := $(patsubst tests/%,%,$(call projects,tests/*/Makefile))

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

# $(INSIDE) '<command>': a command of the shell where the tools are.
ifdef NATIVE
PREPARE :=
INSIDE := sh -ec
else
PREPARE := build-image build-directory
INSIDE = $(DOCKER_RUN) $(DOCKER_IMAGE) sh -ec
endif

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

.PHONY: all clean list help benchmarks clean-benchmarks tests run gdb-test \
	coverage coverage-run coverage-report clean-tests clean-hv objlist \
	stack-report hv run-hv hv-test regenerate check-generated \
	$(TESTS:%=run-%) $(EXAMPLES) $(EXAMPLES:%=clean-%)

all:
	@$(MAKE) build DIRS="$(EXAMPLES:%=jetos/examples/%)"

$(EXAMPLES):
	@$(MAKE) build DIRS=jetos/examples/$@

benchmarks:
	@$(MAKE) -C jetos/benchmark

tests:
	@$(MAKE) build DIRS="$(TESTS:%=tests/%)"

# The build itself. Each target above and the Makefiles of the projects and of
# the libraries call one of these three:
#   build     the projects in DIRS, after the libraries
#   build-hv  the hypervisor with each of the configurations in CONFIGS, after
#             the projects of their VMs
#   library   the libraries in the directories DIR
.PHONY: build build-hv library
ifdef NATIVE
# The right tools, and the generated files as their sources give them.
.PHONY: tools
tools:
	@python3 misc/scripts/toolchain.py version
	@python3 misc/scripts/generate.py --check > /dev/null

LIBRARIES := $(addprefix library/,$(KERNEL_DIRS) $(USER_DIRS) hypervisor)
.PHONY: $(LIBRARIES)
$(LIBRARIES): library/%: tools
	@$(MAKE) -C $* READY=1

library: $(DIR:%=library/%)

PROJECTS := $(DIRS:%=project/%)
.PHONY: $(PROJECTS)
$(PROJECTS): project/%: $(filter-out %/hypervisor,$(LIBRARIES))
	@$(MAKE) -C $* READY=1

build: $(PROJECTS)

SYSTEMS := $(CONFIGS:%=system/%)
.PHONY: vms $(SYSTEMS)
vms: tools
	@projects=$$(python3 hypervisor/scripts/hvconfig.py \
		--projects $(CONFIGS)) && $(MAKE) build DIRS="$$projects"
$(SYSTEMS): system/%: vms library/hypervisor
	@$(MAKE) -f misc/make/hypervisor.mk CONFIG=$*

build-hv: $(SYSTEMS)
else
# The same in the build image, with a command for each of its processors. Two
# builds of the same files would disturb each other, so the second one waits
# until the lock is free (file 9, which make keeps open).
LOCK := build/$(BSP)$(SUFFIX).lock
build build-hv library: $(PREPARE)
	@$(DOCKER_RUN) $(foreach v,BSP SANITIZE COVERAGE V JOBS DIRS CONFIGS \
		DIR,-e $(v)) $(DOCKER_IMAGE) sh -c 'exec 9> $(LOCK); \
		flock -n 9 || { echo "  waits for another build"; flock 9; }; \
		exec make NATIVE=1 -j$${JOBS:-$$(nproc)} \
		--output-sync=target $@'
endif

# The generated files that are part of the source tree
# (misc/scripts/generate.py).
check-generated: $(PREPARE)
	@$(INSIDE) 'python3 misc/scripts/generate.py --check'
regenerate: $(PREPARE)
	@$(subst "$(ROOT):$(ROOT):ro","$(ROOT):$(ROOT)",$(INSIDE)) \
		'python3 misc/scripts/generate.py --write'

# The images that are built for BSP under a directory of the source tree. The
# test of the image check makes a damaged copy of one (corrupt).
LIST ?= jetos/examples
IMAGES := find $(patsubst $(ROOT)/%,%,$(LIST:%=$(OUT)/%)) \
	-name corrupt -prune -o -name pok.elf -print -o -name part.elf \
	-print -o -name hv.elf -print | sort

# Their machine code with the lines of its source (misc/scripts/elfcheck.py),
# next to each image.
objlist: $(PREPARE)
	@$(INSIDE) '$(IMAGES) | xargs python3 misc/scripts/elfcheck.py --list \
		$(if $(filter 1,$(SANITIZE)),--sanitize) \
		$(if $(filter 1,$(COVERAGE)),--coverage)'

# How much of its stacks each of them needs (misc/scripts/stack_usage.py).
stack-report: $(PREPARE)
	@$(INSIDE) '$(IMAGES) | xargs python3 misc/scripts/stack_usage.py'

# Running the tests needs qemu-system-x86_64 / qemu-system-aarch64 on the host.
VERBOSE ?= 1
RUN_TEST := OUT=$(OUT) VERBOSE=$(VERBOSE) COVERAGE=$(COVERAGE) tests/run_test.sh
RUN_GDB_TEST := OUT=$(OUT) BSP=$(BSP) VERBOSE=$(VERBOSE) NATIVE=$(NATIVE) \
	COVERAGE=$(COVERAGE) tests/gdbserver/run_gdb_test.sh

# Runs every test, also after a failure, and fails if any test failed.
run: tests
	@status=0; for t in $(TESTS); do \
		$(RUN_TEST) $$t $(BSP) || status=1; done; exit $$status

$(TESTS:%=run-%): run-%:
	@$(MAKE) build DIRS=tests/$*
	@$(RUN_TEST) $* $(BSP)

# The GDB server test: GDB (in the build image, or on the host with
# NATIVE=1) debugs tests/gdbserver while it runs in QEMU.
gdb-test: run-gdbserver
	@$(RUN_GDB_TEST)

# What the tests run of the kernel and of libpok (jetos/kernel/coverage): builds
# them with COVERAGE=1 and runs them, tests/gdbserver also with GDB; the kernel
# then prints its counters on the console. The report is made from that text
# (LOGS, in the repository: only that is mounted in Docker), in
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
	@$(INSIDE) 'python3 misc/scripts/coverage_report.py $(BSP) $(LOGS)'

# The hypervisor (see README.md), for BSP: make hv builds the JetOS systems that
# the configuration names, then hv.elf and qemu.sh in the directory of the
# configuration under build/<BSP>/.
HV ?= hv-two-vms
HV_CONFIG ?= hypervisor/examples/$(HV)/config.xml
HV_TESTS := $(sort $(wildcard tests/hypervisor/*/config.xml))
hv:
	@$(MAKE) build-hv CONFIGS=$(HV_CONFIG)
run-hv: hv
	sh $(OUT)/$(patsubst $(ROOT)/%,%,$(dir $(abspath $(HV_CONFIG))))qemu.sh

# Builds every configuration under tests/hypervisor, then runs them.
hv-test:
	@$(MAKE) build-hv CONFIGS="$(HV_TESTS)"
	@OUT=$(OUT) BSP=$(BSP) VERBOSE=$(VERBOSE) NATIVE=$(NATIVE) \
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
# The features of libpok (POK_NEEDS_*, POK_CONFIG_NEEDS_*,
# POK_CONFIG_OPTIMIZE_FOR_GENERATED_CODE): those that
# jetos/libs/include/config.h and jetos/libs/include/core/dependencies.h define,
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
	rm -rf build/*/hypervisor build/*/lib/libhv.a build/*/tests/hypervisor

list:
	@echo $(EXAMPLES)

help:
	@echo "Usage:"
	@echo "  make / make all      Build all examples"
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
	@echo "  make regenerate      Make the generated files of the source"
	@echo "                       tree again (after a change of their"
	@echo "                       sources)"
	@echo "  make check-generated Check them (every build does it first)"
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
	@echo "  NATIVE=1             Run everything on the host, not in Docker"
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
