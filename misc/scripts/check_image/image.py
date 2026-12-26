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
# Reads an image (pok.elf, part.elf, hv.elf) in the way that elfcheck.py and
# stack_usage.py need it: its functions with their instructions, the line of the
# source that each instruction is from, the files that the image is made of, and
# which address in it refers to which other one. read_image() does this in these
# steps:
#
#   1. common/elf_file.py reads the ELF file
#   2. linker_map.py finds the files that the image is made of
#   3. find_functions() finds the functions in the table of the symbols
#   4. read_code() gives each function its instructions. llvm-objdump writes
#      them as text, and llvm-symbolizer finds their lines of the source in the
#      debug information
#   5. read_relocations() finds the addresses that the linker has written into
#      the code and the data
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in elfcheck.py; written
# anew in simple steps with comments, for readers who know C better than Python.

import bisect
import os
import re
import subprocess
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from check_image import linker_map
from check_image import processors
from common import command_line
from common import elf_file
from common import settings
from common.elf_file import ImageError

HELP = '''\
Usage: misc/scripts/check_image/elfcheck.py uses this file; it isn't run by
itself.

It reads an image: its functions, their instructions and their lines of the
source, and the files that the image is made of.

How to check the machine code of an image, from the top-level directory:

    make mutex
'''

# The tools of LLVM that read_image() needs.
TOOLS = ['llvm-objdump', 'llvm-symbolizer']


# ----------------------------------------------------------------------------
# What the output of the tools is searched for
# ----------------------------------------------------------------------------
#
# misc/scripts/README explains the signs of these regular expressions.

# A line of llvm-objdump. The parts in parentheses are the address, the bytes as
# hexadecimal numbers, and the text of the instruction or of the data.
# Examples: "40001140: 55          <tab>pushq<tab>%rbp"
#           "40100000: d53800a0    <tab>mrs<tab>x0, MPIDR_EL1"
INSTRUCTION = re.compile(r'^ *([0-9a-f]+): ((?:[0-9a-f]{2} ?)+) *\t(.*)$',
                         re.MULTILINE)

# The comment in this text.
# Example: "leaq 0x2f(%rip), %rax  # 0x40002000 <names>": all from the # on
COMMENT = re.compile(r'\s*(# |// ).*')

# The address that an instruction names. llvm-objdump writes behind it which
# place this is.
# Example: "jmp 0x40001153 <main+0x13>"
TARGET = re.compile(r'0x([0-9a-f]+) <')

# How the text of data starts: with a directive of the assembler.
# Example: ".word 0x4011d4d0"
DATA_START = '.'

# This instruction of arm64 only names the page that an address is in.
PAGE_INSTRUCTION = 'adrp'

# A line of llvm-symbolizer. The parts in parentheses are the file and the line.
# Examples: "/src/jetos/kernel/core/time.c:120"  "??:0"
#           "/src/jetos/kernel/core/time.c:120 (discriminator 2)"
SOURCE_LINE = re.compile(r'(.*):(\d+)( \(.*\))?')


# ----------------------------------------------------------------------------
# The parts of an image
# ----------------------------------------------------------------------------

# An instruction.
class Instruction:
    def __init__(self, address, text, source, line, target):
        self.address = address
        # As llvm-objdump writes it, with one space between its parts and
        # without the comment.
        self.text = text
        # The file that it is compiled from, with its name in the debug
        # information, and the line there. The line is 0 if it has none.
        self.source = source
        self.line = line
        # The address that it names (a call, a jump, a variable), or None.
        self.target = target


# Data among the instructions of a function; assembly files have some.
class Data:
    def __init__(self, address, text):
        self.address = address
        self.text = text            # such as ".word 0x4011d4d0"


# A function.
class Function:
    def __init__(self, name, start, end):
        self.name = name
        self.start = start          # its first address
        self.end = end              # the address after its last byte
        self.code = []              # its instructions, in their order
        self.data = []              # the data among them
        self.source = None          # the file that its first instruction is
                                    # from, or None


# An address in an image that refers to another one: an instruction that names
# it, or a place in the code or in the data that holds it.
class Reference:
    def __init__(self, address, target):
        self.address = address      # the instruction or the place
        self.target = target        # the address that it refers to


