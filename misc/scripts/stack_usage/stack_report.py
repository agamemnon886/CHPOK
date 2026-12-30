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
# Writes down how much of its stacks an image needs:
#
#   write_report()    the report of an image, <image>.stack: the deepest way on
#                     each stack, the functions that the calls through a pointer
#                     lead to, and the need of every function
#   summary()         the tables of all images together, which the user sees
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in stack_usage.py; written
# anew in simple steps with comments, for readers who know C better than Python.
#
# Modified by Kirill Brazhnikov, 2026-12-30: the summary has the stack with the
# fewest bytes left, no longer the one that needs most: the stacks of the main
# processes have different sizes now.

import os
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from stack_usage import calls
from stack_usage.ways import WITHOUT_INTERRUPTS

HELP = '''\
Usage: misc/scripts/stack_usage/stack_usage.py uses this file; it isn't run by
itself.

It writes the report about the stacks of an image (<image>.stack), and the
tables of all images together.

How to get the need of all stacks, from the top-level directory:

    make stack-report
'''

# What the name of the report has after the name of the image.
REPORT_SUFFIX = '.stack'

# The names of the files of the three kinds of images.
KERNEL = 'pok.elf'
PARTITION = 'part.elf'
HYPERVISOR = 'hv.elf'

# The report. format() puts the values in the place of the names in braces.
REPORT = '''\
The stacks of {image}
(misc/scripts/stack_usage/stack_usage.py, see "The stacks" in README.md)

{stacks}
The deepest way on each stack

    Each line has the bytes of the stack that are used when the function calls
    the next one, and the line of this call. The last function of a way, and one
    that an interrupt comes in, calls none.
{ways}
Calls through a pointer
{pointers}
Every function

    "own" is what the function itself uses, "all" the same with the functions
    that it calls, without interrupts.

       own    all
{functions}'''


# What the summary needs of an image: only the numbers, so that the image itself
# doesn't stay in the memory.
class Numbers:
    def __init__(self, kind, name):
        self.kind = kind            # KERNEL, PARTITION or HYPERVISOR
        self.name = name            # its name from the top-level directory
        self.rows = []              # its stacks (class Row)
        # Whether it isn't known where some of its calls lead: their need isn't
        # counted.
        self.has_unknown_calls = False


# A row of a table: a stack.
class Row:
    def __init__(self, use, size, needed):
        self.use = use              # what the stack is for
        self.size = size            # its size in bytes, or None
        self.needed = needed        # the bytes that it needs


# Returns the numbers of an image.
#
#   kind       the kind of the image
#   name       its name from the top-level directory
#   program    its calls (calls.py)
#   stacks     its stacks (stacks.py)
def numbers_of(kind, name, program, stacks):
    numbers = Numbers(kind, name)
    for stack in stacks:
        numbers.rows.append(Row(stack.use, stack.size, stack.way.size))
    numbers.has_unknown_calls = len(program.unknown) > 0
    return numbers


# Returns a table of stacks as text.
#
#   rows    the rows (class Row)
def table(rows):
    text = '%10s%10s%10s\n' % ('size', 'needed', 'left')
    for row in rows:
        if row.size is None:
            text = text + '%10s%10d%10s  %s\n' % ('', row.needed, '', row.use)
        else:
            text = text + '%10d%10d%10d  %s\n' % (
                row.size, row.needed, row.size - row.needed, row.use)
    return text


# ----------------------------------------------------------------------------
# The report of an image
# ----------------------------------------------------------------------------

# Writes the report of an image.
#
#   path        the name of the image
#   numbers     its numbers (numbers_of())
#   program     its calls (calls.py)
#   analysis    the search for its deepest ways (ways.py)
#   stacks      its stacks (stacks.py)
def write_report(path, numbers, program, analysis, stacks):
    pointers = text_of_pointers(program)
    if pointers == '':
        pointers = '\n    None.\n'
    text = REPORT.format(
        image=numbers.name,
        stacks=table(numbers.rows),
        ways=text_of_ways(program, stacks),
        pointers=pointers,
        functions=text_of_functions(program, analysis))
    with open(path + REPORT_SUFFIX, 'w', encoding='utf-8') as file:
        file.write(text)


