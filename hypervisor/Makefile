# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libhv.a: the hypervisor. misc/make/hypervisor.mk links it with a configuration
# and the images of its VMs. The files that it shares with JetOS are links to
# those in jetos/.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the sources of the packages are in
# src/, and those that it shares with JetOS are links in core/.

NAME := hv
COMPONENT := hypervisor
CSP = csps/$(ARCH)
SOURCES = $(sort $(wildcard core/*.c)) $(sort $(wildcard $(CSP)/src/*.c)) \
	$(sort $(wildcard $(CSP)/src/*.S)) \
	$(sort $(wildcard csps/common/src/*.c)) \
	$(sort $(wildcard bsps/$(BSP)/src/*.c))

include ../misc/make/library.mk
