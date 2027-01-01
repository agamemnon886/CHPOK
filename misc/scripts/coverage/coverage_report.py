# Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
# (MC/DC) of the kernel and of the libraries they have run. A system that is
# built with COVERAGE=1 prints its counters on the console after the last test.
# It doesn't matter where it has run: on a board, in QEMU or in a VM. The steps:
#
#   1. console_log.py reads the counters from the text of the console
#   2. llvm_profile.py finds the images that they are of, and writes a profile
#      for each program: its counters in the format of LLVM
#   3. the tools of LLVM add up the profiles (llvm-profdata) and compare them
#      with the sources (llvm-cov)
#   4. this file writes the summary
#
# The kernel and the libraries (jetos/libs) are two reports: both have functions
# with the same name (strlen(), printf(), ...), whose counters mustn't be added.
# The report of the libraries is about all of their code, also about the files
# that the linker leaves out of the tests because none of them uses them.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the images and libpok.a are in
# build/<board>-coverage; moved from tests/coverage/report.py; the report of
# libpok is called libs, and the names of the files have more room in the
# summary; libpok.a is four libraries now; the messages have the new name of the
# script; the scripts are in directories by their purpose, and leave no compiled
# scripts (__pycache__) there; common/elf_file.py reads the ELF files; written
# anew in simple steps with comments, for readers who know C better than Python,
# in three files; the last message names the directory libs.
#
# Modified by Kirill Brazhnikov, 2026-12-27: the libraries are called by their
# present names. A comment has another example, because memcpy() is in assembly.
#
# Modified by Kirill Brazhnikov, 2027-01-01: libface.a is in the report, too.

import glob
import json
import os
import shutil
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from common import settings
from common.elf_file import ImageError
from coverage import console_log
from coverage import llvm_profile
from coverage.console_log import CoverageError
from coverage.llvm_profile import run_tool

HELP = '''\
Usage: python3 misc/scripts/coverage/coverage_report.py BOARD LOG...
       python3 misc/scripts/coverage/coverage_report.py -h | --help

Reports the coverage of the tests (statements, branches, MC/DC). Each LOG is a
text file with the output of the console of a system that is built with
COVERAGE=1. BOARD is the name of its BSP. The report is about all logs together.
It is written into build/coverage/BOARD, in place of the last one:

  summary.txt                   the coverage of each directory and file
  kernel/index.html             the sources of the kernel with their coverage
  libs/index.html               the same for the libraries
  kernel.lcov, libs.lcov        the same for other tools, in the format of lcov

How to measure the coverage in QEMU, from the top-level directory:

    make coverage                   # x86_64
    make BSP=arm64-qemu coverage    # arm64

How to measure it on a board:

    make BSP=BOARD COVERAGE=1 tests
    (run build/BOARD-coverage/tests/TEST/pok.elf and save the output of its
    console)
    make BSP=BOARD coverage-report LOGS="LOG..."

make runs the script in the build image, which has the tools of LLVM.
'''

# The tools of LLVM that it needs.
TOOLS = ['ld.lld', 'llvm-cov', 'llvm-profdata', 'llvm-symbolizer']

# The two reports, and the libraries that the second one is about.
KERNEL = 'kernel'
LIBS = 'libs'
LIBRARIES = ['libface.a', 'libarinc653.a', 'libcore.a', 'libc.a', 'libm.a']

# What is counted: its name in the output of llvm-cov, and the title of its
# column in the summary.
COUNTED = [
    ('functions', 'functions'),
    ('lines', 'lines'),
    ('regions', 'regions'),
    ('branches', 'branches'),
    ('mcdc', 'MC/DC'),
]


# A run of a system whose counters are in a log.
class Run:
    def __init__(self, log, project):
        self.log = log              # the name of the log
        self.project = project      # the project, such as tests/mutex


