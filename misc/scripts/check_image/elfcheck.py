#!/usr/bin/env python3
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
# misc/scripts/toolchain/toolchain.py runs it after every link of an image. The
# build stops unless
# - the image has only the sections and the one segment of its linker script,
#   and no undefined symbol;
# - every file that is linked into it is of the source tree, and its code was
#   compiled by the LLVM of misc/scripts/toolchain from the sources of the
#   source tree as they are (the debug information has their checksums);
# - every byte of the code belongs to a function or to an object in the code, or
#   fills the space between two of them;
# - the machine code is the one that the options of misc/scripts/toolchain ask
#   for: see check_code().
#
# The report, <image>.objcode, has
# - how many instructions have no line of the source;
# - the calls that the compiler added to those of the source, with their lines;
# - the functions that nothing in the image leads to.
#
# make objlist writes the listing, <image>.lst: the machine code under the lines
# of its source.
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
# (__pycache__) there.

import bisect
import collections
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

OBJDUMP = 'llvm-objdump'
SYMBOLIZER = 'llvm-symbolizer'

# The formats of the ELF files (System V ABI) and the values that are looked at.
ELF_HEADER = struct.Struct('<16sHHIQQQIHHHHHH')
PROGRAM_HEADER = struct.Struct('<IIQQQQQQ')
SECTION_HEADER = struct.Struct('<IIQQQQIIQQ')
SYMBOL = struct.Struct('<IBBHQQ')
RELOCATION = struct.Struct('<QQq')
ELF64_LITTLE_ENDIAN = b'\x7fELF\x02\x01'
ET_EXEC = 2
EM_X86_64, EM_AARCH64 = 62, 183
PT_LOAD = 1
SHT_SYMTAB, SHT_RELA = 2, 4
SHF_ALLOC, SHF_EXECINSTR = 2, 4
SHN_UNDEF, SHN_LORESERVE = 0, 0xff00
STT_OBJECT, STT_FUNC, STT_SECTION = 1, 2, 3
R_X86_64_PC32, R_X86_64_PLT32 = 2, 4

# The header of a member of an archive: its name, and the place and the length
# of its size.
AR_MAGIC = b'!<arch>\n'
AR_HEADER_SIZE, AR_NAME_SIZE, AR_SIZE = 60, 16, slice(48, 58)
# The index of an archive, its first member: the size of its numbers by its
# name.
AR_INDEX = {'/': 4, '/SYM64/': 8}

# The sections of the linker scripts: those that are loaded, and the others.
LOADED = ('.text', '.rodata', '.hv_crc', '.data', '.bss')
NOT_LOADED = re.compile(r'\.debug_\w+|\.(sym|str|shstr)tab')
# The sections of a build with COVERAGE=1: the counters and the bits of the
# decisions, which are loaded, and their descriptions. Its code names a symbol
# of LLVM's run-time library, which isn't linked.
COVERAGE_LOADED = ('__llvm_prf_cnts', '__llvm_prf_bits')
COVERAGE_NOT_LOADED = ('__llvm_prf_data', '__llvm_prf_names', '__llvm_covmap',
                       '__llvm_covfun')
COVERAGE_SYMBOL = '__llvm_profile_runtime'
# The description of a function of a header (__llvm_covfun): every file that
# includes the header has the same one, and the linker keeps one of them.
COVERAGE_RECORD = b'__covrec_'
# What the linker makes itself: the constants and the strings of the input
# files, each one once.
MERGED = re.compile(r'\.rodata\.(cst|str)[\d.]+')

# The attributes and the forms of DWARF 5 that the first entry of a compile unit
# has: the name of its source and the compiler, among others.
DW_TAG_COMPILE_UNIT = 0x11
DW_AT_NAME, DW_AT_PRODUCER, DW_AT_STR_OFFSETS_BASE = 0x03, 0x25, 0x72
DW_FORM_IMPLICIT_CONST = 0x21
DW_FORMS = {
    0x01: 8,    # addr
    0x05: 2,    # data2
    0x06: 4,    # data4
    0x07: 8,    # data8
    0x0b: 1,    # data1
    0x0c: 1,    # flag
    0x0e: 4,    # strp
    0x17: 4,    # sec_offset
    0x19: 0,    # flag_present
    0x1f: 4,    # line_strp
    0x25: 1,    # strx1
    0x26: 2,    # strx2
    0x27: 3,    # strx3
    0x28: 4,    # strx4
    0x29: 1,    # addrx1
    0x2a: 2,    # addrx2
    0x2b: 3,    # addrx3
    0x2c: 4,    # addrx4
}
DW_FORM_STRING, DW_FORM_STRP, DW_FORM_LINE_STRP = 0x08, 0x0e, 0x1f
DW_FORM_STRX = (0x1a, 0x25, 0x26, 0x27, 0x28)
# strx, udata, addrx, loclistx, rnglistx: a number of variable length.
DW_FORM_NUMBERS = (0x1a, 0x0f, 0x1b, 0x22, 0x23)
# The header of a compile unit: its length, the version, the kind, the size of
# an address and the place of its abbreviations.
UNIT = struct.Struct('<IHBBI')
UNIT_LENGTH_SIZE, DWARF_VERSION, STR_OFFSET_SIZE = 4, 5, 4

# The header of the table of lines of a compile unit: its length, the version,
# the size of an address and of a segment, the length of the header, and five
# numbers of which the last one is that of the opcodes, with a byte for each
# but the first. Then come the directories and the files, each as a table: the
# kinds and the forms of its columns, and its rows.
LINES = struct.Struct('<IHBBIBBBbBB')
DW_LNCT_PATH, DW_LNCT_DIRECTORY, DW_LNCT_MD5 = 1, 2, 5
DW_FORM_DATA16, MD5_SIZE = 0x1e, 16

