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
# Works out how much of the stack a function uses by itself. read_frame()
# follows the stack pointer through every path of the function, from one
# instruction to the next one. The depth of the stack is counted in bytes, from
# the place of the stack pointer at the first instruction. An example, with the
# depth after each instruction:
#
#   pushq %rbp                     8
#   movq %rsp, %rbp                8
#   subq $0x20, %rsp              40
#   callq 0x40001af0 <memcpy>     40    (48 during the call: the return address)
#   addq $0x20, %rsp               8
#   popq %rbp                      0
#   retq
#
# So the depth is known at each call, also in the routines of assembly files,
# and this function uses 48 bytes.
#
# The frame pointer (%rbp or x29) also stands for a depth: here for 8, from the
# second instruction on. In the scripts, this depth is called the base. It is
# needed where the stack pointer is set from the frame pointer.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in stack_usage.py; written
# anew in simple steps with comments, for readers who know C better than Python.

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

HELP = '''\
Usage: misc/scripts/stack_usage/stack_usage.py uses this file; it isn't run by
itself.

It works out how much of the stack a function uses by itself.

How to get the need of all stacks, from the top-level directory:

    make stack-report
'''


# Something that is needed to work out the stacks and that can't be found.
# "raise StackError(text)" leaves all functions up to the one that shows the
# text.
class StackError(Exception):
    pass


# What a function does with the stack by itself. In the tables, n is the number
# of an instruction: its place in function.code.
class Frame:
    def __init__(self, function):
        self.function = function
        self.deepest = 0            # the greatest depth: what it uses
        # calls[n] is the depth during the call n, with the return address.
        self.calls = {}
        # The places outside of the function where it goes on, each with the
        # depth there. Only assembly files have such jumps.
        self.exits = []
        # The number of the instruction that sets the stack pointer to another
        # stack, or None. The function isn't followed any further there.
        self.switch = None
        # depths[address] is the depth before the instruction at an address. An
        # instruction that no path reaches has no entry.
        self.depths = {}
        self.problems = []          # messages


# How the instructions of a processor change the stack.
class Rules:
    def __init__(self):
        # The names of the instructions that call a function, with the bytes
        # that each one puts on the stack: the return address.
        self.calls = {}
        # The instructions after which the code doesn't go on (a regular
        # expression): those of a return, and those that stop the code, such as
        # the checks of SANITIZE=1.
        self.ends = None
        # A jump that is always taken, not only on a condition.
        self.always_jumps = None
        # The function that works out what any other instruction does:
        # step_x86_64() or step_arm64().
        self.step = None


# ----------------------------------------------------------------------------
# Numbers in instructions
# ----------------------------------------------------------------------------

# A number, for the patterns below.
# Examples: 0x28    -0x10    16
NUMBER = r'(-?0x[0-9a-f]+|-?\d+)'


# Returns the value of a number in an instruction.
def value_of(text):
    # With the 0, int() also knows numbers that start with 0x.
    value = int(text, 0)
    # Some negative numbers are written as large ones: 0xfffffffffffffff0 is
    # -16.
    if value >= 1 << 63:
        value = value - (1 << 64)
    return value


# ----------------------------------------------------------------------------
# x86_64
# ----------------------------------------------------------------------------

# An instruction that puts a value on the stack or takes one from it: 8 bytes
# with the letter q, 4 with the letter l.
# Examples: "pushq %rbp"  "popl %eax"  "pushfq"
PUSH_X86_64 = re.compile(r'(push|pop)f?([ql])\b')

# An instruction that moves the stack pointer by a number.
# Examples: "subq $0x20, %rsp"  "addq $-0x80, %rsp"
MOVE_X86_64 = re.compile(r'(sub|add)[ql] \$' + NUMBER + r', %[re]sp')

# Any other instruction that sets the stack pointer. cmp and test only read it.
# Examples: "movq %rdi, %rsp"  "andq $-0x10, %rsp"
SETS_X86_64 = re.compile(r'(?!cmp|test).*, %[re]?sp')

