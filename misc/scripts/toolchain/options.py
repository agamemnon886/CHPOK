# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
#
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
#
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
# "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
# LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
# A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
# HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
# SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
# LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
# DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
# THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
# (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#
# The options of the compiler, of the assembler and of the linker, for each
# component of JetOS and of the hypervisor, and the version of LLVM that they
# are for. toolchain.py runs the tools with them.
#
# The options are written here and nowhere else: a Makefile can't add one. So no
# option of the -ffast-math family, no -mfpmath=, no processor of the build
# machine (-march=native) and no optimization can get into the build unnoticed.
# README.md ("Building") has a table of them.
#
# Modified by Kirill Brazhnikov, 2026-12-26: these options were in toolchain.py.
# They are lists with one option after the other now. They haven't changed.

import os
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from common import settings

HELP = '''\
Usage: misc/scripts/toolchain/toolchain.py uses this file; it isn't run by
itself.

It has the options of the compiler and of the linker for each component, and the
version of LLVM that they are for.

How to see the options in a build, from the top-level directory:

    make V=1 mutex
'''

# The release of LLVM that the images are built and tested with. misc/docker/
# Dockerfile installs it, and the build stops with any other one.
LLVM_VERSION = '23.1.8'


# ----------------------------------------------------------------------------
# The options of all C files
# ----------------------------------------------------------------------------

# The target of the C and assembly files, for each architecture: a bare-metal
# triple, and the processor, the code model and the ABI by their names, so that
# nothing is left to a default. The atomic operations of arm64 are instructions,
# not calls of a run-time library, and no instruction is added for the
# protection of branches (endbr64 on x86_64, PAC and BTI on arm64).
TARGET = {
    'x86_64': [
        '--target=x86_64-unknown-none-elf',
        '-march=x86-64',
        '-mtune=generic',
        '-mcmodel=small',
        '-fcf-protection=none',
    ],
    'arm64': [
        '--target=aarch64-unknown-none-elf',
        '-mcpu=cortex-a53',
        '-mtune=cortex-a53',
        '-mabi=aapcs',
        '-mcmodel=small',
        '-mno-outline-atomics',
        '-mbranch-protection=none',
    ],
}

# The language: C17 for all code, with no other extensions than those that have
# a reserved name (__asm__, __attribute__, ...), and every warning is an error.
# __DATE__, __TIME__ and arrays of variable length are errors, too. The code is
# freestanding: no header of the compiler or of the build machine is found, and
# no function is taken for the one of the standard library that has its name.
LANGUAGE = [
    '-std=c17',
    '-pedantic-errors',
    '-Wall',
    '-Wextra',
    '-Werror',
    '-Wdate-time',
    '-Wvla',
    '-ffreestanding',
    '-fno-builtin',
    '-nostdinc',
]

# The layout of the data that the C standard leaves to the implementation. A
# plain char is signed on both architectures (the default of arm64 is unsigned).
DATA_LAYOUT = [
    '-fsigned-char',
    '-fno-short-enums',
    '-fno-short-wchar',
    '-fsigned-bitfields',
]

# The generated code follows the source: no optimization, every call is a call
# that returns, every function has a frame, and a switch is made of comparisons
# and branches instead of a table of addresses.
CODE = [
    '-O0',
    '-fno-inline',
    '-fno-optimize-sibling-calls',
    '-fno-omit-frame-pointer',
    '-mno-omit-leaf-frame-pointer',
    '-fno-jump-tables',
]

# What the compiler must not take for granted: that an address which is used
# isn't null ...
KEEP_NULL_CHECKS = '-fno-delete-null-pointer-checks'
# ... that pointers to different types point to different objects, and that a
# signed operation doesn't overflow (it wraps).
SEMANTICS = [
    '-fno-strict-aliasing',
    '-fwrapv',
    KEEP_NULL_CHECKS,
]

# Floating-point operations are those of the source, in its order: a*b+c isn't
# joined into one operation, and nothing of the -ffast-math family is on.
FLOATING_POINT = [
    '-ffp-contract=off',
    '-fno-fast-math',
    '-fsigned-zeros',
    '-fno-associative-math',
    '-fno-reciprocal-math',
]

# Nothing is added that the source doesn't ask for: no tables for exceptions, no
# checks of the stack, no indirection for code that can be moved, no sections
# for the linker's optimizations. An object that is defined twice is an error.
NOTHING_HIDDEN = [
    '-fno-common',
    '-fno-exceptions',
    '-fno-rtti',
    '-fno-use-cxa-atexit',
    '-fno-stack-protector',
    '-fno-pic',
    '-fno-pie',
    '-fno-asynchronous-unwind-tables',
    '-fno-unwind-tables',
    '-fno-addrsig',
]

