/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-01: a partition restart also
 * resets the error handler configuration (CONFIGURE_ERROR_HANDLER).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * discarded results are cast to void; operands of the same essential
 * type; deviations are documented where a guideline can't be followed;
 * the INIT_WARM/INIT_COLD switch-clauses are combined instead of falling
 * through.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025:
 * pok_sched_arinc_get_thread_at_index() rejects negative indexes explicitly;
 * objects used by one function are defined in it; operands of mixed precedence
 * are parenthesized; deviations are documented where a guideline can't be
 * followed; the ARINC partition is found through base_part.part_arinc instead
 * of container_of(). Long lines are wrapped at 80 columns. Delayed start times
 * and deadlines are computed with pok_time_add(), which cannot overflow.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: the GDB server callbacks
 * follow MISRA C:2025 (they are built on x86_64 now) and give the floating
 * point registers of a process (get_thread_fp_store); processes which
 * haven't been created don't exist for GDB; breakpoints are inserted again
 * after the partition's code is loaded.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: interrupt_frame, jet_fp_store_t,
 * pok_part_ops_t, pok_part_sched_ops_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_partition_mode_e (was pok_partition_mode_t), pok_ret_e (was pok_ret_t).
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
 * Modified by Kirill Brazhnikov, 2026-11-18: the requirements and the design of
 * pok_partition_arinc_init_all() no longer describe the call under
 * POK_NEEDS_INSTRUMENTATION, which no configuration builds; the HLR of
 * pok_partition_arinc_reset() no longer states the check that only an assertion
 * made.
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
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the kernel stack of a
 * partition has KERNEL_STACK_SIZE_DEFAULT bytes, as that of a process.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the GDB server is told before the
 * code of a partition is loaded, too (jet_gdb_space_loading()).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: jet_partition_may_create(): a
 * POSIX partition creates its processes, its ports and its error handler in
 * NORMAL mode, too.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: the stack of the main process
 * comes from the memory for the stacks of the partition (user_stack_addr).
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the event for the end of a time
 * slice is initialized at the start of a partition. Its library handles no
 * mistake of a process then. The calendar time at its start.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: a partition that starts has no
 * shared memory object mapped. A partition that starts or becomes idle has all
 * its ports of the sockets and all its files closed.
 */

/**
 * @file
 * ARINC 653 partitions: their initialization, start (the image is loaded
 * and the main thread runs in INIT mode), the operating modes (INIT_COLD,
 * INIT_WARM, NORMAL, IDLE), the partition status and lock level, and the
 * thread information the GDB server shows.
 */

#include <config.h>

#include <core/partition_arinc.h>
#include <core/shm.h>
#include <core/sched_arinc.h>
#include "thread_internal.h"
#include <common.h>
#include <asp/arch.h>
#include <core/uaccess.h>
#include <system_limits.h>

#include <cswitch.h>
#include <core/loader.h>
#include <alloc.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the heap of a partition is
 * given by its address as a pointer to void.
 * MISRA C:2025 Rule 18.4 deviation (this file): the end of the heap of a
 * partition is its start plus its size.
 */


/**
 * @funcname idle_func
 *
 * @description
 * The context of a partition in IDLE mode: loops forever. Local preemption
 * isn't enabled here: if the partition went IDLE because of errors, idle
 * still has a good chance to work even with some partition data corrupted.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_IDLE_FUNC_01}: @p idle_func() shall run none of
 *   the processes of a partition in @p{IDLE} mode, for ever.
 *   @traced_from{SRQ_JET_PART_007}
 *   @traces_to{LLRQ_PARTITION_ARINC_IDLE_FUNC_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_IDLE_FUNC_01}: @p idle_func() shall call
 *   @p ja_inf_loop(), which does not return, without enabling local preemption.
 *   @traced_from{HLRQ_PARTITION_ARINC_IDLE_FUNC_01}
 *
 * @design
 * 1. Call @p ja_inf_loop(). @llrref{LLRQ_PARTITION_ARINC_IDLE_FUNC_01}
 *
 * @calls
 * - ja_inf_loop()
 */
static void idle_func(void)
{
    ja_inf_loop();
}

/**
 * @funcname pok_partition_arinc_idle
 *
 * @description
 * Puts the current partition into IDLE mode: its context restarts in a loop,
 * with local preemption disabled. Doesn't return.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_01}:
 *   @p pok_partition_arinc_idle() shall put the current partition into @p{IDLE}
 *   mode, in which none of its processes runs again, and not return.
 *   @traced_from{SRQ_JET_PART_014, SRQ_JET_PART_007, SRQ_JET_HM_004}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_02}:
 *   @p pok_partition_arinc_idle() shall close all ports of the sockets that the
 *   partition has.
 *   @traced_from{SRQ_JET_IPC_028}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_02}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_03}:
 *   @p pok_partition_arinc_idle() shall close all files that the partition has
 *   open.
 *   @traced_from{SRQ_JET_FILE_028}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_01}:
 *   @p pok_partition_arinc_idle() shall disable local preemption of the
 *   partition and restart its context on its initial kernel stack in
 *   @p idle_func() with @p ja_context_restart().
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_01}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_02}:
 *   @p pok_partition_arinc_idle() shall call @p jet_sockets_close_all() and
 *   then @p jet_volumes_close_all() once after local preemption is disabled.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_02,
 *     HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_03}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_01}
 * 2. Set @p{part->base_part.preempt_local_disabled} to @p{TRUE}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_01}
 * 3. Call @p jet_sockets_close_all().
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_02}
 * 4. Call @p jet_volumes_close_all().
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_02}
 * 5. Call @p ja_context_restart() with the arguments
 *    @p{part->base_part.initial_sp} and the address of @p{idle_func}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_IDLE_01}
 *
 * @calls
 * - jet_sockets_close_all()
 * - jet_volumes_close_all()
 * - ja_context_restart()
 */
void pok_partition_arinc_idle(void)
{
	pok_partition_arinc_t* part = current_partition_arinc;

	// Unconditionally off preemption.
	part->base_part.preempt_local_disabled = TRUE;
	jet_sockets_close_all();
	jet_volumes_close_all();

	jet_context_restart(part->base_part.initial_sp, &idle_func);
}

/* Helpers */

/**
 * @funcname thread_reset
 *
 * @description
 * Resets a thread at the partition's start: no name (not created).
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_THREAD_RESET_01}: @p thread_reset() shall make
 *   a process slot of a partition one that holds no created process when the
 *   partition starts.
 *   @traced_from{SRQ_JET_PART_004}
 *   @traces_to{LLRQ_PARTITION_ARINC_THREAD_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_THREAD_RESET_01}: @p thread_reset() shall set
 *   the first character of the thread's name to @p{'\0'}.
 *   @traced_from{HLRQ_PARTITION_ARINC_THREAD_RESET_01}
 *
 * @design
 * 1. Set @p{t->name[0]} to @p{'\0'}.
 *    @llrref{LLRQ_PARTITION_ARINC_THREAD_RESET_01}
 *
 * @calls
 * None.
 */
static void thread_reset(pok_thread_t* t)
{
    t->name[0] = '\0';
    // Everything else will be set at thread creation time.
}


/**
 * @funcname thread_init
 *
 * @description
 * Initializes a thread at boot: allocates its kernel stack and its FP store.
 *
 * @params
 * @table
 * @row{t, pok_thread_t *, [out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_THREAD_INIT_01}: @p thread_init() shall give a
 *   process slot, at boot, its kernel stack and the store of its floating point
 *   state.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_PARTITION_ARINC_THREAD_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_THREAD_INIT_01}: @p thread_init() shall
 *   allocate a kernel stack of @p{KERNEL_STACK_SIZE_DEFAULT} bytes with
 *   @p pok_stack_alloc() and an FP store with @p ja_alloc_fp_store().
 *   @traced_from{HLRQ_PARTITION_ARINC_THREAD_INIT_01}
 *
 * @design
 * 1. Call @p pok_stack_alloc() with the argument @p{KERNEL_STACK_SIZE_DEFAULT},
 *    and store the result in @p{t->initial_sp}.
 *    @llrref{LLRQ_PARTITION_ARINC_THREAD_INIT_01}
 * 2. Call @p ja_alloc_fp_store(), and store the result in @p{t->fp_store}.
 *    @llrref{LLRQ_PARTITION_ARINC_THREAD_INIT_01}
 *
 * @calls
 * - pok_stack_alloc()
 * - ja_alloc_fp_store()
 */
static void thread_init(pok_thread_t* t)
{
    t->initial_sp = pok_stack_alloc(KERNEL_STACK_SIZE_DEFAULT);
    t->fp_store = ja_alloc_fp_store();
}

// This name is not accessible for user space

