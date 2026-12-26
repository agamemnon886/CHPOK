#!/usr/bin/env python3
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
# The traceability check of the requirements (README.md, "Requirements
# traceability"), run by make docs-trace. It reads the high and low level
# requirements (HLRs, LLRs) and the design steps of the function headers
# of the C files that the Doxyfiles name, and the Traces To fields of the
# system requirements (SRQs) in the books; it writes build/docs/trace/trace.txt
# (the counts, the errors, the functions without requirements, the
# functions outside the requirements and the SRQs without HLRs) and fails
# if it finds an error (see check()), or with the default strict check
# if a function has no requirements or an SRQ no HLRs. With --hlrdocs it
# only writes the list of the HLRs, each with the document that has it,
# which misc/configs/docs/srqs.xsl uses for the links of the SRQ books.
#
# Usage (from any directory):
#   python3 misc/scripts/check_source/trace.py --check [--no-strict] [--out DIR]
#   python3 misc/scripts/check_source/trace.py --hlrdocs FILE BOOK
#
# Modified by Kirill Brazhnikov, 2026-12-05: the headers may write the
# commands with @ as well as with \ (@hlrid, @llrref, ...) and a trace list
# as @traced_from{ID, ...} or @traces_to{ID, ...} (README.md,
# "Commands"); a row of a table, @row{name, type, description}, whose type
# has unbalanced parentheses (a comma of the type not written \,) is an
# error. The fields of a function header must be in their order, with
# @description, @hlr and @llr (the SRD and the SDD of a component leave
# out fields by their place); the HLRs are in the Software Requirements
# Document of their component, docs/<component>_SRD.pdf.
#
# Modified by Kirill Brazhnikov, 2026-12-06: the C library and the
# mathematical library of libpok (libpok/libc, libpok/libm) have
# requirements: their HLRs are traced from the SRQs of their own books
# (SRQ_LIBC_*, SRQ_LIBM_*), their identifiers start with HLRQ_LIBC_ and
# LLRQ_LIBC_ (HLRQ_LIBM_, LLRQ_LIBM_), and common/ is traced only from
# SRQ_JET_* and SRQ_HV_*. While the requirements of the two libraries
# are written, area by area, the functions and the SRQs of the areas
# still in ROLLOUT are listed without failing the strict check. The area
# errno of the C library (libpok/libc/errno, SRQ_LIBC_ERRNO_*, except
# SRQ_LIBC_ERRNO_003, which waits for the functions that store an error
# number in errno) has its requirements and left ROLLOUT.
#
# Modified by Kirill Brazhnikov, 2026-12-07: the area ctype of the C
# library (libpok/libc/ctype, SRQ_LIBC_CTYPE_*) has its requirements and
# left ROLLOUT, as has the area string (libpok/libc/string,
# SRQ_LIBC_STRING_*), except SRQ_LIBC_STRING_013 and 014 (strdup() and
# strndup(), which come with malloc()).
#
# Modified by Kirill Brazhnikov, 2026-12-10: the area stdlib of the C
# library (libpok/libc/stdlib, SRQ_LIBC_STDLIB_*) has its requirements and
# left ROLLOUT, except abort() and its SRQs, atof() and strtod() and the
# SRQs of the allocation of memory, which come in later areas; so has
# SRQ_LIBC_ERRNO_003, which the strto*() functions trace to. The
# allocation of memory (malloc() and the like, strdup(), strndup()) has
# its requirements too and left ROLLOUT, as has the area inttypes
# (SRQ_LIBC_INTTYPES_*, whose functions are in libpok/libc/stdlib).
#
# Modified by Kirill Brazhnikov, 2026-12-11: atof(), strtod(), strtof()
# and strtold() have their requirements: SRQ_LIBC_STDLIB_007 and 012 left
# ROLLOUT.
#
# Modified by Kirill Brazhnikov, 2026-12-12: the functions of formatted
# output (printf.c, sprintf.c and the engine format.c and format_float.c)
# have their requirements; the rest of libpok/libc/stdio and the SRQs of
# fprintf(), sscanf() and the streams stay in ROLLOUT. The streams (stdin,
# stdout, stderr and the functions that write to them) have their
# requirements too: only the SRQs of sscanf() stay in ROLLOUT. So do
# sscanf() and vsscanf() (sscanf.c and the engine scan.c and
# scan_number.c): SRQ_LIBC_STDIO_008 and 009 left ROLLOUT. The area time of
# the C library (libpok/libc/time, SRQ_LIBC_TIME_*) has its requirements
# and left ROLLOUT, as has the area locale (libpok/libc/locale,
# SRQ_LIBC_LOCALE_*).
#
# Modified by Kirill Brazhnikov, 2026-12-13: the area setjmp of the C
# library (libpok/libc/setjmp, SRQ_LIBC_SETJMP_*) has its requirements and
# left ROLLOUT. The assembly files (.S) are read as the C files are: the
# functions of libpok written in assembly have their headers there. The
# area assert of the C library (libpok/libc/assert, SRQ_LIBC_ASSERT_*) and
# abort() (SRQ_LIBC_STDLIB_001 and 002) have their requirements and left
# ROLLOUT.
# The areas of the mathematical library leave ROLLOUT one by one: the
# header (SRQ_LIBM_MATH_*) and the classification (SRQ_LIBM_CLASS_*, whose
# functions are in libpok/libm) have their requirements and left it; the
# directory libpok/libm stays in it until each of its functions has its
# requirements.
#
# Modified by Kirill Brazhnikov, 2026-12-16: the area fenv of the
# mathematical library (SRQ_LIBM_FENV_*, libpok/libm/x86_64/fenv.c and
# libpok/libm/arm64/fenv.c) has its requirements and left ROLLOUT, as have
# the areas of the trigonometric and the hyperbolic functions
# (SRQ_LIBM_TRIG_*, SRQ_LIBM_HYP_*), whose functions in libpok/libm have
# their requirements.
#
# Modified by Kirill Brazhnikov, 2026-12-17: the area of the exponential
# and logarithmic functions (SRQ_LIBM_EXP_*) has its requirements and left
# ROLLOUT, except SRQ_LIBM_EXP_002, the SRQ of exp2(), which the library
# doesn't have yet. So has the area of the power and absolute-value
# functions (SRQ_LIBM_POW_*).
#
# Modified by Kirill Brazhnikov, 2026-12-18: the area of the error and gamma
# functions (SRQ_LIBM_ERF_*) has its requirements and left ROLLOUT, except
# SRQ_LIBM_ERF_004, the SRQ of tgamma(), which the library doesn't have yet.
# So have the areas of rounding, remainder and manipulation
# (SRQ_LIBM_NEAR_*, SRQ_LIBM_REM_*, SRQ_LIBM_MANIP_*), except the SRQs of
# the functions that the library doesn't have yet: nearbyint(), lrint(),
# llrint(), lround(), llround(), remquo() and nan(). So has the area of
# the Bessel functions (SRQ_LIBM_BESSEL_*), and nearbyint(), lrint(),
# llrint(), lround() and llround() have theirs: SRQ_LIBM_NEAR_003, 005,
# 006, 008 and 009 left ROLLOUT.
#
# Modified by Kirill Brazhnikov, 2026-12-19: remquo(), nan(), nexttoward(),
# scalbln() and their float versions have their requirements:
# SRQ_LIBM_MANIP_002 and SRQ_LIBM_REM_003 left ROLLOUT. So have fdim(),
# fma(), fmax(), fmin() and their float versions: the area of the maximum,
# minimum, positive difference and multiply-add functions
# (SRQ_LIBM_MAXMIN_*) left ROLLOUT. So have exp2(), tgamma() and their
# float versions: SRQ_LIBM_EXP_002 and SRQ_LIBM_ERF_004 left ROLLOUT.
#
# Modified by Kirill Brazhnikov, 2026-12-24: every function of the
# mathematical library has its requirements, so libpok/libm left ROLLOUT,
# as has the area of <tgmath.h> (SRQ_LIBM_TGMATH_*), whose SRQs its macros
# meet. The last areas, the general constraints, <limits.h> and the profile
# (SRQ_LIBC_GEN_*, SRQ_LIBC_LIMITS_*, SRQ_LIBC_UNISTD_*), are met by the
# headers and the build of the C library: the requirements of both
# libraries are complete, and ROLLOUT is removed, so that the strict check
# covers every function and every SRQ. A requirement (an SRQ, an HLR or an
# LLR) whose statement doesn't have exactly one "shall" is an error.
#
# Modified by Kirill Brazhnikov, 2026-12-25: -h and --help show how to run it,
# and so does a call without arguments; --check asks for the check.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from misc/docs/trace.py; the
# directories of the new source tree and of the scripts; links are left out; the
# Doxyfiles say which files are in which document, and a file of the code that
# is in none or in two is an error.

