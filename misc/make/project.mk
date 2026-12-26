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
# A project: an image of the kernel (pok.elf) with the images of its partitions
# (part.elf). Its Makefile sets
#
#   PARTITIONS         the directories of the partitions, in the order of
#                      config.xml; each has its own config.xml
#   <partition>_DIRS   the directories with the C files of a partition; by
#                      default <partition>/src
#   SYSTEM_PARTITIONS  the partitions that use jetos/syspart/ (System="true" in
#                      their config.xml)
#   CONFIG             the configuration; by default config.xml
#   BOARDS             the boards that it is for; by default all
#   KERNEL_DEFINES     macros for the kernel: the project then gets a kernel of
#                      its own, compiled with them
#
# and includes this file. All but the first are only set where they are needed.
#
# make builds the project (what it makes is in build/<board>/<directory of the
# project>), make run also runs it in QEMU. The other targets are at the end.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the directories of the new source
# tree; a partition has only the objects of libsyspart.a that it uses; the
# components of syspart are found by their headers.

include $(dir $(lastword $(MAKEFILE_LIST)))config.mk

.DEFAULT_GOAL := all
.PHONY: all

HERE := $(CURDIR:$(ROOT)/%=%)
DIR := $(OUT)/$(HERE)
IMAGE := $(DIR)/pok.elf
CONFIG ?= config.xml

ifndef READY
# Called by hand: the top-level Makefile brings the libraries up to date and
# then builds the project, in the build image unless NATIVE=1.
all:
	@$(MAKE) -C $(ROOT) build DIRS=$(HERE)

else ifeq ($(filter $(BSP),$(if $(BOARDS),$(BOARDS),$(BSP))),)
all:
	@echo "  $(HERE): only for $(BOARDS)"

else
all: $(IMAGE) $(DIR)/GDB_commands

# What an image is made and checked with.
CHECKS := $(addprefix $(SCRIPTS)/,toolchain.py elfcheck.py constructs.py)
LDSCRIPTS := $(ROOT)/jetos/bsps/$(BSP)/ldscripts
DEPLOYMENT = echo "  GEN     $(@:$(ROOT)/%=%)"; mkdir -p $(@D); \
	python3 $(SCRIPTS)/deployment.py

