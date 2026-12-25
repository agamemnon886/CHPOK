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
# The toolchain of JetOS and of the hypervisor, for misc/SConscript and
# hypervisor/SConstruct: the pinned version of LLVM, the names of its tools,
# the options of each component, and the check of every command that the
# build runs.
#
# The options are an allow-list. The options of each command of the compiler,
# of the linker and of the other LLVM tools must be exactly those of its
# component, in their order; only what names files and defines macros (-I, -D,
# -include, -o, the sources) is free. A command with an option added, missing
# or changed (also by the flags of a project) stops the build, and so does a
# command of another compiler or linker. So no option of the -ffast-math
# family, no -mfpmath=, no processor of the build machine (-march=native) and
# no optimization can get into the build unnoticed.
#
# Modified by Kirill Brazhnikov, 2026-12-25: every option is given by its name
# (C17, the layout of data, the generated code, ...), and the sources by their
# absolute names. Every C file is checked for the constructs that JetOS doesn't
# use (misc/constructs.py), and the machine code of an image after its link
# (misc/elfcheck.py); it shows with -h and --help, and when it is run, what it
# is for; coverage=1 measures the coverage of the product's code, not of the
# tests' (the component partition), and links tests/coverage/coverage.c, which
# prints the counters, into the image of the kernel. A function that needs too
# much of its stack is an error (FRAME_LIMIT).

import os
import re
import shlex
import subprocess
import sys

import constructs
import elfcheck

HELP = '''\
Usage: misc/SConscript and hypervisor/SConstruct import this module; it isn't
run by itself.

It has the version of LLVM and the options of every part of the code, and checks
every command of the build. See "Building" in README.md.

How to build, from the top-level directory (make help shows the rest):

    make mutex
'''

# The release that the images are built and tested with (misc/docker/
# Dockerfile installs it); the build stops with any other one.
LLVM_VERSION = '23.1.8'

CC = 'clang'
LINK = 'ld.lld'
AR = 'llvm-ar'
RANLIB = 'llvm-ranlib'
OBJCOPY = 'llvm-objcopy'
OBJDUMP = 'llvm-objdump'

# The root of the source tree, and the name that stands for it in the objects:
# in the names of the files that __FILE__ gives and that the debug information
# has. The objects then don't depend on the place of the source tree. GDB gets
# the real name from the GDB_commands of the build (set substitute-path).
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAPPED_ROOT = '/jetos'

# The target of the C and assembly files: a bare-metal triple, and the
# processor, the code model and the ABI by their names, so that nothing is left
# to a default. The atomic operations of arm64 are instructions, not calls of a
# run-time library, and no instruction is added for the protection of branches
# (endbr64 on x86_64, PAC and BTI on arm64).
TARGET = {
    'x86_64': '--target=x86_64-unknown-none-elf -march=x86-64 -mtune=generic'
              ' -mcmodel=small -fcf-protection=none',
    'arm64': '--target=aarch64-unknown-none-elf -mcpu=cortex-a53'
             ' -mtune=cortex-a53 -mabi=aapcs -mcmodel=small'
             ' -mno-outline-atomics -mbranch-protection=none',
}

# The language: C17 for all code, with no other extensions than those that have
# a reserved name (__asm__, __attribute__, ...), and every warning is an error.
# The code is freestanding: no header of the compiler or of the build machine is
# found, and no function is taken for the one of the standard library that has
# its name. __DATE__, __TIME__ and arrays of variable length are errors.
LANGUAGE = ('-std=c17 -pedantic-errors -Wall -Wextra -Werror -Wdate-time -Wvla'
            ' -ffreestanding -fno-builtin -nostdinc')

# The layout of the data that the C standard leaves to the implementation. A
# plain char is signed on both architectures (the default of arm64 is
# unsigned).
DATA_LAYOUT = ('-fsigned-char -fno-short-enums -fno-short-wchar'
               ' -fsigned-bitfields')

# The generated code follows the source: no optimization, every call is a call
# that returns, every function has a frame, and a switch is made of comparisons
# and branches instead of a table of addresses.
CODE = ('-O0 -fno-inline -fno-optimize-sibling-calls -fno-omit-frame-pointer'
        ' -mno-omit-leaf-frame-pointer -fno-jump-tables')

