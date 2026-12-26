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
# Reports the coverage of the tests: which statements, branches and conditions
# (MC/DC) of the kernel and of libpok they have run. A system that is built with
# COVERAGE=1 prints its counters on the console after the last test
# (jetos/kernel/coverage/coverage.c, which describes the lines). This script
# reads them from the text of the console; the tools of LLVM add them up and
# compare them with the sources. It doesn't matter where the system has run: on
# a board, in QEMU or in a VM.
#
# The kernel and libpok (jetos/libs) are two reports: both have functions with
# the same name (memcpy(), printf(), ...), whose counters mustn't be added. The
# report of libpok is about the whole library, also about the files that the
# linker leaves out of the tests because none of them uses them.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the images and libpok.a are in
# build/<board>-coverage; moved from tests/coverage/report.py; the report of
# libpok is called libs, and the names of the files have more room in the
# summary; libpok.a is four libraries now; the messages have the new name of the
# script; the scripts are in directories by their purpose, and leave no compiled
# scripts (__pycache__) there.

import glob
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import zlib

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

HELP = '''\
Usage: python3 misc/scripts/coverage/coverage_report.py BOARD LOG...
       python3 misc/scripts/coverage/coverage_report.py -h | --help

Reports the coverage of the tests (statements, branches, MC/DC). Each LOG is a
text file with the output of the console of a system that is built with
COVERAGE=1. BOARD is the name of its BSP. The report is about all logs together.
It is written into build/coverage/BOARD, in place of the last one:

  summary.txt                   the coverage of each directory and file
  kernel/index.html             the sources of the kernel with their coverage
  libs/index.html               the same for libpok
  kernel.lcov, libs.lcov        the same for other tools, in the format of lcov

How to measure the coverage in QEMU, from the top-level directory:

    make coverage                   # x86_64
    make BSP=arm64-qemu coverage    # arm64

How to measure it on a board:

    make BSP=BOARD COVERAGE=1 tests
    (run build/BOARD-coverage/tests/TEST/pok.elf and save the output of its
    console)
    make BSP=BOARD coverage-report LOGS="LOG..."
'''

from check_image import elfcheck
from toolchain.toolchain import MAPPED_ROOT, ROOT

# The two reports.
KERNEL, LIBRARY = 'kernel', 'libs'
# The libraries of the second one.
LIBRARIES = 'libarinc653.a', 'libcore.a', 'libc.a', 'libm.a'
# What is counted, as llvm-cov names it, and its title.
COUNTED = (('functions', 'functions'), ('lines', 'lines'),
           ('regions', 'regions'), ('branches', 'branches'),
           ('mcdc', 'MC/DC'))
ROW = '%-34s' + '%9s' * len(COUNTED) + '\n'
# The types of the symbols of an ELF file for a source file and for a function
# that is static.
STT_FILE, STB_LOCAL = 4, 0

# A line with counters in the text of the console. Other text may be before it,
# such as the time that a terminal program writes.
LINE = re.compile(r'@cov (.*)')
# The sections of the counters, of the bits of the decisions, of the records of
# the functions and of their names.
COUNTERS, BITS, RECORDS, NAMES = (elfcheck.COVERAGE_LOADED +
                                  elfcheck.COVERAGE_NOT_LOADED[:2])
# The raw format of LLVM's profiles (InstrProfData.inc of LLVM 23, version 11):
# 19 numbers of 64 bits in the header; the size of the record of a function, of
# a counter and of the units that the parts are filled up to.
RAW_HEADER = struct.Struct('<19Q')
RAW_MAGIC = 0xff6c70726f667281
RAW_VERSION = 11
RECORD_SIZE, COUNTER_SIZE, UNIT_SIZE = 72, 8, 8
LAST_VALUE_KIND = 2


class LogError(Exception):
    """A log that isn't complete, or that isn't of the images that are built."""


class Program:
    """The kernel or a partition in a log: the checksum of its code, and its
    counters (c) and the bytes with the bits of its decisions (b)."""

    def __init__(self, words):
        code, counters, bits, self.name = words.split(' ', 3)
        self.code = int(code, 16)
        self.values = {'c': [0] * int(counters, 16), 'b': [0] * int(bits, 16)}

    def add(self, kind, words):
        """Takes the values of a line: +i is the index of the next one."""
        index = None
        for word in words.split():
            if word.startswith('+'):
                index = int(word[1:], 16)
            else:
                self.values[kind][index] = int(word, 16)
                index += 1

    def end(self, checksum):
        """Compares the checksum of the values with the one of the log."""
        self.counters = struct.pack('<%dQ' % len(self.values['c']),
                                    *self.values['c'])
        self.bits = bytes(self.values['b'])
        if zlib.crc32(self.counters + self.bits) != int(checksum, 16):
            raise ValueError


