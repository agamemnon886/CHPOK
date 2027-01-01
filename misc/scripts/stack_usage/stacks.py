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
# Knows which stacks an image has, how large they are, and in which functions
# the code on them starts. For each stack, ways.py then finds the deepest way
# from these functions.
#
#   kernel_stacks()        pok.elf: the stack of the boot, and those that the
#                          kernel allocates: for the code of its own partitions
#                          and for each process
#   hypervisor_stacks()    hv.elf: a stack for each CPU
#   partition_stacks()     part.elf: that of the main process, and those of the
#                          other processes and of the threads; and what a signal
#                          needs on top of one of them
#
# The sizes come from the sources: from macros of headers, and from the numbers
# in the code that allocates a stack.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in stack_usage.py; written
# anew in simple steps with comments, for readers who know C better than Python.
#
# Modified by Kirill Brazhnikov, 2026-12-27: each partition has a size of its
# own for the stack of its main process, which is in the file deployment.c next
# to its image.
#
# Modified by Kirill Brazhnikov, 2026-12-30: the stacks of the threads of a
# POSIX partition: the one that runs main(), and those of pthread_create().
#
# Modified by Kirill Brazhnikov, 2026-12-31: signal_stacks().
#
# Modified by Kirill Brazhnikov, 2027-01-01: the stack of the fault handler of
# FACE.

import os
import re
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from check_image.image import start_of
from common import command_line
from common import elf_file
from common import settings
from stack_usage import calls
from stack_usage import frame
from stack_usage.frame import StackError
from stack_usage.ways import ANYTHING, State, Step

HELP = '''\
Usage: misc/scripts/stack_usage/stack_usage.py uses this file; it isn't run by
itself.

It has the stacks of an image, with their sizes and the functions that start on
them.

How to get the need of all stacks, from the top-level directory:

    make stack-report
'''


# A stack of an image, with its need.
class Stack:
    def __init__(self, use, size, way):
        self.use = use              # what it is for
        # Its size in bytes; None if only the partition itself knows it, which
        # gives it to CREATE_PROCESS() or pthread_attr_setstack().
        self.size = size
        self.way = way              # the deepest way on it (ways.Way)


# ----------------------------------------------------------------------------
# The stacks of the kernel
# ----------------------------------------------------------------------------

# A kind of stacks that the kernel allocates.
class AllocatedStack:
    def __init__(self, use, allocators, starts):
        self.use = use                  # what it is for
        self.allocators = allocators    # the functions that allocate one
        self.starts = starts            # the functions that calls.START_CALLS
                                        # start on it


PROCESS = 'a process'
ALLOCATED_STACKS = [
    AllocatedStack(
        'the idle state of a paused partition',
        ['pok_sched_start'],
        ['idle_function']),
    AllocatedStack(
        'a partition, the monitor, the GDB server',
        ['pok_partition_arinc_init', 'pok_sched_init',
         'pok_monitor_thread_init', 'pok_gdb_thread_init'],
        ['start_partition', 'do_nothing_func', 'idle_func']),
    AllocatedStack(
        PROCESS,
        ['thread_init'],
        ['thread_start_func']),
]

# The function that allocates a stack. Its argument is the size, and it keeps
# the last two words of the stack for itself (jetos/csps/common/src/alloc.c).
ALLOCATE = 'pok_stack_alloc'
ALLOCATE_KEEPS = 16

# The instruction that puts a number into the register of the first argument of
# a call.
# Examples: "movl $0x2000, %edi"  "mov w0, #0x2000"
FIRST_ARGUMENT = {
    elf_file.EM_X86_64: re.compile(r'movl \$' + frame.NUMBER + ', %edi'),
    elf_file.EM_AARCH64: re.compile(r'mov w0, #' + frame.NUMBER),
}

# The kernel also runs on the stack of a process if the code of its partition is
# interrupted or calls the kernel. These are the routines for that: the one for
# an interrupt of the timer, and the one for the system calls and exceptions.
ENTRIES = {
    elf_file.EM_X86_64: ['ja_interrupt_stub_32', 'ja_interrupt_stub_syscall'],
    elf_file.EM_AARCH64: ['el0_irq', 'el0_sync'],
}