# What the compiler must not take for granted: that pointers to different types
# point to different objects, that a signed operation doesn't overflow (it
# wraps), and that an address which is used isn't null. SANITIZE leaves the last
# one out: with it, null is an address like any other for the check of what is
# added to a pointer.
KEEP_NULL_CHECKS = '-fno-delete-null-pointer-checks'
SEMANTICS = '-fno-strict-aliasing -fwrapv ' + KEEP_NULL_CHECKS

# Floating-point operations are those of the source, in its order: a*b+c isn't
# joined into one operation, and nothing of the -ffast-math family is on.
FLOATING_POINT = ('-ffp-contract=off -fno-fast-math -fsigned-zeros'
                  ' -fno-associative-math -fno-reciprocal-math')

# Nothing is added that the source doesn't ask for: no tables for exceptions, no
# checks of the stack, no indirection for code that can be moved, no sections
# for the linker's optimizations. An object that is defined twice is an error.
NOTHING_HIDDEN = ('-fno-common -fno-exceptions -fno-rtti -fno-use-cxa-atexit'
                  ' -fno-stack-protector -fno-pic -fno-pie'
                  ' -fno-asynchronous-unwind-tables -fno-unwind-tables'
                  ' -fno-addrsig')

# The debug information, which isn't loaded. The sources are given by their
# absolute names, so the directory of the compilation doesn't matter: it is
# always the same one.
DEBUG = ('-g -gdwarf-5 -ffile-prefix-map=%s/=%s/ -ffile-compilation-dir=%s'
         % (ROOT, MAPPED_ROOT, MAPPED_ROOT))

# The stack that each function uses is written next to its object (.su). What a
# whole image needs of its stacks, misc/stack_usage.py works out.
STACK_USAGE = '-fstack-usage'

# The most bytes of the stack that a function itself may use, by the components
# (see COMPONENTS): one that uses more is an error. The largest frames are 288
# bytes in the kernel, 1568 in the libraries (powl() of arm64) and 2184 in the
# partitions (tests/libm); the main process of a partition has 8192 for all its
# functions together. The checks of sanitize=1 and the counters of coverage=1
# make the frames up to ten times as large.
FRAME_LIMIT = {'kernel': 512, 'hypervisor': 512, 'coverage': 512,
               'user': 2048, 'partition': 4096}
FRAME_LIMIT_TESTING = 4096

# The options of every C file, after TARGET and those of its component.
C_COMMON = ' '.join((LANGUAGE, DATA_LAYOUT, CODE, SEMANTICS, FLOATING_POINT,
                     NOTHING_HIDDEN, DEBUG, STACK_USAGE))

# The options of every assembly file. They have no .note.GNU-stack section,
# without which a linker may take the stack to be executable.
ASM_COMMON = ('-Wall -Wextra -Werror -nostdinc ' + DEBUG +
              ' -Wa,--fatal-warnings -Wa,--noexecstack')

# Code that runs in the kernel's or in the hypervisor's mode doesn't save the
# floating-point registers on entry, so it must not use them. On x86_64 its
# interrupts are taken on the same stack, so there is no red zone; on arm64
# the early boot code runs with the MMU off, where unaligned accesses fault.
PRIVILEGED = {
    'x86_64': '-mgeneral-regs-only -mno-red-zone',
    'arm64': '-mgeneral-regs-only -mstrict-align',
}

# The options of each component, before C_COMMON (whose FLOATING_POINT refines
# the model). The floating-point operations of the partitions (user: libpok and
# syspart; partition: the partitions themselves) keep the rounding direction and
# the exceptions that the environment asks for: -ffp-model=strict, without which
# clang computes constant expressions itself. They are computed in the format of
# their type (FLT_EVAL_METHOD is 0). coverage: tests/coverage/coverage.c, which
# is linked into the kernel with coverage=1.
USER = dict.fromkeys(TARGET, '-ffp-model=strict -ffp-eval-method=source')
COMPONENTS = {
    'kernel': PRIVILEGED,
    'hypervisor': PRIVILEGED,
    'user': USER,
    'partition': USER,
    'coverage': PRIVILEGED,
}

