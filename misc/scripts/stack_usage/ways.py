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
# Finds the deepest way down from a function: through its calls, the calls of
# the functions that it calls, and so on. A way needs the bytes of the stack
# that all functions on it use together:
#
#   main() uses 24 bytes when it calls check()              24
#   check() uses 40 bytes when it calls printf()            64
#   printf() uses 120 bytes at its deepest place           184
#
# In the kernel and in the hypervisor, an interrupt comes on top: it uses the
# stack of the code that it interrupts. (The code of a partition isn't affected:
# an interrupt uses the stack of the kernel.)
#
# A way that leads back to a function on it has no bound. This is an error. But
# the scheduler of the kernel has such ways that are never taken, because the
# state of the partition rules them out. The class State has what is known about
# this state, and the class Kernel the facts about it.
#
# Not counted are an exception in the kernel itself, which stops the system, and
# a stop of GDB in the kernel.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in stack_usage.py; written
# anew in simple steps with comments, for readers who know C better than Python.
# If two ways need the same, it always takes the same one: the function with the
# lower address.

import os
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

HELP = '''\
Usage: misc/scripts/stack_usage/stack_usage.py uses this file; it isn't run by
itself.

It finds the way through the calls of an image that needs the most of a stack.

How to get the need of all stacks, from the top-level directory:

    make stack-report
'''

# The bytes that the processor itself puts on the stack for an interrupt of the
# kernel or of the hypervisor. On x86_64, these are five words, after it has
# rounded the stack pointer down to a multiple of 16. arm64 has registers for
# them.
INTERRUPT_SIZE = {
    elf_file.EM_X86_64: 48,
    elf_file.EM_AARCH64: 0,
}


# A step of a way.
class Step:
    def __init__(self, function, size, line):
        # The function; or a text, for what the processor itself does.
        self.function = function
        # The bytes that it uses when it calls the function of the next step or,
        # in the last step, at its deepest place.
        self.size = size
        # The line of the source with this call; None in the last step.
        self.line = line


# A way down.
class Way:
    def __init__(self, size, steps):
        self.size = size            # the bytes that it needs
        self.steps = steps          # its steps, from the top (class Step)


# A call of a function that a way can go through.
class Descent:
    def __init__(self, target, depth, line, has_pointer):
        self.target = target            # the function that it leads to
        self.depth = depth              # the depth of the stack during the call
        self.line = line                # its line of the source
        self.has_pointer = has_pointer  # whether it goes through a pointer


# What is known about the code that runs, at a place of a way. The hypervisor
# only uses the second member, and the partitions none.
class State:
    def __init__(self, locked, masked, timer):
        # The local preemption of the partition is disabled: its member
        # preempt_local_disabled is set (jetos/kernel/core/sched.c).
        self.locked = locked
        # No interrupt can come: they are off.
        self.masked = masked
        # The code runs in the handler of an interrupt of the timer.
        self.timer = timer


# Nothing is known. And the same, but without interrupts.
ANYTHING = State(False, False, False)
WITHOUT_INTERRUPTS = State(False, True, False)


# ----------------------------------------------------------------------------
# The search
# ----------------------------------------------------------------------------