/**
 * @funcname partition_arinc_start
 *
 * @description
 * The start operation of an ARINC 653 partition: loads its image, sets up its
 * shared data, heap, ports, user stacks, scheduler queues and threads, creates
 * the main thread at the image's entry, and starts it.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{heap_end, char *, The end of the heap}
 * @row{heap_start, char *, The user address of the heap}
 * @row{i, size_t, The index of a port or a thread}
 * @row{main_thread_name, static const char[30], The name of the main thread:
 *   "main"}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{thread_main, pok_thread_t *, The main thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_01}:
 *   @p partition_arinc_start() shall load the image of the current partition
 *   into its memory space each time the partition starts.
 *   @traced_from{SRQ_JET_PART_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_02}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_02}:
 *   @p partition_arinc_start() shall start the partition with empty state: its
 *   ports not created, its stacks free, no process created, no error handler,
 *   no pending events or errors.
 *   @traced_from{SRQ_JET_PART_004, SRQ_JET_IPC_004, SRQ_JET_MEM_018}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_03}:
 *   @p partition_arinc_start() shall set up the area that the kernel shares
 *   with the partition: the bounds of its heap, the number of its processes,
 *   its mode, and no current process.
 *   @traced_from{SRQ_JET_MEM_009}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_04,
 *     LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_05,
 *     LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_06,
 *     LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_10}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_04}:
 *   @p partition_arinc_start() shall create the main process of the partition
 *   at the entry point of its image, with the stack size of the configuration,
 *   and run it.
 *   @traced_from{SRQ_JET_PART_013}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08,
 *     LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_09,
 *     LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_11}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_05}: If the partition was
 *   restarted from outside (by the module or the monitor),
 *   @p partition_arinc_start() shall start it in @p{COLD_START} mode
 *   (@p{POK_PARTITION_MODE_INIT_COLD}).
 *   @traced_from{SRQ_JET_PART_001, SRQ_JET_PART_011, SRQ_JET_PART_008}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_06}:
 *   @p partition_arinc_start() shall let the GDB server put its breakpoints
 *   back into the image that was loaded.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_03}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}:
 *   @p partition_arinc_start() shall keep the GDB server from writing
 *   breakpoints into the image while it is being loaded.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_12}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}:
 *   @p partition_arinc_start() shall start the partition as one whose library
 *   handles no mistake of a process.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_13}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_09}:
 *   @p partition_arinc_start() shall start the partition with the calendar time
 *   of now.
 *   @traced_from{SRQ_JET_TIME_014}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_14}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_10}:
 *   @p partition_arinc_start() shall start the partition without a mapping of a
 *   shared memory object.
 *   @traced_from{SRQ_JET_MEM_033}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_15}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_11}:
 *   @p partition_arinc_start() shall start the partition with all its ports of
 *   the sockets closed.
 *   @traced_from{SRQ_JET_IPC_028}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_15}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_12}:
 *   @p partition_arinc_start() shall start the partition without an open file.
 *   @traced_from{SRQ_JET_FILE_028}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_15}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_01}: If and only if
 *   @p restarted_externally of the base partition of
 *   @p{current_partition_arinc} is true, @p partition_arinc_start() shall set
 *   it to @p{FALSE} and @p mode of the partition to
 *   @p{POK_PARTITION_MODE_INIT_COLD}.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_05}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_02}:
 *   @p partition_arinc_start() shall call @p jet_loader_elf_load() once with
 *   @p space_id of the base partition minus 1, @p space_id and the address of
 *   @p main_entry of the partition.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_01}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_03}: With
 *   @p{POK_NEEDS_GDB}, @p partition_arinc_start() shall then call
 *   @p jet_gdb_space_loaded() once with @p space_id.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_06}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_04}:
 *   @p partition_arinc_start() shall set @p kshd of the partition to the result
 *   of @p ja_space_shared_data() for @p space_id.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_03}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_05}: If @p heap_size of
 *   the partition is greater than 0, @p partition_arinc_start() shall set
 *   @p heap_start of the shared data to the result of @p ja_space_get_heap()
 *   for @p space_id and @p heap_end to that address plus @p heap_size.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_03}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_06}: If @p heap_size of
 *   the partition is 0, @p partition_arinc_start() shall set @p heap_start and
 *   @p heap_end of the shared data to NULL.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_03}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}:
 *   @p partition_arinc_start() shall call @p pok_port_queuing_init() for each
 *   of the @p nports_queuing elements of @p ports_queuing and
 *   @p pok_port_sampling_init() for each of the @p nports_sampling elements of
 *   @p ports_sampling, @p ja_ustack_init() with @p space_id,
 *   @p INIT_LIST_HEAD() for @p eligible_threads, @p delayed_event_queue_init()
 *   for @p partition_delayed_events, @p delayed_event_init() for @p slice_event
 *   and @p thread_reset() for each of the @p nthreads elements of @p threads,
 *   set @p nthreads_used to 0 and @p thread_current to NULL, and, with
 *   @p{POK_NEEDS_ERROR_HANDLING}, set @p thread_error to NULL,
 *   @p error_handler_concurrency to @p{POK_ERROR_HANDLER_PROCESSES_PAUSE} and
 *   @p error_handler_core to @p{POK_CORE_AFFINITY_NO_PREFERENCE} and call
 *   @p INIT_LIST_HEAD() for @p error_list.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_02}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}:
 *   @p partition_arinc_start() shall set, in
 *   @p{threads[POK_PARTITION_ARINC_MAIN_THREAD_ID]}, @p entry to @p main_entry,
 *   @p base_priority to 0, @p period and @p time_capacity to
 *   @p{POK_TIME_INFINITY}, @p deadline to @p{DEADLINE_SOFT}, @p name to
 *   @p{"main"} (@p strncpy() with @p{MAX_NAME_LENGTH}), @p user_stack_size to
 *   @p main_user_stack_size of the partition and @p user_stack_addr to NULL,
 *   call @p thread_create() once with that thread, and set @p nthreads_used to
 *   @p{POK_PARTITION_ARINC_MAIN_THREAD_ID} plus 1.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_04}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_09}: If
 *   @p thread_create() returns false for the main thread,
 *   @p partition_arinc_start() shall call @p pok_assertion_fail() (@p
 *   unreachable()).
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_04}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_10}:
 *   @p partition_arinc_start() shall then set, in the shared data,
 *   @p current_thread_id to @p{JET_THREAD_ID_NONE}, @p max_n_threads to
 *   @p nthreads and @p partition_mode to @p mode of the partition.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_03}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_11}:
 *   @p partition_arinc_start() shall end with a call of @p sched_arinc_start().
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_04}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_12}: With
 *   @p{POK_NEEDS_GDB}, @p partition_arinc_start() shall call
 *   @p jet_gdb_space_loading() once with @p space_id before it calls
 *   @p jet_loader_elf_load().
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_13}:
 *   @p partition_arinc_start() shall set @p signal_entry and @p signal_faults
 *   in the shared data of the partition to 0.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_14}:
 *   @p partition_arinc_start() shall set @p calendar_start of the partition to
 *   the result of @p jet_calendar_start().
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_09}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_15}:
 *   @p partition_arinc_start() shall call @p{jet_shm_partition_start()},
 *   @p jet_sockets_close_all() and @p jet_volumes_close_all() once, in this
 *   order.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_10,
 *     HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_11,
 *     HLRQ_PARTITION_ARINC_PARTITION_ARINC_START_12}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_01},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_02},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 2. If @p{part->base_part.restarted_externally} is true:
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_01}
 *    1. Set @p{part->base_part.restarted_externally} to @p{FALSE}.
 *    2. Set @p{part->mode} to @p{POK_PARTITION_MODE_INIT_COLD}.
 * 3. Call @p jet_gdb_space_loading() with the argument
 *    @p{part->base_part.space_id}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_12}
 * 4. Call @p jet_loader_elf_load() with the arguments
 *    @p{part->base_part.space_id - 1U}, @p{part->base_part.space_id} and the
 *    address of @p{part->main_entry}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_02}
 * 5. Call @p jet_gdb_space_loaded() with the argument
 *    @p{part->base_part.space_id}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_03}
 * 6. Call @p ja_space_shared_data() with the argument
 *    @p{part->base_part.space_id}, and store the result in @p{part->kshd}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_04}
 * 7. If @p{part->heap_size} is greater than @p{0U}:
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_05},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_06}
 *    1. Call @p ja_space_get_heap() with the argument
 *       @p{part->base_part.space_id}, and store the result in @p heap_start.
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_05}
 *    2. Set @p heap_end to @p{heap_start + part->heap_size}.
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_05}
 *    3. Set @p{part->kshd->heap_start} to @p heap_start.
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_05}
 *    4. Set @p{part->kshd->heap_end} to @p heap_end.
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_05}
 * 8. Otherwise: @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_06}
 *    1. Set @p{part->kshd->heap_start} to @p NULL.
 *    2. Set @p{part->kshd->heap_end} to @p NULL.
 * 9. Set @p i to @p{0U}; then while @p i is less than @p{part->nports_queuing},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 *    1. Call @p pok_port_queuing_init() with the address of
 *       @p{part->ports_queuing[i]}.
 * 10. Set @p i to @p{0U}; then while @p i is less than
 *     @p{part->nports_sampling}, repeat (after each pass: increment @p i):
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 *     1. Call @p pok_port_sampling_init() with the address of
 *        @p{part->ports_sampling[i]}.
 * 11. Call @p ja_ustack_init() with the argument @p{part->base_part.space_id}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 12. Call @p INIT_LIST_HEAD() with the address of @p{part->eligible_threads}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 13. Call @p delayed_event_queue_init() with the address of
 *     @p{part->partition_delayed_events}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 14. Call @p delayed_event_init() with the address of @p{part->slice_event}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 15. Set @p i to @p{0U}; then while @p i is less than @p{part->nthreads},
 *     repeat (after each pass: increment @p i):
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 *     1. Call @p thread_reset() with the address of @p{part->threads[i]}.
 * 16. Set @p{part->nthreads_used} to @p 0.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 17. Set @p{part->thread_current} to @p NULL.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 18. Set @p{part->thread_error} to @p NULL.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 19. Set @p{part->error_handler_concurrency} to
 *     @p{POK_ERROR_HANDLER_PROCESSES_PAUSE}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 20. Set @p{part->error_handler_core} to @p{POK_CORE_AFFINITY_NO_PREFERENCE}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 21. Call @p INIT_LIST_HEAD() with the address of @p{part->error_list}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_07}
 * 22. Set @p thread_main to the address of
 *     @p{part->threads[POK_PARTITION_ARINC_MAIN_THREAD_ID]}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 23. Set @p{thread_main->entry} to @p{(void* JET_USER)part->main_entry}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 24. Set @p{thread_main->base_priority} to @p 0.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 25. Set @p{thread_main->period} to @p{POK_TIME_INFINITY}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 26. Set @p{thread_main->time_capacity} to @p{POK_TIME_INFINITY}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 27. Set @p{thread_main->deadline} to @p{DEADLINE_SOFT}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 28. Call @p strncpy() with the arguments @p{thread_main->name},
 *     @p main_thread_name and @p{MAX_NAME_LENGTH}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 29. Set @p{thread_main->user_stack_size} to @p{part->main_user_stack_size}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 30. Set @p{thread_main->user_stack_addr} to @p NULL.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 31. If @p{thread_create(thread_main)} is false:
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08},
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_09}
 *     1. Use the macro @p unreachable().
 *        @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_09}
 * 32. Set @p{part->nthreads_used} to
 *     @p{POK_PARTITION_ARINC_MAIN_THREAD_ID + 1U}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_08}
 * 33. Set @p{part->kshd->current_thread_id} to @p{JET_THREAD_ID_NONE}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_10}
 * 34. Set @p{part->kshd->max_n_threads} to @p{part->nthreads}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_10}
 * 35. Set @p{part->kshd->partition_mode} to @p{part->mode}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_10}
 * 36. Set @p{part->kshd->signal_entry} to @p{0U}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_13}
 * 37. Set @p{part->kshd->signal_faults} to @p{0U}.
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_13}
 * 38. Set @p{part->calendar_start} to @p jet_calendar_start().
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_14}
 * 39. Call @p jet_shm_partition_start().
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_15}
 * 40. Call @p jet_sockets_close_all().
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_15}
 * 41. Call @p jet_volumes_close_all().
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_15}
 * 42. Call @p sched_arinc_start().
 *     @llrref{LLRQ_PARTITION_ARINC_PARTITION_ARINC_START_11}
 *
 * @calls
 * - jet_gdb_space_loading()
 * - jet_loader_elf_load()
 * - jet_gdb_space_loaded()
 * - ja_space_shared_data()
 * - ja_space_get_heap()
 * - pok_port_queuing_init()
 * - pok_port_sampling_init()
 * - ja_ustack_init()
 * - INIT_LIST_HEAD()
 * - delayed_event_queue_init()
 * - delayed_event_init()
 * - thread_reset()
 * - strncpy()
 * - thread_create()
 * - pok_assertion_fail()
 * - jet_calendar_start()
 * - jet_shm_partition_start()
 * - jet_sockets_close_all()
 * - jet_volumes_close_all()
 * - sched_arinc_start()
 */
