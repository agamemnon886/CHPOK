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
# Reads the headers of the functions: the comments in the C and assembly files
# that Doxygen makes the documents of (README.md, "Function documentation").
# These are the parts of a header that this file reads:
#
#   /**
#    * @funcname pok_example
#    * ...
#    * @hlr
#    * - @hlrid{HLRQ_EXAMPLE_01}: `pok_example()` shall return 0.
#    *   @traced_from{SRQ_JET_GEN_001}
#    *   @traces_to{LLRQ_EXAMPLE_01}
#    *
#    * @llr
#    * - @llrid{LLRQ_EXAMPLE_01}: `pok_example()` shall return `x`.
#    *   @traced_from{HLRQ_EXAMPLE_01}
#    *
#    * @design
#    * 1. Set `x` to 0. @llrref{LLRQ_EXAMPLE_01}
#    * 2. Return `x`. @llrref{LLRQ_EXAMPLE_01}
#    * ...
#    */
#
# A header is read in these steps:
#
#   1. headers_in() finds the headers of a file and splits each one into its
#      fields: @funcname, @hlr, @llr, ...
#   2. read_requirements() reads the fields @hlr and @llr
#   3. read_steps() reads the field @design
#   4. check_header() checks that all of this fits together
#
# read_files() does this for all files whose functions have requirements.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in trace.py; written anew
# in simple steps with comments, for readers who know C better than Python. The
# older form of the trace lists, links after the words "Traced From:", which no
# header has, isn't read any more. A message has the line of the requirement or
# of the step that it is about, not that of the end of it.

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
from common import command_line

HELP = '''\
Usage: misc/scripts/check_source/trace.py uses this file; it isn't run by
itself.

It reads the requirements and the design steps in the headers of the functions,
and checks that they fit together.

How to check the requirements, from the top-level directory:

    make docs-trace
'''

# The text of a field that has nothing.
NONE = ' * None.'


# ----------------------------------------------------------------------------
# What a header is searched for
# ----------------------------------------------------------------------------
#
# misc/scripts/README explains the signs of these regular expressions. Doxygen
# also takes a \ in place of the @ of a command, so [\\@] stands for both.

# The first line of a field. The part in parentheses is its name.
# Example: " * @hlr"
FIELD = re.compile(r' \* @(\w+)')

# The start of a requirement. The parts in parentheses are the kind of the
# command, hlr or llr, and the identifier.
# Example: " * - @hlrid{HLRQ_TIME_POK_CLOCK_GETTIME_01}:"
REQUIREMENT = re.compile(r' \* - [\\@]([hl]lr)id\{([HL]LRQ_[A-Z0-9_]+)\}:')

# The start of a trace list. The part in parentheses is its kind.
# Example: "@traced_from{"
TRACE_LIST = re.compile(r'[\\@](traced_from|traces_to)\{')

# The identifier of a requirement of any level.
# Examples: SRQ_JET_IPC_015  HLRQ_BSP_SET_NEXT_TICK_01
IDENTIFIER = re.compile(r'(SRQ|HLRQ|LLRQ)_[A-Z0-9_]+')

# The start of a step of the design. The first part in parentheses is what comes
# before the number: its length says how deep the step is. The second part is
# the number.
# Examples: " * 4. "  " *    2. "
STEP = re.compile(r'( \* +)([0-9]+)\. ')

# The link of a step to an LLR. The part in parentheses is the identifier.
# Example: "@llrref{LLRQ_BSP_SET_NEXT_TICK_01}"
STEP_LINK = re.compile(r'[\\@]llrref\{([A-Z0-9_]+)\}')

# A link to a requirement of any level. The commands @srqref and @hlrref are
# only for Doxygen, which makes the links of a trace list with them.
# Example: "@llrref{"
ANY_LINK = re.compile(r'[\\@](srq|hlr|llr)ref\{')

# The word "shall". \b keeps "shallow" out.
SHALL = re.compile(r'\bshall\b')


# ----------------------------------------------------------------------------
# The parts of a header
# ----------------------------------------------------------------------------

# A line of a file.
class Line:
    def __init__(self, number, text):
        self.number = number        # counted from 1
        self.text = text


# A field of a header, such as @hlr.
class Field:
    def __init__(self, name):
        self.name = name            # its name without the @
        self.lines = []             # the lines after the one with its name


# An HLR or an LLR.
class Requirement:
    def __init__(self, name, line):
        self.name = name            # its identifier
        self.line = line            # the number of its first line
        self.text = ''              # all of its text after the identifier
        self.traced_from = []       # the identifiers in @traced_from{...}
        self.traces_to = []         # the identifiers in @traces_to{...}