# The files of the assembly code end with this, and the names of the report and
# of the listing of an image.
ASSEMBLY = '.S'
REPORT_SUFFIX, LISTING_SUFFIX = '.objcode', '.lst'


class ImageError(Exception):
    """An image that can't be read."""


Section = collections.namedtuple(
    'Section', 'name type flags address offset size link info alignment entry')
Symbol = collections.namedtuple(
    'Symbol', 'name binding type section value size')
# An instruction: its address, its text, the source and the line that it is
# from (0: none), and the address that it names or None.
Instruction = collections.namedtuple(
    'Instruction', 'address text source line target')


def name_at(data, start):
    """The name at a place of a table of names."""
    return data[start:data.index(b'\0', start)].decode()


class Elf:
    """An ELF file, or one in an archive, whose bytes begin at start."""

    def __init__(self, data, start=0):
        (ident, self.type, self.machine, _, self.entry, phoff, shoff, _, _, _,
         phnum, _, shnum, names) = ELF_HEADER.unpack_from(data, start)
        if not ident.startswith(ELF64_LITTLE_ENDIAN):
            raise ImageError('not a little-endian ELF64 file')
        self.data, self.start = data, start
        self.segments = [
            PROGRAM_HEADER.unpack_from(
                data, start + phoff + i * PROGRAM_HEADER.size)
            for i in range(phnum)]
        headers = [
            SECTION_HEADER.unpack_from(
                data, start + shoff + i * SECTION_HEADER.size)
            for i in range(shnum)]
        self.sections = [
            Section(name_at(data, start + headers[names][4] + h[0]), *h[1:])
            for h in headers]
        self.symbols = []
        for section in self.sections:
            if section.type == SHT_SYMTAB:
                table = start + self.sections[section.link].offset
                self.symbols += [
                    Symbol(name_at(data, table + name), info >> 4, info & 15,
                           shndx, value, size)
                    for name, info, _, shndx, value, size
                    in SYMBOL.iter_unpack(self.contents(section))]

    def contents(self, section):
        """The bytes of a section."""
        start = self.start + section.offset
        return self.data[start:start + section.size]

    def relocations(self):
        """The relocations of the sections that are loaded, as (index of the
        section, offset in it, type, symbol, addend)."""
        for section in self.sections:
            if (section.type == SHT_RELA
                    and self.sections[section.info].flags & SHF_ALLOC):
                for offset, info, addend in RELOCATION.iter_unpack(
                        self.contents(section)):
                    yield (section.info, offset, info & 0xffffffff,
                           self.symbols[info >> 32], addend)


def members(archive):
    """The members of an archive, as {name: the starts of the bytes of the
    members with this name}."""
    if not archive.startswith(AR_MAGIC):
        raise ImageError('not an archive')
    found, long_names, start = {}, b'', len(AR_MAGIC)
    while start < len(archive):
        header = archive[start:start + AR_HEADER_SIZE]
        name = header[:AR_NAME_SIZE].decode().rstrip()
        size = int(header[AR_SIZE])
        start += AR_HEADER_SIZE
        if name == '//':
            long_names = archive[start:start + size]
        elif name not in ('/', '/SYM64/'):
            if name.startswith('/'):
                at = int(name[1:])
                name = long_names[at:long_names.index(b'\n', at)].decode()
            found.setdefault(name.rstrip('/'), []).append(start)
        # Each member starts at an even place.
        start += size + size % 2
    return found


def index_of(archive):
    """The symbols that the members of an archive define, from its index: the
    number of the symbols (big-endian), the place of the member of each, and
    their names."""
    if not archive.startswith(AR_MAGIC):
        raise ImageError('not an archive')
    start = len(AR_MAGIC) + AR_HEADER_SIZE
    name = archive[len(AR_MAGIC):start][:AR_NAME_SIZE].decode().rstrip()
    if name not in AR_INDEX:
        raise ImageError('an archive without an index')
    word = AR_INDEX[name]
    count = int.from_bytes(archive[start:start + word], 'big')
    names = start + word * (count + 1)
    return archive[names:].split(b'\0', count)[:count]


def defined_twice(archives):
    """The messages about the symbols that more than one member of the archives
    defines: the linker would take one of them and say nothing."""
    places = {}
    for path in archives:
        with open(path, 'rb') as f:
            for symbol in index_of(f.read()):
                if not symbol.startswith(COVERAGE_RECORD):
                    places.setdefault(symbol.decode(), []).append(
                        os.path.basename(path))
    return ['%s: in %s' % (symbol, ' and '.join(found))
            for symbol, found in sorted(places.items()) if len(found) > 1]


# A line of the map of ld.lld for a section of an input file: its address, its
# size, and the names of the file and of the section.
INPUT = re.compile(r'^ *([0-9a-f]+) +[0-9a-f]+ +([0-9a-f]+) +\d+ +'
                   r'(\S.*):\(([^()]+)\)$', re.M)
# What the linker makes itself (merged strings, the table of symbols).
INTERNAL = '<internal>'
MEMBER = re.compile(r'(.*\.a)\((.*)\)')


class Input:
    """A file that is linked into an image, with the addresses that its
    sections have there."""

    def __init__(self, name, elf):
        self.name = name
        self.elf = elf
        self.addresses = {}

    def size_of(self, name):
        """The size of the section with a name, or None."""
        return next((s.size for s in self.elf.sections if s.name == name),
                    None)


def read_inputs(image):
    """The files that are linked into an image, from its map, and the names of
    the sections that the linker made itself."""
    with open(image + '.map') as f:
        text = f.read()
    files, archives, made = {}, {}, set()
    for address, size, name, section in INPUT.findall(text):
        size = int(size, 16)
        if name == INTERNAL:
            if size != 0:
                made.add(section)
            continue
        if name not in files:
            files[name] = files_named(name, archives)
        # A file has one section of the counters for each of its functions; they
        # don't refer to any code.
        if size != 0 and section not in COVERAGE_LOADED + COVERAGE_NOT_LOADED:
            # Two members of an archive with one name: the size of the section
            # tells which one it is.
            of_size = [f for f in files[name] if f.size_of(section) == size]
            if len(of_size) != 1 or section in of_size[0].addresses:
                raise ImageError('the section %s of %s isn\'t clear'
                                 % (section, name))
            of_size[0].addresses[section] = int(address, 16)
    return [f for named in files.values() for f in named], made


