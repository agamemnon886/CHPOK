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
# Finds the files that an image is made of: the objects, also those in the
# libraries, with the addresses that their sections have in the image. The
# linker writes this down in the map of the image, a text file with the name
# <image>.map:
#
#        VMA      LMA   Size Align Out     In      Symbol
#   40001000 40001000   ac55    16 .text
#   40001000 40001000    aee    16         build/.../P1/main.o:(.text)
#   40001000 40001000    13e     1                 main
#   40001af0 40001af0    5b4    16         build/.../libc.a(error.o):(.text)
#
# The numbers are hexadecimal, but for the alignment. Only the lines with a file
# and its section (column "In") are read here.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in elfcheck.py; written
# anew in simple steps with comments, for readers who know C better than Python.

import os
import re
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from check_image import library
from common import command_line
from common import elf_file
from common.elf_file import ImageError

HELP = '''\
Usage: misc/scripts/check_image/elfcheck.py uses this file; it isn't run by
itself.

It finds the files that an image is made of, from the map that the linker
writes.

How to check the machine code of an image, from the top-level directory:

    make mutex
'''

# A line of the map with a section of a file. The parts in parentheses are the
# address, the size, the name of the file and the name of the section.
# Example: "  40001000  40001000  aee  16      build/P1/main.o:(.text)"
SECTION_LINE = re.compile(r'^ *([0-9a-f]+) +[0-9a-f]+ +([0-9a-f]+) +\d+ +'
                          r'(\S.*):\(([^()]+)\)$', re.MULTILINE)

# The name of an object in a library. The parts in parentheses are the name of
# the library and that of the object.
# Example: "build/x86_64-qemu/lib/libc.a(error.o)"
OBJECT_IN_LIBRARY = re.compile(r'(.*\.a)\((.*)\)')

# What the map has instead of a file for the sections that the linker makes
# itself, such as the table of the symbols.
LINKER = '<internal>'


# A file that is linked into an image.
class Input:
    def __init__(self, name, elf):
        # Its name in the map.
        self.name = name
        # The ELF file (class Elf).
        self.elf = elf
        # addresses[name of a section] is the address of this section in the
        # image. A section that isn't in the image has no entry.
        self.addresses = {}

    # Returns the size of its section with a name, or None if it has none.
    def size_of(self, name):
        for section in self.elf.sections:
            if section.name == name:
                return section.size
        return None


# Finds the files that an image is made of.
#
#   image      the name of the image
#   returns    the list of the files (class Input), and the set of the names of
#              the sections that the linker made itself
def read_inputs(image):
    with open(image + '.map', encoding='utf-8') as file:
        text = file.read()

    # The files by their names in the map. This is a list for each name, as two
    # objects in a library can have the same name.
    files = {}
    # The libraries that are already read, by their names.
    libraries = {}
    made_by_linker = set()

    # findall() gives the parts in parentheses for each line that fits.
    for address, size, name, section in SECTION_LINE.findall(text):
        size = int(size, 16)
        if name == LINKER:
            if size > 0:
                made_by_linker.add(section)
            continue
        if name not in files:
            files[name] = read_files(name, libraries)
        # With COVERAGE=1, a file has a section with counters for each of its
        # functions, all with the same name. They don't refer to any code.
        if (size > 0 and section not in elf_file.COVERAGE_LOADED
                and section not in elf_file.COVERAGE_NOT_LOADED):
            file = file_with_section(name, files[name], section, size)
            file.addresses[section] = int(address, 16)

    inputs = []
    for name in files:
        inputs.extend(files[name])
    return inputs, made_by_linker


# Finds the file that a line of the map is about.
#
#   name       the name of the file in the map
#   files      the files with this name; usually there is only one
#   section    the name of the section
#   size       its size, which tells apart two files with the same name
#   returns    the file
def file_with_section(name, files, section, size):
    found = []
    for file in files:
        if file.size_of(section) == size:
            found.append(file)
    if len(found) != 1 or section in found[0].addresses:
        raise ImageError('the section %s of %s isn\'t clear' % (section, name))
    return found[0]


# Reads the files that a name in the map stands for.
#
#   name         the name of a file, or that of an object in a library
#   libraries    the libraries that are already read (library.Library), by
#                their names. A library is added here when it is read, because
#                the map has many of its objects
#   returns      the list of the files (class Input)
def read_files(name, libraries):
    found = OBJECT_IN_LIBRARY.fullmatch(name)
    if found is None:
        return [Input(name, elf_file.read_elf_file(name))]

    path = found.group(1)
    if path not in libraries:
        libraries[path] = library.read_library(path)
    files = []
    for place in libraries[path].objects[found.group(2)]:
        elf = elf_file.read_elf(name, libraries[path].data, place)
        files.append(Input(name, elf))
    return files


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
