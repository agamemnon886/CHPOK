# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# Builds the libraries of the hypervisor. misc/make/RULES.hypervisor links them
# with a configuration and the images of its VMs.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the sources of the packages are in
# src/, and those that it shares with JetOS are links in core/.
#
# Modified by Kirill Brazhnikov, 2026-12-27: its core and each of its packages
# are libraries of their own, with a Makefile there (they were one, libhv.a).

include ../misc/make/config.mk

.DEFAULT_GOAL := all
.PHONY: all
all:
	@$(MAKE) -C $(ROOT) library DIR="$(HV_DIRS)"