# The bytes that the processor itself puts on this stack then, which is empty:
# five words on x86_64.
ENTRY_SIZE = {
    elf_file.EM_X86_64: 40,
    elf_file.EM_AARCH64: 0,
}


# ----------------------------------------------------------------------------
# The stacks that routines of assembly files set
# ----------------------------------------------------------------------------

# A stack that is a variable of the kernel or of the hypervisor.
class FixedStack:
    def __init__(self, use, routines, header, macro, masked):
        self.use = use              # what it is for
        self.routines = routines    # those that set the stack pointer to it
        self.header = header        # the header with its size, and the macro
        self.macro = macro
        # Whether no interrupt can come while the code runs on it.
        self.masked = masked


# The stack of the boot. The interrupts of the kernel are off until the first
# partition starts.
KERNEL_HEADER = 'jetos/kernel/include/asp/stack.h'
BOOT_STACKS = {
    elf_file.EM_X86_64: FixedStack(
        'the boot', ['_core_entry', 'long_mode_entry'],
        KERNEL_HEADER, 'JA_BOOT_STACK_SIZE', True),
    elf_file.EM_AARCH64: FixedStack(
        'the boot', ['el1_entry'],
        KERNEL_HEADER, 'JA_BOOT_STACK_SIZE', True),
}

# The stacks of the hypervisor. Its interrupts are off until a CPU is in 64-bit
# mode.
HV_HEADER = 'hypervisor/include/hv/hv.h'
HYPERVISOR_STACKS = {
    elf_file.EM_X86_64: [
        FixedStack('CPU 0', ['hv_entry32', 'boot_entry64'],
                   HV_HEADER, 'HV_CPU_STACK_SIZE', False),
        FixedStack('another CPU', ['ap_entry64'],
                   HV_HEADER, 'HV_CPU_STACK_SIZE', False),
        FixedStack('another CPU until it is in 64-bit mode',
                   ['ap_protected_mode'],
                   'hypervisor/csps/x86_64/include/arch/internal.h',
                   'HV_AP_STACK_SIZE', True),
    ],
    elf_file.EM_AARCH64: [
        FixedStack('CPU 0', ['hv_entry'],
                   HV_HEADER, 'HV_CPU_STACK_SIZE', False),
        FixedStack('another CPU', ['hv_secondary_entry'],
                   HV_HEADER, 'HV_CPU_STACK_SIZE', False),
    ],
}

# The stack of the main process of a partition: the file with its size, which
# the build has made next to the image (misc/templates/deployment_user.tpl), and
# how the size is written there.
# Example: "The stack of the main process has 8192 bytes."
MAIN_STACK_FILE = 'deployment.c'
MAIN_STACK_SIZE = r'The stack of the main process has (\d+) bytes\.'

# In a POSIX partition, main() runs in a thread. The same file has the size of
# its stack.
# Example: "The stack of the thread that runs main() has 8192 bytes."
MAIN_THREAD_SIZE = (r'The stack of the thread that runs main\(\) has (\d+) '
                    r'bytes\.')

# The functions of libc at which threads start, each with its source: that of
# main(), and that of all others, which calls the function of the thread.
MAIN_THREAD = ('jetos/libs/libc/pthread/pthread_main.c', 'main_thread')
THREAD_ENTRY = ('jetos/libs/libc/pthread/pthread_create.c', 'thread_entry')

# The function of libface at which the fault handler of a partition starts. It
# calls the function that the partition has given for it
# (FACE_HMFM_Create_Fault_Handler()).
FAULT_ENTRY = ('jetos/libs/libface/hmfm.c', 'handler_entry')

# What the kernel puts on the stack of a thread that it interrupts for a signal:
# it leaves the bytes of the macro free, in which the thread may have data, and
# stores a jet_signal_context_t, 36 numbers of 8 bytes, at a multiple of 16.
SIGNAL_HEADER = 'jetos/kernel/include/core/signal.h'
SIGNAL_FREE = 'JET_SIGNAL_RED_ZONE'
SIGNAL_CONTEXT = 36 * 8
SIGNAL_ALIGNMENT = 15


