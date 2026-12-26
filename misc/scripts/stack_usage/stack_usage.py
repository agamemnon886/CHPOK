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
# Works out how much of its stacks an image (pok.elf, part.elf, hv.elf) needs in
# the worst case, and compares it with their sizes. It reads the machine code:
#
# 1. It follows the stack pointer through every path of each function (class
#    Frame). So it knows how deep the stack is at each call, in assembly too.
# 2. It finds out which functions each call may lead to (class Program). For a
#    call through a pointer, these are the functions that the callers give as an
#    argument, or those that a table of operations holds (POINTERS).
# 3. It looks for the deepest way down from each function that starts on a stack
#    (KERNEL_STACKS, HYPERVISOR_STACKS), with the interrupts that come on top.
#
# A way that leads back to a function on it has no bound. The scheduler has such
# ways, which the state of the partition rules out: class Kernel says why. Any
# other one is an error.
#
# Not counted are an exception in the kernel itself, which stops the system, and
# a stop of GDB in the kernel.
#
# make stack-report runs it. To run it by hand, see
# misc/scripts/stack_usage/stack_usage.py --help.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the images are in build/ and are
# linked in the top-level directory; moved from misc/stack_usage.py; the
# directories of the new source tree; the scripts are in directories by their
# purpose, and leave no compiled scripts (__pycache__) there.

import bisect
import collections
import os
import re
import shutil
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from check_image import elfcheck

# The report of an image.
REPORT_SUFFIX = '.stack'

KERNEL, PARTITION, HYPERVISOR = 'pok.elf', 'part.elf', 'hv.elf'


class StackError(Exception):
    """A stack whose size or whose code can't be found."""


# How the instructions of a processor change the stack pointer. The depth of the
# stack is counted from the place of the stack pointer at the first instruction
# of a function; the base is the depth that the frame pointer stands for (None:
# it isn't a place in this stack). The functions step_...() return the depth and
# the base after an instruction and the greatest depth that it uses; or None for
# an instruction that sets the stack pointer to a place that isn't in this
# stack.

NUMBER = r'(-?0x[0-9a-f]+|-?\d+)'


def number(text):
    """A number of an instruction, which may be written without its sign."""
    value = int(text, 0)
    return value - (1 << 64) if value >= 1 << 63 else value


PUSH_X86 = re.compile(r'(push|pop)f?([ql])\b')
MOVE_X86 = re.compile(r'(sub|add)[ql] \$%s, %%[re]sp' % NUMBER)
SETS_X86 = re.compile(r'(?!cmp|test).*, %[re]?sp')
BELOW_X86 = re.compile(r'(-0x[0-9a-f]+)\(%r(bp|sp)\b')


def step_x86_64(text, depth, base):
    """An instruction of x86_64."""
    part = PUSH_X86.match(text)
    if part is not None:
        size = 8 if part.group(2) == 'q' else 4
        if part.group(1) == 'push':
            return depth + size, base, depth + size
        return depth - size, None if text.endswith('%rbp') else base, depth
    part = MOVE_X86.fullmatch(text)
    if part is not None:
        size = number(part.group(2))
        after = depth + (size if part.group(1) == 'sub' else -size)
        return after, base, max(depth, after)
    if text == 'movq %rsp, %rbp':
        return depth, depth, depth
    if SETS_X86.fullmatch(text):
        return None
    # The code of a partition may use the 128 bytes below the stack pointer
    # without moving it (the red zone).
    deepest = depth
    for offset, register in BELOW_X86.findall(text):
        start = depth if register == 'sp' else base
        if start is not None:
            deepest = max(deepest, start - number(offset))
    return depth, None if text.endswith(', %rbp') else base, deepest


MOVE_ARM = re.compile(r'(sub|add) sp, (sp|x29), #%s(, lsl #12)?' % NUMBER)
BEFORE_ARM = re.compile(r'.*\[sp, #%s\]!' % NUMBER)
BEHIND_ARM = re.compile(r'.*\[sp\], #%s' % NUMBER)
FRAME_ARM = re.compile(r'(?:mov x29, sp|add x29, sp, #%s)' % NUMBER)
SETS_ARM = re.compile(r'\w+ sp, .*')


def step_arm64(text, depth, base):
    """An instruction of arm64."""
    after = depth
    part = MOVE_ARM.fullmatch(text)
    if part is not None:
        size = number(part.group(3)) << (12 if part.group(4) else 0)
        start = depth if part.group(2) == 'sp' else base
        if start is None:
            return None
        after = start + (size if part.group(1) == 'sub' else -size)
    elif BEFORE_ARM.fullmatch(text):
        after = depth - number(BEFORE_ARM.fullmatch(text).group(1))
    elif BEHIND_ARM.fullmatch(text):
        after = depth - number(BEHIND_ARM.fullmatch(text).group(1))
    elif FRAME_ARM.fullmatch(text):
        base = depth - number(FRAME_ARM.fullmatch(text).group(1) or '0')
    elif SETS_ARM.fullmatch(text):
        return None
    return after, base, max(depth, after)


# How a function finds the pointer that it calls. The forms of the instructions
# that move it (see Program.origins()):
#   call      a call through a pointer: a register, or a place in the memory;
#   load      a register gets the contents of a place in the memory;
#   store     a place in the memory gets a register;
#   copy      a register gets another one;
#   add       a register gets another one (or itself) and a number;
#   arguments the registers of the arguments;
#   frame     the registers whose places are the function's own.
Pointers = collections.namedtuple(
    'Pointers', 'call load store copy add arguments frame')
POINTERS_X86 = Pointers(
    call=re.compile(r'call[ql] \*(?:%(?P<register>\w+)|(?P<offset>-?0x\w+)?'
                    r'\(%(?P<base>\w+)\))'),
    load=re.compile(r'movq (?P<offset>-?0x\w+)?\(%(?P<base>\w+)\), '
                    r'%(?P<register>\w+)'),
    store=re.compile(r'movq %(?P<register>\w+), (?P<offset>-?0x\w+)?'
                     r'\(%(?P<base>\w+)\)'),
    copy=re.compile(r'movq %(?P<source>\w+), %(?P<register>\w+)'),
    add=re.compile(r'addq \$(?P<offset>-?0x\w+), %(?P<source>\w+)|'
                   r'leaq (?P<place>-?0x\w+)\(%(?P<base>\w+)\), %\w+'),
    arguments=('rdi', 'rsi', 'rdx', 'rcx', 'r8', 'r9'),
    frame=('rbp', 'rsp'))
