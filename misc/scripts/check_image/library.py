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
# Reads static libraries, such as libc.a. Such a file is an archive: it has many
# objects, one after the other, each with a header before it:
#
#   !<arch>               the first 8 bytes, with the end of the line
#   header, index         which object defines which symbol, for the linker
#   header, long names    the names of the objects that don't fit in a header
#   header, x.o           the objects
#   header, y.o
#   ...
#
# A header has 60 characters. The first 16 are the name of the object, and the
# 10 from the place 48 on are its size as a decimal number, both filled up with
# spaces. The name is
#
#   x.o/                  the name itself, with a / at its end
#   /18                   the place of the name in the long names, here 18
#   / or /SYM64/          the index
#   //                    the long names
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
from common.elf_file import ImageError

HELP = '''\
Usage: misc/scripts/check_image/elfcheck.py uses this file; it isn't run by
itself.

It reads static libraries, such as libc.a.

How to check the machine code of an image, from the top-level directory:

    make mutex
'''

# The first bytes of an archive.
START = b'!<arch>\n'

# The size of a header, and the places of the name and of the size in it.
HEADER_SIZE = 60
NAME_END = 16
SIZE_START = 48
SIZE_END = 58

# How many bytes a number in the index has, by the name of the index.
NUMBER_SIZE = {'/': 4, '/SYM64/': 8}

# The name of the long names.
LONG_NAMES = '//'


# A library.
class Library:
    def __init__(self, data):
        self.data = data            # the bytes of its file
        # objects[name] is the list of the places in data where the objects with
        # this name start. Two objects can have the same name (from source files
        # in two directories).
        self.objects = {}


# Returns the bytes of a library.
def read_bytes(path):
    # The letter b stands for binary files, as in fopen() of C.
    with open(path, 'rb') as file:
        data = file.read()
    if not data.startswith(START):
        raise ImageError('%s isn\'t a library' % path)
    return data


# Reads a header.
#
#   data       the bytes of the library
#   place      where the header starts
#   returns    the name in it, and the size of what follows it
def read_header(data, place):
    header = data[place:place + HEADER_SIZE]
    # decode() makes text of bytes, and rstrip() takes the spaces away at its
    # end.
    name = header[:NAME_END].decode().rstrip()
    return name, int(header[SIZE_START:SIZE_END])


# Reads a library and finds the objects in it.
#
#   path       the name of its file
#   returns    the library (class Library)
def read_library(path):
    data = read_bytes(path)
    library = Library(data)
    long_names = b''
    place = len(START)
    while place < len(data):
        name, size = read_header(data, place)
        place = place + HEADER_SIZE
        if name == LONG_NAMES:
            long_names = data[place:place + size]
        elif name not in NUMBER_SIZE:
            if name.startswith('/'):
                # A long name: it ends with a / and the end of the line.
                start = int(name[1:])
                end = long_names.index(b'\n', start)
                name = long_names[start:end].decode()
            name = name.rstrip('/')
            if name not in library.objects:
                library.objects[name] = []
            library.objects[name].append(place)
        # Every header starts at an even place.
        place = place + size + size % 2
    return library


# Returns the symbols that the objects of a library define, from its index. The
# index has the number of the symbols, then for each one the place of its
# object, then their names, each with a zero byte at its end.
#
#   path       the name of its file
#   returns    the list of the names. It has a symbol twice if two objects
#              define it
def defined_symbols(path):
    data = read_bytes(path)
    name, size = read_header(data, len(START))
    if name not in NUMBER_SIZE:
        raise ImageError('%s is a library without an index' % path)
    number_size = NUMBER_SIZE[name]

    start = len(START) + HEADER_SIZE
    # These numbers have the highest byte first (big-endian).
    count = int.from_bytes(data[start:start + number_size], 'big')
    names_start = start + number_size * (1 + count)
    # Split the rest at the zero bytes, but only as often as there are names.
    names = data[names_start:].split(b'\0', count)

    symbols = []
    for i in range(count):
        symbols.append(names[i].decode())
    return symbols


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
