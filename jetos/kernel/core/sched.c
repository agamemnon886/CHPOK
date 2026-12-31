/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: FP context restore is moved
 * into pok_partition_return_user_fp(), which is also called on return
 * from interrupts.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * operands of the same essential type; internal linkage for file-local
 * definitions; if-else-if chains end with else; file-local objects are
 * static; slot loops use unsigned counters.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: increments and
 * assignments are separate statements; first_frame_starts is defined in
 * the function that uses it; operands of mixed precedence are
 * parenthesized; deviations are documented where a guideline can't be
 * followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: jet_fp_sync() and
 * jet_fp_reload() let the GDB server read and write the floating point
 * registers which are still in the processor; pok_in_user_space starts as
 * FALSE.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct jet_context is used as the
 * typedef jet_context_t (declared in asp/cswitch.h); the structures and enums
 * are used by their typedef names: interrupt_frame, jet_fp_store_t; the macro
 * is moved to kernel/include/core/sched.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: inter_partition_switch() and
 * pok_sched_restart() switch to the space of the partition with one call; their
 * if/else branches made the same call (the one of pok_sched_restart() compared
 * with 0xff instead of 0). The LLRs no longer mention a build without
 * POK_NEEDS_MONITOR.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: pok_sched_next_major_frame, the
 * start of the next major frame, is removed: it was written and never read. The
 * end of each slot is the end of the one before it plus its duration, also in a
 * new major frame; get_next_periodic_processing_start() has a return after
 * unreachable(), as the compiler isn't told that it doesn't return.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the stack of the idle
 * partition has KERNEL_STACK_SIZE_DEFAULT bytes, as those of all others, and
 * idle_stack, which holds an address, is a jet_stack_t.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: pok_sched_slot_is_over(). The
 * timer of the board interrupts once, at the next moment at which there is
 * something to do (sched_set_timer()), instead of at a fixed rate.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: the processor time of the
 * partitions: jet_partition_cpu_time().
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: sched_set_timer(): the timer
 * interrupts for the console in each slot, also if all slots are short.
 * pok_sched_timer_ends_slot() replaces pok_sched_slot_is_over(): it looks at
 * what the timer was set to, not at the time.
 */

/**
 * @file
 * The module scheduler: partitions run in the slots of the major time frame
 * (ARINC 653 partition scheduling); switches between and inside partitions,
 * the delivery of partition events, preemption, the return to user mode with
 * the FP state of the thread, and partition restarts.
 */

#include <config.h>

#include <types.h>
#include <asp/arch.h>

#include <core/time.h>
#include <core/sched.h>
#include <core/thread.h>

#include <core/partition.h>

#include <dependencies.h>

#include <core/debug.h>
#include <core/instrumentation.h>
#include <core/error.h>

#include <assert.h>

#include <cswitch.h>
#include <core/space.h>
#include <cons.h>

/*
 * MISRA C:2025 Rule 15.1 deviation (this file): forward gotos to
 * same_partition and out share the code at those labels between the paths.
 */


static pok_time_t            pok_sched_next_deadline;
/* When the timer of the board interrupts, or SCHED_TIMER_OFF. */
static pok_time_t            sched_timer = SCHED_TIMER_OFF;
static uint8_t               pok_sched_current_slot = 0; /* Which slot are we executing at this time ?*/

pok_partition_t* current_partition = NULL;

#ifdef POK_NEEDS_GDB
interrupt_frame* global_thread_stack = NULL;
volatile pok_bool_t pok_in_user_space = FALSE;
#endif

#ifdef POK_NEEDS_MONITOR
/*
 * Whether current partition has `.is_paused` flag set.
 *
 * This flag affects on the place, where currently used context should
 * be stored on context switch.
 * From the other side, the flag can be changed *outside* of scheduler.
 */
static pok_bool_t current_partition_is_paused;

static jet_context_t* idle_sp;
static jet_stack_t idle_stack;

/**
 * @funcname idle_function
 *
 * @description
 * The context that runs while a paused partition (monitor) has its slot:
 * enables preemption and loops.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_IDLE_FUNCTION_01}: @p idle_function() shall run nothing
 *   in the slots of a partition that the monitor keeps paused, with preemption
 *   enabled.
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_DBG_016}
 *   @traces_to{LLRQ_SCHED_IDLE_FUNCTION_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_IDLE_FUNCTION_01}: @p idle_function() shall call
 *   @p pok_preemption_enable() and then @p ja_inf_loop(), which does not
 *   return.
 *   @traced_from{HLRQ_SCHED_IDLE_FUNCTION_01}
 *
 * @design
 * 1. Call @p pok_preemption_enable(). @llrref{LLRQ_SCHED_IDLE_FUNCTION_01}
 * 2. Call @p ja_inf_loop(). @llrref{LLRQ_SCHED_IDLE_FUNCTION_01}
 *
 * @calls
 * - pok_preemption_enable()
 * - ja_inf_loop()
 */
static void idle_function(void)
{
    pok_preemption_enable();

    ja_inf_loop();
}
#endif

/*
 * Pointer to the store area for last executed (user) thread.
 *
 * If no thread has been executed yet, or the last one dies, this is NULL.
 */
static jet_fp_store_t* fp_store_last = NULL;

/**
 * @funcname pok_partition_reset
 *
 * @description
 * Resets a partition's scheduling state so that it restarts: no context (it
 * starts again at its entry), a new generation, an empty event ring.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in,out] The partition.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_PARTITION_RESET_01}: @p pok_partition_reset() shall
 *   make a partition start afresh, at its entry, the next time that it runs,
 *   with no pending events.
 *   @traced_from{SRQ_JET_SCHED_008, SRQ_JET_HM_003}
 *   @traces_to{LLRQ_SCHED_POK_PARTITION_RESET_01,
 *     LLRQ_SCHED_POK_PARTITION_RESET_02}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RESET_01}: @p pok_partition_reset() shall
 *   set @p sp of @p part to NULL and @p restarted_externally to @p{TRUE},
 *   increment @p partition_generation, and set @p partition_event_end and
 *   @p partition_event_begin to 0.
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RESET_01}
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RESET_02}: If and only if
 *   @p partition_generation is 0 after the increment, @p pok_partition_reset()
 *   shall set it to 1.
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RESET_01}
 *
 * @design
 * 1. Set @p{part->sp} to @p NULL. @llrref{LLRQ_SCHED_POK_PARTITION_RESET_01}
 * 2. Set @p{part->restarted_externally} to @p{TRUE}.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESET_01}
 * 3. Increment @p{part->partition_generation}.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESET_01}
 * 4. If @p{part->partition_generation} is equal to @p{0U}:
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESET_02}
 *    1. Set @p{part->partition_generation} to @p 1.
 * 5. Set @p{part->partition_event_end} to @p 0.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESET_01}
 * 6. Set @p{part->partition_event_begin} to @p 0.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESET_01}
 *
 * @calls
 * None.
 */
static void pok_partition_reset(pok_partition_t* part)
{
    part->sp = NULL;
    part->restarted_externally = TRUE;
    part->partition_generation++;
    if(part->partition_generation == 0U)
    {
        part->partition_generation = 1;
    }

    part->partition_event_end = 0;
    part->partition_event_begin = 0;
}


static pok_bool_t sched_need_recheck;

/**
 * @funcname start_partition
 *
 * @description
 * The first code of a partition's context: initializes its state and calls its
 * start operation; loops if that returns.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_START_PARTITION_01}: @p start_partition() shall clear the
 *   pending events and the timer of a partition that starts or restarts and
 *   disable its local preemption, as the first code that the partition runs.
 *   @traced_from{SRQ_JET_PART_004, SRQ_JET_PART_013, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_SCHED_START_PARTITION_01}
 * - @hlrid{HLRQ_SCHED_START_PARTITION_02}: @p start_partition() shall then
 *   start the partition by its start operation.
 *   @traced_from{SRQ_JET_PART_013, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_SCHED_START_PARTITION_02, LLRQ_SCHED_START_PARTITION_03}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_START_PARTITION_01}: @p start_partition() shall set, in
 *   @p current_partition, @p is_event to @p{FALSE}, @p partition_event_end,
 *   @p partition_event_begin and @p timer to 0 and @p preempt_local_disabled to
 *   @p{TRUE}, and then call @p pok_preemption_enable().
 *   @traced_from{HLRQ_SCHED_START_PARTITION_01}
 * - @llrid{LLRQ_SCHED_START_PARTITION_02}: If @p part_ops of the partition is
 *   not NULL and its @p{start} is not NULL, @p start_partition() shall call
 *   @p{start} and then @p ja_inf_loop().
 *   @traced_from{HLRQ_SCHED_START_PARTITION_02}
 * - @llrid{LLRQ_SCHED_START_PARTITION_03}: If @p part_ops of the partition is
 *   NULL or its @p{start} is NULL, @p start_partition() shall call
 *   @p ja_inf_loop() without calling a start operation.
 *   @traced_from{HLRQ_SCHED_START_PARTITION_02}
 *
 * @design
 * 1. Set @p part to @p current_partition.
 *    @llrref{LLRQ_SCHED_START_PARTITION_01}
 * 2. Set @p{part->is_event} to @p{FALSE}.
 *    @llrref{LLRQ_SCHED_START_PARTITION_01}
 * 3. Set @p{part->partition_event_end} to @p 0.
 *    @llrref{LLRQ_SCHED_START_PARTITION_01}
 * 4. Set @p{part->partition_event_begin} to @p 0.
 *    @llrref{LLRQ_SCHED_START_PARTITION_01}
 * 5. Set @p{part->timer} to @p 0. @llrref{LLRQ_SCHED_START_PARTITION_01}
 * 6. Set @p{part->preempt_local_disabled} to @p{TRUE}.
 *    @llrref{LLRQ_SCHED_START_PARTITION_01}
 * 7. Call @p pok_preemption_enable(). @llrref{LLRQ_SCHED_START_PARTITION_01}
 * 8. If @p{part->part_ops} is not NULL and @p{part->part_ops->start} is not
 *    NULL: @llrref{LLRQ_SCHED_START_PARTITION_02},
 *    @llrref{LLRQ_SCHED_START_PARTITION_03}
 *    1. Call the function @p{part->part_ops->start}.
 *       @llrref{LLRQ_SCHED_START_PARTITION_02}
 * 9. Call @p ja_inf_loop(). @llrref{LLRQ_SCHED_START_PARTITION_02},
 *    @llrref{LLRQ_SCHED_START_PARTITION_03}
 *
 * @calls
 * - pok_preemption_enable()
 * - @p{part->part_ops->start()} (indirect)
 * - ja_inf_loop()
 */
static void start_partition(void)
{
    pok_partition_t* part = current_partition;
    // Initialize state for started partition.
    part->is_event = FALSE;
    part->partition_event_end = 0;
    part->partition_event_begin = 0;
    part->timer = 0;

    part->preempt_local_disabled = TRUE;

    /* It is safe to enable preemption on new stack. */
    pok_preemption_enable();

    if((part->part_ops != NULL) && (part->part_ops->start != NULL)) {
        part->part_ops->start();
    }

    ja_inf_loop();
}

