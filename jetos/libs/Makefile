# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# Builds the libraries of the partitions, together called libpok.

include ../../misc/make/config.mk

.DEFAULT_GOAL := all
.PHONY: all
all:
	@$(MAKE) -C $(ROOT) library DIR="$(USER_LIBS:%=jetos/libs/lib%)"
