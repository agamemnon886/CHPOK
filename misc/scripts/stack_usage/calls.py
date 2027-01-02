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
# Finds out which functions each call of an image may lead to.
#
# Most calls have the address of the function in the instruction. For a call
# through a pointer, find_origins() goes back from the call to the place where
# the pointer comes from. The code isn't optimized, so it loads the pointer
# right before the call, for example from the frame of the function:
#
#   movabsq $0x40001af0, %rax        the address of a function ...
#   movq %rax, -0x10(%rbp)           ... is put into the frame
#   ...
#   movq -0x10(%rbp), %rax           the pointer is loaded from there
#   callq *%rax                      the call
#
# The pointer can be
#
#   the address of a function        the call leads to this function, as above
#   an argument of the function      the call leads to the functions that the
#                                    callers of this function give
#   a member of an object            the call leads to the functions that such
#                                    objects hold. The table POINTERS below says
#                                    which objects these are
#
# read_program() does all this in these steps:
#
#   1. frame.py works out the stack of each function and finds its calls
#   2. read_addresses() finds the places that have the address of a function
#   3. find_targets() finds the functions that each call leads to
#   4. assume_rest() helps with the calls of the partitions' own code that are
#      still unknown, and with those of libc that lead to this code
#
# problems_of() then says what is still not known.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in stack_usage.py; written
# anew in simple steps with comments, for readers who know C better than Python.
#
# Modified by Kirill Brazhnikov, 2026-12-27: jet_console_send() calls the
# console of the board, too.
#
# Modified by Kirill Brazhnikov, 2026-12-30: thread_entry() of libc calls the
# function of a thread.
#
# Modified by Kirill Brazhnikov, 2026-12-31: handle_signal() and call_function()
# of libc call the functions of the partition for signals and timers: class
# FromPartition.
#
# Modified by Kirill Brazhnikov, 2027-01-01: handler_entry() of libface calls
# the function of the fault handler. call_destructors() of libc calls the
# destructors of the keys. call_function() is in signal/notifier.c: the message
# queues use it, too. jetos/kernel/fs/volume.c calls the functions of a
# file system.
#
# Modified by Kirill Brazhnikov, 2027-01-02: a stream of libc calls the
# functions that reach the console or its file.

import bisect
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
from common import elf_file
from stack_usage.frame import StackError, is_call, read_frame, value_of

HELP = '''\
Usage: misc/scripts/stack_usage/stack_usage.py uses this file; it isn't run by
itself.

It finds out which functions each call of an image may lead to, also a call
through a pointer.

How to get the need of all stacks, from the top-level directory:

    make stack-report
'''


# ----------------------------------------------------------------------------
# The pointers that the calls of JetOS go through
# ----------------------------------------------------------------------------

# The function that has the call has got the pointer in another way than as its
# own argument, but the calls of these functions have it as an argument.
class Given:
    def __init__(self, functions):
        self.functions = functions      # their names


# Objects hold the pointer: variables or tables.
class Held:
    def __init__(self, objects, anywhere):
        # The names of the objects: a regular expression.
        self.objects = objects
        # Whether the pointer may be anywhere in an object: in a table with many
        # of them. If not, it is at the place that the call reads.
        self.anywhere = anywhere


# A partition gives the pointer to the library in an object of any kind. So the
# call may lead to each function of the partition's own code whose address is
# taken and that no other call explains: see assume_rest().
class FromPartition:
    pass


# The operations of a partition (pok_part_ops_t, pok_part_sched_ops_t): those of
# the ARINC 653 partitions, the idle partition, the monitor and the GDB server.
PARTITION_OPERATIONS = Held(
    r'pok_partition_arinc_init\.arinc_ops|partition_idle_operations|'
    r'pok_monitor_thread_init\.monitor_operations|'
    r'pok_gdb_thread_init\.gdb_operations', False)
SCHEDULER_OPERATIONS = Held(
    r'pok_partition_arinc_init\.arinc_sched_ops|partition_sched_ops_kernel',
    False)
