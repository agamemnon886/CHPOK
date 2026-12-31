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
	What the kernel needs of each architecture to let a process take a
	signal: access to the registers of the process, which the interrupt that
	entered the kernel has saved (its interrupt frame).
*/

#ifndef JET_ASP_SIGNAL_H
#define JET_ASP_SIGNAL_H

#include <types.h>
#include <arch/interrupt_frame.h>
#include <uapi/signal_types.h>

/** @prototypes */
// The stack pointer of the process.
uint64_t ja_signal_stack(const interrupt_frame* frame);

// Stores the registers of the process.
void ja_signal_save(const interrupt_frame* frame,
    jet_signal_context_t* context);

/*
	Lets the process go on at entry, with the address context as its stack
	pointer and as the first argument.
*/
void ja_signal_enter(interrupt_frame* frame, uint64_t entry, uint64_t context);

/*
	Gives the process the registers of a context. Of its flags, it gets only
	those that it can change itself.
*/
void ja_signal_restore(interrupt_frame* frame,
    const jet_signal_context_t* context);
/** @endprototypes */

#endif /* JET_ASP_SIGNAL_H */
