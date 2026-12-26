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
# Writes the counters of a program as a profile, the file in which a program on
# a computer leaves its counters for the tools of LLVM. A profile has:
#
#   - a header with the sizes of the other parts
#   - a record for each function: which counters it has
#   - the counters
#   - the bytes with the bits of the decisions (MC/DC)
#   - the names of the functions
#
# The counters and the bits are in the log. The records and the names are only
# in the ELF file: JetOS doesn't load them. So the image has to be found that
# the log is of. The checksum of its code, which the kernel has printed, tells
# it.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in coverage_report.py;
# written anew in simple steps with comments, for readers who know C better than
# Python.

import glob
import os
import struct
import subprocess
import sys
import zlib

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from common import elf_file
from common import settings
from coverage.console_log import COUNTER_SIZE, CoverageError

HELP = '''\
Usage: misc/scripts/coverage/coverage_report.py uses this file; it isn't run by
itself.

It writes the counters of a program as a profile for the tools of LLVM.

How to run the tests and get the report, from the top-level directory:

    make coverage
'''

# The files of the images.
KERNEL_IMAGE = 'pok.elf'
PARTITION_IMAGE = 'part.elf'

# The code and the constants of the kernel begin at this symbol, those of a
# partition with the section .text.
KERNEL_BEGIN = '__pok_begin'

# The header of a profile: 19 numbers of 64 bits. They are described in
# write_profile() below, and in InstrProfData.inc of LLVM 23.
HEADER = struct.Struct('<19Q')
MAGIC = 0xff6c70726f667281          # the first number: this is a profile
VERSION = 11                        # the version of its format
RECORD_SIZE = 72                    # the bytes of the record of a function
UNIT_SIZE = 8                       # some parts are filled up to a multiple of
                                    # this
LAST_VALUE_KIND = 2                 # the last number: a constant of LLVM

# Constants of the ELF format, with their names there.
STT_FILE = 4                # the type of a symbol: the name of a source file
STB_LOCAL = 0               # the binding of a symbol: static in C


# An image that is built with COVERAGE=1.
class Image:
    def __init__(self, path, elf, code):
        self.path = path
        self.elf = elf              # its contents (class Elf in elf_file.py)
        self.code = code            # the checksum of its code and constants

    # Returns whether it is the kernel, not a partition.
    def is_kernel(self):
        return os.path.basename(self.path) == KERNEL_IMAGE