import argparse
import collections
import glob
import os
import re
import sys
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__)))))

# The directories docs of the packages and of the libraries: their Doxyfiles say
# which files each document reads; the books of the SRQs are there too.
DOCS_DIRS = ("jetos/*/docs", "jetos/*/*/docs", "hypervisor/docs",
             "hypervisor/*/*/docs")
SRQ_FILES = "SRQs/*.xml"
# The code that has to be in a document. The hypervisor has links to files of
# JetOS: they are files of both.
CODE_DIRS = ("jetos/kernel", "jetos/csps", "jetos/bsps", "jetos/libs",
             "jetos/syspart", "hypervisor/core", "hypervisor/include",
             "hypervisor/csps", "hypervisor/bsps")
CODE, HEADER = (".c", ".S"), (".h",)
# The programs and libraries: the directory of their documents, the SRQs that
# their HLRs are traced from (none: their functions have no requirements), and
# the tag that their HLR and LLR identifiers have after HLRQ_ or LLRQ_ ("" for
# any). The first directory that matches applies.
PROGRAMS = (("jetos/libs/libc/", "SRQ_LIBC_", "LIBC_"),
            ("jetos/libs/libm/", "SRQ_LIBM_", "LIBM_"),
            ("jetos/libs/", "", ""),
            ("jetos/syspart/", "", ""),
            ("jetos/", "SRQ_JET_", ""),
            ("hypervisor/", "SRQ_HV_", ""))
