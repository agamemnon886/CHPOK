/*
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2027-01-01: the second view of a memory block
 * is memory of the partition, too.
 */

/*
	How a process takes a signal: the kernel's part.

	A process can only be interrupted for a signal when it runs its own
	code: not in a critical section of the libraries (msection), whose data
	the handler may need itself, and not while another process waits for the
	end of such a section or of this process.
*/

/**
 * @file
 * How a process takes a signal: jet_signal_check(), jet_signal_fault() and
 * jet_signal_return().
 */

#include <errno.h>
#include <asp/signal.h>
#include <asp/stack.h>
#include <core/memblocks_config.h>
#include <core/partition_arinc.h>
#include <core/signal.h>
#include <core/uaccess.h>

/**
 * @funcname current_shared_data
 *
 * @description
 * Gives what the kernel shares with the libraries about the current process.
 *
 * @return The shared data of the process.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, const pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_CURRENT_SHARED_DATA_01}: @p current_shared_data() shall
 *   return the shared data of the current process of the current partition.
 *   @traced_from{SRQ_JET_SIG_002}
 *   @traces_to{LLRQ_SIGNAL_CURRENT_SHARED_DATA_01}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_CURRENT_SHARED_DATA_01}: @p current_shared_data() shall
 *   return the address of the element of @p tshd in @p kshd of the current
 *   partition whose index is that of @p thread_current in @p threads.
 *   @traced_from{HLRQ_SIGNAL_CURRENT_SHARED_DATA_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SIGNAL_CURRENT_SHARED_DATA_01}
 * 2. Return the address of
 *    @p{part->kshd->tshd[part->thread_current - part->threads]}.
 *    @llrref{LLRQ_SIGNAL_CURRENT_SHARED_DATA_01}
 *
 * @calls
 * None.
 */
/*
	MISRA C:2025 Rule 11.4 and Rule 11.6 deviation (this file): an address
	of the process is an integer in its registers and in the shared data.

	MISRA C:2025 Rule 11.5 deviation (this file): jet_user_to_kernel()
	returns the kernel address of user memory as a pointer to void.

	MISRA C:2025 Rule 18.4 deviation (this file): the ID of a thread is the
	difference between its address and that of the first one.
*/

static jet_thread_shared_data_t* current_shared_data(void)
{
    const pok_partition_arinc_t* part = current_partition_arinc;

    return &part->kshd->tshd[part->thread_current - part->threads];
}

/**
 * @funcname may_interrupt
 *
 * @description
 * Tells whether the current process may be interrupted for a signal now.
 *
 * @return TRUE if it may, FALSE if not.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, const pok_partition_arinc_t *, The current partition}
 * @row{tshd, const jet_thread_shared_data_t *, The shared data of the process}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_MAY_INTERRUPT_01}: If the library of the current process
 *   allows signals, the process is in no critical section, and no other process
 *   waits for the end of a section or of this process, @p may_interrupt() shall
 *   return @p{TRUE}.
 *   @traced_from{SRQ_JET_SIG_001}
 *   @traces_to{LLRQ_SIGNAL_MAY_INTERRUPT_01}
 * - @hlrid{HLRQ_SIGNAL_MAY_INTERRUPT_02}: If the library of the current process
 *   does not allow signals, @p may_interrupt() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_002}
 *   @traces_to{LLRQ_SIGNAL_MAY_INTERRUPT_02}
 * - @hlrid{HLRQ_SIGNAL_MAY_INTERRUPT_03}: If the current process is in a
 *   critical section of the libraries, @p may_interrupt() shall return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_003}
 *   @traces_to{LLRQ_SIGNAL_MAY_INTERRUPT_03}
 * - @hlrid{HLRQ_SIGNAL_MAY_INTERRUPT_04}: If the current process only runs
 *   because another one waits for the end of its critical section or for its
 *   own end, @p may_interrupt() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_004}
 *   @traces_to{LLRQ_SIGNAL_MAY_INTERRUPT_04, LLRQ_SIGNAL_MAY_INTERRUPT_05}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_MAY_INTERRUPT_01}: If, for the current process,
 *   @p signals_on is not 0, @p msection_count is 0 and
 *   @p relations_stop.first_donator is NULL, and @p waiting_section of the
 *   partition is NULL, @p may_interrupt() shall return @p{TRUE}.
 *   @traced_from{HLRQ_SIGNAL_MAY_INTERRUPT_01}
 * - @llrid{LLRQ_SIGNAL_MAY_INTERRUPT_02}: If @p signals_on is 0,
 *   @p may_interrupt() shall return @p{FALSE}.
 *   @traced_from{HLRQ_SIGNAL_MAY_INTERRUPT_02}
 * - @llrid{LLRQ_SIGNAL_MAY_INTERRUPT_03}: If @p msection_count is not 0,
 *   @p may_interrupt() shall return @p{FALSE}.
 *   @traced_from{HLRQ_SIGNAL_MAY_INTERRUPT_03}
 * - @llrid{LLRQ_SIGNAL_MAY_INTERRUPT_04}: If @p waiting_section of the
 *   partition is not NULL, @p may_interrupt() shall return @p{FALSE}.
 *   @traced_from{HLRQ_SIGNAL_MAY_INTERRUPT_04}
 * - @llrid{LLRQ_SIGNAL_MAY_INTERRUPT_05}: If @p relations_stop.first_donator is
 *   not NULL, @p may_interrupt() shall return @p{FALSE}.
 *   @traced_from{HLRQ_SIGNAL_MAY_INTERRUPT_04}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_01},
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_04},
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_05}
 * 2. Call @p current_shared_data(), and store the result in @p tshd.
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_01},
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_02},
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_03}
 * 3. Return whether @p{tshd->signals_on} is not equal to @p{0U},
 *    @p{tshd->msection_count} is equal to @p{0U}, @p{part->waiting_section} is
 *    NULL and @p{part->thread_current->relations_stop.first_donator} is NULL.
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_01},
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_02},
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_03},
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_04},
 *    @llrref{LLRQ_SIGNAL_MAY_INTERRUPT_05}
 *
 * @calls
 * - current_shared_data()
 */