def read_log(path):
    """The systems whose counters are in a log, one for each run: the list of
    its programs, first the kernel."""
    systems, programs, program = [], [], None
    with open(path, encoding='utf-8', errors='replace') as f:
        for number, line in enumerate(f, 1):
            found = LINE.search(line)
            if not found:
                continue
            kind, _, words = found.group(1).strip().partition(' ')
            try:
                if kind == 'p' and program is None:
                    program = Program(words)
                elif kind in ('c', 'b'):
                    program.add(kind, words)
                elif kind == 'e':
                    program.end(words)
                    programs.append(program)
                    program = None
                elif kind == 'end' and program is None and programs:
                    systems.append(programs)
                    programs = []
                else:
                    raise ValueError
            except (ValueError, IndexError, TypeError, AttributeError,
                    struct.error):
                raise LogError('%s, line %d: the counters%s are damaged' % (
                    path, number, ' of ' + program.name if program else ''))
    if not systems or programs or program:
        raise LogError('%s: the counters are missing, or the end of them'
                       % path)
    return systems


def build_of(board):
    """Where make COVERAGE=1 builds for a board."""
    return os.path.join(ROOT, 'build', board + '-coverage')


def images(board):
    """The images with counters that are built for a board, by their project
    (tests/mutex, ...) and by the checksum of their code and constants, which
    end at the counters: (path, ELF file)."""
    found, build = {}, build_of(board)
    for path in (glob.glob(os.path.join(build, '**', 'pok.elf'),
                           recursive=True) +
                 glob.glob(os.path.join(build, '**', 'part.elf'),
                           recursive=True)):
        with open(path, 'rb') as f:
            elf = elfcheck.Elf(f.read())
        sections = {s.name: s for s in elf.sections}
        if COUNTERS in sections:
            text = sections['.text']
            # The code of the kernel begins at this symbol.
            begin = {s.name: s.value for s in elf.symbols}.get('__pok_begin',
                                                               text.address)
            code = elf.data[text.offset - (text.address - begin):
                            sections[COUNTERS].offset]
            project = os.path.dirname(os.path.relpath(path, build))
            if os.path.basename(path) == 'part.elf':
                project = os.path.dirname(project)
            found.setdefault(project, {})[zlib.crc32(code)] = path, elf
    return found


def filled_up(data):
    """The data and the zeros after it up to a multiple of UNIT_SIZE."""
    return data + bytes(-len(data) % UNIT_SIZE)


def write_profile(path, elf, program):
    """Writes the counters of a program in the raw format of LLVM's profiles: a
    header, the records of the functions from the ELF file, the counters, the
    bits of the decisions, and the names of the functions from the ELF file."""
    sections = {s.name: s for s in elf.sections}
    records, names = (elf.contents(sections[n]) for n in (RECORDS, NAMES))
    start = sections[RECORDS].address
    header = RAW_HEADER.pack(
        RAW_MAGIC, RAW_VERSION,
        0,                                  # no identifiers of the image
        len(records) // RECORD_SIZE,
        0,                                  # padding before the counters
        len(program.counters) // COUNTER_SIZE,
        0,                                  # padding after them
        len(program.bits),
        len(filled_up(program.bits)) - len(program.bits),
        0, 0, 0,                            # no counters of a GPU
        len(names),
        sections[COUNTERS].address - start,
        sections[BITS].address - start,
        sections[NAMES].address,
        0, 0,                               # no virtual tables of C++
        LAST_VALUE_KIND)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(header + records + program.counters +
                filled_up(program.bits) + filled_up(names))


def read_logs(logs, board, directory):
    """Writes a profile for each program in the logs. Returns the images of the
    kernel, and a line for each run with the project that it is of."""
    built, kernels, lines = images(board), set(), []
    for log in logs:
        for programs in read_log(log):
            # The project that has the code of the kernel and of the partitions.
            project = next((p for p in sorted(built) if all(
                q.code in built[p] for q in programs)), None)
            if project is None:
                raise LogError('%s: no test or example that is built for %s '
                               'has this code: build it with COVERAGE=1, and '
                               'run this build' % (log, board))
            for number, program in enumerate(programs):
                path, elf = built[project][program.code]
                is_kernel = os.path.basename(path) == 'pok.elf'
                if is_kernel:
                    kernels.add(path)
                write_profile(os.path.join(
                    directory, 'raw', KERNEL if is_kernel else LIBRARY,
                    '%d-%d.profraw' % (len(lines), number)), elf, program)
            lines.append('  %s: %s\n' % (log, project))
    return sorted(kernels), ''.join(lines)