# The fields of a function header, in their order (README.md, "Function
# documentation"). The SRD and the SDD of a component, made from the same
# headers, leave out fields by their place (misc/configs/docs/Doxyfile.srd,
# Doxyfile.sdd): a header has @description, @hlr and @llr, and its fields
# are in this order (check_fields(), in every documented C file).
FIELDS = ("funcname", "description", "params", "return", "globals",
          "locals", "hlr", "llr", "design", "calls")
FIELD = re.compile(r" \* @(" + "|".join(FIELDS) + r")\b")
REQUIRED_FIELDS = ("description", "hlr", "llr")
OUT_DIR = "build/docs/trace"

# The lines of a header that are read: a step of @design ("4. "), the
# links of a step to its LLRs, the first line of a requirement, and the
# links of a requirement: to its parents after "Traced From:" (the SRQs of
# an HLR, the HLRs of an LLR), to its children after "Traces To:" (the LLRs
# of an HLR), or in the trace lists @traced_from{...} and @traces_to{...},
# which may go on over several lines. A command may be written with \ or @.
STEP = re.compile(r" \* +([0-9]+)\. ")
STEP_INDENT = re.compile(r" \* +")
LLR_LINK = re.compile(r"[\\@]llrref\{([A-Z0-9_]+)\}")
ITEM = re.compile(r" \* - [\\@]([hl]lr)id\{([HL]LRQ_[A-Z0-9_]+)\}:")
LINK = re.compile(r"[\\@](srq|hlr|llr)ref\{([A-Z0-9_]+)\}")
TRACE_LIST = re.compile(r"[\\@](traced_from|traces_to)\{")
REQ_ID = re.compile(r"(SRQ|HLRQ|LLRQ)_[A-Z0-9_]+")
FROM = "Traced From:"
TO = "Traces To:"
LABELS = re.compile("(" + FROM + "|" + TO + ")")
SRQ_FIELD = "Traces To:"
NONE = " * None."
# The word that a requirement has once: it states one behaviour
# (README.md, "Requirements traceability").
SHALL = re.compile(r"\bshall\b")
# A row of a table: @row{name, type, description} (parameters, variables)
# or @row{name, @d{description}} (the parameters of a macro), in every
# documented C file and header.
ROW = re.compile(r"[\\@]row\{")
# A setting of a Doxyfile: NAME = values or NAME += values.
SETTING = re.compile(r"(@?\w+) *(\+?=)(.*)")


def files_of(directories, endings):
    """The files in some directories (or files themselves) whose names have one
    of the endings, in the order of their paths."""
    paths = []
    for top in directories:
        if os.path.isfile(top):
            paths.append(top)
        for d, _, names in os.walk(top, followlinks=True):
            paths += [os.path.join(d, n) for n in names]
    return sorted(p for p in paths if p.endswith(endings))


def program(path):
    """The entry of PROGRAMS for a file in a directory docs."""
    return [p for p in PROGRAMS if path.startswith(p[0])][0]


class Document:
    """A document that Doxygen makes: its name, its program, and the files that
    its Doxyfile names. An SRD reads only the code, an SDD the headers too."""

    def __init__(self, path):
        self.name = os.path.basename(path).split(".", 1)[1]
        self.program = program(path)
        settings = {"INPUT": [], "EXCLUDE": []}
        with open(path, encoding="utf-8") as f:
            text = f.read().replace("\\\n", " ")
        for line in text.split("\n"):
            m = SETTING.match(line)
            if m is not None and m.group(1) in settings:
                old = settings[m.group(1)] if m.group(2) == "+=" else []
                settings[m.group(1)] = old + m.group(3).split()
        self.requirements = self.name.endswith("_SRD")
        endings = CODE if self.requirements else CODE + HEADER
        self.excluded = files_of(settings["EXCLUDE"], endings)
        self.files = [p for p in files_of(settings["INPUT"], endings)
                      if p not in self.excluded]


