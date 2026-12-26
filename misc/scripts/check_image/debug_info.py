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
# Reads from the debug information of an image which files its code was compiled
# from, and by which compiler. The DWARF Debugging Information Format, version
# 5, describes these sections:
#
#   .debug_info           a unit for each object, one after the other. A unit
#                         has a header and entries; the first entry is about the
#                         whole source file: read_compile_units() reads it
#   .debug_abbrev         the abbreviations: which attributes an entry has, and
#                         in which form each one is written
#   .debug_str            the texts of the entries
#   .debug_str_offsets    the places of these texts, by their numbers
#   .debug_line           the table of the lines of each unit. Its header has
#                         the names of the source and of all headers, with a
#                         checksum of each file: read_sources() reads them
#   .debug_line_str       the texts for this table
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in elfcheck.py; written
# anew in simple steps with comments, for readers who know C better than Python.

import os
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from common.elf_file import ImageError, text_at

HELP = '''\
Usage: misc/scripts/check_image/elfcheck.py uses this file; it isn't run by
itself.

It reads from the debug information of an image which files its code was
compiled from, and by which compiler.

How to check the machine code of an image, from the top-level directory:

    make mutex
'''

DWARF_VERSION = 5

# The names of the following constants are those of the DWARF standard.

# The kind of the first entry of a unit.
DW_TAG_COMPILE_UNIT = 0x11

# The attributes of this entry that are needed: the name of the source, the
# compiler, and where the places of its texts start in .debug_str_offsets.
DW_AT_NAME = 0x03
DW_AT_PRODUCER = 0x25
DW_AT_STR_OFFSETS_BASE = 0x72

# The forms of a text: the text itself, its place in .debug_str, its place in
# .debug_line_str, and its number in .debug_str_offsets (five forms, which
# differ in the size of the number).
DW_FORM_STRING = 0x08
DW_FORM_STRP = 0x0e
DW_FORM_LINE_STRP = 0x1f
DW_FORM_STRX = [0x1a, 0x25, 0x26, 0x27, 0x28]

# The value of the attribute is in the abbreviation, not in the entry.
DW_FORM_IMPLICIT_CONST = 0x21
# Sixteen bytes, here a checksum.
DW_FORM_DATA16 = 0x1e

# The forms with a number of a variable length: strx, udata, addrx, loclistx and
# rnglistx.
VARIABLE_FORMS = [0x1a, 0x0f, 0x1b, 0x22, 0x23]