# The functions of a file system (jet_file_system_t): those of the one in RAM.
FILE_SYSTEMS = Held(r'jet_ramfs', False)
# What a stream of libc calls to reach the console or its file
# (__libc_stream_operations_t).
STREAM_OPERATIONS = Held(r'__libc_(console|file)_operations', False)
# The consoles of a board (jet_iostream_t).
CONSOLES = Held(r'\w+_stream_\w+', False)

# Where a call through a pointer gets its function from, by the source of the
# function that has the call and by its name. A pointer that this function has
# got as an argument needs no entry: its callers show the functions. A new entry
# needs an approval.
POINTERS = {
    'jetos/kernel/core/format.c': {
        # The function that writes the output, and its argument.
        'put': Given(['jet_format']),
    },
    'jetos/libs/libface/hmfm.c': {
        # The function of the fault handler.
        'handler_entry': Given(['FACE_HMFM_Create_Fault_Handler']),
    },
    'jetos/libs/libc/stdio/format.c': {
        '__libc_format_put': Given(['__libc_format']),
    },
    'jetos/libs/libc/stdio/fseek.c': {
        'fseeko': STREAM_OPERATIONS,
    },
    'jetos/libs/libc/stdio/ftell.c': {
        'ftello': STREAM_OPERATIONS,
    },
    'jetos/libs/libc/stdio/stream.c': {
        '__libc_stream_flush': STREAM_OPERATIONS,
        'go_back': STREAM_OPERATIONS,
    },
    'jetos/libs/libc/stdio/stream_read.c': {
        'fill': STREAM_OPERATIONS,
    },
    'jetos/libs/libc/pthread/pthread_create.c': {
        # The function of a thread.
        'thread_entry': Given(['pthread_create']),
    },
    'jetos/libs/libc/pthread/pthread_key.c': {
        # The destructor of a key, which pthread_key_create() has stored. It can
        # be NULL, and a partition may have no keys at all.
        'call_destructors': FromPartition(),
    },
    'jetos/libs/libc/signal/notifier.c': {
        # The function that the thread of a timer or of a message queue calls: a
        # member of a struct sigevent.
        'call_function': FromPartition(),
    },
    'jetos/libs/libc/signal/sigaction.c': {
        # The function that handles a signal: a member of a struct sigaction.
        'handle_signal': FromPartition(),
    },
    'jetos/libs/libc/stdlib/qsort.c': {
        'compare': Given(['qsort', 'qsort_r']),
    },
    'jetos/kernel/core/cons.c': {
        'iostream_init': CONSOLES,
        'jet_console_read_common': CONSOLES,
        'jet_console_write_common': CONSOLES,
        'jet_console_send': CONSOLES,
    },
    'jetos/kernel/core/delayed_event.c': {
        'delayed_event_queue_check': Given(['delayed_event_add']),
    },
    'jetos/kernel/core/thread_internal.c': {
        'thread_process_delayed_event': Given(['thread_delay_event']),
    },
    'jetos/kernel/core/error.c': {
        'pok_raise_error': PARTITION_OPERATIONS,
    },
    'jetos/kernel/core/sched.c': {
        'start_partition': PARTITION_OPERATIONS,
        'pok_preemption_enable': SCHEDULER_OPERATIONS,
        'pok_sched_on_time_changed': SCHEDULER_OPERATIONS,
        'pok_partition_return_user_common': SCHEDULER_OPERATIONS,
    },
    'jetos/kernel/core/partition_arinc.c': {
        # An argument that its caller has got as an argument, too.
        'arinc_thread_write_str': Given(['pok_sched_arinc_get_thread_info']),
    },
    'jetos/kernel/fs/volume.c': {
        'jet_volumes_init': FILE_SYSTEMS,
        'jet_volumes_close_all': FILE_SYSTEMS,
        'end_use': FILE_SYSTEMS,
        'jet_file_open': FILE_SYSTEMS,
        'jet_file_read': FILE_SYSTEMS,
        'jet_file_write': FILE_SYSTEMS,
        'jet_file_resize': FILE_SYSTEMS,
        'jet_file_sync': FILE_SYSTEMS,
        'jet_file_get_status': FILE_SYSTEMS,
        'jet_file_read_directory': FILE_SYSTEMS,
        'jet_file_find': FILE_SYSTEMS,
        'jet_file_make_directory': FILE_SYSTEMS,
        'jet_file_link': FILE_SYSTEMS,
        'jet_file_remove': FILE_SYSTEMS,
        'jet_file_rename': FILE_SYSTEMS,
    },
    'jetos/kernel/debug/gdbserver.c': {
        'gdb_process_threads': SCHEDULER_OPERATIONS,
        'gdb_process_current_tid': SCHEDULER_OPERATIONS,
        'gdb_thread_get_current': SCHEDULER_OPERATIONS,
        'gdb_thread_find': SCHEDULER_OPERATIONS,
        'gdb_thread_regs': SCHEDULER_OPERATIONS,
        'gdb_thread_fp': SCHEDULER_OPERATIONS,
        'gdb_cmd_thread_extra_info': SCHEDULER_OPERATIONS,
    },
    'jetos/kernel/debug/monitor.c': {
        'runcmd': Held(r'commands', True),
    },
}

