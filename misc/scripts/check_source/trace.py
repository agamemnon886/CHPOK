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
# Checks the requirements of JetOS and of the hypervisor and how they are traced
# (README.md, "Requirements traceability"). There are three levels:
#
#   SRQ    a system requirement, in a book (docs/SRQs of a component)
#   HLR    a high level requirement, in the header of a function; it is traced
#          from SRQs
#   LLR    a low level requirement, in the same header; it is traced from HLRs.
#          Each step of the design of the function is linked to LLRs
#
# Each requirement also lists those that are traced from it, so that both ways
# can be compared. make docs-trace runs this script. It works in these steps:
#
#   1. doxyfiles.py finds out which files are in which document
#   2. function_headers.py reads the HLRs, the LLRs and the design steps, and
#      checks what is in one header
#   3. srq_books.py reads the SRQs
#   4. check_traces() compares the SRQs with the HLRs
#   5. header_form.py checks the form of the headers, and doxyfiles.py that no
#      file is missing in the documents
#   6. face_matrix.py checks the FACE matrix
#   7. write_result() writes build/docs/trace/trace.txt
#
# With the option --hlrdocs, it only makes a list of the HLRs for the links of a
# book: write_hlr_list().
#
# Modified by Kirill Brazhnikov, 2026-12-05 to 2026-12-25: more checks (the
# fields and the tables of the headers, one "shall" in each requirement), the
# requirements of the C library and of the mathematical library, the headers of
# assembly files, and the help.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from misc/docs/trace.py; the
# directories of the new source tree and of the scripts; links are left out; the
# Doxyfiles say which files are in which document, and a file of the code that
# is in none or in two is an error; written anew in simple steps with comments,
# for readers who know C better than Python, in five files.
#
# Modified by Kirill Brazhnikov, 2026-12-31: the FACE matrix.

import os
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from check_source import doxyfiles
from check_source import face_matrix
from check_source import function_headers
from check_source import header_form
from check_source import srq_books
from common import command_line
from common import settings

HELP = '''\
Usage: python3 misc/scripts/check_source/trace.py --check [--no-strict]
               [--out DIR]
       python3 misc/scripts/check_source/trace.py --hlrdocs FILE BOOK
       python3 misc/scripts/check_source/trace.py -h | --help

Checks the traceability SRQ - HLR - LLR of the requirements in the books (in the
directories docs) and in the headers of the functions, see "Requirements
traceability" in README.md, and that the Doxyfiles name every file of the code.
Checks the FACE matrix, too ("FACE conformance" in README.md).
The exit status is 1 if it finds an error.

Options:
  --check          check it and write the result to trace.txt
  --no-strict      functions without requirements and SRQs without HLRs are not
                   errors
  --out DIR        the directory of trace.txt (build/docs/trace)
  --hlrdocs FILE BOOK
                   only write the list of the HLRs and their documents to FILE,
                   for the links of a book (jetos/kernel/docs/JetOS_SRQs.xml)
  -h, --help       show this help

How to run it, from the top-level directory (make docs-trace does it):

    python3 misc/scripts/check_source/trace.py --check
'''

# The directory of trace.txt, unless the option --out gives another one.
OUTPUT_DIRECTORY = 'build/docs/trace'


# What the words of the command say.
class Arguments:
    def __init__(self):
        self.check = False          # --check
        self.strict = True          # False with --no-strict
        self.output = None          # the directory of --out
        self.hlr_list = None        # the file of --hlrdocs
        self.book = None            # its book


# What write_result() writes about the functions and the SRQs.
class Coverage:
    def __init__(self):
        # The functions with requirements, without them, and those that aren't
        # compiled: their headers say "None.".
        self.covered = []
        self.uncovered = []
        self.not_compiled = []
        # How many design steps there are, and how many are linked to an LLR.
        self.steps = 0
        self.linked_steps = 0
        # The SRQs that no HLR is traced from.
        self.srqs_without_hlrs = []


# ----------------------------------------------------------------------------
# Comparing the SRQs with the HLRs
# ----------------------------------------------------------------------------

# Returns the names that a list has more than once, sorted.
def duplicates(names):
    seen = set()
    twice = set()
    for name in names:
        if name in seen:
            twice.add(name)
        seen.add(name)
    return sorted(twice)