static pok_bool_t may_interrupt(void)
{
    const pok_partition_arinc_t* part = current_partition_arinc;
    const jet_thread_shared_data_t* tshd = current_shared_data();

    return (tshd->signals_on != 0U)
        && (tshd->msection_count == 0U)
        && (part->waiting_section == NULL)
        && (part->thread_current->relations_stop.first_donator == NULL);
}

/**
 * @funcname enter_library
 *
 * @description
 * Interrupts the current process: stores its registers on its stack, and lets
 * it go on in the function of the library that handles signals.
 *
 * The library gets no other signal for the process until jet_signal_return(),
 * or until it allows signals itself.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The registers of the process.}
 * @row{cause, jet_signal_cause_e, [in] Why it is interrupted.}
 * @row{address, uint64_t, [in] The address of its mistake, or 0.}
 * @endtable
 *
 * @return TRUE; FALSE if this is not possible, and the process goes on as if
 *         nothing had happened.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{context, jet_signal_context_t *, What is stored, at its kernel address}
 * @row{entry, const uint64_t, The address of the function of the library}
 * @row{place, const uint64_t, Where it is stored, for the process}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_ENTER_LIBRARY_01}: If the memory below the stack of the
 *   process has room in the partition, and the function of the library is at an
 *   address where the partition can have code, @p enter_library() shall store
 *   the registers of the process, @p cause and @p address on its stack, let it
 *   go on in this function, and return @p{TRUE}.
 *   @traced_from{SRQ_JET_SIG_001, SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_SIGNAL_ENTER_LIBRARY_01, LLRQ_SIGNAL_ENTER_LIBRARY_02,
 *     LLRQ_SIGNAL_ENTER_LIBRARY_03}
 * - @hlrid{HLRQ_SIGNAL_ENTER_LIBRARY_02}: When it does this, @p enter_library()
 *   shall not let the process be interrupted again until its library allows it.
 *   @traced_from{SRQ_JET_SIG_002}
 *   @traces_to{LLRQ_SIGNAL_ENTER_LIBRARY_04}
 * - @hlrid{HLRQ_SIGNAL_ENTER_LIBRARY_03}: If the memory below the stack of the
 *   process has no room in the partition, @p enter_library() shall change
 *   nothing and return @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_005}
 *   @traces_to{LLRQ_SIGNAL_ENTER_LIBRARY_05}
 * - @hlrid{HLRQ_SIGNAL_ENTER_LIBRARY_04}: If the function of the library is not
 *   at an address where the partition can have code, @p enter_library() shall
 *   change nothing and return @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_005}
 *   @traces_to{LLRQ_SIGNAL_ENTER_LIBRARY_06}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_ENTER_LIBRARY_01}: @p enter_library() shall use as the
 *   place of the context the stack pointer that @p ja_signal_stack() gives,
 *   less @p{JET_SIGNAL_RED_ZONE} and the size of a @p{jet_signal_context_t},
 *   rounded down to a multiple of @p{JA_STACK_ALIGN}.
 *   @traced_from{HLRQ_SIGNAL_ENTER_LIBRARY_01}
 * - @llrid{LLRQ_SIGNAL_ENTER_LIBRARY_02}: If @p jet_user_to_kernel_typed() does
 *   not give NULL for this place, and @p jet_check_access_exec() returns true
 *   for @p signal_entry of the partition, @p enter_library() shall call
 *   @p ja_signal_save() once with @p frame and the kernel address of the place,
 *   set @p address and @p cause there, and return @p{TRUE}.
 *   @traced_from{HLRQ_SIGNAL_ENTER_LIBRARY_01}
 * - @llrid{LLRQ_SIGNAL_ENTER_LIBRARY_03}: In this case, @p enter_library()
 *   shall then call @p ja_signal_enter() once with @p frame, @p signal_entry
 *   and the place.
 *   @traced_from{HLRQ_SIGNAL_ENTER_LIBRARY_01}
 * - @llrid{LLRQ_SIGNAL_ENTER_LIBRARY_04}: In this case, @p enter_library()
 *   shall set @p signals_on of the process to 0.
 *   @traced_from{HLRQ_SIGNAL_ENTER_LIBRARY_02}
 * - @llrid{LLRQ_SIGNAL_ENTER_LIBRARY_05}: If @p jet_user_to_kernel_typed()
 *   gives NULL for the place, @p enter_library() shall return @p{FALSE} without
 *   changing @p frame or the shared data.
 *   @traced_from{HLRQ_SIGNAL_ENTER_LIBRARY_03}
 * - @llrid{LLRQ_SIGNAL_ENTER_LIBRARY_06}: If @p jet_check_access_exec() returns
 *   false for @p signal_entry, @p enter_library() shall return @p{FALSE}
 *   without changing @p frame or the shared data.
 *   @traced_from{HLRQ_SIGNAL_ENTER_LIBRARY_04}
 *
 * @design
 * 1. Set @p entry to @p{current_partition_arinc->kshd->signal_entry}.
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_02},
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_03},
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_06}
 * 2. Set @p place to @p{(ja_signal_stack(frame) - JET_SIGNAL_RED_ZONE -
 *    sizeof(jet_signal_context_t)) & ~((uint64_t) JA_STACK_ALIGN - 1U)}.
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_01}
 * 3. Set @p context to
 *    @p{jet_user_to_kernel_typed((jet_signal_context_t*) place)}.
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_02},
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_05}
 * 4. If @p context is NULL or @p{jet_check_access_exec((void*) entry)} is
 *    false: @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_05},
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_06}
 *    1. Return @p{FALSE}.
 * 5. Call @p ja_signal_save() with the arguments @p frame and @p context.
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_02}
 * 6. Set @p{context->address} to @p address.
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_02}
 * 7. Set @p{context->cause} to @p{(uint64_t) cause}.
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_02}
 * 8. Set @p{current_shared_data()->signals_on} to @p{0U}.
 *    @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_04}
 * 9. Call @p ja_signal_enter() with the arguments @p frame, @p entry and
 *    @p place. @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_03}
 * 10. Return @p{TRUE}. @llrref{LLRQ_SIGNAL_ENTER_LIBRARY_02}
 *
 * @calls
 * - ja_signal_stack()
 * - jet_user_to_kernel()
 * - jet_check_access_exec()
 * - ja_signal_save()
 * - current_shared_data()
 * - ja_signal_enter()
 */
