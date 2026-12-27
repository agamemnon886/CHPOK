# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# Builds the hypervisor: its libraries, and the examples, which are
# configurations with virtual machines.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the sources of the packages are in
# src/, and those that it shares with JetOS are links in core/.
#
# Modified by Kirill Brazhnikov, 2026-12-27: its core and each of its packages
# are libraries of their own, with a Makefile there (they were one, libhv.a). It
# includes RULES; the examples have Makefiles, too.

SUBDIRS := core csps bsps examples
# The examples are linked with what all others make.
LAST := examples

include ../misc/make/RULES