/**
 * @funcname intra_partition_switch
 *
 * @description
 * Switches contexts inside the current partition when needed: between the
 * partition and the idle context when it is paused or resumed (monitor), or
 * restarts the partition's context when a restart was asked for.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{current_partition_is_paused, pok_bool_t, Whether the context that runs
 *   is the idle one of a paused partition}
 * @row{idle_sp, jet_context_t *, The idle context}
 * @endtable
 *
 * @locals
 * @table
 * @row{new_sp, jet_context_t **, The context to run}
 * @row{old_sp, jet_context_t **, Where the context that runs is saved}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_INTRA_PARTITION_SWITCH_01}: @p intra_partition_switch()
 *   shall switch, within the slot of the current partition, between the
 *   partition and the idle context when the monitor pauses or resumes it,
 *   keeping the partition's context.
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_DBG_016, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_SCHED_INTRA_PARTITION_SWITCH_01,
 *     LLRQ_SCHED_INTRA_PARTITION_SWITCH_02,
 *     LLRQ_SCHED_INTRA_PARTITION_SWITCH_03}
 * - @hlrid{HLRQ_SCHED_INTRA_PARTITION_SWITCH_02}: @p intra_partition_switch()
 *   shall start the context of the current partition again at its entry when
 *   the partition was restarted.
 *   @traced_from{SRQ_JET_PART_005, SRQ_JET_HM_004}
 *   @traces_to{LLRQ_SCHED_INTRA_PARTITION_SWITCH_04,
 *     LLRQ_SCHED_INTRA_PARTITION_SWITCH_05}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_INTRA_PARTITION_SWITCH_01}: With @p{POK_NEEDS_MONITOR},
 *   if @p current_partition_is_paused differs from @p is_paused of
 *   @p current_partition and the old context (the one at @p idle_sp if
 *   @p current_partition_is_paused is true, @p sp of the partition if it is
 *   false) is NULL, @p intra_partition_switch() shall set
 *   @p current_partition_is_paused to @p is_paused and call
 *   @p ja_context_jump() with the new context (the one at @p idle_sp if
 *   @p is_paused is true, @p sp of the partition if it is false).
 *   @traced_from{HLRQ_SCHED_INTRA_PARTITION_SWITCH_01}
 * - @llrid{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02}: With @p{POK_NEEDS_MONITOR},
 *   if they differ, the old context is not NULL and the new context is NULL,
 *   @p intra_partition_switch() shall set @p current_partition_is_paused to
 *   @p is_paused, set the new context to the result of @p ja_context_init() for
 *   @p initial_sp of the partition and @p{start_partition}, and call
 *   @p ja_context_switch() with the address of the old context and the new
 *   context.
 *   @traced_from{HLRQ_SCHED_INTRA_PARTITION_SWITCH_01}
 * - @llrid{LLRQ_SCHED_INTRA_PARTITION_SWITCH_03}: With @p{POK_NEEDS_MONITOR},
 *   if they differ and neither context is NULL, @p intra_partition_switch()
 *   shall set @p current_partition_is_paused to @p is_paused and call
 *   @p ja_context_switch() with the address of the old context and the new
 *   context.
 *   @traced_from{HLRQ_SCHED_INTRA_PARTITION_SWITCH_01}
 * - @llrid{LLRQ_SCHED_INTRA_PARTITION_SWITCH_04}: If they are equal and @p sp
 *   of @p current_partition is NULL, @p intra_partition_switch() shall call
 *   @p ja_context_restart_and_save() with @p initial_sp of the partition,
 *   @p{start_partition} and the address of its @p sp.
 *   @traced_from{HLRQ_SCHED_INTRA_PARTITION_SWITCH_02}
 * - @llrid{LLRQ_SCHED_INTRA_PARTITION_SWITCH_05}: If they are equal and @p sp
 *   of @p current_partition is not NULL, @p intra_partition_switch() shall
 *   return without a context switch.
 *   @traced_from{HLRQ_SCHED_INTRA_PARTITION_SWITCH_02}
 *
 * @design
 * 1. Set @p old_sp to the address of @p{current_partition->sp}.
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_01},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_03},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_04},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_05}
 * 2. Set @p new_sp to @p old_sp. @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_01},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_03},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_04},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_05}
 * 3. If @p current_partition_is_paused is true:
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_01},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_03}
 *    1. Set @p old_sp to the address of @p idle_sp.
 * 4. If @p{current_partition->is_paused} is true:
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_01},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_03}
 *    1. Set @p new_sp to the address of @p idle_sp.
 * 5. If @p old_sp is not equal to @p{new_sp}:
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_01},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_03},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_04},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_05}
 *    1. Set @p current_partition_is_paused to @p{current_partition->is_paused}.
 *       @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_01},
 *       @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02},
 *       @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_03}
 *    2. If the value at @p old_sp is NULL:
 *       @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_01}
 *       1. Call @p ja_context_jump() with the value at @p new_sp.
 *       2. Return.
 *    3. Otherwise, if the value at @p new_sp is NULL:
 *       @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02}
 *       1. Call @p ja_context_init() with the arguments
 *          @p{current_partition->initial_sp} and the address of
 *          @p{start_partition}, and store the result in @p{*new_sp}.
 *    4. Call @p ja_context_switch() with the arguments @p old_sp and the value
 *       at @p new_sp. @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02},
 *       @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_03}
 *    5. Return. @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_02},
 *       @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_03}
 * 6. If the value at @p old_sp is NULL:
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_04},
 *    @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_05}
 *    1. Call @p ja_context_restart_and_save() with the arguments
 *       @p{current_partition->initial_sp}, the address of @p{start_partition}
 *       and @p old_sp. @llrref{LLRQ_SCHED_INTRA_PARTITION_SWITCH_04}
 *
 * @calls
 * - ja_context_jump()
 * - ja_context_init()
 * - ja_context_switch()
 * - ja_context_restart_and_save()
 */
static void intra_partition_switch(void)
{
    jet_context_t** old_sp = &current_partition->sp;

#ifdef POK_NEEDS_MONITOR
    jet_context_t** new_sp = old_sp;
    if(current_partition_is_paused) {
        old_sp = &idle_sp;
    }
    if(current_partition->is_paused) {
        new_sp = &idle_sp;
    }

    if(old_sp != new_sp)
    {
        /* Need to switch context */
        current_partition_is_paused = current_partition->is_paused;

        if(*old_sp == NULL)
        {
            /*
             * Restart is requested by currently executed context.
             * (new context is idle, so it doesn't need restart.)
             *
             * Perform jump instead of switch.
             */
             jet_context_jump(*new_sp);
             return;
        }
        else if(*new_sp == NULL)
        {
            /*
             * Restart is requested by new context.
             * (current context is idle, so it doesn't need restart.)
             *
             * Need to initialize new context before switch.
             */
            *new_sp = jet_context_init(
                current_partition->initial_sp,
                &start_partition);
        }
        else
        {
            // Both contexts exist: a plain switch.
        }
        jet_context_switch(old_sp, *new_sp);
        return;
    }

#endif /* POK_NEEDS_MONITOR */
    // old_sp == new_sp
    if(*old_sp == NULL) /* Same context, restart requested. */
    {
        jet_context_restart_and_save(current_partition->initial_sp,
            &start_partition,
            old_sp);
    }
}


/**
 * @funcname inter_partition_switch
 *
 * @description
 * Switches to another partition: its memory space and its context (created if
 * it restarts; the idle context if it is paused). Counts the processor time of
 * both partitions.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in,out] The partition to run.}
 * @row{now, pok_time_t, [in] The current time.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{current_partition_is_paused, pok_bool_t, Whether the context that runs
 *   is the idle one of a paused partition}
 * @row{global_thread_stack, interrupt_frame *, The interrupted context at the
 *   last trap (GDB)}
 * @row{idle_sp, jet_context_t *, The idle context}
 * @endtable
 *
 * @locals
 * @table
 * @row{new_sp, jet_context_t **, The context of the new partition}
 * @row{old_sp, jet_context_t **, Where the context of the old partition is
 *   saved}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_INTER_PARTITION_SWITCH_01}: @p inter_partition_switch()
 *   shall switch the processor to the memory space of another partition.
 *   @traced_from{SRQ_JET_SCHED_003}
 *   @traces_to{LLRQ_SCHED_INTER_PARTITION_SWITCH_01,
 *     LLRQ_SCHED_INTER_PARTITION_SWITCH_02}
 * - @hlrid{HLRQ_SCHED_INTER_PARTITION_SWITCH_02}: @p inter_partition_switch()
 *   shall switch the processor to the context of the other partition, resuming
 *   the partition where it was interrupted.
 *   @traced_from{SRQ_JET_SCHED_003, SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_SCHED_INTER_PARTITION_SWITCH_01,
 *     LLRQ_SCHED_INTER_PARTITION_SWITCH_07,
 *     LLRQ_SCHED_INTER_PARTITION_SWITCH_08}
 * - @hlrid{HLRQ_SCHED_INTER_PARTITION_SWITCH_03}: @p inter_partition_switch()
 *   shall start the other partition at its entry after a restart.
 *   @traced_from{SRQ_JET_SCHED_004}
 *   @traces_to{LLRQ_SCHED_INTER_PARTITION_SWITCH_06,
 *     LLRQ_SCHED_INTER_PARTITION_SWITCH_07,
 *     LLRQ_SCHED_INTER_PARTITION_SWITCH_08}
 * - @hlrid{HLRQ_SCHED_INTER_PARTITION_SWITCH_04}: @p inter_partition_switch()
 *   shall run the idle context instead of a partition that the monitor keeps
 *   paused.
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_DBG_016}
 *   @traces_to{LLRQ_SCHED_INTER_PARTITION_SWITCH_03,
 *     LLRQ_SCHED_INTER_PARTITION_SWITCH_04,
 *     LLRQ_SCHED_INTER_PARTITION_SWITCH_05}
 * - @hlrid{HLRQ_SCHED_INTER_PARTITION_SWITCH_05}: @p inter_partition_switch()
 *   shall count the time until @p now as processor time of the partition that
 *   leaves the processor, and the time from @p now on as that of the other
 *   partition.
 *   @traced_from{SRQ_JET_TIME_010}
 *   @traces_to{LLRQ_SCHED_INTER_PARTITION_SWITCH_09}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_INTER_PARTITION_SWITCH_01}: @p inter_partition_switch()
 *   shall set @p entry_sp of @p current_partition to @p global_thread_stack
 *   (with @p{POK_NEEDS_GDB}) and then @p current_partition to @p part.
 *   @traced_from{HLRQ_SCHED_INTER_PARTITION_SWITCH_01,
 *     HLRQ_SCHED_INTER_PARTITION_SWITCH_02}
 * - @llrid{LLRQ_SCHED_INTER_PARTITION_SWITCH_02}: @p inter_partition_switch()
 *   shall then call @p ja_space_switch() once with @p space_id of @p part.
 *   @traced_from{HLRQ_SCHED_INTER_PARTITION_SWITCH_01}
 * - @llrid{LLRQ_SCHED_INTER_PARTITION_SWITCH_03}: With @p{POK_NEEDS_MONITOR},
 *   @p inter_partition_switch() shall take as the old context the one at
 *   @p idle_sp if @p current_partition_is_paused is true and @p sp of the old
 *   partition if it is false, and as the new context the one at @p idle_sp if
 *   @p is_paused of @p part is true and @p sp of @p part if it is false.
 *   @traced_from{HLRQ_SCHED_INTER_PARTITION_SWITCH_04}
 * - @llrid{LLRQ_SCHED_INTER_PARTITION_SWITCH_04}: With @p{POK_NEEDS_MONITOR},
 *   if the old and the new context are the same object,
 *   @p inter_partition_switch() shall return without a context switch.
 *   @traced_from{HLRQ_SCHED_INTER_PARTITION_SWITCH_04}
 * - @llrid{LLRQ_SCHED_INTER_PARTITION_SWITCH_05}: With @p{POK_NEEDS_MONITOR},
 *   if they are different objects, @p inter_partition_switch() shall set
 *   @p current_partition_is_paused to @p is_paused of @p part.
 *   @traced_from{HLRQ_SCHED_INTER_PARTITION_SWITCH_04}
 * - @llrid{LLRQ_SCHED_INTER_PARTITION_SWITCH_06}: If and only if the new
 *   context is NULL, @p inter_partition_switch() shall set it to the result of
 *   @p ja_context_init() for @p initial_sp of @p part and @p{start_partition}.
 *   @traced_from{HLRQ_SCHED_INTER_PARTITION_SWITCH_03}
 * - @llrid{LLRQ_SCHED_INTER_PARTITION_SWITCH_07}: If the old context is NULL,
 *   @p inter_partition_switch() shall call @p ja_context_jump() with the new
 *   context.
 *   @traced_from{HLRQ_SCHED_INTER_PARTITION_SWITCH_02,
 *     HLRQ_SCHED_INTER_PARTITION_SWITCH_03}
 * - @llrid{LLRQ_SCHED_INTER_PARTITION_SWITCH_08}: If the old context is not
 *   NULL, @p inter_partition_switch() shall call @p ja_context_switch() with
 *   the address of the old context and the new context.
 *   @traced_from{HLRQ_SCHED_INTER_PARTITION_SWITCH_02,
 *     HLRQ_SCHED_INTER_PARTITION_SWITCH_03}
 * - @llrid{LLRQ_SCHED_INTER_PARTITION_SWITCH_09}: @p inter_partition_switch()
 *   shall add @p now minus @p cpu_start of @p current_partition (at entry) to
 *   @p cpu_time of this partition, and set @p cpu_start of @p part to @p now.
 *   @traced_from{HLRQ_SCHED_INTER_PARTITION_SWITCH_05}
 *
 * @design
 * 1. Set @p old_sp to the address of @p{current_partition->sp}.
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_03},
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_07},
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_08}
 * 2. Set @p new_sp to the address of @p{part->sp}.
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_03},
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_07},
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_08}
 * 3. Add @p{now - current_partition->cpu_start} to
 *    @p{current_partition->cpu_time}.
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_09}
 * 4. Set @p{part->cpu_start} to @p now.
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_09}
 * 5. Set @p{current_partition->entry_sp} to @p global_thread_stack.
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_01}
 * 6. Set @p current_partition to @p part.
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_01}
 * 7. Call @p ja_space_switch() with the argument @p{part->space_id}.
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_02}
 * 8. If @p current_partition_is_paused is true:
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_03}
 *    1. Set @p old_sp to the address of @p idle_sp.
 * 9. If @p{part->is_paused} is true:
 *    @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_03}
 *    1. Set @p new_sp to the address of @p idle_sp.
 * 10. If @p old_sp is equal to @p{new_sp}:
 *     @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_04}
 *     1. Return.
 * 11. Set @p current_partition_is_paused to @p{part->is_paused}.
 *     @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_05}
 * 12. If the value at @p new_sp is NULL:
 *     @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_06}
 *     1. Call @p ja_context_init() with the arguments @p{part->initial_sp} and
 *        the address of @p{start_partition}, and store the result in
 *        @p{*new_sp}.
 * 13. If the value at @p old_sp is NULL:
 *     @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_07}
 *     1. Call @p ja_context_jump() with the value at @p new_sp.
 * 14. Otherwise: @llrref{LLRQ_SCHED_INTER_PARTITION_SWITCH_08}
 *     1. Call @p ja_context_switch() with the arguments @p old_sp and the value
 *        at @p new_sp.
 *
 * @calls
 * - ja_space_switch()
 * - ja_context_init()
 * - ja_context_jump()
 * - ja_context_switch()
 */
