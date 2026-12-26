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
# What the checks have to know about the two processors: how their instructions
# look, and which ones the options of the compiler exclude.
#
# The instructions are texts as llvm-objdump writes them, with one space between
# their parts and without its comments, for example "movl -0x10(%rbp), %eax" on
# x86_64 and "ldr w8, [sp, #0x10]" on arm64. The regular expressions here say
# which texts belong together. misc/scripts/README explains their signs, and
# elfcheck.py what is checked with them.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in elfcheck.py; written
# anew in simple steps with comments, for readers who know C better than Python.
# The patterns fit the same instructions as before.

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
Usage: misc/scripts/check_image/elfcheck.py uses this file; it isn't run by
itself.

It has what the checks have to know about the processors: how their instructions
look, and which ones the options of the compiler exclude.

How to check the machine code of an image, from the top-level directory:

    make mutex
'''


# What the checks have to know about a processor.
class Processor:
    def __init__(self):
        # The processor whose instructions llvm-objdump knows (its option
        # --mcpu).
        self.cpu = ''

        # The routines whose code isn't in the mode of the rest of the image.
        # modes[target] is the list of the routines that llvm-objdump has to
        # read for another target (its option --triple).
        self.modes = {}

        # The next ones are regular expressions.

        # The bytes that fill the space between two functions.
        self.padding = None
        # The first instructions of a function of C: they save the frame pointer
        # and set it. There is a ; after each instruction.
        self.frame = None
        # A jump to a fixed address, also one with a condition.
        self.jump = None
        # A jump to an address in a register or in the memory: that is how a
        # compiler makes a switch with a table.
        self.indirect_jump = None
        # A call of a function at a fixed address.
        self.call = None
        # An instruction that the options of the compiler exclude.
        self.excluded = None
        # An instruction that uses a floating-point or a SIMD register.
        self.floating_point = None
        # What the compiler may add without a line of the source: a jump to the
        # next part of the function, or an instruction that puts a constant, an
        # address or a value of the frame into a register or that keeps a
        # register in the frame.
        self.added = None

        # Relocations of these types hold the distance to an address, counted
        # from a place after the relocation. distance[type] is how many bytes
        # after it that place is.
        self.distance = {}


# Makes one pattern of several ones: it fits a text that one of them fits.
def one_of(patterns):
    return re.compile('|'.join(patterns))


# ----------------------------------------------------------------------------
# x86_64
# ----------------------------------------------------------------------------

X86_64 = Processor()
X86_64.cpu = 'x86-64'

# The processor starts in a mode with 32 bits, or with 16 bits if another
# processor starts it.
X86_64.modes = {
    'i386-unknown-none-elf': ['_core_entry', 'hv_entry32', 'build_page_tables',
                              'enter_long_mode', 'ap_protected_mode'],
    'i386-unknown-none-code16': ['hv_ap_trampoline'],
}

# int3, and instructions with 1 to 15 bytes that do nothing. b'\x90' are bytes,
# written as hexadecimal numbers.
# Examples: cc    66 90    0f 1f 40 00
X86_64.padding = re.compile(
    rb'(\xcc|\x90|\x66\x90|\x0f\x1f\x00|\x0f\x1f\x40\x00|'
    rb'\x0f\x1f\x44\x00\x00|\x66\x0f\x1f\x44\x00\x00|'
    rb'\x0f\x1f\x80\x00{4}|\x0f\x1f\x84\x00{5}|'
    rb'\x66+(\x2e)?\x0f\x1f\x84\x00{5})*')

# Example: "pushq %rbp; movq %rsp, %rbp; subq $0x10, %rsp;"
X86_64.frame = re.compile(r'pushq %rbp; movq %rsp, %rbp;')

# Examples: "jmp 0x40001153 <main+0x13>"  "je 0x4000118f <main+0x4f>"
X86_64.jump = re.compile(r'(j[a-z]+|loop[a-z]*) 0x')

# Examples: "jmpq *%rax"  "jmpq *0x1000(,%rcx,8)"
X86_64.indirect_jump = re.compile(r'l?jmp[a-z]* \*')

# Example: "callq 0x40001af0 <memcpy>"
X86_64.call = re.compile(r'call[a-z]* 0x')

# llvm-objdump knows the instructions of all processors of this family. So those
# that a processor of the first version (-march=x86-64) doesn't have are listed
# here by their first letters.
#
# bsf with the prefix rep, which llvm-objdump shows as tzcnt, isn't in this
# list: it does the same on every processor for a number that isn't 0.
X86_64.excluded = one_of([
    # The protection of branches (-fcf-protection=none): endbr64.
    r'endbr',
    # Bytes that are no instruction.
    r'<unknown>',
    # A choice between two numbers that are both computed.
    r'fcmov',
    # AVX and what came after it: vaddsd, vmovups, ... But these belong to other
    # parts of the processor: vmrun, vmload, vmsave, vmcall, vmmcall, verr and
    # verw. (?!x) means: x doesn't follow here.
    r'v(?!m(run|load|save|call|mcall)|err|erw)',

    # SSE3: lddqu, movddup, movshdup, movsldup, haddpd, hsubps, addsubpd, ...
    r'lddqu', r'mov(dd|shd|sld)up', r'h(add|sub)p', r'addsubp',
    # SSSE3: pshufb, palignr, phaddw, phsubd, pabsb, psignw, ...
    r'pshufb', r'palignr', r'ph(add|sub)', r'pabs', r'psign', r'pmaddubs',
    r'pmulhrs',
    # SSE4.1: blendps, pblendw, roundsd, dppd, pinsrb, pmovsxbw, pmaxsb, ...
    r'p?blend', r'round[ps]', r'dpp', r'insertps', r'extractps',
    r'pinsr[bdq]', r'pextr[bdq]', r'pmov[sz]x',
    r'pm(ax|in)(sb|sd|uw|ud)', r'pmul(dq|ld)', r'pcmpeqq', r'packusdw',
    r'ptest', r'phmin', r'mpsadbw', r'movntdqa',
    # SSE4.2: pcmpgtq, pcmpestri, pcmpistrm, crc32b, ...
    r'pcmpgtq', r'pcmp[ei]str', r'crc32',
    # The rest of the second version (x86-64-v2).
    r'popcnt', r'cmpxchg16b',
    # The third version (x86-64-v3): andnl, bextrl, blsr, bzhi, pdep, sarx, ...
    r'lzcnt', r'movbe', r'andn[lq]', r'bextr', r'bls', r'bzhi', r'mulx',
    r'pdep', r'pext', r'rorx', r'sarx', r'shlx', r'shrx',
])

# All instructions of the x87 start with f.
# Examples: "fldt -0x20(%rbp)"  "movsd %xmm0, -0x8(%rbp)"
X86_64.floating_point = re.compile(r'f|ldmxcsr|stmxcsr|.*%(xmm|mm|st)')

X86_64.added = one_of([
    # "jmp 0x40001153 <main+0x13>"
    r'jmp 0x.*',
    # "movl $0x1, %eax"  "movabsq $0x4000000000, %rax"  "movl -0x10(%rbp), %eax"
    r'mov(abs)?[bwlq] (\$\S+|-?\w+\(%rbp\)), %\w+',
    # "movl %eax, -0x10(%rbp)"
    r'mov[bwlq] %\w+, -?\w+\(%rbp\)',
    # "leaq -0x20(%rbp), %rax"
    r'leaq -?\w+\(%rbp\), %\w+',
    # "movsd -0x8(%rbp), %xmm0"  "movss 0x1234(%rip), %xmm1"
    r'movs[sd] -?\w+\(%r[bi]p\), %xmm\d+',
    # "movsd %xmm0, -0x8(%rbp)"
    r'movs[sd] %xmm\d+, -?\w+\(%rbp\)',
    # "xorps %xmm0, %xmm0": twice the same register, which becomes 0.
    # (?P<name>x) gives a name to what x finds, and (?P=name) is the same text
    # again.
    r'xorps (?P<register>%xmm\d+), (?P=register)',
    # "fldt -0x20(%rbp)"  "flds 0x1234(%rip)"
    r'fld[slt] -?\w+\(%r[bi]p\)',
    r'fldz', r'fld1', r'fchs', r'wait',
])

# R_X86_64_PC32 and R_X86_64_PLT32: an instruction holds the distance from its
# end to the address. The distance has 4 bytes, the last ones of the
# instruction.
X86_64.distance = {2: 4, 4: 4}


# ----------------------------------------------------------------------------
# arm64
# ----------------------------------------------------------------------------

ARM64 = Processor()
# llvm-objdump shows an instruction that this processor doesn't have as
# <unknown>.
ARM64.cpu = 'cortex-a53'

# Four zero bytes, and nop.
# Example: 1f 20 03 d5
ARM64.padding = re.compile(rb'(\x00{4}|\x1f\x20\x03\xd5)*')

# There can be a "sub" before the "stp" that saves the frame pointer (x29) and
# the return address (x30), and other registers can be saved before the frame
# pointer is set.
# Examples: "stp x29, x30, [sp, #-0x20]!; mov x29, sp;"
#           "sub sp, sp, #0x40; stp x29, x30, [sp, #0x30]; add x29, sp, #0x30;"
ARM64.frame = re.compile(
    r'(sub sp, sp, \S+; )?stp x29, x30, \[sp[^;]*; '
    r'(st[rp] [^;]*, \[sp[^;]*; )*'
    r'(mov x29, sp|add x29, sp, \S+);')

# Examples: "b 0x4010000c <_core_entry+0xc>"  "b.ne 0x40100060 <el1_entry>"
#           "cbz x0, 0x40100014 <_core_entry+0x14>"
ARM64.jump = re.compile(r'(b|b\.[a-z]+|cbn?z|tbn?z) (.* )?0x')

# Examples: "br x9"  "braaz x9"
ARM64.indirect_jump = re.compile(r'br(a[ab]z?)? x')

# Example: "bl 0x40101234 <memcpy>"
ARM64.call = re.compile(r'bl 0x')

ARM64.excluded = one_of([
    # The protection of branches (-mbranch-protection=none): paciasp, bti. This
    # processor ignores them, and llvm-objdump shows them as hint.
    r'hint',
    # Bytes that are no instruction of this processor.
    r'<unknown>',
    # A choice between two numbers that are both computed.
    r'fcsel',
    # A product and a sum in one operation (-ffp-contract=off): fmadd, fnmsub,
    # fmla, ...
    r'fn?m(add|sub)', r'fml[as]',
])

# The registers v0, q0, d0, s0, h0 and b0 (the same ones with another size), and
# the two that control them.
# Examples: "ldr d0, [x8, #0x10]"  "mrs x8, FPCR"
ARM64.floating_point = re.compile(r'.*\b([vqdshb]\d+|FPCR|FPSR)\b')

ARM64.added = one_of([
    # "b 0x4010000c <_core_entry+0xc>"
    r'b 0x.*',
    # "adrp x0, 0x4011c000"
    r'adrp \w+, \S+.*',
    # "ldr w8, [sp, #0x10]"  "stur x0, [x29, #-0x8]"  "ldrb w8, [sp]"
    r'(ld|st)u?r[bh]? \w+, \[(sp|x29)(, #-?\w+)?\]',
    # "ldr d0, [x8, #0x10]": a constant, whose page adrp has given
    r'ldr [sdq]\d+, \[(x\d+)(, #\w+)?\]',
    # "add x0, sp, #0x10"  "sub x8, x29, #0x20"
    r'(add|sub) x\d+, (sp|x\d+), #\w+',
    # "mov w8, #0x1"  "mov w0, wzr"  "mov x8, sp"
    r'mov \w+, (#-?\w+|[wx]zr|sp)',
    # "movk w8, #0x1234, lsl #16"
    r'movk \w+, #\w+(, lsl #\d+)?',
    # "fmov d0, #1.00000000"  "fmov s0, w8"
    r'fmov [sd]\d+, (#-?[\d.]+|[wx]\d+)',
    # "movi d0, #0000000000000000"  "movi v0.2d, #0000000000000000"
    r'movi \w+(\.\w+)?, #\w+(, lsl #\d+)?',
])

# The processors by their numbers in the ELF header.
PROCESSORS = {
    elf_file.EM_X86_64: X86_64,
    elf_file.EM_AARCH64: ARM64,
}


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