# The routine that starts the code of a stack: it calls the function that these
# routines have as an argument, on the stack that they have as another one.
STARTER = 'ja_kernel_thread'
START_CALLS = ['ja_context_init', 'ja_context_restart',
               'ja_context_restart_and_save']

# A function of C whose address is only looked at: GDB sets a breakpoint there.
NOT_CALLED = ['pok_trap']

# The routine at which the kernel enters a library for a signal. The library
# gives its address to the kernel; no function calls it.
SIGNAL_ENTRY = '__libc_signal_entry'

# The directories whose calls through a pointer must be known. Those of the
# other code of a partition may stay unknown.
KNOWN = ('jetos/kernel/', 'jetos/csps/', 'jetos/bsps/', 'jetos/libs/',
         'hypervisor/')


# ----------------------------------------------------------------------------
# How instructions move a pointer
# ----------------------------------------------------------------------------

# The forms of the instructions of a processor that move a pointer: regular
# expressions. The parts that the script asks for have names: (?P<base>x) is the
# part "base", and group('base') is what x has found.
#
#   register    the register that has the pointer or that gets it
#   source      the register that it is copied from
#   base        a register with the address of a place in the memory
#   offset      the number that is added to this address
class Moves:
    def __init__(self):
        self.call = None            # a call through a pointer
        self.load = None            # a register gets what is in the memory
        self.store = None           # a place in the memory gets a register
        self.copy = None            # a register gets another one
        self.adds = []              # a register gets another one plus a number
        self.arguments = []         # the registers of the arguments of a call
        self.frame = []             # the registers that a function uses as a
                                    # base for the places in its own frame
        # The function that makes the pattern of the instructions that write a
        # register, or a part of it.
        self.pattern_of_writes = None


# The registers of x86_64 whose parts have names of their own: the lower four
# bytes, the lower two and the single ones. (r8 to r15 have r8d, r8w and r8b.)
PARTS_X86_64 = {
    'rax': ['eax', 'ax', 'al', 'ah'],
    'rbx': ['ebx', 'bx', 'bl', 'bh'],
    'rcx': ['ecx', 'cx', 'cl', 'ch'],
    'rdx': ['edx', 'dx', 'dl', 'dh'],
    'rsi': ['esi', 'si', 'sil'],
    'rdi': ['edi', 'di', 'dil'],
    'rbp': ['ebp', 'bp', 'bpl'],
    'rsp': ['esp', 'sp', 'spl'],
}


# Returns the pattern of the instructions of x86_64 that write a register or a
# part of it: it is their last operand. cmp and test only read it, and push and
# call have no operand that they write.
# Examples for rax: "movq -0x10(%rbp), %rax"  "xorl %eax, %eax"
def writes_x86_64(register):
    if register in PARTS_X86_64:
        names = [register] + PARTS_X86_64[register]
    else:
        names = [register, register + 'd', register + 'w', register + 'b']
    return re.compile(r'(?!cmp|test|push|call).*%(' + '|'.join(names) + ')')