static void inter_partition_switch(pok_partition_t* part, pok_time_t now)
{
    jet_context_t** old_sp = &current_partition->sp;
    jet_context_t** new_sp = &part->sp;

    // The old partition has had the processor until now.
    current_partition->cpu_time += now - current_partition->cpu_start;
    part->cpu_start = now;
#ifdef POK_NEEDS_GDB
    current_partition->entry_sp = global_thread_stack;
#endif
    current_partition = part;

    // Space 0 (a kernel-only partition) has the kernel's tables only.
    pok_space_switch(part->space_id);
#ifdef POK_NEEDS_MONITOR
    if(current_partition_is_paused) {
        old_sp = &idle_sp;
    }
    if(part->is_paused)
    {
        assert(idle_sp != NULL); // Idle sp shouldn't be 0.
        new_sp = &idle_sp;
    }

    if(old_sp == new_sp)
    {
        // Idle thread is continued. Nothing to do.
        return;
    }

    current_partition_is_paused = part->is_paused;
#endif /* POK_NEEDS_MONITOR */
    // old_sp != new_sp

    if(*new_sp == NULL)
    {
        /*
         * Restart is requested by new context.
         * (current context is different)
         *
         * Need to initialize new context before switch.
         */
        *new_sp = jet_context_init(part->initial_sp, &start_partition);
    }

    if(*old_sp == NULL)
    {
        jet_context_jump(*new_sp);
    }
    else
    {
        jet_context_switch(old_sp, *new_sp);
    }
}


/**
 * @funcname sched_set_timer
 *
 * @description
 * Sets the timer of the board to the next moment at which the kernel has
 * something to do: the end of the slot, the timer of the partition that runs,
 * or the next characters for the console. A timer that is set to an earlier
 * time stays as it is: its interrupt sets it again. Called with interrupts
 * disabled.
 *
 * A timer of the partition that is due already needs no interrupt: whoever has
 * found that, or a switch to the partition, gives it the event at once.
 *
 * The console gets its next characters after CONS_SEND_PERIOD, but in a slot
 * that is shorter than two such periods, in the middle of the slot. So each
 * slot sends some of the text, however short the slots are, and none begins
 * later because of that.
 *
 * @params
 * @table
 * @row{part, const pok_partition_t *, [in] The partition that runs, or that the
 *   caller switches to.}
 * @row{now, pok_time_t, [in] The time, not later than that at which the caller
 *   looks at the timer of the partition.}
 * @endtable
 *
 * @globals
 * @table
 * @row{pok_module_sched, const pok_sched_slot_t[], The module schedule: the
 *   slots (generated)}
 * @row{pok_sched_current_slot, uint8_t, The slot that runs}
 * @row{pok_sched_next_deadline, pok_time_t, The end of the current slot}
 * @row{sched_timer, pok_time_t, When the timer of the board interrupts}
 * @endtable
 *
 * @locals
 * @table
 * @row{next, pok_time_t, The next moment at which there is something to do}
 * @row{period, pok_time_t, The time until the next characters for the console}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_SCHED_SET_TIMER_01}: If the timer of the board isn't set,
 *   or is set to a later time than the earliest of the end of the slot, the
 *   time of the timer of the partition, unless the partition is paused, and, if
 *   the output buffer of the console has characters, 4 ms from now, or half of
 *   the duration of the slot from now if that is less, @p sched_set_timer()
 *   shall set the timer of the board to this earliest time.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_SCHED_003, SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_SCHED_SCHED_SET_TIMER_01, LLRQ_SCHED_SCHED_SET_TIMER_02,
 *     LLRQ_SCHED_SCHED_SET_TIMER_06, LLRQ_SCHED_SCHED_SET_TIMER_07,
 *     LLRQ_SCHED_SCHED_SET_TIMER_03, LLRQ_SCHED_SCHED_SET_TIMER_04}
 * - @hlrid{HLRQ_SCHED_SCHED_SET_TIMER_02}: If the timer of the board is set to
 *   this time or to an earlier one, @p sched_set_timer() shall leave it as it
 *   is.
 *   @traced_from{SRQ_JET_TIME_004}
 *   @traces_to{LLRQ_SCHED_SCHED_SET_TIMER_05}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_SCHED_SET_TIMER_01}: @p sched_set_timer() shall take
 *   @p pok_sched_next_deadline as the next moment.
 *   @traced_from{HLRQ_SCHED_SCHED_SET_TIMER_01}
 * - @llrid{LLRQ_SCHED_SCHED_SET_TIMER_02}: If and only if @p is_paused of
 *   @p part is false and its @p timer is greater than @p now and less than the
 *   next moment, @p sched_set_timer() shall take this @p timer as the next
 *   moment.
 *   @traced_from{HLRQ_SCHED_SCHED_SET_TIMER_01}
 * - @llrid{LLRQ_SCHED_SCHED_SET_TIMER_06}: If @p duration of the element
 *   @p pok_sched_current_slot of @p pok_module_sched, divided by
 *   @p{CONS_SLOT_PARTS}, is not greater than @p{CONS_SEND_PERIOD}, the period
 *   of the console shall be this quotient.
 *   @traced_from{HLRQ_SCHED_SCHED_SET_TIMER_01}
 * - @llrid{LLRQ_SCHED_SCHED_SET_TIMER_07}: If this quotient is greater than
 *   @p{CONS_SEND_PERIOD}, the period of the console shall be
 *   @p{CONS_SEND_PERIOD}.
 *   @traced_from{HLRQ_SCHED_SCHED_SET_TIMER_01}
 * - @llrid{LLRQ_SCHED_SCHED_SET_TIMER_03}: If and only if
 *   @p jet_console_is_waiting() returns true and @p now plus the period of the
 *   console is less than the next moment, @p sched_set_timer() shall take this
 *   sum as the next moment.
 *   @traced_from{HLRQ_SCHED_SCHED_SET_TIMER_01}
 * - @llrid{LLRQ_SCHED_SCHED_SET_TIMER_04}: If the next moment is less than
 *   @p sched_timer, @p sched_set_timer() shall set @p sched_timer to it and
 *   call @p ja_timer_set() once with it.
 *   @traced_from{HLRQ_SCHED_SCHED_SET_TIMER_01}
 * - @llrid{LLRQ_SCHED_SCHED_SET_TIMER_05}: If the next moment is not less than
 *   @p sched_timer, @p sched_set_timer() shall return without calling
 *   @p ja_timer_set().
 *   @traced_from{HLRQ_SCHED_SCHED_SET_TIMER_02}
 *
 * @design
 * 1. Set @p next to @p pok_sched_next_deadline.
 *    @llrref{LLRQ_SCHED_SCHED_SET_TIMER_01}
 * 2. If @p{part->is_paused} is false and @p{part->timer} is greater than @p now
 *    and @p{part->timer} is less than @p{next}:
 *    @llrref{LLRQ_SCHED_SCHED_SET_TIMER_02}
 *    1. Set @p next to @p{part->timer}.
 * 3. If @p jet_console_is_waiting() is true:
 *    @llrref{LLRQ_SCHED_SCHED_SET_TIMER_03}
 *    1. Set @p period to
 *       @p{pok_module_sched[pok_sched_current_slot].duration /
 *       CONS_SLOT_PARTS}. @llrref{LLRQ_SCHED_SCHED_SET_TIMER_06}
 *    2. If @p period is greater than @p{CONS_SEND_PERIOD}:
 *       @llrref{LLRQ_SCHED_SCHED_SET_TIMER_06},
 *       @llrref{LLRQ_SCHED_SCHED_SET_TIMER_07}
 *       1. Set @p period to @p{CONS_SEND_PERIOD}.
 *          @llrref{LLRQ_SCHED_SCHED_SET_TIMER_07}
 *    3. If @p{(now + period)} is less than @p{next}:
 *       @llrref{LLRQ_SCHED_SCHED_SET_TIMER_03}
 *       1. Set @p next to @p{now + period}.
 * 4. If @p next is less than @p{sched_timer}:
 *    @llrref{LLRQ_SCHED_SCHED_SET_TIMER_04},
 *    @llrref{LLRQ_SCHED_SCHED_SET_TIMER_05}
 *    1. Set @p sched_timer to @p next. @llrref{LLRQ_SCHED_SCHED_SET_TIMER_04}
 *    2. Call @p ja_timer_set() with the argument @p next.
 *       @llrref{LLRQ_SCHED_SCHED_SET_TIMER_04}
 *
 * @calls
 * - jet_console_is_waiting()
 * - ja_timer_set()
 */
static void sched_set_timer(const pok_partition_t* part, pok_time_t now)
{
    pok_time_t next = pok_sched_next_deadline;

    if(!part->is_paused && (part->timer > now) && (part->timer < next)) {
        next = part->timer;
    }
    if(jet_console_is_waiting())
    {
        pok_time_t period = pok_module_sched[pok_sched_current_slot].duration
            / CONS_SLOT_PARTS;

        // Not after the end of a short slot: each slot sends some of the text.
        if(period > CONS_SEND_PERIOD) {
            period = CONS_SEND_PERIOD;
        }
        if((now + period) < next) {
            next = now + period;
        }
    }
    if(next < sched_timer)
    {
        sched_timer = next;
        ja_timer_set(next);
    }
}

/**
 * @funcname pok_sched_update_timer
 *
 * @description
 * Sets the timer of the board again when the timer of the current partition has
 * changed or the console has got text. Called with interrupts disabled.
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
 * - @hlrid{HLRQ_SCHED_POK_SCHED_UPDATE_TIMER_01}: @p pok_sched_update_timer()
 *   shall let the timer of the board interrupt no later than at the next moment
 *   at which the kernel has something to do for the slot, the current partition
 *   or the console.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_UPDATE_TIMER_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_SCHED_UPDATE_TIMER_01}: @p pok_sched_update_timer()
 *   shall call @p sched_set_timer() once with @p current_partition and the
 *   result of @p jet_system_time().
 *   @traced_from{HLRQ_SCHED_POK_SCHED_UPDATE_TIMER_01}
 *
 * @design
 * 1. Call @p sched_set_timer() with the arguments @p current_partition and
 *    @p jet_system_time(). @llrref{LLRQ_SCHED_POK_SCHED_UPDATE_TIMER_01}
 *
 * @calls
 * - ja_system_time()
 * - sched_set_timer()
 */
void pok_sched_update_timer(void)
{
    sched_set_timer(current_partition, jet_system_time());
}

