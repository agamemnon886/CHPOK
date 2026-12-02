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
# of the C files in TRACE_DIRS, and the Traces To fields of the system
# requirements (SRQs) in docs/SRQs; it writes build/docs/trace/trace.txt
# (the counts, the errors, the functions without requirements, the
# functions outside the requirements and the SRQs without HLRs) and fails
# if it finds an error (see check()), or with the default strict check
# if a function has no requirements or an SRQ no HLRs. With --hlrdocs it
# only writes the list of the HLRs, each with the document that has it,
# which misc/docs/srqs.xsl uses for the links of the SRQ books.
#
# Usage (from any directory):
#   python3 misc/docs/trace.py [--no-strict] [--out DIR]
#   python3 misc/docs/trace.py --hlrdocs FILE

import argparse
import collections
import glob
import os
import re
import sys
import xml.etree.ElementTree as ET

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))

# The directories of the C files whose functions have requirements.
TRACE_DIRS = ("kernel", "common", "hypervisor")
# The document that has the functions of a C file: the first prefix of
# its path that matches.
DOCUMENTS = (("kernel/bsps/", "boards"), ("kernel/", "kernel"),
             ("common/", "shared"), ("hypervisor/", "hypervisor"))
SRQ_FILES = "docs/SRQs/*/*.xml"
OUT_DIR = "build/docs/trace"

# The lines of a header that are read: a step of @design ("4. "), the
# links of a step to its LLRs, the first line of a requirement, and the
# links of a requirement: to its parents after "Traced From:" (the SRQs of
# an HLR, the HLRs of an LLR), to its children after "Traces To:" (the LLRs
# of an HLR).
STEP = re.compile(r" \* +([0-9]+)\. ")
STEP_INDENT = re.compile(r" \* +")
LLR_LINK = re.compile(r"\\llrref\{([A-Z0-9_]+)\}")
ITEM = re.compile(r" \* - \\([hl]lr)id\{([HL]LRQ_[A-Z0-9_]+)\}:")
LINK = re.compile(r"\\(srq|hlr|llr)ref\{([A-Z0-9_]+)\}")
FROM = "Traced From:"
TO = "Traces To:"
LABELS = re.compile("(" + FROM + "|" + TO + ")")
SRQ_FIELD = "Traces To:"
NONE = " * None."


class Headers:
    """The requirements and the design steps of the function headers.

    The C files are read line by line, as one stream. A header is a
    block that starts with a line "/**" and ends at the next line with
    "*/"; its @hlr, @llr and @design fields are read, and the header is
    checked at its end.
    """

    def __init__(self):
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
        self.parents = 0      # the number of its parents
        self.label = ""       # its last label read (FROM or TO)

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
            if self.item[0] != self.field:
                self.err(self.item + " is in the wrong field")
            if m.group(1) != self.item[:3].lower():
                self.err(self.item + " is written with the wrong command")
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
        for part in LABELS.split(line):
            if part in (FROM, TO):
                self.label = part
                if part == TO and self.field == "L":
                    self.err(self.item + " has Traces To, which an LLR "
                             "has not")
            elif self.label != "":
                self.read_links(part)

    def read_links(self, text):
        for m in LINK.finditer(text):
            kind, ref = m.group(1), m.group(2)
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
                continue
            self.parents += 1
            if self.field == "H":
                # An HLR is traced from an SRQ of its program: SRQ_JET_*
                # from kernel/, SRQ_HV_* from hypervisor/, either from
                # common/.
                if self.file.startswith("kernel/"):
                    program = "SRQ_JET_"
                elif self.file.startswith("hypervisor/"):
                    program = "SRQ_HV_"
                else:
                    program = "SRQ_"
                if not ref.startswith(program):
                    self.err("%s is traced from %s, not an SRQ of this "
                             "program" % (self.item, ref))
                self.traces.append((self.item, ref))
            elif self.hlr_block.get(ref) != self.block:
                self.err("%s is traced from %s, not an HLR of this function"
                         % (self.item, ref))
            else:
                self.llrs_of[ref] += 1
                self.parents_of.setdefault(self.item, []).append(ref)

    def end_item(self):
        if self.item != "" and self.parents == 0:
            self.err(self.item + " is traced from nothing")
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


def read_headers():
    """Reads the C files of TRACE_DIRS, in the order of their paths."""
    paths = []
    for top in TRACE_DIRS:
        for d, _, names in os.walk(top):
            paths += [os.path.join(d, n) for n in names if n.endswith(".c")]
    headers = Headers()
    for path in sorted(paths):
        headers.read(path)
    return headers


def local(tag):
    """The name of an XML element without its namespace."""
    return tag.rsplit("}", 1)[-1]


def read_srqs():
    """Reads the SRQs: their identifiers, their Traces To fields (one
    identifier per field), the pairs (SRQ, HLR) that the fields list and
    the SRQs whose Traces To is "Not applicable"."""
    srqs, fields, lists, na = [], [], [], set()
    xml_id = "{http://www.w3.org/XML/1998/namespace}id"
    for path in sorted(glob.glob(SRQ_FILES)):
        for e in ET.parse(path).getroot().iter():
            srq = e.get(xml_id, "")
            if not srq.startswith("SRQ_"):
                continue
            srqs.append(srq)
            for fp in e:
                if local(fp.tag) != "formalpara":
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
    return srqs, fields, lists, na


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
    that is traced from nothing, an HLR without LLR, an LLR without step,
    an HLR and its LLRs that disagree, a misplaced None., ...), then the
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


def write_hlrdocs(headers, path):
    lines = ["<hlrs>"]
    for hlr, f in headers.hlrs:
        doc = [d for prefix, d in DOCUMENTS if f.startswith(prefix)][0]
        lines.append('<h id="%s" d="%s"/>' % (hlr, doc))
    lines.append("</hlrs>")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")


def main():
    parser = argparse.ArgumentParser(
        description="Check the traceability SRQ - HLR - LLR.")
    parser.add_argument("--no-strict", action="store_true",
                        help="functions without requirements and SRQs "
                        "without HLRs are not errors")
    parser.add_argument("--out", metavar="DIR",
                        help="the directory of trace.txt (default: "
                        + OUT_DIR + ")")
    parser.add_argument("--hlrdocs", metavar="FILE",
                        help="only write the list of the HLRs and their "
                        "documents to FILE")
    args = parser.parse_args()
    out = args.out if args.out else OUT_DIR
    out_dir = os.path.abspath(out) if args.out else os.path.join(ROOT, out)
    hlrdocs = os.path.abspath(args.hlrdocs) if args.hlrdocs else None
    os.chdir(ROOT)

    headers = read_headers()
    if hlrdocs:
        write_hlrdocs(headers, hlrdocs)
        return 0
    srqs, fields, lists, na = read_srqs()
    errors, without = check(headers, srqs, fields, lists, na)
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
        "Errors: %d" % len(errors),
    ]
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
