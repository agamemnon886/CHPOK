# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libhv_core.a: the hypervisor proper. format.c, which it shares with JetOS, is a
# link to the one in jetos/kernel/core.
#
# Modified by Kirill Brazhnikov, 2026-12-27: memcpy() and memset() are in the
# packages of the processors.

LIBRARY := hv_core
CFLAGS := $(COMMON_CFLAGS) $(HV_CFLAGS)
SOURCES := $(sort $(wildcard *.c))

include ../../misc/make/RULES