def in_docs(pattern):
    """The files with a name in the directories docs, in their order."""
    return sorted(p for d in DOCS_DIRS
                  for p in glob.glob(os.path.join(d, pattern)))


def check_documents(documents):
    """The errors of the Doxyfiles: a file of the code that isn't in one SRD
    and in one SDD (unless the Doxyfile of its directory leaves it out)."""
    errors = []
    for requirements, kind, endings in ((True, "SRD", CODE),
                                        (False, "SDD", CODE + HEADER)):
        some = [d for d in documents if d.requirements == requirements]
        found = collections.Counter(p for d in some for p in d.files)
        excluded = {p for d in some for p in d.excluded}
        for path in files_of(CODE_DIRS, endings):
            if found[path] == 0 and path not in excluded:
                errors.append("%s is in no %s" % (path, kind))
            elif found[path] > 1:
                errors.append("%s is in more than one %s" % (path, kind))
    return errors


def documented(documents, endings):
    """The documented files, each once: a link and its file are the same."""
    return sorted({os.path.relpath(os.path.realpath(p)) for d in documents
                   for p in d.files if p.endswith(endings)})


def shall_error(req, text):
    """The error of the statement text of the requirement req, or "" if
    it has exactly one "shall"."""
    count = len(SHALL.findall(text))
    if count == 1:
        return ""
    return '%s has %d "shall", not one' % (req, count)