static void partition_arinc_start(void)
{
    static const char main_thread_name[MAX_NAME_LENGTH] = "main";

    pok_partition_arinc_t* part = current_partition_arinc;

	if(part->base_part.restarted_externally)
	{
		part->base_part.restarted_externally = FALSE;
		part->mode = POK_PARTITION_MODE_INIT_COLD;
	}

#ifdef POK_NEEDS_GDB
	// The load can take longer than this time slot: GDB can come in between.
	jet_gdb_space_loading(part->base_part.space_id);
#endif /* POK_NEEDS_GDB */
	jet_loader_elf_load(part->base_part.space_id - 1U, /* elf_id*/
		part->base_part.space_id,
		&part->main_entry);
#ifdef POK_NEEDS_GDB
	// Loading has overwritten the breakpoints inserted into the code.
	jet_gdb_space_loaded(part->base_part.space_id);
#endif /* POK_NEEDS_GDB */

	part->kshd = ja_space_shared_data(part->base_part.space_id);

	if(part->heap_size > 0U) {
       char JET_USER *heap_start = ja_space_get_heap(part->base_part.space_id);
       char JET_USER *heap_end = heap_start + part->heap_size;

       part->kshd->heap_start = heap_start;
       part->kshd->heap_end = heap_end;
    }
    else {
       // No heap is requested.
       part->kshd->heap_start = NULL;
       part->kshd->heap_end = NULL;
    }

	for(size_t i = 0U; i < part->nports_queuing; i++)
	{
		pok_port_queuing_init(&part->ports_queuing[i]);
	}

	for(size_t i = 0U; i < part->nports_sampling; i++)
	{
		pok_port_sampling_init(&part->ports_sampling[i]);
	}

	ja_ustack_init(part->base_part.space_id);

	INIT_LIST_HEAD(&part->eligible_threads);
	delayed_event_queue_init(&part->partition_delayed_events);
	delayed_event_init(&part->slice_event);

	for(uint32_t i = 0U; i < part->nthreads; i++)
	{
		thread_reset(&part->threads[i]);
	}

	part->nthreads_used = 0;

	part->thread_current = NULL;
#ifdef POK_NEEDS_ERROR_HANDLING
	part->thread_error = NULL;
	part->error_handler_concurrency = POK_ERROR_HANDLER_PROCESSES_PAUSE;
	part->error_handler_core = POK_CORE_AFFINITY_NO_PREFERENCE;
	INIT_LIST_HEAD(&part->error_list);
#endif

    pok_thread_t* thread_main = &part->threads[POK_PARTITION_ARINC_MAIN_THREAD_ID];

	/* MISRA C:2025 Rule 11.1 deviation: thread entry points are user
	 * addresses. */
	thread_main->entry = (void* JET_USER)part->main_entry;
	thread_main->base_priority = 0;
	thread_main->period = POK_TIME_INFINITY;
	thread_main->time_capacity = POK_TIME_INFINITY;
	thread_main->deadline = DEADLINE_SOFT;
	(void) strncpy(thread_main->name, main_thread_name, MAX_NAME_LENGTH);
	thread_main->user_stack_size = part->main_user_stack_size;
	thread_main->user_stack_addr = NULL;

    if(!thread_create(thread_main)) {
    	unreachable(); // Configurator should check stack size for main thread.
    }

	part->nthreads_used = POK_PARTITION_ARINC_MAIN_THREAD_ID + 1U;

	// Fill initial kernel shared data.
	part->kshd->current_thread_id = JET_THREAD_ID_NONE;
	part->kshd->max_n_threads = part->nthreads;
	part->kshd->partition_mode = part->mode;
	part->kshd->signal_entry = 0U;
	part->kshd->signal_faults = 0U;
	part->calendar_start = jet_calendar_start();
	jet_shm_partition_start();
	jet_sockets_close_all();
	jet_volumes_close_all();

	sched_arinc_start();

	/* Current context is lost and may be reused for "do_nothing" thread
	 * or for IDLE partition's mode.
	 */
}

/**
 * @funcname pok_partition_arinc_reset
 *
 * @description
 * Restarts the current partition in INIT_COLD or INIT_WARM mode (its callers
 * never ask for a warm start during a cold one). Doesn't return.
 *
 * @params
 * @table
 * @row{mode, pok_partition_mode_e, [in] INIT_COLD or INIT_WARM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_RESET_01}:
 *   @p pok_partition_arinc_reset() shall restart the current partition in
 *   @p{COLD_START} or @p{WARM_START} mode, and not return.
 *   @traced_from{SRQ_JET_PART_005, SRQ_JET_HM_004}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_RESET_01}:
 *   @p pok_partition_arinc_reset() shall set @p preempt_local_disabled of the
 *   base partition to @p{TRUE} and @p mode of the partition to @p mode, and
 *   then call @p pok_partition_restart().
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_RESET_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_RESET_01}
 * 2. Set @p{part->base_part.preempt_local_disabled} to @p{TRUE}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_RESET_01}
 * 3. Set @p{part->mode} to @p mode.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_RESET_01}
 * 4. Call @p pok_partition_restart().
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_RESET_01}
 *
 * @calls
 * - pok_partition_restart()
 */
void pok_partition_arinc_reset(pok_partition_mode_e mode)
{
	pok_partition_arinc_t* part = current_partition_arinc;

	part->base_part.preempt_local_disabled = TRUE;

	assert((mode == POK_PARTITION_MODE_INIT_WARM)
		|| (mode == POK_PARTITION_MODE_INIT_COLD));

	assert((mode == POK_PARTITION_MODE_INIT_COLD) ||
		(part->mode != POK_PARTITION_MODE_INIT_COLD));

	part->mode = mode;

	pok_partition_restart();
}

#ifdef POK_NEEDS_GDB
/**
 * @funcname pok_sched_arinc_get_number_of_threads
 *
 * @description
 * The GDB operation of ARINC 653 partitions: the number of threads, the idle
 * context counting as one.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition.}
 * @endtable
 *
 * @return The number of threads plus 1.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{part_arinc, const pok_partition_arinc_t *, The ARINC 653 partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_NUMBER_OF_THREADS_01}:
 *   @p pok_sched_arinc_get_number_of_threads() shall return to the GDB server
 *   the number of threads of a partition: the number of its process slots plus
 *   one for the idle thread.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_NUMBER_OF_THREADS_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_NUMBER_OF_THREADS_01}:
 *   @p pok_sched_arinc_get_number_of_threads() shall return @p{nthreads + 1}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_NUMBER_OF_THREADS_01}
 *
 * @design
 * 1. Set @p part_arinc to @p{part->part_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_NUMBER_OF_THREADS_01}
 * 2. Return @p{(int32_t)part_arinc->nthreads + 1}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_NUMBER_OF_THREADS_01}
 *
 * @calls
 * None.
 */
static int32_t pok_sched_arinc_get_number_of_threads(pok_partition_t* part)
{
	const pok_partition_arinc_t* part_arinc = part->part_arinc;

	return (int32_t)part_arinc->nthreads + 1; //IDLE thread
}

/**
 * @funcname pok_sched_arinc_get_current_thread_index
 *
 * @description
 * The GDB operation of ARINC 653 partitions: the index of the current thread
 * (the last index for the idle context).
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition.}
 * @endtable
 *
 * @return The index.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a thread}
 * @row{index, uint32_t, The index found}
 * @row{part_arinc, const pok_partition_arinc_t *, The ARINC 653 partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_01}:
 *   If the current thread of a partition is one of its processes,
 *   @p pok_sched_arinc_get_current_thread_index() shall return the index of its
 *   process slot.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{
 *     LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_02}:
 *   If the current thread of a partition is none of its processes,
 *   @p pok_sched_arinc_get_current_thread_index() shall return the number of
 *   its process slots, the index that stands for the idle thread.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{
 *     LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_01}:
 *   If @p thread_current of the partition (@p part_arinc of @p part) is the
 *   address of one of its @p nthreads elements of @p threads,
 *   @p pok_sched_arinc_get_current_thread_index() shall return the index of
 *   that element.
 *   @traced_from{
 *     HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_01}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_02}:
 *   If @p thread_current is the address of none of them,
 *   @p pok_sched_arinc_get_current_thread_index() shall return @p nthreads.
 *   @traced_from{
 *     HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_02}
 *
 * @design
 * 1. Set @p part_arinc to @p{part->part_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_02}
 * 2. Set @p index to @p{part_arinc->nthreads}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_02}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p{part_arinc->nthreads},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_02}
 *    1. If the address of @p{part_arinc->threads[i]} is equal to
 *       @p{part_arinc->thread_current}:
 *       1. Set @p index to @p i.
 * 4. Return @p{(int32_t)index}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_CURRENT_THREAD_INDEX_02}
 *
 * @calls
 * None.
 */
static int32_t pok_sched_arinc_get_current_thread_index(pok_partition_t* part)
{
	const pok_partition_arinc_t* part_arinc = part->part_arinc;
	uint32_t index = part_arinc->nthreads; //IDLE thread

	for(uint32_t i = 0U; i < part_arinc->nthreads; i++)
	{
		if(&part_arinc->threads[i] == part_arinc->thread_current) {
			index = i;
		}
	}

	return (int32_t)index;
}

/**
 * @funcname arinc_thread_is_created
 *
 * @description
 * Tells whether the thread at an index is created.
 *
 * @params
 * @table
 * @row{part, const pok_partition_arinc_t *, [in] The ARINC 653 partition.}
 * @row{index, int32_t, [in] The index.}
 * @endtable
 *
 * @return TRUE if the index is below the number of threads used.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_01}: If @p index is
 *   from 0 to the number of created processes of a partition minus 1,
 *   @p arinc_thread_is_created() shall return true.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_02}: If @p index is
 *   negative or not less than the number of created processes of a partition,
 *   @p arinc_thread_is_created() shall return false.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_01}: If @p index is not
 *   less than 0 and is less than @p nthreads_used of @p part,
 *   @p arinc_thread_is_created() shall return true.
 *   @traced_from{HLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_01}
 * - @llrid{LLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_02}: If @p index is
 *   less than 0 or is not less than @p nthreads_used of @p part,
 *   @p arinc_thread_is_created() shall return false.
 *   @traced_from{HLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_02}
 *
 * @design
 * 1. Return @p{(index >= 0) && ((uint32_t) index < part->nthreads_used)}.
 *    @llrref{LLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_01},
 *    @llrref{LLRQ_PARTITION_ARINC_ARINC_THREAD_IS_CREATED_02}
 *
 * @calls
 * None.
 */
static pok_bool_t arinc_thread_is_created(const pok_partition_arinc_t* part,
	int32_t index)
{
	return (index >= 0) && ((uint32_t) index < part->nthreads_used);
}