# Runs a tool of LLVM. A warning stops the script too: the tools only warn if
# counters don't belong to the code.
#
#   command    the name of the tool and its arguments
#   text       what the tool reads from its standard input
#   returns    what it has written to its standard output
def run_tool(command, text):
    # stdout and stderr of the tool come back as bytes, not as text.
    done = subprocess.run(command, input=text.encode(),
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if done.returncode != 0 or len(done.stderr) > 0:
        raise CoverageError('%s: %s' % (command[0], done.stderr.decode()))
    return done.stdout.decode()


# ----------------------------------------------------------------------------
# The images
# ----------------------------------------------------------------------------

# Returns the directory where make COVERAGE=1 builds for a board.
def build_directory(board):
    return os.path.join(settings.ROOT, 'build', board + '-coverage')


# Returns a section of an ELF file, or None if it has no section with this name.
def section_named(elf, name):
    for section in elf.sections:
        if section.name == name:
            return section
    return None


# Computes the checksum that the kernel prints for an image: the CRC-32 of its
# code and constants (code_crc() in coverage.c). They are everything that is
# loaded before the counters.
#
#   elf         the image (class Elf)
#   counters    its section with the counters (class Section)
def code_checksum(elf, counters):
    text = section_named(elf, '.text')
    begin = text.address
    for symbol in elf.symbols:
        if symbol.name == KERNEL_BEGIN:
            begin = symbol.value
    # The place in the file: as far before that of .text as in the memory.
    start = text.offset - (text.address - begin)
    return zlib.crc32(elf.data[start:counters.offset])


# Finds the images that are built for a board.
#
#   returns    a table: for each project, such as "tests/mutex", the list of its
#              images (class Image)
def read_images(board):
    build = build_directory(board)
    paths = []
    for name in (KERNEL_IMAGE, PARTITION_IMAGE):
        # "**" stands for any directories, also for none.
        paths.extend(glob.glob(os.path.join(build, '**', name),
                               recursive=True))
    images = {}
    for path in sorted(paths):
        elf = elf_file.read_elf_file(path)
        counters = section_named(elf, elf_file.COVERAGE_COUNTERS)
        if counters is None:
            continue
        # tests/mutex/pok.elf belongs to the project tests/mutex, and
        # tests/mutex/P1/part.elf too. relpath() gives this short name, and
        # dirname() takes away its last part.
        project = os.path.dirname(os.path.relpath(path, build))
        if os.path.basename(path) == PARTITION_IMAGE:
            project = os.path.dirname(project)
        if project not in images:
            images[project] = []
        images[project].append(Image(path, elf, code_checksum(elf, counters)))
    return images


# Returns the image of a project that has a checksum, or None.
#
#   images    the images of the project (class Image)
#   code      the checksum
def image_with_code(images, code):
    for image in images:
        if image.code == code:
            return image
    return None


# Finds out which project a system is: the one that has an image for each of its
# programs.
#
#   images      the images of all projects, as read_images() returns them
#   programs    the programs of the system (console_log.py)
#   returns     the name of the project, or None
def project_of(images, programs):
    for project in sorted(images):
        has_all = True
        for program in programs:
            if image_with_code(images[project], program.code) is None:
                has_all = False
        if has_all:
            return project
    return None


# ----------------------------------------------------------------------------
# The profile
# ----------------------------------------------------------------------------

# Returns some bytes with zeros after them, up to a multiple of UNIT_SIZE.
def filled_up(data):
    rest = len(data) % UNIT_SIZE
    if rest == 0:
        return data
    # bytes(3) are three zero bytes.
    return data + bytes(UNIT_SIZE - rest)


# Writes the profile of a program.
#
#   path       the name of the file
#   elf        its image (class Elf)
#   program    its counters (class Program in console_log.py)
def write_profile(path, elf, program):
    records = section_named(elf, elf_file.COVERAGE_RECORDS)
    names = section_named(elf, elf_file.COVERAGE_NAMES)
    counters = section_named(elf, elf_file.COVERAGE_COUNTERS)
    bits = section_named(elf, elf_file.COVERAGE_BITS)
    record_bytes = elf.contents(records)
    name_bytes = elf.contents(names)
    counter_bytes = program.counter_bytes()
    bit_bytes = bytes(program.bits)

    header = HEADER.pack(
        MAGIC,
        VERSION,
        0,                                  # no identifiers of the image
        len(record_bytes) // RECORD_SIZE,   # the number of the records
        0,                                  # no zeros before the counters
        len(counter_bytes) // COUNTER_SIZE,     # the number of the counters
        0,                                  # no zeros after them
        len(bit_bytes),
        # The number of the zeros after the bits.
        len(filled_up(bit_bytes)) - len(bit_bytes),
        0, 0, 0,                            # no counters of a graphics card
        len(name_bytes),
        # A record says how far away from it the counters and the bits of its
        # function are in the image. For this, the distances between the
        # sections are needed.
        counters.address - records.address,
        bits.address - records.address,
        names.address,                      # where the names are in the image
        0, 0,                               # nothing of C++
        LAST_VALUE_KIND)

    os.makedirs(os.path.dirname(path), exist_ok=True)
    # The letter b stands for binary files, as in fopen() of C.
    with open(path, 'wb') as file:
        file.write(header)
        file.write(record_bytes)
        file.write(counter_bytes)
        file.write(filled_up(bit_bytes))
        file.write(filled_up(name_bytes))


# ----------------------------------------------------------------------------
# The names of the functions
# ----------------------------------------------------------------------------

# Checks that no two functions in a file have the same name in the profiles: the
# tools would add their counters.
#
# This can happen with static functions. Such a name has only the last part of
# the name of the source, for example time.c:find, and two sources in different
# directories can both be called time.c. A static function of a header is no
# mistake: it is the same function in each source that includes the header.
#
#   path    the file with the code: an image, or an object
def check_names(path):
    elf = elf_file.read_elf_file(path)
    names = []                  # the names of the static functions
    addresses = ''              # their addresses, each on a line of its own
    source = ''
    for symbol in elf.symbols:
        if symbol.type == STT_FILE:
            # The static functions of this source come after its name.
            source = symbol.name
        elif symbol.type == elf_file.STT_FUNC and symbol.binding == STB_LOCAL:
            names.append(source + ':' + symbol.name)
            addresses += '0x%x\n' % symbol.value

    # The answer has a line for each address with its place in the sources, such
    # as "/src/jetos/kernel/core/time.c:120:0".
    places = run_tool(['llvm-symbolizer', '--obj=' + path, '--functions=none',
                       '--no-inlines'], addresses).split()
    if len(places) != len(names):
        raise CoverageError('%s: a function without a place' % path)

    place_of = {}               # a table: the place of the function with a name
    for i in range(len(names)):
        name = names[i]
        # normpath() makes "/src/jetos/x.h" of "/src/jetos/kernel/../x.h".
        place = os.path.normpath(places[i])
        if name not in place_of:
            place_of[name] = place
        elif place_of[name] != place:
            raise CoverageError('%s: the counters of two functions have the '
                                'same name, %s (%s and %s): rename one of them'
                                % (path, name, place_of[name], place))


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
