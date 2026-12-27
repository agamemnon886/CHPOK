# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libhv_csp_x86_64.a: the CPU support package of x86_64.

LIBRARY := hv_csp_x86_64
CFLAGS := $(COMMON_CFLAGS) $(HV_CFLAGS)
SOURCES := $(sort $(wildcard src/*.c)) $(sort $(wildcard src/*.S))

include ../../../misc/make/RULES
