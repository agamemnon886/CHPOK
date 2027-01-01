# Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# libc.a: the C library, a subprofile of POSIX.1-2024.
#
# Modified by Kirill Brazhnikov, 2026-12-27: CFLAGS has the options; it includes
# RULES. string/ has files in assembly for each architecture.
#
# Modified by Kirill Brazhnikov, 2026-12-30: pthread/, the threads of a POSIX
# partition.
#
# Modified by Kirill Brazhnikov, 2026-12-31: semaphore/, their semaphores,
# signal/, their signals (with a file in assembly for each architecture), and
# unistd/, the ID of the process and pause().
#
# Modified by Kirill Brazhnikov, 2027-01-01: file/, the descriptors and the
# shared memory objects. network/, the sockets and their addresses. unistd/ has
# gethostname(). mqueue/, the message queues.

LIBRARY := c
CFLAGS := $(COMMON_CFLAGS) $(LIBS_CFLAGS)
SOURCES = $(foreach d,stdio string stdlib ctype time errno locale assert \
	pthread semaphore signal unistd file network mqueue, \
	$(sort $(wildcard $(d)/*.c))) \
	$(sort $(wildcard string/$(ARCH)/*.S)) setjmp/$(ARCH).S \
	signal/entry_$(ARCH).S

include ../../../misc/make/RULES
