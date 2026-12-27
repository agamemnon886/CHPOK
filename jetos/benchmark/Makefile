# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# Builds all benchmarks.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from benchmark/Makefile.
#
# Modified by Kirill Brazhnikov, 2026-12-27: it includes RULES; the groups of
# benchmarks have Makefiles, too.

SUBDIRS := $(patsubst %/Makefile,%,$(sort $(wildcard */Makefile)))

include ../../misc/make/RULES
