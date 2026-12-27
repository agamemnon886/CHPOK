# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libhv_csp_common.a: the code of the CPU support packages that is the same
# on every architecture.

LIBRARY := hv_csp_common
CFLAGS := $(COMMON_CFLAGS) $(HV_CFLAGS)
SOURCES := $(sort $(wildcard src/*.c))

include ../../../misc/make/RULES