# The debug information, which isn't loaded. It has /src instead of the real
# name of the top-level directory. The Makefiles give the sources by their
# absolute names, so the directory of the compilation doesn't matter: the debug
# information always has the same one.
DEBUG = [
    '-g',
    '-gdwarf-5',
    '-ffile-prefix-map=' + settings.ROOT + '/=' + settings.MAPPED_ROOT + '/',
    '-ffile-compilation-dir=' + settings.MAPPED_ROOT,
]

# The compiler writes the stack that each function uses next to its object, into
# a file .su. misc/scripts/stack_usage works out from the machine code what a
# whole image needs of its stacks.
STACK_USAGE = [
    '-fstack-usage',
]

# The compiler writes the names of the headers that a file includes next to its
# object, into a file .d. make compiles the file again when one of them changes,
# and the check for constructs (check_files() in toolchain.py) reads them.
HEADERS = [
    '-MMD',
    '-MP',
]


# ----------------------------------------------------------------------------
# What is different for each component
# ----------------------------------------------------------------------------

# The components:
#
#   kernel        the kernel, with its CSP and its BSP
#   hypervisor    the hypervisor, with its CSP and its BSP
#   user          the libraries of the partitions: libpok and syspart
#   partition     the partitions themselves
#   coverage      jetos/kernel/coverage/coverage.c, which is linked into the
#                 kernel with COVERAGE=1
COMPONENTS = ['kernel', 'hypervisor', 'user', 'partition', 'coverage']

# Those that run in the mode of the kernel or of the hypervisor. The others run
# in user mode.
PRIVILEGED_COMPONENTS = ['kernel', 'hypervisor', 'coverage']

# The options of the privileged components. The kernel and the hypervisor don't
# save the floating-point registers on entry, so they must not use them. On
# x86_64, their interrupts are taken on the same stack, so there is no red zone.
# On arm64, the early boot code runs with the MMU off, where unaligned accesses
# fault.
PRIVILEGED = {
    'x86_64': ['-mgeneral-regs-only', '-mno-red-zone'],
    'arm64': ['-mgeneral-regs-only', '-mstrict-align'],
}

# The options of the other components. Their floating-point operations keep the
# rounding direction and the exceptions that the environment asks for (without
# -ffp-model=strict, clang computes constant expressions itself). They are
# computed in the format of their type (FLT_EVAL_METHOD is 0). FLOATING_POINT
# refines this model, so it comes after these options.
USER = [
    '-ffp-model=strict',
    '-ffp-eval-method=source',
]

# The most bytes of the stack that a function itself may use: one that uses more
# is an error. The largest frames are 288 bytes in the kernel, 1568 in the
# libraries (powl() of arm64) and 2184 in the partitions (tests/libm); the main
# process of a partition has 8192 for all its functions together.
FRAME_LIMIT = {
    'kernel': 512,
    'hypervisor': 512,
    'coverage': 512,
    'user': 2048,
    'partition': 4096,
}

# The same for all components with SANITIZE=1 and COVERAGE=1, whose checks and
# counters make the frames up to ten times as large.
FRAME_LIMIT_TESTING = 4096

# The macros that all C code of a component is compiled with. __JETOS_KERNEL__
# tells the shared headers that they are compiled for the kernel (<errno.h> then
# has no errno: only libpok defines it). __STDC_NO_COMPLEX__ and
# __STDC_NO_THREADS__ tell the partitions that their C library provides neither
# <complex.h> nor <threads.h>; the compiler doesn't define them by itself.
MACROS = {
    'kernel': ['__JETOS_KERNEL__'],
    'hypervisor': [],
    'user': ['__STDC_NO_COMPLEX__=1', '__STDC_NO_THREADS__=1'],
    'partition': ['__STDC_NO_COMPLEX__=1', '__STDC_NO_THREADS__=1'],
    'coverage': ['__JETOS_KERNEL__'],
}

# One more macro of the kernel with SANITIZE=1 and COVERAGE=1: its functions
# need larger stacks then (<asp/arch.h>).
LARGE_STACKS = 'KERNEL_STACK_SIZE_DEFAULT=32768'


# ----------------------------------------------------------------------------
# The builds for testing
# ----------------------------------------------------------------------------

# SANITIZE=1: the C code checks for undefined behaviour (signed overflow,
# shifts, bounds, null and misaligned pointers, conversions of floating-point
# numbers, ...). A failed check executes a trapping instruction (ud2 on x86_64,
# brk on arm64), which the kernel reports as an exception of the kernel or of
# the partition: there is no run-time library to print a message. The code grows
# by about three times. This is a build for testing only, not the one that is
# delivered. With -fwrapv, the group "undefined" has no check of signed
# overflow, which is asked for by its name.
SANITIZE = [
    '-fsanitize=undefined',
    '-fsanitize=signed-integer-overflow',
    '-fsanitize-trap=undefined',
]

