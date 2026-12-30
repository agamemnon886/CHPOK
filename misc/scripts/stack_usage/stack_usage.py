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
# Works out how much of its stacks an image (pok.elf, part.elf, hv.elf) needs in
# the worst case, and compares it with their sizes. It reads the machine code,
# in these steps:
#
#   1. check_image/image.py reads the functions of the image
#   2. frame.py follows the stack pointer through every path of each function.
#      So it is known how deep the stack is at each call, in assembly too
#   3. calls.py finds out which functions each call may lead to, also a call
#      through a pointer
#   4. stacks.py knows the stacks of the image, and the functions that start on
#      them
#   5. ways.py finds the deepest way down from these functions, with the
#      interrupts that come on top
#   6. stack_report.py writes the report, <image>.stack, and the tables of all
#      images
#
# make stack-report runs it. To run it by hand, see
# misc/scripts/stack_usage/stack_usage.py --help.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the images are in build/ and are
# linked in the top-level directory; moved from misc/stack_usage.py; the
# directories of the new source tree; the scripts are in directories by their
# purpose, and leave no compiled scripts (__pycache__) there; check_image/
# image.py reads the images; written anew in simple steps with comments, for
# readers who know C better than Python, in six files.
#
# Modified by Kirill Brazhnikov, 2026-12-27: the version of LLVM is in the
# top-level Makefile.
#
# Modified by Kirill Brazhnikov, 2026-12-30: stacks.py gets the name of the
# image, to find the size of the stack of the main process.

import os
import shutil
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from check_image.image import TOOLS, read_image
from common import command_line
from common import settings
from common.elf_file import ImageError
from stack_usage import calls
from stack_usage import stack_report
from stack_usage import stacks
from stack_usage import ways
from stack_usage.frame import StackError
from stack_usage.stack_report import HYPERVISOR, KERNEL, PARTITION

HELP = '''\
Usage: python3 misc/scripts/stack_usage/stack_usage.py IMAGE...
       python3 misc/scripts/stack_usage/stack_usage.py -h | --help

Works out how much of its stacks each image (pok.elf, part.elf, hv.elf) needs in
the worst case, from its machine code, and compares it with their sizes. The
result is shown for all images together, and in detail in a report next to each
image (IMAGE.stack). See "The stacks" in README.md.

How to run it for the images that are built, from the top-level directory:

    make stack-report                       # those of jetos/examples/
    make stack-report LIST=tests            # those of another directory
    make BSP=arm64-qemu stack-report        # on arm64

By hand, it needs the build image (chpok-build), which has llvm-objdump and
llvm-symbolizer of LLVM %s:

    docker run --rm --user $(id -u):$(id -g) -v "$PWD:$PWD" -w "$PWD" \\
        chpok-build python3 misc/scripts/stack_usage/stack_usage.py \\
        build/x86_64-qemu/jetos/examples/mutex/pok.elf

Exit status: 0 if every stack is large enough, 1 if one isn't or can't be
worked out (the messages say why), 2 if nothing was looked at.
''' % settings.llvm_version()


# Works out the stacks of an image and writes its report.
#
#   path       the name of the image
#   returns    its numbers for the summary (stack_report.Numbers), and the list
#              of the messages: it is empty if all is well
def check_stacks(path):
    kind = os.path.basename(path)
    if kind not in (KERNEL, PARTITION, HYPERVISOR):
        raise StackError('it isn\'t %s, %s or %s'
                         % (KERNEL, PARTITION, HYPERVISOR))
    image = read_image(path)
    program = calls.read_program(image)
    messages = calls.problems_of(program)

    if kind == KERNEL:
        analysis = ways.Kernel(program)
        found = stacks.kernel_stacks(program, analysis)
    elif kind == HYPERVISOR:
        analysis = ways.Hypervisor(program)
        found = stacks.hypervisor_stacks(program, analysis)
    else:
        analysis = ways.Analysis(program)
        found = stacks.partition_stacks(path, program, analysis)

    if kind != PARTITION:
        messages.extend(calls.functions_not_called(program))
    messages.extend(sorted(analysis.wrong))
    # The same cycle can be found several times: a set has it only once.
    for cycle in sorted(set(analysis.cycles)):
        messages.append('the need of the stack has no bound: ' + cycle)
    for stack in found:
        if stack.size is not None and stack.way.size > stack.size:
            messages.append('%s needs %d bytes of its stack, which has %d'
                            % (stack.use, stack.way.size, stack.size))

    numbers = stack_report.numbers_of(kind, image.name, program, found)
    stack_report.write_report(path, numbers, program, analysis, found)
    return numbers, messages


# Runs the script, as HELP says.
#
#   arguments    the words after the name of the script: the images
#   returns      the exit status
def main(arguments):
    for tool in TOOLS:
        # which() looks for a program as the shell does.
        if shutil.which(tool) is None:
            sys.stderr.write('stack_usage: %s isn\'t found: run it in the '
                             'build image\n' % tool)
            return 2
    paths = []
    for argument in arguments:
        # abspath() gives the whole name of a file, which is also right after
        # the current directory has changed.
        paths.append(os.path.abspath(argument))

    # The images were linked in the top-level directory.
    os.chdir(settings.ROOT)
    images = []
    status = 0
    for path in paths:
        try:
            numbers, messages = check_stacks(path)
            images.append(numbers)
        except (ImageError, OSError) as error:
            messages = ['%s (if it is older than its objects, build it again)'
                        % error]
        except StackError as error:
            messages = [str(error)]
        for message in messages:
            sys.stderr.write('%s: %s\n' % (path, message))
            status = 1
    sys.stdout.write(stack_report.summary(images))
    return status


if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    sys.exit(main(sys.argv[1:]))