# Returns the pattern of the instructions of arm64 that write a register: it is
# their first operand, but not for those that compare, jump or store. A load can
# write two registers.
# Examples for x8: "ldr x8, [sp, #0x8]"  "mov w8, #0x1"  "ldp x9, x8, [sp]"
def writes_arm64(register):
    # w8 is the lower half of x8.
    number = register[1:]
    return re.compile(r'(ldn?p \w+, |(?!cmp|cmn|ccm|tst|cbn?z|tbn?z|bl?r?\b|'
                      r'msr|prfm|st(?!l?x))\w+ )[xw]' + number + r'\b.*')


X86_64 = Moves()
# Examples: "callq *%rax"  "callq *0x10(%rax)"
X86_64.call = re.compile(r'call[ql] \*(?:%(?P<register>\w+)|'
                         r'(?P<offset>-?0x\w+)?\(%(?P<base>\w+)\))')
# Example: "movq -0x10(%rbp), %rax"
X86_64.load = re.compile(r'movq (?P<offset>-?0x\w+)?\(%(?P<base>\w+)\), '
                         r'%(?P<register>\w+)')
# Example: "movq %rax, -0x10(%rbp)"
X86_64.store = re.compile(r'movq %(?P<register>\w+), (?P<offset>-?0x\w+)?'
                          r'\(%(?P<base>\w+)\)')
# Example: "movq %rcx, %rax"
X86_64.copy = re.compile(r'movq %(?P<source>\w+), %(?P<register>\w+)')
# Examples: "addq $0x8, %rax"  "leaq 0x8(%rax), %rcx"
X86_64.adds = [
    re.compile(r'addq \$(?P<offset>-?0x\w+), %(?P<source>\w+)'),
    re.compile(r'leaq (?P<offset>-?0x\w+)\(%(?P<source>\w+)\), %\w+'),
]
X86_64.arguments = ['rdi', 'rsi', 'rdx', 'rcx', 'r8', 'r9']
X86_64.frame = ['rbp', 'rsp']
X86_64.pattern_of_writes = writes_x86_64

ARM64 = Moves()
# Example: "blr x8"
ARM64.call = re.compile(r'blr (?P<register>x\d+)')
# Examples: "ldr x8, [sp, #0x8]"  "ldur x8, [x29, #-0x10]"  "ldr x8, [x9]"
ARM64.load = re.compile(r'ldu?r (?P<register>x\d+), '
                        r'\[(?P<base>\w+)(?:, #(?P<offset>-?0x\w+))?\]')
# Example: "str x8, [sp, #0x8]"
ARM64.store = re.compile(r'stu?r (?P<register>x\d+), '
                         r'\[(?P<base>\w+)(?:, #(?P<offset>-?0x\w+))?\]')
# Example: "mov x0, x8"
ARM64.copy = re.compile(r'mov (?P<register>x\d+), (?P<source>x\d+)')
# Example: "add x8, x8, #0x10"
ARM64.adds = [
    re.compile(r'add x\d+, (?P<source>x\d+), #(?P<offset>0x\w+)'),
]
ARM64.arguments = ['x0', 'x1', 'x2', 'x3', 'x4', 'x5', 'x6', 'x7']
ARM64.frame = ['x29', 'sp']
ARM64.pattern_of_writes = writes_arm64

# These forms by the numbers of the processors in the ELF header.
MOVES = {
    elf_file.EM_X86_64: X86_64,
    elf_file.EM_AARCH64: ARM64,
}


# ----------------------------------------------------------------------------
# A program
# ----------------------------------------------------------------------------

# A call. In this file, n is the number of an instruction: its place in
# function.code.
class Call:
    def __init__(self, function, n, source):
        self.function = function        # the function that has it
        self.n = n
        self.source = source            # the source of the function, from the
                                        # top-level directory
        self.instruction = function.code[n]
        # The functions that it may lead to. This is empty if they aren't known.
        self.targets = set()
        # Whether they are only assumed: see assume_rest().
        self.is_assumed = False
        # The functions that it has as arguments; None as long as nobody has
        # asked for them: see functions_given().
        self.given = None

    # Tells whether it is a call through a pointer.
    def has_pointer(self):
        return self.instruction.target is None


