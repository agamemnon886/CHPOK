# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libcommon.a: the library that the kernel shares with the hypervisor, for the
# kernel. The hypervisor compiles these files with its own options
# (hypervisor/Makefile).

NAME := common
COMPONENT := kernel
SOURCES := $(sort $(wildcard *.c))

include ../misc/make/library.mk
