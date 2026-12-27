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
# Reads ELF files: objects (x.o) and images (pok.elf, part.elf, hv.elf). The
# System V ABI describes the format. An ELF file has these parts:
#
#   ELF header         what kind of file it is, and where the two tables are
#   program headers    a table of the segments: what is loaded into the memory
#   section headers    a table of the sections
#   the sections       the code (.text), the variables (.data), ...
#
# Some sections have a table themselves:
#
#   SHT_SYMTAB         the symbols: the functions, the variables, ...
#   SHT_RELA           the relocations: the places in another section where the
#                      linker has to write the address of a symbol
#
# Each table is an array of structures, as in C. A Struct of Python knows the
# members of such a structure, and unpack_from() reads one from the bytes of a
# file. Each letter stands for the type of a member:
#
#   B    uint8_t     H    uint16_t     I    uint32_t     Q    uint64_t
#   q    int64_t     16s  16 bytes     <    little-endian, without gaps
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in elfcheck.py; written
# anew in simple steps with comments, for readers who know C better than Python.
#
# Modified by Kirill Brazhnikov, 2026-12-27: loaded_end, the end of the memory
# that an image needs.

import os
import struct
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

HELP = '''\
Usage: the other scripts of misc/scripts use this file; it isn't run by itself.

It reads ELF files: objects and images.
'''

# The structures Elf64_Ehdr, Elf64_Phdr, Elf64_Shdr, Elf64_Sym and Elf64_Rela.
ELF_HEADER = struct.Struct('<16sHHIQQQIHHHHHH')
PROGRAM_HEADER = struct.Struct('<IIQQQQQQ')
SECTION_HEADER = struct.Struct('<IIQQQQIIQQ')
SYMBOL = struct.Struct('<IBBHQQ')
RELOCATION = struct.Struct('<QQq')

# The first bytes of an ELF file for 64 bits whose numbers are little-endian.
ELF64_LITTLE_ENDIAN = b'\x7fELF\x02\x01'

# The constants of the ABI that the scripts need, with their names there.
ET_EXEC = 2                 # the type of a file: an image
EM_X86_64 = 62              # the processors
EM_AARCH64 = 183
PT_LOAD = 1                 # the type of a segment that is loaded
SHT_SYMTAB = 2              # the types of the two sections with a table
SHT_RELA = 4
SHF_ALLOC = 2               # a flag of a section: it is loaded
SHF_EXECINSTR = 4           # another one: it has code
SHN_UNDEF = 0               # instead of the section of a symbol: it isn't
                            # defined in this file
SHN_LORESERVE = 0xff00      # from this number on: the symbol is in no section
STT_OBJECT = 1              # the type of a symbol: a variable
STT_FUNC = 2                # a function
STT_SECTION = 3             # the start of a section

# The sections of an image with COVERAGE=1. Two are loaded: the counters, and
# the bits that note how the conditions of a decision come out (MC/DC).
COVERAGE_COUNTERS = '__llvm_prf_cnts'
COVERAGE_BITS = '__llvm_prf_bits'
# The others only stay in the file: a record for each function with counters,
# the names of these functions, and the places in the source that the counters
# are for (two sections).
COVERAGE_RECORDS = '__llvm_prf_data'
COVERAGE_NAMES = '__llvm_prf_names'
COVERAGE_LOADED = [COVERAGE_COUNTERS, COVERAGE_BITS]
COVERAGE_NOT_LOADED = [COVERAGE_RECORDS, COVERAGE_NAMES, '__llvm_covmap',
                       '__llvm_covfun']


# A file that can't be read, or that isn't as it has to be. "raise
# ImageError(text)" leaves all functions up to the one that shows the text.
class ImageError(Exception):
    pass


# A section.
class Section:
    def __init__(self, name, kind, flags, address, offset, size, link, info):
        self.name = name            # such as .text
        self.type = kind            # SHT_...
        self.flags = flags          # SHF_...
        self.address = address      # where it is in the memory (in an image)
        self.offset = offset        # where it is in the ELF file
        self.size = size            # its size in bytes
        self.link = link            # SHT_SYMTAB: the number of the section that
                                    # has the names of the symbols
        self.info = info            # SHT_RELA: the number of the section that
                                    # the relocations are for


# A symbol.
class Symbol:
    def __init__(self, name, binding, kind, section, value, size):
        self.name = name
        self.binding = binding      # STB_...: whether other files can see it
        self.type = kind            # STT_...
        self.section = section      # the number of its section, or SHN_...
        self.value = value          # its address; in an object, its place in
                                    # the section
        self.size = size            # its size in bytes