# A place below the stack pointer or the frame pointer.
# Example: "-0x10(%rbp)"
BELOW_X86_64 = re.compile(r'(-0x[0-9a-f]+)\(%r(bp|sp)\b')


# Works out what an instruction of x86_64 does with the stack.
#
#   text       the instruction
#   depth      the depth before it
#   base       the base before it; None if the frame pointer isn't in this stack
#   returns    the depth after it, the base after it, and the greatest depth
#              that it uses. Or None if it sets the stack pointer to another
#              stack
def step_x86_64(text, depth, base):
    found = PUSH_X86_64.match(text)
    if found is not None:
        size = 8
        if found.group(2) == 'l':
            size = 4
        if found.group(1) == 'push':
            return depth + size, base, depth + size
        if text.endswith('%rbp'):
            # The frame pointer is that of the caller again.
            base = None
        return depth - size, base, depth

    found = MOVE_X86_64.fullmatch(text)
    if found is not None:
        after = depth + value_of(found.group(2))
        if found.group(1) == 'add':
            after = depth - value_of(found.group(2))
        return after, base, max(depth, after)

    if text == 'movq %rsp, %rbp':
        return depth, depth, depth
    if SETS_X86_64.fullmatch(text) is not None:
        return None

    # The code of a partition may use the 128 bytes below the stack pointer
    # without moving it (the red zone).
    deepest = depth
    for offset, register in BELOW_X86_64.findall(text):
        start = depth
        if register == 'bp':
            start = base
        if start is not None:
            deepest = max(deepest, start - value_of(offset))
    if text.endswith(', %rbp'):
        base = None
    return depth, base, deepest


X86_64 = Rules()
X86_64.calls = {'callq': 8, 'calll': 4}
# Examples: "retq"  "iretq"  "ud2"
X86_64.ends = re.compile(r'(ret|iret|ud1|ud2)')
# Examples: "jmp 0x40001153 <main+0x13>"  "ljmpl $0x8, $0x808e"
X86_64.always_jumps = re.compile(r'l?jmp')
X86_64.step = step_x86_64


# ----------------------------------------------------------------------------
# arm64
# ----------------------------------------------------------------------------

# An instruction that moves the stack pointer by a number, or sets it to a place
# near the frame pointer. With "lsl #12", the number is shifted by 12 bits.
# Examples: "sub sp, sp, #0x40"  "sub sp, sp, #0x2, lsl #12"
#           "sub sp, x29, #0x10"
MOVE_ARM64 = re.compile(r'(sub|add) sp, (sp|x29), #' + NUMBER +
                        r'(, lsl #12)?')

# An instruction that stores or loads and also adds a number to the stack
# pointer: before it does so, or afterwards.
# Examples: "stp x29, x30, [sp, #-0x20]!"  "ldp x29, x30, [sp], #0x20"
ADDS_BEFORE_ARM64 = re.compile(r'.*\[sp, #' + NUMBER + r'\]!')
ADDS_AFTER_ARM64 = re.compile(r'.*\[sp\], #' + NUMBER)

# An instruction that sets the frame pointer to a place in this stack.
# Examples: "mov x29, sp"  "add x29, sp, #0x30"
FRAME_POINTER_ARM64 = re.compile(r'(?:mov x29, sp|add x29, sp, #' + NUMBER +
                                 r')')

# Any other instruction that sets the stack pointer.
# Example: "mov sp, x0"
SETS_ARM64 = re.compile(r'\w+ sp, .*')


# Works out what an instruction of arm64 does with the stack. The parameters
# and the results are those of step_x86_64().
def step_arm64(text, depth, base):
    found = MOVE_ARM64.fullmatch(text)
    if found is not None:
        start = depth
        if found.group(2) == 'x29':
            start = base
        if start is None:
            return None
        size = value_of(found.group(3))
        if found.group(4) is not None:
            size = size << 12
        after = start + size
        if found.group(1) == 'add':
            after = start - size
        return after, base, max(depth, after)

    found = ADDS_BEFORE_ARM64.fullmatch(text)
    if found is None:
        found = ADDS_AFTER_ARM64.fullmatch(text)
    if found is not None:
        # A negative number makes the stack deeper.
        after = depth - value_of(found.group(1))
        return after, base, max(depth, after)

    found = FRAME_POINTER_ARM64.fullmatch(text)
    if found is not None:
        base = depth
        if found.group(1) is not None:
            base = depth - value_of(found.group(1))
        return depth, base, depth

    if SETS_ARM64.fullmatch(text) is not None:
        return None
    return depth, base, depth