# A step of the design.
class Step:
    def __init__(self, number, depth, parent, line):
        self.number = number        # its whole number, such as 4.2.1
        self.depth = depth          # how far its number is from the margin
        self.parent = parent        # the step that it is a part of, or None
        self.line = line            # the number of its first line
        self.links = []             # the LLRs that it is linked to
        # Whether it, or a step that it is a part of, is linked to an LLR of its
        # function. check_steps() sets it.
        self.is_linked = False


# A header: a comment that starts with /**. Types and macros have headers too,
# without requirements.
class Header:
    def __init__(self, file):
        self.file = file            # the name of its file
        self.last_line = 0          # the number of its last line
        # The name of the function; empty if this isn't the header of a
        # function, and ? if the name is missing.
        self.function = ''
        # Its fields, in their order. Every line that starts with a command
        # begins one, also @table or @row, whose lines nobody reads here.
        self.fields = []
        self.hlrs = []              # its requirements
        self.llrs = []
        self.steps = []             # the steps of its design
        # Those of the fields hlr, llr and design that only have "None.".
        self.none_fields = set()


# What read_files() has read.
class Headers:
    def __init__(self):
        self.headers = []           # all headers, in the order of the files
        self.errors = []            # the error messages


# ----------------------------------------------------------------------------
# Step 1: the headers of a file and their fields
# ----------------------------------------------------------------------------

# Returns the lines of a file.
def lines_of(path):
    # In the encoding latin-1, each byte is a character: so there is no file
    # that can't be read.
    with open(path, encoding='latin-1') as file:
        text = file.read()
    lines = []
    number = 0
    for line in text.split('\n'):
        number = number + 1
        lines.append(Line(number, line))
    return lines


# Returns the headers of a file, with their fields.
def headers_in(path):
    headers = []
    # The header that the current line is in, or None.
    header = None
    for line in lines_of(path):
        if line.text.startswith('/**'):
            header = Header(path)
            # A comment that ends in the same line, such as /** @} */, has no
            # fields.
            if '*/' in line.text:
                header = None
        elif header is not None:
            if '*/' in line.text:
                header.last_line = line.number
                headers.append(header)
                header = None
            else:
                add_line(header, line)
    return headers


# Adds a line to a header.
def add_line(header, line):
    found = FIELD.match(line.text)
    if found is not None:
        header.fields.append(Field(found.group(1)))
        if found.group(1) == 'funcname':
            # The words of the line: "*", "@funcname" and the name.
            words = line.text.split()
            if len(words) > 2:
                header.function = words[2].replace('`', '')
            else:
                header.function = '?'
    elif len(header.fields) > 0:
        # The line belongs to the last field.
        header.fields[-1].lines.append(line)


# ----------------------------------------------------------------------------
# Step 2: the requirements
# ----------------------------------------------------------------------------

# Reads a field @hlr or @llr.
#
#   header     the header
#   field      the field
#   program    the program of the file (doxyfiles.PROGRAMS)
#   errors     the list to which the error messages are added
#   returns    the requirements
def read_requirements(header, field, program, errors):
    requirements = []
    # The requirement that the current line belongs to.
    requirement = None
    for line in field.lines:
        found = REQUIREMENT.match(line.text)
        if found is not None:
            command = found.group(1)
            name = found.group(2)
            requirement = Requirement(name, line.number)
            requirement.text = line.text[found.end():]
            requirements.append(requirement)
            check_name(header, requirement, field.name, command, program,
                       errors)
        elif requirement is not None:
            # Another line of its text, without the " *" at the margin.
            text = line.text
            if text.startswith(' *'):
                text = text[2:]
            requirement.text = requirement.text + '\n' + text
        elif line.text == NONE:
            header.none_fields.add(field.name)
        elif line.text.strip(' *') != '':
            add_error(errors, header, line.number,
                      'text outside a requirement')

    for requirement in requirements:
        read_trace_lists(header, requirement, field.name, errors)
    return requirements


# Checks the identifier of a requirement.
#
#   field      the name of its field, hlr or llr
#   command    the kind of the command that it is written with, hlr or llr
def check_name(header, requirement, field, command, program, errors):
    name = requirement.name
    # The kind that the identifier itself tells: HLRQ_... is an hlr.
    kind = name[:3].lower()
    if kind != field:
        add_error(errors, header, requirement.line,
                  name + ' is in the wrong field')
    if kind != command:
        add_error(errors, header, requirement.line,
                  name + ' is written with the wrong command')
    # HLRQ_ and LLRQ_ have five characters.
    if not name[5:].startswith(program.tag):
        add_error(errors, header, requirement.line,
                  '%s does not start with %s%s'
                  % (name, name[:5], program.tag))