# A relocation.
class Relocation:
    def __init__(self, section, offset, kind, symbol, addend):
        self.section = section      # the section that it is for
        self.offset = offset        # the place in this section
        self.type = kind            # R_...: how the address is written there
        self.symbol = symbol        # the symbol whose address is written
        self.addend = addend        # what is added to this address


# An ELF file.
class Elf:
    def __init__(self, data, start):
        # The bytes of the file, and where the ELF file starts in them. This is
        # 0, but for an object in a library.
        self.data = data
        self.start = start
        self.type = 0               # ET_...
        self.machine = 0            # EM_...
        self.entry = 0              # the address where an image starts
        self.segment_types = []     # PT_... of each segment
        self.loaded_end = 0         # the address behind the last byte of the
                                    # memory that an image needs
        self.sections = []
        self.symbols = []

    # Returns the bytes of a section.
    def contents(self, section):
        start = self.start + section.offset
        return self.data[start:start + section.size]

    # Returns the relocations for the sections that are loaded.
    def relocations(self):
        relocations = []
        for table in self.sections:
            if table.type != SHT_RELA:
                continue
            section = self.sections[table.info]
            if section.flags & SHF_ALLOC == 0:
                continue
            # iter_unpack() goes through an array of structures.
            for offset, info, addend in RELOCATION.iter_unpack(
                    self.contents(table)):
                # r_info has two numbers: the upper half is the number of the
                # symbol, the lower half the type.
                symbol = self.symbols[info >> 32]
                relocations.append(Relocation(section, offset,
                                              info & 0xffffffff, symbol,
                                              addend))
        return relocations


# Returns the text at a place of some bytes. It ends with a zero byte, as in C.
def text_at(data, place):
    return data[place:data.index(b'\0', place)].decode()


# Reads an ELF file.
#
#   name       its name, for the message if it isn't one
#   data       the bytes of the file that it is in
#   start      where it starts in them
#   returns    the ELF file (class Elf)
def read_elf(name, data, start):
    if not data.startswith(ELF64_LITTLE_ENDIAN, start):
        raise ImageError('%s isn\'t a little-endian ELF64 file' % name)

    # The members of the header, with the names of the ABI: phoff is the place
    # of the program headers and phnum their number, shoff and shnum are the
    # same for the section headers, and shstrndx is the number of the section
    # that has the names of the sections.
    (ident, kind, machine, version, entry, phoff, shoff, flags, ehsize,
     phentsize, phnum, shentsize, shnum, shstrndx) = ELF_HEADER.unpack_from(
         data, start)
    elf = Elf(data, start)
    elf.type = kind
    elf.machine = machine
    elf.entry = entry

    for i in range(phnum):
        # A segment has file_size bytes in the file and memory_size bytes in the
        # memory: the rest are the variables that start with 0 (.bss).
        (kind, flags, offset, address, physical_address, file_size,
         memory_size, alignment) = PROGRAM_HEADER.unpack_from(
             data, start + phoff + i * PROGRAM_HEADER.size)
        elf.segment_types.append(kind)
        if kind == PT_LOAD and address + memory_size > elf.loaded_end:
            elf.loaded_end = address + memory_size

    # The place of the section with the names: the fifth member of its header.
    header = SECTION_HEADER.unpack_from(
        data, start + shoff + shstrndx * SECTION_HEADER.size)
    names = start + header[4]
    for i in range(shnum):
        # name_offset is the place of its name in that section.
        (name_offset, kind, flags, address, offset, size, link, info,
         alignment, entry_size) = SECTION_HEADER.unpack_from(
             data, start + shoff + i * SECTION_HEADER.size)
        elf.sections.append(Section(text_at(data, names + name_offset), kind,
                                    flags, address, offset, size, link, info))
    read_symbols(elf)
    return elf


# Reads the symbols of an ELF file, whose sections are already known.
def read_symbols(elf):
    for section in elf.sections:
        if section.type != SHT_SYMTAB:
            continue
        names = elf.start + elf.sections[section.link].offset
        for (name_offset, info, other, index, value,
             size) in SYMBOL.iter_unpack(elf.contents(section)):
            # st_info has two numbers of 4 bits: the binding and the type.
            elf.symbols.append(Symbol(text_at(elf.data, names + name_offset),
                                      info >> 4, info & 15, index, value,
                                      size))


# Reads an ELF file that isn't in a library.
#
#   path       its name
#   returns    the ELF file (class Elf)
def read_elf_file(path):
    # The letter b stands for binary files, as in fopen() of C.
    with open(path, 'rb') as file:
        return read_elf(path, file.read(), 0)


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