/**
 * @funcname pok_sched_restart
 *
 * @description
 * (Re)starts the module schedule: every partition is reset, the first slot of a
 * new major frame starts now, and its partition's context is entered. Doesn't
 * return.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{current_partition_is_paused, pok_bool_t, Whether the context that runs
 *   is the idle one of a paused partition}
 * @row{idle_sp, jet_context_t *, The idle context}
 * @row{idle_stack, jet_stack_t, The stack of the idle context}
 * @row{kernel_state, pok_system_state_t, The kernel's system state}
 * @row{pok_module_sched, const pok_sched_slot_t[], The module schedule: the
 *   slots (generated)}
 * @row{pok_sched_current_slot, uint8_t, The slot that runs}
 * @row{pok_sched_next_deadline, pok_time_t, The end of the current slot}
 * @row{sched_need_recheck, pok_bool_t, Whether the scheduler must look at the
 *   time}
 * @row{sched_timer, pok_time_t, When the timer of the board interrupts}
 * @endtable
 *
 * @locals
 * @table
 * @row{first_frame_starts, static pok_time_t, The start of the first major
 *   frame}
 * @row{new_sp, jet_context_t **, The context to enter}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_SCHED_RESTART_01}: @p pok_sched_restart() shall start
 *   the schedule from the first slot of a new major frame, at the present time,
 *   with every partition started afresh, and not return.
 *   @traced_from{SRQ_JET_SCHED_001, SRQ_JET_SCHED_008, SRQ_JET_BOOT_004,
 *     SRQ_JET_BOOT_007, SRQ_JET_CFG_002, SRQ_JET_CFG_009}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_RESTART_01,
 *     LLRQ_SCHED_POK_SCHED_RESTART_02, LLRQ_SCHED_POK_SCHED_RESTART_03,
 *     LLRQ_SCHED_POK_SCHED_RESTART_04, LLRQ_SCHED_POK_SCHED_RESTART_05,
 *     LLRQ_SCHED_POK_SCHED_RESTART_06}
 * - @hlrid{HLRQ_SCHED_POK_SCHED_RESTART_02}: @p pok_sched_restart() shall set
 *   the timer of the board for the first slot.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_SCHED_003}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_RESTART_07}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_SCHED_RESTART_01}: @p pok_sched_restart() shall set
 *   @p first_frame_starts to the result of @p jet_system_time(), set @p idle_sp
 *   to the result of @p ja_context_init() for @p idle_stack and
 *   @p{idle_function} (with @p{POK_NEEDS_MONITOR}), call
 *   @p for_each_partition() with @p{pok_partition_reset}, set
 *   @p sched_need_recheck to @p{FALSE}, call @p barrier(), set
 *   @p pok_sched_current_slot to 0, @p pok_sched_next_deadline to @p duration
 *   of @p{pok_module_sched[0]} plus @p first_frame_starts, and
 *   @p current_partition to @p partition of @p{pok_module_sched[0]}.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_RESTART_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_RESTART_02}: With @p{POK_NEEDS_MONITOR}, if
 *   @p is_paused of that partition is true, @p pok_sched_restart() shall take
 *   the context at @p idle_sp as the new context, and set
 *   @p current_partition_is_paused to @p{TRUE}.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_RESTART_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_RESTART_03}: If @p is_paused of that partition
 *   is false, @p pok_sched_restart() shall take @p sp of the partition as the
 *   new context, and set @p current_partition_is_paused to @p{FALSE}.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_RESTART_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_RESTART_04}: If and only if the new context is
 *   NULL, @p pok_sched_restart() shall set it to the result of
 *   @p ja_context_init() for @p initial_sp of the partition and
 *   @p{start_partition}.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_RESTART_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_RESTART_07}: @p pok_sched_restart() shall then
 *   set @p sched_timer to @p{SCHED_TIMER_OFF} and call @p sched_set_timer()
 *   once with @p current_partition and @p first_frame_starts.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_RESTART_02}
 * - @llrid{LLRQ_SCHED_POK_SCHED_RESTART_05}: @p pok_sched_restart() shall then
 *   call @p ja_space_switch() once with @p space_id of the partition.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_RESTART_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_RESTART_06}: @p pok_sched_restart() shall then
 *   set @p kernel_state to @p{POK_SYSTEM_STATE_OS_PART} and call
 *   @p ja_context_jump() with the new context.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_RESTART_01}
 *
 * @design
 * 1. Set @p first_frame_starts to @p jet_system_time().
 *    @llrref{LLRQ_SCHED_POK_SCHED_RESTART_01}
 * 2. Call @p ja_context_init() with the arguments @p idle_stack and the address
 *    of @p{idle_function}, and store the result in @p idle_sp.
 *    @llrref{LLRQ_SCHED_POK_SCHED_RESTART_01}
 * 3. Call @p for_each_partition() with the address of @p{pok_partition_reset}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_RESTART_01}
 * 4. Set @p sched_need_recheck to @p{FALSE}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_RESTART_01}
 * 5. Execute the assembly code @p barrier().
 *    @llrref{LLRQ_SCHED_POK_SCHED_RESTART_01}
 * 6. Set @p pok_sched_current_slot to @p 0.
 *    @llrref{LLRQ_SCHED_POK_SCHED_RESTART_01}
 * 7. Set @p pok_sched_next_deadline to
 *    @p{pok_module_sched[0].duration + first_frame_starts}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_RESTART_01}
 * 8. Set @p current_partition to @p{pok_module_sched[0].partition}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_RESTART_01}
 * 9. Set @p new_sp to the address of @p{current_partition->sp}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_RESTART_03}
 * 10. If @p{current_partition->is_paused} is true:
 *     @llrref{LLRQ_SCHED_POK_SCHED_RESTART_02}
 *     1. Set @p new_sp to the address of @p idle_sp.
 * 11. Set @p current_partition_is_paused to @p{current_partition->is_paused}.
 *     @llrref{LLRQ_SCHED_POK_SCHED_RESTART_02},
 *     @llrref{LLRQ_SCHED_POK_SCHED_RESTART_03}
 * 12. If the value at @p new_sp is NULL:
 *     @llrref{LLRQ_SCHED_POK_SCHED_RESTART_04}
 *     1. Call @p ja_context_init() with the arguments
 *        @p{current_partition->initial_sp} and the address of
 *        @p{start_partition}, and store the result in @p{*new_sp}.
 * 13. Set @p sched_timer to @p{SCHED_TIMER_OFF}.
 *     @llrref{LLRQ_SCHED_POK_SCHED_RESTART_07}
 * 14. Call @p sched_set_timer() with the arguments @p current_partition and
 *     @p first_frame_starts. @llrref{LLRQ_SCHED_POK_SCHED_RESTART_07}
 * 15. Call @p ja_space_switch() with the argument
 *     @p{current_partition->space_id}. @llrref{LLRQ_SCHED_POK_SCHED_RESTART_05}
 * 16. Set @p kernel_state to @p{POK_SYSTEM_STATE_OS_PART}.
 *     @llrref{LLRQ_SCHED_POK_SCHED_RESTART_06}
 * 17. Call @p ja_context_jump() with the value at @p new_sp.
 *     @llrref{LLRQ_SCHED_POK_SCHED_RESTART_06}
 *
 * @calls
 * - ja_system_time()
 * - ja_context_init()
 * - for_each_partition()
 * - sched_set_timer()
 * - ja_space_switch()
 * - ja_context_jump()
 */
void pok_sched_restart (void)
{
    // Time when first major frame is started.
    static pok_time_t first_frame_starts;

    jet_context_t** new_sp;

    first_frame_starts = jet_system_time();
#ifdef POK_NEEDS_MONITOR
    idle_sp = jet_context_init(idle_stack, &idle_function);
#endif /*POK_NEEDS_MONITOR */

    for_each_partition(&pok_partition_reset);

    sched_need_recheck = FALSE; // Acquire semantic
    barrier();

    // Navigate to the first slot
    pok_sched_current_slot = 0;
    pok_sched_next_deadline = pok_module_sched[0].duration + first_frame_starts;

    current_partition = pok_module_sched[0].partition;

    new_sp = &current_partition->sp;
#ifdef POK_NEEDS_MONITOR
    if(current_partition->is_paused) {
        new_sp = &idle_sp;
    }
    current_partition_is_paused = current_partition->is_paused;
#endif /*POK_NEEDS_MONITOR */
    if(*new_sp == NULL)
    {
        *new_sp = jet_context_init(current_partition->initial_sp,
            &start_partition);
    }

    sched_timer = SCHED_TIMER_OFF;
    sched_set_timer(current_partition, first_frame_starts);

    // Space 0 (a kernel-only partition) has the kernel's tables only.
    pok_space_switch(current_partition->space_id);

    kernel_state = POK_SYSTEM_STATE_OS_PART;

    jet_context_jump(*new_sp);
}

/**
 * @funcname pok_sched_start
 *
 * @description
 * Starts the module scheduler at boot: allocates the idle stack (monitor) and
 * starts the schedule. Doesn't return.
 *
 * @globals
 * @table
 * @row{idle_stack, jet_stack_t, The stack of the idle context}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_SCHED_START_01}: @p pok_sched_start() shall start the
 *   schedule at boot and not return.
 *   @traced_from{SRQ_JET_BOOT_004, SRQ_JET_BOOT_007}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_START_01, LLRQ_SCHED_POK_SCHED_START_02}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_SCHED_START_01}: With @p{POK_NEEDS_MONITOR},
 *   @p pok_sched_start() shall set @p idle_stack to the result of
 *   @p pok_stack_alloc() for @p{KERNEL_STACK_SIZE_DEFAULT}, before it calls
 *   @p pok_sched_restart().
 *   @traced_from{HLRQ_SCHED_POK_SCHED_START_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_START_02}: @p pok_sched_start() shall call
 *   @p pok_sched_restart() once.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_START_01}
 *
 * @design
 * 1. Call @p pok_stack_alloc() with the argument @p{KERNEL_STACK_SIZE_DEFAULT},
 *    and store the result in @p idle_stack.
 *    @llrref{LLRQ_SCHED_POK_SCHED_START_01}
 * 2. Call @p pok_sched_restart(). @llrref{LLRQ_SCHED_POK_SCHED_START_02}
 *
 * @calls
 * - pok_stack_alloc()
 * - pok_sched_restart()
 */
void pok_sched_start (void)
{
#ifdef POK_NEEDS_MONITOR
    idle_stack = pok_stack_alloc(KERNEL_STACK_SIZE_DEFAULT);
#endif /*POK_NEEDS_MONITOR */
    pok_sched_restart();
}

/* Static variables used to trace with qemu */
#if QEMU_TRACING
static int32_t started = 0;
static int32_t ended = 0;
static int32_t nb_major_time_frame = 0;
#endif /* QEMU_TRACE */
/********************************************/