def files_named(name, archives):
    """The files that a name of the map stands for: a file, or the members of
    an archive with a name. Each archive that is read is kept in archives, by
    its name: (its bytes, its members)."""
    member = MEMBER.fullmatch(name)
    path = member.group(1) if member else name
    if path not in archives:
        with open(path, 'rb') as f:
            data = f.read()
        if member is None:
            return [Input(name, Elf(data))]
        archives[path] = data, members(data)
    data, found = archives[path]
    return [Input(name, Elf(data, start)) for start in found[member.group(2)]]


# What the checks of the machine code look for, by the machine of the ELF
# header. The instructions are compared as llvm-objdump writes them, with one
# space between their parts and without its comments.
#   cpu        the processor whose instructions the disassembler knows;
#   modes      the routines that don't run in the mode of the image, by the
#              target that the disassembler takes for them;
#   padding    the bytes between two functions;
#   frame      the first instructions of each function of C;
#   jump       a jump to a fixed address;
#   indirect   a jump to an address that is computed: a switch with a table;
#   call       a call of a fixed address;
#   excluded   instructions that the options exclude (see check_code());
#   floating   the use of a floating-point or SIMD register;
#   added      what the compiler may add without a line of the source: a jump to
#              the next part of the function, or a register that gets a
#              constant, an address or a value of the frame or is kept there;
#   relative   the types of the relocations relative to the next instruction,
#              with the distance to it.
Machine = collections.namedtuple(
    'Machine', 'cpu modes padding frame jump indirect call excluded floating '
               'added relative')
MACHINES = {
    # The disassembler knows the instructions of every processor, so
    # those that -march=x86-64 doesn't have are listed: AVX and the versions
    # after it (v...), and those that x86-64-v2 and x86-64-v3 add. (bsf with
    # the prefix rep, shown as tzcnt, is the same instruction on every
    # processor for a number that isn't 0.)
    EM_X86_64: Machine(
        cpu='x86-64',
        modes={
            'i386-unknown-none-elf': (
                '_core_entry', 'hv_entry32', 'build_page_tables',
                'enter_long_mode', 'ap_protected_mode'),
            'i386-unknown-none-code16': ('hv_ap_trampoline',),
        },
        padding=re.compile(rb'(\xcc|\x90|\x66\x90|\x0f\x1f\x00|'
                           rb'\x0f\x1f\x40\x00|\x0f\x1f\x44\x00\x00|'
                           rb'\x66\x0f\x1f\x44\x00\x00|'
                           rb'\x0f\x1f\x80\x00{4}|\x0f\x1f\x84\x00{5}|'
                           rb'\x66+(\x2e)?\x0f\x1f\x84\x00{5})*'),
        frame=re.compile(r'pushq %rbp; movq %rsp, %rbp;'),
        jump=re.compile(r'(j[a-z]+|loop[a-z]*) 0x'),
        indirect=re.compile(r'l?jmp[a-z]* \*'),
        call=re.compile(r'call[a-z]* 0x'),
        excluded=re.compile(
            r'endbr|<unknown>|fcmov|'
            r'v(?!m(run|load|save|call|mcall)|err|erw)|'
            r'popcnt|lzcnt|movbe|crc32|cmpxchg16b|andn[lq]|bextr|bls|bzhi|'
            r'mulx|pdep|pext|rorx|sarx|shlx|shrx|lddqu|mov(dd|shd|sld)up|'
            r'h(add|sub)p|addsubp|pshufb|palignr|ph(add|sub)|pabs|psign|'
            r'pmaddubs|pmulhrs|p?blend|round[ps]|dpp|insertps|extractps|'
            r'pinsr[bdq]|pextr[bdq]|pmov[sz]x|pm(ax|in)(sb|sd|uw|ud)|pmul(dq|'
            r'ld)|pcmp(eqq|gtq|[ei]str)|packusdw|ptest|phmin|mpsadbw|movntdqa'),
        floating=re.compile(r'f|ldmxcsr|stmxcsr|.*%(xmm|mm|st)'),
        added=re.compile(
            r'jmp 0x.*|mov(abs)?[bwlq] (\$\S+|-?\w+\(%rbp\)), %\w+|'
            r'mov[bwlq] %\w+, -?\w+\(%rbp\)|leaq -?\w+\(%rbp\), %\w+|'
            r'movs[sd] -?\w+\(%r[bi]p\), %xmm\d+|'
            r'movs[sd] %xmm\d+, -?\w+\(%rbp\)|xorps (%xmm\d+), \3|'
            r'fld[slt] -?\w+\(%r[bi]p\)|fldz|fld1|fchs|wait'),
        relative={R_X86_64_PC32: 4, R_X86_64_PLT32: 4}),
    # An instruction that the processor doesn't have is <unknown>,
    # and those for the protection of branches (paciasp, bti), which it
    # ignores, are hint.
    EM_AARCH64: Machine(
        cpu='cortex-a53',
        modes={},
        padding=re.compile(rb'(\x00{4}|\x1f\x20\x03\xd5)*'),
        frame=re.compile(r'(sub sp, sp, \S+; )?stp x29, x30, \[sp[^;]*; '
                         r'(st[rp] [^;]*, \[sp[^;]*; )*'
                         r'(mov x29, sp|add x29, sp, \S+);'),
        jump=re.compile(r'(b|b\.[a-z]+|cbn?z|tbn?z) (.* )?0x'),
        indirect=re.compile(r'br(a[ab]z?)? x'),
        call=re.compile(r'bl 0x'),
        excluded=re.compile(r'hint|<unknown>|fcsel|fn?m(add|sub)|fml[as]'),
        floating=re.compile(r'.*\b([vqdshb]\d+|FPCR|FPSR)\b'),
        added=re.compile(
            r'b 0x.*|adrp \w+, \S+.*|'
            r'(ld|st)u?r[bh]? \w+, \[(sp|x29)(, #-?\w+)?\]|'
            r'ldr [sdq]\d+, \[(x\d+)(, #\w+)?\]|'
            r'(add|sub) x\d+, (sp|x\d+), #\w+|mov \w+, (#-?\w+|[wx]zr|sp)|'
            r'movk \w+, #\w+(, lsl #\d+)?|'
            r'fmov [sd]\d+, (#-?[\d.]+|[wx]\d+)|'
            r'movi \w+(\.\w+)?, #\w+(, lsl #\d+)?'),
        relative={}),
}