/**
 * @funcname pok_sched_arinc_get_thread_at_index
 *
 * @description
 * The GDB operation of ARINC 653 partitions: the thread at an index (NULL for
 * the idle context).
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition.}
 * @row{index, int32_t, [in] The index.}
 * @row{private, void **, [out] Where the thread is stored.}
 * @endtable
 *
 * @return 0 if there is one, 1 otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{part_arinc, pok_partition_arinc_t *, The ARINC 653 partition}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_01}: If a
 *   partition has a process at @p index, or @p index is the number of its
 *   processes (its idle thread), @p pok_sched_arinc_get_thread_at_index() shall
 *   give the GDB server that thread at @p private and return 0.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_01,
 *     LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_02}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_02}: If a
 *   partition has no process at @p index and @p index is not the number of its
 *   processes, @p pok_sched_arinc_get_thread_at_index() shall return 1.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_03}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_01}: If
 *   @p index is not less than 0 and is @p nthreads of the partition (@p
 *   part_arinc of @p part), @p pok_sched_arinc_get_thread_at_index() shall
 *   store NULL at @p private and return 0.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_01}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_02}: If
 *   @p index is not @p nthreads and @p arinc_thread_is_created() returns true
 *   for the partition and @p index, @p pok_sched_arinc_get_thread_at_index()
 *   shall store the address of @p{threads[index]} at @p private and return 0.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_01}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_03}: If
 *   @p index is not @p nthreads and @p arinc_thread_is_created() returns false,
 *   @p pok_sched_arinc_get_thread_at_index() shall return 1 and leave the
 *   pointer at @p private as it is.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_02}
 *
 * @design
 * 1. Set @p part_arinc to @p{part->part_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_02},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_03}
 * 2. Set @p ret to @p 0.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_02},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_03}
 * 3. If @p index is greater than or equal to @p 0 and @p{(uint32_t) index} is
 *    equal to @p{part_arinc->nthreads}:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_01}
 *    1. Set @p{*private} to @p NULL.
 * 4. Otherwise, if @p{arinc_thread_is_created(part_arinc, index)} is true:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_02}
 *    1. Set @p{*private} to the address of @p{part_arinc->threads[index]}.
 * 5. Otherwise:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_03}
 *    1. Set @p ret to @p 1.
 * 6. Return @p ret.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_02},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_AT_INDEX_03}
 *
 * @calls
 * - arinc_thread_is_created()
 */
static int32_t pok_sched_arinc_get_thread_at_index(pok_partition_t* part,
	int32_t index, void** private)
{
	pok_partition_arinc_t* part_arinc = part->part_arinc;
	int32_t ret = 0;

	if((index >= 0) && ((uint32_t) index == part_arinc->nthreads)) {
		*private = NULL;
	} else if(arinc_thread_is_created(part_arinc, index)) {
		*private = &part_arinc->threads[index];
	} else {
		ret = 1;
	}

	return ret;
}

/**
 * @funcname arinc_thread_write_str
 *
 * @description
 * Prints a string with the GDB server's print callback.
 *
 * @params
 * @table
 * @row{print_cb, print_cb_t, [in] The callback.}
 * @row{cb_data, void *, [in] The data passed to the callback.}
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_ARINC_THREAD_WRITE_STR_01}:
 *   @p arinc_thread_write_str() shall give a string to the print callback of
 *   the GDB server.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_ARINC_THREAD_WRITE_STR_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_ARINC_THREAD_WRITE_STR_01}:
 *   @p arinc_thread_write_str() shall call @p print_cb once with @p s, the
 *   result of @p strlen() for @p s and @p cb_data.
 *   @traced_from{HLRQ_PARTITION_ARINC_ARINC_THREAD_WRITE_STR_01}
 *
 * @design
 * 1. Call the function @p print_cb with the arguments @p s, @p{strlen(s)} and
 *    @p cb_data. @llrref{LLRQ_PARTITION_ARINC_ARINC_THREAD_WRITE_STR_01}
 *
 * @calls
 * - @p print_cb() (indirect)
 * - strlen()
 */
static void arinc_thread_write_str(print_cb_t print_cb, void* cb_data,
	const char* s)
{
	print_cb(s, strlen(s), cb_data);
}

/**
 * @funcname pok_sched_arinc_get_thread_info
 *
 * @description
 * The GDB operation of ARINC 653 partitions: the description of a thread, its
 * name and state (Stopped, Waiting, Suspended, Running or Ready), "IDLE" for
 * the idle context, "[Not created]" for an unused index.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition.}
 * @row{index, int32_t, [in] The index.}
 * @row{private, void *, [in] The thread, or NULL for the idle context.}
 * @row{print_cb, print_cb_t, [in] The print callback.}
 * @row{cb_data, void *, [in] The data passed to the callback.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{part_arinc, const pok_partition_arinc_t *, The ARINC 653 partition}
 * @row{state, const char *, The name of the thread's state}
 * @row{t, const pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_01}: If the
 *   thread is the idle thread of a partition,
 *   @p pok_sched_arinc_get_thread_info() shall give the GDB server the
 *   description @p{"IDLE"}.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_02}: If the
 *   thread is the main process of a partition,
 *   @p pok_sched_arinc_get_thread_info() shall give the GDB server its name as
 *   the description.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_02}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}: If the
 *   thread is another created process of a partition,
 *   @p pok_sched_arinc_get_thread_info() shall give the GDB server its name and
 *   its state (Stopped, Waiting, Suspended, Running or Ready) as the
 *   description.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03,
 *     LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_04,
 *     LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_05,
 *     LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_06,
 *     LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_07,
 *     LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_08}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_04}: If the
 *   thread is a process of a partition that is not created,
 *   @p pok_sched_arinc_get_thread_info() shall give the GDB server the
 *   description @p{"[Not created]"}.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_09}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_01}: If
 *   @p private is NULL, @p pok_sched_arinc_get_thread_info() shall call
 *   @p arinc_thread_write_str() once with @p print_cb, @p cb_data and
 *   @p{"IDLE"}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_01}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_02}: If
 *   @p private is not NULL and @p index is
 *   @p{POK_PARTITION_ARINC_MAIN_THREAD_ID},
 *   @p pok_sched_arinc_get_thread_info() shall call @p arinc_thread_write_str()
 *   once with @p print_cb, @p cb_data and @p name of the thread.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_02}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}: If
 *   @p private is not NULL, @p index is not that of the main thread and
 *   @p arinc_thread_is_created() returns true for the partition and @p index,
 *   @p pok_sched_arinc_get_thread_info() shall call @p arinc_thread_write_str()
 *   with @p print_cb, @p cb_data and, in this order, @p name of the thread,
 *   @p{" "} and the state below.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_04}: If
 *   @p state of the thread is @p{POK_STATE_STOPPED} or @p{POK_STATE_WAITING},
 *   @p pok_sched_arinc_get_thread_info() shall take @p{"Stopped"} or
 *   @p{"Waiting"}, in this order, as the state.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_05}: If
 *   @p state of the thread is @p{POK_STATE_RUNNABLE} and its @p suspended is
 *   true, @p pok_sched_arinc_get_thread_info() shall take @p{"Suspended"} as
 *   the state.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_06}: If
 *   @p state of the thread is @p{POK_STATE_RUNNABLE}, its @p suspended is false
 *   and it is @p thread_current of the partition,
 *   @p pok_sched_arinc_get_thread_info() shall take @p{"Running"} as the state.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_07}: If
 *   @p state of the thread is @p{POK_STATE_RUNNABLE}, its @p suspended is false
 *   and it is not @p thread_current of the partition,
 *   @p pok_sched_arinc_get_thread_info() shall take @p{"Ready"} as the state.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_08}: If
 *   @p state of the thread is none of @p{POK_STATE_STOPPED},
 *   @p{POK_STATE_WAITING} and @p{POK_STATE_RUNNABLE},
 *   @p pok_sched_arinc_get_thread_info() shall call @p pok_assertion_fail() (@p
 *   unreachable()).
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_09}: If
 *   @p private is not NULL, @p index is not that of the main thread and
 *   @p arinc_thread_is_created() returns false,
 *   @p pok_sched_arinc_get_thread_info() shall call @p arinc_thread_write_str()
 *   once with @p print_cb, @p cb_data and @p{"[Not created]"}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_04}
 *
 * @design
 * 1. Set @p t to @p private.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_02},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_09}
 * 2. Set @p part_arinc to @p{part->part_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 * 3. If @p t is NULL:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_01}
 *    1. Call @p arinc_thread_write_str() with the arguments @p print_cb,
 *       @p cb_data and @p{"IDLE"}.
 * 4. Otherwise, if @p index is equal to
 *    @p{(int32_t)POK_PARTITION_ARINC_MAIN_THREAD_ID}:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_02}
 *    1. Call @p arinc_thread_write_str() with the arguments @p print_cb,
 *       @p cb_data and @p{t->name}.
 * 5. Otherwise, if @p{arinc_thread_is_created(part_arinc, index)} is true:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_04},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_05},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_06},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_07},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_08}
 *    1. Set @p state to @p{""}.
 *       @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 *    2. Depending on @p{t->state}:
 *       @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_04},
 *       @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_05},
 *       @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_06},
 *       @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_07},
 *       @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_08}
 *       1. Case @p{POK_STATE_STOPPED}:
 *          @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_04}
 *          1. Set @p state to @p{"Stopped"}.
 *          2. Leave the switch.
 *       2. Case @p{POK_STATE_WAITING}:
 *          @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_04}
 *          1. Set @p state to @p{"Waiting"}.
 *          2. Leave the switch.
 *       3. Case @p{POK_STATE_RUNNABLE}:
 *          @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_05},
 *          @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_06},
 *          @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_07}
 *          1. If @p{t->suspended} is true:
 *             @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_05}
 *             1. Set @p state to @p{"Suspended"}.
 *          2. Otherwise, if @p{part_arinc->thread_current} is equal to @p{t}:
 *             @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_06}
 *             1. Set @p state to @p{"Running"}.
 *          3. Otherwise:
 *             @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_07}
 *             1. Set @p state to @p{"Ready"}.
 *          4. Leave the switch.
 *       4. Otherwise (default):
 *          @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_08}
 *          1. Use the macro @p unreachable().
 *          2. Leave the switch.
 *    3. Call @p arinc_thread_write_str() with the arguments @p print_cb,
 *       @p cb_data and @p{t->name}.
 *       @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 *    4. Call @p arinc_thread_write_str() with the arguments @p print_cb,
 *       @p cb_data and @p{" "}.
 *       @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 *    5. Call @p arinc_thread_write_str() with the arguments @p print_cb,
 *       @p cb_data and @p state.
 *       @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_03}
 * 6. Otherwise:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_INFO_09}
 *    1. Call @p arinc_thread_write_str() with the arguments @p print_cb,
 *       @p cb_data and @p{"[Not created]"}.
 *
 * @calls
 * - arinc_thread_write_str()
 * - arinc_thread_is_created()
 * - pok_assertion_fail()
 */
/* MISRA C:2025 Rule 11.5 deviation (the functions below): the GDB server
 * passes the thread to the callbacks as a pointer to void ('private'). */