class Headers:
    """The requirements and the design steps of the function headers.

    The C files are read line by line, as one stream. A header is a
    block that starts with a line "/**" and ends at the next line with
    "*/"; its @hlr, @llr and @design fields are read, and the header is
    checked at its end.
    """

    def __init__(self, documents):
        # The SRQs that the HLRs of each file may be traced from, and the tag
        # of its identifiers.
        self.srqs_of, self.tag_of = collections.defaultdict(set), {}
        for d in documents:
            _, srqs, tag = d.program
            for p in d.files if d.requirements and srqs != "" else ():
                path = os.path.relpath(os.path.realpath(p))
                self.srqs_of[path].add(srqs)
                self.tag_of[path] = tag
        self.errors = []      # "file:line: message", in the order found
        self.funcs = []       # (file, function, 1 with requirements,
                              # 0 without, 2 outside them: None.)
        self.hlrs = []        # (HLR, file), in the order found
        self.llrs = []        # (LLR, file)
        self.traces = []      # (HLR, SRQ): the HLR traces to the SRQ
        self.steps = []       # each design step: linked to an LLR or not
        self.hlr_block = {}   # the header that defines each HLR
        self.llr_block = {}   # the header that defines each LLR
        self.llrs_of = collections.Counter()  # the LLRs of each HLR
        self.linked = set()   # the LLRs linked to a step
        self.block = 0
        self.in_block = False
        self.file = ""
        self.line_no = 0
        # The current step: its number, its indentation, whether a step
        # that encloses it is linked to an LLR, and its own links.
        self.num = ""
        self.indent = 0
        self.inherited = False
        self.links = 0
        self.start_block()

    def start_block(self):
        self.field = ""       # "H" (@hlr), "L" (@llr), "D" (@design)
        self.func = ""        # the name in @funcname
        self.hl = []          # the HLRs of the header
        self.ll = []          # its LLRs
        self.listed = {}      # the LLRs that each HLR lists (Traces To)
        self.parents_of = {}  # the HLRs of each LLR (Traced From)
        self.none = set()     # the fields that are "None."
        self.stack = []       # the steps before: (indent, linked, number)
        self.step = ""        # the current step, e.g. "4.2.1"
        self.item = ""        # the current requirement
        self.statement = ""   # its text before its trace lists
        self.parents = 0      # the number of its parents
        self.label = ""       # its last label read (FROM or TO)
        self.list = ""        # the label of the open trace list, if any
        self.list_text = ""   # the text of the open trace list so far

    def err(self, message):
        self.errors.append("%s:%d: %s" % (self.file, self.line_no, message))

    def read(self, path):
        self.file = path
        with open(path, encoding="latin-1", newline="") as f:
            lines = f.read().split("\n")
        if lines[-1] == "":
            lines.pop()
        for self.line_no, line in enumerate(lines, 1):
            self.read_line(line)

    def read_line(self, line):
        if line.startswith("/**"):
            self.start_block()
            self.block += 1
            self.in_block = "*/" not in line
            return
        if not self.in_block:
            return
        if "*/" in line:
            self.end_block()
            return
        if line.startswith(" * @funcname"):
            words = re.split(r"[ \t]+", line.strip(" \t"))
            self.func = words[2].replace("`", "") if len(words) > 2 else ""
        if line.startswith(" * @hlr"):
            self.end_item()
            self.field = "H"
        elif line.startswith(" * @llr"):
            self.end_item()
            self.field = "L"
        elif line.startswith(" * @design"):
            self.end_item()
            self.field = "D"
            self.stack = []
            self.step = ""
        elif line.startswith(" * @"):
            self.end_item()
            self.end_step()
            self.field = ""
        elif self.field == "D":
            self.design_line(line)
        elif self.field != "":
            self.requirement_line(line)

    def design_line(self, line):
        if self.step == "" and line == NONE:
            self.none.add("D")
            return
        m = STEP.match(line)
        if m:
            self.end_step()
            self.num = m.group(1)
            self.indent = len(STEP_INDENT.match(line).group(0))
            while self.stack and self.stack[-1][0] >= self.indent:
                self.stack.pop()
            self.inherited = self.stack[-1][1] if self.stack else False
            self.step = ".".join([s[2] for s in self.stack] + [self.num])
            self.links = 0
        for m in LLR_LINK.finditer(line):
            llr = m.group(1)
            if self.step == "":
                self.err(llr + " is linked outside a step of the design")
            elif self.llr_block.get(llr) != self.block:
                self.err("%s: step %s is linked to %s, not an LLR of this "
                         "function" % (self.func, self.step, llr))
            else:
                self.linked.add(llr)
                self.links += 1

    def end_step(self):
        if self.step == "":
            return
        linked = self.inherited or self.links > 0
        if self.ll:
            self.steps.append(linked)
            if not linked:
                self.err("%s: step %s of the design is linked to no LLR"
                         % (self.func, self.step))
        self.stack.append((self.indent, linked, self.num))
        self.step = ""

    def requirement_line(self, line):
        m = ITEM.match(line)
        if m:
            self.end_item()
            self.item = m.group(2)
            self.statement = ""
            if self.item[0] != self.field:
                self.err(self.item + " is in the wrong field")
            if m.group(1) != self.item[:3].lower():
                self.err(self.item + " is written with the wrong command")
            tag = self.tag_of[self.file]
            if not self.item[5:].startswith(tag):
                self.err("%s does not start with %s%s" % (
                    self.item, self.item[:5], tag))
            if self.item.startswith("HLR"):
                self.hlrs.append((self.item, self.file))
            else:
                self.llrs.append((self.item, self.file))
            if self.field == "H":
                self.hl.append(self.item)
                self.hlr_block[self.item] = self.block
            else:
                self.ll.append(self.item)
                self.llr_block[self.item] = self.block
            line = line[m.end():]
        elif self.item == "":
            if line == NONE:
                self.none.add(self.field)
            elif re.search(r"[^ *]", line):
                self.err("text outside a requirement")
            return
        else:
            line = re.sub(r"^ \*", "", line)
        self.trace_text(line)

    def trace_text(self, text):
        """Reads the labels and the links of a line of a requirement: the
        trace lists @traced_from{...} and @traces_to{...}, and the long
        form (Traced From: or Traces To:, then \\srqref{...},
        \\hlrref{...} or \\llrref{...} links)."""
        while text != "":
            if self.list != "":
                end = text.find("}")
                if end < 0:
                    self.list_text += text + " "
                    return
                self.list_text += text[:end]
                self.end_list()
                text = text[end + 1:]
                continue
            m = TRACE_LIST.search(text)
            self.read_labels(text if m is None else text[:m.start()])
            if m is None:
                return
            self.list = FROM if m.group(1) == "traced_from" else TO
            self.list_text = ""
            text = text[m.end():]

    def read_labels(self, text):
        for part in LABELS.split(text):
            if part in (FROM, TO):
                self.label = part
                if part == TO and self.field == "L":
                    self.err(self.item + " has Traces To, which an LLR "
                             "has not")
            elif self.label != "":
                self.read_links(part)
            else:
                self.statement += part + " "

    def end_list(self):
        """Reads the identifiers of the trace list that has just ended."""
        self.label = self.list
        self.list = ""
        if self.label == TO and self.field == "L":
            self.err(self.item + " has Traces To, which an LLR has not")
        refs = [r.strip() for r in self.list_text.split(",")]
        if refs == [""]:
            self.err(self.item + " has an empty trace list")
            return
        for ref in refs:
            if REQ_ID.fullmatch(ref) is None:
                self.err('%s: "%s" in a trace list is not a requirement '
                         "identifier" % (self.item, ref))
            else:
                self.link(ref[:3].lower(), ref)

    def read_links(self, text):
        for m in LINK.finditer(text):
            self.link(m.group(1), m.group(2))

    def link(self, kind, ref):
        """Reads a link of the current requirement, written with the
        command of kind (srq, hlr or llr), after the label self.label."""
        if kind != ref[:3].lower():
            self.err(ref + " is written with the wrong command")
        if self.label == TO:
            if self.field == "L":
                pass
            elif not ref.startswith("LLRQ_"):
                self.err("%s lists %s in Traces To, which is not an LLR"
                         % (self.item, ref))
            else:
                self.listed.setdefault(self.item, []).append(ref)
            return
        self.parents += 1
        if self.field == "H":
            # An HLR is traced from an SRQ of its program (PROGRAMS):
            # SRQ_JET_* from the kernel, SRQ_HV_* from the hypervisor, either
            # from the files that they share, SRQ_LIBC_* from the C library
            # and SRQ_LIBM_* from the mathematical library.
            if not ref.startswith(tuple(self.srqs_of[self.file])):
                self.err("%s is traced from %s, not an SRQ of this program"
                         % (self.item, ref))
            self.traces.append((self.item, ref))
        elif self.hlr_block.get(ref) != self.block:
            self.err("%s is traced from %s, not an HLR of this function"
                     % (self.item, ref))
        else:
            self.llrs_of[ref] += 1
            self.parents_of.setdefault(self.item, []).append(ref)

    def end_item(self):
        if self.list != "":
            self.err(self.item + ": a trace list is not closed")
            self.list = ""
        if self.item != "" and self.parents == 0:
            self.err(self.item + " is traced from nothing")
        if self.item != "":
            error = shall_error(self.item, self.statement)
            if error != "":
                self.err(error)
        self.item = ""
        self.parents = 0
        self.label = ""

    def end_block(self):
        self.end_item()
        self.end_step()
        for hlr in self.hl:
            if hlr not in self.llrs_of:
                self.err(hlr + " has no LLR")
        for llr in self.ll:
            if llr not in self.linked:
                self.err(llr + " is linked to no step of the design")
        # The Traces To of each HLR lists the LLRs traced from it.
        for hlr in self.hl:
            listed = self.listed.get(hlr, [])
            traced = [llr for llr in self.ll
                      if hlr in self.parents_of.get(llr, [])]
            for llr in listed:
                if llr not in traced:
                    self.err("%s lists %s in Traces To, which is not traced "
                             "from it" % (hlr, llr))
            for llr in traced:
                if llr not in listed:
                    self.err("%s is traced from %s, whose Traces To does not "
                             "list it" % (llr, hlr))
        if self.func != "" and self.none:
            # A function that is not compiled: None., alone, in all three.
            if len(self.none) < 3 or self.hl or self.ll or self.stack:
                self.err(self.func + ": None. is not alone in each of "
                         "@hlr, @llr and @design")
            self.funcs.append((self.file, self.func, 2))
        elif self.func != "":
            self.funcs.append((self.file, self.func, 1 if self.hl else 0))
        self.start_block()
        self.in_block = False


