# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libcsp_arm64.a: the CPU support package of arm64, with the code that is the
# same on every architecture (csps/common) and that uses its private headers.

NAME := csp_arm64
COMPONENT := kernel
SOURCES := $(sort $(wildcard *.c *.S)) $(sort $(wildcard ../common/*.c))
PRIVATE := .

include ../../../misc/make/library.mk