static void pok_sched_arinc_get_thread_info(pok_partition_t* part,
	int32_t index, void* private, print_cb_t print_cb, void* cb_data)
{
	const pok_thread_t* t = private;
	const pok_partition_arinc_t* part_arinc = part->part_arinc;

	if(t == NULL)
	{
		arinc_thread_write_str(print_cb, cb_data, "IDLE");
	}
	else if(index == (int32_t)POK_PARTITION_ARINC_MAIN_THREAD_ID)
	{
		// Main thread. Currently do not bother with its state
		arinc_thread_write_str(print_cb, cb_data, t->name);
	}
	else if(arinc_thread_is_created(part_arinc, index))
	{
		const char* state = "";

		switch(t->state)
		{
		case POK_STATE_STOPPED:
			state = "Stopped";
			break;
		case POK_STATE_WAITING:
			// Waiting for anything except resume.
			state = "Waiting";
			break;
		case POK_STATE_RUNNABLE:
			if(t->suspended) {
				state = "Suspended";
			} else if(part_arinc->thread_current == t) {
				state = "Running";
			} else {
				state = "Ready";
			}
			break;
		default:
			unreachable();
			break;
		}

		arinc_thread_write_str(print_cb, cb_data, t->name);
		// Write state of the thread
		arinc_thread_write_str(print_cb, cb_data, " ");
		arinc_thread_write_str(print_cb, cb_data, state);
	}
	else
	{
		arinc_thread_write_str(print_cb, cb_data, "[Not created]");
	}
}

/**
 * @funcname pok_sched_arinc_get_thread_registers
 *
 * @description
 * The GDB operation of ARINC 653 partitions: the user registers saved when a
 * thread entered the kernel.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition.}
 * @row{index, int32_t, [in] The index.}
 * @row{private, void *, [in] The thread.}
 * @endtable
 *
 * @return The registers, or NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{regs, interrupt_frame *, The registers}
 * @row{t, const pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_01}: If
 *   the thread of the GDB server is a created process,
 *   @p pok_sched_arinc_get_thread_registers() shall return the user registers
 *   of the process saved when it entered the kernel.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_02}: If
 *   the thread of the GDB server is not a created process,
 *   @p pok_sched_arinc_get_thread_registers() shall return @p NULL.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_01}: If
 *   @p private is not NULL and @p arinc_thread_is_created() returns true for
 *   @p part_arinc of @p part and @p index,
 *   @p pok_sched_arinc_get_thread_registers() shall return @p entry_sp_user of
 *   the thread at @p private.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_01}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_02}: If
 *   @p private is NULL, or @p arinc_thread_is_created() returns false for
 *   @p part_arinc of @p part and @p index,
 *   @p pok_sched_arinc_get_thread_registers() shall return NULL.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_02}
 *
 * @design
 * 1. Set @p t to @p private.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_02}
 * 2. Set @p regs to @p NULL.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_02}
 * 3. If @p t is not NULL and
 *    @p{arinc_thread_is_created(part->part_arinc, index)} is true:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_02}
 *    1. Set @p regs to @p{t->entry_sp_user}.
 * 4. Return @p regs.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_REGISTERS_02}
 *
 * @calls
 * - arinc_thread_is_created()
 */
static interrupt_frame* pok_sched_arinc_get_thread_registers(
	pok_partition_t* part, int32_t index, void* private)
{
	const pok_thread_t* t = private;
	interrupt_frame* regs = NULL;

	// The idle thread has no registers; neither has a process which isn't
	// created or hasn't entered user space yet.
	if((t != NULL) && arinc_thread_is_created(part->part_arinc, index))
	{
		regs = t->entry_sp_user;
	}

	return regs;
}

/**
 * @funcname pok_sched_arinc_get_thread_fp_store
 *
 * @description
 * The GDB operation of ARINC 653 partitions: the FP store of a thread.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition.}
 * @row{index, int32_t, [in] The index.}
 * @row{private, void *, [in] The thread.}
 * @endtable
 *
 * @return The FP store, or NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fp_store, jet_fp_store_t *, The FP store}
 * @row{t, const pok_thread_t *, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_01}: If the
 *   thread of the GDB server is a created process,
 *   @p pok_sched_arinc_get_thread_fp_store() shall return the floating point
 *   state of the process.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_02}: If the
 *   thread of the GDB server is not a created process,
 *   @p pok_sched_arinc_get_thread_fp_store() shall return @p NULL.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_01}: If
 *   @p private is not NULL and @p arinc_thread_is_created() returns true for
 *   @p part_arinc of @p part and @p index,
 *   @p pok_sched_arinc_get_thread_fp_store() shall return @p fp_store of the
 *   thread at @p private.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_01}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_02}: If
 *   @p private is NULL, or @p arinc_thread_is_created() returns false for
 *   @p part_arinc of @p part and @p index,
 *   @p pok_sched_arinc_get_thread_fp_store() shall return NULL.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_02}
 *
 * @design
 * 1. Set @p t to @p private.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_02}
 * 2. Set @p fp_store to @p NULL.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_02}
 * 3. If @p t is not NULL and
 *    @p{arinc_thread_is_created(part->part_arinc, index)} is true:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_02}
 *    1. Set @p fp_store to @p{t->fp_store}.
 * 4. Return @p fp_store.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_01},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_SCHED_ARINC_GET_THREAD_FP_STORE_02}
 *
 * @calls
 * - arinc_thread_is_created()
 */
static jet_fp_store_t* pok_sched_arinc_get_thread_fp_store(
	pok_partition_t* part, int32_t index, void* private)
{
	const pok_thread_t* t = private;
	jet_fp_store_t* fp_store = NULL;

	if((t != NULL) && arinc_thread_is_created(part->part_arinc, index))
	{
		fp_store = t->fp_store;
	}

	return fp_store;
}
#endif /* POK_NEEDS_GDB */


/**
 * @funcname pok_partition_arinc_init
 *
 * @description
 * Initializes an ARINC 653 partition at boot: its common part, its kernel
 * stack, its threads, and its operations.
 *
 * @params
 * @table
 * @row{part, pok_partition_arinc_t *, [in,out] The partition.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{arinc_ops, static const pok_part_ops_t, The partition operations of
 *   ARINC 653 partitions}
 * @row{arinc_sched_ops, static const pok_part_sched_ops_t, The scheduler
 *   operations of ARINC 653 partitions}
 * @row{i, uint32_t, The index of a thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}:
 *   @p pok_partition_arinc_init() shall initialize an ARINC 653 partition at
 *   boot: its event ring, its kernel stack, the stacks and FP stores of its
 *   process slots, and its operations.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}:
 *   @p pok_partition_arinc_init() shall call @p pok_partition_init(), link the
 *   base part to the partition, allocate a kernel stack of
 *   @p{KERNEL_STACK_SIZE_DEFAULT} bytes with @p pok_stack_alloc(), call
 *   @p thread_init() for each thread slot, and set the operations to
 *   @p arinc_ops and @p arinc_sched_ops.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}
 *
 * @design
 * 1. Call @p pok_partition_init() with the address of @p{part->base_part}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}
 * 2. Set @p{part->base_part.part_arinc} to @p part.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}
 * 3. Call @p pok_stack_alloc() with the argument @p{KERNEL_STACK_SIZE_DEFAULT},
 *    and store the result in @p{part->base_part.initial_sp}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}
 * 4. Set @p i to @p{0U}; then while @p i is less than @p{part->nthreads},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}
 *    1. Call @p thread_init() with the address of @p{part->threads[i]}.
 * 5. Set @p{part->base_part.part_ops} to the address of @p arinc_ops.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}
 * 6. Set @p{part->base_part.part_sched_ops} to the address of
 *    @p arinc_sched_ops.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_01}
 *
 * @calls
 * - pok_partition_init()
 * - pok_stack_alloc()
 * - thread_init()
 */
void pok_partition_arinc_init(pok_partition_arinc_t* part)
{
	static const pok_part_sched_ops_t arinc_sched_ops = {
		.on_event = &pok_sched_arinc_on_event,
#ifdef POK_NEEDS_GDB
		.get_number_of_threads = &pok_sched_arinc_get_number_of_threads,
		.get_current_thread_index =
			&pok_sched_arinc_get_current_thread_index,
		.get_thread_at_index = &pok_sched_arinc_get_thread_at_index,
		.get_thread_info = &pok_sched_arinc_get_thread_info,
		.get_thread_registers = &pok_sched_arinc_get_thread_registers,
		.get_thread_fp_store = &pok_sched_arinc_get_thread_fp_store,
#endif /* POK_NEEDS_GDB */
	};

	static const pok_part_ops_t arinc_ops = {
		.start = &partition_arinc_start,
		.process_partition_error = &pok_partition_arinc_process_error,
	};

	pok_partition_init(&part->base_part);
	part->base_part.part_arinc = part;

	part->base_part.initial_sp =
		pok_stack_alloc(KERNEL_STACK_SIZE_DEFAULT);

	for(uint32_t i = 0U; i < part->nthreads; i++)
	{
		thread_init(&part->threads[i]);
	}

	part->base_part.part_ops = &arinc_ops;
	part->base_part.part_sched_ops = &arinc_sched_ops;
}