# sanitize=1: the C code checks for undefined behaviour (signed overflow,
# shifts, bounds, null and misaligned pointers, conversions of floating-point
# numbers, ...). A failed check executes a trapping instruction (ud2 on
# x86_64, brk on arm64), which the kernel reports as an exception of the
# kernel or of the partition: there is no run-time library to print a
# message. The code grows by about three times; a build for testing only, not
# the one that is delivered. With -fwrapv, the group undefined has no check of
# signed overflow, which is asked for by its name.
SANITIZE = ('-fsanitize=undefined -fsanitize=signed-integer-overflow'
            ' -fsanitize-trap=undefined')

# coverage=1: the code of the kernel and of the libraries counts how often each
# part of it runs, and notes how the conditions of each decision come out
# (MC/DC). The counters are raised with atomic operations: an interrupt between
# reading and writing a counter would lose counts. A build for measuring only,
# not the one that is delivered.
COVERAGE = ('-fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc'
            ' -fprofile-update=atomic')
NOT_COUNTED = ('partition', 'coverage')

EMULATION = {
    'x86_64': 'elf_x86_64',
    'arm64': 'aarch64elf',
}

# The options of an image (pok.elf, part.elf, hv.elf), after -m and -T. The
# linker is called directly, never through the compiler, so that it adds no
# file and no library. It changes no instruction (--no-relax). Every segment
# is given by the linker scripts, and so is the place of every section: one that
# they don't name is an error (--orphan-handling=error). The map of the image,
# with the objects that use each symbol (--cref), is written next to it.
LINK_IMAGE = ('-static -nostdlib --no-pie --no-relax -z norelro'
              ' -z noexecstack -z max-page-size=4096 --build-id=none'
              ' --orphan-handling=error --fatal-warnings --cref')

# coverage=1: the calls of these functions of the kernel go through functions of
# tests/coverage/coverage.c, which adds up and prints the counters. So the
# objects of the kernel are the same with and without it.
COVERAGE_LINK = ('--wrap=pok_sched_start --wrap=jet_loader_elf_load'
                 ' --wrap=jet_console_write --wrap=jet_on_tick'
                 ' --wrap=pok_fatal')

# The check of the machine code of an image after its link. Every image depends
# on it: they are all linked and checked again when it changes.
IMAGE_CHECK = os.path.join(ROOT, 'misc', 'elfcheck.py')

# The options that name a file or define a macro: with their value in the
# next word, or in the same word.
FREE_WITH_VALUE = ('-I', '-D', '-include', '-o')
FREE_PREFIXES = ('-I', '-D')

# The compilers, linkers and binary tools that the build must not run.
FOREIGN_TOOLS = re.compile(
    r'(.*-)?(gcc|g\+\+|cc|c\+\+|cpp|clang\+\+|as|ld|ld\.bfd|ld\.gold|lld|ar|'
    r'ranlib|objcopy|strip)(-[0-9.]+)?$')


def c_flags(component, arch, sanitize=False, coverage=False):
    """The options of the C files of a component."""
    limit = (FRAME_LIMIT_TESTING if sanitize or coverage
             else FRAME_LIMIT[component])
    flags = ' '.join((TARGET[arch], COMPONENTS[component][arch], C_COMMON,
                      '-Wframe-larger-than=%d' % limit))
    if sanitize:
        flags = flags.replace(' ' + KEEP_NULL_CHECKS, '') + ' ' + SANITIZE
    if coverage and component not in NOT_COUNTED:
        flags += ' ' + COVERAGE
    return flags


def asm_flags(arch):
    """The options of the assembly files."""
    return TARGET[arch] + ' ' + ASM_COMMON


def link_flags(arch, script=None, output='${TARGET}'):
    """The options of the linker: for an image with its script and its name
    (by default, the target of the command of SCons), or without a script for a
    relocatable object (.lo)."""
    if script is None:
        return '-m %s -r' % EMULATION[arch]
    return '-m %s -T %s %s -Map=%s.map' % (EMULATION[arch], script, LINK_IMAGE,
                                           output)


