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
# Writes down what a review of the machine code against its source needs:
#
#   write_report()     the report, <image>.objcode:
#                      - how many instructions have no line of the source;
#                      - the calls that the compiler added to those of the
#                        source;
#                      - the functions that nothing in the image leads to
#   write_listing()    the listing, <image>.lst: the machine code under the
#                      lines of its source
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

from check_image.image import Data
from common import command_line

HELP = '''\
Usage: misc/scripts/check_image/elfcheck.py uses this file; it isn't run by
itself.

It writes the report about the machine code of an image (<image>.objcode) and
its listing (<image>.lst).

How to check the machine code of an image, from the top-level directory:

    make mutex
'''

# What the names of the two files have after the name of the image.
REPORT_SUFFIX = '.objcode'
LISTING_SUFFIX = '.lst'

# The functions that the compiler may call without a call in the source: to copy
# or to clear an object and, on arm64, to compute with long double
# (jetos/libs/libm/arm64).
# Examples: memcpy    __addtf3    __letf2    __floatditf
COMPILER_CALLS = re.compile(
    r'mem(cpy|move|set|cmp)|'
    r'__((add|sub|mul|div)tf3|(eq|ne|lt|le|gt|ge|unord)tf2|extend[sd]ftf2|'
    r'trunctf[sd]f2|fix(uns)?tf[sd]i|float(un)?[sd]itf)')

# The report. format() puts the values in the place of the names in braces.
REPORT = '''\
The machine code of {image}
(misc/scripts/check_image/elfcheck.py, after the link)

Instructions without a line of the source: {lineless} of {instructions}

    The compiler added them to the statement before or after them: a jump to
    the next part of the function, or a register that gets a constant, an
    address or a value of the frame, or is kept there.
{kinds}
Calls that the compiler added: {calls}

    The line of the source has no call of the function. The compiler copies or
    clears an object with it (an assignment or an initializer of a structure
    or an array, also in a macro) or, on arm64, computes a long double.
{added}
Functions that nothing leads to: {left} of {functions}, {bytes} of {size} bytes

    No function that is reached from the start of the image calls them or has
    their address, and neither does the data.
{unused}'''

# The start of the listing.
LISTING = '''\
The machine code of {image} with its source
(misc/scripts/check_image/elfcheck.py --list)

Each line of the source has the instructions under it that were made from it,
with their addresses. What the compiler added stands under "no line of the
source" or is marked as an added call; see the report ({image}.objcode).
'''


# ----------------------------------------------------------------------------
# What the report is about
# ----------------------------------------------------------------------------

# Counts the instructions that have no line of the source.
#
#   returns    a table with their number, by the name of the instruction
def count_lineless(image):
    counts = {}
    for function in image.functions:
        for instruction in function.code:
            if instruction.line == 0:
                # The name is the first word of the text.
                name = instruction.text.split()[0]
                counts[name] = counts.get(name, 0) + 1
    return counts


# Tells whether an instruction is a call that the compiler added: then the line
# of the source doesn't name the function that is called.
def is_added_call(image, instruction):
    if (instruction.target is None
            or image.processor.call.match(instruction.text) is None):
        return False
    called = image.function_at(instruction.target)
    if called is None or COMPILER_CALLS.fullmatch(called.name) is None:
        return False
    text = image.line_text(image.source_name(instruction.source),
                           instruction.line)
    # \b is the start or the end of a word.
    return re.search(r'\b' + called.name + r'\b', text) is None


# Finds the calls that the compiler added.
#
#   returns    a sorted list with five values for each line of the source that
#              has such a call: the name of the function that is called, the
#              source, the line, the name of the function that calls it, and the
#              text of the line
def added_calls(image):
    # A line can have the same call several times: a set has it only once.
    calls = set()
    for function in image.functions:
        for instruction in function.code:
            if is_added_call(image, instruction):
                called = image.function_at(instruction.target)
                source = image.source_name(instruction.source)
                text = image.line_text(source, instruction.line)
                calls.add((called.name, source, instruction.line,
                           function.name, text.strip()))
    # sorted() compares the first values, then the second ones, and so on.
    return sorted(calls)


# Returns the functions of an image with a name: static functions of two files
# can have the same one.
def functions_named(image, name):
    found = []
    for function in image.functions:
        if function.name == name:
            found.append(function)
    return found