/**
 * @funcname partition_set_mode_normal
 *
 * @description
 * Puts the current partition into NORMAL mode: releases its lock and starts its
 * threads that aren't stopped: aperiodic ones after their delay, periodic ones
 * at the next periodic processing start plus their delay, with their deadlines.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{current_time, pok_time_t, The current time}
 * @row{i, uint32_t, The index of a thread}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{periodic_release_point, pok_time_t, The next periodic processing start,
 *   found once}
 * @row{t, pok_thread_t *, The thread}
 * @row{thread_start_time, pok_time_t, When the thread starts}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}:
 *   @p partition_set_mode_normal() shall put the current partition into
 *   @p{NORMAL} mode (@p{POK_PARTITION_MODE_NORMAL}), release its lock of
 *   preemption, and start each process that was started during the
 *   initialization: an aperiodic one after its delay, a periodic one at the
 *   next start of periodic processing plus its delay, each with its deadline
 *   set.
 *   @traced_from{SRQ_JET_PART_006}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01,
 *     LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_02,
 *     LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_03,
 *     LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_06,
 *     LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_07,
 *     LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_08}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_02}:
 *   @p partition_set_mode_normal() shall release the periodic processes at a
 *   start of periodic processing of the partition.
 *   @traced_from{SRQ_JET_SCHED_006}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_04,
 *     LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_05}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}:
 *   @p partition_set_mode_normal() shall set @p mode of the partition to
 *   @p{POK_PARTITION_MODE_NORMAL} and @p lock_level to 0, and call
 *   @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_02}: For each thread
 *   from @p{POK_PARTITION_ARINC_MAIN_THREAD_ID} plus 1 below @p nthreads_used
 *   whose @p state is @p{POK_STATE_STOPPED}, @p partition_set_mode_normal()
 *   shall change nothing.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_03}: For each such
 *   thread that is not stopped and for which @p pok_time_is_infinity() returns
 *   true for its @p period, @p partition_set_mode_normal() shall take as its
 *   start time the result of @p pok_time_add() for the result of
 *   @p jet_system_time() (taken once at entry) and its @p delayed_time.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_04}: For the first
 *   such thread that is not stopped and has a finite @p period,
 *   @p partition_set_mode_normal() shall take the result of
 *   @p get_next_periodic_processing_start() as the release point, and call it
 *   for no other thread.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_02}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_05}: For each such
 *   thread that is not stopped and has a finite @p period,
 *   @p partition_set_mode_normal() shall take as its start time the result of
 *   @p pok_time_add() for the release point and its @p delayed_time, and set
 *   its @p next_activation to it.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_02}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_06}: If the start
 *   time of such a thread is not greater than the time at entry,
 *   @p partition_set_mode_normal() shall call @p thread_wake_up() with the
 *   thread.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_07}: If the start
 *   time of such a thread is greater than the time at entry,
 *   @p partition_set_mode_normal() shall call @p thread_delay_event() with the
 *   thread, the start time and @p{thread_wake_up}.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_08}: If and only if
 *   @p pok_time_is_infinity() returns false for @p time_capacity of such a
 *   thread, @p partition_set_mode_normal() shall call @p thread_set_deadline()
 *   with the thread and the result of @p pok_time_add() for the start time and
 *   @p time_capacity.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 * 2. Set @p current_time to @p jet_system_time().
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_03},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_06},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_07}
 * 3. Set @p periodic_release_point to @p{POK_TIME_INFINITY}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_04}
 * 4. Set @p{part->mode} to @p{POK_PARTITION_MODE_NORMAL}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 * 5. Set @p{part->lock_level} to @p 0.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 * 6. Call @p pok_sched_local_invalidate().
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_01}
 * 7. Set @p i to @p{POK_PARTITION_ARINC_MAIN_THREAD_ID + 1U}; then while @p i
 *    is less than @p{part->nthreads_used}, repeat (after each pass: increment
 *    @p i): @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_02},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_03},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_04},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_05},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_06},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_07},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_08}
 *    1. Set @p t to the address of @p{part->threads[i]}.
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_03},
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_05}
 *    2. If @p{t->state} is equal to @p{POK_STATE_STOPPED}:
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_02}
 *       1. Go on with the next pass of the loop.
 *    3. If @p{pok_time_is_infinity(t->period)} is true:
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_03}
 *       1. Call @p pok_time_add() with the arguments @p current_time and
 *          @p{t->delayed_time}, and store the result in @p thread_start_time.
 *    4. Otherwise: @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_04},
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_05}
 *       1. If @p{pok_time_is_infinity(periodic_release_point)} is true:
 *          @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_04}
 *          1. Call @p get_next_periodic_processing_start(), and store the
 *             result in @p periodic_release_point.
 *       2. Call @p pok_time_add() with the arguments @p periodic_release_point
 *          and @p{t->delayed_time}, and store the result in
 *          @p thread_start_time.
 *          @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_05}
 *       3. Set @p{t->next_activation} to @p thread_start_time.
 *          @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_05}
 *    5. If @p thread_start_time is less than or equal to @p{current_time}:
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_06}
 *       1. Call @p thread_wake_up() with the argument @p t.
 *    6. Otherwise: @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_07}
 *       1. Call @p thread_delay_event() with the arguments @p t,
 *          @p thread_start_time and the address of @p{thread_wake_up}.
 *    7. If @p{pok_time_is_infinity(t->time_capacity)} is false:
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_NORMAL_08}
 *       1. Call @p thread_set_deadline() with the arguments @p t and
 *          @p{pok_time_add(thread_start_time, t->time_capacity)}.
 *
 * @calls
 * - ja_system_time()
 * - pok_sched_local_invalidate()
 * - pok_time_is_infinity()
 * - pok_time_add()
 * - get_next_periodic_processing_start()
 * - thread_wake_up()
 * - thread_delay_event()
 * - thread_set_deadline()
 */
static void partition_set_mode_normal(void)
{
	pok_partition_arinc_t* part = current_partition_arinc;

	// Cached value of current time.
	pok_time_t current_time = jet_system_time();
	/*
	 * Cached value of first release point.
	 *
	 * NOTE: Initially it is not cached. Such implementation allows to
	 * not calculate release point for partition which have no periodic
	 * processes.
	 */
	pok_time_t periodic_release_point = POK_TIME_INFINITY;

	part->mode = POK_PARTITION_MODE_NORMAL;
	part->lock_level = 0;
	pok_sched_local_invalidate();

	for(uint32_t i = POK_PARTITION_ARINC_MAIN_THREAD_ID + 1U;
	    i < part->nthreads_used; i++)
	{
		pok_thread_t* t = &part->threads[i];
		pok_time_t thread_start_time;

		if(t->state == POK_STATE_STOPPED) {
			continue;
		}

		/*
		 * The only thing thread can wait in `INIT_*` mode is
		 * NORMAL mode switch.
		 */

		if(pok_time_is_infinity(t->period))
		{
			// Aperiodic process.
			thread_start_time = pok_time_add(current_time,
			    t->delayed_time);
		}
		else
		{
			// Periodic process
			if(pok_time_is_infinity(periodic_release_point)) {
				periodic_release_point = get_next_periodic_processing_start();
			}
                
			thread_start_time = pok_time_add(periodic_release_point,
			    t->delayed_time);
    		t->next_activation = thread_start_time;
		}

		if(thread_start_time <= current_time) {
			thread_wake_up(t);
		} else {
			thread_delay_event(t, thread_start_time, &thread_wake_up);
		}

		if(!pok_time_is_infinity(t->time_capacity))
		{
			thread_set_deadline(t,
			    pok_time_add(thread_start_time, t->time_capacity));
		}
	}
}


/**
 * @funcname partition_set_mode_internal
 *
 * @description
 * Sets the operating mode of the current partition: INIT_COLD and INIT_WARM
 * restart it, IDLE stops it, NORMAL starts its threads.
 *
 * @params
 * @table
 * @row{mode, const pok_partition_mode_e, [in] The new mode.}
 * @endtable
 *
 * @return EOK; EPERM for INIT_WARM after INIT_COLD;
 *         EALREADY for NORMAL in NORMAL mode; EINVAL for
 *         a bad mode.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_01}: If @p mode is
 *   @p{POK_PARTITION_MODE_INIT_COLD}, or is @p{POK_PARTITION_MODE_INIT_WARM}
 *   while the current partition is not in @p{COLD_START} mode,
 *   @p partition_set_mode_internal() shall restart the partition in that mode,
 *   recorded as a restart by the partition.
 *   @traced_from{SRQ_JET_PART_005}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_02}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_02}: When the
 *   change of mode returns, @p partition_set_mode_internal() shall store the
 *   new mode in the area that the kernel shares with the partition and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_009}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_07}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_03}: If @p mode is
 *   @p{POK_PARTITION_MODE_IDLE}, @p partition_set_mode_internal() shall stop
 *   the processing of the current partition.
 *   @traced_from{SRQ_JET_PART_014}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_03}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_04}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL} and the current partition is not in
 *   @p{NORMAL} mode, @p partition_set_mode_internal() shall put it into
 *   @p{NORMAL} mode and start its processes.
 *   @traced_from{SRQ_JET_PART_015}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_05}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_05}: If @p mode is
 *   @p{POK_PARTITION_MODE_INIT_WARM} and the current partition is in
 *   @p{COLD_START} mode, @p partition_set_mode_internal() shall return
 *   @p{EPERM} without changing the mode.
 *   @traced_from{SRQ_JET_PART_016}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_06}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL} and the current partition is in @p{NORMAL}
 *   mode, @p partition_set_mode_internal() shall return
 *   @p{EALREADY} without changing the mode.
 *   @traced_from{SRQ_JET_PART_016}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_04}
 * - @hlrid{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_07}: If @p mode is
 *   none of @p{POK_PARTITION_MODE_INIT_COLD}, @p{POK_PARTITION_MODE_INIT_WARM},
 *   @p{POK_PARTITION_MODE_IDLE} and @p{POK_PARTITION_MODE_NORMAL},
 *   @p partition_set_mode_internal() shall return @p{EINVAL} without
 *   changing the mode.
 *   @traced_from{SRQ_JET_PART_016}
 *   @traces_to{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_06}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_01}: If @p mode is
 *   @p{POK_PARTITION_MODE_INIT_WARM} and @p mode of the partition is
 *   @p{POK_PARTITION_MODE_INIT_COLD}, @p partition_set_mode_internal() shall
 *   return @p{EPERM}.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_05}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_02}: If @p mode is
 *   @p{POK_PARTITION_MODE_INIT_COLD}, or is @p{POK_PARTITION_MODE_INIT_WARM}
 *   while @p mode of the partition is not @p{POK_PARTITION_MODE_INIT_COLD},
 *   @p partition_set_mode_internal() shall set @p start_condition of the base
 *   partition to @p{POK_START_CONDITION_PARTITION_RESTART} and call
 *   @p pok_partition_arinc_reset() with @p mode.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_01}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_03}: If @p mode is
 *   @p{POK_PARTITION_MODE_IDLE}, @p partition_set_mode_internal() shall call
 *   @p pok_partition_arinc_idle().
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_03}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_04}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL} and @p mode of the partition is
 *   @p{POK_PARTITION_MODE_NORMAL}, @p partition_set_mode_internal() shall
 *   return @p{EALREADY}.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_06}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_05}: If @p mode is
 *   @p{POK_PARTITION_MODE_NORMAL} and @p mode of the partition is not
 *   @p{POK_PARTITION_MODE_NORMAL}, @p partition_set_mode_internal() shall call
 *   @p partition_set_mode_normal().
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_04}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_06}: If @p mode is
 *   none of @p{POK_PARTITION_MODE_INIT_WARM}, @p{POK_PARTITION_MODE_INIT_COLD},
 *   @p{POK_PARTITION_MODE_IDLE} and @p{POK_PARTITION_MODE_NORMAL},
 *   @p partition_set_mode_internal() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_07}
 * - @llrid{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_07}: When
 *   @p pok_partition_arinc_reset(), @p pok_partition_arinc_idle() or
 *   @p partition_set_mode_normal() returns, @p partition_set_mode_internal()
 *   shall set @p partition_mode of the shared data to @p mode of the partition
 *   and return @p{EOK}.
 *   @traced_from{HLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_07}
 * 2. Depending on @p{mode}:
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_01},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_02},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_03},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_04},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_05},
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_06}
 *    1. Case @p{POK_PARTITION_MODE_INIT_WARM} or
 *       @p{POK_PARTITION_MODE_INIT_COLD}:
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_01},
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_02}
 *       1. If @p mode is equal to @p{POK_PARTITION_MODE_INIT_WARM} and
 *          @p{part->mode} is equal to @p{POK_PARTITION_MODE_INIT_COLD}:
 *          @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_01}
 *          1. Return @p{EPERM}.
 *       2. Set @p{part->base_part.start_condition} to
 *          @p{POK_START_CONDITION_PARTITION_RESTART}.
 *          @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_02}
 *       3. Call @p pok_partition_arinc_reset() with the argument @p mode.
 *          @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_02}
 *       4. Leave the switch.
 *    2. Case @p{POK_PARTITION_MODE_IDLE}:
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_03}
 *       1. Call @p pok_partition_arinc_idle().
 *       2. Leave the switch.
 *    3. Case @p{POK_PARTITION_MODE_NORMAL}:
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_04},
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_05}
 *       1. If @p{part->mode} is equal to @p{POK_PARTITION_MODE_NORMAL}:
 *          @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_04}
 *          1. Return @p{EALREADY}.
 *       2. Call @p partition_set_mode_normal().
 *          @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_05}
 *       3. Leave the switch.
 *    4. Otherwise (default):
 *       @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_06}
 *       1. Return @p{EINVAL}.
 * 3. Set @p{part->kshd->partition_mode} to @p{part->mode}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_07}
 * 4. Return @p{EOK}.
 *    @llrref{LLRQ_PARTITION_ARINC_PARTITION_SET_MODE_INTERNAL_07}
 *
 * @calls
 * - pok_partition_arinc_reset()
 * - pok_partition_arinc_idle()
 * - partition_set_mode_normal()
 */