# The other forms have a fixed size: how many bytes it is.
FIXED_FORMS = {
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

# What the header of a table of lines has about a directory or a file: its name,
# the number of its directory, and its checksum.
DW_LNCT_PATH = 1
DW_LNCT_DIRECTORY = 2
DW_LNCT_MD5 = 5

# The sizes of the first members of a unit and of a table of lines, in bytes.
LENGTH_SIZE = 4
VERSION_SIZE = 2
# The size of a place in .debug_str_offsets.
PLACE_SIZE = 4
MD5_SIZE = 16


# Reads some bytes, one value after the other: like a pointer in C that each
# read moves on (*p++).
class Reader:
    def __init__(self, data, place):
        self.data = data            # the bytes
        self.place = place          # where the next value starts

    # Goes on without reading.
    def skip(self, size):
        self.place = self.place + size

    # Returns the next bytes as they are.
    def read_bytes(self, size):
        start = self.place
        self.place = start + size
        return self.data[start:start + size]

    # Returns the next number, which has a fixed size (little-endian).
    def read_number(self, size):
        return int.from_bytes(self.read_bytes(size), 'little')

    # Returns the next number, which has a variable length (LEB128). Each byte
    # has seven bits of it, the lowest ones first. The highest bit of a byte
    # says whether another byte follows.
    def read_variable(self):
        value = 0
        shift = 0
        while True:
            byte = self.data[self.place]
            self.place = self.place + 1
            value = value | (byte & 0x7f) << shift
            shift = shift + 7
            if byte < 0x80:
                return value

    # Returns the next text, which ends with a zero byte.
    def read_text(self):
        text = text_at(self.data, self.place)
        # encode() makes bytes of it again: their number counts, not that of the
        # letters.
        self.place = self.place + len(text.encode()) + 1
        return text


# The first entry of a unit.
class CompileUnit:
    def __init__(self, source, compiler):
        self.source = source        # the name of the source file
        self.compiler = compiler    # such as "clang version 23.1.8 (...)"


# The value of an attribute.
class Value:
    def __init__(self, form, content):
        self.form = form            # DW_FORM_...
        self.content = content      # a number or, for DW_FORM_STRING, a text


# A directory or a file in the header of a table of lines.
class Entry:
    def __init__(self):
        self.path = ''              # its name
        self.directory = 0          # a file: the number of its directory
        self.checksum = None        # a file: its checksum, 16 bytes (MD5)


# Returns the contents of the sections with debug information, by their names.
def debug_sections(elf):
    sections = {}
    for section in elf.sections:
        if section.name.startswith('.debug_'):
            sections[section.name] = elf.contents(section)
    return sections


# ----------------------------------------------------------------------------
# The compilers
# ----------------------------------------------------------------------------

# Reads the first entry of each unit.
#
#   elf        the image (class Elf)
#   returns    the list of the entries (class CompileUnit)
def read_compile_units(elf):
    sections = debug_sections(elf)
    units = sections.get('.debug_info', b'')
    abbreviations = sections.get('.debug_abbrev', b'')

    found = []
    start = 0
    while start < len(units):
        # The header of the unit. Its length is that of what comes after it.
        unit = Reader(units, start)
        length = unit.read_number(LENGTH_SIZE)
        end = unit.place + length
        version = unit.read_number(VERSION_SIZE)
        if version != DWARF_VERSION:
            raise ImageError('debug information of DWARF %d' % version)
        # The kind of the unit and the size of an address.
        unit.skip(1 + 1)
        abbreviation = Reader(abbreviations, unit.read_number(PLACE_SIZE))

        values = read_first_entry(unit, abbreviation)
        found.append(CompileUnit(text_of(sections, values, DW_AT_NAME),
                                 text_of(sections, values, DW_AT_PRODUCER)))
        start = end
    return found


# Reads the attributes of the first entry of a unit.
#
#   unit            what comes after the header of the unit (class Reader)
#   abbreviation    the abbreviations for this unit (class Reader)
#   returns         a table with the values (class Value) by the attributes
def read_first_entry(unit, abbreviation):
    # An entry begins with the number of its abbreviation. The one of the first
    # entry is also the first one in the list of the abbreviations.
    number = unit.read_variable()
    first = abbreviation.read_variable()
    tag = abbreviation.read_variable()
    if first != number or tag != DW_TAG_COMPILE_UNIT:
        raise ImageError('a compile unit that can\'t be read')
    # Whether there are entries that belong to this one.
    abbreviation.skip(1)

    values = {}
    while True:
        attribute = abbreviation.read_variable()
        form = abbreviation.read_variable()
        if attribute == 0:
            # Two zeros are the end of the abbreviation.
            return values
        if form == DW_FORM_IMPLICIT_CONST:
            # None of these values is needed.
            abbreviation.read_variable()
        elif form in VARIABLE_FORMS:
            values[attribute] = Value(form, unit.read_variable())
        elif form == DW_FORM_STRING:
            values[attribute] = Value(form, unit.read_text())
        elif form in FIXED_FORMS:
            size = FIXED_FORMS[form]
            values[attribute] = Value(form, unit.read_number(size))
        else:
            raise ImageError('the form 0x%x of an attribute' % form)


# Returns the text of an attribute; it is empty if the entry doesn't have this
# attribute.
#
#   sections     the contents of the sections (debug_sections())
#   values       the attributes of the entry (read_first_entry())
#   attribute    DW_AT_...
def text_of(sections, values, attribute):
    if attribute not in values:
        return ''
    form = values[attribute].form
    content = values[attribute].content
    if form == DW_FORM_STRING:
        return content
    if form == DW_FORM_LINE_STRP:
        return text_at(sections['.debug_line_str'], content)
    if form == DW_FORM_STRP:
        return text_at(sections['.debug_str'], content)
    if form in DW_FORM_STRX:
        # The number of the text: its place is in the list of this unit.
        start = values[DW_AT_STR_OFFSETS_BASE].content
        places = Reader(sections['.debug_str_offsets'],
                        start + content * PLACE_SIZE)
        return text_at(sections['.debug_str'], places.read_number(PLACE_SIZE))
    raise ImageError('the form 0x%x of a text' % form)


# ----------------------------------------------------------------------------
# The sources
# ----------------------------------------------------------------------------

# Finds the files that the code of an image was compiled from, also the headers.
#
#   elf        the image (class Elf)
#   returns    a table with the checksum (MD5) of each file by its name. The
#              checksum is None for an assembly file: the assembler writes none
def read_sources(elf):
    sections = debug_sections(elf)
    tables = sections.get('.debug_line', b'')
    texts = sections.get('.debug_line_str', b'')

    found = {}
    start = 0
    while start < len(tables):
        # The header of the table. Its length is that of what comes after it.
        table = Reader(tables, start)
        length = table.read_number(LENGTH_SIZE)
        end = table.place + length
        # The version, the sizes of an address and of a segment, the length of
        # the header, and five numbers of a byte each.
        table.skip(VERSION_SIZE + 1 + 1 + LENGTH_SIZE + 5)
        # The number of the opcodes plus 1, and a byte for each opcode.
        opcodes = table.read_number(1) - 1
        table.skip(opcodes)

        directories = read_entries(table, texts)
        files = read_entries(table, texts)
        for file in files:
            # The first directory is that of the compilation; the names of the
            # others start there, unless they start with a /. join() puts the
            # names together, and normpath() takes parts such as "a/../" away.
            directory = directories[file.directory]
            name = os.path.normpath(os.path.join(
                directories[0].path, directory.path, file.path))
            found[name] = file.checksum
        start = end
    return found


# Reads the list of the directories, or that of the files, from the header of a
# table of lines. It begins with a description of the entries.
#
#   table      the place of the list (class Reader); afterwards, that after it
#   texts      the contents of .debug_line_str
#   returns    the entries (class Entry)
def read_entries(table, texts):
    # What each entry has (DW_LNCT_...), and in which form.
    description = []
    count = table.read_number(1)
    for i in range(count):
        kind = table.read_variable()
        form = table.read_variable()
        description.append((kind, form))

    entries = []
    count = table.read_variable()
    for i in range(count):
        entry = Entry()
        for kind, form in description:
            if form == DW_FORM_LINE_STRP:
                content = text_at(texts, table.read_number(PLACE_SIZE))
            elif form == DW_FORM_DATA16:
                content = table.read_bytes(MD5_SIZE)
            elif form in VARIABLE_FORMS:
                content = table.read_variable()
            else:
                raise ImageError('the form 0x%x of a file' % form)

            if kind == DW_LNCT_PATH:
                entry.path = content
            elif kind == DW_LNCT_DIRECTORY:
                entry.directory = content
            elif kind == DW_LNCT_MD5:
                entry.checksum = content
        entries.append(entry)
    return entries


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