def row_args(text):
    """The arguments of a command's argument list text, split at its commas
    that are not escaped (\\,) and not inside the braces of a command
    (@d{...}, @p{...}); None if the list doesn't end in text."""
    args, cur, depth, i = [], "", 0, 0
    while i < len(text):
        c = text[i]
        if c == "\\" and i + 1 < len(text):
            cur += text[i:i + 2]
            i += 2
            continue
        if c == "{":
            depth += 1
        elif c == "}":
            if depth == 0:
                return args + [cur]
            depth -= 1
        elif c == "," and depth == 0:
            args.append(cur)
            cur = ""
            i += 1
            continue
        cur += c
        i += 1
    return None


def check_rows(documents):
    """The errors of the table rows: in a table of @params_macro, a row is
    @row{name, @d{description}}; in a table of @table, a row has a name, a
    type with balanced parentheses (a comma of a type is written \\,) and
    a description."""
    errors = []
    for path in documented(documents, CODE + HEADER):
        with open(path, encoding="latin-1", newline="") as f:
            lines = f.read().split("\n")
        kind = ""
        for n, line in enumerate(lines):
            if re.search(r"[\\@]params_macro\b", line):
                kind = "macro"
            elif re.search(r"[\\@]table\b", line):
                kind = "table"
            elif re.search(r"[\\@]endtable\b", line):
                kind = ""
            m = ROW.search(line)
            if m is None or not line.lstrip().startswith("*"):
                continue
            text = line[m.end():]
            k = n
            args = row_args(text)
            while args is None and k + 1 < len(lines) and k < n + 20:
                k += 1
                text += " " + lines[k].lstrip(" \t*")
                args = row_args(text)
            where = "%s:%d: " % (path, n + 1)
            macro_row = len(args or []) == 2 and \
                args[1].strip().startswith("@d{")
            if args is None:
                errors.append(where + "a @row that is not closed")
            elif kind == "":
                errors.append(where + "a @row outside @table or "
                              "@params_macro")
            elif kind == "macro":
                if not macro_row:
                    errors.append(where + "a row of @params_macro is not "
                                  "@row{name, @d{description}}")
            elif macro_row or len(args) < 3:
                errors.append(where + "a row of @table is not "
                              "@row{name, type, description}")
            elif args[1].count("(") != args[1].count(")"):
                errors.append(where + "the type of a @row has unbalanced "
                              "parentheses (write a comma of a type as \\,)")
    return errors