POINTERS_ARM = Pointers(
    call=re.compile(r'blr (?P<register>x\d+)'),
    load=re.compile(r'ldu?r (?P<register>x\d+), '
                    r'\[(?P<base>\w+)(?:, #(?P<offset>-?0x\w+))?\]'),
    store=re.compile(r'stu?r (?P<register>x\d+), '
                     r'\[(?P<base>\w+)(?:, #(?P<offset>-?0x\w+))?\]'),
    copy=re.compile(r'mov (?P<register>x\d+), (?P<source>x\d+)'),
    add=re.compile(r'add x\d+, (?P<source>x\d+), #(?P<offset>0x\w+)'),
    arguments=tuple('x%d' % i for i in range(8)),
    frame=('x29', 'sp'))

# What the analysis has to know about a processor.
#   step       see above;
#   pointers   see above;
#   returns    the bytes that a call puts on the stack, by its first letters;
#   ends       the instructions after which the next one doesn't follow: those
#              of a return, and those that stop the code (the checks of
#              SANITIZE=1);
#   goes_on    a jump that is always taken;
#   writes     the pattern of an instruction that writes a register, or a part
#              of it, by the name of the register;
#   argument   the first argument of a call gets a number;
#   interrupt  the bytes that the processor itself puts on the stack for an
#              interrupt of the kernel or of the hypervisor: on x86_64, five
#              words, after it has rounded the stack pointer down to 16 bytes;
#   entry      the same for an entry from a partition, whose stack is empty.
Processor = collections.namedtuple(
    'Processor', 'step pointers returns ends goes_on writes argument '
                 'interrupt entry')


def writes_x86_64(register):
    """The last operand of an instruction is the one that it writes."""
    part = register[1:]
    names = ({register, part, 'e' + part, part[0] + 'l', part[0] + 'h',
              part + 'l'} if register.isalpha() else
             {register + size for size in ('', 'd', 'w', 'b')})
    return re.compile(r'(?!cmp|test|push|call).*%%(%s)' % '|'.join(names))


def writes_arm64(register):
    """The first operand is the one that an instruction writes, but for those
    that compare, jump or store; a load may have two."""
    return re.compile(r'(ldn?p \w+, |(?!cmp|cmn|ccm|tst|cbn?z|tbn?z|bl?r?\b|'
                      r'msr|prfm|st(?!l?x))\w+ )[xw]%s\b.*' % register[1:])


PROCESSORS = {
    elfcheck.EM_X86_64: Processor(
        step=step_x86_64, pointers=POINTERS_X86,
        returns={'callq': 8, 'calll': 4},
        ends=re.compile(r'(ret|iret|ud1|ud2)'),
        goes_on=re.compile(r'l?jmp'),
        writes=writes_x86_64,
        argument=re.compile(r'movl \$%s, %%edi' % NUMBER),
        interrupt=48, entry=40),
    elfcheck.EM_AARCH64: Processor(
        step=step_arm64, pointers=POINTERS_ARM,
        returns={'bl': 0, 'blr': 0},
        ends=re.compile(r'(ret|eret|brk|udf)\b'),
        goes_on=re.compile(r'(b|br) '),
        writes=writes_arm64,
        argument=re.compile(r'mov w0, #%s' % NUMBER),
        interrupt=0, entry=0),
}


class Frame:
    """What a function does with the stack by itself: the greatest depth
    (deepest), the depth of each of its calls behind the return address (calls,
    by the index of the instruction), and the places outside the function that
    it goes on at (exits, as (address, depth): in assembly). It is walked
    through from its first instruction, or from another one."""

    def __init__(self, image, function, start=None):
        self.function = function
        self.deepest = 0
        self.calls = {}
        self.exits = []
        # The instruction that sets the stack pointer to another stack.
        self.switch = None
        self.problems = []
        self.reached = {}
        machine = image.machine
        processor = PROCESSORS[image.elf.machine]
        places = {i.address: n for n, i in enumerate(function.code)}
        waiting = [(function.start if start is None else start, 0, None)]
        while waiting:
            address, depth, base = waiting.pop()
            if address in self.reached:
                if self.reached[address] != depth:
                    self.problems.append(
                        '0x%x is reached with two depths of the stack'
                        % address)
                continue
            if address not in places:
                self.exits.append((address, depth))
                continue
            self.reached[address] = depth
            place = places[address]
            text = function.code[place].text
            after = (function.code[place + 1].address
                     if place + 1 < len(function.code) else function.end)
            name = text.split()[0]
            if name in processor.returns:
                depth += processor.returns[name]
                self.calls[place] = depth
                self.deepest = max(self.deepest, depth)
                waiting.append((after, depth - processor.returns[name], base))
                continue
            if processor.ends.match(text):
                self.deepest = max(self.deepest, depth)
                continue
            target = function.code[place].target
            if machine.jump.match(text) and target is not None:
                waiting.append((target, depth, base))
            if processor.goes_on.match(text):
                # A jump through a pointer goes on in the function
                # (elfcheck.INDIRECT_JUMPS).
                if target is None and not text.startswith('ljmp'):
                    waiting.append((after, depth, base))
                continue
            step = processor.step(text, depth, base)
            if step is None:
                self.switch = place
                continue
            depth, base, deepest = step
            self.deepest = max(self.deepest, deepest)
            waiting.append((after, depth, base))


# Where a call through a pointer finds its functions, if the pointer was stored
# before. (A pointer that a function has got as an argument needs no entry: its
# callers show the functions.)
#   Given   the calls of these functions have them as an argument;
#   Held    objects with these names hold them, at the place that the call reads
#           (each: anywhere, for a table with many of them).
Given = collections.namedtuple('Given', 'functions')
Held = collections.namedtuple('Held', 'objects each')