# COVERAGE=1: the code of the kernel and of the libraries counts how often each
# part of it runs, and notes how the conditions of each decision come out
# (MC/DC). The counters are raised with atomic operations: an interrupt between
# reading and writing a counter would lose counts. This is a build for measuring
# only, not the one that is delivered.
COVERAGE = [
    '-fprofile-instr-generate',
    '-fcoverage-mapping',
    '-fcoverage-mcdc',
    '-fprofile-update=atomic',
]

# The components that have these counters.
COUNTED_COMPONENTS = ['kernel', 'user']


# ----------------------------------------------------------------------------
# Assembly files and images
# ----------------------------------------------------------------------------

# The options of an assembly file, after those of TARGET and before those of
# DEBUG.
ASSEMBLY = [
    '-Wall',
    '-Wextra',
    '-Werror',
    '-nostdinc',
]

# And after those of DEBUG. The files have no section .note.GNU-stack, without
# which a linker may take the stack to be executable.
ASSEMBLER = [
    '-Wa,--fatal-warnings',
    '-Wa,--noexecstack',
]

# What the linker calls the two architectures.
EMULATION = {
    'x86_64': 'elf_x86_64',
    'arm64': 'aarch64elf',
}

# The options of an image (pok.elf, part.elf, hv.elf). toolchain.py calls the
# linker directly, never through the compiler, so that it adds no file and no
# library. It changes no instruction (--no-relax). The linker scripts give every
# segment and the place of every section: a section that they don't name is an
# error (--orphan-handling=error). The map of the image, which is written next
# to it, also has the objects that use each symbol (--cref).
IMAGE = [
    '-static',
    '-nostdlib',
    '--no-pie',
    '--no-relax',
    '-z', 'norelro',
    '-z', 'noexecstack',
    '-z', 'max-page-size=4096',
    '--build-id=none',
    '--orphan-handling=error',
    '--fatal-warnings',
    '--cref',
]

# COVERAGE=1: the calls of these functions of the kernel go through functions of
# jetos/kernel/coverage/coverage.c, which adds up and prints the counters. So
# the objects of the kernel are the same as without it.
COVERAGE_IMAGE = [
    '--wrap=pok_sched_start',
    '--wrap=jet_loader_elf_load',
    '--wrap=jet_console_write',
    '--wrap=jet_on_tick',
    '--wrap=pok_fatal',
]


# ----------------------------------------------------------------------------
# What toolchain.py calls
# ----------------------------------------------------------------------------

# Returns the options of the C files of a component.
#
#   component    one of COMPONENTS
#   arch         x86_64 or arm64
#   sanitize     whether this is the build of SANITIZE=1
#   coverage     whether this is the build of COVERAGE=1
def c_options(component, arch, sanitize, coverage):
    # The operator + makes a new list with the elements of both.
    options = TARGET[arch]
    if component in PRIVILEGED_COMPONENTS:
        options = options + PRIVILEGED[arch]
    else:
        options = options + USER
    options = options + LANGUAGE + DATA_LAYOUT + CODE + SEMANTICS
    options = options + FLOATING_POINT + NOTHING_HIDDEN + DEBUG + STACK_USAGE

    limit = FRAME_LIMIT[component]
    if sanitize or coverage:
        limit = FRAME_LIMIT_TESTING
    options = options + ['-Wframe-larger-than=%d' % limit]

    if sanitize:
        # Without this option, null is an address like any other for the check
        # of what is added to a pointer.
        options.remove(KEEP_NULL_CHECKS)
        options = options + SANITIZE
    if coverage and component in COUNTED_COMPONENTS:
        options = options + COVERAGE
    return options


# Returns the macros of the C files of a component. The parameters are those of
# c_options().
def macros(component, sanitize, coverage):
    if component == 'kernel' and (sanitize or coverage):
        return MACROS[component] + [LARGE_STACKS]
    return MACROS[component]


# Returns the options of the assembly files.
def assembly_options(arch):
    return TARGET[arch] + ASSEMBLY + DEBUG + ASSEMBLER


# Returns the options of the linker for an image.
#
#   arch        x86_64 or arm64
#   coverage    whether this is the image of the kernel in the build of
#               COVERAGE=1
#   script      the linker script
#   image       the name of the image
def link_options(arch, coverage, script, image):
    options = ['-m', EMULATION[arch], '-T', script] + IMAGE
    options = options + ['-Map=' + image + '.map']
    if coverage:
        options = options + COVERAGE_IMAGE
    return options


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