static pok_bool_t enter_library(interrupt_frame* frame,
    jet_signal_cause_e cause, uint64_t address)
{
    const uint64_t entry = current_partition_arinc->kshd->signal_entry;
    // An address that is too low becomes a very high one, which isn't valid.
    const uint64_t place = (ja_signal_stack(frame) - JET_SIGNAL_RED_ZONE
        - sizeof(jet_signal_context_t)) & ~((uint64_t) JA_STACK_ALIGN - 1U);
    jet_signal_context_t* JET_KUSER context = jet_user_to_kernel_typed(
        (jet_signal_context_t* JET_USER) place);

    if((context == NULL) || !jet_check_access_exec((void* JET_USER) entry)) {
        return FALSE;
    }

    ja_signal_save(frame, context);
    context->address = address;
    context->cause = (uint64_t) cause;
    // The library lets the next one come when it is ready.
    current_shared_data()->signals_on = 0U;
    ja_signal_enter(frame, entry, place);

    return TRUE;
}

/**
 * @funcname jet_signal_check
 *
 * @description
 * Interrupts the current process if its library wants that and if it may be
 * interrupted now. The CPU support package calls it at the end of each return
 * to user mode, with the interrupts disabled. So a process handles a signal as
 * soon as it runs, and at once after a system call.
 *
 * If its stack has no room, the process goes on, and the kernel tries it again
 * at the next return.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The registers of the process.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_CHECK_01}: If the library wants the current
 *   process to be interrupted, and it may be, @p jet_signal_check() shall let
 *   it go on in the function of the library that handles signals.
 *   @traced_from{SRQ_JET_SIG_001}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_CHECK_01}
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_CHECK_02}: If the library does not want the
 *   current process to be interrupted, @p jet_signal_check() shall let it go on
 *   where it is.
 *   @traced_from{SRQ_JET_SIG_002}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_CHECK_02}
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_CHECK_03}: If the current process may not be
 *   interrupted now, @p jet_signal_check() shall let it go on where it is.
 *   @traced_from{SRQ_JET_SIG_002, SRQ_JET_SIG_003, SRQ_JET_SIG_004}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_CHECK_03}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_CHECK_01}: If @p signal_request of the
 *   current process is not 0 and @p may_interrupt() returns true,
 *   @p jet_signal_check() shall call @p enter_library() once with @p frame,
 *   @p{JET_SIGNAL_CAUSE_REQUEST} and 0, ignoring its result.
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_CHECK_01}
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_CHECK_02}: If @p signal_request of the
 *   current process is 0, @p jet_signal_check() shall leave @p frame as it is.
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_CHECK_02}
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_CHECK_03}: If @p may_interrupt() returns
 *   false, @p jet_signal_check() shall leave @p frame as it is.
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_CHECK_03}
 *
 * @design
 * 1. If @p{current_shared_data()->signal_request} is not equal to @p{0U} and
 *    @p{may_interrupt()} is true: @llrref{LLRQ_SIGNAL_JET_SIGNAL_CHECK_01},
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_CHECK_02},
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_CHECK_03}
 *    1. Call @p enter_library() with the arguments @p frame,
 *       @p{JET_SIGNAL_CAUSE_REQUEST} and @p{0U}, and discard the result.
 *       @llrref{LLRQ_SIGNAL_JET_SIGNAL_CHECK_01}
 *
 * @calls
 * - current_shared_data()
 * - may_interrupt()
 * - enter_library()
 */
