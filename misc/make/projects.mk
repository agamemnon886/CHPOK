# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# All projects under a directory (examples, tests, benchmark): those of its
# directories, up to three levels deep, that have a Makefile. The Makefile of
# the directory only includes this file.

include $(dir $(lastword $(MAKEFILE_LIST)))config.mk

PROJECTS := $(patsubst %/Makefile,%,$(sort \
	$(wildcard */Makefile */*/Makefile */*/*/Makefile)))

.DEFAULT_GOAL := all
.PHONY: all
all:
	@$(MAKE) -C $(ROOT) build DIRS="$(PROJECTS:%=$(CURDIR:$(ROOT)/%=%)/%)"
