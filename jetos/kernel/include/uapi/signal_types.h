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
 */

/*
	How the kernel lets a process take a signal, for the kernel and for the
	libraries (jetos/libs/include/uapi has a link to this header). The
	kernel knows no signals: it only interrupts a process when the library
	wants that, or when the process has made a mistake, and enters the
	library in the process. Assembly code includes this header, too.
*/

#ifndef JET_UAPI_SIGNAL_TYPES_H
#define JET_UAPI_SIGNAL_TYPES_H

/**
 * @macroname JET_SIGNAL_RETURN_ID
 *
 * @description
 * The ID of the syscall POK_SYSCALL_SIGNAL_RETURN, for assembly code.
 */
#define JET_SIGNAL_RETURN_ID 87

#ifndef __ASSEMBLER__

#include <stdint.h>

/**
 * @macroname JET_SIGNAL_REGISTERS
 *
 * @description
 * How many general registers a jet_signal_context_t has room for: arm64 has 31,
 * x86_64 uses the first 15.
 */
#define JET_SIGNAL_REGISTERS 31U

/**
 * @typename jet_signal_cause_e
 *
 * @description
 * Why the kernel has interrupted a process.
 */
typedef enum {
    JET_SIGNAL_CAUSE_REQUEST = 0, /**< The library wants it. */
    JET_SIGNAL_CAUSE_DIVISION = 1, /**< An integer division has no result. */
    JET_SIGNAL_CAUSE_INSTRUCTION = 2, /**< The instruction isn't valid. */
    JET_SIGNAL_CAUSE_ADDRESS = 3, /**< There is no memory at an address. */
    JET_SIGNAL_CAUSE_ACCESS = 4, /**< The memory doesn't allow this access. */
    JET_SIGNAL_CAUSE_ALIGNMENT = 5 /**< An address has a wrong alignment. */
} jet_signal_cause_e;

/**
 * @macroname JET_SIGNAL_CAUSES
 *
 * @description
 * How many of them there are: their numbers are lower.
 */
#define JET_SIGNAL_CAUSES 6U

/**
 * @typename jet_signal_context_t
 *
 * @description
 * What the kernel stores on the stack of a process that it interrupts.
 */
typedef struct {
    uint64_t pc; /**< Where the process goes on. */
    uint64_t sp; /**< Its stack pointer. */
    uint64_t flags; /**< Its flags: those of RFLAGS or of PSTATE. */
    /** Its general registers. x86_64: rax, rbx, rcx, rdx, rsi, rdi, rbp, r8 to
     * r15. arm64: x0 to x30. */
    uint64_t registers[JET_SIGNAL_REGISTERS];
    /** The address with a mistake, or 0 if there is none or it isn't known. */
    uint64_t address;
    uint64_t cause; /**< Why it is interrupted: a jet_signal_cause_e. */
} jet_signal_context_t;

#endif /* !__ASSEMBLER__ */

#endif /* JET_UAPI_SIGNAL_TYPES_H */
