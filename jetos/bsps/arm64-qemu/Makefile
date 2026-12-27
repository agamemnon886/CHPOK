# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libbsp_arm64-qemu.a: the board support package of arm64-qemu.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from
# kernel/bsps/arm64-qemu/Makefile; the sources are in src/.
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES.

LIBRARY := bsp_arm64-qemu
CFLAGS := $(COMMON_CFLAGS) $(JETOS_CFLAGS)
SOURCES := $(sort $(wildcard src/*.c src/*.S))

include ../../../misc/make/RULES