def name_sources(command):
    """The command of SCons with its sources by their absolute names, as DEBUG
    needs them."""
    return command.replace('$SOURCES', '${SOURCES.abspath}')


def check_version(path=None):
    """Stops the build unless the compiler and the linker found on the path
    are those of LLVM_VERSION."""
    for tool, pattern in ((CC, r'clang version (\S+)'), (LINK, r'LLD (\S+)')):
        try:
            text = subprocess.run([tool, '--version'], check=True,
                                  stdout=subprocess.PIPE,
                                  env=dict(os.environ, PATH=path)
                                  if path else None).stdout.decode()
        except (OSError, subprocess.CalledProcessError) as e:
            sys.exit('toolchain: %s cannot be run: %s' % (tool, e))
        found = re.search(pattern, text)
        if found is None or found.group(1) != LLVM_VERSION:
            sys.exit('toolchain: %s is not of LLVM %s, which JetOS is built '
                     'with: %s' % (tool, LLVM_VERSION, text.split('\n')[0]))


class CommandError(Exception):
    """A command that the allow-list doesn't have."""


class SourceError(Exception):
    """A source with constructs that JetOS doesn't use."""


class CodeError(Exception):
    """An image whose machine code isn't the one that the options ask for."""


def split_command(words):
    """Splits the words of a command after the name of the tool: its options
    (without the free ones), its files and its output."""
    options, files, output = [], [], None
    words = iter(words)
    for word in words:
        if word in FREE_WITH_VALUE:
            value = next(words, None)
            if word == '-o':
                output = value
        elif word.startswith(FREE_PREFIXES):
            pass
        elif word.startswith('-'):
            options.append(word)
        else:
            # A word that isn't an option: a file, or the value of the option
            # before it (-m elf_x86_64, -T script, -z norelro).
            if options and options[-1] in ('-m', '-T', '-z'):
                options.append(word)
            else:
                files.append(word)
    return options, files, output


def include_options(words):
    """The directories of headers (-I) of a command of the compiler, and the
    headers that it includes before the source (-include)."""
    directories, headers = [], []
    words = iter(words)
    for word in words:
        if word == '-I':
            directories.append(next(words, ''))
        elif word == '-include':
            headers.append(next(words, ''))
        elif word.startswith('-I'):
            directories.append(word[len('-I'):])
    return directories, headers