# An image.
class Image:
    def __init__(self, path):
        self.path = path            # the name of its file
        # Its name from the top-level directory.
        self.name = os.path.relpath(os.path.abspath(path), settings.ROOT)
        self.elf = None             # its ELF file (elf_file.Elf)
        self.processor = None       # processors.Processor
        self.inputs = []            # the files that it is made of
                                    # (linker_map.Input)
        # The names of the sections that the linker made itself.
        self.made_by_linker = set()
        self.functions = []         # its functions, sorted by their addresses
        self.starts = []            # the first address of each one
        self.references = []        # the references (class Reference)
        # What line_text() and source_name() have read: the lines of a file, and
        # the names of the sources. They are needed again and again.
        self.texts = {}
        self.source_names = {}

    # Returns the function that an address is in, or None.
    def function_at(self, address):
        # bisect_right() searches a sorted list as bsearch() does in C. Here it
        # returns the number of the functions that start at the address or
        # before it.
        count = bisect.bisect_right(self.starts, address)
        if count == 0:
            return None
        function = self.functions[count - 1]
        if address >= function.end:
            return None
        return function

    # Returns the name of a source from the top-level directory.
    #
    #   name       its name in the debug information, or None
    #   returns    its name; if it is a link (the hypervisor has some to files
    #              of JetOS), the name of the file that it leads to. None if it
    #              isn't in the source tree
    def source_name(self, name):
        if name not in self.source_names:
            self.source_names[name] = find_source(name)
        return self.source_names[name]

    # Returns the text of a line of a source; it is empty for the line 0.
    #
    #   source    the name of the source, from source_name()
    def line_text(self, source, line):
        if line == 0:
            return ''
        if source not in self.texts:
            # A character that isn't UTF-8 is replaced by a sign for it.
            with open(os.path.join(settings.ROOT, source), encoding='utf-8',
                      errors='replace') as file:
                self.texts[source] = file.read().split('\n')
        return self.texts[source][line - 1]


# Finds a source in the source tree: see Image.source_name().
def find_source(name):
    # In the debug information, MAPPED_ROOT stands for the top-level directory.
    start = settings.MAPPED_ROOT + '/'
    if name is None or not name.startswith(start):
        return None
    # realpath() follows all links.
    root = os.path.realpath(settings.ROOT)
    path = os.path.realpath(os.path.join(root, name[len(start):]))
    if not os.path.isfile(path):
        return None
    return os.path.relpath(path, root)


# ----------------------------------------------------------------------------
# Reading an image
# ----------------------------------------------------------------------------

# Reads an image. The map that the linker wrote has to be next to it, and the
# current directory has to be the one in which it was linked.
#
#   path       the name of its file
#   returns    the image (class Image)
def read_image(path):
    image = Image(path)
    image.elf = elf_file.read_elf_file(path)
    if image.elf.machine not in processors.PROCESSORS:
        raise ImageError('not for a processor of JetOS')
    image.processor = processors.PROCESSORS[image.elf.machine]
    image.inputs, image.made_by_linker = linker_map.read_inputs(path)
    find_functions(image)
    read_code(image)
    read_relocations(image)
    return image


# Returns the first address of a function. sorted() calls it for each function
# and sorts the functions by the results. (qsort() of C needs a function that
# compares two elements instead.)
def start_of(function):
    return function.start


# Finds the functions of an image in the table of the symbols.
def find_functions(image):
    functions = []
    for symbol in image.elf.symbols:
        if (symbol.type == elf_file.STT_FUNC
                and symbol.section != elf_file.SHN_UNDEF):
            functions.append(Function(symbol.name, symbol.value,
                                      symbol.value + symbol.size))
    image.functions = sorted(functions, key=start_of)
    for function in image.functions:
        image.starts.append(function.start)


# Runs a tool.
#
#   command    the words of the command: the tool, then its arguments
#   text       what the tool reads from its standard input
#   returns    what it writes to its standard output
def run_tool(command, text):
    # encode() makes bytes of a text, and decode() a text of bytes.
    result = subprocess.run(command, input=text.encode(),
                            stdout=subprocess.PIPE)
    if result.returncode != 0:
        # The tool has said why.
        raise ImageError('%s failed' % command[0])
    return result.stdout.decode()


# ----------------------------------------------------------------------------
# The instructions
# ----------------------------------------------------------------------------

# What llvm-objdump has read at an address of a function: an instruction, or
# data.
class Part:
    def __init__(self, function, address, text):
        self.function = function
        self.address = address
        self.text = text            # as llvm-objdump writes it


# Gives each function of an image its instructions, and finds the addresses that
# they name.
def read_code(image):
    # The instructions of the whole image.
    instructions = disassemble(image, None, [])

    # Those of the routines that don't run in the mode of the image. Above,
    # their code was read in the wrong way.
    of_routine = {}
    names = set()
    for function in image.functions:
        names.add(function.name)
    for target in image.processor.modes:
        routines = []
        for name in image.processor.modes[target]:
            if name in names:
                routines.append(name)
        if len(routines) > 0:
            found = disassemble(image, target, routines)
            for name in routines:
                of_routine[name] = found

    # The parts of all functions, one after the other.
    parts = []
    for function in image.functions:
        go_through(function, of_routine.get(function.name, instructions),
                   parts)
    lines = source_lines(image, parts)
    for i in range(len(parts)):
        add_part(image, parts[i], lines[i])