# A line of llvm-objdump -d: the address and the bytes of an instruction, or of
# data among the instructions, whose name starts with a point (.word). The
# address that an instruction names has the name of its place behind it; the
# page of an address (adrp) isn't the address.
INSTRUCTION = re.compile(r' *([0-9a-f]+): ((?:[0-9a-f]{2} ?)+) *\t(.*)')
DATA = '.'
COMMENT = re.compile(r'\s*(# |// ).*')
TARGET = re.compile(r'0x([0-9a-f]+) <')
PAGE = 'adrp'
# The lines of llvm-symbolizer: the source and the line of an address.
LINE = re.compile(r'(.*):(\d+)( \(.*\))?')

# The functions that the compiler may call without a call in the source: to copy
# or to clear an object, and for long double on arm64 (jetos/libs/libm/arm64).
COMPILER_CALLS = re.compile(
    r'mem(cpy|move|set|cmp)|'
    r'__((add|sub|mul|div)tf3|(eq|ne|lt|le|gt|ge|unord)tf2|extend[sd]ftf2|'
    r'trunctf[sd]f2|fix(uns)?tf[sd]i|float(un)?[sd]itf)')


# What -fsanitize=function puts before each function: a mark and a checksum of
# its type, which a call through a pointer compares.
TYPE_OF_FUNCTION = re.compile(rb'\xfe\xca\x05\xc1.{4}\Z', re.S)

# The most instructions that a frame takes: on arm64, one or two to save the
# registers and one for each of the others that a large frame needs.
FRAME_LENGTH = 10

# The image of a partition; the others run in the mode of the kernel or of the
# hypervisor.
PARTITION = 'part.elf'

# Where a rule of check_code() doesn't apply: the functions that do it on
# purpose, by the file of the source tree that they are in.
INDIRECT_JUMPS = {
    # The benchmark of the instruction cache jumps from one line of the cache
    # to the next one, in inline assembly.
    'jetos/benchmark/HW_Specific/CACHES/ICACHE_PRIVATE/P1/src/'
    'icache_flood_x86_64.h': ('asm_cache_flood',),
    'jetos/benchmark/HW_Specific/CACHES/ICACHE_PRIVATE/P1/src/'
    'icache_flood_aarch64.h': ('asm_cache_flood',),
}
FLOATING_POINT = {
    # The kernel saves and restores the registers of the partitions.
    'jetos/csps/x86_64/src/space.c': ('ja_fp_save', 'ja_fp_restore'),
    'jetos/csps/arm64/src/fp.S': ('ja_fp_save', 'ja_fp_restore', 'ja_fp_init'),
}


# The routines that a routine leads to with an address that nothing in the image
# shows: the hypervisor copies the start code of the other processors to the low
# memory, where it jumps to the place of the next routine in the copy.
LEADS_TO = {'hv_ap_trampoline': ('ap_protected_mode',)}


def run(command, text=''):
    """The output of a tool that reads a text."""
    return subprocess.run(command, input=text.encode(), check=True,
                          stdout=subprocess.PIPE).stdout.decode()


class Function:
    """A function of an image, with its instructions."""

    def __init__(self, symbol):
        self.name = symbol.name
        self.start = symbol.value
        self.end = symbol.value + symbol.size
        self.code = []
        # The data between the instructions, as (address, text).
        self.data = []

    @property
    def source(self):
        """The file that the function is compiled from."""
        return self.code[0].source if self.code else None