# ----------------------------------------------------------------------------
# The sizes
# ----------------------------------------------------------------------------

# Returns a size that is written in a file.
#
#   path       the name of the file from the top-level directory, or its whole
#              name
#   pattern    a regular expression; the part in parentheses is the size
def size_in(path, pattern):
    with open(os.path.join(settings.ROOT, path), encoding='utf-8') as file:
        found = re.search(pattern, file.read())
    if found is None:
        raise StackError('%s has no size of a stack' % path)
    # With the 0, int() also knows numbers that start with 0x.
    return int(found.group(1), 0)


# Returns the value of a macro of a header.
# Example: "#define JA_BOOT_STACK_SIZE 16384"
def value_of_macro(header, macro):
    return size_in(header, '#define ' + macro + r'\s+(0x[0-9a-fA-F]+|\d+)')


# Returns the size of the stack that a function allocates: the number that it
# gives to pok_stack_alloc().
#
#   name    the name of the function
def allocated_size(program, name):
    function = program.function_named(name)
    allocate = program.function_named(ALLOCATE)
    pattern = FIRST_ARGUMENT[program.image.elf.machine]
    for n in program.frames[function].calls:
        if allocate not in program.calls[function, n].targets:
            continue
        # Go back from the call to the instruction with the number.
        before = n - 1
        while before >= 0:
            found = pattern.fullmatch(function.code[before].text)
            if found is not None:
                return int(found.group(1), 0) - ALLOCATE_KEEPS
            before = before - 1
    raise StackError('%s() allocates no stack' % name)


# ----------------------------------------------------------------------------
# The stacks of an image. Each of these functions returns a list (class Stack)
# ----------------------------------------------------------------------------

# Returns the deepest one of some ways. A way is None if the image doesn't have
# the function where it would start.
#
#   use    what the stack is for
def deepest(ways, use):
    best = None
    for way in ways:
        if way is not None:
            if best is None or way.size > best.size:
                best = way
    if best is None:
        raise StackError('no function starts on the stack for %s' % use)
    return best


# Returns a stack that routines of assembly files set.
#
#   analysis    the search for the deepest ways (ways.py)
#   stack       the stack (class FixedStack)
def fixed_stack(analysis, stack):
    ways = []
    for routine in stack.routines:
        ways.append(analysis.start_named(
            routine, State(False, stack.masked, False), 0))
    return Stack(stack.use, value_of_macro(stack.header, stack.macro),
                 deepest(ways, stack.use))


# Returns the stacks of the kernel.
def kernel_stacks(program, analysis):
    machine = program.image.elf.machine
    return_address = frame.return_address_size(program.image)
    stacks = [fixed_stack(analysis, BOOT_STACKS[machine])]

    # The names of the functions that are started on a stack. Each one has to be
    # in the table.
    started = set()
    for call in calls.calls_to(program, calls.START_CALLS):
        for function in calls.functions_given(program, call):
            started.add(function.name)

    for stack in ALLOCATED_STACKS:
        ways = []
        for name in stack.starts:
            ways.append(analysis.start_named(name, ANYTHING, return_address))
            started.discard(name)
        if stack.use == PROCESS:
            # The interrupts are off in the handler of the timer.
            timer, others = ENTRIES[machine]
            size = ENTRY_SIZE[machine]
            ways.append(analysis.start_named(
                timer, State(False, True, True), size))
            ways.append(analysis.start_named(others, ANYTHING, size))

        # If several functions allocate such a stack, the smallest one counts.
        sizes = []
        for name in stack.allocators:
            sizes.append(allocated_size(program, name))
        stacks.append(Stack(stack.use, min(sizes), deepest(ways, stack.use)))

    if len(started) > 0:
        raise StackError('no stack of ALLOCATED_STACKS '
                         '(misc/scripts/stack_usage/stacks.py) has %s()'
                         % '(), '.join(sorted(started)))
    return stacks


