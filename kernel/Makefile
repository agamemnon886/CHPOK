# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libkernel.a: the kernel proper and its GDB server and monitor.

NAME := kernel
COMPONENT := kernel
# No configuration builds the instrumentation (POK_NEEDS_INSTRUMENTATION).
SOURCES := $(filter-out core/instrumentation.c,$(sort $(wildcard core/*.c))) \
	$(sort $(wildcard debug/*.c))

include ../misc/make/library.mk