def run(command, text=''):
    """The output of a tool. A warning (counters that don't belong to the code)
    is an error."""
    done = subprocess.run(command, input=text.encode(),
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if done.returncode != 0 or done.stderr:
        sys.exit('coverage_report.py: %s: %s'
                 % (command[0], done.stderr.decode()))
    return done.stdout.decode()


def check_names(path):
    """Stops if two functions of a file have the same name for the counters,
    which would then be added. The name of a static function has only the last
    part of the name of its file (time.c:find), and two files can have the same.
    The same function of a header that both include is no error."""
    with open(path, 'rb') as f:
        elf = elfcheck.Elf(f.read())
    file, functions = '', []
    for symbol in elf.symbols:
        if symbol.type == STT_FILE:
            file = symbol.name
        elif (symbol.type == elfcheck.STT_FUNC
              and symbol.binding == STB_LOCAL):
            functions.append((file + ':' + symbol.name, symbol.value))
    lines = run([elfcheck.SYMBOLIZER, '--obj=' + path, '--functions=none',
                 '--no-inlines'],
                ''.join('0x%x\n' % at for _, at in functions)).split()
    if len(lines) != len(functions):
        sys.exit('coverage_report.py: %s: a function without a place' % path)
    places = {}
    for (name, _), line in zip(functions, lines):
        line = os.path.normpath(line)
        if places.setdefault(name, line) != line:
            sys.exit('coverage_report.py: %s: the counters of two functions '
                     'have the same name, %s (%s and %s): rename one of them'
                     % (path, name, places[name], line))


def percent(part):
    """The part that was run, in percent, or - if there is nothing to run."""
    if part['count'] == 0:
        return '-'
    # Never 100 % for less than all.
    tenths = 1000 * part['covered'] // part['count']
    return '%d.%d %%' % (tenths // 10, tenths % 10)


def total(files):
    """The sums of what is counted over some files."""
    return {kind: {k: sum(f['summary'][kind][k] for f in files)
                   for k in ('count', 'covered')} for kind, _ in COUNTED}


def rows(files):
    """The rows of the summary: each directory with its files."""
    by_directory = {}
    for f in files:
        if f['summary']['lines']['count'] == 0:
            # A header with macros only.
            continue
        name = f['filename'][len(MAPPED_ROOT) + 1:]
        by_directory.setdefault(os.path.dirname(name), []).append((name, f))
    text = ''
    for directory in sorted(by_directory):
        inside = sorted(by_directory[directory], key=lambda x: x[0])
        sums = total([f for _, f in inside])
        text += '\n' + ROW % ((directory + '/',) + tuple(
            percent(sums[kind]) for kind, _ in COUNTED))
        for name, f in inside:
            text += ROW % (('  ' + os.path.basename(name),) + tuple(
                percent(f['summary'][kind]) for kind, _ in COUNTED))
    return text


def files_of(program, kernels, board, directory):
    """The files with the code of a program: the images of the kernel, or one
    file with all of the library."""
    if program == KERNEL:
        return kernels
    path = os.path.join(directory, LIBRARY + '.o')
    run(['ld.lld', '-r', '--whole-archive', '-o', path] +
        [os.path.join(build_of(board), 'lib', name) for name in LIBRARIES])
    return [path]


def report(program, kernels, board, directory):
    """Writes the report of a program. Returns the sums over its files and its
    part of the summary."""
    files = files_of(program, kernels, board, directory)
    for path in files:
        check_names(path)
    profile = os.path.join(directory, program + '.profdata')
    run(['llvm-profdata', 'merge', '-o', profile] + sorted(glob.glob(
        os.path.join(directory, 'raw', program, '*.profraw'))))
    source = ['-instr-profile=' + profile, files[0]]
    for path in files[1:]:
        source += ['-object', path]
    run(['llvm-cov', 'show', '--format=html', '--show-mcdc',
         '--show-mcdc-summary', '--show-branches=count', '--show-expansions',
         '--output-dir=' + os.path.join(directory, program),
         '--path-equivalence=%s,%s' % (MAPPED_ROOT, ROOT)] + source)
    with open(os.path.join(directory, program + '.lcov'), 'w') as f:
        f.write(run(['llvm-cov', 'export', '--format=lcov'] + source))
    data = json.loads(run(['llvm-cov', 'export', '--summary-only'] + source))
    sources = data['data'][0]['files']
    return total(sources), ROW % ((program,) + tuple(
        title for _, title in COUNTED)) + rows(sources)


def main(arguments):
    """Writes the reports of a board, as HELP says."""
    if {'-h', '--help'}.intersection(arguments):
        print(HELP, end='')
        return 0
    if len(arguments) < 2:
        print(HELP, end='', file=sys.stderr)
        return 2
    board, logs = arguments[0], arguments[1:]
    if not os.path.isdir(os.path.join(ROOT, 'jetos', 'bsps', board)):
        sys.exit('coverage_report.py: %s is not a board: no jetos/bsps/%s'
                 % (board, board))
    directory = os.path.join(ROOT, 'build', 'coverage', board)
    shutil.rmtree(directory, ignore_errors=True)
    try:
        kernels, lines = read_logs(logs, board, directory)
    except (LogError, OSError) as error:
        sys.exit('coverage_report.py: %s' % error)
    head, body = ROW % ((board,) + tuple(t for _, t in COUNTED)), ''
    for program in (KERNEL, LIBRARY):
        sums, text = report(program, kernels, board, directory)
        head += ROW % ((program,) + tuple(
            percent(sums[kind]) for kind, _ in COUNTED))
        body += '\n\n' + text
    head += '\nThe logs, and what they are of:\n' + lines
    with open(os.path.join(directory, 'summary.txt'), 'w') as f:
        f.write(head + body)
    print(head + '\nReports in build/coverage/%s: summary.txt, '
          'kernel/index.html,\nlibpok/index.html' % board)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