# The operations of a partition (pok_part_ops_t, pok_part_sched_ops_t): those of
# the ARINC 653 partitions, the idle partition, the monitor and the GDB server.
PARTITION_OPERATIONS = Held(
    r'pok_partition_arinc_init\.arinc_ops|partition_idle_operations|'
    r'pok_monitor_thread_init\.monitor_operations|'
    r'pok_gdb_thread_init\.gdb_operations', False)
SCHEDULER_OPERATIONS = Held(
    r'pok_partition_arinc_init\.arinc_sched_ops|partition_sched_ops_kernel',
    False)
# The consoles of a board (jet_iostream_t).
CONSOLES = Held(r'\w+_stream_\w+', False)

# By the source of the function that has the call, and its name.
POINTERS = {
    'jetos/kernel/core/format.c': {
        # The function that writes the output, and its argument.
        'put': Given(('jet_format',))},
    'jetos/libs/libc/stdio/format.c': {
        '__libc_format_put': Given(('__libc_format',))},
    'jetos/libs/libc/stdlib/qsort.c': {
        'compare': Given(('qsort', 'qsort_r'))},
    'jetos/kernel/core/cons.c': {
        'iostream_init': CONSOLES,
        'jet_console_read_common': CONSOLES,
        'jet_console_write_common': CONSOLES},
    'jetos/kernel/core/delayed_event.c': {
        'delayed_event_queue_check': Given(('delayed_event_add',))},
    'jetos/kernel/core/thread_internal.c': {
        'thread_process_delayed_event': Given(('thread_delay_event',))},
    'jetos/kernel/core/error.c': {
        'pok_raise_error': PARTITION_OPERATIONS},
    'jetos/kernel/core/sched.c': {
        'start_partition': PARTITION_OPERATIONS,
        'pok_preemption_enable': SCHEDULER_OPERATIONS,
        'pok_sched_on_time_changed': SCHEDULER_OPERATIONS,
        'pok_partition_return_user_common': SCHEDULER_OPERATIONS},
    'jetos/kernel/core/partition_arinc.c': {
        # An argument that its caller has got as an argument, too.
        'arinc_thread_write_str': Given(('pok_sched_arinc_get_thread_info',))},
    'jetos/kernel/debug/gdbserver.c': {
        'gdb_process_threads': SCHEDULER_OPERATIONS,
        'gdb_process_current_tid': SCHEDULER_OPERATIONS,
        'gdb_thread_get_current': SCHEDULER_OPERATIONS,
        'gdb_thread_find': SCHEDULER_OPERATIONS,
        'gdb_thread_regs': SCHEDULER_OPERATIONS,
        'gdb_thread_fp': SCHEDULER_OPERATIONS,
        'gdb_cmd_thread_extra_info': SCHEDULER_OPERATIONS},
    'jetos/kernel/debug/monitor.c': {
        'runcmd': Held(r'commands', True)},
}

# The routine that starts the code of a stack: it calls the function that these
# routines have as an argument, on the stack that they have as another one.
STARTER = 'ja_kernel_thread'
START_CALLS = ('ja_context_init', 'ja_context_restart',
               'ja_context_restart_and_save')

# A C function whose address is only looked at: GDB sets a breakpoint there.
NOT_CALLED = ('pok_trap',)

# A pointer that a function has got as an argument.
ARGUMENT = 'argument'

# The directories whose calls through a pointer must be known. Those of the
# other code of a partition may stay unknown.
KNOWN = ('jetos/kernel/', 'jetos/csps/', 'jetos/bsps/', 'jetos/libs/',
         'hypervisor/')


