# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libsyspart.a: the drivers and the network components of system partitions
# (x86_64 only). The NE2000 driver isn't built.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from syspart/Makefile.

NAME := syspart
COMPONENT := user
DRIVERS := pci qemu_vga radeon
COMPONENTS := arinc udp_ip mac virtio arp
SOURCES := $(foreach d,$(DRIVERS:%=drivers/%) $(COMPONENTS:%=components/%), \
	$(sort $(wildcard $(d)/*.c))) pool.c
PRIVATE := include

include ../../misc/make/library.mk
