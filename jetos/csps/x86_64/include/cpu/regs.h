/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: the bits of CR0 and CR4 that
 * enable SSE, the entries and the size of the boot page tables, the
 * exceptions with an error code and the flat descriptors of ring 0, which
 * the assembly of the kernel and of the hypervisor uses.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * include/csps/x86_64/cpu/regs.h; the comments name the files by their new
 * places.
 */

/*
 * x86_64 control registers, the EFER MSR, the large page size and the
 * boot page tables: what the start-up code of the kernel
 * (jetos/csps/x86_64) and of the hypervisor (hypervisor/csps/x86_64)
 * needs to enter long mode and to let the code use SSE, and what their
 * interrupt entries need. The header is read
 * by assembly code too. What only one of them uses is in its own files,
 * except the bits of the control registers.
 *
 * The definitions were in jetos/csps/x86_64/src/entry.S and space.h, and in
 * hypervisor/csps/x86_64/src/entry.S and include/arch/x86.h, each with its
 * own copy.
 */

#ifndef JET_CPU_REGS_H
#define JET_CPU_REGS_H

/*
 * MISRA C:2025 Rule 20.10 deviation: X86_U() pastes the U suffix to a
 * constant for C code; the assembler, which reads this header too, doesn't
 * accept the suffix.
 */
#ifdef __ASSEMBLER__
/**
 * @macroname X86_U
 *
 * @description
 * An unsigned constant that both C code and assembly code can use: the
 * constant as it is in assembly code, and with the U suffix in C code.
 *
 * @params_macro
 * @row{v, @d{The constant, without a suffix.}}
 * @endtable
 */
#define X86_U(v)                v
#else
/**
 * @macroname X86_U
 *
 * @description
 * An unsigned constant that both C code and assembly code can use: the
 * constant as it is in assembly code, and with the U suffix in C code.
 *
 * @params_macro
 * @row{v, @d{The constant, without a suffix.}}
 * @endtable
 */
#define X86_U(v)                v##U
#endif

/**
 * @macroname CR0_PE
 *
 * @description
 * The bit of CR0 that enables protected mode.
 */
#define CR0_PE                  X86_U(0x00000001)

/**
 * @macroname CR0_MP
 *
 * @description
 * The bit of CR0 that makes wait/fwait raise a device-not-available
 * exception when CR0.TS is set (set with SSE).
 */
#define CR0_MP                  X86_U(0x00000002)

/**
 * @macroname CR0_EM
 *
 * @description
 * The bit of CR0 that makes x87 and SSE instructions raise an exception
 * (clear with SSE).
 */
#define CR0_EM                  X86_U(0x00000004)

/**
 * @macroname CR0_WP
 *
 * @description
 * The bit of CR0 that makes read-only pages read-only for supervisor
 * code too.
 */
#define CR0_WP                  X86_U(0x00010000)

/**
 * @macroname CR0_PG
 *
 * @description
 * The bit of CR0 that enables paging.
 */
#define CR0_PG                  X86_U(0x80000000)

/**
 * @macroname CR4_PAE
 *
 * @description
 * The bit of CR4 that enables physical address extension (needed for
 * long mode).
 */
#define CR4_PAE                 X86_U(0x00000020)

/**
 * @macroname CR4_PGE
 *
 * @description
 * The bit of CR4 that enables global pages.
 */
#define CR4_PGE                 X86_U(0x00000080)

/**
 * @macroname CR4_OSFXSR
 *
 * @description
 * The bit of CR4 that enables fxsave, fxrstor and the SSE instructions.
 */
#define CR4_OSFXSR              X86_U(0x00000200)

/**
 * @macroname CR4_OSXMMEXCPT
 *
 * @description
 * The bit of CR4 that reports unmasked SSE floating point exceptions as
 * the SIMD floating point exception (\#XM).
 */
#define CR4_OSXMMEXCPT          X86_U(0x00000400)

/**
 * @macroname MSR_EFER
 *
 * @description
 * The number of the extended feature enable register MSR.
 */
#define MSR_EFER                X86_U(0xC0000080)

/**
 * @macroname EFER_LME
 *
 * @description
 * The bit of EFER that enables long mode.
 */
#define EFER_LME                X86_U(0x00000100)

/**
 * @macroname EFER_NXE
 *
 * @description
 * The bit of EFER that enables the no-execute bit of the page
 * tables.
 */
#define EFER_NXE                X86_U(0x00000800)

/**
 * @macroname LARGE_PAGE_SIZE
 *
 * @description
 * The size of a large page (a page directory entry with the page
 * size bit), in bytes: 2 MiB.
 */
#define LARGE_PAGE_SIZE         X86_U(0x200000)

/**
 * @name Boot page tables
 * The page tables with which the kernel and the hypervisor enter long
 * mode (in their entry.S): tables of 512 entries of 8 bytes, each table a
 * page of 4 KiB, aligned to its size.
 * @{
 */