# The functions of an image, with their frames and their calls.
class Program:
    def __init__(self, image):
        self.image = image              # check_image/image.py
        self.moves = MOVES[image.elf.machine]
        # frames[function] is what a function does with the stack (frame.py).
        self.frames = {}
        # The same for the routines that set the stack pointer to another stack:
        # behind[function] is what the routine does after that.
        self.behind = {}
        # names[name] is the list of the functions with a name. Static functions
        # of two files can have the same one.
        self.names = {}
        # calls[function, n] is the call at an instruction.
        self.calls = {}
        # The calls through a pointer whose functions can't be told.
        self.unknown = []
        # Those with an entry FromPartition in POINTERS.
        self.from_partition = []
        # held[address] is the function whose address the data has at a place.
        self.held = {}
        # named[function, n] is the function whose address an instruction has,
        # but for calls and jumps.
        self.named = {}
        # All functions in these two tables: their address is taken.
        self.taken = set()

    # Returns the source of a function from the top-level directory; it is empty
    # if the function has none.
    def source_of(self, function):
        source = self.image.source_name(function.source)
        if source is None:
            return ''
        return source

    # Returns the function with a name. There has to be exactly one.
    def function_named(self, name):
        functions = self.names.get(name, [])
        if len(functions) != 1:
            raise StackError('%d functions are named %s()'
                             % (len(functions), name))
        return functions[0]


# Reads the functions of an image and finds out where their calls lead.
#
#   image      the image (check_image/image.py)
#   returns    the program (class Program)
def read_program(image):
    program = Program(image)
    for function in image.functions:
        frame = read_frame(image, function, function.start)
        program.frames[function] = frame
        # A routine that sets the stack pointer to another stack is followed a
        # second time, from the next instruction on.
        if frame.switch is not None and frame.switch + 1 < len(function.code):
            start = function.code[frame.switch + 1].address
            program.behind[function] = read_frame(image, function, start)
        if function.name not in program.names:
            program.names[function.name] = []
        program.names[function.name].append(function)

    for frames in (program.frames, program.behind):
        for function in frames:
            source = program.source_of(function)
            for n in frames[function].calls:
                program.calls[function, n] = Call(function, n, source)

    read_addresses(program)
    find_targets(program)
    assume_rest(program)
    return program


# Finds the places in the code and in the data that have the address of a
# function.
def read_addresses(program):
    image = program.image
    # The addresses of all instructions of the image, which are sorted, and
    # their functions and numbers.
    addresses = []
    places = []
    for function in image.functions:
        for n in range(len(function.code)):
            addresses.append(function.code[n].address)
            places.append((function, n))

    for reference in image.references:
        function = image.function_at(reference.target)
        if function is None or function.start != reference.target:
            continue
        if image.function_at(reference.address) is None:
            # The data has the address.
            program.held[reference.address] = function
            program.taken.add(function)
            continue
        # The instruction that has the address: the last one that starts at this
        # place or before it.
        i = bisect.bisect_right(addresses, reference.address) - 1
        origin, n = places[i]
        text = origin.code[n].text
        if (image.processor.call.match(text) is None
                and image.processor.jump.match(text) is None):
            program.named[origin, n] = function
            program.taken.add(function)


# ----------------------------------------------------------------------------
# Where a value comes from
# ----------------------------------------------------------------------------

# Where a value is: in a register, or at a place in the memory.
class Place:
    def __init__(self, register, base, offset):
        self.register = register    # the name of the register; None for a place
                                    # in the memory
        self.base = base            # the register with the address of the place
        self.offset = offset        # the number that is added to this address,
                                    # as the text of the instruction; or None


# What find_origins() has found out about a value: a pair of one of these words
# and what it is about.
ADDRESS = 'address'         # the value is the address of a function: this one
MEMBER = 'member'           # it is read from an object: its place in the object
ARGUMENT = 'argument'       # it is an argument of the function that uses it
UNKNOWN = 'unknown'


# Returns the number of the last instruction before the instruction n that
# writes a register, or None if there is none. A call leaves nothing in the
# registers, so the search ends there.
def last_write(program, function, n, register):
    pattern = program.moves.pattern_of_writes(register)
    before = n - 1
    while before >= 0:
        instruction = function.code[before]
        if pattern.fullmatch(instruction.text) is not None:
            return before
        if is_call(program.image, instruction):
            return None
        before = before - 1
    return None