/**
 * @funcname pok_sched
 *
 * @description
 * The module scheduler: when the current slot is over, moves to the next slot
 * (and major frame) and switches to its partition, delivering the old
 * partition's timer event if it expired; otherwise switches inside the current
 * partition if needed. Called with preemption disabled.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{pok_module_sched, const pok_sched_slot_t[], The module schedule: the
 *   slots (generated)}
 * @row{pok_module_sched_n, const uint8_t, The number of slots of the schedule}
 * @row{pok_sched_current_slot, uint8_t, The slot that runs}
 * @row{pok_sched_next_deadline, pok_time_t, The end of the current slot}
 * @row{sched_need_recheck, pok_bool_t, Whether the scheduler must look at the
 *   time}
 * @endtable
 *
 * @locals
 * @table
 * @row{new_partition, pok_partition_t *, The partition of the new slot}
 * @row{now, pok_time_t, The current time}
 * @row{part, pok_partition_t *, The partition that ran}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_SCHED_01}: @p pok_sched() shall end the current slot
 *   when its duration has elapsed, start the next slot of the schedule (the
 *   first slot of the next major frame after the last one) and switch to its
 *   partition.
 *   @traced_from{SRQ_JET_SCHED_001, SRQ_JET_SCHED_002, SRQ_JET_SCHED_003,
 *     SRQ_JET_CFG_002, SRQ_JET_CFG_009, SRQ_JET_CFG_010}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_01, LLRQ_SCHED_POK_SCHED_03,
 *     LLRQ_SCHED_POK_SCHED_04, LLRQ_SCHED_POK_SCHED_06}
 * - @hlrid{HLRQ_SCHED_POK_SCHED_04}: When it starts a slot, @p pok_sched()
 *   shall set the timer of the board for this slot and its partition.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_SCHED_003}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_09}
 * - @hlrid{HLRQ_SCHED_POK_SCHED_02}: @p pok_sched() shall give the partition
 *   that leaves the processor the event of its timer if the time of the timer
 *   has come.
 *   @traced_from{SRQ_JET_SCHED_005}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_01, LLRQ_SCHED_POK_SCHED_07,
 *     LLRQ_SCHED_POK_SCHED_08}
 * - @hlrid{HLRQ_SCHED_POK_SCHED_03}: While the current partition keeps the
 *   processor, @p pok_sched() shall make the switches that it needs within its
 *   slot (pause, resume, restart).
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_DBG_016, SRQ_JET_PART_005}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_01, LLRQ_SCHED_POK_SCHED_02,
 *     LLRQ_SCHED_POK_SCHED_05}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_SCHED_01}: If @p flag_test_and_reset() returns false
 *   for @p sched_need_recheck, @p pok_sched() shall return without calling
 *   @p jet_system_time().
 *   @traced_from{HLRQ_SCHED_POK_SCHED_01, HLRQ_SCHED_POK_SCHED_02,
 *     HLRQ_SCHED_POK_SCHED_03}
 * - @llrid{LLRQ_SCHED_POK_SCHED_02}: If it returns true and
 *   @p pok_sched_next_deadline is greater than the result of
 *   @p jet_system_time(), @p pok_sched() shall call @p intra_partition_switch()
 *   without changing the slot.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_03}
 * - @llrid{LLRQ_SCHED_POK_SCHED_03}: If @p pok_sched_next_deadline is not
 *   greater than the result of @p jet_system_time(), @p pok_sched() shall
 *   increment @p pok_sched_current_slot and then add @p duration of the slot
 *   @p pok_sched_current_slot of @p pok_module_sched to
 *   @p pok_sched_next_deadline.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_04}: If and only if the incremented
 *   @p pok_sched_current_slot is @p pok_module_sched_n, @p pok_sched() shall
 *   set @p pok_sched_current_slot to 0, before it adds the duration.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_05}: If the slot ended and @p partition of the
 *   new slot is @p current_partition (at entry), @p pok_sched() shall call
 *   @p intra_partition_switch().
 *   @traced_from{HLRQ_SCHED_POK_SCHED_03}
 * - @llrid{LLRQ_SCHED_POK_SCHED_06}: If the slot ended and @p partition of the
 *   new slot is another partition, @p pok_sched() shall call
 *   @p inter_partition_switch() with it and the result of the first call of
 *   @p jet_system_time().
 *   @traced_from{HLRQ_SCHED_POK_SCHED_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_07}: When @p inter_partition_switch() returns,
 *   if @p timer of the partition current at entry is not 0 and not greater than
 *   the result of @p jet_system_time(), @p pok_sched() shall call
 *   @p pok_partition_add_event() with that partition,
 *   @p{JET_PARTITION_EVENT_TYPE_TIMER} and 0, and set its @p timer to 0.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_02}
 * - @llrid{LLRQ_SCHED_POK_SCHED_08}: When @p inter_partition_switch() returns,
 *   if that @p timer is 0 or greater than the result of @p jet_system_time(),
 *   @p pok_sched() shall leave the timer as it is and add no event.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_02}
 * - @llrid{LLRQ_SCHED_POK_SCHED_09}: If the slot ended, @p pok_sched() shall
 *   call @p sched_set_timer() once with @p partition of the new slot and the
 *   result of the first call of @p jet_system_time(), before
 *   @p intra_partition_switch() or @p inter_partition_switch().
 *   @traced_from{HLRQ_SCHED_POK_SCHED_04}
 *
 * @design
 * 1. Set @p part to @p current_partition. @llrref{LLRQ_SCHED_POK_SCHED_05},
 *    @llrref{LLRQ_SCHED_POK_SCHED_06}, @llrref{LLRQ_SCHED_POK_SCHED_07}
 * 2. If @p{flag_test_and_reset(&sched_need_recheck)} is false:
 *    @llrref{LLRQ_SCHED_POK_SCHED_01}
 *    1. Return.
 * 3. Set @p now to @p jet_system_time(). @llrref{LLRQ_SCHED_POK_SCHED_02},
 *    @llrref{LLRQ_SCHED_POK_SCHED_03}
 * 4. If @p pok_sched_next_deadline is greater than @p{now}:
 *    @llrref{LLRQ_SCHED_POK_SCHED_02}, @llrref{LLRQ_SCHED_POK_SCHED_03}
 *    1. Go to the label @p same_partition. @llrref{LLRQ_SCHED_POK_SCHED_02}
 * 5. Set @p pok_sched_current_slot to @p{(pok_sched_current_slot + 1U)}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_03}
 * 6. If @p pok_sched_current_slot is equal to @p{pok_module_sched_n}:
 *    @llrref{LLRQ_SCHED_POK_SCHED_04}
 *    1. Set @p pok_sched_current_slot to @p 0.
 * 7. Add @p{pok_module_sched[pok_sched_current_slot].duration} to
 *    @p pok_sched_next_deadline. @llrref{LLRQ_SCHED_POK_SCHED_03}
 * 8. Set @p new_partition to
 *    @p{pok_module_sched[pok_sched_current_slot].partition}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_05}, @llrref{LLRQ_SCHED_POK_SCHED_06}
 * 9. Call @p sched_set_timer() with the arguments @p new_partition and @p now.
 *    @llrref{LLRQ_SCHED_POK_SCHED_09}
 * 10. If @p new_partition is equal to @p{part}:
 *     @llrref{LLRQ_SCHED_POK_SCHED_05}, @llrref{LLRQ_SCHED_POK_SCHED_06}
 *     1. Go to the label @p same_partition. @llrref{LLRQ_SCHED_POK_SCHED_05}
 * 11. Call @p inter_partition_switch() with the arguments @p new_partition and
 *     @p now. @llrref{LLRQ_SCHED_POK_SCHED_06}
 * 12. Set @p now to @p jet_system_time(). @llrref{LLRQ_SCHED_POK_SCHED_07},
 *     @llrref{LLRQ_SCHED_POK_SCHED_08}
 * 13. If @p{part->timer} is not equal to @p 0 and @p{part->timer} is less than
 *     or equal to @p{now}: @llrref{LLRQ_SCHED_POK_SCHED_07},
 *     @llrref{LLRQ_SCHED_POK_SCHED_08}
 *     1. Call @p pok_partition_add_event() with the arguments @p part,
 *        @p{JET_PARTITION_EVENT_TYPE_TIMER} and @p 0.
 *        @llrref{LLRQ_SCHED_POK_SCHED_07}
 *     2. Set @p{part->timer} to @p 0. @llrref{LLRQ_SCHED_POK_SCHED_07}
 * 14. Return. @llrref{LLRQ_SCHED_POK_SCHED_07},
 *     @llrref{LLRQ_SCHED_POK_SCHED_08}
 * 15. Label @p{same_partition}: @llrref{LLRQ_SCHED_POK_SCHED_02},
 *     @llrref{LLRQ_SCHED_POK_SCHED_05}
 * 16. Call @p intra_partition_switch(). @llrref{LLRQ_SCHED_POK_SCHED_02},
 *     @llrref{LLRQ_SCHED_POK_SCHED_05}
 *
 * @calls
 * - flag_test_and_reset()
 * - ja_system_time()
 * - sched_set_timer()
 * - inter_partition_switch()
 * - pok_partition_add_event()
 * - intra_partition_switch()
 */
static void pok_sched(void)
{
    pok_partition_t* part = current_partition;
    pok_partition_t* new_partition;
    pok_time_t now;

    if(!flag_test_and_reset(&sched_need_recheck)) {
        return;
    }

    now = jet_system_time();

    if(pok_sched_next_deadline > now) {
        goto same_partition;
    }

    pok_sched_current_slot = (pok_sched_current_slot + 1U);
    if(pok_sched_current_slot == pok_module_sched_n)
    {
        pok_sched_current_slot = 0;

        /********Added code for qemu trace ************/
#if QEMU_TRACING
        ++nb_major_time_frame;
        if(started && !ended && (nb_major_time_frame >= 10))
        {
            __asm__ __volatile__(".byte 0x0F, 0xA7, 0x00, 0x00\n");
            ended = 1;
        }
        else if(!started)
        {
            __asm__ __volatile__(".byte 0x0F, 0xA6, 0x00, 0x00\n");
            started = 1;
        }
#endif /* QEMU_TRACING */
        /*********************************************/
    }
    pok_sched_next_deadline += pok_module_sched[pok_sched_current_slot].duration;

    new_partition = pok_module_sched[pok_sched_current_slot].partition;
    // Before the switch: this code only goes on in the next slot of 'part'.
    sched_set_timer(new_partition, now);

    if(new_partition == part) {
        goto same_partition;
    }

    inter_partition_switch(new_partition, now);

    /*
     * If original partition's timer expires during other partition work,
     * deliver timer event now.
     */
    now = jet_system_time();
    if((part->timer != 0) && (part->timer <= now))
    {
        pok_partition_add_event(part, JET_PARTITION_EVENT_TYPE_TIMER, 0);
        part->timer = 0;
    }

    return;

same_partition:
    intra_partition_switch();
}

/**
 * @funcname pok_preemption_disable
 *
 * @description
 * Disables preemption (interrupts) on the CPU.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_PREEMPTION_DISABLE_01}: @p pok_preemption_disable()
 *   shall disable preemption (the interrupts of the processor), which must be
 *   enabled.
 *   @traced_from{SRQ_JET_INT_002}
 *   @traces_to{LLRQ_SCHED_POK_PREEMPTION_DISABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_PREEMPTION_DISABLE_01}: @p pok_preemption_disable()
 *   shall call @p ja_preempt_disable() once.
 *   @traced_from{HLRQ_SCHED_POK_PREEMPTION_DISABLE_01}
 *
 * @design
 * 1. Call @p ja_preempt_disable().
 *    @llrref{LLRQ_SCHED_POK_PREEMPTION_DISABLE_01}
 *
 * @calls
 * - ja_preempt_disable()
 */
void pok_preemption_disable(void)
{
    assert(ja_preempt_enabled());

    ja_preempt_disable();
}


/**
 * @funcname pok_preemption_enable
 *
 * @description
 * Enables preemption: runs the module scheduler first, then lets the current
 * partition handle its events while it has events and doesn't disable its local
 * preemption.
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
 * - @hlrid{HLRQ_SCHED_POK_PREEMPTION_ENABLE_01}: @p pok_preemption_enable()
 *   shall enable preemption, which must be disabled, after it has run the
 *   scheduler of the module.
 *   @traced_from{SRQ_JET_INT_002, SRQ_JET_SCHED_003}
 *   @traces_to{LLRQ_SCHED_POK_PREEMPTION_ENABLE_01,
 *     LLRQ_SCHED_POK_PREEMPTION_ENABLE_02}
 * - @hlrid{HLRQ_SCHED_POK_PREEMPTION_ENABLE_02}: @p pok_preemption_enable()
 *   shall let the current partition handle its events, with preemption enabled,
 *   while it has events and does not disable its local preemption.
 *   @traced_from{SRQ_JET_SCHED_005}
 *   @traces_to{LLRQ_SCHED_POK_PREEMPTION_ENABLE_03}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_PREEMPTION_ENABLE_01}: @p pok_preemption_enable()
 *   shall first call @p pok_sched() once.
 *   @traced_from{HLRQ_SCHED_POK_PREEMPTION_ENABLE_01}
 * - @llrid{LLRQ_SCHED_POK_PREEMPTION_ENABLE_02}: If @p preempt_local_disabled
 *   of @p current_partition is true or its @p is_event is false,
 *   @p pok_preemption_enable() shall call @p ja_preempt_enable() and return
 *   without calling @p on_event.
 *   @traced_from{HLRQ_SCHED_POK_PREEMPTION_ENABLE_01}
 * - @llrid{LLRQ_SCHED_POK_PREEMPTION_ENABLE_03}: If @p preempt_local_disabled
 *   of @p current_partition is false and its @p is_event is true,
 *   @p pok_preemption_enable() shall set @p preempt_local_disabled to @p{TRUE},
 *   call @p ja_preempt_enable(), the function @p on_event of @p part_sched_ops
 *   of the partition and @p ja_preempt_disable() again and again while
 *   @p preempt_local_disabled and @p is_event stay true, then set
 *   @p preempt_local_disabled to @p{FALSE} and call @p ja_preempt_enable().
 *   @traced_from{HLRQ_SCHED_POK_PREEMPTION_ENABLE_02}
 *
 * @design
 * 1. Call @p pok_sched(). @llrref{LLRQ_SCHED_POK_PREEMPTION_ENABLE_01}
 * 2. If @p{current_partition->preempt_local_disabled} is true or
 *    @p{current_partition->is_event} is false:
 *    @llrref{LLRQ_SCHED_POK_PREEMPTION_ENABLE_02},
 *    @llrref{LLRQ_SCHED_POK_PREEMPTION_ENABLE_03}
 *    1. Call @p ja_preempt_enable().
 *       @llrref{LLRQ_SCHED_POK_PREEMPTION_ENABLE_02}
 *    2. Return. @llrref{LLRQ_SCHED_POK_PREEMPTION_ENABLE_02}
 * 3. Set @p{current_partition->preempt_local_disabled} to @p{TRUE}.
 *    @llrref{LLRQ_SCHED_POK_PREEMPTION_ENABLE_03}
 * 4. Repeat the following while @p{current_partition->preempt_local_disabled}
 *    is true and @p{current_partition->is_event} is true (at least once):
 *    @llrref{LLRQ_SCHED_POK_PREEMPTION_ENABLE_03}
 *    1. Call @p ja_preempt_enable().
 *    2. Call the function @p{current_partition->part_sched_ops->on_event}.
 *    3. Call @p ja_preempt_disable().
 * 5. Set @p{current_partition->preempt_local_disabled} to @p{FALSE}.
 *    @llrref{LLRQ_SCHED_POK_PREEMPTION_ENABLE_03}
 * 6. Call @p ja_preempt_enable(). @llrref{LLRQ_SCHED_POK_PREEMPTION_ENABLE_03}
 *
 * @calls
 * - pok_sched()
 * - ja_preempt_enable()
 * - @p{current_partition->part_sched_ops->on_event()} (indirect)
 * - ja_preempt_disable()
 */
