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
# Reads the system requirements (SRQs) from their books: XML files in the
# directories docs/SRQs of the kernel, of the hypervisor, of the C library and
# of the mathematical library. An SRQ looks like this:
#
#   <section xml:id="SRQ_JET_IPC_015" role="requirement">
#     <title><phrase role="srq">SRQ_JET_IPC_015</phrase></title>
#     <para>The kernel shall ...</para>
#     <formalpara>
#       <title>Traces To:</title>
#       <para>HLRQ_PORT_FIRST_01
#         HLRQ_PORT_SECOND_01</para>
#     </formalpara>
#   </section>
#
# "Traces To:" has the HLRs that are traced from the SRQ, or it starts with "Not
# applicable". The other fields, such as Rationale, are formalparas, too.
#
# Python's module ElementTree reads the text of a file. It gives for each
# element:
#
#   element.tag              its name
#   element.get(name)        the text of an attribute
#   for child in element:    a loop over the elements in it
#   element.itertext()       all pieces of text in it, also in its children
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in trace.py; written anew
# in simple steps with comments, for readers who know C better than Python.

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

from check_source import doxyfiles
from check_source import function_headers
from common import command_line

HELP = '''\
Usage: misc/scripts/check_source/trace.py uses this file; it isn't run by
itself.

It reads the system requirements (SRQs) from their books.

How to check the requirements, from the top-level directory:

    make docs-trace
'''

# The attribute xml:id of an element. ElementTree writes "xml" with its full
# name.
XML_ID = '{http://www.w3.org/XML/1998/namespace}id'

# The identifier of an HLR.
# Example: HLRQ_BSP_SET_NEXT_TICK_01
HLR = re.compile(r'HLRQ_[A-Z0-9_]+')


# A system requirement.
class Srq:
    def __init__(self, name, file):
        self.name = name                # its identifier
        self.file = file                # the file that it is in
        self.statement = ''             # its text without title and fields
        self.traces_to_fields = 0       # how many fields "Traces To:" it has
        self.hlrs = []                  # the HLRs in them
        self.not_applicable = False     # whether they say "Not applicable"


# Returns the name of an element without the address of its namespace, which
# ElementTree writes in front of it: "{http://docbook.org/ns/docbook}para" is
# "para".
def tag_of(element):
    return element.tag.split('}')[-1]


# Returns all text in an element.
def text_of(element):
    return ''.join(element.itertext())


# Returns the text of the first element with a name in another one; it is empty
# if there is none.
def text_of_child(element, tag):
    for child in element:
        if tag_of(child) == tag:
            return text_of(child)
    return ''


# Reads an SRQ from its element.
def read_srq(element, file):
    srq = Srq(element.get(XML_ID), file)
    for child in element:
        tag = tag_of(child)
        if tag == 'formalpara':
            if text_of_child(child, 'title').strip() == 'Traces To:':
                srq.traces_to_fields = srq.traces_to_fields + 1
                text = text_of_child(child, 'para')
                if text.startswith('Not applicable'):
                    srq.not_applicable = True
                srq.hlrs.extend(HLR.findall(text))
        elif tag != 'title':
            srq.statement = srq.statement + text_of(child) + ' '
    return srq


# Reads the SRQs of all books.
#
#   returns    the SRQs, in the order of their files
def read_books():
    srqs = []
    for file in doxyfiles.files_in_docs('SRQs/*.xml'):
        root = xml.etree.ElementTree.parse(file).getroot()
        # iter() gives all elements of the file, however deep they are.
        for element in root.iter():
            # An element that isn't an SRQ has another xml:id, or none.
            if element.get(XML_ID, '').startswith('SRQ_'):
                srqs.append(read_srq(element, file))
    return srqs


# Checks the statements of the SRQs.
#
#   returns    the error messages
def check_statements(srqs):
    errors = []
    for srq in srqs:
        error = function_headers.shall_error(srq.name, srq.statement)
        if error is not None:
            errors.append('%s: %s' % (srq.file, error))
    return errors


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
