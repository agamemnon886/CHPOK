# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# Builds all tests.
#
# Modified by Kirill Brazhnikov, 2026-12-27: it includes RULES; the tests of
# the hypervisor have Makefiles, too.

SUBDIRS := $(patsubst %/Makefile,%,$(sort $(wildcard */Makefile)))
# The tests of the hypervisor have other tests as virtual machines, and would
# build these at the same time.
LAST := hypervisor

include ../misc/make/RULES