class Program:
    """The functions of an image with their frames (frames), and the functions
    that each call may lead to (targets, by the function and the index of the
    instruction)."""

    def __init__(self, image):
        self.image = image
        self.processor = PROCESSORS[image.elf.machine]
        self.frames = {f: Frame(image, f) for f in image.functions}
        # What the routines that set the stack pointer do behind it.
        self.behind = {
            f: Frame(image, f, f.code[frame.switch + 1].address)
            for f, frame in self.frames.items() if frame.switch is not None}
        self.names = collections.defaultdict(list)
        for function in image.functions:
            self.names[function.name].append(function)
        # The functions whose address the data holds, by the place; and those
        # whose address an instruction has, by the function and its index.
        self.held = {}
        self.addresses = {}
        self.read_addresses()
        # All functions whose address is taken.
        self.taken = {*self.held.values(), *self.addresses.values()}
        # The functions that a call has as arguments (see given()).
        self.arguments = {}
        self.targets = {}
        # The calls through a pointer whose functions can't be told.
        self.unknown = []
        self.find_targets()

    def read_addresses(self):
        """Finds the places where the address of a function is taken."""
        machine = self.image.machine
        for address, target in self.image.references:
            function = self.image.function_at(target)
            if function is None or function.start != target:
                continue
            origin = self.image.function_at(address)
            if origin is None:
                self.held[address] = function
                continue
            place = bisect.bisect_right(
                [i.address for i in origin.code], address) - 1
            text = origin.code[place].text
            if not (machine.call.match(text) or machine.jump.match(text)):
                self.addresses[origin, place] = function

    def find_targets(self):
        """Finds the functions that each call may lead to."""
        arguments = []
        for function, place in [
                (f, p) for frames in (self.frames, self.behind)
                for f, frame in frames.items() for p in frame.calls]:
            target = function.code[place].target
            if target is not None:
                self.targets[function, place] = {
                    self.image.function_at(target)}
                continue
            self.targets[function, place] = set()
            if function.name == STARTER:
                continue
            entry = POINTERS.get(self.source(function), {}).get(function.name)
            form = self.processor.pointers.call.fullmatch(
                function.code[place].text)
            origins = ({None} if form is None else
                       self.origins(function, place, form.groupdict()))
            if entry is None and origins == {ARGUMENT}:
                entry = Given((function.name,))
            if isinstance(entry, Given):
                arguments.append((function, place, entry.functions))
                continue
            if all(isinstance(o, elfcheck.Function) for o in origins):
                self.targets[function, place] = origins
            elif entry is not None and all(isinstance(o, int)
                                           for o in origins):
                held = [self.held_by(entry, o) for o in origins]
                if all(held):
                    self.targets[function, place] = set().union(*held)
            if not self.targets[function, place]:
                self.unknown.append((function, place))
        # A function may be given to one that is itself called through a
        # pointer: until nothing new is found.
        found = True
        while found:
            found = False
            for function, place, names in arguments:
                given = self.given_to(names)
                if not given <= self.targets[function, place]:
                    self.targets[function, place] |= given
                    found = True
        for function, place, names in arguments:
            # A caller may give something else than a function: a variable.
            if any(not self.given(call) for call in self.calls_of(names)):
                self.targets[function, place] = set()
            if not self.targets[function, place]:
                self.unknown.append((function, place))
        self.assume()

    def assume(self):
        """A call of the partition's own code that takes its pointer from
        anywhere (assumed): it may lead to each function whose address is taken
        and that no known call explains. If one of them leads back to such a
        call, this doesn't help: the calls stay unknown."""
        self.assumed = [(f, p) for f, p in self.unknown
                        if not self.source(f).startswith(KNOWN)]
        rest = self.taken - self.called_through_pointers()
        for call in self.assumed:
            self.targets[call] = rest
        reached, waiting = set(), list(rest)
        while waiting:
            function = waiting.pop()
            if function not in reached:
                reached.add(function)
                waiting += [t for place in self.frames[function].calls
                            for t in self.targets[function, place]]
        if not rest or any(f in reached for f, _ in self.assumed):
            for call in self.assumed:
                self.targets[call] = set()
            self.assumed = []
        self.unknown = [c for c in self.unknown if c not in self.assumed]

    def called_through_pointers(self):
        """The functions that the calls through a pointer may lead to."""
        return set().union(*(t for (f, p), t in self.targets.items()
                             if f.code[p].target is None))

    def calls_of(self, names):
        """The calls that may lead to functions with some names."""
        return [call for call, targets in self.targets.items()
                if any(t.name in names for t in targets)]

    def given(self, call):
        """The functions that a call has as arguments."""
        if call not in self.arguments:
            self.arguments[call] = {
                o for register in self.processor.pointers.arguments
                for o in self.origins(*call, {'register': register})
                if isinstance(o, elfcheck.Function)}
        return self.arguments[call]

    def given_to(self, names):
        """The functions that the calls of some functions have as arguments."""
        return set().union(*(self.given(c) for c in self.calls_of(names)))

    def held_by(self, entry, offset):
        """The functions that the objects of an entry of POINTERS hold."""
        found = set()
        for symbol in self.image.elf.symbols:
            if (symbol.type == elfcheck.STT_OBJECT
                    and re.fullmatch(entry.objects, symbol.name)):
                places = range(symbol.size) if entry.each else (offset,)
                found |= {self.held[symbol.value + p] for p in places
                          if p < symbol.size and symbol.value + p in self.held}
        return found

    def origins(self, function, place, part):
        """Where the value of a register or of a place in the memory (the parts
        of an instruction, see Pointers) comes from before an instruction, as a
        set: a function whose address it is, ARGUMENT for an argument of the
        function that has the instruction, the offset of a member of an object,
        or None if it can't be told. Without optimization, the code right before
        a call loads its pointer and its arguments, maybe from the frame, where
        all instructions count that put something into the same place."""
        forms = self.processor.pointers
        found, seen = set(), set()
        waiting = [(place, part)]
        while waiting:
            place, part = waiting.pop()
            register = part.get('register')
            if register is None:
                # A place in the memory: of an object, or of the frame.
                if part['base'] not in forms.frame:
                    found.add(number(part.get('offset') or '0')
                              + self.added(function, place, part['base']))
                    continue
                if (part['base'], part.get('offset')) in seen:
                    continue
                seen.add((part['base'], part.get('offset')))
                stores = self.stores(function, part)
                waiting += [(n, {'register': s}) for n, s in stores]
                if not stores:
                    found.add(None)
                continue
            loaded = self.loaded(function, place, register)
            if isinstance(loaded, tuple):
                waiting.append(loaded)
            else:
                found.add(loaded)
        return found

    def stores(self, function, part):
        """The instructions that put a register into a place of the frame, as
        (index, register)."""
        stores = [(n, self.processor.pointers.store.fullmatch(i.text))
                  for n, i in enumerate(function.code)]
        return [(n, s.group('register')) for n, s in stores if s is not None
                and s.group('base') == part['base']
                and s.group('offset') == part.get('offset')]

    def written(self, function, place, register):
        """The last instruction before another one that writes a register, or
        None: after a call, nothing is left in it."""
        writes = self.processor.writes(register)
        for before in reversed(range(place)):
            text = function.code[before].text
            if writes.fullmatch(text):
                return before
            if text.split()[0] in self.processor.returns:
                return None
        return None

    def added(self, function, place, register):
        """The numbers that were added to the address in a register: the checks
        of SANITIZE=1 are made with the address of a member of an object."""
        forms, total, seen = self.processor.pointers, 0, set()
        while (place, register) not in seen:
            seen.add((place, register))
            place = self.written(function, place, register)
            if place is None:
                break
            text = function.code[place].text
            added = forms.add.fullmatch(text)
            copied, loaded = forms.copy.fullmatch(text), forms.load.fullmatch(
                text)
            if added is not None:
                part = added.groupdict()
                total += number(part['offset'] or part['place'])
                register = part['source'] or part['base']
            elif copied is not None:
                register = copied.group('source')
            elif loaded is not None and loaded.group('base') in forms.frame:
                stores = self.stores(function, loaded.groupdict())
                if len(stores) != 1:
                    break
                place, register = stores[0]
            else:
                break
        return total

    def loaded(self, function, place, register):
        """How a register gets its value before an instruction: the place of
        the instruction that loads it, with the parts of this instruction; or a
        function, ARGUMENT or None, as origins() has them."""
        forms = self.processor.pointers
        before = self.written(function, place, register)
        if before is None:
            # It has had its value since the start of the function.
            if register in forms.arguments and not any(
                    i.text.split()[0] in self.processor.returns
                    for i in function.code[:place]):
                return ARGUMENT
            return None
        if (function, before) in self.addresses:
            return self.addresses[function, before]
        text = function.code[before].text
        part = forms.load.fullmatch(text)
        if part is not None:
            part = part.groupdict()
            del part['register']
            return before, part
        part = forms.copy.fullmatch(text)
        if part is not None:
            return before, {'register': part.group('source')}
        return None

    def source(self, function):
        """The source of a function in the source tree."""
        return self.image.source_name(function.source) or ''

    def named(self, name):
        """The one function with a name."""
        if len(self.names[name]) != 1:
            raise StackError('%d functions are named %s()'
                             % (len(self.names[name]), name))
        return self.names[name][0]

    def problems(self):
        """What keeps the numbers from being right."""
        for function, frame in self.frames.items():
            name = '%s() (%s)' % (function.name, self.source(function))
            for problem in frame.problems:
                yield '%s: %s' % (name, problem)
            if self.source(function).endswith(elfcheck.ASSEMBLY):
                continue
            if frame.switch is not None or frame.exits:
                yield '%s: it leaves its stack' % name
            missing = [i for i in function.code
                       if i.address not in frame.reached]
            if missing:
                yield ('%s: nothing leads to its instruction at 0x%x'
                       % (name, missing[0].address))
        for function, place in self.unknown:
            source = self.source(function)
            if source.startswith(KNOWN):
                yield ('%s() (%s:%d): the functions that it calls through a '
                       'pointer are not known (POINTERS in '
                       'misc/scripts/stack_usage/stack_usage.py)'
                       % (function.name, source, function.code[place].line))