void jet_signal_check(interrupt_frame* frame)
{
    if((current_shared_data()->signal_request != 0U) && may_interrupt()) {
        // If its stack has no room, the thread goes on for now.
        (void) enter_library(frame, JET_SIGNAL_CAUSE_REQUEST, 0U);
    }
}

/**
 * @funcname is_in_partition
 *
 * @description
 * Tells whether the current partition has memory at an address: its own, or a
 * memory block that its configuration gives to it.
 *
 * @params
 * @table
 * @row{address, uint64_t, [in] The address.}
 * @endtable
 *
 * @return TRUE if it has, FALSE if not.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{jet_memory_blocks, memory_block_t[], The memory blocks of the module}
 * @row{jet_memory_blocks_n, size_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{block, const memory_block_t *, A memory block}
 * @row{i, size_t, Its index}
 * @row{is_found, pok_bool_t, The answer}
 * @row{space_id, const jet_space_id, The address space of the partition}
 * @row{view, const uint64_t, Where the partition can only read the block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_IS_IN_PARTITION_01}: If @p address is in the memory of
 *   the current partition, @p is_in_partition() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_SIGNAL_IS_IN_PARTITION_01}
 * - @hlrid{HLRQ_SIGNAL_IS_IN_PARTITION_02}: If @p address is in a memory block
 *   that the current partition may access, also at the place where it can only
 *   read it, @p is_in_partition() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_SIGNAL_IS_IN_PARTITION_02, LLRQ_SIGNAL_IS_IN_PARTITION_04}
 * - @hlrid{HLRQ_SIGNAL_IS_IN_PARTITION_03}: If @p address is in neither of
 *   them, @p is_in_partition() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_SIGNAL_IS_IN_PARTITION_03}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_IS_IN_PARTITION_01}: If @p jet_user_to_kernel_ro() does
 *   not return NULL for one byte at @p address, @p is_in_partition() shall
 *   return @p{TRUE}.
 *   @traced_from{HLRQ_SIGNAL_IS_IN_PARTITION_01}
 * - @llrid{LLRQ_SIGNAL_IS_IN_PARTITION_02}: If one of the first
 *   @p{jet_memory_blocks_n} elements of @p{jet_memory_blocks} has rights other
 *   than @p{MB_CONFIG_NO_ACCESS} for the address space of the partition, and
 *   @p address is not less than its @p virt_addr and less than this plus its
 *   @p size, @p is_in_partition() shall return @p{TRUE}.
 *   @traced_from{HLRQ_SIGNAL_IS_IN_PARTITION_02}
 * - @llrid{LLRQ_SIGNAL_IS_IN_PARTITION_04}: If one of the first
 *   @p{jet_memory_blocks_n} elements of @p{jet_memory_blocks} has true in
 *   @p pid_to_view for the address space of the partition, and @p address is
 *   not less than its @p virt_addr plus @p{JET_MEMORY_BLOCK_READ_VIEW} and less
 *   than this plus its @p{size}, @p is_in_partition() shall return @p{TRUE}.
 *   @traced_from{HLRQ_SIGNAL_IS_IN_PARTITION_02}
 * - @llrid{LLRQ_SIGNAL_IS_IN_PARTITION_03}: If @p jet_user_to_kernel_ro()
 *   returns NULL and no element is as in one of the two requirements above,
 *   @p is_in_partition() shall return @p{FALSE}.
 *   @traced_from{HLRQ_SIGNAL_IS_IN_PARTITION_03}
 *
 * @design
 * 1. Set @p space_id to @p{current_partition->space_id}.
 *    @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_02}
 * 2. Set @p is_found to whether
 *    @p{jet_user_to_kernel_ro((const void*) address, 1U)} is not NULL.
 *    @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_01},
 *    @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_03}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p{jet_memory_blocks_n},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_02},
 *    @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_03},
 *    @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_04}
 *    1. Set @p block to the address of @p{jet_memory_blocks[i]}.
 *    2. Set @p view to @p{block->virt_addr + JET_MEMORY_BLOCK_READ_VIEW}.
 *       @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_04}
 *    3. If @p{block->pid_to_rights[space_id]} is not equal to
 *       @p{MB_CONFIG_NO_ACCESS}, @p address is greater than or equal to
 *       @p{block->virt_addr} and @p{(address - block->virt_addr)} is less than
 *       @p{block->size}:
 *       1. Set @p is_found to @p{TRUE}. @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_02}
 *    4. If @p{block->pid_to_view[space_id]} is true, @p address is greater than
 *       or equal to @p view and @p{(address - view)} is less than
 *       @p{block->size}:
 *       1. Set @p is_found to @p{TRUE}. @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_04}
 * 4. Return @p is_found. @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_01},
 *    @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_02},
 *    @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_03},
 *    @llrref{LLRQ_SIGNAL_IS_IN_PARTITION_04}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 */