def check_fields(documents):
    """The errors of the fields of the function headers in the documented C
    files and assembly files (.S): a header has @description,
    @hlr and @llr, and its fields are in their order (FIELDS), on which the
    SRD and the SDD rely."""
    errors = []
    for path in documented(documents, CODE):
        with open(path, encoding="latin-1", newline="") as f:
            lines = f.read().split("\n")
        fields = None
        func = ""
        for n, line in enumerate(lines, 1):
            if line.startswith("/**"):
                fields = [] if "*/" not in line else None
                func = ""
                continue
            if fields is None:
                continue
            if "*/" in line:
                where = "%s:%d: %s: " % (path, n, func)
                for field in REQUIRED_FIELDS:
                    if func != "" and field not in fields:
                        errors.append(where + "the header has no @" + field)
                for before, field in zip(fields, fields[1:]):
                    if func != "" and \
                            FIELDS.index(field) <= FIELDS.index(before):
                        errors.append(where + "@%s after @%s: the fields "
                                      "are not in their order"
                                      % (field, before))
                        break
                fields = None
                continue
            m = FIELD.match(line)
            if m:
                fields.append(m.group(1))
                if m.group(1) == "funcname":
                    words = line.split()
                    func = words[2] if len(words) > 2 else "?"
    return errors


def read_headers(documents):
    """Reads the C files and the assembly files (.S) whose functions have
    requirements, in the order of their paths."""
    headers = Headers(documents)
    for path in sorted(headers.srqs_of):
        headers.read(path)
    return headers


def local(tag):
    """The name of an XML element without its namespace."""
    return tag.rsplit("}", 1)[-1]


def read_srqs():
    """Reads the SRQs: their identifiers, their Traces To fields (one
    identifier per field), the pairs (SRQ, HLR) that the fields list, the
    SRQs whose Traces To is "Not applicable" and the errors of their
    statements (the text of an SRQ without its title and its fields)."""
    srqs, fields, lists, na, errors = [], [], [], set(), []
    xml_id = "{http://www.w3.org/XML/1998/namespace}id"
    for path in in_docs(SRQ_FILES):
        for e in ET.parse(path).getroot().iter():
            srq = e.get(xml_id, "")
            if not srq.startswith("SRQ_"):
                continue
            srqs.append(srq)
            statement = ""
            for fp in e:
                if local(fp.tag) != "formalpara":
                    if local(fp.tag) != "title":
                        statement += "".join(fp.itertext()) + " "
                    continue
                title = [c for c in fp if local(c.tag) == "title"]
                if not title or \
                        "".join(title[0].itertext()).strip() != SRQ_FIELD:
                    continue
                fields.append(srq)
                para = [c for c in fp if local(c.tag) == "para"]
                text = "".join(para[0].itertext()) if para else ""
                if text.startswith("Not applicable"):
                    na.add(srq)
                lists += [(srq, h)
                          for h in re.findall(r"HLRQ_[A-Z0-9_]+", text)]
            error = shall_error(srq, statement)
            if error != "":
                errors.append("%s: %s" % (path, error))
    return srqs, fields, lists, na, errors


def duplicates(ids):
    """The identifiers that occur more than once, sorted."""
    return sorted(i for i, n in collections.Counter(ids).items() if n > 1)


def minus(a, b):
    """The elements of the sorted list a that b doesn't have, each as
    often as a has it more than b."""
    left = collections.Counter(b)
    out = []
    for x in a:
        if left[x] > 0:
            left[x] -= 1
        else:
            out.append(x)
    return out


