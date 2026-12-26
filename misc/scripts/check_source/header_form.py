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
# Checks the form of the headers that Doxygen reads (README.md, "Function
# documentation"):
#
#   check_fields()    the fields of a function: are they all there, in their
#                     order?
#   check_rows()      the rows of the tables of parameters and variables
#
# Doxygen doesn't report these mistakes, or its message is hard to understand.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in trace.py; written anew
# in simple steps with comments, for readers who know C better than Python.

import os
import re
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from check_source import doxyfiles
from check_source import function_headers
from common import command_line

HELP = '''\
Usage: misc/scripts/check_source/trace.py uses this file; it isn't run by
itself.

It checks the form of the headers that Doxygen reads: the fields of the
functions, and the rows of the tables.

How to check the requirements, from the top-level directory:

    make docs-trace
'''

# The fields of a function header, in their order. The SRD and the SDD of a
# component are made from the same headers and leave out fields by their place
# (misc/configs/docs/Doxyfile.srd, Doxyfile.sdd).
FIELDS = ['funcname', 'description', 'params', 'return', 'globals', 'locals',
          'hlr', 'llr', 'design', 'calls']

# The fields that every function has.
REQUIRED_FIELDS = ['description', 'hlr', 'llr']

# The most lines after its first one that a row of a table is searched for its
# end.
MAX_ROW_LINES = 20

# The start of a table of the parameters of a macro, the start of any other
# table, and the end of a table. As in function_headers.py, [\\@] stands for the
# two characters that a command can start with.
MACRO_TABLE = re.compile(r'[\\@]params_macro\b')
TABLE = re.compile(r'[\\@]table\b')
END_OF_TABLE = re.compile(r'[\\@]endtable\b')

# The start of a row of a table.
# Example: "@row{"
ROW = re.compile(r'[\\@]row\{')


# ----------------------------------------------------------------------------
# The fields
# ----------------------------------------------------------------------------

# Checks the fields of all function headers.
#
#   documents    the documents (doxyfiles.read_documents())
#   returns      the error messages
def check_fields(documents):
    errors = []
    for file in doxyfiles.documented_files(documents, doxyfiles.CODE):
        for header in function_headers.headers_in(file):
            if header.function != '':
                check_fields_of(header, errors)
    return errors


# Checks the fields of the header of one function.
def check_fields_of(header, errors):
    # Other commands can start a line too, such as @table.
    names = []
    for field in header.fields:
        if field.name in FIELDS:
            names.append(field.name)

    where = '%s:%d: %s: ' % (header.file, header.last_line, header.function)
    for name in REQUIRED_FIELDS:
        if name not in names:
            errors.append(where + 'the header has no @' + name)

    # Compare each field with the one before it. index() gives the place of a
    # field in FIELDS.
    for i in range(1, len(names)):
        if FIELDS.index(names[i]) <= FIELDS.index(names[i - 1]):
            errors.append(where + '@%s after @%s: the fields are not in their '
                          'order' % (names[i], names[i - 1]))
            # One message is enough: the others would follow from it.
            break


# ----------------------------------------------------------------------------
# The rows of the tables
# ----------------------------------------------------------------------------

# Checks the rows of all tables, also of those in the headers of macros:
#
#   @table           @row{name, type, description}
#   @params_macro    @row{name, @d{description}}
#
#   documents    the documents (doxyfiles.read_documents())
#   returns      the error messages
def check_rows(documents):
    errors = []
    for file in doxyfiles.documented_files(documents,
                                           doxyfiles.CODE_AND_HEADERS):
        lines = function_headers.lines_of(file)
        # The kind of the table that the current line is in: 'table', 'macro',
        # or an empty text outside of a table.
        kind = ''
        for i in range(len(lines)):
            text = lines[i].text
            if MACRO_TABLE.search(text) is not None:
                kind = 'macro'
            elif TABLE.search(text) is not None:
                kind = 'table'
            elif END_OF_TABLE.search(text) is not None:
                kind = ''

            # A row is in a line of a comment: such a line starts with a *.
            found = ROW.search(text)
            if found is not None and text.lstrip().startswith('*'):
                error = check_row(kind, read_row(lines, i, found.end()))
                if error is not None:
                    errors.append('%s:%d: %s' % (file, lines[i].number, error))
    return errors


# Checks a row.
#
#   kind         the kind of its table, as in check_rows()
#   arguments    its arguments, or None if the row isn't closed
#   returns      the error message, or None
def check_row(kind, arguments):
    if arguments is None:
        return 'a @row that is not closed'
    if kind == '':
        return 'a @row outside @table or @params_macro'

    # Does it have the form of a row for the parameter of a macro?
    is_macro_row = (len(arguments) == 2 and
                    arguments[1].strip().startswith('@d{'))
    if kind == 'macro':
        if not is_macro_row:
            return ('a row of @params_macro is not '
                    '@row{name, @d{description}}')
        return None

    if is_macro_row or len(arguments) < 3:
        return 'a row of @table is not @row{name, type, description}'
    # The type is the second argument. If a comma of the type isn't written \,
    # the argument ends there: "void (*)(int" is left of "void (*)(int, int)".
    if arguments[1].count('(') != arguments[1].count(')'):
        return ('the type of a @row has unbalanced parentheses (write a comma '
                'of a type as \\,)')
    return None


# Reads the arguments of a row, which can go on over several lines.
#
#   lines      the lines of the file
#   i          the place of the first line of the row in this list
#   start      the place in this line after "@row{"
#   returns    the arguments, or None if the row isn't closed
def read_row(lines, i, start):
    text = lines[i].text[start:]
    arguments = split_arguments(text)
    last = i
    while (arguments is None and last + 1 < len(lines)
           and last < i + MAX_ROW_LINES):
        # Add the next line, without the * at its margin, and try again.
        last = last + 1
        text = text + ' ' + lines[last].text.lstrip(' \t*')
        arguments = split_arguments(text)
    return arguments


# Splits the arguments of a command at the commas between them. For Doxygen, a
# comma doesn't end an argument if it is written \, or if it is inside the
# braces of another command, such as @d{...}.
# Example: "f, void (*)(int\, int), [in] The function}" has 3 arguments.
#
#   text       what comes after the { of the command
#   returns    the arguments, or None if there is no } that ends the command
def split_arguments(text):
    arguments = []
    argument = ''
    # How many braces are open.
    depth = 0
    i = 0
    while i < len(text):
        character = text[i]
        if character == '\\' and i + 1 < len(text):
            # A backslash and the character after it belong together.
            argument = argument + text[i:i + 2]
            i = i + 2
            continue

        if character == '}' and depth == 0:
            # The end of the command, and so of its last argument.
            arguments.append(argument)
            return arguments
        if character == ',' and depth == 0:
            arguments.append(argument)
            argument = ''
        else:
            argument = argument + character
            if character == '{':
                depth = depth + 1
            elif character == '}':
                depth = depth - 1
        i = i + 1
    return None


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
