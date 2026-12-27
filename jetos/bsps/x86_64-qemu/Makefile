# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libbsp_x86_64-qemu.a: the board support package of x86_64-qemu.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from
# kernel/bsps/x86_64-qemu/Makefile; the sources are in src/, the private headers
# in include/private/.
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES.

LIBRARY := bsp_x86_64-qemu
CFLAGS := $(COMMON_CFLAGS) $(JETOS_CFLAGS)
SOURCES := $(sort $(wildcard src/*.c src/*.S))
PRIVATE := include/private

include ../../../misc/make/RULES
