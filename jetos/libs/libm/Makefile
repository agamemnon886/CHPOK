# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libm.a: the mathematical library, a subprofile of POSIX.1-2024.
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES.

LIBRARY := m
CFLAGS := $(COMMON_CFLAGS) $(LIBS_CFLAGS)
# The format of long double: the 80-bit numbers of the x87 or binary128.
LDBL_x86_64 := ld80
LDBL_arm64 := ld128
LDBL = $(LDBL_$(ARCH))
SOURCES = $(foreach d,. $(ARCH) $(ARCH)/softfloat $(LDBL), \
	$(sort $(wildcard $(d)/*.c)))
PRIVATE = $(ARCH) $(LDBL) .

include ../../../misc/make/RULES