static int32_t partition_set_mode_internal (const pok_partition_mode_e mode)
{
	pok_partition_arinc_t* part = current_partition_arinc;

	switch(mode)
	{
	case POK_PARTITION_MODE_INIT_WARM:
	case POK_PARTITION_MODE_INIT_COLD:
		// A warm start isn't allowed during a cold start.
		if((mode == POK_PARTITION_MODE_INIT_WARM)
			&& (part->mode == POK_PARTITION_MODE_INIT_COLD)) {
			return EPERM;
		}
		part->base_part.start_condition = POK_START_CONDITION_PARTITION_RESTART;
		pok_partition_arinc_reset(mode); // Never return.
	break;
	case POK_PARTITION_MODE_IDLE:
		pok_partition_arinc_idle(); // Never return.
	break;
	case POK_PARTITION_MODE_NORMAL:
		if(part->mode == POK_PARTITION_MODE_NORMAL) {
			return EALREADY;
		}
		partition_set_mode_normal();
	break;
	default:
		return EINVAL;
	}

	// Update kernel shared data
	part->kshd->partition_mode = part->mode;

	return EOK;
}

/**
 * @funcname pok_partition_set_mode_current
 *
 * @description
 * Sets the operating mode of the current partition (SET_PARTITION_MODE).
 *
 * @params
 * @table
 * @row{mode, const pok_partition_mode_e, [in] The new mode.}
 * @endtable
 *
 * @return As partition_set_mode_internal().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{res, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_PARTITION_SET_MODE_CURRENT_01}:
 *   @p pok_partition_set_mode_current() shall change the mode of the current
 *   partition to @p mode at its request and return the result of the change,
 *   without being preempted by another process of the partition.
 *   @traced_from{SRQ_JET_PART_005, SRQ_JET_PART_014, SRQ_JET_PART_015,
 *     SRQ_JET_PART_016}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_PARTITION_SET_MODE_CURRENT_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_PARTITION_SET_MODE_CURRENT_01}:
 *   @p pok_partition_set_mode_current() shall call
 *   @p pok_preemption_local_disable(), then @p partition_set_mode_internal()
 *   with @p mode, then @p pok_preemption_local_enable(), and return the result
 *   of @p partition_set_mode_internal().
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_PARTITION_SET_MODE_CURRENT_01}
 *
 * @design
 * 1. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_SET_MODE_CURRENT_01}
 * 2. Call @p partition_set_mode_internal() with the argument @p mode, and store
 *    the result in @p res.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_SET_MODE_CURRENT_01}
 * 3. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_SET_MODE_CURRENT_01}
 * 4. Return @p res.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_SET_MODE_CURRENT_01}
 *
 * @calls
 * - pok_preemption_local_disable()
 * - partition_set_mode_internal()
 * - pok_preemption_local_enable()
 */
int32_t pok_partition_set_mode_current (const pok_partition_mode_e mode)
{
	int32_t res;

	pok_preemption_local_disable();
	res = partition_set_mode_internal(mode);
	pok_preemption_local_enable();

	return res;
}

/**
 * @funcname pok_current_partition_get_status
 *
 * @description
 * Gives the status of the current partition (GET_PARTITION_STATUS): its ID,
 * period, duration, mode, lock level and start condition.
 *
 * @params
 * @table
 * @row{status, pok_partition_status_t * JET_USER, [out] Partition address of
 *   the status.}
 * @endtable
 *
 * @return EOK, or EFAULT for a bad address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_status, pok_partition_status_t *, Kernel address of the status}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_01}: If the
 *   partition may write the status at @p status,
 *   @p pok_current_partition_get_status() shall store there the identifier,
 *   period, duration, mode and lock level of the current partition and the
 *   reason of its last start, and return @p{EOK}.
 *   @traced_from{SRQ_JET_PART_008, SRQ_JET_CFG_005}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}: If the
 *   partition may not write the status at @p status,
 *   @p pok_current_partition_get_status() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_01}:
 *   @p pok_current_partition_get_status() shall convert @p status to a kernel
 *   address and return @p{EFAULT} if it is NULL.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}:
 *   @p pok_current_partition_get_status() shall store the ID, period, duration,
 *   mode, lock level and start condition of the current partition in the status
 *   and return @p{EOK}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_01}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_01}
 * 2. If @p k_status is NULL:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_01}
 *    1. Return @p{EFAULT}.
 * 3. Set @p{k_status->id} to @p{current_partition->partition_id}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}
 * 4. Set @p{k_status->period} to @p{current_partition->period}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}
 * 5. Set @p{k_status->duration} to @p{current_partition->duration}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}
 * 6. Set @p{k_status->mode} to @p{current_partition_arinc->mode}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}
 * 7. Set @p{k_status->lock_level} to @p{current_partition_arinc->lock_level}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}
 * 8. Set @p{k_status->start_condition} to
 *    @p{current_partition->start_condition}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}
 * 9. Return @p{EOK}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_GET_STATUS_02}
 *
 * @calls
 * - jet_user_to_kernel()
 */
int32_t pok_current_partition_get_status(
    pok_partition_status_t * JET_USER status)
{
    pok_partition_status_t* JET_KUSER k_status =
		jet_user_to_kernel_typed(status);
    if(k_status == NULL) {
    	return EFAULT;
    }

    k_status->id = current_partition->partition_id;
    k_status->period = current_partition->period;
    k_status->duration = current_partition->duration;
    k_status->mode = current_partition_arinc->mode;
    k_status->lock_level = current_partition_arinc->lock_level;
    k_status->start_condition = current_partition->start_condition;

    return EOK;
}

/**
 * @funcname jet_partition_may_create
 *
 * @description
 * Tells whether the current partition may create a process, a port or its error
 * handler now. An ARINC 653 partition creates all of them before it enters
 * NORMAL mode. The threads of a POSIX partition do it at any time.
 *
 * @return TRUE if it may.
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
 * - @hlrid{HLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_01}: If the current
 *   partition is not in @p{NORMAL} mode, @p jet_partition_may_create() shall
 *   return @p{TRUE}.
 *   @traced_from{SRQ_JET_THR_001, SRQ_JET_IPC_002, SRQ_JET_HM_006}
 *   @traces_to{LLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_02}: If the current
 *   partition is a POSIX partition in @p{NORMAL} mode,
 *   @p jet_partition_may_create() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_PART_020}
 *   @traces_to{LLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_03}: If the current
 *   partition is an ARINC 653 partition in @p{NORMAL} mode,
 *   @p jet_partition_may_create() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_THR_001, SRQ_JET_IPC_017, SRQ_JET_HM_006}
 *   @traces_to{LLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_01}: If @p mode of the
 *   partition (@p{current_partition_arinc}) is not
 *   @p{POK_PARTITION_MODE_NORMAL} or its @p is_posix is true,
 *   @p jet_partition_may_create() shall return true.
 *   @traced_from{HLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_01,
 *     HLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_02}
 * - @llrid{LLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_02}: If @p mode of the
 *   partition is @p{POK_PARTITION_MODE_NORMAL} and its @p is_posix is false,
 *   @p jet_partition_may_create() shall return false.
 *   @traced_from{HLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_03}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_01},
 *    @llrref{LLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_02}
 * 2. Return @p{(part->mode != POK_PARTITION_MODE_NORMAL) || part->is_posix}.
 *    @llrref{LLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_01},
 *    @llrref{LLRQ_PARTITION_ARINC_JET_PARTITION_MAY_CREATE_02}
 *
 * @calls
 * None.
 */
pok_bool_t jet_partition_may_create(void)
{
    const pok_partition_arinc_t* part = current_partition_arinc;

    return (part->mode != POK_PARTITION_MODE_NORMAL) || part->is_posix;
}

/**
 * @funcname is_lock_level_blocked
 *
 * @description
 * Tells whether the lock level can't change: outside NORMAL mode, or in the
 * error handler.
 *
 * @return TRUE if it can't change.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_01}: If the current
 *   partition is not in @p{NORMAL} mode or its current process is the error
 *   handler, @p is_lock_level_blocked() shall return true.
 *   @traced_from{SRQ_JET_PART_019}
 *   @traces_to{LLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_02}: If the current
 *   partition is in @p{NORMAL} mode and its current process is not the error
 *   handler, @p is_lock_level_blocked() shall return false.
 *   @traced_from{SRQ_JET_PART_019}
 *   @traces_to{LLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_01}: If @p mode of the
 *   partition is not @p{POK_PARTITION_MODE_NORMAL} or @p thread_current is
 *   @p thread_error, @p is_lock_level_blocked() shall return true.
 *   @traced_from{HLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_01}
 * - @llrid{LLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_02}: If @p mode of the
 *   partition is @p{POK_PARTITION_MODE_NORMAL} and @p thread_current is not
 *   @p thread_error, @p is_lock_level_blocked() shall return false.
 *   @traced_from{HLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_01},
 *    @llrref{LLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_02}
 * 2. Return
 *    @p{(part->mode != POK_PARTITION_MODE_NORMAL) || (part->thread_current ==}
 *    @p{part->thread_error)}.
 *    @llrref{LLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_01},
 *    @llrref{LLRQ_PARTITION_ARINC_IS_LOCK_LEVEL_BLOCKED_02}
 *
 * @calls
 * None.
 */
static pok_bool_t is_lock_level_blocked(void)
{
	pok_partition_arinc_t* part = current_partition_arinc;
	return (part->mode != POK_PARTITION_MODE_NORMAL) ||
      (part->thread_current == part->thread_error);
}