# Finds the instructions that put a register into a place of the frame of their
# function.
#
#   place      the place
#   returns    a list with the number of each instruction and the register
def stores_to(program, function, place):
    stores = []
    for n in range(len(function.code)):
        found = program.moves.store.fullmatch(function.code[n].text)
        if (found is not None and found.group('base') == place.base
                and found.group('offset') == place.offset):
            stores.append((n, found.group('register')))
    return stores


# Finds out where a value comes from. It goes back through the instructions that
# have moved the value.
#
#   n          the number of the instruction that uses the value
#   place      where the value is before this instruction
#   returns    a set of pairs (ADDRESS, ...). There can be several, because all
#              instructions count that put something into the same place of the
#              frame
def find_origins(program, function, n, place):
    origins = set()
    # The places in the frame that the loop has already looked at.
    seen = set()
    # What is still to be done: an instruction, and where the value is before
    # it.
    waiting = [(n, place)]
    while len(waiting) > 0:
        n, place = waiting.pop()
        if place.register is not None:
            origin, before = follow_register(program, function, n,
                                             place.register)
            if origin is not None:
                origins.add(origin)
            else:
                waiting.append(before)
        elif place.base not in program.moves.frame:
            # A member of an object, whose address is in the register.
            offset = offset_added(program, function, n, place.base)
            if place.offset is not None:
                offset = offset + value_of(place.offset)
            origins.add((MEMBER, offset))
        elif (place.base, place.offset) not in seen:
            seen.add((place.base, place.offset))
            stores = stores_to(program, function, place)
            for store, register in stores:
                waiting.append((store, Place(register, None, None)))
            if len(stores) == 0:
                origins.add((UNKNOWN, None))
    return origins


# Goes one step back: from a register to the place that it was loaded from.
#
#   n          the number of the instruction that uses the register
#   returns    two values. The first one is the origin of the value, a pair as
#              in find_origins(), or None if the search has to go on. Then the
#              second one says where: the number of an instruction, and the
#              place that has the value before it
def follow_register(program, function, n, register):
    before = last_write(program, function, n, register)
    if before is None:
        # Nothing has written the register since the last call, or since the
        # start of the function. If there was no call, it still has the argument
        # that the function was called with.
        if register not in program.moves.arguments:
            return (UNKNOWN, None), None
        for instruction in function.code[:n]:
            if is_call(program.image, instruction):
                return (UNKNOWN, None), None
        return (ARGUMENT, None), None

    if (function, before) in program.named:
        return (ADDRESS, program.named[function, before]), None
    text = function.code[before].text
    found = program.moves.load.fullmatch(text)
    if found is not None:
        place = Place(None, found.group('base'), found.group('offset'))
        return None, (before, place)
    found = program.moves.copy.fullmatch(text)
    if found is not None:
        place = Place(found.group('source'), None, None)
        return None, (before, place)
    return (UNKNOWN, None), None


# Returns the sum of the numbers that were added to the address of an object
# before an instruction uses it. (With SANITIZE=1, the code first adds the
# offset of a member to the address, checks the result, and then uses it.)
#
#   n           the number of the instruction
#   register    the register with the address
def offset_added(program, function, n, register):
    total = 0
    seen = set()
    while (n, register) not in seen:
        seen.add((n, register))
        n = last_write(program, function, n, register)
        if n is None:
            return total
        text = function.code[n].text

        added = None
        for pattern in program.moves.adds:
            if pattern.fullmatch(text) is not None:
                added = pattern.fullmatch(text)
        copied = program.moves.copy.fullmatch(text)
        loaded = program.moves.load.fullmatch(text)
        if added is not None:
            total = total + value_of(added.group('offset'))
            register = added.group('source')
        elif copied is not None:
            register = copied.group('source')
        elif (loaded is not None
              and loaded.group('base') in program.moves.frame):
            # The address was kept in the frame. If only one instruction puts
            # something there, the search goes on with it.
            place = Place(None, loaded.group('base'), loaded.group('offset'))
            stores = stores_to(program, function, place)
            if len(stores) != 1:
                return total
            n, register = stores[0]
        else:
            return total
    return total


