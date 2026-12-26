# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libc.a: the C library, a subprofile of POSIX.1-2024.

NAME := c
COMPONENT := user
SOURCES = $(foreach d,stdio string stdlib ctype time errno locale assert, \
	$(sort $(wildcard $(d)/*.c))) setjmp/$(ARCH).S

include ../../../misc/make/library.mk
