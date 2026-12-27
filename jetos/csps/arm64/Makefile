# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libcsp_arm64.a: the CPU support package of arm64.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from
# kernel/csps/arm64/Makefile; the sources are in src/, the private headers in
# include/private/.
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES; csps/common is a library of its own.

LIBRARY := csp_arm64
CFLAGS := $(COMMON_CFLAGS) $(JETOS_CFLAGS)
SOURCES := $(sort $(wildcard src/*.c src/*.S))
PRIVATE := include/private

include ../../../misc/make/RULES
