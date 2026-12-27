# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from
# examples/syspart-network-queue-nc/Makefile; the comments name the files by
# their new places.
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES.

PARTITIONS := P1 P2
CFLAGS := $(COMMON_CFLAGS) $(PARTITION_CFLAGS)
P2_DIRS := P2/src P2/components-glue
SYSTEM_PARTITIONS := P2
# The drivers of jetos/syspart/ are only for x86_64.
BOARDS := x86_64-qemu

include ../../../misc/make/RULES