# Compares the SRQs with the HLRs.
#
#   srqs       the SRQs (srq_books.read_books())
#   headers    the headers of the functions
#   returns    the error messages
def check_traces(srqs, headers):
    # The pairs of an SRQ and an HLR: those that the SRQs list after "Traces
    # To:", and those that the HLRs give after "Traced From:".
    listed = set()
    traced = set()

    srq_names = []
    for srq in srqs:
        srq_names.append(srq.name)
        for hlr in srq.hlrs:
            listed.add((srq.name, hlr))

    requirement_names = []
    # The SRQs that HLRs are traced from.
    used = set()
    for header in headers:
        for hlr in header.hlrs:
            requirement_names.append(hlr.name)
            for name in hlr.traced_from:
                traced.add((name, hlr.name))
                used.add(name)
        for llr in header.llrs:
            requirement_names.append(llr.name)

    errors = []
    for name in duplicates(srq_names) + duplicates(requirement_names):
        errors.append(name + ' is defined twice')
    for srq in srqs:
        if srq.traces_to_fields == 0:
            errors.append(srq.name + ' has no Traces To field')
        elif srq.traces_to_fields > 1:
            errors.append(srq.name + ' has two Traces To fields')
        if srq.not_applicable and srq.name in used:
            errors.append(srq.name + ' is "Not applicable", but HLRs are '
                          'traced from it')
    for name in sorted(used):
        if name not in srq_names:
            errors.append(name + ' does not exist, but HLRs are traced from '
                          'it')

    # For two sets, a - b has the elements of a that b doesn't have.
    for srq, hlr in sorted(traced - listed):
        errors.append('%s is traced from %s, whose Traces To does not list it'
                      % (hlr, srq))
    for srq, hlr in sorted(listed - traced):
        errors.append('%s lists %s in Traces To, which is not traced from it'
                      % (srq, hlr))
    return errors


# Finds out which functions and SRQs have requirements.
#
#   returns    the result (class Coverage)
def read_coverage(srqs, headers):
    coverage = Coverage()
    for header in headers:
        # The headers of types and macros have no function.
        if header.function != '':
            name = header.file + ': ' + header.function
            if len(header.none_fields) > 0:
                coverage.not_compiled.append(name)
            elif len(header.hlrs) > 0:
                coverage.covered.append(name)
            else:
                coverage.uncovered.append(name)
        # Without an LLR, there is nothing that a step can be linked to.
        if len(header.llrs) > 0:
            for step in header.steps:
                coverage.steps = coverage.steps + 1
                if step.is_linked:
                    coverage.linked_steps = coverage.linked_steps + 1

    for srq in srqs:
        if len(srq.hlrs) == 0 and not srq.not_applicable:
            coverage.srqs_without_hlrs.append(srq.name)
    coverage.srqs_without_hlrs.sort()
    return coverage


# ----------------------------------------------------------------------------
# The results
# ----------------------------------------------------------------------------

# Writes a text file, and makes its directory if it doesn't exist.
#
#   lines    the lines of the text
def write_lines(path, lines):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8') as file:
        file.write('\n'.join(lines) + '\n')


# Writes trace.txt, and shows its first part.
#
#   output    the directory of trace.txt
#   shown     the name of this directory for the user
#   face      the lines about the FACE matrix
def write_result(output, shown, srqs, headers, coverage, face, errors):
    hlrs = 0
    llrs = 0
    for header in headers:
        hlrs = hlrs + len(header.hlrs)
        llrs = llrs + len(header.llrs)
    functions = len(coverage.covered) + len(coverage.uncovered)

    lines = [
        'SRQs: %d, without HLRs: %d'
        % (len(srqs), len(coverage.srqs_without_hlrs)),
        'HLRs: %d, LLRs: %d' % (hlrs, llrs),
        'Functions with requirements: %d of %d'
        % (len(coverage.covered), functions),
        'Functions outside the requirements (not compiled): %d'
        % len(coverage.not_compiled),
        'Design steps: %d, linked to LLRs: %d'
        % (coverage.steps, coverage.linked_steps),
    ]
    lines.extend(face)
    lines.append('Errors: %d' % len(errors))
    lines.extend(errors)
    print('==== Traceability (%s)' % os.path.join(shown, 'trace.txt'))
    print('\n'.join(lines))

    lines.append('== Functions without requirements')
    lines.extend(coverage.uncovered)
    lines.append('== Functions outside the requirements (None.)')
    lines.extend(coverage.not_compiled)
    lines.append('== SRQs without HLRs')
    lines.extend(coverage.srqs_without_hlrs)
    write_lines(os.path.join(output, 'trace.txt'), lines)


