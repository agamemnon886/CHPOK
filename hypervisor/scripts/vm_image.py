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
# Finds out what a loader would put into the memory of a VM. An image (pok.elf)
# also has parts that aren't loaded. The hypervisor doesn't read ELF files: it
# only copies the bytes that this script finds. They are the same that QEMU
# loads if it runs the image without the hypervisor:
#
#   x86_64    The image has a Multiboot header, a structure in its first 8 KiB.
#             It says which part of the file is loaded, and where to.
#   arm64     The segments of the ELF file are loaded, each at its address. The
#             memory of a VM starts at 0x40000000. Its device tree comes first
#             (device_tree.py), so an image is loaded behind it.
#
# In both cases, zeros follow the bytes from the file: the variables without a
# value (.bss). The hypervisor writes them.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in hvconfig.py; written
# anew in simple steps with comments, for readers who know C better than Python.

import os
import struct
import sys

# The directories misc/scripts and hypervisor/scripts: the lines "import ..."
# below look there for the other scripts, as #include does with the option -I of
# a C compiler.
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[0] = os.path.join(HERE, '..', '..', 'misc', 'scripts')
sys.path.insert(1, HERE)
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from common import elf_file

HELP = '''\
Usage: hypervisor/scripts/hvconfig.py uses this file; it isn't run by itself.

It finds out what a loader would put into the memory of a VM.

How to build the hypervisor of an example, from the top-level directory:

    make hv
'''

# If somebody starts this file, it only shows its help. This comes before
# configuration.py is loaded, which needs a package of the build image.
if __name__ == '__main__':
    command_line.show_help(HELP)

from configuration import KIB, MIB, X86_64, ConfigError

# The Multiboot header (the Multiboot Specification, version 0.6.96): 8 numbers
# of 32 bits. They are described in load_multiboot().
MULTIBOOT_HEADER = struct.Struct('<8I')
MULTIBOOT_MAGIC = 0x1badb002        # its first number
MULTIBOOT_SEARCH = 8 * KIB          # it is in this part of the file,
MULTIBOOT_ALIGNMENT = 4             # at a multiple of this
# The first three numbers, which every header has. The others are only there if
# MULTIBOOT_ADDRESSES is set.
MULTIBOOT_START = struct.Struct('<3I')
MULTIBOOT_ADDRESSES = 1 << 16       # a flag: the header has the addresses
MULTIBOOT_VIDEO_MODE = 1 << 2       # another one: it asks for a video mode

# The memory of a VM on x86_64 starts at 0, but the first MiB isn't for the
# image.
X86_64_LOWEST = 1 * MIB

# The memory of a VM on arm64 starts here, as on the board "virt" of QEMU, and
# this much of it is for the device tree.
ARM64_MEMORY = 0x40000000
ARM64_DTB_SPACE = 64 * KIB


# A part of an ELF file that is loaded.
class Segment:
    def __init__(self, address, offset, file_size, memory_size):
        self.address = address              # where it is in the memory
        self.offset = offset                # where it is in the file
        self.file_size = file_size          # its bytes in the file
        self.memory_size = memory_size      # its bytes in the memory: the
                                            # others are zeros


# Reads the image of a VM and finds out what is loaded of it: sets vm.data,
# vm.load_addr, vm.bss_end and vm.entry.
#
#   vm       the VM (class VM in configuration.py)
#   board    the board that it runs on (class Board)
def load_image(vm, board):
    try:
        # The letter b stands for binary files, as in fopen() of C.
        with open(vm.image, 'rb') as file:
            data = file.read()
    except OSError as error:
        raise ConfigError('VM %s: %s' % (vm.name, error))

    # The first 4 bytes are the same in every ELF file. The next two say that it
    # is for 64 bits and little-endian.
    magic = elf_file.ELF64_LITTLE_ENDIAN
    if len(data) < elf_file.ELF_HEADER.size or data[:4] != magic[:4]:
        raise ConfigError('VM %s: %s is not an ELF file' % (vm.name, vm.image))
    # The third member of the header is the processor.
    header = elf_file.ELF_HEADER.unpack_from(data)
    if not data.startswith(magic) or header[2] != board.machine:
        raise ConfigError('VM %s: %s is not an %s image (build it for %s)'
                          % (vm.name, vm.image, board.arch, board.name))

    if board.arch == X86_64:
        load_multiboot(vm, data)
    else:
        load_segments(vm, data)


