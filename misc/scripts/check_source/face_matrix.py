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
# Checks the FACE matrix, jetos/kernel/docs/FACE/matrix.xml: that each row of
# the official matrix is there once and has its page of the standard, and that
# the requirements and the tests that a row names exist. A row of a table looks
# like this:
#
#   <row>
#     <entry>F-101                     the numbers of its rows, with commas, and
#       <phrase role="page">28</phrase></entry>        the page of the standard
#     <entry>partly</entry>            the state for the Security Profile
#     <entry>partly</entry>            the state for the Safety Base Sub-profile
#     <entry>
#       <para>The clock ...</para>
#       <para role="srqs">SRQ_JET_TIME_001 SRQ_JET_TIME_009</para>
#       <para role="tests">tests/libc</para>
#     </entry>
#   </row>
#
# srq_books.py says how Python's module ElementTree reads such a file.

import os
import re
import sys
import xml.etree.ElementTree

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from check_source import srq_books
from common import command_line

HELP = '''\
Usage: misc/scripts/check_source/trace.py uses this file; it isn't run by
itself.

It checks the FACE matrix, jetos/kernel/docs/FACE/matrix.xml.

How to check it, from the top-level directory:

    make docs-trace
'''

# The file with the matrix.
MATRIX = 'jetos/kernel/docs/FACE/matrix.xml'

# How many rows the official matrix, 3.2c, has for the Operating System Segment.
NUMBER_OF_ROWS = 166

# How many cells a row has.
CELLS = 4

# The number of a row. Those with AC come from an approved correction.
# Examples: F-1431, AC748A
NUMBER = re.compile(r'F-[0-9]+|AC[0-9]+[A-Z]')

# A number or a page in the first cell of a row. The page is the one of all
# numbers in front of it that have none yet.
# Examples: F-1431, AC748A, 116
NUMBER_OR_PAGE = re.compile(r'F-[0-9]+|AC[0-9]+[A-Z]|[0-9]+')

# How the number of a row begins that is in the text of the standard. The
# others, from an approved correction, have no page.
IN_STANDARD = 'F-'

# The states of a row, and the one for a row that doesn't apply.
MET = 'met'
PARTLY = 'partly'
OPEN = 'open'
NOT_APPLICABLE = '-'
STATES = [MET, PARTLY, OPEN, NOT_APPLICABLE]

# What a paragraph of the last cell can have, by its attribute role. One that is
# only text has no role.
ROLES = ['srqs', 'config', 'tests', 'suite', 'documents']


# A row of the tables.
class Row:
    def __init__(self):
        self.numbers = []       # the numbers of its rows, such as F-101
        self.pages = {}         # for each number that has one, its page
        self.security = ''      # its state for the Security Profile
        self.safety = ''        # its state for the Safety Base Sub-profile
        self.text = ''          # the paragraphs without a role
        self.other_rows = []    # the numbers of rows in this text: "As F-28."
        self.has_link = False   # whether it has a link to a part of the book
        self.srqs = []          # the requirements that it names
        self.tests = []         # the tests that it names
        self.roles = []         # the roles of its paragraphs


# How many rows of the official matrix have each state, for one profile.
class Count:
    def __init__(self):
        self.met = 0
        self.partly = 0
        self.open = 0


# Returns the elements with a name that are directly in another one.
def children(element, tag):
    found = []
    for child in element:
        if srq_books.tag_of(child) == tag:
            found.append(child)
    return found


# Reads the pages behind the numbers of a row.
#
#   text       the text of its first cell: "F-78, F-79 26, F-85 27"
#   returns    the page of each number, as a dictionary: F-78 has 26
def read_pages(text):
    pages = {}
    without_page = []
    for word in NUMBER_OR_PAGE.findall(text):
        if word.isdigit():
            for number in without_page:
                pages[number] = int(word)
            without_page = []
        else:
            without_page.append(word)
    return pages


# Reads a row of a table.
#
#   cells      its elements entry, CELLS of them
#   returns    the row
def read_row(cells):
    row = Row()
    row.numbers = NUMBER.findall(srq_books.text_of(cells[0]))
    row.pages = read_pages(srq_books.text_of(cells[0]))
    row.security = srq_books.text_of(cells[1]).strip()
    row.safety = srq_books.text_of(cells[2]).strip()
    for para in children(cells[3], 'para'):
        text = srq_books.text_of(para)
        role = para.get('role')
        if role is None:
            row.text = row.text + text
            row.other_rows.extend(NUMBER.findall(text))
            if len(children(para, 'xref')) > 0:
                row.has_link = True
        else:
            row.roles.append(role)
        # split() makes a list of the words of a text.
        if role == 'srqs':
            row.srqs = text.split()
        if role == 'tests':
            row.tests = text.split()
    return row


