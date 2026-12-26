# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libbsp_arm64-qemu.a: the board support package of arm64-qemu.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from
# kernel/bsps/arm64-qemu/Makefile; the sources are in src/.

NAME := bsp_arm64-qemu
COMPONENT := kernel
SOURCES := $(sort $(wildcard src/*.c src/*.S))

include ../../../misc/make/library.mk
