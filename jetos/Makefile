# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# Builds JetOS: the kernel with its packages, the libraries of the partitions,
# and the examples. The benchmarks are only built by "make benchmarks" in the
# top-level directory.

# syspart is only for x86_64.
SUBDIRS = kernel csps bsps libs $(if $(filter x86_64,$(ARCH)),syspart) examples
# The examples are linked with what all others make.
LAST := examples

include ../misc/make/RULES
