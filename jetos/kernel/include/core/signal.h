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
	How a process takes a signal. The library knows the signals: which one
	is for which thread, and which function handles it. The kernel only
	interrupts a process for it and enters the library there.
*/

#ifndef JET_CORE_SIGNAL_H
#define JET_CORE_SIGNAL_H

#include <types.h>
#include <arch/interrupt_frame.h>
#include <uapi/signal_types.h>

/**
 * @macroname JET_SIGNAL_RED_ZONE
 *
 * @description
 * How many bytes below its stack pointer a process may still use: 128 on
 * x86_64, as its ABI says. On arm64 it uses none, and they are only left out.
 */
#define JET_SIGNAL_RED_ZONE 128U

/** @prototypes */
/*
	Called at the end of each return to a process: interrupts it if its
	library wants that and if it may be interrupted now. Interrupts are
	disabled.
*/
void jet_signal_check(interrupt_frame* frame);

/*
	Called when a process has made a mistake at an address: enters its
	library if it handles this mistake. Returns whether it has: if not, the
	health monitor gets the error.
*/
pok_bool_t jet_signal_fault(interrupt_frame* frame, jet_signal_cause_e cause,
    uint64_t address);

/*
	Syscall: lets a process go on where it was interrupted. Returns EOK, or
	EFAULT if context isn't one: then the registers stay as they are.
*/
int32_t jet_signal_return(interrupt_frame* frame,
    const jet_signal_context_t* JET_USER context);
/** @endprototypes */

#endif /* JET_CORE_SIGNAL_H */