# ----------------------------------------------------------------------------
# Where the calls lead
# ----------------------------------------------------------------------------

# Finds the functions that each call may lead to: fills in targets of the calls,
# and the list program.unknown.
def find_targets(program):
    # The calls whose pointer is an argument of other calls, each with the names
    # of the functions that these calls lead to.
    given = []
    for call in program.calls.values():
        if not call.has_pointer():
            function = program.image.function_at(call.instruction.target)
            if function is None:
                raise StackError('%s() calls 0x%x, which is in no function'
                                 % (call.function.name,
                                    call.instruction.target))
            call.targets.add(function)
        elif call.function.name != STARTER:
            entry = find_by_pointer(program, call)
            # isinstance() tells whether a value is of a class.
            if isinstance(entry, Given):
                given.append((call, entry.functions))
            elif isinstance(entry, FromPartition):
                program.from_partition.append(call)
            elif len(call.targets) == 0:
                program.unknown.append(call)
    find_given(program, given)


# Finds the functions that a call through a pointer may lead to, if objects or
# the function itself have their addresses.
#
#   returns    an entry like those of POINTERS, or None. If it is a Given or a
#              FromPartition, the other calls have to be looked at to find the
#              functions
def find_by_pointer(program, call):
    # get() returns its second argument, or None, if the table has no entry.
    entry = POINTERS.get(call.source, {}).get(call.function.name)

    found = program.moves.call.fullmatch(call.instruction.text)
    if found is None:
        origins = {(UNKNOWN, None)}
    else:
        # A part of a pattern that isn't in the text is None. The one of arm64
        # has only a register.
        parts = found.groupdict()
        place = Place(parts['register'], parts.get('base'),
                      parts.get('offset'))
        origins = find_origins(program, call.function, call.n, place)
    # The words of the pairs, each one only once.
    words = set()
    for word, value in origins:
        words.add(word)

    if entry is None and words == {ARGUMENT}:
        # The callers of the function show where the call leads.
        entry = Given([call.function.name])
    if isinstance(entry, (Given, FromPartition)):
        return entry
    if words == {ADDRESS}:
        for word, function in origins:
            call.targets.add(function)
    elif entry is not None and words == {MEMBER}:
        for word, offset in origins:
            functions = functions_held(program, entry, offset)
            if len(functions) == 0:
                # The table POINTERS has the wrong objects.
                call.targets = set()
                break
            call.targets.update(functions)
    return entry


# Returns the functions that the objects of an entry of POINTERS hold.
#
#   entry     the entry (class Held)
#   offset    the place in the object that the call reads
def functions_held(program, entry, offset):
    functions = set()
    for symbol in program.image.elf.symbols:
        if (symbol.type != elf_file.STT_OBJECT
                or re.fullmatch(entry.objects, symbol.name) is None):
            continue
        # The places in this object at which the pointer can be.
        places = [offset]
        if entry.anywhere:
            places = range(symbol.size)
        for place in places:
            address = symbol.value + place
            if place < symbol.size and address in program.held:
                functions.add(program.held[address])
    return functions


# Finds the functions for the calls whose pointer is an argument of other calls.
#
#   given    a list with the calls, each with the names of the functions whose
#            calls have the pointer as an argument
def find_given(program, given):
    # A function can be given to one that is itself called through a pointer. So
    # go on until nothing new is found.
    is_new = True
    while is_new:
        is_new = False
        for call, names in given:
            for other in calls_to(program, names):
                for function in functions_given(program, other):
                    if function not in call.targets:
                        call.targets.add(function)
                        is_new = True

    for call, names in given:
        # If one of these calls has no function as an argument, it has something
        # else: a variable. Then the functions aren't known.
        for other in calls_to(program, names):
            if len(functions_given(program, other)) == 0:
                call.targets = set()
        if len(call.targets) == 0:
            program.unknown.append(call)


# Returns the calls that may lead to functions with some names.
def calls_to(program, names):
    calls = []
    for call in program.calls.values():
        for function in call.targets:
            if function.name in names:
                calls.append(call)
                break
    return calls


