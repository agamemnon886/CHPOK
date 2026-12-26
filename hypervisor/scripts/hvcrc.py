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
# Writes the CRC-32 of the image of the hypervisor into the image, after the
# link. When the hypervisor starts, it computes the CRC of its image again
# (hypervisor/core/crc.c) and stops if the two differ.
#
# The linker script (hypervisor/bsps/*/ldscripts/hv.lds) has two symbols for it:
#
#   hv_image_begin    the first byte that the CRC covers
#   hv_image_crc      the end of these bytes; the CRC itself is here, in 4 bytes
#
# hv.elf has only one segment, and the loaders of QEMU copy it into the memory
# as it is. So the bytes in the file are those that the hypervisor sees. The CRC
# is the one of zlib and Ethernet (IEEE 802.3).
#
# Modified by Kirill Brazhnikov, 2026-11-08: arm64 images too (QEMU's ELF
# loader copies the segment unchanged as well).
#
# Modified by Kirill Brazhnikov, 2026-11-15: the comments name bsps/*/hv.lds
# and core/crc.c (it was arch/ and src/).
#
# Modified by Kirill Brazhnikov, 2026-12-25: -h and --help show how to run it,
# and so does a call without arguments.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the help names the image where make
# puts it; moved from hypervisor/hvcrc.py; the comments name the files by their
# new places; written anew in simple steps with comments, for readers who know C
# better than Python; common/elf_file.py reads the image.

import os
import struct
import sys
import zlib

# The directory misc/scripts: the lines "from common import ..." below look
# there for the other scripts, as #include does with the option -I of a C
# compiler.
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[0] = os.path.join(HERE, '..', '..', 'misc', 'scripts')
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from common import elf_file
from common.elf_file import ImageError

HELP = '''\
Usage: python3 hypervisor/scripts/hvcrc.py [--check] HV.elf
       python3 hypervisor/scripts/hvcrc.py -h | --help

Writes the CRC-32 of the image of the hypervisor into the image, as the build
does after the link. The hypervisor compares it when it starts.

Options:
  --check      write nothing: compare the CRC in the image with the one of its
               bytes; the exit status is 1 if they differ
  -h, --help   show this help

How to run it, from the top-level directory, after make hv:

    python3 hypervisor/scripts/hvcrc.py --check \\
        build/x86_64-qemu/hypervisor/examples/hv-two-vms/hv.elf
'''

# The CRC in the image: a number of 32 bits, little-endian.
CRC = struct.Struct('<I')


# The bytes that the CRC covers.
class Covered:
    def __init__(self, start, end):
        self.start = start          # the place of the first one in the file
        self.end = end              # the place behind the last one: the CRC


# Returns the address of a symbol.
def address_of(elf, name):
    for symbol in elf.symbols:
        if symbol.name == name:
            return symbol.value
    raise ImageError('no symbol %s (see hv.lds)' % name)


# Finds the bytes that the CRC covers.
#
#   path       the name of the image
#   data       the bytes of the file
#   returns    their places (class Covered)
def find_covered(path, data):
    if len(data) < elf_file.ELF_HEADER.size:
        raise ImageError('not an ELF file')
    if not data.startswith(elf_file.ELF64_LITTLE_ENDIAN):
        raise ImageError('not a little-endian ELF64 file')
    # The members of the header, with the names of the ABI: phoff is the place
    # of the table of the segments, phentsize the size of an entry, and phnum
    # their number.
    (ident, kind, machine, version, entry, phoff, shoff, flags, ehsize,
     phentsize, phnum, shentsize, shnum,
     shstrndx) = elf_file.ELF_HEADER.unpack_from(data)
    if machine not in (elf_file.EM_X86_64, elf_file.EM_AARCH64):
        raise ImageError('not an x86-64 or AArch64 ELF file')

    # The entries of the segments that are loaded.
    segments = []
    for i in range(phnum):
        segment = elf_file.PROGRAM_HEADER.unpack_from(data,
                                                      phoff + i * phentsize)
        # Its type is the first member.
        if segment[0] == elf_file.PT_LOAD:
            segments.append(segment)
    if len(segments) != 1:
        raise ImageError('%d loadable segments, hv.lds makes one'
                         % len(segments))
    # offset is its place in the file, vaddr its address, and filesz its size.
    (kind, flags, offset, vaddr, paddr, filesz, memsz, align) = segments[0]

    # An address in the segment is as far from its start as the place in the
    # file is.
    elf = elf_file.read_elf(path, data, 0)
    start = address_of(elf, 'hv_image_begin') - vaddr + offset
    end = address_of(elf, 'hv_image_crc') - vaddr + offset
    segment_end = offset + filesz
    if (start < offset or end < start or end + CRC.size > segment_end
            or segment_end > len(data)):
        raise ImageError('the CRC word is not in the loaded bytes')
    return Covered(start, end)


# Runs the script, as HELP says.
#
#   arguments    the words after the name of the script
#   returns      the exit status: 0 if all is well, 1 if the CRCs differ
#                (--check) or the image can't be read, 2 if the arguments are
#                wrong
def main(arguments):
    only_check = False
    if len(arguments) == 2 and arguments[0] == '--check':
        only_check = True
        arguments = arguments[1:]
    if len(arguments) != 1 or arguments[0].startswith('-'):
        sys.stderr.write(HELP)
        return 2
    path = arguments[0]

    try:
        # The letter b stands for binary files, as in fopen() of C.
        with open(path, 'rb') as file:
            data = file.read()
        covered = find_covered(path, data)
    except (ImageError, OSError) as error:
        sys.stderr.write('hvcrc.py: %s: %s\n' % (path, error))
        return 1
    except (struct.error, LookupError, ValueError, OverflowError) as error:
        # A number in the file leads to a place outside of it, or a name isn't
        # a text.
        sys.stderr.write('hvcrc.py: %s: the ELF file is damaged (%s)\n'
                         % (path, error))
        return 1

    size = covered.end - covered.start
    computed = zlib.crc32(data[covered.start:covered.end])
    # unpack_from() returns a list with one number.
    stored = CRC.unpack_from(data, covered.end)[0]

    if only_check:
        print('%s: CRC-32 of %d bytes at offset %d: stored 0x%08x, '
              'computed 0x%08x' % (path, size, covered.start, stored, computed))
        if stored != computed:
            return 1
        return 0

    if stored != computed:
        # "r+b" stands for reading and writing a file that exists.
        with open(path, 'r+b') as file:
            file.seek(covered.end)
            file.write(CRC.pack(computed))
    print('%s: CRC-32 0x%08x of %d bytes' % (path, computed, size))
    return 0


if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    sys.exit(main(sys.argv[1:]))