# The deepest way down from a function: the bytes that it needs, and its steps.
# A step has a function, or a text for what the processor does; the bytes that
# it uses before the next step; and the line of the call that leads there, or
# None for the last function.
Way = collections.namedtuple('Way', 'bytes steps')
Step = collections.namedtuple('Step', 'function bytes line')


# The state of the code of a partition: nothing has to be known about it.
NOTHING = ''


class Analysis:
    """Looks for the deepest ways in a program. A state says what is known
    about the code that runs (see Kernel)."""

    def __init__(self, program):
        self.program = program
        self.processor = program.processor
        self.ways = {}
        # The functions that lead back to themselves, as texts.
        self.cycles = []

    def enter(self, state, caller, callee, pointer):
        """The state in a function that another one calls, through a pointer or
        not; or None if the call isn't made in the state of the caller."""
        return state

    def on_top(self, state):
        """What an interrupt needs on top of the code in a state."""
        return Way(0, [])

    def calls(self, function):
        """The calls of a function, as (function that is called, depth, line,
        through a pointer)."""
        frame = self.program.frames[function]
        for place, depth in frame.calls.items():
            call = function.code[place]
            for target in self.program.targets[function, place]:
                yield target, depth, call.line, call.target is None
        for address, depth in frame.exits:
            target = self.program.image.function_at(address)
            if target is not None:
                yield target, depth, function.code[-1].line, False

    def way(self, function, state, above=()):
        """The deepest way down from a function in a state."""
        here = function, state
        if here in self.ways:
            return self.ways[here]
        if here in above:
            names = [f.name + '()' for f, _ in above[above.index(here):]]
            self.cycles.append(' > '.join(names + [names[0]]))
            return Way(0, [])
        top = self.on_top(state)
        own = self.program.frames[function].deepest
        best = Way(own + top.bytes, [Step(function, own, None)] + top.steps)
        for target, depth, line, pointer in self.calls(function):
            entered = self.enter(state, function.name, target.name, pointer)
            if entered is None:
                continue
            below = self.way(target, entered, above + (here,))
            if depth + below.bytes > best.bytes:
                best = Way(depth + below.bytes,
                           [Step(function, depth, line)] + below.steps)
        self.ways[here] = best
        return best

    def start_of(self, name, state, pushed):
        """The same as start() for the function with a name, or None if the
        image doesn't have it."""
        if name not in self.program.names:
            return None
        return self.start(self.program.named(name), state, pushed)

    def start(self, function, state, pushed):
        """The deepest way from a function that starts on a stack on which some
        bytes are already. A routine that sets the stack pointer itself starts
        behind this instruction."""
        if function in self.program.behind:
            self.program.frames[function] = self.program.behind[function]
        way = self.way(function, state)
        steps = [Step('(the return address, or what the processor saves)',
                      pushed, None)] if pushed else []
        return Way(pushed + way.bytes, steps + way.steps)


# The state of the kernel on a way down.
#   locked   the local preemption of the partition is disabled
#            (preempt_local_disabled is set);
#   masked   the interrupts are off;
#   timer    the code runs in the handler of an interrupt of the timer.
State = collections.namedtuple('State', 'locked masked timer')

# What the state means for the calls of the kernel. An interrupt uses the stack
# of the code that it interrupts, and the scheduler, which it calls, calls
# functions that it is called from. Neither goes on without end:
#
# While the local preemption is disabled, neither of these calls is made: the
# caller looks at preempt_local_disabled first (jetos/kernel/core/sched.c,
# error_arinc.c). EVENT stands for the call of on_event().
EVENT = 'on_event'
NOT_LOCKED = {
    ('pok_preemption_enable', EVENT),
    ('pok_sched_on_time_changed', EVENT),
    ('pok_thread_emit_os_error', 'pok_preemption_local_enable'),
}
# They disable the local preemption before they call on_event(), and enable the
# interrupts.
EVENT_CALLERS = ('pok_preemption_enable', 'pok_sched_on_time_changed',
                 'pok_partition_return_user_common')