static pok_bool_t is_in_partition(uint64_t address)
{
    const jet_space_id space_id = current_partition->space_id;
    pok_bool_t is_found =
        jet_user_to_kernel_ro((const void* JET_USER) address, 1U) != NULL;

    for(size_t i = 0U; i < jet_memory_blocks_n; i++)
    {
        const memory_block_t* block = &jet_memory_blocks[i];

        const uint64_t view =
            block->virt_addr + JET_MEMORY_BLOCK_READ_VIEW;

        if((block->pid_to_rights[space_id] != MB_CONFIG_NO_ACCESS)
            && (address >= block->virt_addr)
            && ((address - block->virt_addr) < block->size)) {
            is_found = TRUE;
        }
        if(block->pid_to_view[space_id] && (address >= view)
            && ((address - view) < block->size)) {
            is_found = TRUE;
        }
    }

    return is_found;
}

/**
 * @funcname jet_signal_fault
 *
 * @description
 * Lets the library of the current process handle a mistake of it as a signal,
 * if the library wants that. The CPU support package calls it for an exception
 * in user mode, before the health monitor.
 *
 * The processor may not know the difference between an address where the
 * partition has no memory and one that it may not use in this way: the kernel
 * has memory of its own at some addresses. So this function finds it out.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The registers of the process.}
 * @row{cause, jet_signal_cause_e, [in] The mistake. JET_SIGNAL_CAUSE_ADDRESS
 *   for each wrong access to memory.}
 * @row{address, uint64_t, [in] The address of the mistake, or 0 if it is not
 *   known.}
 * @endtable
 *
 * @return TRUE if the library handles it; FALSE if the health monitor has to do
 *         it.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{faults, const uint32_t, The mistakes that the library handles}
 * @row{known, jet_signal_cause_e, The mistake}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_FAULT_01}: If the library handles this
 *   mistake, and the process may be interrupted now, @p jet_signal_fault()
 *   shall let the process go on in the function of the library that handles
 *   signals, with the mistake and its address, and return @p{TRUE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_FAULT_01}
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_FAULT_02}: If the library does not handle
 *   this mistake, @p jet_signal_fault() shall return @p{FALSE} and leave the
 *   process as it is.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_FAULT_02}
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_FAULT_03}: If the process may not be
 *   interrupted now, or its stack has no room, @p jet_signal_fault() shall
 *   return @p{FALSE} and leave the process as it is.
 *   @traced_from{SRQ_JET_SIG_002, SRQ_JET_SIG_003, SRQ_JET_SIG_004,
 *     SRQ_JET_SIG_005}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_FAULT_03}
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_FAULT_04}: If @p cause is
 *   @p{JET_SIGNAL_CAUSE_ADDRESS} and the partition has memory at @p address,
 *   the mistake shall be @p{JET_SIGNAL_CAUSE_ACCESS}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_FAULT_04}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_FAULT_01}: If the bit with the number of the
 *   mistake is 1 in @p signal_faults of the partition and @p may_interrupt()
 *   returns true, @p jet_signal_fault() shall call @p enter_library() once with
 *   @p frame, the mistake and @p address, and return its result.
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_FAULT_01}
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_FAULT_02}: If this bit is 0,
 *   @p jet_signal_fault() shall return @p{FALSE} without calling
 *   @p enter_library().
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_FAULT_02}
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_FAULT_03}: If @p may_interrupt() or
 *   @p enter_library() returns false, @p jet_signal_fault() shall return
 *   @p{FALSE}.
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_FAULT_03}
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_FAULT_04}: The mistake shall be
 *   @p{JET_SIGNAL_CAUSE_ACCESS} if @p cause is @p{JET_SIGNAL_CAUSE_ADDRESS} and
 *   @p is_in_partition() returns true for @p address, and @p cause if not.
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_FAULT_04}
 *
 * @design
 * 1. Set @p faults to @p{current_partition_arinc->kshd->signal_faults}.
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_FAULT_01},
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_FAULT_02}
 * 2. Set @p known to @p cause. @llrref{LLRQ_SIGNAL_JET_SIGNAL_FAULT_04}
 * 3. If @p cause is equal to @p{JET_SIGNAL_CAUSE_ADDRESS} and
 *    @p{is_in_partition(address)} is true:
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_FAULT_04}
 *    1. Set @p known to @p{JET_SIGNAL_CAUSE_ACCESS}.
 * 4. Return whether @p{(faults & (1U << (uint32_t) known))} is not equal to
 *    @p{0U}, @p{may_interrupt()} is true and
 *    @p{enter_library(frame, known, address)} is true.
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_FAULT_01},
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_FAULT_02},
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_FAULT_03}
 *
 * @calls
 * - is_in_partition()
 * - may_interrupt()
 * - enter_library()
 */