# Looks for the deepest ways in a program. This class is for a partition. Kernel
# and Hypervisor below are the same with their own functions enter() and
# on_top(), like a structure of C whose pointers to functions have other values.
class Analysis:
    def __init__(self, program):
        self.program = program          # calls.py
        # The ways that are already known, by the function and its state.
        self.ways = {}
        # The ways that lead back to a function on them, as texts.
        self.cycles = []
        # The messages about the facts in this file that aren't true any more.
        self.wrong = set()

    # Returns the state in a function when another one calls it, or None if this
    # call isn't made in the state of the caller.
    #
    #   state          the state of the caller
    #   caller         the name of the function that has the call
    #   callee         the name of the function that it calls
    #   has_pointer    whether it calls it through a pointer
    def enter(self, state, caller, callee, has_pointer):
        return state

    # Returns what an interrupt needs on top of the code in a state (class Way).
    def on_top(self, state):
        return Way(0, [])

    # Returns the calls of a function (class Descent).
    def descents(self, function):
        frame = self.program.frames[function]
        found = []
        for n in frame.calls:
            call = self.program.calls[function, n]
            # A set has no order. Sorted, the functions always come in the same
            # one.
            for target in sorted(call.targets, key=start_of):
                found.append(Descent(target, frame.calls[n],
                                     call.instruction.line,
                                     call.has_pointer()))
        for address, depth in frame.exits:
            # A jump to another function.
            target = self.program.image.function_at(address)
            if target is not None:
                found.append(Descent(target, depth, function.code[-1].line,
                                     False))
        return found

    # Finds the deepest way down from a function. It calls itself for each
    # function that this one calls.
    #
    #   function    the function
    #   state       the state in which it is called
    #   above       the functions on the way that leads here, each with its
    #               state: the values "here" of the calls of way() above
    #   returns     the way (class Way)
    def way(self, function, state, above):
        here = (function, state.locked, state.masked, state.timer)
        if here in self.ways:
            return self.ways[here]
        if here in above:
            self.add_cycle(above[above.index(here):])
            return Way(0, [])

        # The function itself, with an interrupt at its deepest place.
        own = self.program.frames[function].deepest
        top = self.on_top(state)
        best = Way(own + top.size, [Step(function, own, None)] + top.steps)

        for descent in self.descents(function):
            below_state = self.enter(state, function.name, descent.target.name,
                                     descent.has_pointer)
            if below_state is None:
                continue
            below = self.way(descent.target, below_state, above + [here])
            if descent.depth + below.size > best.size:
                step = Step(function, descent.depth, descent.line)
                best = Way(descent.depth + below.size, [step] + below.steps)
        self.ways[here] = best
        return best

    # Notes that a way leads back to a function on it.
    #
    #   round_trip    the functions from this one on, as in above
    def add_cycle(self, round_trip):
        names = []
        for place in round_trip:
            # The first value is the function.
            names.append(place[0].name + '()')
        names.append(names[0])
        self.cycles.append(' > '.join(names))

    # Finds the deepest way on a stack on which a function starts.
    #
    #   pushed     the bytes that are already on the stack
    #   returns    the way (class Way)
    def start(self, function, state, pushed):
        if function in self.program.behind:
            # A routine that sets the stack pointer itself: what it does before
            # that doesn't use this stack.
            self.program.frames[function] = self.program.behind[function]
        way = self.way(function, state, [])
        steps = []
        if pushed > 0:
            steps.append(Step('(the return address, or what the processor '
                              'saves)', pushed, None))
        return Way(pushed + way.size, steps + way.steps)

    # The same for the function with a name. Returns None if the image doesn't
    # have it.
    def start_named(self, name, state, pushed):
        if name not in self.program.names:
            return None
        return self.start(self.program.function_named(name), state, pushed)


# Returns what an interrupt needs: what the processor puts on the stack, and the
# deepest way of its handler.
#
#   analysis    the search (class Kernel or Hypervisor)
#   name        the name of the routine where the handler starts
#   state       the state in the handler
#   text        what the report says about it
def interrupt(analysis, name, state, text):
    program = analysis.program
    way = analysis.way(program.function_named(name), state, [])
    pushed = INTERRUPT_SIZE[program.image.elf.machine]
    return Way(pushed + way.size, [Step(text, pushed, None)] + way.steps)


# ----------------------------------------------------------------------------
# The hypervisor
# ----------------------------------------------------------------------------

# The routine where the handler of an interrupt or of a fault starts.
HYPERVISOR_INTERRUPTS = {
    elf_file.EM_X86_64: 'hv_isr_stubs',
    elf_file.EM_AARCH64: 'hv_el2_vectors',
}


# Looks for the deepest ways in the hypervisor. An interrupt or a fault comes on
# top, but not in the handler of another one.
class Hypervisor(Analysis):
    def on_top(self, state):
        if state.masked:
            return Way(0, [])
        machine = self.program.image.elf.machine
        return interrupt(self, HYPERVISOR_INTERRUPTS[machine],
                         WITHOUT_INTERRUPTS, '(an interrupt or a fault)')


# ----------------------------------------------------------------------------
# The kernel
# ----------------------------------------------------------------------------
#
# An interrupt uses the stack of the code that it interrupts, and the scheduler,
# which it calls, calls functions that it is itself called from. The following
# facts say why neither goes on without end. They are for a review: if the
# kernel changes, they have to be true still. A new one needs an approval.