# The scheduler of a partition is called with the local preemption disabled. In
# pok_partition_restart(), pok_preemption_enable() doesn't get to on_event():
# the partition has no context any more, so pok_sched() starts it anew.
LOCKED = ('sched_arinc', 'pok_partition_restart')
# It enables the local preemption for the time of its call through a pointer.
UNLOCKS = 'pok_raise_error'
# They turn the interrupts off before their other calls: printf() until it
# returns, the others stop the system.
MASKING = ('printf', 'pok_fatal', 'pok_assertion_fail')
# On x86_64, one function handles all interrupts, exceptions and system calls.
# These are its calls for an interrupt of the timer, and those for the others.
HANDLER = 'ja_interrupt_handler'
TIMER_CALLS = ('ja_bsp_process_timer',)
OTHER_CALLS = ('process_syscall', 'process_exception', 'ja_gdb_trap')
# It turns the interrupts on. In the handler of an interrupt, only EVENT_CALLERS
# may do it. RESTORE calls it only if they were on.
ENABLE = 'ja_preempt_enable'
RESTORE = ('printf', 'buf_flush')

# The entry of an interrupt of the timer from the kernel, the only one that does
# more than return, and those from a partition: that of the timer, and that of
# the system calls and exceptions.
INTERRUPTS = {elfcheck.EM_X86_64: 'ja_interrupt_stub_32',
              elfcheck.EM_AARCH64: 'el1_irq'}
ENTRIES = {elfcheck.EM_X86_64: ('ja_interrupt_stub_32',
                                'ja_interrupt_stub_syscall'),
           elfcheck.EM_AARCH64: ('el0_irq', 'el0_sync')}


class Kernel(Analysis):
    """The deepest ways in the kernel, with the interrupts on top."""

    def __init__(self, program):
        super().__init__(program)
        # The names of the rules above must be those of functions of one source
        # each (a static inline function of a header is there many times).
        rules = {n for pair in NOT_LOCKED for n in pair} - {EVENT} | {
            UNLOCKS, ENABLE, *EVENT_CALLERS, *LOCKED, *MASKING, *RESTORE}
        if HANDLER in program.names:
            rules |= {*TIMER_CALLS, *OTHER_CALLS}
        self.wrong = {
            'a rule of class Kernel (misc/scripts/stack_usage/stack_usage.py) '
            'is for %s(), and %d sources have such a function'
            % (n, len(sources))
            for n in rules
            for sources in [{program.source(f) for f in program.names[n]}]
            if len(sources) != 1}

    def enter(self, state, caller, callee, pointer):
        if caller in EVENT_CALLERS and pointer:
            if state.locked and (caller, EVENT) in NOT_LOCKED:
                return None
            return State(locked=True, masked=False, timer=False)
        if state.locked and (caller, callee) in NOT_LOCKED:
            return None
        if caller == HANDLER and callee in (
                OTHER_CALLS if state.timer else TIMER_CALLS):
            return None
        if (state.masked and callee == ENABLE
                and caller not in EVENT_CALLERS + RESTORE):
            self.wrong.add('%s() turns the interrupts on in the handler of an '
                           'interrupt or before the first partition starts'
                           % caller)
        if caller == UNLOCKS and pointer:
            state = state._replace(locked=False)
        if callee in LOCKED:
            state = state._replace(locked=True)
        if caller in MASKING:
            state = state._replace(masked=True)
        return state

    def on_top(self, state):
        if state.masked:
            return Way(0, [])
        machine = self.program.image.elf.machine
        entry = self.program.named(INTERRUPTS[machine])
        way = self.way(entry, State(state.locked, True, True))
        pushed = self.processor.interrupt
        return Way(pushed + way.bytes,
                   [Step('(an interrupt)', pushed, None)] + way.steps)


class Hypervisor(Analysis):
    """The deepest ways in the hypervisor, with an interrupt or a fault on top.
    The state is True where none can come: in its handler."""

    ENTRY = {elfcheck.EM_X86_64: 'hv_isr_stubs',
             elfcheck.EM_AARCH64: 'hv_el2_vectors'}

    def on_top(self, state):
        if state:
            return Way(0, [])
        machine = self.program.image.elf.machine
        way = self.way(self.program.named(self.ENTRY[machine]), True)
        pushed = self.processor.interrupt
        return Way(pushed + way.bytes,
                   [Step('(an interrupt or a fault)', pushed, None)] +
                   way.steps)


# The stacks of the kernel but that of the boot: what they are for, the
# functions that allocate them, and those that START_CALLS start on them.
KERNEL_STACKS = (
    ('the idle state of a paused partition',
     ('pok_sched_start',), ('idle_function',)),
    ('a partition, the monitor, the GDB server',
     ('pok_partition_arinc_init', 'pok_sched_init', 'pok_monitor_thread_init',
      'pok_gdb_thread_init'),
     ('start_partition', 'do_nothing_func', 'idle_func')),
    ('a process', ('thread_init',), ('thread_start_func',)),
)
PROCESS = 'a process'
# Their size is the argument of this function, which keeps the last two words of
# a stack for itself (jetos/csps/common/src/alloc.c).
ALLOCATE = 'pok_stack_alloc'
ALLOCATE_KEEPS = 16

# The other stacks: what they are for, the routines that set the stack pointer
# to them, and the macro of their size, with its header. The interrupts are off
# (masked) in the kernel until the first partition starts, and in the hypervisor
# until a CPU is in 64-bit mode.
Fixed = collections.namedtuple('Fixed', 'use routines header macro masked')
KERNEL_HEADER = 'jetos/kernel/include/asp/stack.h'
BOOT_STACKS = {
    elfcheck.EM_X86_64: Fixed(
        'the boot', ('_core_entry', 'long_mode_entry'), KERNEL_HEADER,
        'JA_BOOT_STACK_SIZE', True),
    elfcheck.EM_AARCH64: Fixed(
        'the boot', ('el1_entry',), KERNEL_HEADER, 'JA_BOOT_STACK_SIZE', True),
}
HV_HEADER = 'hypervisor/include/hv/hv.h'
HYPERVISOR_STACKS = {
    elfcheck.EM_X86_64: (
        Fixed('CPU 0', ('hv_entry32', 'boot_entry64'), HV_HEADER,
              'HV_CPU_STACK_SIZE', False),
        Fixed('another CPU', ('ap_entry64',), HV_HEADER, 'HV_CPU_STACK_SIZE',
              False),
        Fixed('another CPU until it is in 64-bit mode', ('ap_protected_mode',),
              'hypervisor/csps/x86_64/include/arch/internal.h',
              'HV_AP_STACK_SIZE', True)),
    elfcheck.EM_AARCH64: (
        Fixed('CPU 0', ('hv_entry',), HV_HEADER, 'HV_CPU_STACK_SIZE', False),
        Fixed('another CPU', ('hv_secondary_entry',), HV_HEADER,
              'HV_CPU_STACK_SIZE', False)),
}
# The size of the stack of the main process of a partition.
MAIN_STACK = ('misc/templates/deployment_kernel.tpl',
              re.compile(r'\.main_user_stack_size = (\d+)'))