class Image:
    """An image, with its map next to it. The sources that its debug
    information names are at root in this source tree, which mapped_root stands
    for there."""

    def __init__(self, path, root, mapped_root):
        self.path = path
        self.root = root
        self.mapped_root = mapped_root
        with open(path, 'rb') as f:
            self.elf = Elf(f.read())
        if self.elf.machine not in MACHINES:
            raise ImageError('not for a processor of JetOS')
        self.machine = MACHINES[self.elf.machine]
        self.inputs, self.made = read_inputs(path)
        self.functions = [
            Function(s) for s in sorted(self.elf.symbols,
                                        key=lambda s: s.value)
            if s.type == STT_FUNC and s.section != SHN_UNDEF]
        self.starts = [f.start for f in self.functions]
        # Which address the code or the data at an address refers to.
        self.references = []
        self.texts = {}
        self.sources = {}
        self.disassemble()
        self.read_relocations()

    def function_at(self, address):
        """The function that an address is in, or None."""
        i = bisect.bisect_right(self.starts, address) - 1
        if i >= 0 and address < self.functions[i].end:
            return self.functions[i]
        return None

    def disassemble(self):
        """Gives each function its instructions, and finds the addresses that
        they name (calls, jumps, addresses relative to the instruction)."""
        parts = self.instructions()
        names = [f.name for f in self.functions]
        for target, routines in self.machine.modes.items():
            routines = [r for r in routines if r in names]
            if routines:
                parts = {a: p for a, p in parts.items()
                         if self.function_at(a).name not in routines}
                parts.update(self.instructions(target, routines))
        addresses = sorted(parts)
        lines = run([SYMBOLIZER, '--obj=' + self.path, '--no-inlines',
                     '--functions=none', '--output-style=GNU'],
                    ''.join('0x%x\n' % a for a in addresses)).splitlines()
        if len(lines) != len(addresses):
            raise ImageError('%d lines of the source for %d instructions'
                             % (len(lines), len(addresses)))
        ends = {f: f.start for f in self.functions}
        for address, line in zip(addresses, lines):
            size, text = parts[address]
            function = self.function_at(address)
            if ends[function] != address:
                break
            ends[function] += size
            words = COMMENT.sub('', text).split()
            if text.startswith(DATA):
                function.data.append((address, ' '.join(words)))
                continue
            place = LINE.fullmatch(line)
            if place is None:
                raise ImageError('the line of the source of 0x%x can\'t be '
                                 'read: %s' % (address, line))
            target = TARGET.search(text)
            if target is None or words[0] == PAGE:
                target = None
            else:
                target = int(target.group(1), 16)
                self.references.append((address, target))
            function.code.append(Instruction(
                address, ' '.join(words), place.group(1), int(place.group(2)),
                target))
        for function, end in ends.items():
            if end != function.end:
                raise ImageError('the code of %s() at 0x%x can\'t be read'
                                 % (function.name, end))

    def instructions(self, target=None, routines=()):
        """The instructions of the functions and the data among them, as
        {address: (size, text)}: of all functions, or of some routines, which
        are disassembled for a target."""
        options = ['--mcpu=' + self.machine.cpu]
        if target is not None:
            options = ['--triple=' + target,
                       '--disassemble-symbols=' + ','.join(routines)]
        found = {}
        # Without -z, runs of zeros are left out.
        for line in run([OBJDUMP, '-d', '-z'] + options +
                        [self.path]).split('\n'):
            part = INSTRUCTION.fullmatch(line)
            if part is not None:
                address = int(part.group(1), 16)
                if self.function_at(address) is not None:
                    size = len(part.group(2).replace(' ', '')) // 2
                    found[address] = size, part.group(3)
        return found

    def read_relocations(self):
        """Finds the addresses that the code and the data of the input files
        hold (a call within a file has no relocation)."""
        places = {s.name: s.value for s in self.elf.symbols}
        for file in self.inputs:
            names = [s.name for s in file.elf.sections]
            for section, offset, kind, symbol, addend \
                    in file.elf.relocations():
                start = file.addresses.get(names[section])
                if start is None:
                    continue
                if symbol.section == SHN_UNDEF:
                    target = places.get(symbol.name)
                elif symbol.section >= SHN_LORESERVE:
                    target = None
                else:
                    target = file.addresses.get(names[symbol.section])
                    if target is not None:
                        target += symbol.value
                if target is not None:
                    if symbol.type == STT_SECTION:
                        target += addend + self.machine.relative.get(kind, 0)
                    self.references.append((start + offset, target))

    def text_of(self, source, line):
        """The text of a line of a source of the source tree, or an empty one
        for no line."""
        if line == 0:
            return ''
        if source not in self.texts:
            with open(os.path.join(self.root, source),
                      encoding='utf-8', errors='replace') as f:
                self.texts[source] = f.read().split('\n')
        return self.texts[source][line - 1]

    def source_name(self, name):
        """The name of a source in the source tree, or None for a file that
        isn't there. A link (the hypervisor has some to files of JetOS) has the
        name of its file."""
        if name not in self.sources:
            self.sources[name] = None
            if name is not None and name.startswith(self.mapped_root + '/'):
                root = os.path.realpath(self.root)
                path = os.path.realpath(os.path.join(
                    root, name[len(self.mapped_root) + 1:]))
                if os.path.isfile(path):
                    self.sources[name] = os.path.relpath(path, root)
        return self.sources[name]


def number_at(data, at):
    """A number of variable length (LEB128, not negative) and the place after
    it."""
    value = shift = 0
    while True:
        value |= (data[at] & 0x7f) << shift
        shift += 7
        at += 1
        if data[at - 1] < 0x80:
            return value, at


def compile_units(elf):
    """The compile units of the debug information of an image, as (name of the
    source, compiler)."""
    debug = {s.name: elf.contents(s) for s in elf.sections
             if s.name.startswith('.debug_')}
    units, abbreviations = debug.get('.debug_info', b''), debug.get(
        '.debug_abbrev', b'')
    start = 0
    while start < len(units):
        length, version, _, _, at = UNIT.unpack_from(units, start)
        if version != DWARF_VERSION:
            raise ImageError('debug information of DWARF %d' % version)
        place, start = start + UNIT.size, start + UNIT_LENGTH_SIZE + length
        code, place = number_at(units, place)
        # The first abbreviation is the one of the first entry.
        first, at = number_at(abbreviations, at)
        tag, at = number_at(abbreviations, at)
        if first != code or tag != DW_TAG_COMPILE_UNIT:
            raise ImageError('a compile unit that can\'t be read')
        at += 1
        values = {}
        while True:
            attribute, at = number_at(abbreviations, at)
            form, at = number_at(abbreviations, at)
            if attribute == 0:
                break
            if form == DW_FORM_IMPLICIT_CONST:
                _, at = number_at(abbreviations, at)
            elif form in DW_FORM_NUMBERS:
                value, place = number_at(units, place)
                values[attribute] = form, value
            elif form == DW_FORM_STRING:
                value = name_at(units, place)
                place += len(value.encode()) + 1
                values[attribute] = form, value
            elif form in DW_FORMS:
                value = units[place:place + DW_FORMS[form]]
                place += DW_FORMS[form]
                values[attribute] = form, int.from_bytes(value, 'little')
            else:
                raise ImageError('the form 0x%x of an attribute' % form)
        yield tuple(text_of(debug, values, values.get(a))
                    for a in (DW_AT_NAME, DW_AT_PRODUCER))