# Checks that the memory of a VM is large enough for its image.
#
#   start    the address where the memory of the VM starts
def check_fits(vm, start):
    needed = vm.bss_end - start
    if needed > vm.memory:
        # The first number is rounded up.
        raise ConfigError('VM %s: the image needs %d MiB of RAM, Memory is %d '
                          'MiB' % (vm.name, (needed + MIB - 1) // MIB,
                                   vm.memory // MIB))


# Checks that a VM starts to run in the bytes that are loaded.
def check_entry(vm):
    end = vm.load_addr + len(vm.data)
    if vm.entry < vm.load_addr or vm.entry >= end:
        raise ConfigError('VM %s: the entry point is outside the image'
                          % vm.name)


# ----------------------------------------------------------------------------
# x86_64
# ----------------------------------------------------------------------------

# Finds the Multiboot header of an image: three numbers, of which the first one
# is MULTIBOOT_MAGIC, and whose sum is 0.
#
#   data       the bytes of the file
#   returns    its place in the file, or None
def find_multiboot_header(data):
    end = min(len(data), MULTIBOOT_SEARCH)
    place = 0
    while place + MULTIBOOT_START.size <= end:
        magic, flags, checksum = MULTIBOOT_START.unpack_from(data, place)
        # The numbers have 32 bits, as if they were a uint32_t in C.
        total = (magic + flags + checksum) & 0xffffffff
        if magic == MULTIBOOT_MAGIC and total == 0:
            return place
        place += MULTIBOOT_ALIGNMENT
    return None


# Finds out what the Multiboot loader of QEMU loads.
#
#   data    the bytes of the file
def load_multiboot(vm, data):
    place = find_multiboot_header(data)
    if place is None:
        raise ConfigError('VM %s: %s has no Multiboot header'
                          % (vm.name, vm.image))
    magic, flags, checksum = MULTIBOOT_START.unpack_from(data, place)
    if (flags & MULTIBOOT_ADDRESSES == 0
            or place + MULTIBOOT_HEADER.size > len(data)):
        raise ConfigError('VM %s: the Multiboot header of %s gives no load '
                          'addresses' % (vm.name, vm.image))
    if flags & MULTIBOOT_VIDEO_MODE != 0:
        sys.stderr.write('hvconfig.py: VM %s: the requested video mode is '
                         'ignored\n' % vm.name)

    # The addresses in the memory: of the header itself, of the first byte that
    # is loaded, of the end of the bytes from the file, of the end of the zeros
    # behind them, and the one where the image starts to run.
    (magic, flags, checksum, header_address, load_address, load_end, bss_end,
     entry) = MULTIBOOT_HEADER.unpack_from(data, place)

    # The first byte that is loaded is as far before the header in the file as
    # in the memory.
    start = place - (header_address - load_address)
    if load_end == 0:
        # Everything up to the end of the file is loaded.
        load_end = load_address + len(data) - start
    if bss_end == 0:
        # There are no zeros.
        bss_end = load_end

    size = load_end - load_address
    if start < 0 or size < 0 or start + size > len(data):
        raise ConfigError('VM %s: bad Multiboot load addresses in %s'
                          % (vm.name, vm.image))
    if load_address < X86_64_LOWEST:
        raise ConfigError('VM %s: the image is loaded below 1 MiB' % vm.name)
    if bss_end < load_end:
        raise ConfigError('VM %s: bad Multiboot BSS end in %s'
                          % (vm.name, vm.image))

    vm.data = data[start:start + size]
    vm.load_addr = load_address
    vm.bss_end = bss_end
    vm.entry = entry
    check_fits(vm, 0)
    check_entry(vm)


# ----------------------------------------------------------------------------
# arm64
# ----------------------------------------------------------------------------

# Reads the segments of an image.
#
#   data       the bytes of the file
#   returns    the segments that are loaded (class Segment)
def read_segments(vm, data):
    # The members of the header, with the names of the ABI: phoff is the place
    # of the table of the segments, phentsize the size of an entry, and phnum
    # their number.
    (ident, kind, machine, version, entry, phoff, shoff, flags, ehsize,
     phentsize, phnum, shentsize, shnum,
     shstrndx) = elf_file.ELF_HEADER.unpack_from(data)
    segments = []
    for i in range(phnum):
        place = phoff + i * phentsize
        if place + elf_file.PROGRAM_HEADER.size > len(data):
            raise ConfigError('VM %s: bad program headers in %s'
                              % (vm.name, vm.image))
        # paddr is the physical address, where the segment is loaded.
        (kind, flags, offset, vaddr, paddr, filesz, memsz,
         align) = elf_file.PROGRAM_HEADER.unpack_from(data, place)
        if kind != elf_file.PT_LOAD or memsz == 0:
            continue
        if filesz > memsz or offset + filesz > len(data):
            raise ConfigError('VM %s: bad segment in %s' % (vm.name, vm.image))
        segments.append(Segment(paddr, offset, filesz, memsz))
    if len(segments) == 0:
        raise ConfigError('VM %s: %s has nothing to load' % (vm.name, vm.image))
    return segments


# Finds out what the ELF loader of QEMU loads.
#
#   data    the bytes of the file
def load_segments(vm, data):
    segments = read_segments(vm, data)

    # From the start of the lowest segment up to the end of the highest one.
    start = segments[0].address
    end = 0
    bss_end = 0
    for segment in segments:
        start = min(start, segment.address)
        end = max(end, segment.address + segment.file_size)
        bss_end = max(bss_end, segment.address + segment.memory_size)

    lowest = ARM64_MEMORY + ARM64_DTB_SPACE
    if start < lowest:
        raise ConfigError('VM %s: the image is loaded below 0x%X (RAM and '
                          'device tree)' % (vm.name, lowest))
    vm.load_addr = start
    vm.bss_end = bss_end
    check_fits(vm, ARM64_MEMORY)

    # An array of zeros, into which the segments are copied. There may be gaps
    # between them.
    memory = bytearray(end - start)
    for segment in segments:
        to = segment.address - start
        source = data[segment.offset:segment.offset + segment.file_size]
        memory[to:to + segment.file_size] = source
    vm.data = bytes(memory)
    # The fifth member of the header is the address where the image starts to
    # run.
    vm.entry = elf_file.ELF_HEADER.unpack_from(data)[4]
    check_entry(vm)
