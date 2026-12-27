# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libhv_core.a: the hypervisor proper. The files that it shares with JetOS are
# links to those in jetos/kernel/core.

LIBRARY := hv_core
CFLAGS := $(COMMON_CFLAGS) $(HV_CFLAGS)
SOURCES := $(sort $(wildcard *.c))

include ../../misc/make/RULES