def sources(elf):
    """The files that the code of an image is compiled from, headers included,
    as {name: checksum (MD5) or None}: the assembler writes none."""
    debug = {s.name: elf.contents(s) for s in elf.sections
             if s.name.startswith('.debug_')}
    lines, texts = debug.get('.debug_line', b''), debug.get(
        '.debug_line_str', b'')
    found, start = {}, 0
    while start < len(lines):
        header = LINES.unpack_from(lines, start)
        at = start + LINES.size + header[-1] - 1
        directories, at = table_at(lines, at, texts)
        files, at = table_at(lines, at, texts)
        for file in files:
            directory = directories[file.get(DW_LNCT_DIRECTORY, 0)]
            name = os.path.normpath(os.path.join(
                directories[0][DW_LNCT_PATH], directory[DW_LNCT_PATH],
                file[DW_LNCT_PATH]))
            found[name] = file.get(DW_LNCT_MD5)
        start += UNIT_LENGTH_SIZE + header[0]
    return found


def table_at(data, at, texts):
    """The rows of a table in the header of a table of lines, as {kind of the
    column: value}, and the place after it."""
    columns, rows = [], []
    count, at = data[at], at + 1
    for _ in range(count):
        kind, at = number_at(data, at)
        form, at = number_at(data, at)
        columns.append((kind, form))
    count, at = number_at(data, at)
    for _ in range(count):
        row = {}
        for kind, form in columns:
            if form == DW_FORM_LINE_STRP:
                size = DW_FORMS[form]
                row[kind] = name_at(texts, int.from_bytes(
                    data[at:at + size], 'little'))
                at += size
            elif form == DW_FORM_DATA16:
                row[kind] = data[at:at + MD5_SIZE]
                at += MD5_SIZE
            elif form in DW_FORM_NUMBERS:
                row[kind], at = number_at(data, at)
            else:
                raise ImageError('the form 0x%x of a file' % form)
        rows.append(row)
    return rows, at


def text_of(debug, values, attribute):
    """The text that an attribute of a compile unit stands for."""
    if attribute is None:
        return ''
    form, value = attribute
    if form == DW_FORM_STRING:
        return value
    if form == DW_FORM_LINE_STRP:
        return name_at(debug['.debug_line_str'], value)
    if form in DW_FORM_STRX:
        at = values[DW_AT_STR_OFFSETS_BASE][1] + value * STR_OFFSET_SIZE
        value = int.from_bytes(
            debug['.debug_str_offsets'][at:at + STR_OFFSET_SIZE], 'little')
    elif form != DW_FORM_STRP:
        raise ImageError('the form 0x%x of a text' % form)
    return name_at(debug['.debug_str'], value)


def check(path, root, mapped_root, version, sanitize=False, coverage=False):
    """Checks an image. Returns the messages about it or, if there are none,
    writes its report. With sanitize, the code has the checks of -fsanitize,
    with coverage the counters of -fprofile-instr-generate, which have no line
    of the source."""
    if os.path.exists(path + REPORT_SUFFIX):
        os.remove(path + REPORT_SUFFIX)
    image = Image(path, root, mapped_root)
    messages = (list(check_file(image, coverage)) +
                list(check_origin(image, version)) +
                list(check_bytes(image, sanitize)))
    for function in image.functions:
        messages += check_code(image, function, sanitize or coverage)
    if not messages:
        with open(path + REPORT_SUFFIX, 'w', encoding='utf-8') as f:
            f.write(report(image))
    return messages


def check_file(image, coverage):
    """The parts of the file: those of the linker script and no others."""
    loaded = LOADED + (COVERAGE_LOADED if coverage else ())
    not_loaded = COVERAGE_NOT_LOADED if coverage else ()
    if image.elf.type != ET_EXEC:
        yield 'it isn\'t an executable file'
    if [segment[0] for segment in image.elf.segments] != [PT_LOAD]:
        yield 'it has not exactly one segment, which is loaded'
    for section in image.elf.sections[1:]:
        if section.flags & SHF_ALLOC:
            known = section.name in loaded
        else:
            known = (NOT_LOADED.fullmatch(section.name)
                     or section.name in not_loaded)
        if not known:
            yield 'the section %s is not expected' % section.name
    for symbol in image.elf.symbols[1:]:
        if symbol.section == SHN_UNDEF and not (
                coverage and symbol.name == COVERAGE_SYMBOL):
            yield 'the symbol %s is not defined' % symbol.name
    if image.function_at(image.elf.entry) is None:
        yield 'it doesn\'t start in a function'


def check_origin(image, version):
    """The files that the image is made of: compiled from the source tree by
    the LLVM of the build."""
    for file in image.inputs:
        if not os.path.abspath(file.name).startswith(image.root + os.sep):
            yield '%s is not a file of the source tree' % file.name
    for section in sorted(image.made):
        if not (MERGED.fullmatch(section) or NOT_LOADED.fullmatch(section)):
            yield 'the linker added the section %s' % section
    for name, compiler in compile_units(image.elf):
        if not compiler.startswith('clang version %s ' % version):
            yield '%s was compiled by %s' % (name, compiler)
    for name, checksum in sorted(sources(image.elf).items()):
        source = image.source_name(name)
        if source is None:
            yield '%s is not a source of the source tree' % name
        elif checksum is not None:
            with open(os.path.join(image.root, source), 'rb') as f:
                if hashlib.md5(f.read()).digest() != checksum:
                    yield '%s has changed since it was compiled' % source