# Finds the functions that nothing leads to: neither a function that is reached
# from the start of the image, nor the data. It goes from the start to all
# functions that can be reached from there, and returns the others.
#
#   leads_to    the routines that lead to others in a way that nothing in the
#               image shows (LEADS_TO in elfcheck.py)
#   returns     the functions, in their order in the image
def functions_left_out(image, leads_to):
    # The functions that each function leads to: those of the table leads_to,
    # and those whose addresses its code has.
    next_functions = {}
    for function in image.functions:
        next_functions[function] = []
        for name in leads_to.get(function.name, []):
            next_functions[function].extend(functions_named(image, name))

    # The functions that are reached, but from which the way doesn't go on yet.
    waiting = [image.function_at(image.elf.entry)]
    for reference in image.references:
        target = image.function_at(reference.target)
        if target is not None:
            origin = image.function_at(reference.address)
            if origin is None:
                # The address is in the data.
                waiting.append(target)
            else:
                next_functions[origin].append(target)

    reached = set()
    while len(waiting) > 0:
        # pop() takes the last one out of the list.
        function = waiting.pop()
        if function not in reached:
            reached.add(function)
            waiting.extend(next_functions[function])

    left = []
    for function in image.functions:
        if function not in reached:
            left.append(function)
    return left


# ----------------------------------------------------------------------------
# The report
# ----------------------------------------------------------------------------

# Returns the size of some functions in bytes.
def size_of(functions):
    size = 0
    for function in functions:
        size = size + function.end - function.start
    return size


# Writes the report about an image.
#
#   leads_to    as for functions_left_out()
def write_report(image, leads_to):
    counts = count_lineless(image)
    lineless = 0
    kinds = ''
    # The names of the instructions, the most frequent one first: sorted() sorts
    # them by what counts.get() gives for each name.
    for name in sorted(counts, key=counts.get, reverse=True):
        lineless = lineless + counts[name]
        kinds = kinds + '\n    %6d %s' % (counts[name], name)

    instructions = 0
    for function in image.functions:
        instructions = instructions + len(function.code)

    calls = added_calls(image)
    left = functions_left_out(image, leads_to)
    text = REPORT.format(
        image=image.name,
        lineless=lineless,
        instructions=instructions,
        kinds=kinds + '\n',
        calls=len(calls),
        added=text_of_calls(calls),
        left=len(left),
        functions=len(image.functions),
        bytes=size_of(left),
        size=size_of(image.functions),
        unused=text_of_functions(image, left))
    with open(image.path + REPORT_SUFFIX, 'w', encoding='utf-8') as file:
        file.write(text)


# Returns the part of the report with the calls that the compiler added: for
# each function that is called, the lines with the calls.
#
#   calls    from added_calls()
def text_of_calls(calls):
    text = ''
    last = None
    for called, source, line, function, line_text in calls:
        if called != last:
            text = text + '\n    %s()\n' % called
            last = called
        text = text + '        %s:%d: %s(): %s\n' % (source, line, function,
                                                     line_text)
    return text


# Returns the part of the report with the functions that nothing leads to, by
# their sources.
def text_of_functions(image, functions):
    places = []
    for function in functions:
        source = image.source_name(function.source)
        places.append((source, function.code[0].line, function.name))

    text = ''
    last = None
    for source, line, name in sorted(places):
        if source != last:
            text = text + '\n    %s\n' % source
            last = source
        text = text + '        %d: %s()\n' % (line, name)
    return text


# ----------------------------------------------------------------------------
# The listing
# ----------------------------------------------------------------------------

# Returns the address of an instruction or of data, for sorted().
def address_of(part):
    return part.address


# Writes the listing of an image: the functions in the order of their sources.
def write_listing(image):
    places = []
    for function in image.functions:
        places.append((image.source_name(function.source),
                       function.code[0].line, function.start))

    with open(image.path + LISTING_SUFFIX, 'w', encoding='utf-8') as file:
        file.write(LISTING.format(image=image.name))
        last = None
        for source, line, start in sorted(places):
            if source != last:
                file.write('\n%s\n%s\n' % (source, '=' * len(source)))
                last = source
            write_function(file, image, image.function_at(start), source)


# Writes the listing of a function.
#
#   file      the file of the listing
#   source    the name of the source of the function
def write_function(file, image, function, source):
    file.write('\n%s()\n' % function.name)
    # The source and the line that the last instruction was from.
    last = None
    for part in sorted(function.code + function.data, key=address_of):
        mark = ''
        # isinstance() tells whether a value is of a class.
        if not isinstance(part, Data):
            place = (part.source, part.line)
            if place != last:
                file.write(line_of_listing(image, source, part))
                last = place
            if is_added_call(image, part):
                mark = '    <- an added call'
        file.write('        %8x  %s%s\n' % (part.address, part.text, mark))


# Returns the line of the source that an instruction, and those after it, are
# from.
#
#   source    the source of the function: another one is named in the line
def line_of_listing(image, source, instruction):
    if instruction.line == 0:
        return '     -  (no line of the source)\n'
    name = image.source_name(instruction.source)
    text = image.line_text(name, instruction.line)
    if name != source:
        text = name + ': ' + text
    # expandtabs() puts spaces in the place of the tabs.
    return '%6d  %s\n' % (instruction.line, text.expandtabs())


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