# Reads the trace lists of a requirement, and checks its statement: the text
# before them.
def read_trace_lists(header, requirement, field, errors):
    name = requirement.name
    text = requirement.text
    found = TRACE_LIST.search(text)

    statement = text
    if found is not None:
        statement = text[:found.start()]

    while found is not None:
        # The list goes up to the next }, maybe over several lines.
        start = found.end()
        end = text.find('}', start)
        if end < 0:
            add_error(errors, header, requirement.line,
                      name + ': a trace list is not closed')
            break
        names = read_list(header, requirement, text[start:end], errors)
        if found.group(1) == 'traced_from':
            requirement.traced_from.extend(names)
        elif field == 'llr':
            add_error(errors, header, requirement.line,
                      name + ' has Traces To, which an LLR has not')
        else:
            requirement.traces_to.extend(names)
        # Search for the next list after this one.
        found = TRACE_LIST.search(text, end)

    if len(requirement.traced_from) == 0:
        add_error(errors, header, requirement.line,
                  name + ' is traced from nothing')
    if ANY_LINK.search(text) is not None:
        add_error(errors, header, requirement.line,
                  name + ' has a link such as @llrref{...} in its text, which '
                  'only a step of the design has')
    error = shall_error(name, statement)
    if error is not None:
        add_error(errors, header, requirement.line, error)


# Returns the identifiers in a trace list.
#
#   text    what is between its { and its }: identifiers with commas between
#           them
def read_list(header, requirement, text, errors):
    if text.strip() == '':
        add_error(errors, header, requirement.line,
                  requirement.name + ' has an empty trace list')
        return []
    names = []
    for part in text.split(','):
        # The words of the part with one space between them. There is only one,
        # unless something is wrong.
        name = ' '.join(part.split())
        # fullmatch(): the whole text has to fit, not only its start.
        if IDENTIFIER.fullmatch(name) is not None:
            names.append(name)
        else:
            add_error(errors, header, requirement.line,
                      '%s: "%s" in a trace list is not a requirement '
                      'identifier' % (requirement.name, name))
    return names


# Checks that the statement of a requirement has the word "shall" once: it
# states one behaviour (README.md, "Requirements traceability"). srq_books.py
# calls it for the SRQs, too.
#
#   returns    the error message, or None
def shall_error(name, statement):
    count = len(SHALL.findall(statement))
    if count == 1:
        return None
    return '%s has %d "shall", not one' % (name, count)


# ----------------------------------------------------------------------------
# Step 3: the steps of the design
# ----------------------------------------------------------------------------

# Reads a field @design.
#
#   returns    the steps, in their order
def read_steps(header, field, errors):
    steps = []
    # The step that the current line belongs to.
    step = None
    for line in field.lines:
        found = STEP.match(line.text)
        if found is not None:
            depth = len(found.group(1))
            # The new step is a part of the last step before it that is less
            # deep. The search goes from the last step to the steps that it is
            # itself a part of.
            parent = step
            while parent is not None and parent.depth >= depth:
                parent = parent.parent
            number = found.group(2)
            if parent is not None:
                number = parent.number + '.' + number
            step = Step(number, depth, parent, line.number)
            steps.append(step)
        elif step is None and line.text == NONE:
            header.none_fields.add(field.name)

        for link in STEP_LINK.finditer(line.text):
            if step is None:
                add_error(errors, header, line.number, link.group(1) +
                          ' is linked outside a step of the design')
            else:
                step.links.append(link.group(1))
    return steps


# ----------------------------------------------------------------------------
# Step 4: does all of this fit together?
# ----------------------------------------------------------------------------

# Adds an error message.
#
#   errors    the list of the messages
#   line      the number of the line that the message is about
def add_error(errors, header, line, text):
    errors.append('%s:%d: %s' % (header.file, line, text))


# Returns the names of some requirements.
def names_of(requirements):
    names = []
    for requirement in requirements:
        names.append(requirement.name)
    return names


# Checks a header that has been read.
#
#   srq_starts    how the SRQs start that its HLRs may be traced from
def check_header(header, srq_starts, errors):
    check_hlrs(header, srq_starts, errors)
    check_llrs(header, errors)
    check_steps(header, errors)
    check_both_ways(header, errors)

    # A function that isn't compiled has "None." in all three fields, and
    # nothing else there.
    if header.function != '' and len(header.none_fields) > 0:
        if (len(header.none_fields) < 3 or len(header.hlrs) > 0
                or len(header.llrs) > 0 or len(header.steps) > 0):
            add_error(errors, header, header.last_line, header.function +
                      ': None. is not alone in each of @hlr, @llr and @design')