def check_bytes(image, sanitize):
    """Every byte of the code belongs to a function or to an object in the
    code, or fills the space between two of them."""
    for section in image.elf.sections:
        if not section.flags & SHF_EXECINSTR:
            continue
        code = image.elf.contents(section)
        start, end = section.address, section.address + section.size
        parts = sorted((s.value, s.value + s.size) for s in image.elf.symbols
                       if s.type in (STT_FUNC, STT_OBJECT)
                       and start <= s.value < end)
        for first, last in parts + [(end, end)]:
            space = code[start - section.address:first - section.address]
            if sanitize:
                space = TYPE_OF_FUNCTION.sub(b'', space)
            if first > start and not image.machine.padding.fullmatch(space):
                yield ('the code from 0x%x to 0x%x belongs to no function'
                       % (start, first))
            start = max(start, last)


def check_code(image, function, instrumented):
    """The machine code of a function against the options of
    misc/scripts/toolchain:
    - every instruction is from a line of the source (-g), or it only moves a
      value between the registers and the frame or goes on in the function;
    - no instruction that the processor doesn't have (-march, -mcpu) or that
      only a protection of branches needs (-fcf-protection=none,
      -mbranch-protection=none), no product and sum joined into one operation
      (-ffp-contract=off), and no choice between two numbers that are both
      computed (clang does that for constant expressions in c ? a : b, with the
      floating-point exceptions of both);
    - in the kernel and the hypervisor, no floating-point or SIMD register
      (-mgeneral-regs-only);
    - in C, no data in the code, a frame at the start of each function
      (-fno-omit-frame-pointer), no jump to another function in place of a call
      (-fno-optimize-sibling-calls), and no jump to an address that is computed
      (-fno-jump-tables)."""
    machine = image.machine
    source = image.source_name(function.source)
    if source is None:
        return ['%s() has no source' % function.name]
    where = '%s() (%s): ' % (function.name, source)
    messages = []
    assembly = source.endswith(ASSEMBLY)
    if not assembly and function.data:
        messages.append(where + 'data in the code')
    if not assembly and not machine.frame.match(
            ' '.join(i.text + ';' for i in function.code[:FRAME_LENGTH])):
        messages.append(where + 'it has no frame')
    for i in function.code:
        reasons = []
        if i.line == 0 and not instrumented and (
                assembly or not machine.added.fullmatch(i.text)):
            reasons.append('it has no line of the source')
        if machine.excluded.match(i.text):
            reasons.append('the options exclude this instruction')
        if (os.path.basename(image.path) != PARTITION
                and machine.floating.match(i.text)
                and function.name not in FLOATING_POINT.get(source, ())):
            reasons.append('the floating-point registers belong to the '
                           'partitions')
        if (not assembly and machine.indirect.match(i.text)
                and function.name not in INDIRECT_JUMPS.get(source, ())):
            reasons.append('a jump to an address that is computed')
        if (not assembly and machine.jump.match(i.text)
                and (i.target is None
                     or not function.start <= i.target < function.end)):
            reasons.append('a jump out of the function')
        messages += ['%s() (%s:%d): 0x%x: %s: %s'
                     % (function.name, source, i.line, i.address, i.text, r)
                     for r in reasons]
    return messages


def is_added_call(image, instruction):
    """Whether an instruction is a call that the compiler added: the line of
    the source has no call of the function."""
    if (instruction.target is None
            or not image.machine.call.match(instruction.text)):
        return False
    called = image.function_at(instruction.target)
    if called is None or not COMPILER_CALLS.fullmatch(called.name):
        return False
    text = image.text_of(image.source_name(instruction.source),
                         instruction.line)
    return re.search(r'\b%s\b' % called.name, text) is None


def added_calls(image):
    """The calls that the compiler added, as (function that is called, source,
    line, function that calls it, text of the line)."""
    calls = set()
    for function in image.functions:
        for i in function.code:
            if is_added_call(image, i):
                source = image.source_name(i.source)
                called = image.function_at(i.target).name
                calls.add((called, source, i.line, function.name,
                           image.text_of(source, i.line).strip()))
    return sorted(calls)


def functions_left_out(image):
    """The functions that nothing leads to: neither a call or an address in a
    function that the entry point leads to, nor an address in the data."""
    leads_to = collections.defaultdict(list)
    waiting = [image.function_at(image.elf.entry)]
    for at, target in image.references:
        function = image.function_at(target)
        if function is not None:
            origin = image.function_at(at)
            if origin is None:
                waiting.append(function)
            else:
                leads_to[origin].append(function)
    reached = set()
    while waiting:
        function = waiting.pop()
        if function not in reached:
            reached.add(function)
            waiting += leads_to[function]
            waiting += [f for f in image.functions
                        if f.name in LEADS_TO.get(function.name, ())]
    return [f for f in image.functions if f not in reached]


def instructions_without_line(image):
    """How often each instruction occurs without a line of the source."""
    return collections.Counter(
        i.text.split()[0] for f in image.functions for i in f.code
        if i.line == 0)


REPORT = '''\
The machine code of {image}
(misc/scripts/check_image/elfcheck.py, after the link)

Instructions without a line of the source: {lineless} of {instructions}

    The compiler added them to the statement before or after them: a jump to
    the next part of the function, or a register that gets a constant, an
    address or a value of the frame, or is kept there.
{kinds}
Calls that the compiler added: {calls}

    The line of the source has no call of the function. The compiler copies or
    clears an object with it (an assignment or an initializer of a structure
    or an array, also in a macro) or, on arm64, computes a long double.
{added}
Functions that nothing leads to: {left} of {functions}, {bytes} of {size} bytes

    No function that is reached from the start of the image calls them or has
    their address, and neither does the data.
{unused}'''


LISTING = '''\
The machine code of {image} with its source
(misc/scripts/check_image/elfcheck.py --list)

Each line of the source has the instructions under it that were made from it,
with their addresses. What the compiler added stands under "no line of the
source" or is marked as an added call; see the report ({image}.objcode).
'''


def image_name(image):
    """The name of an image in the source tree."""
    return os.path.relpath(os.path.abspath(image.path), image.root)


