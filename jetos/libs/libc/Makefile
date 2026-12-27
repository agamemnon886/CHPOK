# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libc.a: the C library, a subprofile of POSIX.1-2024.
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES. string/ has files in assembly for each architecture.

LIBRARY := c
CFLAGS := $(COMMON_CFLAGS) $(LIBS_CFLAGS)
SOURCES = $(foreach d,stdio string stdlib ctype time errno locale assert, \
	$(sort $(wildcard $(d)/*.c))) $(sort $(wildcard string/$(ARCH)/*.S)) \
	setjmp/$(ARCH).S

include ../../../misc/make/RULES