# How much of something the tests have run.
class Part:
    def __init__(self, count, covered):
        self.count = count          # how many there are, such as branches
        self.covered = covered      # how many of them were run

    # Returns it in percent, or "-" if there is nothing to run.
    def percent(self):
        if self.count == 0:
            return '-'
        # Rounded down to a tenth: only all are 100.0 %.
        tenths = 1000 * self.covered // self.count
        return '%d.%d %%' % (tenths // 10, tenths % 10)


# A source file in a report.
class SourceFile:
    def __init__(self, name, parts):
        self.name = name            # such as jetos/kernel/core/cons.c
        # A table: how much was run (class Part) of everything in COUNTED.
        self.parts = parts


# One of the two reports.
class Report:
    def __init__(self, name, files):
        self.name = name            # KERNEL or LIBS
        self.files = files          # its source files (class SourceFile)


# ----------------------------------------------------------------------------
# The tools of LLVM
# ----------------------------------------------------------------------------

# Writes a profile for each program in the logs, into the directory raw/kernel
# or raw/libs of the report. In a partition, only the libraries have counters:
# the code of the tests has none.
#
#   board        the board
#   logs         the names of the logs
#   directory    the directory of the report
#   returns      the runs (class Run), and the names of the images of the
#                kernel, sorted
def write_profiles(board, logs, directory):
    images = llvm_profile.read_images(board)
    runs = []
    kernels = set()
    for log in logs:
        for programs in console_log.read_log(log):
            project = llvm_profile.project_of(images, programs)
            if project is None:
                raise CoverageError('%s: no test or example that is built for '
                                    '%s has this code: build it with '
                                    'COVERAGE=1, and run this build'
                                    % (log, board))
            for i in range(len(programs)):
                image = llvm_profile.image_with_code(images[project],
                                                     programs[i].code)
                name = LIBS
                if image.is_kernel():
                    name = KERNEL
                    kernels.add(image.path)
                path = os.path.join(directory, 'raw', name,
                                    '%d-%d.profraw' % (len(runs), i))
                llvm_profile.write_profile(path, image.elf, programs[i])
            runs.append(Run(log, project))
    return runs, sorted(kernels)


# Links all libraries into one object. The images don't have all of them: the
# linker leaves out what a test doesn't use.
#
#   directory    where the object goes
#   returns      its name
def link_libraries(board, directory):
    path = os.path.join(directory, LIBS + '.o')
    command = ['ld.lld', '-r', '--whole-archive', '-o', path]
    for library in LIBRARIES:
        command.append(os.path.join(llvm_profile.build_directory(board), 'lib',
                                    library))
    run_tool(command, '')
    return path


# Makes one of the two reports.
#
#   name         KERNEL or LIBS
#   code         the files with its code: the images of the kernel, or the
#                object with all libraries
#   directory    the directory of both reports
#   returns      the report (class Report)
def make_report(name, code, directory):
    for path in code:
        llvm_profile.check_names(path)

    # Add up the profiles of all runs.
    profiles = glob.glob(os.path.join(directory, 'raw', name, '*.profraw'))
    sums = os.path.join(directory, name + '.profdata')
    run_tool(['llvm-profdata', 'merge', '-o', sums] + sorted(profiles), '')

    # What each call of llvm-cov is about: the sums, and the files with the
    # code. The first file stands alone, each other one after an option.
    subject = ['-instr-profile=' + sums, code[0]]
    for path in code[1:]:
        subject.extend(['-object', path])

    # The sources with their coverage. In the images, their names start with
    # /src (MAPPED_ROOT), wherever the source tree is; ROOT is where it is.
    run_tool(['llvm-cov', 'show', '--format=html', '--show-mcdc',
              '--show-mcdc-summary', '--show-branches=count',
              '--show-expansions',
              '--output-dir=' + os.path.join(directory, name),
              '--path-equivalence=%s,%s' % (settings.MAPPED_ROOT,
                                            settings.ROOT)] + subject, '')

    # The same for other tools.
    text = run_tool(['llvm-cov', 'export', '--format=lcov'] + subject, '')
    with open(os.path.join(directory, name + '.lcov'), 'w',
              encoding='utf-8') as file:
        file.write(text)

    return Report(name, read_files(subject))


# Asks llvm-cov how much of each source file was run.
#
#   subject    what it is about, as in make_report()
#   returns    the source files (class SourceFile)
def read_files(subject):
    text = run_tool(['llvm-cov', 'export', '--summary-only'] + subject, '')
    # The answer is a text in the format JSON, of which json.loads() makes
    # tables and arrays. An example, without what isn't needed here:
    #
    #   {"data": [{"files": [
    #       {"filename": "/src/jetos/kernel/core/cons.c",
    #        "summary": {"lines": {"count": 90, "covered": 88},
    #                    "mcdc": {"count": 4, "covered": 2}}}]}]}
    answer = json.loads(text)
    files = []
    for entry in answer['data'][0]['files']:
        parts = {}
        for kind, title in COUNTED:
            numbers = entry['summary'][kind]
            parts[kind] = Part(numbers['count'], numbers['covered'])
        # The name without "/src/".
        name = entry['filename'][len(settings.MAPPED_ROOT) + 1:]
        files.append(SourceFile(name, parts))
    return files


# ----------------------------------------------------------------------------
# The summary
# ----------------------------------------------------------------------------

# Returns the first row of a table: a name and the titles of the columns.
def title_row(name):
    text = '%-34s' % name
    for kind, title in COUNTED:
        text += '%9s' % title
    return text + '\n'


# Returns a row of a table: a name, and how much was run.
#
#   parts    the numbers, as in class SourceFile
def number_row(name, parts):
    text = '%-34s' % name
    for kind, title in COUNTED:
        text += '%9s' % parts[kind].percent()
    return text + '\n'


# Adds up the numbers of some source files.
#
#   files      the files (class SourceFile)
#   returns    the sums, in a table like that of a file
def sums_of(files):
    sums = {}
    for kind, title in COUNTED:
        count = 0
        covered = 0
        for file in files:
            count += file.parts[kind].count
            covered += file.parts[kind].covered
        sums[kind] = Part(count, covered)
    return sums


# Returns the name of a file. sorted() below puts the files in the order of what
# this function returns.
def name_of(file):
    return file.name


# Returns the table of a report: each directory, and its files under it.
def table_of(report):
    directories = {}            # the files of each directory
    for file in sorted(report.files, key=name_of):
        if file.parts['lines'].count == 0:
            # A header without functions.
            continue
        directory = os.path.dirname(file.name)
        if directory not in directories:
            directories[directory] = []
        directories[directory].append(file)

    text = title_row(report.name)
    for directory in sorted(directories):
        files = directories[directory]
        text += '\n' + number_row(directory + '/', sums_of(files))
        for file in files:
            text += number_row('  ' + os.path.basename(file.name), file.parts)
    return text


# Returns the start of the summary: the sums of both reports, and the logs.
#
#   board      the board
#   reports    the two reports (class Report)
#   runs       the runs in the logs (class Run)
def overview(board, reports, runs):
    text = title_row(board)
    for report in reports:
        text += number_row(report.name, sums_of(report.files))
    text += '\nThe logs, and what they are of:\n'
    for run in runs:
        text += '  %s: %s\n' % (run.log, run.project)
    return text


# ----------------------------------------------------------------------------
# The main program
# ----------------------------------------------------------------------------

# Makes both reports and the summary.
#
#   board      the board
#   logs       the names of the logs
#   returns    the start of the summary
def make_reports(board, logs):
    directory = os.path.join(settings.ROOT, 'build', 'coverage', board)
    # Delete the last report. It is no error if there is none.
    shutil.rmtree(directory, ignore_errors=True)

    runs, kernels = write_profiles(board, logs, directory)
    reports = [
        make_report(KERNEL, kernels, directory),
        make_report(LIBS, [link_libraries(board, directory)], directory),
    ]

    start = overview(board, reports, runs)
    with open(os.path.join(directory, 'summary.txt'), 'w',
              encoding='utf-8') as file:
        file.write(start)
        for report in reports:
            file.write('\n\n' + table_of(report))
    return start


# Runs the script, as HELP says.
#
#   arguments    the words after the name of the script: the board and the logs
#   returns      the exit status: 0 if the report is made, 1 if not, 2 if an
#                argument is missing
def main(arguments):
    if len(arguments) < 2:
        sys.stderr.write(HELP)
        return 2
    board = arguments[0]
    logs = arguments[1:]
    # The name has to be in the list of the boards. It isn't enough that there
    # is such a directory: for the name "..", make_reports() would delete all of
    # build/.
    if board not in os.listdir(os.path.join(settings.ROOT, 'jetos', 'bsps')):
        sys.stderr.write('coverage_report.py: %s is not a board: no '
                         'jetos/bsps/%s\n' % (board, board))
        return 1
    for tool in TOOLS:
        # which() looks for a program as the shell does.
        if shutil.which(tool) is None:
            sys.stderr.write('coverage_report.py: %s isn\'t found: run it in '
                             'the build image\n' % tool)
            return 1

    try:
        start = make_reports(board, logs)
    except (CoverageError, ImageError, OSError) as error:
        sys.stderr.write('coverage_report.py: %s\n' % error)
        return 1
    print(start)
    print('Reports in build/coverage/%s: summary.txt, kernel/index.html,\n'
          'libs/index.html' % board)
    return 0


if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    sys.exit(main(sys.argv[1:]))