/**
 * @macroname BOOT_PT_SIZE
 *
 * @description
 * The size and the alignment of a page table, in bytes: 4 KiB.
 */
#define BOOT_PT_SIZE            X86_U(0x1000)

/**
 * @macroname BOOT_PT_ENTRIES
 *
 * @description
 * The number of entries of a page table: 512.
 */
#define BOOT_PT_ENTRIES         512

/**
 * @macroname BOOT_PT_ENTRY_SIZE
 *
 * @description
 * The size of an entry of a page table, in bytes: 8.
 */
#define BOOT_PT_ENTRY_SIZE      8

/**
 * @macroname BOOT_PTE_PRESENT
 *
 * @description
 * The bit of an entry that makes it present.
 */
#define BOOT_PTE_PRESENT        X86_U(0x001)

/**
 * @macroname BOOT_PTE_WRITABLE
 *
 * @description
 * The bit of an entry that makes its memory writable.
 */
#define BOOT_PTE_WRITABLE       X86_U(0x002)

/**
 * @macroname BOOT_PTE_PWT
 *
 * @description
 * The bit of an entry that makes its memory write-through.
 */
#define BOOT_PTE_PWT            X86_U(0x008)

/**
 * @macroname BOOT_PTE_PCD
 *
 * @description
 * The bit of an entry that makes its memory uncached.
 */
#define BOOT_PTE_PCD            X86_U(0x010)

/**
 * @macroname BOOT_PTE_LARGE
 *
 * @description
 * The bit of an entry of a page directory that maps a large page of
 * @p{LARGE_PAGE_SIZE} bytes instead of a page table.
 */
#define BOOT_PTE_LARGE          X86_U(0x080)

/** @} */

/**
 * @name Exceptions with an error code
 * The exceptions for which the processor pushes an error code
 * (X86_HAS_ERROR_CODE()), for the
 * entries of the interrupts of the kernel and of the hypervisor.
 * @{
 */

/**
 * @macroname X86_EXC_DOUBLE_FAULT
 *
 * @description
 * The double fault (\#DF): 8.
 */
#define X86_EXC_DOUBLE_FAULT 8

/**
 * @macroname X86_EXC_INVALID_TSS
 *
 * @description
 * The invalid TSS exception (\#TS): 10, the first of the vectors 10 to 14
 * (\#TS, \#NP, \#SS, \#GP, \#PF).
 */
#define X86_EXC_INVALID_TSS 10

/**
 * @macroname X86_EXC_PAGE_FAULT
 *
 * @description
 * The page fault (\#PF): 14, the last of the vectors 10 to 14.
 */
#define X86_EXC_PAGE_FAULT 14

/**
 * @macroname X86_EXC_ALIGNMENT_CHECK
 *
 * @description
 * The alignment check exception (\#AC): 17.
 */
#define X86_EXC_ALIGNMENT_CHECK 17

/**
 * @macroname X86_EXC_CONTROL_PROTECTION
 *
 * @description
 * The control protection exception (\#CP): 21.
 */
#define X86_EXC_CONTROL_PROTECTION 21

/**
 * @macroname X86_EXC_VMM_COMMUNICATION
 *
 * @description
 * The VMM communication exception (\#VC): 29.
 */
#define X86_EXC_VMM_COMMUNICATION 29

/**
 * @macroname X86_EXC_SECURITY
 *
 * @description
 * The security exception (\#SX): 30.
 */
#define X86_EXC_SECURITY 30

/** @} */

/**
 * @macroname X86_HAS_ERROR_CODE
 *
 * @description
 * Whether the processor pushes an error code for an exception: 1 if it
 * does, 0 if not; for the assembler (the interrupt entries of the kernel
 * and of the hypervisor).
 *
 * @params_macro
 * @row{v, @d{The vector.}}
 * @endtable
 */
#define X86_HAS_ERROR_CODE(v) (((v) == X86_EXC_DOUBLE_FAULT) \
    || (((v) >= X86_EXC_INVALID_TSS) && ((v) <= X86_EXC_PAGE_FAULT)) \
    || ((v) == X86_EXC_ALIGNMENT_CHECK) \
    || ((v) == X86_EXC_CONTROL_PROTECTION) \
    || ((v) == X86_EXC_VMM_COMMUNICATION) || ((v) == X86_EXC_SECURITY))

/**
 * @name Flat segment descriptors
 * The descriptors of the 4 GiB code and data segments of ring 0 that the
 * GDTs of the kernel and of the hypervisor hold.
 * @{
 */

/**
 * @macroname GDT_DESC_CODE64
 *
 * @description
 * A 64-bit code segment, DPL 0.
 */
#define GDT_DESC_CODE64         0x00AF9A000000FFFF

/**
 * @macroname GDT_DESC_DATA
 *
 * @description
 * A writable data segment, DPL 0.
 */
#define GDT_DESC_DATA           0x00CF92000000FFFF

/** @} */

#endif /* JET_CPU_REGS_H */