class Checker:
    """Runs the commands of the build (SPAWN of an Environment of SCons)
    after checking them against the options of this module, and the C files
    that they compile for the constructs that JetOS doesn't use. After the link
    of an image, checks its machine code.

    arch, sanitize and coverage are those of the build; component(path) names
    the component of COMPONENTS that an object file belongs to; scripts are the
    linker scripts of the images, the first one that of the kernel; spawn runs a
    command."""

    def __init__(self, arch, sanitize, component, scripts, spawn,
                 coverage=False):
        self.arch = arch
        self.sanitize = sanitize
        self.coverage = coverage
        self.component = component
        self.scripts = scripts
        self.spawn = spawn
        self.sources = constructs.Sources(ROOT)

    def __call__(self, shell, escape, command, args, env):
        try:
            words = shlex.split(' '.join(args))
            self.check(words)
            status = self.spawn(shell, escape, command, args, env)
            if status == 0:
                self.check_result(words)
            return status
        except CommandError as e:
            sys.stderr.write('toolchain: %s\ntoolchain: in the command: %s\n'
                             % (e, ' '.join(args)))
            return 1
        except SourceError as e:
            sys.stderr.write('toolchain: constructs that JetOS doesn\'t use '
                             '(misc/constructs.py):\n%s\n' % e)
            return 1
        except (CodeError, elfcheck.ImageError) as e:
            sys.stderr.write('toolchain: the machine code of an image isn\'t '
                             'the expected one (misc/elfcheck.py):\n%s\n' % e)
            return 1

    def check_result(self, words):
        """Raises CodeError for an image that the linker has just made and
        that isn't as it should be."""
        if words and os.path.basename(words[0]) == LINK:
            options, _, output = split_command(words[1:])
            if '-T' in options:
                found = elfcheck.check(output, ROOT, MAPPED_ROOT, LLVM_VERSION,
                                       self.sanitize, self.coverage)
                if found:
                    raise CodeError('\n'.join('%s: %s' % (output, m)
                                              for m in found))

    def check(self, words):
        """Raises CommandError for a command that isn't allowed, and
        SourceError for a C file that isn't."""
        if not words:
            return
        tool = os.path.basename(words[0])
        if tool == CC:
            self.check_compiler(words[1:])
        elif tool == LINK:
            self.check_linker(words[1:])
        elif tool == OBJCOPY:
            self.check_objcopy(words[1:])
        elif tool in (AR, RANLIB):
            options = split_command(words[1:])[0]
            if options:
                raise CommandError('%s takes no options: %s'
                                   % (tool, ' '.join(options)))
        elif FOREIGN_TOOLS.match(tool):
            raise CommandError('%s is not a tool of this build' % tool)

    def check_compiler(self, words):
        options, files, output = split_command(words)
        if output is None or len(files) != 1:
            raise CommandError('one source and one object are expected')
        if options.count('-c') != 1:
            raise CommandError('only -c is allowed: %s calls the linker'
                               % CC)
        options.remove('-c')
        if not files[0].startswith(ROOT + os.sep):
            raise CommandError('%s is not the absolute name of a file of %s'
                               % (files[0], ROOT))
        if files[0].endswith('.S'):
            what, wanted = 'assembly', asm_flags(self.arch)
        elif files[0].endswith('.c'):
            what = self.component(os.path.abspath(output))
            wanted = c_flags(what, self.arch, self.sanitize, self.coverage)
        else:
            raise CommandError('%s is not a C or assembly file' % files[0])
        compare(what, options, wanted.split())
        if files[0].endswith('.c'):
            found = self.sources.check(files[0], *include_options(words))
            if found:
                raise SourceError('\n'.join(found))

    def check_linker(self, words):
        options, _, output = split_command(words)
        if output is None:
            raise CommandError('an output file is expected')
        script = None
        if '-T' in options:
            script = options[options.index('-T') + 1]
            if os.path.abspath(script) not in [os.path.abspath(s)
                                               for s in self.scripts]:
                raise CommandError('%s is not a linker script of this build'
                                   % script)
        wanted = link_flags(self.arch, script, output)
        if (self.coverage and script is not None
                and os.path.abspath(script) == os.path.abspath(
                    self.scripts[0])):
            wanted += ' ' + COVERAGE_LINK
        compare('image' if script else 'relocatable object', options,
                wanted.split())

    @staticmethod
    def check_objcopy(words):
        """Either strips an image for the archive of the partitions, or adds
        that archive to an object."""
        if words[:1] == ['--strip-all'] and len(words) == 3:
            return
        if (len(words) == 5 and words[0] == '--add-section' and
                words[1].startswith(ARCHIVE_SECTION + '=') and
                words[2:4] == ['--set-section-flags', ARCHIVE_FLAGS]):
            return
        raise CommandError('this use of %s is not expected' % OBJCOPY)


# The section of the kernel's image that holds the images of the partitions
# (kernel.lds), and its flags: without them, the linker would leave it out of
# the image.
ARCHIVE_SECTION = '.archive2'
ARCHIVE_FLAGS = ARCHIVE_SECTION + '=alloc,load,contents,data'


def compare(what, options, wanted):
    """Raises CommandError unless the options are those wanted."""
    if options == wanted:
        return
    extra = [o for o in options if o not in wanted]
    missing = [o for o in wanted if o not in options]
    raise CommandError(
        'the options of the %s code are not those of misc/toolchain.py%s%s%s'
        % (what,
           '; added: ' + ' '.join(extra) if extra else '',
           '; missing: ' + ' '.join(missing) if missing else '',
           '' if extra or missing else '; they are repeated or in another '
                                       'order'))


# This module isn't run: whoever does it sees what it is for.
if __name__ == '__main__':
    asked = bool({'-h', '--help'}.intersection(sys.argv))
    print(HELP, end='', file=sys.stdout if asked else sys.stderr)
    sys.exit(0 if asked else 2)
