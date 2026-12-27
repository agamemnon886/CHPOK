# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libcsp_common.a: the code of the CPU support packages that is the same on
# every architecture. It uses the private headers of the package of the
# architecture.

LIBRARY := csp_common
CFLAGS := $(COMMON_CFLAGS) $(JETOS_CFLAGS)
SOURCES := $(sort $(wildcard src/*.c))
PRIVATE = ../$(ARCH)/include/private

include ../../../misc/make/RULES
