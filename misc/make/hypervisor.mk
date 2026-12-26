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
# The hypervisor with its virtual machines, hv.elf: libhv.a (hypervisor/), and
# what hypervisor/scripts/hvconfig.py makes of a configuration and of the images
# of its VMs. The top-level Makefile first builds the library and the images,
# and then calls this file for the configuration CONFIG (make hv).
#
# Modified by Kirill Brazhnikov, 2026-12-26: the directories of the new source
# tree.

include $(dir $(lastword $(MAKEFILE_LIST)))config.mk

.DEFAULT_GOAL := all
.PHONY: all

CONFIG_PATH := $(abspath $(CONFIG))
DIR := $(OUT)/$(patsubst $(ROOT)/%/,%,$(dir $(CONFIG_PATH)))
IMAGE := $(DIR)/hv.elf
HYPERVISOR := $(ROOT)/hypervisor
LDSCRIPT := $(HYPERVISOR)/bsps/$(BSP)/ldscripts/hv.lds
CHECKS := $(addprefix $(SCRIPTS)/,toolchain.py elfcheck.py constructs.py) \
	$(HYPERVISOR)/scripts/hvcrc.py

all: $(IMAGE)

# hvconfig.py writes only the files that have changed, and into generated.d what
# they depend on. The time of the file generated is that of its last run.
GENERATED := $(DIR)/generated
$(GENERATED): $(CONFIG_PATH)
	@echo "  GEN     $(@:$(ROOT)/%=%)"
	@python3 $(HYPERVISOR)/scripts/hvconfig.py --bsp $(BSP) \
		--build $(OUT) $< $(@D)
	@touch $@
$(DIR)/hv_config.c $(DIR)/hv_images.S $(wildcard $(DIR)/*.bin): $(GENERATED)
	@:
-include $(GENERATED).d

# hv_images.S includes the images of the VMs, and on arm64 their device trees.
$(DIR)/hv_config.o: $(DIR)/hv_config.c $(SCRIPTS)/toolchain.py
	@$(call COMPILE,hypervisor)
$(DIR)/hv_images.o: $(DIR)/hv_images.S $(wildcard $(DIR)/*.bin) \
		$(SCRIPTS)/toolchain.py
	@$(call COMPILE,hypervisor)
-include $(DIR)/hv_config.d $(DIR)/hv_images.d

# hvcrc.py writes the CRC of the image into it.
OBJECTS := $(DIR)/hv_config.o $(DIR)/hv_images.o
$(IMAGE): $(OBJECTS) $(LIB)/libhv.a $(LDSCRIPT) $(CHECKS)
	@$(TOOL) link hypervisor -T $(LDSCRIPT) -o $@ \
		--whole-archive $(LIB)/libhv.a --no-whole-archive $(OBJECTS)
	@python3 $(HYPERVISOR)/scripts/hvcrc.py $@