void pok_preemption_enable(void)
{
    assert(!ja_preempt_enabled());

    pok_sched();
    if(current_partition->preempt_local_disabled
        || !current_partition->is_event)
    {
        // Partition doesn't require notifications. Common case.
        ja_preempt_enable();
        return;
    }

    current_partition->preempt_local_disabled = TRUE;

    // Until partition "consume" all state bits or enables preemption.
    do
    {
        ja_preempt_enable();

        current_partition->part_sched_ops->on_event();

        ja_preempt_disable();
    } while(current_partition->preempt_local_disabled
        && current_partition->is_event);

    current_partition->preempt_local_disabled = FALSE;
    ja_preempt_enable();
}

/**
 * @funcname __pok_preemption_enable
 *
 * @description
 * Enables preemption without running the scheduler.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED___POK_PREEMPTION_ENABLE_01}:
 *   @p{__pok_preemption_enable()} shall enable preemption, which must be
 *   disabled, without running the scheduler.
 *   @traced_from{SRQ_JET_INT_002}
 *   @traces_to{LLRQ_SCHED___POK_PREEMPTION_ENABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED___POK_PREEMPTION_ENABLE_01}:
 *   @p{__pok_preemption_enable()} shall call @p ja_preempt_enable() once.
 *   @traced_from{HLRQ_SCHED___POK_PREEMPTION_ENABLE_01}
 *
 * @design
 * 1. Call @p ja_preempt_enable().
 *    @llrref{LLRQ_SCHED___POK_PREEMPTION_ENABLE_01}
 *
 * @calls
 * - ja_preempt_enable()
 */
void __pok_preemption_enable(void)
{
    assert(!ja_preempt_enabled());
    ja_preempt_enable();
}


/**
 * @funcname get_next_periodic_processing_start
 *
 * @description
 * Returns the start of the next slot of the current partition that starts its
 * periodic processing (ARINC 653 periodic wait), after the current slot.
 *
 * @return The start time of that slot.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{pok_module_sched, const pok_sched_slot_t[], The module schedule: the
 *   slots (generated)}
 * @row{pok_module_sched_n, const uint8_t, The number of slots of the schedule}
 * @row{pok_sched_current_slot, uint8_t, The slot that runs}
 * @row{pok_sched_next_deadline, pok_time_t, The end of the current slot}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The number of slots looked at}
 * @row{offset, pok_time_t, The start of the slot looked at}
 * @row{slot, const pok_sched_slot_t *, The slot looked at}
 * @row{time_slot_index, uint32_t, The index of the slot looked at}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01}:
 *   @p get_next_periodic_processing_start() shall give the time at which the
 *   next slot of the current partition that is marked as starting periodic
 *   processing begins, after the current slot.
 *   @traced_from{SRQ_JET_SCHED_006, SRQ_JET_CFG_003}
 *   @traces_to{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01,
 *     LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_02,
 *     LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_03,
 *     LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_04}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01}:
 *   @p get_next_periodic_processing_start() shall look at the slots of
 *   @p pok_module_sched after the slot @p pok_sched_current_slot, at most
 *   @p pok_module_sched_n of them, adding to @p pok_sched_next_deadline the
 *   @p duration of each slot that it passes.
 *   @traced_from{HLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01}
 * - @llrid{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_02}: For the first
 *   such slot whose @p periodic_processing_start is true and whose @p partition
 *   is @p current_partition, @p get_next_periodic_processing_start() shall
 *   return the sum reached before that slot.
 *   @traced_from{HLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01}
 * - @llrid{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_03}: If no such slot
 *   is found, @p get_next_periodic_processing_start() shall call
 *   @p pok_assertion_fail() (@p unreachable()).
 *   @traced_from{HLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01}
 * - @llrid{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_04}: If and only if
 *   the index of the next slot is @p pok_module_sched_n,
 *   @p get_next_periodic_processing_start() shall go on with slot 0.
 *   @traced_from{HLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01}
 *
 * @design
 * 1. Set @p offset to @p pok_sched_next_deadline.
 *    @llrref{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01}
 * 2. Set @p time_slot_index to @p pok_sched_current_slot.
 *    @llrref{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p pok_module_sched_n,
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_01},
 *    @llrref{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_02},
 *    @llrref{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_03}
 *    1. Increment @p time_slot_index.
 *    2. If @p time_slot_index is equal to @p{pok_module_sched_n}:
 *       @llrref{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_04}
 *       1. Set @p time_slot_index to @p{0U}.
 *    3. Set @p slot to the address of @p{pok_module_sched[time_slot_index]}.
 *    4. If @p{slot->periodic_processing_start} is true and @p{slot->partition}
 *       is equal to @p{current_partition}:
 *       @llrref{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_02}
 *       1. Return @p offset.
 *    5. Add @p{slot->duration} to @p offset.
 * 4. Use the macro @p unreachable().
 *    @llrref{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_03}
 * 5. Return @p offset (never reached, as @p unreachable() doesn't return).
 *    @llrref{LLRQ_SCHED_GET_NEXT_PERIODIC_PROCESSING_START_03}
 *
 * @calls
 * - pok_assertion_fail()
 */
pok_time_t get_next_periodic_processing_start(void)
{
    uint32_t i;

    pok_time_t offset = pok_sched_next_deadline;

    // check all time slots
    // note that we ignore current activation of _this_ slot
    // e.g. if we're currently in periodic processing window,
    // and it's the only one in schedule, we say that next one
    // will be major frame time units later
    uint32_t time_slot_index = pok_sched_current_slot;

    for (i = 0U; i < pok_module_sched_n; i++) {

        time_slot_index++;
        if(time_slot_index == pok_module_sched_n) {
            time_slot_index = 0U;
        }

        const pok_sched_slot_t *slot = &pok_module_sched[time_slot_index];

        if (slot->periodic_processing_start
            && (slot->partition == current_partition)) {
            return offset;
        }

        offset += slot->duration;
    }

    // Couldn't find the next periodic processing window (the configurator
    // shouldn't have allowed that).
    unreachable();

    /* MISRA C:2025 Rule 2.1 deviation: unreachable() never returns, but the
     * compiler isn't told so and needs a value here. */
    return offset;
}

/**
 * @funcname pok_sched_timer_ends_slot
 *
 * @description
 * Tells whether the timer of the board is set to the end of the current slot,
 * so that its interrupt ends the slot and has to do nothing else before that.
 * An interrupt that was set to an earlier time does what it was set for, also
 * if the board delivers it only after the end of the slot.
 *
 * @return TRUE if it is, FALSE if the timer is set to an earlier time.
 *
 * @globals
 * @table
 * @row{pok_sched_next_deadline, pok_time_t, When the current slot ends}
 * @row{sched_timer, pok_time_t, When the timer of the board interrupts}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_01}: If the timer of the board
 *   is set to the end of the current slot, @p pok_sched_timer_ends_slot() shall
 *   return true.
 *   @traced_from{SRQ_JET_SCHED_003}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_01}
 * - @hlrid{HLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_02}: If the timer of the board
 *   is set to a time before the end of the current slot,
 *   @p pok_sched_timer_ends_slot() shall return false.
 *   @traced_from{SRQ_JET_SCHED_003, SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_02}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_01}: If @p sched_timer is not
 *   less than @p{pok_sched_next_deadline}, @p pok_sched_timer_ends_slot() shall
 *   return true.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_02}: If @p sched_timer is less
 *   than @p{pok_sched_next_deadline}, @p pok_sched_timer_ends_slot() shall
 *   return false.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_02}
 *
 * @design
 * 1. Return @p{sched_timer >= pok_sched_next_deadline}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_01},
 *    @llrref{LLRQ_SCHED_POK_SCHED_TIMER_ENDS_SLOT_02}
 *
 * @calls
 * None.
 */
pok_bool_t pok_sched_timer_ends_slot(void)
{
    return sched_timer >= pok_sched_next_deadline;
}

/**
 * @funcname jet_partition_cpu_time
 *
 * @description
 * Gives the time of a clock that runs only while the current partition has the
 * processor: the difference of two times is the processor time of the partition
 * between them. The time of the interrupts and of the services of the kernel
 * belongs to the partition that has the processor, and so does a pause by the
 * monitor. Has to be called with preemption disabled: a switch of the
 * partitions in between would mix two times.
 *
 * @return The time, in nanoseconds.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, const pok_partition_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_JET_PARTITION_CPU_TIME_01}: @p jet_partition_cpu_time()
 *   shall return a time, in nanoseconds, that grows as the system time while
 *   the current partition has the processor, and stands still while it does not
 *   have it.
 *   @traced_from{SRQ_JET_TIME_010}
 *   @traces_to{LLRQ_SCHED_JET_PARTITION_CPU_TIME_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_JET_PARTITION_CPU_TIME_01}: @p jet_partition_cpu_time()
 *   shall return @p cpu_time of @p current_partition plus the result of
 *   @p jet_system_time() minus @p cpu_start of this partition.
 *   @traced_from{HLRQ_SCHED_JET_PARTITION_CPU_TIME_01}
 *
 * @design
 * 1. Set @p part to @p current_partition.
 *    @llrref{LLRQ_SCHED_JET_PARTITION_CPU_TIME_01}
 * 2. Return @p{part->cpu_time + (jet_system_time() - part->cpu_start)}.
 *    @llrref{LLRQ_SCHED_JET_PARTITION_CPU_TIME_01}
 *
 * @calls
 * - ja_system_time()
 */
pok_time_t jet_partition_cpu_time(void)
{
    const pok_partition_t* part = current_partition;

    return part->cpu_time + (jet_system_time() - part->cpu_start);
}