def report(image):
    """The report about an image."""
    lines, last = [], None
    calls = added_calls(image)
    for name, source, line, function, text in calls:
        if name != last:
            lines.append('\n    %s()' % name)
            last = name
        lines.append('        %s:%d: %s(): %s' % (source, line, function,
                                                  text))
    left = functions_left_out(image)
    unused, last = [], None
    for source, line, function in sorted(
            (image.source_name(f.source) or '', f.code[0].line, f.name)
            for f in left if f.code):
        if source != last:
            unused.append('\n    %s' % source)
            last = source
        unused.append('        %d: %s()' % (line, function))
    kinds = instructions_without_line(image)
    return REPORT.format(
        image=image_name(image),
        lineless=sum(kinds.values()),
        instructions=sum(len(f.code) for f in image.functions),
        kinds=''.join('\n    %6d %s' % (n, name)
                      for name, n in kinds.most_common()) + '\n',
        calls=len(calls), added=''.join(l + '\n' for l in lines),
        left=len(left), functions=len(image.functions),
        bytes=sum(f.end - f.start for f in left),
        size=sum(f.end - f.start for f in image.functions),
        unused=''.join(l + '\n' for l in unused))


def listing(image):
    """The machine code of an image under the lines of its source."""
    parts, last = [LISTING.format(image=image_name(image))], None
    for function in sorted(image.functions, key=lambda f: (
            image.source_name(f.source), f.code[0].line, f.start)):
        source = image.source_name(function.source)
        if source != last:
            parts.append('\n%s\n%s\n' % (source, '=' * len(source)))
            last = source
        parts.append('\n%s()\n' % function.name)
        line = None
        for i in sorted(function.code + function.data):
            if isinstance(i, Instruction):
                if (i.source, i.line) != line:
                    line = i.source, i.line
                    parts.append(line_of_listing(image, source, i))
                added = is_added_call(image, i)
                address, text = i.address, i.text
            else:
                address, text = i
                added = False
            parts.append('        %8x  %s%s\n' % (
                address, text, '    <- an added call' if added else ''))
    return ''.join(parts)


def line_of_listing(image, source, instruction):
    """The line of the source that an instruction and the next ones are from,
    with the name of the source if it isn't the one of the function."""
    if instruction.line == 0:
        return '     -  (no line of the source)\n'
    name = image.source_name(instruction.source)
    return '%6d  %s%s\n' % (
        instruction.line, name + ': ' if name != source else '',
        image.text_of(name, instruction.line).expandtabs())


HELP = '''\
Usage: python3 misc/scripts/check_image/elfcheck.py [--list]
               [--sanitize | --coverage] IMAGE...
       python3 misc/scripts/check_image/elfcheck.py -h | --help

Checks the machine code of images that are built (pok.elf, part.elf, hv.elf),
as the build does after every link, and writes the report of each image next to
it (IMAGE.objcode). See "The machine code" in README.md.

Options:
  --list       also write the machine code under the lines of its source
               (IMAGE.lst); make objlist does it for many images
  --sanitize   the images were built with SANITIZE=1
  --coverage   the images were built with COVERAGE=1
  -h, --help   show this help

How to run it, from the top-level directory, for the image of make mutex:

    docker run --rm --user $(id -u):$(id -g) -v "$PWD:$PWD" -w "$PWD" \\
        chpok-build python3 misc/scripts/check_image/elfcheck.py \\
        build/x86_64-qemu/jetos/examples/mutex/pok.elf

The build image (chpok-build) has the tools that it needs, llvm-objdump and
llvm-symbolizer of LLVM %s. With them on the PATH, it runs without Docker:

    python3 misc/scripts/check_image/elfcheck.py \\
        build/x86_64-qemu/jetos/examples/mutex/pok.elf

Exit status: 0 if every image is as it should be, 1 if one isn't (the messages
say why), 2 if nothing was checked.
'''
OPTIONS = ('--list', '--sanitize', '--coverage')


def wrong_command(arguments):
    """Why images can't be checked with the arguments, or None."""
    for argument in arguments:
        if argument.startswith('-') and argument not in OPTIONS:
            return 'unknown option %s' % argument
    if all(a in OPTIONS for a in arguments):
        return 'no image: build it first'
    for tool in (OBJDUMP, SYMBOLIZER):
        if shutil.which(tool) is None:
            return '%s isn\'t found: run it in the build image' % tool
    return None


def main(arguments):
    """Checks images by hand, as HELP says. The files that an image is made of
    are looked for from the top-level directory, in which it was linked."""
    # toolchain.py imports this module.
    from toolchain import toolchain
    if '-h' in arguments or '--help' in arguments:
        sys.stdout.write(HELP % toolchain.LLVM_VERSION)
        return 0
    if not arguments:
        sys.stderr.write(HELP % toolchain.LLVM_VERSION)
        return 2
    problem = wrong_command(arguments)
    if problem is not None:
        sys.stderr.write('elfcheck: %s (see '
                         'misc/scripts/check_image/elfcheck.py --help)\n'
                         % problem)
        return 2
    status = 0
    paths = [os.path.abspath(a) for a in arguments if a not in OPTIONS]
    os.chdir(toolchain.ROOT)
    for path in paths:
        try:
            messages = check(path, toolchain.ROOT, toolchain.MAPPED_ROOT,
                             toolchain.LLVM_VERSION, '--sanitize' in arguments,
                             '--coverage' in arguments)
        except (ImageError, OSError) as e:
            messages = [str(e)]
        for message in messages:
            sys.stderr.write('%s: %s\n' % (path, message))
        if messages:
            status = 1
        elif '--list' in arguments:
            image = Image(path, toolchain.ROOT, toolchain.MAPPED_ROOT)
            with open(path + LISTING_SUFFIX, 'w', encoding='utf-8') as f:
                f.write(listing(image))
            print(image_name(image) + LISTING_SUFFIX)
    return status


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