def check(headers, srqs, fields, lists, na):
    """The errors of the trace: those found in the headers (an LLR or a
    step that links to a requirement of another function, a requirement
    that is traced from nothing or doesn't have exactly one "shall", an
    HLR without LLR, an LLR without step, an HLR and its LLRs that
    disagree, a misplaced None., ...), then the
    identifiers defined twice, the SRQs without one Traces To field, the
    SRQs that HLRs are traced from but that don't exist, the HLRs and the
    Traces To fields of the SRQs that disagree, and the SRQs that are "Not
    applicable" but that HLRs are traced from."""
    srq_ids = sorted(srqs)
    req_ids = sorted([i for i, _ in headers.hlrs + headers.llrs])
    errors = list(headers.errors)
    errors += [i + " is defined twice" for i in duplicates(srq_ids)]
    errors += [i + " is defined twice" for i in duplicates(req_ids)]
    errors += [i + " has two Traces To fields" for i in duplicates(fields)]
    errors += [i + " has no Traces To field"
               for i in minus(srq_ids, sorted(fields))]
    traced = sorted(set("%s %s" % (s, h) for h, s in headers.traces))
    listed = sorted(set("%s %s" % (s, h) for s, h in lists))
    traced_srqs = sorted(set(p.split(" ")[0] for p in traced))
    errors += [s + " does not exist, but HLRs are traced from it"
               for s in minus(traced_srqs, srq_ids)]
    for p in minus(traced, listed):
        s, h = p.split(" ")
        errors.append("%s is traced from %s, whose Traces To does not list "
                      "it" % (h, s))
    for p in minus(listed, traced):
        s, h = p.split(" ")
        errors.append("%s lists %s in Traces To, which is not traced from "
                      "it" % (s, h))
    errors += [s + ' is "Not applicable", but HLRs are traced from it'
               for s in traced_srqs if s in na]
    covered = sorted(set([p.split(" ")[0] for p in listed]) | na)
    without = minus(srq_ids, covered)
    return errors, without


def write_hlrdocs(headers, documents, book, path):
    """Writes the list of the HLRs of the program of a book, each with the SRD
    that has it (a file that two programs share is in an SRD of each)."""
    own = {os.path.relpath(os.path.realpath(p)): d.name for d in documents
           if d.requirements and d.program == program(book) for p in d.files}
    lines = ["<hlrs>"]
    for hlr, f in headers.hlrs:
        if f in own:
            lines.append('<h id="%s" d="%s"/>' % (hlr, own[f]))
    lines.append("</hlrs>")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")


HELP = """\
Usage: python3 misc/scripts/check_source/trace.py --check [--no-strict]
               [--out DIR]
       python3 misc/scripts/check_source/trace.py --hlrdocs FILE BOOK
       python3 misc/scripts/check_source/trace.py -h | --help

Checks the traceability SRQ - HLR - LLR of the requirements in the books (in the
directories docs) and in the headers of the functions, see "Requirements
traceability" in README.md, and that the Doxyfiles name every file of the code.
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
"""


def main():
    if {"-h", "--help"}.intersection(sys.argv):
        print(HELP, end="")
        return 0
    if len(sys.argv) < 2:
        print(HELP, end="", file=sys.stderr)
        return 2
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--no-strict", action="store_true")
    parser.add_argument("--out", metavar="DIR")
    parser.add_argument("--hlrdocs", metavar=("FILE", "BOOK"), nargs=2)
    args = parser.parse_args()
    out = args.out if args.out else OUT_DIR
    out_dir = os.path.abspath(out) if args.out else os.path.join(ROOT, out)
    hlrdocs = [os.path.abspath(p) for p in args.hlrdocs or ()]
    os.chdir(ROOT)

    documents = [Document(p) for p in in_docs("Doxyfile.*")]
    headers = read_headers(documents)
    if hlrdocs:
        write_hlrdocs(headers, documents, os.path.relpath(hlrdocs[1]),
                      hlrdocs[0])
        return 0
    srqs, fields, lists, na, statements = read_srqs()
    errors, without = check(headers, srqs, fields, lists, na)
    errors += statements
    errors += check_rows(documents)
    errors += check_fields(documents)
    errors += check_documents(documents)
    uncovered = ["%s: %s" % (f, n) for f, n, c in headers.funcs if c == 0]
    outside = ["%s: %s" % (f, n) for f, n, c in headers.funcs if c == 2]
    funcs = sum(1 for _, _, c in headers.funcs if c in (0, 1))
    covered = sum(1 for _, _, c in headers.funcs if c == 1)
    summary = [
        "SRQs: %d, without HLRs: %d" % (len(srqs), len(without)),
        "HLRs: %d, LLRs: %d" % (len(headers.hlrs), len(headers.llrs)),
        "Functions with requirements: %d of %d" % (covered, funcs),
        "Functions outside the requirements (not compiled): %d"
        % len(outside),
        "Design steps: %d, linked to LLRs: %d"
        % (len(headers.steps), sum(headers.steps)),
    ]
    summary.append("Errors: %d" % len(errors))
    os.makedirs(out_dir, exist_ok=True)
    with open(os.path.join(out_dir, "trace.txt"), "w") as f:
        f.write("\n".join(summary + errors
                          + ["== Functions without requirements"] + uncovered
                          + ["== Functions outside the requirements (None.)"]
                          + outside + ["== SRQs without HLRs"] + without)
                + "\n")
    print("==== Traceability (%s)" % os.path.join(out, "trace.txt"))
    print("\n".join(summary + errors))
    if errors:
        return 1
    if not args.no_strict and (uncovered or without):
        print("TRACE_STRICT: functions or SRQs are not covered")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