/**
 * @funcname pok_current_partition_inc_lock_level
 *
 * @description
 * Locks preemption in the current partition (LOCK_PREEMPTION): the lock level
 * goes up and the current thread holds the lock.
 *
 * @params
 * @table
 * @row{lock_level, int32_t * JET_USER, [out] Partition address of the new lock
 *   level.}
 * @endtable
 *
 * @return EOK; EPERM if the lock level can't
 *         change; EAGAIN at the maximum; EFAULT for a bad
 *         address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_lock_level, uint32_t *, Kernel address of the lock level}
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_01}: If
 *   the current partition is in @p{NORMAL} mode, its current process is not the
 *   error handler, the lock level is below 16 and the partition may write the
 *   result at @p lock_level, @p pok_current_partition_inc_lock_level() shall
 *   raise the lock level by one, the current process holding the lock, store
 *   the new level there and return @p{EOK}.
 *   @traced_from{SRQ_JET_PART_009, SRQ_JET_PART_017}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_02}: If
 *   the current partition is not in @p{NORMAL} mode or its current process is
 *   the error handler, @p pok_current_partition_inc_lock_level() shall return
 *   @p{EPERM} without changing the lock level.
 *   @traced_from{SRQ_JET_PART_019}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_03}: If
 *   the current partition is in @p{NORMAL} mode, its current process is not the
 *   error handler, the lock level is below 16 and the partition may not write
 *   the result at @p lock_level, @p pok_current_partition_inc_lock_level()
 *   shall return @p{EFAULT} without changing the lock level.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_03}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}: If
 *   the current partition is in @p{NORMAL} mode, its current process is not the
 *   error handler and the lock level is 16,
 *   @p pok_current_partition_inc_lock_level() shall return @p{EAGAIN}
 *   without changing the lock level.
 *   @traced_from{SRQ_JET_PART_009}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_01}: If
 *   @p is_lock_level_blocked() returns true,
 *   @p pok_current_partition_inc_lock_level() shall return
 *   @p{EPERM}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_02}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_02}: If
 *   @p is_lock_level_blocked() returns false and @p lock_level of the partition
 *   is @p{MAX_LOCK_LEVEL}, @p pok_current_partition_inc_lock_level() shall
 *   return @p{EAGAIN}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_03}: If
 *   these checks pass and @p jet_user_to_kernel_typed() returns NULL for
 *   @p lock_level, @p pok_current_partition_inc_lock_level() shall return
 *   @p{EFAULT} without changing the level.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_03}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}: If
 *   these checks pass and the conversion gives an address,
 *   @p pok_current_partition_inc_lock_level() shall call
 *   @p pok_preemption_local_disable(), increment @p lock_level of the
 *   partition, set @p thread_locked to @p thread_current, call
 *   @p pok_preemption_local_enable(), store the new level at that address and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_01}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}
 * 2. If @p is_lock_level_blocked() is true:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_01}
 *    1. Return @p{EPERM}.
 * 3. If @p{part->lock_level} is equal to @p{MAX_LOCK_LEVEL}:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_02}
 *    1. Return @p{EAGAIN}.
 * 4. Set @p k_lock_level to @p{jet_user_to_kernel_typed(lock_level)}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_03}
 * 5. If @p k_lock_level is NULL:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_03}
 *    1. Return @p{EFAULT}.
 * 6. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}
 * 7. Increment @p{part->lock_level}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}
 * 8. Set @p{part->thread_locked} to @p{part->thread_current}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}
 * 9. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}
 * 10. Set @p{*k_lock_level} to @p{current_partition_arinc->lock_level}.
 *     @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}
 * 11. Return @p{EOK}.
 *     @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_INC_LOCK_LEVEL_04}
 *
 * @calls
 * - is_lock_level_blocked()
 * - jet_user_to_kernel()
 * - pok_preemption_local_disable()
 * - pok_preemption_local_enable()
 */
int32_t pok_current_partition_inc_lock_level(int32_t * JET_USER lock_level)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    if(is_lock_level_blocked()) {
		return EPERM;
    }
    if(part->lock_level == MAX_LOCK_LEVEL) {
		return EAGAIN;
    }

	uint32_t* JET_KUSER k_lock_level = jet_user_to_kernel_typed(lock_level);
	if(k_lock_level == NULL) {
		return EFAULT;
	}

    pok_preemption_local_disable();
	part->lock_level++;
	part->thread_locked = part->thread_current;
	// Note: this doesn't invalidate any scheduling event.
	pok_preemption_local_enable();

	*k_lock_level = current_partition_arinc->lock_level;

	return EOK;
}

/**
 * @funcname pok_current_partition_dec_lock_level
 *
 * @description
 * Unlocks preemption in the current partition (UNLOCK_PREEMPTION): the lock
 * level goes down; at 0 the scheduler chooses again if the current thread isn't
 * the first eligible one.
 *
 * @params
 * @table
 * @row{lock_level, int32_t * JET_USER, [out] Partition address of the new lock
 *   level.}
 * @endtable
 *
 * @return EOK; EPERM if the lock level can't
 *         change; EPERM at 0; EFAULT for a bad address.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_lock_level, uint32_t *, Kernel address of the lock level}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_01}: If
 *   the current partition is in @p{NORMAL} mode, its current process is not the
 *   error handler, the lock level is above 0 and the partition may write the
 *   result at @p lock_level, @p pok_current_partition_dec_lock_level() shall
 *   lower the lock level by one, store the new level there and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_PART_009}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_04}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_02}:
 *   @p pok_current_partition_dec_lock_level() shall make the partition choose
 *   the process to run again when the lock level becomes 0.
 *   @traced_from{SRQ_JET_PART_018}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_05,
 *     LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_06}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_03}: If
 *   the current partition is not in @p{NORMAL} mode or its current process is
 *   the error handler, @p pok_current_partition_dec_lock_level() shall return
 *   @p{EPERM} without changing the lock level.
 *   @traced_from{SRQ_JET_PART_019}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_01}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_04}: If
 *   the current partition is in @p{NORMAL} mode, its current process is not the
 *   error handler, the lock level is above 0 and the partition may not write
 *   the result at @p lock_level, @p pok_current_partition_dec_lock_level()
 *   shall return @p{EFAULT} without changing the lock level.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_03}
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_05}: If
 *   the current partition is in @p{NORMAL} mode, its current process is not the
 *   error handler and the lock level is 0,
 *   @p pok_current_partition_dec_lock_level() shall return @p{EPERM}
 *   without changing the lock level.
 *   @traced_from{SRQ_JET_PART_009}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_01}: If
 *   @p is_lock_level_blocked() returns true,
 *   @p pok_current_partition_dec_lock_level() shall return
 *   @p{EPERM}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_03}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_02}: If
 *   @p is_lock_level_blocked() returns false and @p lock_level of the partition
 *   is 0, @p pok_current_partition_dec_lock_level() shall return
 *   @p{EPERM}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_05}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_03}: If
 *   these checks pass and @p jet_user_to_kernel_typed() returns NULL for
 *   @p lock_level, @p pok_current_partition_dec_lock_level() shall return
 *   @p{EFAULT} without changing the level.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_04}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_04}: If
 *   these checks pass and the conversion gives an address,
 *   @p pok_current_partition_dec_lock_level() shall call
 *   @p pok_preemption_local_disable(), decrement @p lock_level of the
 *   partition, call @p pok_preemption_local_enable(), store the new level at
 *   that address and return @p{EOK}.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_01}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_05}: If
 *   the decremented level is 0 and @p{prev} of @p eligible_elem of the current
 *   thread is not the head of @p eligible_threads (the thread is not the first
 *   eligible one), @p pok_current_partition_dec_lock_level() shall call
 *   @p pok_sched_local_invalidate() before it enables local preemption.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_02}
 * - @llrid{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_06}: If
 *   the decremented level is not 0, or the current thread is the first eligible
 *   one, @p pok_current_partition_dec_lock_level() shall not call
 *   @p pok_sched_local_invalidate().
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_02}
 *
 * @design
 * 1. If @p is_lock_level_blocked() is true:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_01}
 *    1. Return @p{EPERM}.
 * 2. If @p{current_partition_arinc->lock_level} is equal to @p{0U}:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_02}
 *    1. Return @p{EPERM}.
 * 3. Set @p k_lock_level to @p{jet_user_to_kernel_typed(lock_level)}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_03}
 * 4. If @p k_lock_level is NULL:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_03}
 *    1. Return @p{EFAULT}.
 * 5. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_04}
 * 6. If @p{--current_partition_arinc->lock_level} is equal to @p{0U}:
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_04},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_05},
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_06}
 *    1. If @p{current_thread->eligible_elem.prev} is not equal to the address
 *       of @p{current_partition_arinc->eligible_threads}:
 *       @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_05},
 *       @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_06}
 *       1. Call @p pok_sched_local_invalidate().
 *       @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_05}
 * 7. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_04}
 * 8. Set @p{*k_lock_level} to @p{current_partition_arinc->lock_level}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_04}
 * 9. Return @p{EOK}.
 *    @llrref{LLRQ_PARTITION_ARINC_POK_CURRENT_PARTITION_DEC_LOCK_LEVEL_04}
 *
 * @calls
 * - is_lock_level_blocked()
 * - jet_user_to_kernel()
 * - pok_preemption_local_disable()
 * - pok_sched_local_invalidate()
 * - pok_preemption_local_enable()
 */
int32_t pok_current_partition_dec_lock_level(int32_t * JET_USER lock_level)
{
    if(is_lock_level_blocked()) {
		return EPERM;
    }
    if(current_partition_arinc->lock_level == 0U) {
		return EPERM;
    }

	uint32_t* JET_KUSER k_lock_level = jet_user_to_kernel_typed(lock_level);
	if(k_lock_level == NULL) {
		return EFAULT;
	}

    pok_preemption_local_disable();
    if(--current_partition_arinc->lock_level == 0U)
    {
		if(current_thread->eligible_elem.prev != &current_partition_arinc->eligible_threads)
		{
			// We are not the first thread in eligible queue
			pok_sched_local_invalidate();
		}
	}
	pok_preemption_local_enable();

	*k_lock_level = current_partition_arinc->lock_level;

	return EOK;
}


/**
 * @funcname pok_partition_arinc_init_all
 *
 * @description
 * Initializes every ARINC 653 partition at boot.
 *
 * @globals
 * @table
 * @row{pok_partitions_arinc, pok_partition_arinc_t[], The ARINC 653 partitions
 *   (generated)}
 * @row{pok_partitions_arinc_n, const uint8_t, The number of ARINC 653
 *   partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_ALL_01}:
 *   @p pok_partition_arinc_init_all() shall initialize every ARINC 653
 *   partition of the configuration at boot.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_CFG_001, SRQ_JET_CFG_007}
 *   @traces_to{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_ALL_01}:
 *   @p pok_partition_arinc_init_all() shall call @p pok_partition_arinc_init()
 *   for each of the @p pok_partitions_arinc_n partitions in order.
 *   @traced_from{HLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_ALL_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than
 *    @p pok_partitions_arinc_n, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_PARTITION_ARINC_POK_PARTITION_ARINC_INIT_ALL_01}
 *    1. Call @p pok_partition_arinc_init() with the address of
 *       @p{pok_partitions_arinc[i]}.
 *
 * @calls
 * - pok_partition_arinc_init()
 */
void pok_partition_arinc_init_all(void)
{
	for(uint32_t i = 0U; i < pok_partitions_arinc_n; i++)
	{
		pok_partition_arinc_init(&pok_partitions_arinc[i]);

#ifdef POK_NEEDS_INSTRUMENTATION
		pok_instrumentation_partition_archi (i);
#endif
	}
}
