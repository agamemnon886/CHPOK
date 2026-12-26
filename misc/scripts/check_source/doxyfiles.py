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
# Finds out which files of the source tree are in which document. The documents
# are made by Doxygen (make docs). For each one there is a Doxyfile, a text file
# with settings, in the directory docs of a package or of a library:
#
#   jetos/kernel/docs/Doxyfile.kernel_SRD
#   jetos/kernel/docs/Doxyfile.kernel_SDD
#
# An SRD (Software Requirements Document) has the high level requirements of the
# functions, an SDD (Software Design Document) everything else.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in trace.py; written anew
# in simple steps with comments, for readers who know C better than Python.

import glob
import os
import re
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

HELP = '''\
Usage: misc/scripts/check_source/trace.py uses this file; it isn't run by
itself.

It finds out which files of the source tree are in which document.

How to check the requirements, from the top-level directory:

    make docs-trace
'''

# The directories docs of the packages and of the libraries. A * stands for any
# name of a directory. The books of the SRQs are there too.
DOCS_DIRECTORIES = [
    'jetos/*/docs',
    'jetos/*/*/docs',
    'hypervisor/docs',
    'hypervisor/*/*/docs',
]

# The code that has to be in a document. The hypervisor has links to files of
# JetOS: they are files of both.
CODE_DIRECTORIES = [
    'jetos/kernel',
    'jetos/csps',
    'jetos/bsps',
    'jetos/libs',
    'jetos/syspart',
    'hypervisor/core',
    'hypervisor/include',
    'hypervisor/csps',
    'hypervisor/bsps',
]

# The endings of the files that an SRD has, and of those that an SDD has: it
# also describes the types and the macros in the headers.
CODE = ('.c', '.S')
CODE_AND_HEADERS = ('.c', '.S', '.h')

# A setting of a Doxyfile. The parts in parentheses are the name, the = or the
# +=, and the values.
# Examples: INPUT = jetos/kernel/core    EXCLUDE += jetos/kernel/debug/x.c
SETTING = re.compile(r'(@?\w+) *(\+?=)(.*)')


# A program or a library: a part of the source tree with requirements of its
# own.
class Program:
    def __init__(self, directory, srq_start, tag):
        # The directory of its packages and documents.
        self.directory = directory
        # How the SRQs start that its HLRs are traced from. If this is empty,
        # its functions have no requirements.
        self.srq_start = srq_start
        # What the identifiers of its HLRs and LLRs have after HLRQ_ or LLRQ_.
        # If this is empty, they may have anything there.
        self.tag = tag


# A file belongs to the first one in this list that its directory fits.
PROGRAMS = [
    Program('jetos/libs/libc/', 'SRQ_LIBC_', 'LIBC_'),
    Program('jetos/libs/libm/', 'SRQ_LIBM_', 'LIBM_'),
    Program('jetos/libs/', '', ''),
    Program('jetos/syspart/', '', ''),
    Program('jetos/', 'SRQ_JET_', ''),
    Program('hypervisor/', 'SRQ_HV_', ''),
]


# A document that Doxygen makes.
class Document:
    def __init__(self, name, program):
        # Its name, such as kernel_SRD.
        self.name = name
        # The program that it is about, one of PROGRAMS.
        self.program = program
        # Whether it is an SRD. If not, it is an SDD.
        self.is_srd = name.endswith('_SRD')
        # The files that it has, and those that its Doxyfile leaves out.
        self.files = []
        self.excluded = []


# ----------------------------------------------------------------------------
# Finding files
# ----------------------------------------------------------------------------

# Returns the program that a file in a directory docs belongs to.
def program_of(path):
    for program in PROGRAMS:
        if path.startswith(program.directory):
            return program
    raise ValueError('%s is in the directory of no program' % path)


# Returns the files in the directories docs that have a name, sorted.
#
#   name    the name; a * in it stands for any characters
def files_in_docs(name):
    paths = []
    for directory in DOCS_DIRECTORIES:
        # glob() gives all files that fit a name with a *.
        paths.extend(glob.glob(os.path.join(directory, name)))
    return sorted(paths)