# Writes the list of the HLRs that a book links to, each with the SRD that has
# it, as XML. misc/configs/docs/srqs.xsl makes the links from it.
#
#   path    the name of the file
#   book    the book: its links lead to the documents of its program
def write_hlr_list(path, book, documents, headers):
    program = doxyfiles.program_of(book)
    # srd_of[file] is the SRD that has a file of this program. A file that the
    # kernel and the hypervisor share is in an SRD of each.
    srd_of = {}
    for document in documents:
        if document.is_srd and document.program == program:
            for file in document.files:
                srd_of[doxyfiles.real_name(file)] = document.name

    lines = ['<hlrs>']
    for header in headers:
        if header.file in srd_of:
            for hlr in header.hlrs:
                lines.append('<h id="%s" d="%s"/>'
                             % (hlr.name, srd_of[header.file]))
    lines.append('</hlrs>')
    write_lines(path, lines)


# ----------------------------------------------------------------------------
# The start
# ----------------------------------------------------------------------------

# Reads the words of the command.
#
#   words      the words after the name of the script
#   returns    what they say (class Arguments), or None if they are wrong
def read_arguments(words):
    arguments = Arguments()
    i = 0
    while i < len(words):
        # How many words come after this one.
        left = len(words) - i - 1
        if words[i] == '--check':
            arguments.check = True
        elif words[i] == '--no-strict':
            arguments.strict = False
        elif words[i] == '--out' and left >= 1:
            arguments.output = words[i + 1]
            i = i + 1
        elif words[i] == '--hlrdocs' and left >= 2:
            # main() goes to another directory. abspath() gives the whole name
            # of a file, which is right from everywhere.
            arguments.hlr_list = os.path.abspath(words[i + 1])
            arguments.book = os.path.abspath(words[i + 2])
            i = i + 2
        else:
            return None
        i = i + 1
    if not arguments.check and arguments.hlr_list is None:
        return None
    return arguments


# Runs the script.
#
#   words      the words after the name of the script
#   returns    the exit status: 0 if all is well, 1 if there is an error, 2 if
#              the command is wrong
def main(words):
    arguments = read_arguments(words)
    if arguments is None:
        sys.stderr.write(HELP)
        return 2
    if arguments.output is not None:
        shown = arguments.output
        output = os.path.abspath(arguments.output)
    else:
        shown = OUTPUT_DIRECTORY
        output = os.path.join(settings.ROOT, OUTPUT_DIRECTORY)

    # The names of all files are those from the top-level directory.
    os.chdir(settings.ROOT)
    documents = doxyfiles.read_documents()
    result = function_headers.read_files(documents)
    headers = result.headers
    if arguments.hlr_list is not None:
        write_hlr_list(arguments.hlr_list, os.path.relpath(arguments.book),
                       documents, headers)
        return 0

    srqs = srq_books.read_books()
    errors = result.errors
    errors.extend(check_traces(srqs, headers))
    errors.extend(srq_books.check_statements(srqs))
    errors.extend(header_form.check_rows(documents))
    errors.extend(header_form.check_fields(documents))
    errors.extend(doxyfiles.check_documents(documents))
    rows = face_matrix.check(srqs, errors)
    coverage = read_coverage(srqs, headers)
    write_result(output, shown, srqs, headers, coverage,
                 face_matrix.summary(rows), errors)

    if len(errors) > 0:
        return 1
    if arguments.strict and (len(coverage.uncovered) > 0
                             or len(coverage.srqs_without_hlrs) > 0):
        print('TRACE_STRICT: functions or SRQs are not covered')
        return 1
    return 0


if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    sys.exit(main(sys.argv[1:]))