pok_bool_t jet_signal_fault(interrupt_frame* frame, jet_signal_cause_e cause,
    uint64_t address)
{
    const uint32_t faults = current_partition_arinc->kshd->signal_faults;
    jet_signal_cause_e known = cause;

    if((cause == JET_SIGNAL_CAUSE_ADDRESS) && is_in_partition(address)) {
        known = JET_SIGNAL_CAUSE_ACCESS;
    }

    return ((faults & (1U << (uint32_t) known)) != 0U) && may_interrupt()
        && enter_library(frame, known, address);
}

/**
 * @funcname jet_signal_return
 *
 * @description
 * The syscall @p{POK_SYSCALL_SIGNAL_RETURN}: lets the current process go on
 * where a signal has interrupted it. The process gives the address of what the
 * kernel has stored on its stack.
 *
 * The process can change this, as it can change its registers itself. Only what
 * would give it more rights is refused: see ja_signal_restore().
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The registers of the process.}
 * @row{context, const jet_signal_context_t *, [in] The registers for the
 *   process, at their user address.}
 * @endtable
 *
 * @return EOK; EFAULT if the partition has no memory there, or no code where
 *         the process should go on: then its registers stay as they are.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{saved, const jet_signal_context_t *, The same at their kernel address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_RETURN_01}: If @p context is in the memory of
 *   the partition, and its @p pc is an address where the partition can have
 *   code, @p jet_signal_return() shall give the process the registers at
 *   @p context, let the library of the process be entered for the next signal,
 *   and return @p{EOK}.
 *   @traced_from{SRQ_JET_SIG_006}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_RETURN_01}
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_RETURN_02}: If @p context is not in the
 *   memory of the partition, @p jet_signal_return() shall return @p{EFAULT} and
 *   leave the registers as they are.
 *   @traced_from{SRQ_JET_SIG_006, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_RETURN_02}
 * - @hlrid{HLRQ_SIGNAL_JET_SIGNAL_RETURN_03}: If the partition can have no code
 *   at @p pc of @p context, @p jet_signal_return() shall return @p{EFAULT} and
 *   leave the registers as they are.
 *   @traced_from{SRQ_JET_SIG_006, SRQ_JET_SIG_007}
 *   @traces_to{LLRQ_SIGNAL_JET_SIGNAL_RETURN_03}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_RETURN_01}: If
 *   @p jet_user_to_kernel_typed_ro() does not give NULL for @p context, and
 *   @p jet_check_access_exec() returns true for its @p pc,
 *   @p jet_signal_return() shall call @p ja_signal_restore() once with @p frame
 *   and the kernel address of @p context, set @p signals_on of the current
 *   process to 1, and return @p{EOK}.
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_RETURN_01}
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_RETURN_02}: If
 *   @p jet_user_to_kernel_typed_ro() gives NULL for @p context,
 *   @p jet_signal_return() shall return @p{EFAULT} and change nothing.
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_RETURN_02}
 * - @llrid{LLRQ_SIGNAL_JET_SIGNAL_RETURN_03}: If @p jet_check_access_exec()
 *   returns false for its @p pc, @p jet_signal_return() shall return @p{EFAULT}
 *   and change nothing.
 *   @traced_from{HLRQ_SIGNAL_JET_SIGNAL_RETURN_03}
 *
 * @design
 * 1. Set @p saved to @p{jet_user_to_kernel_typed_ro(context)}.
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_RETURN_01},
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_RETURN_02}
 * 2. If @p saved is NULL or @p{jet_check_access_exec((void*) saved->pc)} is
 *    false: @llrref{LLRQ_SIGNAL_JET_SIGNAL_RETURN_02},
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_RETURN_03}
 *    1. Return @p{EFAULT}.
 * 3. Call @p ja_signal_restore() with the arguments @p frame and @p saved.
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_RETURN_01}
 * 4. Set @p{current_shared_data()->signals_on} to @p{1U}.
 *    @llrref{LLRQ_SIGNAL_JET_SIGNAL_RETURN_01}
 * 5. Return @p{EOK}. @llrref{LLRQ_SIGNAL_JET_SIGNAL_RETURN_01}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_check_access_exec()
 * - ja_signal_restore()
 * - current_shared_data()
 */
int32_t jet_signal_return(interrupt_frame* frame,
    const jet_signal_context_t* JET_USER context)
{
    const jet_signal_context_t* JET_KUSER saved =
        jet_user_to_kernel_typed_ro(context);

    /*
	No interrupt comes in a system call before it asks for that: nobody can
	change what is checked here before it is used.
    */
    if((saved == NULL)
        || !jet_check_access_exec((void* JET_USER) saved->pc)) {
        return EFAULT;
    }

    ja_signal_restore(frame, saved);
    current_shared_data()->signals_on = 1U;

    return EOK;
}
