# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# Builds the examples of the hypervisor: configurations, each with its virtual
# machines.

SUBDIRS := $(patsubst %/Makefile,%,$(sort $(wildcard */Makefile)))
# One after the other: two of them may have the same virtual machine, whose
# project they would build at the same time.
.NOTPARALLEL:

include ../../misc/make/RULES
