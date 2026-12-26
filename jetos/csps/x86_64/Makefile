# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libcsp_x86_64.a: the CPU support package of x86_64, with the code that is the
# same on every architecture (csps/common) and that uses its private headers.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from
# kernel/csps/x86_64/Makefile; the sources are in src/, the private headers in
# include/private/.

NAME := csp_x86_64
COMPONENT := kernel
SOURCES := $(sort $(wildcard src/*.c src/*.S)) \
	$(sort $(wildcard ../common/src/*.c))
PRIVATE := include/private

include ../../../misc/make/library.mk
