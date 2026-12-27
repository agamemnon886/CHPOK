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
# A static library, lib/lib$(NAME).a of the build. Its Makefile sets
#
#   NAME       the name of the library
#   COMPONENT  what its files are compiled as: kernel, hypervisor or user
#              (misc/scripts/toolchain)
#   SOURCES    its C and assembly files, in the order that they have in the
#              library
#   PRIVATE    directories of headers that only this library may include
#
# and includes this file. SOURCES and PRIVATE are named from the directory of
# the Makefile, and may use the variables of config.mk (SOURCES = ... $(ARCH)).
# DEFINES are macros for all files (see KERNEL_DEFINES in project.mk).
#
# Modified by Kirill Brazhnikov, 2026-12-26: the name of an object may have that
# of the package of its source in front, but not src.
#
# Modified by Kirill Brazhnikov, 2026-12-27: everything is built in Docker.

include $(dir $(lastword $(MAKEFILE_LIST)))config.mk

.DEFAULT_GOAL := all
.PHONY: all

ifndef READY
# Called by hand: the top-level Makefile does it, in the build image.
all:
	@$(MAKE) -C $(ROOT) library DIR=$(CURDIR:$(ROOT)/%=%)
else

SOURCES := $(SOURCES)
LIBRARY := $(LIB)/lib$(NAME).a
OBJECTS_DIR := $(OUT)/$(CURDIR:$(ROOT)/%=%)

# $(call OBJECT,source): the object of a source. The names of the objects in a
# library have to differ, so if two sources have the same name, the name of
# their directory, or for a directory src of the one that it is in, is in front
# of it (common_gdb.o).
NAMES := $(basename $(notdir $(SOURCES)))
NAME_OF = $(basename $(notdir $(1)))
DIRECTORY_OF = $(notdir $(patsubst %/src,%,$(patsubst %/,%, \
	$(dir $(abspath $(1))))))
TWICE = $(filter-out 1,$(words $(filter $(NAME_OF),$(NAMES))))
OBJECT_NAME = $(if $(TWICE),$(DIRECTORY_OF)_)$(NAME_OF).o
OBJECT = $(OBJECTS_DIR)/$(subst ./,,$(subst ../,,$(dir $(1))))$(OBJECT_NAME)
OBJECTS := $(foreach source,$(SOURCES),$(call OBJECT,$(source)))

all: $(LIBRARY)

# The directories of headers and the macros of the files, and the objects of the
# library.
SETTINGS := $(OBJECTS_DIR)/$(NAME).settings
CONTENTS := $(OBJECTS_DIR)/$(NAME).contents
$(eval $(call KEPT,$(SETTINGS),$(PRIVATE) $(HEADERS_$(COMPONENT)) $(DEFINES)))
$(eval $(call KEPT,$(CONTENTS),$(OBJECTS)))

define OBJECT_RULE
$(call OBJECT,$(1)): $(1) $(SETTINGS) $(TOOLCHAIN)
	@$$(call COMPILE,$(COMPONENT),$$(abspath $$(PRIVATE)),$$(DEFINES))
endef
$(foreach source,$(SOURCES),$(eval $(call OBJECT_RULE,$(source))))

$(LIBRARY): $(OBJECTS) $(CONTENTS) $(SCRIPTS)/check_source/constructs.py
	@$(TOOL) ar $(COMPONENT) $@ $(OBJECTS)

# The headers of each object (HEADERS in misc/scripts/toolchain).
-include $(OBJECTS:.o=.d)

endif