# A stack of an image: what it is for, its size in bytes (None: the partition
# gives it to CREATE_PROCESS), and the deepest way on it.
Stack = collections.namedtuple('Stack', 'use size way')


def size_in(root, header, pattern):
    """The size that a file of the source tree gives."""
    with open(os.path.join(root, header), encoding='utf-8') as f:
        found = re.search(pattern, f.read())
    if found is None:
        raise StackError('%s has no size of a stack' % header)
    return int(found.group(1), 0)


def macro_in(root, header, macro):
    """The value of a macro of a header."""
    return size_in(root, header,
                   r'#define %s\s+(0x[0-9a-fA-F]+|\d+)' % macro)


def allocated(program, name):
    """The size of the stack that a function allocates."""
    function = program.named(name)
    for place in program.frames[function].calls:
        if program.named(ALLOCATE) in program.targets[function, place]:
            for i in reversed(function.code[:place]):
                size = program.processor.argument.fullmatch(i.text)
                if size is not None:
                    return int(size.group(1), 0) - ALLOCATE_KEEPS
    raise StackError('%s() allocates no stack' % name)


def deepest(ways):
    """The deepest one of some ways; those of functions that the image doesn't
    have are None."""
    return max((w for w in ways if w is not None), key=lambda w: w.bytes)


def kernel_stacks(program, analysis):
    """The stacks of the kernel."""
    machine = program.image.elf.machine
    returns = max(program.processor.returns.values())
    anything = State(locked=False, masked=False, timer=False)
    boot = BOOT_STACKS[machine]
    yield Stack(boot.use, macro_in(program.image.root, boot.header, boot.macro),
                deepest(analysis.start_of(r, State(False, boot.masked, False),
                                          0) for r in boot.routines))
    started = {f.name for f in program.given_to(START_CALLS)}
    for use, allocators, starts in KERNEL_STACKS:
        ways = [analysis.start_of(s, anything, returns) for s in starts]
        if use == PROCESS:
            timer, others = ENTRIES[machine]
            entry = program.processor.entry
            ways += [analysis.start_of(timer, State(False, True, True), entry),
                     analysis.start_of(others, anything, entry)]
        yield Stack(use, min(allocated(program, a) for a in allocators),
                    deepest(ways))
        started -= set(starts)
    if started:
        raise StackError('no stack of KERNEL_STACKS '
                         '(misc/scripts/stack_usage/stack_usage.py) has %s()'
                         % '(), '.join(sorted(started)))


def hypervisor_stacks(program, analysis):
    """The stacks of the hypervisor."""
    for use, routines, header, macro, masked in HYPERVISOR_STACKS[
            program.image.elf.machine]:
        yield Stack(use, macro_in(program.image.root, header, macro),
                    deepest(analysis.start_of(r, masked, 0) for r in routines))


def partition_stacks(program, analysis):
    """The stacks of the processes of a partition: that of the main process,
    and one for each function of the partition's own code that a process may
    start in, as its address is taken."""
    returns = max(program.processor.returns.values())
    entry = program.image.function_at(program.image.elf.entry)
    yield Stack('the main process', size_in(program.image.root, *MAIN_STACK),
                analysis.start(entry, NOTHING, returns))
    known = set().union(*(t for (f, p), t in program.targets.items()
                          if f.code[p].target is None
                          and (f, p) not in program.assumed))
    for function in sorted(program.taken - known, key=lambda f: f.name):
        if not program.source(function).startswith(KNOWN):
            yield Stack('a process, if it starts in %s()' % function.name, None,
                        analysis.start(function, NOTHING, returns))


def not_reached(program):
    """The functions of C whose address is taken, though no call through a
    pointer leads to them."""
    called = program.called_through_pointers() | program.given_to(START_CALLS)
    for function in program.taken - called:
        source = program.source(function)
        if (not source.endswith(elfcheck.ASSEMBLY)
                and function.name not in NOT_CALLED):
            yield ('the address of %s() (%s) is taken, but no call through a '
                   'pointer is known that leads to it (POINTERS in '
                   'misc/scripts/stack_usage/stack_usage.py)'
                   % (function.name, source))


class Result:
    """The stacks of an image, and what is wrong with them."""

    def __init__(self, path, root, mapped_root):
        self.image = elfcheck.Image(path, root, mapped_root)
        self.name = elfcheck.image_name(self.image)
        self.kind = os.path.basename(path)
        self.program = Program(self.image)
        kinds = {KERNEL: (Kernel, kernel_stacks),
                 HYPERVISOR: (Hypervisor, hypervisor_stacks),
                 PARTITION: (Analysis, partition_stacks)}
        if self.kind not in kinds:
            raise StackError('it isn\'t %s, %s or %s'
                             % (KERNEL, PARTITION, HYPERVISOR))
        analysis, stacks = kinds[self.kind]
        self.analysis = analysis(self.program)
        self.messages = list(self.program.problems())
        self.stacks = list(stacks(self.program, self.analysis))
        if self.kind != PARTITION:
            self.messages += sorted(not_reached(self.program))
        if self.kind == KERNEL:
            self.messages += sorted(self.analysis.wrong)
        self.messages += ['the need of the stack has no bound: %s' % c
                          for c in sorted(set(self.analysis.cycles))]
        self.messages += [
            '%s needs %d bytes of its stack, which has %d'
            % (s.use, s.way.bytes, s.size) for s in self.stacks
            if s.size is not None and s.way.bytes > s.size]