# The directories of headers and the macros of the files of the project: those
# of the partitions and those of the kernel.
SYSPART := $(ROOT)/jetos/syspart
SYSTEM_HEADERS := $(SYSPART)/include $(patsubst %/,%, \
	$(sort $(dir $(wildcard $(SYSPART)/components/*/*.h))))
PARTITION_SETTINGS := $(DIR)/partitions.settings
KERNEL_SETTINGS := $(DIR)/kernel.settings
$(eval $(call KEPT,$(PARTITION_SETTINGS),$(HEADERS_partition) \
	$(SYSTEM_PARTITIONS:%=%: $(SYSTEM_HEADERS))))
$(eval $(call KEPT,$(KERNEL_SETTINGS),$(PARTITIONS): $(HEADERS_kernel) \
	$(KERNEL_DEFINES)))

# The partitions. $(call PARTITION,partition):
# <partition>_OBJECTS  the objects of its C files, then that of deployment.c
# <partition>_LIBS     the libraries that it is linked with: the linker takes
#                      only the objects that the partition uses
PARTITION_LIBS := $(USER_LIBS:%=$(LIB)/lib%.a)
define PARTITION
$(1)_DIRS ?= $(1)/src
$(1)_SOURCES := $$(foreach d,$$($(1)_DIRS),$$(sort $$(wildcard $$(d)/*.c)))
$(1)_NAMES := $$(basename $$(notdir $$($(1)_SOURCES))) deployment
$(1)_OBJECTS := $$(patsubst %,$$(DIR)/$(1)/%.o,$$($(1)_NAMES))
$(1)_LIBS := $$(PARTITION_LIBS)
ifneq ($$(filter $(1),$$(SYSTEM_PARTITIONS)),)
$(1)_SYSTEM := --system
$(1)_HEADERS := $$(SYSTEM_HEADERS)
$(1)_LIBS := $$(LIB)/libsyspart.a $$(PARTITION_LIBS)
endif
ifneq ($$(words $$($(1)_NAMES)),$$(words $$(sort $$($(1)_NAMES))))
$$(error $(HERE)/$(1): two C files have the same name)
endif
$$(eval $$(call KEPT,$$(DIR)/$(1)/contents,$$($(1)_OBJECTS)))

$$(DIR)/$(1)/deployment.c: $(1)/config.xml $$(PARTITION_SETTINGS)
	@$$(DEPLOYMENT) partition --arch=$$(ARCH) $$($(1)_SYSTEM) \
		$$(abspath $$<) $$@
$$(foreach source,$$($(1)_SOURCES) $$(DIR)/$(1)/deployment.c, \
	$$(eval $$(call PARTITION_OBJECT,$(1),$$(source))))

$$(DIR)/$(1)/part.elf: $$($(1)_OBJECTS) $$($(1)_LIBS) \
		$$(LDSCRIPTS)/partition.lds $$(DIR)/$(1)/contents $$(CHECKS)
	@$$(TOOL) link partition -T $$(LDSCRIPTS)/partition.lds -o $$@ \
		$$($(1)_OBJECTS) $$($(1)_LIBS)
$$(DIR)/$(1)/part_stripped.elf: $$(DIR)/$(1)/part.elf
	@$$(TOOL) strip $$< $$@
-include $$(DIR)/$(1)/deployment.c.d $$($(1)_OBJECTS:.o=.d)
endef

# $(call PARTITION_OBJECT,partition,source): the rule of an object. deployment.c
# comes first: deployment.py finds what doesn't agree with config.xml.
define PARTITION_OBJECT
$(DIR)/$(1)/$(basename $(notdir $(2))).o: $(2) $(PARTITION_SETTINGS) \
		$(SCRIPTS)/toolchain.py | $(DIR)/$(1)/deployment.c
	@$$(call COMPILE,partition,$$($(1)_HEADERS))
endef
$(foreach p,$(PARTITIONS),$(eval $(call PARTITION,$(p))))

# The libraries of the kernel. With KERNEL_DEFINES, the project has its own.
ifdef KERNEL_DEFINES
KERNEL_OUT := $(DIR)/own-kernel
else
KERNEL_OUT := $(OUT)
endif
KERNEL := $(KERNEL_LIBS:%=$(KERNEL_OUT)/lib/lib%.a)
ifdef KERNEL_DEFINES
.PHONY: own-kernel
own-kernel:
	+@for d in $(KERNEL_DIRS); do $(MAKE) -C $(ROOT)/$$d READY=1 \
		OUT=$(KERNEL_OUT) DEFINES="$(KERNEL_DEFINES)" || exit 1; done
$(KERNEL): own-kernel
	@:
endif

# The image of the kernel: the archive of the partitions, the libraries of the
# kernel with everything that they have, and the configuration. With COVERAGE=1
# also the code that prints the counters (jetos/kernel/coverage).
OBJECTS := $(DIR)/sizes.o $(DIR)/deployment.o
ifeq ($(COVERAGE),1)
COUNTERS := $(DIR)/coverage.o
endif
$(DIR)/deployment.c: $(CONFIG) $(KERNEL_SETTINGS)
	@$(DEPLOYMENT) kernel --arch=$(ARCH) $(abspath $<) $@ $(PARTITIONS)
$(DIR)/GDB_commands: $(CONFIG) $(KERNEL_SETTINGS)
	@$(DEPLOYMENT) gdb --arch=$(ARCH) $(abspath $<) $@ \
		$(PARTITIONS:%=$(DIR)/%/part.elf)
# The images of the partitions without what isn't loaded, one after another
# (partitions.bin), and their sizes. GDB reads the symbols from the part.elf of
# each partition.
STRIPPED := $(PARTITIONS:%=$(DIR)/%/part_stripped.elf)
$(DIR)/sizes.c: $(STRIPPED) $(KERNEL_SETTINGS)
	@$(DEPLOYMENT) archive $@ $(DIR)/partitions.bin $(STRIPPED)
$(DIR)/sizes.o: $(DIR)/sizes.c $(KERNEL_SETTINGS) $(SCRIPTS)/toolchain.py
	@$(call COMPILE,kernel,,$(KERNEL_DEFINES))
	@$(TOOL) embed $(DIR)/partitions.bin $@
$(DIR)/deployment.o: $(DIR)/deployment.c $(KERNEL_SETTINGS) \
		$(SCRIPTS)/toolchain.py
	@$(call COMPILE,kernel,,$(KERNEL_DEFINES))
$(DIR)/coverage.o: $(ROOT)/jetos/kernel/coverage/coverage.c \
		$(KERNEL_SETTINGS) $(SCRIPTS)/toolchain.py
	@$(call COMPILE,coverage)
$(IMAGE): $(OBJECTS) $(COUNTERS) $(KERNEL) $(LDSCRIPTS)/kernel.lds $(CHECKS)
	@$(TOOL) link kernel -T $(LDSCRIPTS)/kernel.lds -o $@ $(DIR)/sizes.o \
		--whole-archive $(KERNEL) --no-whole-archive \
		$(DIR)/deployment.o $(COUNTERS)
-include $(DIR)/deployment.c.d $(DIR)/GDB_commands.d
-include $(OBJECTS:.o=.d) $(COUNTERS:.o=.d)

endif

# Running the project on the host, whose QEMU and GDB are used.
#   run         in QEMU, with the console in the terminal (Ctrl-A X quits)
#   run-tap     the same with a network card on tap0
#               (misc/scripts/setup-tap_nobr.sh)
#   run-gdb     in QEMU, which waits for GDB on the second serial port
#   debug-gdb   GDB for it, with all partitions (see "Debugging" in README.md)
#   run-stopped in QEMU, which waits for GDB before the first instruction
#   debug       GDB for it: QEMU's own server, which knows no partitions
GDB ?= gdb-multiarch
GDB_PORT ?= 8000
TAP := -netdev tap,id=tap0,ifname=tap0,script=no,downscript=no \
	-device virtio-net-pci,netdev=tap0
.PHONY: run run-tap run-gdb debug-gdb run-stopped debug
run: all
	$(QEMU) -nographic $(QEMU_EXTRA_FLAGS) -kernel $(IMAGE)
run-tap: all
	$(QEMU) -nographic $(TAP) $(QEMU_EXTRA_FLAGS) -kernel $(IMAGE)
run-gdb: all
	$(QEMU) -display none -serial stdio \
		-serial tcp:127.0.0.1:$(GDB_PORT),server=on,wait=on \
		$(QEMU_EXTRA_FLAGS) -kernel $(IMAGE)
debug-gdb:
	$(GDB) $(IMAGE) -ex 'source $(DIR)/GDB_commands' \
		-ex 'target extended-remote 127.0.0.1:$(GDB_PORT)'
run-stopped: all
	$(QEMU) -nographic -S -s $(QEMU_EXTRA_FLAGS) -kernel $(IMAGE)
debug:
	$(GDB) $(IMAGE) -ex 'target remote :1234'