# Reads all rows of the tables, without their headers.
#
#   errors     gets the error messages
#   returns    the rows
def read_rows(errors):
    rows = []
    root = xml.etree.ElementTree.parse(MATRIX).getroot()
    # iter() gives all elements of the file, however deep they are.
    for body in root.iter():
        if srq_books.tag_of(body) != 'tbody':
            continue
        for element in children(body, 'row'):
            cells = children(element, 'entry')
            if len(cells) == CELLS:
                rows.append(read_row(cells))
            else:
                errors.append('%s: a row has %d cells instead of %d'
                              % (MATRIX, len(cells), CELLS))
    return rows


# Checks the numbers of the rows: each one is there once.
def check_numbers(rows, errors):
    seen = set()
    for row in rows:
        if len(row.numbers) == 0:
            errors.append('%s: a row has no number: %s' % (MATRIX, row.text))
        for number in row.numbers:
            if number in seen:
                errors.append('%s: the row %s is there twice'
                              % (MATRIX, number))
            seen.add(number)
    if len(seen) != NUMBER_OF_ROWS:
        errors.append('%s: %d rows instead of %d'
                      % (MATRIX, len(seen), NUMBER_OF_ROWS))


# Returns the number of a row without its letters: 1431 for F-1431.
def value_of(number):
    return int(number[len(IN_STANDARD):])


# Checks the pages of the rows. The rows are numbered in the order of the text
# of the standard, so a greater number never has a smaller page.
def check_pages(rows, errors):
    pages = {}
    for row in rows:
        pages.update(row.pages)
        for number in row.numbers:
            if number.startswith(IN_STANDARD) and number not in row.pages:
                errors.append('%s: %s has no page' % (MATRIX, number))
            if not number.startswith(IN_STANDARD) and number in row.pages:
                errors.append('%s: %s has a page, but it isn\'t in the standard'
                              % (MATRIX, number))

    in_standard = []
    for number in pages:
        if number.startswith(IN_STANDARD):
            in_standard.append(number)
    in_standard.sort(key=value_of)
    before = None
    for number in in_standard:
        if before is not None and pages[number] < pages[before]:
            errors.append('%s: %s is on page %d, but %s on page %d'
                          % (MATRIX, before, pages[before], number,
                             pages[number]))
        before = number


# Checks the states of a row, and that it has the evidence for them.
#
#   name       the numbers of the row, for the messages
#   numbers    the numbers of all rows
def check_states(row, name, numbers, errors):
    for state in [row.security, row.safety]:
        if state not in STATES:
            errors.append('%s: %s: "%s" is no state' % (MATRIX, name, state))
    for other in row.other_rows:
        if other not in numbers:
            errors.append('%s: %s refers to %s, which isn\'t there'
                          % (MATRIX, name, other))
    # Something has to show that a row is met, or partly met: a paragraph with a
    # role, another row, or another part of the book.
    is_met = False
    for state in [row.security, row.safety]:
        if state == MET or state == PARTLY:
            is_met = True
    has_evidence = (len(row.roles) > 0 or len(row.other_rows) > 0
                    or row.has_link)
    if is_met and not has_evidence:
        errors.append('%s: nothing shows that %s is met' % (MATRIX, name))


# Checks what a row names: requirements, and tests.
#
#   srq_names    the requirements that there are
def check_evidence(row, name, srq_names, errors):
    for role in row.roles:
        if role not in ROLES:
            errors.append('%s: %s: "%s" is no role' % (MATRIX, name, role))
    for srq in row.srqs:
        if srq not in srq_names:
            errors.append('%s: %s names %s, which does not exist'
                          % (MATRIX, name, srq))
    for test in row.tests:
        # Every test has a config.xml, or one for each board.
        if not os.path.isdir(test) or not test.startswith('tests/'):
            errors.append('%s: %s names %s, which is no test'
                          % (MATRIX, name, test))


# Checks the matrix.
#
#   srqs       the requirements of the books (srq_books.read_books())
#   errors     gets the error messages
#   returns    the rows
def check(srqs, errors):
    srq_names = set()
    for srq in srqs:
        srq_names.add(srq.name)

    rows = read_rows(errors)
    check_numbers(rows, errors)
    check_pages(rows, errors)
    numbers = set()
    for row in rows:
        numbers.update(row.numbers)
    for row in rows:
        name = ', '.join(row.numbers)
        check_states(row, name, numbers, errors)
        check_evidence(row, name, srq_names, errors)
    return rows


# Adds the rows with a state to those that are already counted.
def add(count, state, rows):
    if state == MET:
        count.met = count.met + rows
    elif state == PARTLY:
        count.partly = count.partly + rows
    elif state == OPEN:
        count.open = count.open + rows


# Returns the line that says how many rows a profile has with each state.
def count_line(profile, count):
    return ('  %s: %d rows, met %d, partly %d, open %d'
            % (profile, count.met + count.partly + count.open, count.met,
               count.partly, count.open))


# Returns the lines that say how many rows have each state.
def summary(rows):
    total = 0
    security = Count()
    safety = Count()
    for row in rows:
        total = total + len(row.numbers)
        add(security, row.security, len(row.numbers))
        add(safety, row.safety, len(row.numbers))
    return ['FACE matrix: %d rows' % total,
            count_line('Security Profile', security),
            count_line('Safety Base Sub-profile', safety)]


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