ARM64 = Rules()
# The return address goes into the register x30.
ARM64.calls = {'bl': 0, 'blr': 0}
# Examples: "ret"  "eret"  "brk #0x5512"
ARM64.ends = re.compile(r'(ret|eret|brk|udf)\b')
# Examples: "b 0x4010000c <_core_entry+0xc>"  "br x8"
ARM64.always_jumps = re.compile(r'(b|br) ')
ARM64.step = step_arm64

# The rules by the numbers of the processors in the ELF header.
RULES = {
    elf_file.EM_X86_64: X86_64,
    elf_file.EM_AARCH64: ARM64,
}


# ----------------------------------------------------------------------------
# Following a function
# ----------------------------------------------------------------------------

# Returns the bytes that a call puts on the stack of an image.
def return_address_size(image):
    return max(RULES[image.elf.machine].calls.values())


# Tells whether an instruction calls a function.
def is_call(image, instruction):
    # The name of the instruction is its first word.
    return instruction.text.split()[0] in RULES[image.elf.machine].calls


# Follows the stack pointer through all paths of a function.
#
#   image       the image (check_image/image.py)
#   function    the function
#   start       the address of the instruction to begin with: the first one, or
#               the one after an instruction that sets the stack pointer
#   returns     what the function does with the stack (class Frame)
def read_frame(image, function, start):
    frame = Frame(function)
    # The number of the instruction at each address.
    numbers = {}
    for n in range(len(function.code)):
        numbers[function.code[n].address] = n

    # The places from which the code still has to be followed: an address, and
    # the depth and the base there.
    waiting = [(start, 0, None)]
    while len(waiting) > 0:
        # pop() takes the last one out of the list.
        address, depth, base = waiting.pop()
        if address in frame.depths:
            # Another path has been here before. Where two paths come together,
            # the stack has to be equally deep on both.
            if frame.depths[address] != depth:
                frame.problems.append('0x%x is reached with two depths of the '
                                      'stack' % address)
        elif address not in numbers:
            frame.exits.append((address, depth))
        else:
            frame.depths[address] = depth
            follow(image, frame, numbers[address], depth, base, waiting)
    return frame


# Works out what one instruction does, and where the code goes on after it.
#
#   n          its number
#   depth      the depth before it
#   base       the base before it
#   waiting    the list to which the places are added where the code goes on
def follow(image, frame, n, depth, base, waiting):
    rules = RULES[image.elf.machine]
    code = frame.function.code
    text = code[n].text
    target = code[n].target
    # The address of the next instruction.
    after = frame.function.end
    if n + 1 < len(code):
        after = code[n + 1].address

    if is_call(image, code[n]):
        frame.calls[n] = depth + rules.calls[text.split()[0]]
        frame.deepest = max(frame.deepest, frame.calls[n])
        waiting.append((after, depth, base))
        return
    if rules.ends.match(text) is not None:
        frame.deepest = max(frame.deepest, depth)
        return

    if image.processor.jump.match(text) is not None and target is not None:
        waiting.append((target, depth, base))
    if rules.always_jumps.match(text) is not None:
        # A jump through a pointer goes on in the function: only those of
        # INDIRECT_JUMPS (elfcheck.py) exist. A far jump (ljmp) goes to another
        # routine, in another mode of the processor.
        if target is None and not text.startswith('ljmp'):
            waiting.append((after, depth, base))
        return

    result = rules.step(text, depth, base)
    if result is None:
        frame.switch = n
        return
    depth, base, deepest = result
    frame.deepest = max(frame.deepest, deepest)
    waiting.append((after, depth, base))


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