# Reads the instructions of an image with llvm-objdump.
#
#   target      None for the whole image. For routines that don't run in the
#               mode of the image: what they are read for (Processor.modes)
#   routines    the names of these routines
#   returns     a table with the size in bytes and the text of each instruction,
#               by its address
def disassemble(image, target, routines):
    # Without -z, llvm-objdump leaves out a long row of zeros.
    command = ['llvm-objdump', '-d', '-z']
    if target is None:
        command.append('--mcpu=' + image.processor.cpu)
    else:
        command.append('--triple=' + target)
        command.append('--disassemble-symbols=' + ','.join(routines))
    command.append(image.path)

    instructions = {}
    # findall() gives the parts in parentheses for each line that fits.
    for address, code, text in INSTRUCTION.findall(run_tool(command, '')):
        # Two hexadecimal digits are a byte.
        size = len(code.replace(' ', '')) // 2
        instructions[int(address, 16)] = (size, text)
    return instructions


# Goes through the code of a function, from its start to its end. ImageError if
# there is a place without an instruction.
#
#   instructions    the instructions by their addresses, from disassemble()
#   parts           the list to which the parts of the function are added
def go_through(function, instructions, parts):
    address = function.start
    while address < function.end and address in instructions:
        # pop() takes the instruction out of the table. So a second function at
        # the same place finds nothing there.
        size, text = instructions.pop(address)
        parts.append(Part(function, address, text))
        address = address + size
    if address != function.end:
        raise ImageError('the code of %s() at 0x%x can\'t be read'
                         % (function.name, address))


# Finds the lines of the source that the parts of functions are from, with
# llvm-symbolizer.
#
#   returns    a text for each part, such as "/src/tests/x.c:12"
def source_lines(image, parts):
    addresses = []
    for part in parts:
        addresses.append('0x%x\n' % part.address)
    command = ['llvm-symbolizer', '--obj=' + image.path, '--no-inlines',
               '--functions=none', '--output-style=GNU']
    lines = run_tool(command, ''.join(addresses)).splitlines()
    if len(lines) != len(parts):
        raise ImageError('%d lines of the source for %d instructions'
                         % (len(lines), len(parts)))
    return lines


# Adds an instruction, or data, to its function.
#
#   part    what llvm-objdump has read
#   line    its line of the source, from llvm-symbolizer
def add_part(image, part, line):
    function = part.function
    # split() gives the words, whatever spaces are between them.
    words = COMMENT.sub('', part.text).split()
    text = ' '.join(words)
    if text.startswith(DATA_START):
        function.data.append(Data(part.address, text))
        return

    found = SOURCE_LINE.fullmatch(line)
    if found is None:
        raise ImageError('the line of the source of 0x%x can\'t be read: %s'
                         % (part.address, line))
    source = found.group(1)
    if len(function.code) == 0:
        function.source = source

    target = None
    named = TARGET.search(part.text)
    if named is not None and words[0] != PAGE_INSTRUCTION:
        target = int(named.group(1), 16)
        image.references.append(Reference(part.address, target))
    function.code.append(Instruction(part.address, text, source,
                                     int(found.group(2)), target))


# ----------------------------------------------------------------------------
# The relocations
# ----------------------------------------------------------------------------

# Finds the addresses that the code and the data of an image hold. The files
# that it is made of have a relocation for each of them, but not for a call
# within a file: read_code() has found these.
def read_relocations(image):
    # The address of each symbol.
    places = {}
    for symbol in image.elf.symbols:
        places[symbol.name] = symbol.value

    for file in image.inputs:
        for relocation in file.elf.relocations():
            # A section that isn't in the image has no address there.
            if relocation.section.name not in file.addresses:
                continue
            start = file.addresses[relocation.section.name]
            target = target_of(image, file, relocation, places)
            if target is not None:
                image.references.append(
                    Reference(start + relocation.offset, target))


# Finds the address in an image that a relocation of a file stands for.
#
#   places     the addresses of the symbols of the image, by their names
#   returns    the address, or None if it isn't in a section of the image
def target_of(image, file, relocation, places):
    symbol = relocation.symbol
    if symbol.section == elf_file.SHN_UNDEF:
        # Another file defines the symbol.
        return places.get(symbol.name)
    if symbol.section >= elf_file.SHN_LORESERVE:
        # The symbol is a number, not an address.
        return None

    section = file.elf.sections[symbol.section]
    if section.name not in file.addresses:
        return None
    target = file.addresses[section.name] + symbol.value
    if symbol.type == elf_file.STT_SECTION:
        # The symbol only stands for the start of the section, and the addend
        # gives the place in it. It is smaller by the distance of this type.
        distance = image.processor.distance.get(relocation.type, 0)
        target = target + relocation.addend + distance
    return target


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
