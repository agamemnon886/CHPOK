# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libkernel.a: the kernel proper, its GDB server and its monitor. format.c,
# memcpy.c and memset.c are also in the hypervisor, which has links to them.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from kernel/Makefile; it also
# has the files that the hypervisor uses, which had a library of their own
# (common/).

NAME := kernel
COMPONENT := kernel
# No configuration builds the instrumentation (POK_NEEDS_INSTRUMENTATION).
SOURCES := $(filter-out core/instrumentation.c,$(sort $(wildcard core/*.c))) \
	$(sort $(wildcard debug/*.c))

include ../../misc/make/library.mk