# While the local preemption is disabled, none of these calls is made: the first
# function looks at preempt_local_disabled before it calls the second one
# (jetos/kernel/core/sched.c, error_arinc.c). EVENT stands for the call of
# on_event(), the scheduler of the partition, which goes through a pointer.
EVENT = 'on_event'
NOT_LOCKED = [
    ('pok_preemption_enable', EVENT),
    ('pok_sched_on_time_changed', EVENT),
    ('pok_thread_emit_os_error', 'pok_preemption_local_enable'),
]

# These functions disable the local preemption before they call on_event(), and
# enable the interrupts.
EVENT_CALLERS = ['pok_preemption_enable', 'pok_sched_on_time_changed',
                 'pok_partition_return_user_common']

# These are called with the local preemption disabled: the scheduler of a
# partition, and pok_partition_restart(), in which pok_preemption_enable()
# doesn't get to on_event(): the partition has no context any more, so
# pok_sched() starts it anew.
LOCKED = ['sched_arinc', 'pok_partition_restart']

# This one enables the local preemption for the time of its call through a
# pointer.
UNLOCKS = 'pok_raise_error'

# These turn the interrupts off before their other calls: printf() until it
# returns; the others stop the system.
MASKING = ['printf', 'pok_fatal', 'pok_assertion_fail']

# On x86_64, one function handles all interrupts, exceptions and system calls.
# These are its calls for an interrupt of the timer, and those for the others.
HANDLER = 'ja_interrupt_handler'
TIMER_CALLS = ['ja_bsp_process_timer']
OTHER_CALLS = ['process_syscall', 'process_exception', 'ja_gdb_trap']

# ENABLE turns the interrupts on. In the handler of an interrupt, only
# EVENT_CALLERS may do it. The functions RESTORE call it only if the interrupts
# were on before.
ENABLE = 'ja_preempt_enable'
RESTORE = ['printf', 'buf_flush']

# The routine where the handler of an interrupt of the timer starts if the
# interrupt comes while the kernel runs. The other interrupts only return then.
KERNEL_INTERRUPTS = {
    elf_file.EM_X86_64: 'ja_interrupt_stub_32',
    elf_file.EM_AARCH64: 'el1_irq',
}


# Looks for the deepest ways in the kernel. An interrupt of the timer comes on
# top wherever the interrupts are on.
class Kernel(Analysis):
    def __init__(self, program):
        # super() stands for the class Analysis.
        super().__init__(program)
        self.check_names()

    # Checks that the functions of the facts above still exist: each name has to
    # be that of functions of one source. (A static inline function of a header
    # is in the image several times.)
    def check_names(self):
        names = {UNLOCKS, ENABLE}
        for caller, callee in NOT_LOCKED:
            names.add(caller)
            if callee != EVENT:
                names.add(callee)
        for more in (EVENT_CALLERS, LOCKED, MASKING, RESTORE):
            names.update(more)
        if HANDLER in self.program.names:
            names.update(TIMER_CALLS)
            names.update(OTHER_CALLS)

        for name in names:
            sources = set()
            for function in self.program.names.get(name, []):
                sources.add(self.program.source_of(function))
            if len(sources) != 1:
                self.wrong.add('a rule of class Kernel '
                               '(misc/scripts/stack_usage/ways.py) is for '
                               '%s(), and %d sources have such a function'
                               % (name, len(sources)))

    def enter(self, state, caller, callee, has_pointer):
        if caller in EVENT_CALLERS and has_pointer:
            # The call of on_event().
            if state.locked and (caller, EVENT) in NOT_LOCKED:
                return None
            return State(True, False, False)
        if state.locked and (caller, callee) in NOT_LOCKED:
            return None

        if caller == HANDLER:
            if state.timer and callee in OTHER_CALLS:
                return None
            if not state.timer and callee in TIMER_CALLS:
                return None

        if state.masked and callee == ENABLE:
            if caller not in EVENT_CALLERS and caller not in RESTORE:
                self.wrong.add('%s() turns the interrupts on in the handler of '
                               'an interrupt or before the first partition '
                               'starts' % caller)

        locked = state.locked
        masked = state.masked
        if caller == UNLOCKS and has_pointer:
            locked = False
        if callee in LOCKED:
            locked = True
        if caller in MASKING:
            masked = True
        return State(locked, masked, state.timer)

    def on_top(self, state):
        if state.masked:
            return Way(0, [])
        machine = self.program.image.elf.machine
        return interrupt(self, KERNEL_INTERRUPTS[machine],
                         State(state.locked, True, True), '(an interrupt)')


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
