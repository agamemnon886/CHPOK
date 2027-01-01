# Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libkernel.a: the kernel proper, its GDB server and its monitor, and its file
# systems. format.c is also in the hypervisor, which has a link to it.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from kernel/Makefile; it also
# has the files that the hypervisor uses, which had a library of their own
# (common/).
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES. memcpy(), memmove() and memset() are in the packages of the processors.
#
# Modified by Kirill Brazhnikov, 2027-01-01: the file systems (fs/).

LIBRARY := kernel
CFLAGS := $(COMMON_CFLAGS) $(JETOS_CFLAGS)
# No configuration builds the instrumentation (POK_NEEDS_INSTRUMENTATION).
SOURCES := $(filter-out core/instrumentation.c,$(sort $(wildcard core/*.c))) \
	$(sort $(wildcard debug/*.c)) $(sort $(wildcard fs/*.c))

include ../../misc/make/RULES