# Returns the files whose names have one of some endings, sorted.
#
#   places     directories, which are searched with all directories in them, or
#              names of files
#   endings    the endings, such as CODE
def files_in(places, endings):
    paths = []
    for place in places:
        if os.path.isfile(place) and place.endswith(endings):
            paths.append(place)
        # walk() goes through a directory and all directories in it. For each
        # one, it gives its name, the directories in it, and the files in it.
        for directory, others, names in os.walk(place, followlinks=True):
            for name in names:
                if name.endswith(endings):
                    paths.append(os.path.join(directory, name))
    return sorted(paths)


# Returns the name of a file from the top-level directory. If it is a link, this
# is the name of the file that it leads to.
def real_name(path):
    return os.path.relpath(os.path.realpath(path))


# Returns the files that are in at least one of some documents, sorted. Each
# file is there only once, even if there are links to it.
def documented_files(documents, endings):
    names = set()
    for document in documents:
        for path in document.files:
            if path.endswith(endings):
                names.add(real_name(path))
    return sorted(names)


# ----------------------------------------------------------------------------
# Reading the Doxyfiles
# ----------------------------------------------------------------------------

# Reads two settings of a Doxyfile: INPUT, the directories and files that
# Doxygen reads, and EXCLUDE, those that it leaves out.
#
#   returns    a table with the list of the values for each of the two names
def read_settings(path):
    settings = {'INPUT': [], 'EXCLUDE': []}
    with open(path, encoding='utf-8') as file:
        text = file.read()
    # A line that ends with a backslash goes on in the next one.
    text = text.replace('\\\n', ' ')
    for line in text.split('\n'):
        found = SETTING.match(line)
        if found is None:
            continue
        name = found.group(1)
        if name not in settings:
            continue
        # A = replaces the values that the setting had before, a += adds some.
        if found.group(2) == '=':
            settings[name] = []
        settings[name].extend(found.group(3).split())
    return settings


# Reads all Doxyfiles.
#
#   returns    the list of the documents
def read_documents():
    documents = []
    for path in files_in_docs('Doxyfile.*'):
        # The name of the document is what comes after the first point.
        name = os.path.basename(path).split('.', 1)[1]
        document = Document(name, program_of(path))
        endings = CODE_AND_HEADERS
        if document.is_srd:
            endings = CODE

        settings = read_settings(path)
        document.excluded = files_in(settings['EXCLUDE'], endings)
        for file in files_in(settings['INPUT'], endings):
            if file not in document.excluded:
                document.files.append(file)
        documents.append(document)
    return documents


# ----------------------------------------------------------------------------
# Checking the Doxyfiles
# ----------------------------------------------------------------------------

# Checks that each file of the code is in one SRD (but for the headers) and in
# one SDD, unless a Doxyfile leaves it out.
#
#   returns    the list of the error messages
def check_documents(documents):
    srds = []
    sdds = []
    for document in documents:
        if document.is_srd:
            srds.append(document)
        else:
            sdds.append(document)
    return (check_kind('SRD', srds, CODE) +
            check_kind('SDD', sdds, CODE_AND_HEADERS))


# The same for the documents of one kind.
#
#   kind         SRD or SDD, for the messages
#   documents    all documents of this kind
#   endings      the endings of the files that have to be in them
def check_kind(kind, documents, endings):
    # In how many documents each file is, and the files that are left out.
    count = {}
    excluded = set()
    for document in documents:
        for path in document.files:
            count[path] = count.get(path, 0) + 1
        excluded.update(document.excluded)

    errors = []
    for path in files_in(CODE_DIRECTORIES, endings):
        if path not in count:
            if path not in excluded:
                errors.append('%s is in no %s' % (path, kind))
        elif count[path] > 1:
            errors.append('%s is in more than one %s' % (path, kind))
    return errors


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
