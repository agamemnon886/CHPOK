# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from
# examples/pure-arinc653-buffer-2-partitions/Makefile.
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES.

PARTITIONS := P1 P2
CFLAGS := $(COMMON_CFLAGS) $(PARTITION_CFLAGS)
# The kernel waits for GDB before it starts the partitions (README.md).
KERNEL_DEFINES := POK_NEEDS_WAIT_FOR_GDB

include ../../../misc/make/RULES