/**
 * @funcname pok_sched_on_time_changed
 *
 * @description
 * Called at each interrupt of the timer (preemption disabled): runs the module
 * scheduler, delivers the partition's timer event if it expired, sets the timer
 * of the board again, and lets the partition handle its events if its local
 * preemption is enabled. With GDB, records the user context of the interrupted
 * partition.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{current_partition_is_paused, pok_bool_t, Whether the context that runs
 *   is the idle one of a paused partition}
 * @row{global_thread_stack, interrupt_frame *, The interrupted context at the
 *   last trap (GDB)}
 * @row{pok_in_user_space, volatile pok_bool_t, Whether the CPU runs user code
 *   (GDB)}
 * @row{sched_need_recheck, pok_bool_t, Whether the scheduler must look at the
 *   time}
 * @row{sched_timer, pok_time_t, When the timer of the board interrupts}
 * @endtable
 *
 * @locals
 * @table
 * @row{current_time, pok_time_t, The current time}
 * @row{in_user_space, pok_bool_t, Whether the timer interrupted user code
 *   (GDB)}
 * @row{part, pok_partition_t *, The partition that runs}
 * @row{preempt_local_disabled_old, pok_bool_t, Whether the partition's local
 *   preemption was disabled}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_01}:
 *   @p pok_sched_on_time_changed() shall make the scheduler of the module
 *   evaluate the schedule again at each interrupt of the timer.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_SCHED_003}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_01}
 * - @hlrid{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02}:
 *   @p pok_sched_on_time_changed() shall give the current partition the event
 *   of its timer when its time has come, and let it handle its events if its
 *   local preemption is enabled.
 *   @traced_from{SRQ_JET_SCHED_005}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_04,
 *     LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_05,
 *     LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_06,
 *     LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_07,
 *     LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_08}
 * - @hlrid{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_04}:
 *   @p pok_sched_on_time_changed() shall set the timer of the board, which has
 *   interrupted only once, for the next moment.
 *   @traced_from{SRQ_JET_TIME_004}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_09}
 * - @hlrid{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_03}:
 *   @p pok_sched_on_time_changed() shall let the GDB server see the user
 *   context of the interrupted partition while the interrupt is handled.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02,
 *     LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_03}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_01}:
 *   @p pok_sched_on_time_changed() shall set @p sched_need_recheck to @p{TRUE}
 *   and call @p pok_sched() once.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_01}
 * - @llrid{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02}: With @p{POK_NEEDS_GDB}, if
 *   and only if @p pok_in_user_space is true at entry,
 *   @p pok_sched_on_time_changed() shall set @p entry_sp_user of
 *   @p current_partition to @p global_thread_stack and @p pok_in_user_space to
 *   @p{FALSE} before it calls @p pok_sched().
 *   @traced_from{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_03}
 * - @llrid{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_03}: With @p{POK_NEEDS_GDB},
 *   @p pok_sched_on_time_changed() shall set @p pok_in_user_space back to its
 *   value at entry before it returns.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_03}
 * - @llrid{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_04}: If
 *   @p current_partition_is_paused is true after @p pok_sched(),
 *   @p pok_sched_on_time_changed() shall return without handling the timer or
 *   the events.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02}
 * - @llrid{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_05}: If it is false, and
 *   @p timer of the partition current at entry is not 0 and not greater than
 *   the result of @p jet_system_time(), @p pok_sched_on_time_changed() shall
 *   call @p pok_partition_add_event() with that partition,
 *   @p{JET_PARTITION_EVENT_TYPE_TIMER} and 0, and set its @p timer to 0.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02}
 * - @llrid{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_06}: If it is false, and that
 *   @p timer is 0 or greater than the result of @p jet_system_time(),
 *   @p pok_sched_on_time_changed() shall leave the timer as it is and add no
 *   event.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02}
 * - @llrid{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_07}: If it is false, and
 *   @p preempt_local_disabled of @p current_partition (after @p pok_sched()) is
 *   true or @p is_event of the partition is false,
 *   @p pok_sched_on_time_changed() shall return without calling @p on_event.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02}
 * - @llrid{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_08}: If it is false,
 *   @p preempt_local_disabled is false and @p is_event is true,
 *   @p pok_sched_on_time_changed() shall set @p preempt_local_disabled to
 *   @p{TRUE}, call @p ja_preempt_enable(), the function @p on_event of
 *   @p part_sched_ops of the partition and @p ja_preempt_disable() again and
 *   again while @p preempt_local_disabled and @p is_event stay true, and then
 *   set @p preempt_local_disabled to @p{FALSE}.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02}
 * - @llrid{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_09}:
 *   @p pok_sched_on_time_changed() shall set @p sched_timer to
 *   @p{SCHED_TIMER_OFF} before it calls @p pok_sched(), and call
 *   @p sched_set_timer() once, after it has handled the timer of the partition
 *   current at entry, with this partition and the time that it compared this
 *   timer with.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_04}
 *
 * @design
 * 1. Set @p part to @p current_partition.
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_05},
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_06},
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_07},
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_08}
 * 2. Set @p sched_need_recheck to @p{TRUE}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_01}
 * 3. Set @p sched_timer to @p{SCHED_TIMER_OFF}.
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_09}
 * 4. Set @p in_user_space to @p pok_in_user_space.
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02},
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_03}
 * 5. If @p in_user_space is true:
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_02}
 *    1. Set @p{part->entry_sp_user} to @p global_thread_stack.
 *    2. Set @p pok_in_user_space to @p{FALSE}.
 * 6. Call @p pok_sched(). @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_01}
 * 7. Set @p current_time to @p jet_system_time().
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_05},
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_06},
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_09}
 * 8. If @p current_partition_is_paused is false and @p{part->timer} is not
 *    equal to @p 0 and @p{part->timer} is less than or equal to
 *    @p{current_time}: @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_04},
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_05},
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_06}
 *    1. Call @p pok_partition_add_event() with the arguments @p part,
 *       @p{JET_PARTITION_EVENT_TYPE_TIMER} and @p 0.
 *       @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_05}
 *    2. Set @p{part->timer} to @p 0.
 *       @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_05}
 * 9. Call @p sched_set_timer() with the arguments @p part and @p current_time.
 *    @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_09}
 * 10. If @p current_partition_is_paused is true:
 *     @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_04}
 *     1. Go to the label @p out.
 * 11. Set @p preempt_local_disabled_old to
 *     @p{current_partition->preempt_local_disabled}.
 *     @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_07},
 *     @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_08}
 * 12. If @p preempt_local_disabled_old is true or @p{part->is_event} is false:
 *     @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_07},
 *     @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_08}
 *     1. Go to the label @p out.
 *        @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_07}
 * 13. Repeat the following while @p{part->preempt_local_disabled} is true and
 *     @p{part->is_event} is true (at least once):
 *     @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_08}
 *     1. Set @p{part->preempt_local_disabled} to @p{TRUE}.
 *     2. Call @p ja_preempt_enable().
 *     3. Call the function @p{part->part_sched_ops->on_event}.
 *     4. Call @p ja_preempt_disable().
 * 14. Set @p{part->preempt_local_disabled} to @p{FALSE}.
 *     @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_08}
 * 15. Label @p{out}: @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_03}
 * 16. Set @p pok_in_user_space to @p in_user_space.
 *     @llrref{LLRQ_SCHED_POK_SCHED_ON_TIME_CHANGED_03}
 *
 * @calls
 * - pok_sched()
 * - ja_system_time()
 * - pok_partition_add_event()
 * - sched_set_timer()
 * - ja_preempt_enable()
 * - @p{part->part_sched_ops->on_event()} (indirect)
 * - ja_preempt_disable()
 */
void pok_sched_on_time_changed(void)
{
    assert(!ja_preempt_enabled());

    pok_partition_t* part = current_partition;
    pok_time_t current_time;
    sched_need_recheck = TRUE;
    // It has interrupted: it has to be set again.
    sched_timer = SCHED_TIMER_OFF;

#ifdef POK_NEEDS_GDB
    pok_bool_t in_user_space = pok_in_user_space;

    if(in_user_space)
    {
        part->entry_sp_user = global_thread_stack;
        pok_in_user_space = FALSE;
    }
#endif /* POK_NEEDS_GDB */
    pok_sched();

    current_time = jet_system_time();
    if(!current_partition_is_paused
        && (part->timer != 0) && (part->timer <= current_time))
    {
        pok_partition_add_event(part, JET_PARTITION_EVENT_TYPE_TIMER, 0);
        part->timer = 0;
    }
    sched_set_timer(part, current_time);

    if(current_partition_is_paused) {
        goto out;
    }

    pok_bool_t preempt_local_disabled_old = current_partition->preempt_local_disabled;

    if(preempt_local_disabled_old || !part->is_event) {
        goto out;
    }
    // Emit events for partition.
    do
    {
        part->preempt_local_disabled = TRUE;
        ja_preempt_enable();
        part->part_sched_ops->on_event();
        ja_preempt_disable();
    } while(part->preempt_local_disabled && part->is_event);

    part->preempt_local_disabled = FALSE;

    // Still with disabled preemption. It is needed for returning from interrupt.

out:
#ifdef POK_NEEDS_GDB
    // Restore user space indicator on return
    pok_in_user_space = in_user_space;
#else
    return;
#endif
}

/**
 * @funcname pok_partition_return_user_common
 *
 * @description
 * Prepares the return to the current partition's user code: disables preemption
 * and lets the partition handle its pending events.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{pok_in_user_space, volatile pok_bool_t, Whether the CPU runs user code
 *   (GDB)}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_01}:
 *   @p pok_partition_return_user_common() shall prepare the return of the
 *   processor to the user code of the current partition: preemption disabled
 *   and the partition's pending events handled.
 *   @traced_from{SRQ_JET_SYS_007}
 *   @traces_to{LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_01,
 *     LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_02,
 *     LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_03}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_01}:
 *   @p pok_partition_return_user_common() shall call
 *   @p pok_preemption_disable() once, before it reads @p preempt_local_disabled
 *   and @p is_event of @p current_partition.
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_01}
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_02}: While
 *   @p preempt_local_disabled and @p is_event of @p current_partition are true,
 *   @p pok_partition_return_user_common() shall set @p preempt_local_disabled
 *   to @p{TRUE} and call @p ja_preempt_enable(), the function @p on_event of
 *   @p part_sched_ops of the partition and @p ja_preempt_disable(), in this
 *   order.
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_01}
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_03}: When
 *   @p preempt_local_disabled or @p is_event of @p current_partition is false,
 *   @p pok_partition_return_user_common() shall set @p preempt_local_disabled
 *   to @p{FALSE} and, with @p{POK_NEEDS_GDB}, @p pok_in_user_space to @p{TRUE}.
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_01}
 *
 * @design
 * 1. Set @p part to @p current_partition.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_01}
 * 2. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_01}
 * 3. While @p{part->preempt_local_disabled} is true and @p{part->is_event} is
 *    true: @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_02}
 *    1. Set @p{part->preempt_local_disabled} to @p{TRUE}.
 *    2. Call @p ja_preempt_enable().
 *    3. Call the function @p{part->part_sched_ops->on_event}.
 *    4. Call @p ja_preempt_disable().
 * 4. Set @p{part->preempt_local_disabled} to @p{FALSE}.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_03}
 * 5. Set @p pok_in_user_space to @p{TRUE}.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_COMMON_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - ja_preempt_enable()
 * - @p{part->part_sched_ops->on_event()} (indirect)
 * - ja_preempt_disable()
 */
static void pok_partition_return_user_common(void)
{
    pok_partition_t* part = current_partition;

    pok_preemption_disable();

    // Emit events for partition.
    while(part->preempt_local_disabled
        && part->is_event)
    {
        part->preempt_local_disabled = TRUE;
        ja_preempt_enable();
        part->part_sched_ops->on_event();
        ja_preempt_disable();
    }

    part->preempt_local_disabled = FALSE;
#ifdef POK_NEEDS_GDB
    pok_in_user_space = TRUE;
#endif
}

/**
 * @funcname pok_partition_return_user
 *
 * @description
 * Prepares the return to user code (syscall return): handles the partition's
 * events and makes the FP state of the thread current.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_PARTITION_RETURN_USER_01}:
 *   @p pok_partition_return_user() shall prepare the return from a system call
 *   to the partition: its events handled and the floating point state of the
 *   returning process in the processor.
 *   @traced_from{SRQ_JET_SYS_007, SRQ_JET_THR_023, SRQ_JET_THR_024}
 *   @traces_to{LLRQ_SCHED_POK_PARTITION_RETURN_USER_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RETURN_USER_01}:
 *   @p pok_partition_return_user() shall call
 *   @p pok_partition_return_user_common() and then
 *   @p pok_partition_return_user_fp().
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RETURN_USER_01}
 *
 * @design
 * 1. Call @p pok_partition_return_user_common().
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_01}
 * 2. Call @p pok_partition_return_user_fp().
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_01}
 *
 * @calls
 * - pok_partition_return_user_common()
 * - pok_partition_return_user_fp()
 */
void pok_partition_return_user(void)
{
    pok_partition_return_user_common();
    pok_partition_return_user_fp();
}