# Returns the functions whose addresses a call has as arguments.
def functions_given(program, call):
    if call.given is None:
        call.given = set()
        for register in program.moves.arguments:
            place = Place(register, None, None)
            for word, value in find_origins(program, call.function, call.n,
                                            place):
                if word == ADDRESS:
                    call.given.add(value)
    return call.given


# Returns the functions that some calls may lead to.
def targets_of(calls):
    functions = set()
    for call in calls:
        functions.update(call.targets)
    return functions


# Returns the calls through a pointer.
def calls_with_pointer(program):
    calls = []
    for call in program.calls.values():
        if call.has_pointer():
            calls.append(call)
    return calls


# Returns the functions whose address is taken and that no known call explains,
# but the one that the kernel enters.
def functions_left(program):
    # For two sets, a - b has the elements of a that b doesn't have.
    rest = program.taken - targets_of(calls_with_pointer(program))
    left = set()
    for function in rest:
        if function.name != SIGNAL_ENTRY:
            left.add(function)
    return left


# Helps with the calls of the partitions' own code that are still unknown: such
# a call may lead to each function whose address is taken and that no known call
# explains. If one of these functions leads to such a call again, this doesn't
# help, and the calls stay unknown.
#
# A call with an entry FromPartition may lead to those of the same functions that
# are the partition's own code: the libraries have none of these types. If there
# is none, the partition has no such function, and the call is never made.
def assume_rest(program):
    rest = functions_left(program)
    own = set()
    for function in rest:
        if not program.source_of(function).startswith(KNOWN):
            own.add(function)
    for call in program.from_partition:
        call.targets = own
        call.is_assumed = True

    calls = []
    others = []
    for call in program.unknown:
        if call.source.startswith(KNOWN):
            others.append(call)
        else:
            calls.append(call)
    if len(calls) == 0 or len(rest) == 0:
        return

    for call in calls:
        call.targets = rest
    # Does a way lead from these functions to one that has such a call?
    reached = functions_reached(program, rest)
    for call in calls:
        if call.function in reached:
            for other in calls:
                other.targets = set()
            return

    for call in calls:
        call.is_assumed = True
    program.unknown = others


# Returns some functions and all that they lead to.
def functions_reached(program, functions):
    reached = set()
    waiting = list(functions)
    while len(waiting) > 0:
        function = waiting.pop()
        if function not in reached:
            reached.add(function)
            for n in program.frames[function].calls:
                waiting.extend(program.calls[function, n].targets)
    return reached


# ----------------------------------------------------------------------------
# What isn't as it should be
# ----------------------------------------------------------------------------

# Returns the messages about what keeps the need of the stacks from being right.
def problems_of(program):
    messages = []
    for function in program.frames:
        frame = program.frames[function]
        source = program.source_of(function)
        name = '%s() (%s): ' % (function.name, source)
        for problem in frame.problems:
            messages.append(name + problem)
        # The routines of assembly files may do more than functions of C.
        if source.endswith('.S'):
            continue
        if frame.switch is not None or len(frame.exits) > 0:
            messages.append(name + 'it leaves its stack')
        for instruction in function.code:
            if instruction.address not in frame.depths:
                messages.append(name + 'nothing leads to its instruction at '
                                '0x%x' % instruction.address)
                # One message is enough.
                break

    for call in program.unknown:
        if call.source.startswith(KNOWN):
            messages.append('%s() (%s:%d): the functions that it calls through '
                            'a pointer are not known (POINTERS in '
                            'misc/scripts/stack_usage/calls.py)'
                            % (call.function.name, call.source,
                               call.instruction.line))
    return messages


# Returns the messages about the functions of C whose address is taken, though
# no call through a pointer leads to them. Such a call would be missing.
def functions_not_called(program):
    called = targets_of(calls_with_pointer(program))
    for call in calls_to(program, START_CALLS):
        called.update(functions_given(program, call))

    messages = []
    for function in program.taken - called:
        source = program.source_of(function)
        if not source.endswith('.S') and function.name not in NOT_CALLED:
            messages.append('the address of %s() (%s) is taken, but no call '
                            'through a pointer is known that leads to it '
                            '(POINTERS in misc/scripts/stack_usage/calls.py)'
                            % (function.name, source))
    return sorted(messages)


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