# Returns the stacks of the hypervisor.
def hypervisor_stacks(program, analysis):
    stacks = []
    for stack in HYPERVISOR_STACKS[program.image.elf.machine]:
        stacks.append(fixed_stack(analysis, stack))
    return stacks


# Returns a static function of a library, or None if the image doesn't have it.
# The partition may have a function with the same name.
#
#   place    its source and its name, such as MAIN_THREAD
def library_function(program, place):
    source, name = place
    for function in program.names.get(name, []):
        if program.source_of(function) == source:
            return function
    return None


# Returns the stacks of the threads that start at a function of a library, one
# for each function of the partition that it calls.
#
#   place    the function of the library: THREAD_ENTRY or FAULT_ENTRY
#   use      what the report says about such a stack, with %s for the name of
#            the function of the partition
def thread_stacks(program, analysis, place, use):
    entry = library_function(program, place)
    if entry is None:
        return []
    stacks = []
    for n in program.frames[entry].calls:
        call = program.calls[entry, n]
        if not call.has_pointer():
            continue
        # What is on the stack when the function of the thread starts.
        used = (frame.return_address_size(program.image)
                + program.frames[entry].calls[n])
        for function in sorted(call.targets, key=start_of):
            stacks.append(Stack(use % function.name, None,
                                analysis.start(function, ANYTHING, used)))
    return stacks


# Returns what a signal needs on top of the stack of the thread that it
# interrupts, as a list: it is empty if no function of the partition can handle
# one. Signals that interrupt such a function need the same again.
def signal_stacks(program, analysis):
    # Without sigaction(), the image has no entry for signals.
    if calls.SIGNAL_ENTRY not in program.names:
        return []
    has_function = False
    for call in program.from_partition:
        if len(call.targets) > 0:
            has_function = True
    if not has_function:
        return []
    used = (value_of_macro(SIGNAL_HEADER, SIGNAL_FREE) + SIGNAL_CONTEXT
            + SIGNAL_ALIGNMENT)
    way = analysis.start_named(calls.SIGNAL_ENTRY, ANYTHING, used)
    # start() takes these bytes for a return address.
    way.steps[0] = Step('(what the kernel leaves free and stores)', used, None)
    return [Stack('a signal, on top of a thread', None, way)]


# Returns the stacks of a partition: that of the main process, those of the
# threads, and one for each function of the partition's own code that another
# process may start in. These are the functions whose address is taken, but that
# no call is known to lead to: the partition gives them to CREATE_PROCESS().
#
#   path    the name of the image
def partition_stacks(path, program, analysis):
    return_address = frame.return_address_size(program.image)
    main = program.image.function_at(program.image.elf.entry)
    deployment = os.path.join(os.path.dirname(os.path.abspath(path)),
                              MAIN_STACK_FILE)
    stacks = [Stack('the main process',
                    size_in(deployment, MAIN_STACK_SIZE),
                    analysis.start(main, ANYTHING, return_address))]
    main_thread = library_function(program, MAIN_THREAD)
    if main_thread is not None:
        stacks.append(Stack('the thread that runs main()',
                            size_in(deployment, MAIN_THREAD_SIZE),
                            analysis.start(main_thread, ANYTHING,
                                           return_address)))
    stacks.extend(thread_stacks(program, analysis, THREAD_ENTRY,
                                'a thread, if it starts in %s()'))
    stacks.extend(thread_stacks(program, analysis, FAULT_ENTRY,
                                'the fault handler, if it starts in %s()'))
    stacks.extend(signal_stacks(program, analysis))

    known = []
    for call in calls.calls_with_pointer(program):
        if not call.is_assumed:
            known.append(call)
    # The name and the address of each function: sorted() compares the names
    # first.
    places = []
    for function in program.taken - calls.targets_of(known):
        if not program.source_of(function).startswith(calls.KNOWN):
            places.append((function.name, function.start))
    for name, address in sorted(places):
        function = program.image.function_at(address)
        stacks.append(Stack('a process, if it starts in %s()' % name, None,
                            analysis.start(function, ANYTHING,
                                           return_address)))
    return stacks


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
