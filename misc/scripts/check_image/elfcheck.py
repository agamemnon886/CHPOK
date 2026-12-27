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
# Checks the machine code of an image (pok.elf, part.elf, hv.elf) and writes
# down what a review of the machine code against the source needs.
#
# The build runs it after every link of an image (misc/make/RULES.project,
# RULES.partition and RULES.hypervisor). It stops unless
# - the image has only the sections and the one segment of its linker script,
#   and no undefined symbol: check_file();
# - every file that is linked into it is of the source tree, and its code was
#   compiled by the LLVM of the top-level Makefile (LLVM_VERSION) from the
#   sources of the source tree as they are (the debug information has their
#   checksums): check_origin();
# - the memory of the kernel is large enough for its image and for what it takes
#   when it starts: check_memory();
# - every byte of the code belongs to a function or to an object in the code, or
#   fills the space between two of them: check_bytes();
# - the machine code is the one that the options of the top-level Makefile
#   (COMMON_CFLAGS, ...) ask for: check_function().
#
# The other files of this directory do the rest of the work:
#
#   image.py         reads the image, with linker_map.py and library.py
#   debug_info.py    reads the names and the checksums of the sources
#   processors.py    has what the instructions of the processors look like
#   report.py        writes the report, <image>.objcode, and the listing,
#                    <image>.lst (make objlist)
#
# To check an image by hand, see misc/scripts/check_image/elfcheck.py --help.
#
# Modified by Kirill Brazhnikov, 2026-12-25: the images of COVERAGE=1 have
# sections of their own.
#
# Modified by Kirill Brazhnikov, 2026-12-26: defined_twice() finds symbols that
# two libraries define; the images are linked in the top-level directory. Each
# library is read only once (a copy for each of its objects took up to 1 GB);
# moved from misc/elfcheck.py; a source that is a link has the name of its file;
# the scripts are in directories by their purpose, and leave no compiled scripts
# (__pycache__) there; written anew in simple steps with comments, for readers
# who know C better than Python, in seven files and common/elf_file.py.
#
# Modified by Kirill Brazhnikov, 2026-12-27: with the option --libraries, it can
# also be started for the check of defined_twice(). The version of LLVM and the
# options are in the top-level Makefile. check_memory(): if the memory of the
# kernel was too small, only the kernel noticed it, when it started. The memory
# of the kernel has the output buffer of the console.

import hashlib
import os
import re
import shutil
import struct
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from check_image import debug_info
from check_image import library
from check_image import report
from check_image.image import TOOLS, read_image
from common import command_line
from common import elf_file
from common import settings
from common.elf_file import ImageError

LLVM_VERSION = settings.llvm_version()

HELP = '''\
Usage: python3 misc/scripts/check_image/elfcheck.py [--list]
               [--sanitize | --coverage] IMAGE...
       python3 misc/scripts/check_image/elfcheck.py --libraries LIBRARY...
       python3 misc/scripts/check_image/elfcheck.py -h | --help

Checks the machine code of images that are built (pok.elf, part.elf, hv.elf),
as the build does after every link, and writes the report of each image next to
it (IMAGE.objcode). See "The machine code" in README.md.

Options:
  --list       also write the machine code under the lines of its source
               (IMAGE.lst); make objlist does it for many images
  --sanitize   the images were built with SANITIZE=1
  --coverage   the images were built with COVERAGE=1
  --libraries  check libraries instead, those that are linked into one image, as
               the build does before the link: no two may define the same symbol
  -h, --help   show this help

How to run it, from the top-level directory, for the image of make mutex:

    docker run --rm --user $(id -u):$(id -g) -v "$PWD:$PWD" -w "$PWD" \\
        chpok-build python3 misc/scripts/check_image/elfcheck.py \\
        build/x86_64-qemu/jetos/examples/mutex/pok.elf

The build image (chpok-build) has the tools that it needs, llvm-objdump and
llvm-symbolizer of LLVM %s. With them on the PATH, it runs without Docker:

    python3 misc/scripts/check_image/elfcheck.py \\
        build/x86_64-qemu/jetos/examples/mutex/pok.elf

Exit status: 0 if every image is as it should be, or the libraries are, 1 if not
(the messages say why), 2 if nothing was checked.
''' % LLVM_VERSION


