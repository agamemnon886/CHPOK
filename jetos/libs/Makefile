# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libpok.a: the library of the partitions, with the ARINC 653 APEX
# (libarinc653), its core (libcore), the C library (libc) and the mathematical
# library (libm).
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from libpok/Makefile;
# syscall.c of each architecture is in libcore.

NAME := pok
COMPONENT := user
LIBC := stdio string stdlib ctype time errno locale
# The format of long double: the 80-bit numbers of the x87 or binary128.
LDBL_x86_64 := ld80
LDBL_arm64 := ld128
LIBM = libm libm/$(ARCH) libm/$(ARCH)/softfloat libm/$(LDBL_$(ARCH))
SOURCES = $(foreach d,libcore/$(ARCH) libarinc653 libcore $(LIBC:%=libc/%), \
	$(sort $(wildcard $(d)/*.c))) libc/setjmp/$(ARCH).S \
	$(sort $(wildcard libc/assert/*.c)) \
	$(foreach d,$(LIBM),$(sort $(wildcard $(d)/*.c)))

include ../../misc/make/library.mk

# The headers of the mathematical library itself.
$(OBJECTS_DIR)/libm/%: PRIVATE := libm/$(ARCH) libm/$(LDBL_$(ARCH)) libm
