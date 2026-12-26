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
# Reads the counters of a system that is built with COVERAGE=1 from the text of
# its console. The kernel prints them after the last test
# (jetos/kernel/coverage/coverage.c). All numbers in these lines are
# hexadecimal:
#
#   @cov p 3d907987 92a 94 kernel
#       A program begins, the kernel or a partition: the checksum of its code,
#       the number of its counters, the number of the bytes with the bits of its
#       decisions, and its name.
#   @cov c +1 1 +30 1 +35 1 4 4
#       Its counters: number 0x1 is 1, number 0x30 is 1, number 0x35 is 1, and
#       the two after it are 4. Those that are 0 aren't printed.
#   @cov b +3 3 +7 8
#       The bytes with the bits, in the same way.
#   @cov e ce2b236e
#       The end of this program: the checksum of all its counters and bytes.
#   @cov end
#       The end of all programs.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in coverage_report.py;
# written anew in simple steps with comments, for readers who know C better than
# Python.

import os
import re
import sys
import zlib

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

HELP = '''\
Usage: misc/scripts/coverage/coverage_report.py uses this file; it isn't run by
itself.

It reads the counters of a system that is built with COVERAGE=1 from the text of
its console.

How to run the tests and get the report, from the top-level directory:

    make coverage
'''

# A line with counters. The part in brackets is what follows "@cov ". Other text
# may be before it, such as the time that a terminal program writes:
#
#   12:30:05 @cov c +1 1 +30 1
LINE = re.compile(r'@cov (.*)')

# A hexadecimal number, such as 3d907987.
NUMBER = re.compile(r'[0-9a-fA-F]+')

# The bytes of a counter in the memory of the kernel.
COUNTER_SIZE = 8


# Something is wrong with a log, or with what the report is made from. "raise
# CoverageError(text)" leaves all functions up to the one that shows the text.
class CoverageError(Exception):
    pass


# The kernel or a partition, with its counters.
class Program:
    def __init__(self, name, code, counters, bits):
        self.name = name            # "kernel", or the name of the partition
        # The checksum of its code and constants. It tells which image this is.
        self.code = code
        # Its counters, and the bytes with the bits that note how the conditions
        # of its decisions came out (MC/DC). [0] * 5 is an array of five zeros.
        self.counters = [0] * counters
        self.bits = [0] * bits

    # Returns the counters as they are in the memory of the kernel: each has 8
    # bytes, the lowest one first.
    def counter_bytes(self):
        # An array of bytes that can grow.
        data = bytearray()
        for counter in self.counters:
            data.extend(counter.to_bytes(COUNTER_SIZE, 'little'))
        return bytes(data)


# Reads the lines with counters, one after the other.
class LogReader:
    def __init__(self, path):
        self.path = path            # the name of the log
        self.line = 0               # the number of the line
        # The program whose lines come now; None between two programs.
        self.program = None
        # The programs of this system that are complete.
        self.programs = []
        # The systems that are complete: each is the list of its programs.
        self.systems = []

    # Stops: the line isn't as the kernel has written it. A serial line can lose
    # or change a character.
    def fail(self):
        owner = ''
        if self.program is not None:
            owner = ' of ' + self.program.name
        raise CoverageError('%s, line %d: the counters%s are damaged'
                            % (self.path, self.line, owner))

    # Returns the value of a hexadecimal number.
    #
    #   word    its digits
    #   size    the most bytes that it can have, with two digits for each
    def number(self, word, size):
        if NUMBER.fullmatch(word) is None or len(word) > 2 * size:
            self.fail()
        return int(word, 16)

    # Reads the line where a program begins.
    #
    #   text    such as "3d907987 92a 94 kernel"
    def begin_program(self, text):
        # At most three cuts: a name may have spaces too.
        words = text.split(' ', 3)
        if len(words) != 4:
            self.fail()
        code = self.number(words[0], 4)
        # No image has more than 0xffffff counters. A larger number is damaged,
        # and an array of this size could need more memory than there is.
        counters = self.number(words[1], 3)
        bits = self.number(words[2], 3)
        self.program = Program(words[3], code, counters, bits)

    # Reads a line with values.
    #
    #   text      such as "+1 1 +30 1 4": number 0x1 is 1, number 0x30 is 1, and
    #             the one after it is 4
    #   values    where they go: the counters or the bits of the program
    #   size      the bytes of such a value
    def read_values(self, text, values, size):
        index = None                # that of the next value
        for word in text.split():
            if word.startswith('+'):
                index = self.number(word[1:], 8)
            else:
                if index is None or index >= len(values):
                    self.fail()
                values[index] = self.number(word, size)
                index += 1

    # Reads the line where a program ends.
    #
    #   text    the checksum of its values, such as "ce2b236e"
    def end_program(self, text):
        checksum = self.number(text, 4)
        # The kernel computes the same CRC-32 (values_crc() in coverage.c).
        data = self.program.counter_bytes() + bytes(self.program.bits)
        if zlib.crc32(data) != checksum:
            self.fail()
        self.programs.append(self.program)
        self.program = None

    # Reads a line with counters.
    #
    #   text    what follows "@cov "
    def read_line(self, text):
        # The first word says what the line is. partition() cuts the text at the
        # first space, and returns the part before it, the space, and the rest.
        kind, space, rest = text.partition(' ')
        if self.program is None:
            if kind == 'p':
                self.begin_program(rest)
            elif kind == 'end' and len(self.programs) > 0:
                self.systems.append(self.programs)
                self.programs = []
            else:
                self.fail()
        else:
            if kind == 'c':
                self.read_values(rest, self.program.counters, COUNTER_SIZE)
            elif kind == 'b':
                self.read_values(rest, self.program.bits, 1)
            elif kind == 'e':
                self.end_program(rest)
            else:
                self.fail()


# Reads a log.
#
#   path       its name
#   returns    the systems whose counters are in it, one for each run: each is
#              the list of its programs (class Program), first the kernel
def read_log(path):
    reader = LogReader(path)
    # A log can have bytes that aren't UTF-8. "replace" puts another character
    # there instead of stopping.
    with open(path, encoding='utf-8', errors='replace') as file:
        for line in file:
            reader.line += 1
            found = LINE.search(line)
            if found is not None:
                # strip() takes away the spaces at both ends.
                reader.read_line(found.group(1).strip())
    if (len(reader.systems) == 0 or len(reader.programs) > 0
            or reader.program is not None):
        raise CoverageError('%s: the counters are missing, or the end of them'
                            % path)
    return reader.systems


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