# ----------------------------------------------------------------------------
# The exceptions
# ----------------------------------------------------------------------------
#
# These three tables say where a rule doesn't apply: they name the functions
# that do on purpose what is forbidden elsewhere. A new entry needs an approval.

# Functions of C with a jump to an address that is computed, by their sources.
INDIRECT_JUMPS = {
    # The benchmark of the instruction cache jumps from one line of the cache
    # to the next one, in inline assembly.
    'jetos/benchmark/HW_Specific/CACHES/ICACHE_PRIVATE/P1/src/'
    'icache_flood_x86_64.h': ['asm_cache_flood'],
    'jetos/benchmark/HW_Specific/CACHES/ICACHE_PRIVATE/P1/src/'
    'icache_flood_aarch64.h': ['asm_cache_flood'],
}

# Functions of the kernel that use floating-point registers, by their sources.
FLOATING_POINT = {
    # The kernel saves and restores the registers of the partitions.
    'jetos/csps/x86_64/src/space.c': ['ja_fp_save', 'ja_fp_restore'],
    'jetos/csps/arm64/src/fp.S': ['ja_fp_save', 'ja_fp_restore', 'ja_fp_init'],
}

# The routines that a routine leads to with an address that nothing in the image
# shows. The report would say that nothing leads to them.
LEADS_TO = {
    # The hypervisor copies the start code of the other processors to the low
    # memory. There, it jumps to the place of the next routine in the copy.
    'hv_ap_trampoline': ['ap_protected_mode'],
}


# ----------------------------------------------------------------------------
# What an image has to have
# ----------------------------------------------------------------------------

# The sections of the linker scripts that are loaded.
LOADED = ['.text', '.rodata', '.hv_crc', '.data', '.bss']

# Those that aren't loaded: the debug information, the symbols, and the names of
# the symbols and of the sections.
# Examples: .debug_info    .symtab    .shstrtab
NOT_LOADED = re.compile(r'\.debug_\w+|\.(sym|str|shstr)tab')

# The sections that the linker makes itself: the constants and the texts of all
# files, each one only once.
# Examples: .rodata.cst16    .rodata.str1.1
MERGED = re.compile(r'\.rodata\.(cst|str)[\d.]+')

# With COVERAGE=1, the code names this symbol of LLVM's run-time library, which
# isn't linked.
COVERAGE_SYMBOL = '__llvm_profile_runtime'

# With COVERAGE=1, the description of a function in a header has a symbol that
# starts with this. Every file that includes the header has the same one, and
# the linker keeps one of them.
COVERAGE_RECORD = '__covrec_'

# The option -fsanitize=function (SANITIZE=1) puts eight bytes before each
# function: a mark and a checksum of its type, which a call through a pointer
# compares. \Z is the end of the bytes.
# Example: fe ca 05 c1 12 34 56 78
TYPE_OF_FUNCTION = re.compile(rb'\xfe\xca\x05\xc1.{4}\Z', re.DOTALL)

# The most instructions that saving the frame pointer takes at the start of a
# function: on arm64, one or two for the frame, and one for each of the other
# registers that a large frame needs.
FRAME_LENGTH = 10

# How the names of the images of partitions end. The others run in the mode of
# the kernel or of the hypervisor.
PARTITION = 'part.elf'

# How the names of the images of the kernel end.
KERNEL = 'pok.elf'

# The structure jet_kernel_memory_t (<asp/deployment.h>): five numbers with 64
# bits, tables, stacks, messages, console and end.
KERNEL_MEMORY = struct.Struct('<QQQQQ')

# The size of a page. The heap of the kernel begins with a new one.
PAGE_SIZE = 4096

# How the names of assembly files end.
ASSEMBLY = '.S'


# ----------------------------------------------------------------------------
# Checking an image, and the libraries of one
# ----------------------------------------------------------------------------