REPORT = '''\
The stacks of {image}
(misc/scripts/stack_usage/stack_usage.py, see "The stacks" in README.md)

{stacks}
The deepest way on each stack

    Each line has the bytes of the stack that are used when the function calls
    the next one, and the line of this call. The last function of a way, and one
    that an interrupt comes in, calls none.
{ways}
Calls through a pointer
{pointers}
Every function

    "own" is what the function itself uses, "all" the same with the functions
    that it calls, without interrupts.

       own    all
{functions}'''


def table(stacks):
    """The lines of a table of stacks."""
    lines = ['%10s%10s%10s\n' % ('size', 'needed', 'left')]
    for use, size, way in stacks:
        if size is None:
            lines.append('%10s%10d%10s  %s\n' % ('', way.bytes, '', use))
        else:
            lines.append('%10d%10d%10d  %s\n'
                         % (size, way.bytes, size - way.bytes, use))
    return ''.join(lines)


def report(result):
    """The report about an image."""
    program = result.program
    ways, pointers, functions = [], [], []
    for use, _, way in result.stacks:
        ways.append('\n    %s\n' % use)
        used = 0
        for function, size, line in way.steps:
            used += size
            if isinstance(function, str):
                ways.append('    %6d  %s\n' % (used, function))
            else:
                ways.append('    %6d  %s(): %s:%d\n' % (
                    used, function.name, program.source(function),
                    line or function.code[0].line))
    for (function, place), targets in sorted(
            program.targets.items(), key=lambda t: (
                program.source(t[0][0]), t[0][0].code[t[0][1]].line)):
        if function.code[place].target is None and function.name != STARTER:
            pointers.append('\n    %s:%d: %s()%s\n' % (
                program.source(function), function.code[place].line,
                function.name, ', which may call any of these'
                if (function, place) in program.assumed else ''))
            pointers += ['        %s()\n' % name for name in sorted(
                t.name for t in targets)] or [
                    '        not known: what they need isn\'t counted\n']
    plain = Analysis(program)
    if result.kind == KERNEL:
        # With the interrupts off, but in the state of a system call.
        plain = result.analysis
        state = State(locked=False, masked=True, timer=False)
    else:
        state = True if result.kind == HYPERVISOR else NOTHING
        plain = result.analysis
    for function in sorted(program.frames, key=lambda f: (
            program.source(f), f.code[0].line if f.code else 0)):
        functions.append('%10d%7d  %s(): %s\n' % (
            program.frames[function].deepest,
            plain.way(function, state).bytes, function.name,
            program.source(function)))
    return REPORT.format(image=result.name, stacks=table(result.stacks),
                         ways=''.join(ways),
                         pointers=''.join(pointers) or '\n    None.\n',
                         functions=''.join(functions))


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
'''


# What the table of all images needs of one: its kind and name, its stacks
# without the steps of their ways, and whether some calls aren't counted.
Numbers = collections.namedtuple('Numbers', 'kind name stacks uncounted')


def numbers(result):
    """The numbers of an image, without the image itself."""
    return Numbers(result.kind, result.name,
                   [Stack(use, size, Way(way.bytes, ()))
                    for use, size, way in result.stacks],
                   bool(result.program.unknown))


def summary(results):
    """The table of the stacks of all images, from their numbers: for each use,
    the greatest need. For the partitions, it has the image."""
    lines = []
    for kind, title in ((KERNEL, 'The kernel'), (HYPERVISOR, 'The hypervisor'),
                        (PARTITION, 'The partitions')):
        of_kind = [r for r in results if r.kind == kind]
        most, uncounted = {}, []
        for result in of_kind:
            for stack in result.stacks:
                use = stack.use if stack.size is not None else None
                if use not in most or (stack.way.bytes
                                       > most[use].way.bytes):
                    name = stack.use
                    if kind == PARTITION:
                        # Its name is build/<board>/<directory>/part.elf.
                        name += ': ' + os.path.dirname(result.name).split(
                            os.sep, 2)[-1]
                    most[use] = Stack(name, stack.size, stack.way)
            if result.uncounted:
                uncounted.append(result.name)
        if most:
            lines.append('\n%s (%d image%s)\n%s' % (
                title, len(of_kind), '' if len(of_kind) == 1 else 's',
                table(most.values())))
        if uncounted:
            lines.append('Some calls through a pointer aren\'t counted, as it '
                         'isn\'t known what\nthey call (see the reports):\n' +
                         ''.join('    %s\n' % n for n in uncounted))
    return ''.join(lines)


def main(arguments):
    """Runs the script, as HELP says."""
    # toolchain.py imports elfcheck.
    from toolchain import toolchain
    if '-h' in arguments or '--help' in arguments:
        sys.stdout.write(HELP % toolchain.LLVM_VERSION)
        return 0
    if not arguments:
        sys.stderr.write(HELP % toolchain.LLVM_VERSION)
        return 2
    for tool in (elfcheck.OBJDUMP, elfcheck.SYMBOLIZER):
        if shutil.which(tool) is None:
            sys.stderr.write('stack_usage: %s isn\'t found: run it in the '
                             'build image\n' % tool)
            return 2
    results, status = [], 0
    paths = [os.path.abspath(a) for a in arguments]
    # Where the images were linked.
    os.chdir(toolchain.ROOT)
    for path in paths:
        try:
            result = Result(path, toolchain.ROOT, toolchain.MAPPED_ROOT)
        except (elfcheck.ImageError, OSError) as e:
            sys.stderr.write('%s: %s (if it is older than its objects, build '
                             'it again)\n' % (path, e))
            status = 1
            continue
        except StackError as e:
            sys.stderr.write('%s: %s\n' % (path, e))
            status = 1
            continue
        for message in result.messages:
            sys.stderr.write('%s: %s\n' % (path, message))
            status = 1
        with open(path + REPORT_SUFFIX, 'w', encoding='utf-8') as f:
            f.write(report(result))
        results.append(numbers(result))
    sys.stdout.write(summary(results))
    return status


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
