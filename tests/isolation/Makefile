# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).

# P3 uses I/O ports, which only x86_64 has.
PARTITIONS = P1 P2 $(if $(filter x86_64-qemu,$(BSP)),P3)
CFLAGS := $(COMMON_CFLAGS) $(PARTITION_CFLAGS)
CONFIG = config-$(BSP).xml

include ../../misc/make/RULES