# Checks an image. If it is as it should be, its report is written.
#
#   path            the name of the image. The current directory has to be the
#                   top-level directory, in which it was linked
#   sanitize        whether it was built with SANITIZE=1
#   coverage        whether it was built with COVERAGE=1
#   with_listing    whether its listing is written, too
#   returns         the messages about it: an empty list if all is well
def check(path, sanitize, coverage, with_listing):
    # If the check fails, no report of an older image is left.
    if os.path.exists(path + report.REPORT_SUFFIX):
        os.remove(path + report.REPORT_SUFFIX)

    try:
        image = read_image(path)
        messages = check_file(image, coverage)
        if os.path.basename(path) == KERNEL:
            messages.extend(check_memory(image.elf))
        messages.extend(check_origin(image))
        messages.extend(check_bytes(image, sanitize))
        for function in image.functions:
            messages.extend(check_function(image, function,
                                           sanitize or coverage))
    except ImageError as error:
        return [str(error)]
    except (struct.error, LookupError, ValueError) as error:
        # The numbers in a damaged file lead to places that don't exist: this is
        # how Python says it.
        return ['it is damaged, or a file that it is made of: %s' % error]

    if len(messages) == 0:
        report.write_report(image, LEADS_TO)
        if with_listing:
            report.write_listing(image)
    return messages


# Finds the symbols that more than one object of some libraries defines: the
# linker would take one of them and say nothing.
#
#   paths      the names of the libraries
#   returns    the messages about them
def defined_twice(paths):
    # The libraries that define a symbol, by its name.
    places = {}
    for path in paths:
        for symbol in library.defined_symbols(path):
            if symbol.startswith(COVERAGE_RECORD):
                continue
            if symbol not in places:
                places[symbol] = []
            places[symbol].append(os.path.basename(path))

    messages = []
    for symbol in sorted(places):
        if len(places[symbol]) > 1:
            messages.append('%s: in %s' % (symbol,
                                           ' and '.join(places[symbol])))
    return messages


# ----------------------------------------------------------------------------
# The checks. Each one returns the list of its messages
# ----------------------------------------------------------------------------

# Checks the parts of the file: the image has those of the linker script and no
# others.
def check_file(image, coverage):
    messages = []
    if image.elf.type != elf_file.ET_EXEC:
        messages.append('it isn\'t an executable file')
    if image.elf.segment_types != [elf_file.PT_LOAD]:
        messages.append('it has not exactly one segment, which is loaded')

    # The first section and the first symbol of an ELF file are always empty:
    # [1:] is the list without them.
    for section in image.elf.sections[1:]:
        if not is_expected(section, coverage):
            messages.append('the section %s is not expected' % section.name)
    for symbol in image.elf.symbols[1:]:
        if symbol.section == elf_file.SHN_UNDEF:
            if not (coverage and symbol.name == COVERAGE_SYMBOL):
                messages.append('the symbol %s is not defined' % symbol.name)

    if image.function_at(image.elf.entry) is None:
        messages.append('it doesn\'t start in a function')
    return messages


# Tells whether an image may have a section.
def is_expected(section, coverage):
    if section.flags & elf_file.SHF_ALLOC != 0:
        if section.name in LOADED:
            return True
        return coverage and section.name in elf_file.COVERAGE_LOADED
    if NOT_LOADED.fullmatch(section.name) is not None:
        return True
    return coverage and section.name in elf_file.COVERAGE_NOT_LOADED


# Returns the address of a symbol.
def address_of(elf, name):
    for symbol in elf.symbols:
        if symbol.name == name:
            return symbol.value
    raise ImageError('it has no symbol %s' % name)


# Reads what the kernel takes from its heap when it starts: deployment.c has
# worked it out for the configuration.
#
#   returns    the five numbers of jet_kernel_memory, in bytes: for the page
#              tables, for the stacks, for the messages of the ports and for the
#              output buffer of the console, and the address where the memory of
#              the partitions begins
def read_kernel_memory(elf):
    address = address_of(elf, 'jet_kernel_memory')
    for section in elf.sections:
        if section.address <= address < section.address + section.size:
            data = elf.contents(section)[address - section.address:]
            return KERNEL_MEMORY.unpack_from(data)
    raise ImageError('jet_kernel_memory is in no section')