# Returns the part of the report with the deepest way on each stack.
def text_of_ways(program, stacks):
    text = ''
    for stack in stacks:
        text = text + '\n    %s\n' % stack.use
        used = 0
        for step in stack.way.steps:
            used = used + step.size
            # isinstance() tells whether a value is of a class: str is a text.
            if isinstance(step.function, str):
                text = text + '    %6d  %s\n' % (used, step.function)
            else:
                function = step.function
                line = step.line
                if line is None or line == 0:
                    line = function.code[0].line
                text = text + '    %6d  %s(): %s:%d\n' % (
                    used, function.name, program.source_of(function), line)
    return text


# Returns the source and the line of a call. sorted() calls it for each call and
# sorts the calls by the results: by the source, then by the line.
def place_of(call):
    return call.source, call.instruction.line


# Returns the part of the report with the calls through a pointer.
def text_of_pointers(program):
    found = []
    for call in calls.calls_with_pointer(program):
        # The call of this routine starts the code of a stack.
        if call.function.name != calls.STARTER:
            found.append(call)

    text = ''
    for call in sorted(found, key=place_of):
        remark = ''
        if call.is_assumed:
            remark = ', which may call any of these'
        text = text + '\n    %s:%d: %s()%s\n' % (
            call.source, call.instruction.line, call.function.name, remark)
        names = []
        for function in call.targets:
            names.append(function.name)
        for name in sorted(names):
            text = text + '        %s()\n' % name
        if len(names) == 0:
            text = text + '        not known: what they need isn\'t counted\n'
    return text


# Returns the part of the report with the need of every function, in the order
# of the sources.
def text_of_functions(program, analysis):
    functions = program.image.functions
    places = []
    for i in range(len(functions)):
        line = 0
        if len(functions[i].code) > 0:
            line = functions[i].code[0].line
        places.append((program.source_of(functions[i]), line, i))

    text = ''
    # sorted() compares the sources first, then the lines, then the numbers i.
    for source, line, i in sorted(places):
        function = functions[i]
        way = analysis.way(function, WITHOUT_INTERRUPTS, [])
        text = text + '%10d%7d  %s(): %s\n' % (
            program.frames[function].deepest, way.size, function.name, source)
    return text


# ----------------------------------------------------------------------------
# The summary of all images
# ----------------------------------------------------------------------------

# Returns the tables of all images: for each use of a stack, the one that has
# the fewest bytes left.
#
#   images    the numbers of all images (class Numbers)
def summary(images):
    text = ''
    for kind, title in ((KERNEL, 'The kernel'),
                        (HYPERVISOR, 'The hypervisor'),
                        (PARTITION, 'The partitions')):
        of_kind = []
        for image in images:
            if image.kind == kind:
                of_kind.append(image)
        if len(of_kind) > 0:
            text = text + summary_of_kind(kind, title, of_kind)
    return text


# Returns whether a stack comes closer to its end than another one for the same
# use. If the sizes aren't known, it is the one that needs more.
def is_worse(row, other):
    if row.size is None:
        return row.needed > other.needed
    return row.size - row.needed < other.size - other.needed


# Returns the table for the images of one kind.
def summary_of_kind(kind, title, images):
    # The worst row for each use. All stacks of partitions whose size isn't
    # known are one use: None.
    worst = {}
    for image in images:
        for row in image.rows:
            use = row.use
            if row.size is None:
                use = None
            if use not in worst or is_worse(row, worst[use]):
                worst[use] = Row(name_of(kind, image, row), row.size,
                                 row.needed)

    plural = 's'
    if len(images) == 1:
        plural = ''
    text = '\n%s (%d image%s)\n%s' % (title, len(images), plural,
                                      table(worst.values()))

    unknown = ''
    for image in images:
        if image.has_unknown_calls:
            unknown = unknown + '    %s\n' % image.name
    if unknown != '':
        text = text + ('Some calls through a pointer aren\'t counted, as it '
                       'isn\'t known what\nthey call (see the reports):\n' +
                       unknown)
    return text


# Returns what the summary says about a stack: what it is for and, for a stack
# of a partition, which one this is.
def name_of(kind, image, row):
    if kind != PARTITION:
        return row.use
    # The name of the image is build/<board>/<directory>/part.elf. split() with
    # the number 2 splits a text at the first two places only.
    directory = os.path.dirname(image.name).split('/', 2)[-1]
    return row.use + ': ' + directory


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