/**
 * @funcname pok_partition_return_user_fp
 *
 * @description
 * Makes the current partition's FP store the CPU's FP state: saves the FP state
 * of the thread that used it last and loads the new one, if they differ.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{fp_store_last, jet_fp_store_t *, The FP store whose state the CPU holds,
 *   or NULL}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01}:
 *   @p pok_partition_return_user_fp() shall put the floating point state of the
 *   current process of the partition into the processor, saving the state of
 *   the process that used it last.
 *   @traced_from{SRQ_JET_THR_023, SRQ_JET_THR_024}
 *   @traces_to{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01,
 *     LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_02}
 * - @hlrid{HLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_02}:
 *   @p pok_partition_return_user_fp() shall change the floating point state of
 *   the processor only for the processes of the partitions, since the kernel
 *   itself does not use the floating point unit.
 *   @traced_from{SRQ_JET_GEN_002}
 *   @traces_to{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_03}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01}: If @p fp_store_last is
 *   not @p fp_store_current of @p current_partition and is not NULL,
 *   @p pok_partition_return_user_fp() shall call @p ja_fp_save() with
 *   @p fp_store_last, then set @p fp_store_last to @p fp_store_current and call
 *   @p ja_fp_restore() with it.
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01}
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_02}: If @p fp_store_last is
 *   not @p fp_store_current and is NULL, @p pok_partition_return_user_fp()
 *   shall set @p fp_store_last to @p fp_store_current and call
 *   @p ja_fp_restore() with it, without calling @p ja_fp_save().
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01}
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_03}: If @p fp_store_last is
 *   @p fp_store_current of @p current_partition,
 *   @p pok_partition_return_user_fp() shall call neither @p ja_fp_save() nor
 *   @p ja_fp_restore().
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_02}
 *
 * @design
 * 1. Set @p part to @p current_partition.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01},
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_02},
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_03}
 * 2. If @p fp_store_last is not equal to @p{part->fp_store_current}:
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01},
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_02},
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_03}
 *    1. If @p fp_store_last is not NULL:
 *       @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01}
 *       1. Call @p ja_fp_save() with the argument @p fp_store_last.
 *    2. Set @p fp_store_last to @p{part->fp_store_current}.
 *       @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01},
 *       @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_02}
 *    3. Call @p ja_fp_restore() with the argument @p fp_store_last.
 *       @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_01},
 *       @llrref{LLRQ_SCHED_POK_PARTITION_RETURN_USER_FP_02}
 *
 * @calls
 * - ja_fp_save()
 * - ja_fp_restore()
 */
void pok_partition_return_user_fp(void)
{
    pok_partition_t* part = current_partition;

    assert(part->fp_store_current != NULL);

    if(fp_store_last != part->fp_store_current)
    {
        if(fp_store_last != NULL)
        {
            ja_fp_save(fp_store_last);
        }

        fp_store_last = part->fp_store_current;
        ja_fp_restore(fp_store_last);
    }
}

#ifdef POK_NEEDS_GDB
/**
 * @funcname jet_fp_sync
 *
 * @description
 * Saves the CPU's FP state into the FP store it belongs to (so that GDB reads
 * it).
 *
 * @globals
 * @table
 * @row{fp_store_last, jet_fp_store_t *, The FP store whose state the CPU holds,
 *   or NULL}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_JET_FP_SYNC_01}: @p jet_fp_sync() shall save the floating
 *   point state of the processor into the store of the process that it belongs
 *   to, so that the GDB server reads it.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_SCHED_JET_FP_SYNC_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_JET_FP_SYNC_01}: If and only if @p fp_store_last is not
 *   NULL, @p jet_fp_sync() shall call @p ja_fp_save() once with it.
 *   @traced_from{HLRQ_SCHED_JET_FP_SYNC_01}
 *
 * @design
 * 1. If @p fp_store_last is not NULL: @llrref{LLRQ_SCHED_JET_FP_SYNC_01}
 *    1. Call @p ja_fp_save() with the argument @p fp_store_last.
 *
 * @calls
 * - ja_fp_save()
 */
void jet_fp_sync(void)
{
    if(fp_store_last != NULL)
    {
        ja_fp_save(fp_store_last);
    }
}

/**
 * @funcname jet_fp_reload
 *
 * @description
 * Loads the FP state of the current FP store into the CPU again (after GDB
 * changed it).
 *
 * @globals
 * @table
 * @row{fp_store_last, jet_fp_store_t *, The FP store whose state the CPU holds,
 *   or NULL}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_JET_FP_RELOAD_01}: @p jet_fp_reload() shall load the
 *   floating point state of the processor again from its store, after the GDB
 *   server changed it.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_SCHED_JET_FP_RELOAD_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_JET_FP_RELOAD_01}: If and only if @p fp_store_last is not
 *   NULL, @p jet_fp_reload() shall call @p ja_fp_restore() once with it.
 *   @traced_from{HLRQ_SCHED_JET_FP_RELOAD_01}
 *
 * @design
 * 1. If @p fp_store_last is not NULL: @llrref{LLRQ_SCHED_JET_FP_RELOAD_01}
 *    1. Call @p ja_fp_restore() with the argument @p fp_store_last.
 *
 * @calls
 * - ja_fp_restore()
 */
void jet_fp_reload(void)
{
    if(fp_store_last != NULL)
    {
        ja_fp_restore(fp_store_last);
    }
}
#endif /* POK_NEEDS_GDB */

/**
 * @funcname pok_partition_jump_user
 *
 * @description
 * Starts a thread in user mode: handles the partition's events, saves the FP
 * state of the last thread, gives the new thread a clean FP state and jumps to
 * its entry.
 *
 * @params
 * @table
 * @row{entry, void (* JET_USER)(void), [in] The thread's entry point (user
 *   address).}
 * @row{stack_user, jet_ustack_t, [in] The thread's user stack.}
 * @row{stack_kernel, jet_stack_t, [in] The thread's kernel stack.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{fp_store_last, jet_fp_store_t *, The FP store whose state the CPU holds,
 *   or NULL}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_PARTITION_JUMP_USER_01}: @p pok_partition_jump_user()
 *   shall start a process in user mode at its entry, with its stack, with a
 *   clean floating point state, after the partition's pending events are
 *   handled.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_THR_024, SRQ_JET_PART_013}
 *   @traces_to{LLRQ_SCHED_POK_PARTITION_JUMP_USER_01,
 *     LLRQ_SCHED_POK_PARTITION_JUMP_USER_02,
 *     LLRQ_SCHED_POK_PARTITION_JUMP_USER_03}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_PARTITION_JUMP_USER_01}: @p pok_partition_jump_user()
 *   shall first call @p pok_partition_return_user_common().
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_JUMP_USER_01}
 * - @llrid{LLRQ_SCHED_POK_PARTITION_JUMP_USER_02}: If and only if
 *   @p fp_store_last is not NULL and is not @p fp_store_current of
 *   @p current_partition, @p pok_partition_jump_user() shall then call
 *   @p ja_fp_save() with @p fp_store_last.
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_JUMP_USER_01}
 * - @llrid{LLRQ_SCHED_POK_PARTITION_JUMP_USER_03}: @p pok_partition_jump_user()
 *   shall then set @p fp_store_last to @p fp_store_current, call
 *   @p ja_fp_init(), and call @p ja_user_space_jump() with @p stack_kernel,
 *   @p space_id of the partition, @p entry and @p stack_user.
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_JUMP_USER_01}
 *
 * @design
 * 1. Set @p part to @p current_partition.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_JUMP_USER_01},
 *    @llrref{LLRQ_SCHED_POK_PARTITION_JUMP_USER_02},
 *    @llrref{LLRQ_SCHED_POK_PARTITION_JUMP_USER_03}
 * 2. Call @p pok_partition_return_user_common().
 *    @llrref{LLRQ_SCHED_POK_PARTITION_JUMP_USER_01}
 * 3. If @p fp_store_last is not NULL and @p fp_store_last is not equal to
 *    @p{part->fp_store_current}: @llrref{LLRQ_SCHED_POK_PARTITION_JUMP_USER_02}
 *    1. Call @p ja_fp_save() with the argument @p fp_store_last.
 * 4. Set @p fp_store_last to @p{part->fp_store_current}.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_JUMP_USER_03}
 * 5. Call @p ja_fp_init(). @llrref{LLRQ_SCHED_POK_PARTITION_JUMP_USER_03}
 * 6. Call @p ja_user_space_jump() with the arguments @p stack_kernel,
 *    @p{part->space_id}, @p entry and @p{(uintptr_t)stack_user}.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_JUMP_USER_03}
 *
 * @calls
 * - pok_partition_return_user_common()
 * - ja_fp_save()
 * - ja_fp_init()
 * - ja_user_space_jump()
 */
void pok_partition_jump_user(void (* JET_USER entry)(void),
    jet_ustack_t stack_user,
    jet_stack_t stack_kernel)
{
    pok_partition_t* part = current_partition;

    pok_partition_return_user_common();

    assert(part->fp_store_current != NULL);

    if((fp_store_last != NULL) && (fp_store_last != part->fp_store_current))
    {
        ja_fp_save(fp_store_last);
    }

    fp_store_last = part->fp_store_current;
    ja_fp_init();

    jet_user_space_jump(
        stack_kernel,
        part->space_id,
        entry,
        (uintptr_t)stack_user);
}

/**
 * @funcname pok_partition_restart
 *
 * @description
 * Restarts the current partition: it gets a new generation and no context, so
 * the scheduler starts it again at its entry. Doesn't return.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{sched_need_recheck, pok_bool_t, Whether the scheduler must look at the
 *   time}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_PARTITION_RESTART_01}: @p pok_partition_restart()
 *   shall restart the current partition at its entry, with a new generation,
 *   and not return.
 *   @traced_from{SRQ_JET_PART_005, SRQ_JET_HM_004}
 *   @traces_to{LLRQ_SCHED_POK_PARTITION_RESTART_01,
 *     LLRQ_SCHED_POK_PARTITION_RESTART_02}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RESTART_01}: @p pok_partition_restart()
 *   shall call @p pok_preemption_disable(), increment @p partition_generation
 *   of @p current_partition, set its @p sp to NULL and @p sched_need_recheck to
 *   @p{TRUE}, call @p pok_preemption_enable(), and then, if it returns,
 *   @p pok_assertion_fail() (@p unreachable()).
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RESTART_01}
 * - @llrid{LLRQ_SCHED_POK_PARTITION_RESTART_02}: If and only if
 *   @p partition_generation is 0 after the increment,
 *   @p pok_partition_restart() shall set it to 1.
 *   @traced_from{HLRQ_SCHED_POK_PARTITION_RESTART_01}
 *
 * @design
 * 1. Set @p part to @p current_partition.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESTART_01}
 * 2. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESTART_01}
 * 3. Increment @p{part->partition_generation}.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESTART_01}
 * 4. If @p{part->partition_generation} is equal to @p{0U}:
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESTART_02}
 *    1. Set @p{part->partition_generation} to @p 1.
 * 5. Set @p{part->sp} to @p NULL. @llrref{LLRQ_SCHED_POK_PARTITION_RESTART_01}
 * 6. Set @p sched_need_recheck to @p{TRUE}.
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESTART_01}
 * 7. Call @p pok_preemption_enable().
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESTART_01}
 * 8. Use the macro @p unreachable().
 *    @llrref{LLRQ_SCHED_POK_PARTITION_RESTART_01}
 *
 * @calls
 * - pok_assertion_fail()
 * - pok_preemption_disable()
 * - pok_preemption_enable()
 */
void pok_partition_restart(void)
{
    pok_partition_t* part = current_partition;
    assert(part != NULL);

    pok_preemption_disable();

    // Assign new generation for partition.
    part->partition_generation++;
    // For the case of overflow.
    if(part->partition_generation == 0U) {
        part->partition_generation = 1;
    }

    part->sp = NULL;
    sched_need_recheck = TRUE;

    pok_preemption_enable();

    unreachable();
}


/**
 * @funcname pok_sched_init
 *
 * @description
 * Initializes the scheduler at boot: the idle partition and its stack.
 *
 * @globals
 * @table
 * @row{partition_idle, pok_partition_t, The idle partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SCHED_POK_SCHED_INIT_01}: @p pok_sched_init() shall initialize,
 *   at boot, the idle partition that runs in the slots without a partition.
 *   @traced_from{SRQ_JET_SCHED_002, SRQ_JET_BOOT_002, SRQ_JET_CFG_010}
 *   @traces_to{LLRQ_SCHED_POK_SCHED_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_SCHED_POK_SCHED_INIT_01}: @p pok_sched_init() shall call
 *   @p pok_partition_init() with the address of @p partition_idle and set its
 *   @p initial_sp to the result of @p pok_stack_alloc() for
 *   @p{KERNEL_STACK_SIZE_DEFAULT}.
 *   @traced_from{HLRQ_SCHED_POK_SCHED_INIT_01}
 *
 * @design
 * 1. Call @p pok_partition_init() with the address of @p partition_idle.
 *    @llrref{LLRQ_SCHED_POK_SCHED_INIT_01}
 * 2. Call @p pok_stack_alloc() with the argument @p{KERNEL_STACK_SIZE_DEFAULT},
 *    and store the result in @p partition_idle.initial_sp.
 *    @llrref{LLRQ_SCHED_POK_SCHED_INIT_01}
 *
 * @calls
 * - pok_partition_init()
 * - pok_stack_alloc()
 */
void pok_sched_init(void)
{
    pok_partition_init(&partition_idle);
    partition_idle.initial_sp = pok_stack_alloc(KERNEL_STACK_SIZE_DEFAULT);
}
