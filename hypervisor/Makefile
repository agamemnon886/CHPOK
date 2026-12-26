# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libhv.a: the hypervisor. misc/make/hypervisor.mk links it with a configuration
# and the images of its VMs.

NAME := hv
COMPONENT := hypervisor
CSP = csps/$(ARCH)
SOURCES = $(sort $(wildcard core/*.c)) $(sort $(wildcard $(CSP)/*.c)) \
	$(sort $(wildcard $(CSP)/*.S)) $(sort $(wildcard csps/common/*.c)) \
	$(sort $(wildcard bsps/$(BSP)/*.c)) \
	$(addprefix ../common/,format.c memcpy.c memset.c)

include ../misc/make/library.mk