# Checks what the HLRs of a header are traced from, and what they trace to.
def check_hlrs(header, srq_starts, errors):
    # The HLRs that at least one LLR is traced from.
    with_llr = set()
    for llr in header.llrs:
        with_llr.update(llr.traced_from)

    for hlr in header.hlrs:
        for name in hlr.traced_from:
            if not name.startswith(tuple(srq_starts)):
                add_error(errors, header, hlr.line,
                          '%s is traced from %s, not an SRQ of this program'
                          % (hlr.name, name))
        for name in hlr.traces_to:
            if not name.startswith('LLRQ_'):
                add_error(errors, header, hlr.line,
                          '%s lists %s in Traces To, which is not an LLR'
                          % (hlr.name, name))
        if hlr.name not in with_llr:
            add_error(errors, header, hlr.line, hlr.name + ' has no LLR')


# Checks what the LLRs of a header are traced from, and that each one is linked
# to a step.
def check_llrs(header, errors):
    hlr_names = names_of(header.hlrs)
    linked = set()
    for step in header.steps:
        linked.update(step.links)

    for llr in header.llrs:
        for name in llr.traced_from:
            if name not in hlr_names:
                add_error(errors, header, llr.line,
                          '%s is traced from %s, not an HLR of this function'
                          % (llr.name, name))
        if llr.name not in linked:
            add_error(errors, header, llr.line,
                      llr.name + ' is linked to no step of the design')


# Checks that each step is linked to an LLR of its function: by itself, or by a
# step that it is a part of.
def check_steps(header, errors):
    llr_names = names_of(header.llrs)
    # A step comes after the one that it is a part of, so is_linked of that one
    # is already known.
    for step in header.steps:
        if step.parent is not None and step.parent.is_linked:
            step.is_linked = True
        for name in step.links:
            if name in llr_names:
                step.is_linked = True
            else:
                add_error(errors, header, step.line,
                          '%s: step %s is linked to %s, not an LLR of this '
                          'function' % (header.function, step.number, name))
        # A function of a library without requirements has no LLRs to link to.
        if not step.is_linked and len(header.llrs) > 0:
            add_error(errors, header, step.line,
                      '%s: step %s of the design is linked to no LLR'
                      % (header.function, step.number))


# Checks that the list "Traces To" of each HLR has exactly the LLRs that are
# traced from it.
def check_both_ways(header, errors):
    for hlr in header.hlrs:
        traced = []
        for llr in header.llrs:
            if hlr.name in llr.traced_from:
                traced.append(llr.name)

        for name in hlr.traces_to:
            # check_hlrs() has reported what isn't an LLR.
            if name.startswith('LLRQ_') and name not in traced:
                add_error(errors, header, hlr.line,
                          '%s lists %s in Traces To, which is not traced from '
                          'it' % (hlr.name, name))
        for name in traced:
            if name not in hlr.traces_to:
                add_error(errors, header, hlr.line,
                          '%s is traced from %s, whose Traces To does not '
                          'list it' % (name, hlr.name))


# ----------------------------------------------------------------------------
# What trace.py calls
# ----------------------------------------------------------------------------

# Reads and checks the headers of all files whose functions have requirements.
#
#   documents    the documents (doxyfiles.read_documents())
#   returns      the headers and the error messages (class Headers)
def read_files(documents):
    # programs[file] has the programs that a file belongs to. A file that the
    # kernel and the hypervisor share belongs to both.
    programs = {}
    for document in documents:
        if document.is_srd and document.program.srq_start != '':
            for path in document.files:
                name = doxyfiles.real_name(path)
                if name not in programs:
                    programs[name] = []
                programs[name].append(document.program)

    result = Headers()
    for file in sorted(programs):
        srq_starts = []
        for program in programs[file]:
            srq_starts.append(program.srq_start)
        for header in headers_in(file):
            read_header(header, programs[file][-1], result.errors)
            check_header(header, srq_starts, result.errors)
            result.headers.append(header)
    return result


# Reads the requirements and the design steps from the fields of a header.
def read_header(header, program, errors):
    for field in header.fields:
        if field.name == 'hlr':
            header.hlrs.extend(read_requirements(header, field, program,
                                                 errors))
        elif field.name == 'llr':
            header.llrs.extend(read_requirements(header, field, program,
                                                 errors))
        elif field.name == 'design':
            header.steps.extend(read_steps(header, field, errors))


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