# Checks that the image of the kernel, which has those of the partitions in it,
# and the heap behind it fit in front of the memory of the partitions. With
# COVERAGE=1, the kernel needs more, for the sums of the counters: this isn't
# checked.
def check_memory(elf):
    tables, stacks, messages, console, end = read_kernel_memory(elf)

    # The first page of the image, and the first one behind it. The operator //
    # of Python is the division of integers, / in C.
    start = address_of(elf, '__pok_begin') // PAGE_SIZE * PAGE_SIZE
    heap = (address_of(elf, '__pok_end') + PAGE_SIZE - 1) // PAGE_SIZE
    heap = heap * PAGE_SIZE
    needed = heap + tables + stacks + messages + console
    if needed <= end:
        return []
    return ['the kernel has %d KiB of memory, %d bytes too few. Its image, '
            'with those of the partitions, takes %d KiB, the page tables take '
            '%d KiB, the stacks %d KiB, the messages of the ports %d KiB and '
            'the console %d KiB'
            % ((end - start) // 1024, needed - end, (heap - start) // 1024,
               tables // 1024, stacks // 1024, messages // 1024,
               console // 1024)]


# Checks where the code comes from: from files of the source tree, which the
# LLVM of the build has compiled as they are now.
def check_origin(image):
    messages = []
    for file in image.inputs:
        if not os.path.abspath(file.name).startswith(settings.ROOT + '/'):
            messages.append('%s is not a file of the source tree' % file.name)
    for name in sorted(image.made_by_linker):
        if (MERGED.fullmatch(name) is None
                and NOT_LOADED.fullmatch(name) is None):
            messages.append('the linker added the section %s' % name)

    version = 'clang version %s ' % LLVM_VERSION
    for unit in debug_info.read_compile_units(image.elf):
        if not unit.compiler.startswith(version):
            messages.append('%s was compiled by %s' % (unit.source,
                                                       unit.compiler))

    checksums = debug_info.read_sources(image.elf)
    for name in sorted(checksums):
        source = image.source_name(name)
        if source is None:
            messages.append('%s is not a source of the source tree' % name)
        elif checksums[name] is not None:
            with open(os.path.join(settings.ROOT, source), 'rb') as file:
                checksum = hashlib.md5(file.read()).digest()
            if checksum != checksums[name]:
                messages.append('%s has changed since it was compiled'
                                % source)
    return messages


# Checks that every byte of the code belongs to a function or to an object in
# the code, or fills the space between two of them.
def check_bytes(image, sanitize):
    messages = []
    for section in image.elf.sections:
        if section.flags & elf_file.SHF_EXECINSTR == 0:
            continue
        section_end = section.address + section.size

        # The first address of each function and object, and that after it.
        parts = []
        for symbol in image.elf.symbols:
            if (symbol.type in (elf_file.STT_FUNC, elf_file.STT_OBJECT)
                    and section.address <= symbol.value < section_end):
                parts.append((symbol.value, symbol.value + symbol.size))
        parts.sort()
        # The end of the section, so that the space before it is checked, too.
        parts.append((section_end, section_end))

        code = image.elf.contents(section)
        # The address after all parts that the loop has already seen.
        end = section.address
        for first, last in parts:
            if first > end:
                space = code[end - section.address:first - section.address]
                if sanitize:
                    # Without the eight bytes before the next function.
                    space = TYPE_OF_FUNCTION.sub(b'', space)
                if image.processor.padding.fullmatch(space) is None:
                    messages.append('the code from 0x%x to 0x%x belongs to no '
                                    'function' % (end, first))
            end = max(end, last)
    return messages


# Checks the machine code of a function against the options of the top-level
# Makefile:
# - every instruction is from a line of the source (-g), or it only moves a
#   value between the registers and the frame or goes on in the function;
# - no instruction that the processor doesn't have (-march, -mcpu) or that only
#   a protection of branches needs (-fcf-protection=none,
#   -mbranch-protection=none), no product and sum joined into one operation
#   (-ffp-contract=off), and no choice between two numbers that are both
#   computed (clang does that for constant expressions in c ? a : b, with the
#   floating-point exceptions of both);
# - in the kernel and the hypervisor, no floating-point or SIMD register
#   (-mgeneral-regs-only);
# - in C, no data in the code, a frame at the start of each function
#   (-fno-omit-frame-pointer), no jump to another function in place of a call
#   (-fno-optimize-sibling-calls), and no jump to an address that is computed
#   (-fno-jump-tables).
#
#   instrumented    whether the code has the checks of SANITIZE=1 or the
#                   counters of COVERAGE=1, which have no line of the source
def check_function(image, function, instrumented):
    processor = image.processor
    source = image.source_name(function.source)
    if source is None:
        return ['%s() has no source' % function.name]

    # What this function may have.
    is_assembly = source.endswith(ASSEMBLY)
    may_jump = (is_assembly
                or function.name in INDIRECT_JUMPS.get(source, []))
    may_use_floating_point = (
        os.path.basename(image.path) == PARTITION
        or function.name in FLOATING_POINT.get(source, []))

    messages = []
    if not is_assembly:
        where = '%s() (%s): ' % (function.name, source)
        if len(function.data) > 0:
            messages.append(where + 'data in the code')
        if not has_frame(processor, function):
            messages.append(where + 'it has no frame')

    for instruction in function.code:
        text = instruction.text
        reasons = []
        if instruction.line == 0 and not instrumented:
            if is_assembly or processor.added.fullmatch(text) is None:
                reasons.append('it has no line of the source')
        if processor.excluded.match(text) is not None:
            reasons.append('the options exclude this instruction')
        if (not may_use_floating_point
                and processor.floating_point.match(text) is not None):
            reasons.append('the floating-point registers belong to the '
                           'partitions')
        if (not may_jump
                and processor.indirect_jump.match(text) is not None):
            reasons.append('a jump to an address that is computed')
        if not is_assembly and processor.jump.match(text) is not None:
            target = instruction.target
            if (target is None or target < function.start
                    or target >= function.end):
                reasons.append('a jump out of the function')
        for reason in reasons:
            messages.append('%s() (%s:%d): 0x%x: %s: %s'
                            % (function.name, source, instruction.line,
                               instruction.address, text, reason))
    return messages


# Tells whether a function of C starts with the instructions that save the frame
# pointer and set it.
def has_frame(processor, function):
    text = ''
    # The first instructions, or all of them if there are fewer.
    for instruction in function.code[:FRAME_LENGTH]:
        text = text + instruction.text + '; '
    return processor.frame.match(text) is not None


# ----------------------------------------------------------------------------
# The start: checking images or libraries by hand
# ----------------------------------------------------------------------------

# Checks libraries that are linked into one image: the option --libraries.
#
#   paths      the names of the libraries
#   returns    the exit status
def check_libraries(paths):
    if len(paths) == 0:
        sys.stderr.write('elfcheck: no library (see '
                         'misc/scripts/check_image/elfcheck.py --help)\n')
        return 2
    try:
        messages = defined_twice(paths)
    except (ImageError, OSError) as error:
        # It isn't a library, or it can't be read.
        sys.stderr.write('elfcheck: %s\n' % error)
        return 2
    if len(messages) > 0:
        sys.stderr.write('symbols that are defined twice in the libraries:\n')
        for message in messages:
            sys.stderr.write(message + '\n')
        return 1
    return 0


# Checks images or libraries, as HELP says.
#
#   arguments    the words after the name of the script
#   returns      the exit status
def main(arguments):
    # The other options are only for images.
    if arguments[0] == '--libraries':
        return check_libraries(arguments[1:])

    sanitize = False
    coverage = False
    with_listing = False
    paths = []
    problem = None
    for argument in arguments:
        if argument == '--sanitize':
            sanitize = True
        elif argument == '--coverage':
            coverage = True
        elif argument == '--list':
            with_listing = True
        elif argument.startswith('-'):
            problem = 'unknown option %s' % argument
        else:
            # abspath() gives the whole name of a file, which is also right
            # after the current directory has changed.
            paths.append(os.path.abspath(argument))

    if problem is None and len(paths) == 0:
        problem = 'no image: build it first'
    for tool in TOOLS:
        # which() looks for a program as the shell does.
        if problem is None and shutil.which(tool) is None:
            problem = '%s isn\'t found: run it in the build image' % tool
    if problem is not None:
        sys.stderr.write('elfcheck: %s (see '
                         'misc/scripts/check_image/elfcheck.py --help)\n'
                         % problem)
        return 2

    os.chdir(settings.ROOT)
    status = 0
    for path in paths:
        try:
            messages = check(path, sanitize, coverage, with_listing)
        except OSError as error:
            # A file can't be read or written.
            messages = [str(error)]
        for message in messages:
            sys.stderr.write('%s: %s\n' % (path, message))
        if len(messages) > 0:
            status = 1
        elif with_listing:
            print(os.path.relpath(path) + report.LISTING_SUFFIX)
    return status


if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    sys.exit(main(sys.argv[1:]))
