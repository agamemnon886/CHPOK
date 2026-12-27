# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libcore.a: what the other libraries and a partition need to run on the kernel:
# the system calls, the start of the partition, its memory.
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES.

LIBRARY := core
CFLAGS := $(COMMON_CFLAGS) $(LIBS_CFLAGS)
SOURCES = $(sort $(wildcard $(ARCH)/*.c)) $(sort $(wildcard *.c))

include ../../../misc/make/RULES
