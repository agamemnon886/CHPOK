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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; operands of the same essential type.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized; deviations are documented where a
 * guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: partition_gdb is declared only
 * in <core/sched.h> (MISRA C:2025 Rule 8.5); the GDB callbacks, built on
 * x86_64 now, make operator precedence explicit (Rule 12.1).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: jet_partition_event_t, jet_partition_event_type_t,
 * pok_part_sched_ops_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * jet_partition_event_type_e (was jet_partition_event_type_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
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
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; if and else
 * instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: pok_partition_set_timer() sets the
 * timer of the board, too.
 */

/**
 * @file
 * Common partition functions: the events queue of a partition, iteration
 * over all partitions, and the scheduler operations of kernel-only
 * partitions (one kernel thread).
 */

#include <config.h>
#include <core/partition_arinc.h>
#include <alloc.h>

#include <core/sched.h>    // partition_monitor, partition_gdb

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the allocator returns its
 * memory as a pointer to void, which is converted to the type of the object
 * allocated.
 * MISRA C:2025 Rule 18.4 deviation (this file): partition events are stored
 * in a ring, addressed by the start of the ring plus an index.
 */

/**
 * @funcname pok_partition_init
 *
 * @description
 * Initializes the common part of a partition: allocates its ring of events, if
 * it can receive events.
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
 * - @hlrid{HLRQ_PARTITION_POK_PARTITION_INIT_01}: @p pok_partition_init() shall
 *   give a partition that can receive events the ring of its events, at
 *   initialization.
 *   @traced_from{SRQ_JET_SCHED_005, SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_PARTITION_POK_PARTITION_INIT_01,
 *     LLRQ_PARTITION_POK_PARTITION_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_INIT_01}: If @p partition_event_max of
 *   @p part is not 0, @p pok_partition_init() shall set its @p partition_events
 *   to the result of @p ja_mem_alloc_aligned() for the size of an event times
 *   @p partition_event_max plus 1, and the alignment of an event.
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_INIT_01}
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_INIT_02}: If @p partition_event_max of
 *   @p part is 0, @p pok_partition_init() shall set its @p partition_events to
 *   NULL without calling @p ja_mem_alloc_aligned().
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_INIT_01}
 *
 * @design
 * 1. If @p{part->partition_event_max} is not equal to @p{0U}:
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_INIT_01}
 *    1. Call @p ja_mem_alloc_aligned() with the arguments
 *       @p{sizeof(*part->partition_events) * (part->partition_event_max + 1U)}
 *       and @p{__alignof__(*part->partition_events)}, and store the result in
 *       @p{part->partition_events}.
 * 2. Otherwise: @llrref{LLRQ_PARTITION_POK_PARTITION_INIT_02}
 *    1. Set @p{part->partition_events} to @p NULL.
 *
 * @calls
 * - ja_mem_alloc_aligned()
 */
void pok_partition_init(pok_partition_t* part)
{
   if(part->partition_event_max != 0U)
   {
      /*
       * DEV: Allocate one element more than required.
       * 
       * This simplifies implementation of ring buffer, when
       * extracting messages may be concurrent with adding them.
       */ 
      part->partition_events = ja_mem_alloc_aligned(
         sizeof(*part->partition_events) * (part->partition_event_max + 1U),
         __alignof__(*part->partition_events));
   }
   else
   {
      part->partition_events = NULL;
   }
}

/**
 * @funcname for_each_partition
 *
 * @description
 * Calls a function for every partition: the monitor and GDB partitions (if
 * configured) and the ARINC 653 partitions.
 *
 * @params
 * @table
 * @row{f, void (*)(pok_partition_t* part), [in] The function.}
 * @endtable
 *
 * @globals
 * @table
 * @row{partition_gdb, pok_partition_t, The GDB server partition}
 * @row{partition_monitor, pok_partition_t, The monitor partition}
 * @row{pok_partitions_arinc, pok_partition_arinc_t[], The ARINC 653 partitions
 *   (generated)}
 * @row{pok_partitions_arinc_n, const uint8_t, Their number}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of an ARINC 653 partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_FOR_EACH_PARTITION_01}: @p for_each_partition() shall
 *   call a function for every partition of the module: the monitor and the GDB
 *   partitions, if they are configured, then the ARINC 653 partitions in the
 *   order of the configuration.
 *   @traced_from{SRQ_JET_HM_003, SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_FOR_EACH_PARTITION_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_FOR_EACH_PARTITION_01}: @p for_each_partition() shall
 *   call @p f for @p partition_monitor and @p partition_gdb if they are built,
 *   then for the base part of each of the @p pok_partitions_arinc_n partitions.
 *   @traced_from{HLRQ_PARTITION_FOR_EACH_PARTITION_01}
 *
 * @design
 * 1. Call the function @p f with the address of @p partition_monitor.
 *    @llrref{LLRQ_PARTITION_FOR_EACH_PARTITION_01}
 * 2. Call the function @p f with the address of @p partition_gdb.
 *    @llrref{LLRQ_PARTITION_FOR_EACH_PARTITION_01}
 * 3. Set @p i to @p{0U}; then while @p i is less than
 *    @p pok_partitions_arinc_n, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_PARTITION_FOR_EACH_PARTITION_01}
 *    1. Call the function @p f with the address of
 *       @p{pok_partitions_arinc[i].base_part}.
 *
 * @calls
 * - @p f() (indirect)
 */
void for_each_partition(void (*f)(pok_partition_t* part))
{
#ifdef POK_NEEDS_MONITOR
   f(&partition_monitor);
#endif /* POK_NEEDS_MONITOR */

#ifdef POK_NEEDS_GDB
   f(&partition_gdb);
#endif /* POK_NEEDS_GDB */


   for(uint32_t i = 0U; i < pok_partitions_arinc_n; i++)
   {
      f(&pok_partitions_arinc[i].base_part);
   }
}

/**
 * @funcname pok_partition_add_event
 *
 * @description
 * Adds an event to a partition's ring and marks the partition as having events
 * if the ring was empty. Called with global preemption disabled.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in,out] The partition.}
 * @row{event_type, jet_partition_event_type_e, [in] The type of the event.}
 * @row{handler_id, uint16_t, [in] The object the event is for (e.g. a port).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{partition_event, jet_partition_event_t *, The ring element written}
 * @row{set_event, pok_bool_t, Whether the ring was empty}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01}:
 *   @p pok_partition_add_event() shall add an event to the ring of a partition,
 *   to be handled by the partition, and mark the partition as having events if
 *   it had none.
 *   @traced_from{SRQ_JET_SCHED_005, SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01,
 *     LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_02,
 *     LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_03}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01}:
 *   @p pok_partition_add_event() shall set @p handler_id and @p event_type of
 *   the element @p partition_event_end of @p partition_events of @p part to the
 *   arguments of the same names, and increment @p partition_event_end.
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01}
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_02}: If and only if
 *   @p partition_event_end is then greater than @p partition_event_max,
 *   @p pok_partition_add_event() shall set it to 0.
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01}
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_03}: If and only if
 *   @p partition_event_end was equal to @p partition_event_begin at entry,
 *   @p pok_partition_add_event() shall set @p is_event of @p part to @p{TRUE}.
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01}
 *
 * @design
 * 1. Set @p set_event to
 *    @p{(part->partition_event_end == part->partition_event_begin)}.
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_03}
 * 2. Set @p partition_event to
 *    @p{part->partition_events + part->partition_event_end}.
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01}
 * 3. Set @p{partition_event->handler_id} to @p handler_id.
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01}
 * 4. Set @p{partition_event->event_type} to @p event_type.
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01}
 * 5. Increment @p{part->partition_event_end}.
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_01}
 * 6. If @p{part->partition_event_end} is greater than
 *    @p{part->partition_event_max}:
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_02}
 *    1. Set @p{part->partition_event_end} to @p 0.
 * 7. If @p set_event is true:
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_ADD_EVENT_03}
 *    1. Set @p{part->is_event} to @p{TRUE}.
 *
 * @calls
 * None.
 */
void pok_partition_add_event(pok_partition_t* part,
    jet_partition_event_type_e event_type,
    uint16_t handler_id)
{
   // Whether it is needed to set is_event flag for partition.
   pok_bool_t set_event =
      (part->partition_event_end == part->partition_event_begin);
   /* 
    * TODO: This is a result of configuration error, when partition
    * doesn't expect events at all.
    */
   assert(part->partition_event_max != 0U);

   jet_partition_event_t* partition_event = part->partition_events
      + part->partition_event_end;

   partition_event->handler_id = handler_id;
   partition_event->event_type = event_type;

   part->partition_event_end++;
   if(part->partition_event_end > part->partition_event_max) {
      part->partition_event_end = 0;
   }

   /*
    * TODO: This is a result of configuration error, when partition
    * doesn't expect so much events pending.
    */
   assert(part->partition_event_end != part->partition_event_begin);

   if(set_event) {
      part->is_event = TRUE;
   }
}


/**
 * @funcname pok_partition_get_event
 *
 * @description
 * Takes the next event from the current partition's ring. Called with local
 * preemption disabled.
 *
 * @params
 * @table
 * @row{event, jet_partition_event_t *, [out] Where the event is stored.}
 * @endtable
 *
 * @return TRUE if an event was taken, FALSE if the ring is empty.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_t *, The current partition}
 * @row{partition_event_begin, uint16_t, The ring's start}
 * @row{partition_event_end, uint16_t, The ring's end (read once)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_POK_PARTITION_GET_EVENT_01}: If the ring of events of
 *   the current partition is not empty, @p pok_partition_get_event() shall take
 *   its next event, in the order in which the events were added, and return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_SCHED_005}
 *   @traces_to{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_02,
 *     LLRQ_PARTITION_POK_PARTITION_GET_EVENT_03,
 *     LLRQ_PARTITION_POK_PARTITION_GET_EVENT_04}
 * - @hlrid{HLRQ_PARTITION_POK_PARTITION_GET_EVENT_02}: If the ring of events of
 *   the current partition is empty, @p pok_partition_get_event() shall return
 *   @p{FALSE} without giving an event.
 *   @traced_from{SRQ_JET_SCHED_005}
 *   @traces_to{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_01}: If
 *   @p partition_event_end of @p current_partition, read once (@p
 *   ACCESS_ONCE()), is equal to its @p partition_event_begin,
 *   @p pok_partition_get_event() shall return @p{FALSE} and leave @p event and
 *   the ring as they are.
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_GET_EVENT_02}
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_02}: If they differ,
 *   @p pok_partition_get_event() shall store the element
 *   @p partition_event_begin of @p partition_events, read once, at @p event and
 *   return @p{TRUE}.
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_GET_EVENT_01}
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_03}: If they differ and
 *   @p partition_event_begin is @p partition_event_max,
 *   @p pok_partition_get_event() shall set @p partition_event_begin to 0,
 *   written once.
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_GET_EVENT_01}
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_04}: If they differ and
 *   @p partition_event_begin is not @p partition_event_max,
 *   @p pok_partition_get_event() shall set @p partition_event_begin to its
 *   value plus 1, written once.
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_GET_EVENT_01}
 *
 * @design
 * 1. Set @p part to @p current_partition.
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_02},
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_03},
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_04}
 * 2. Set @p partition_event_begin to @p{part->partition_event_begin}.
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_01},
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_02},
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_03},
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_04}
 * 3. Set @p partition_event_end to @p{ACCESS_ONCE(part->partition_event_end)}.
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_01},
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_02},
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_03},
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_04}
 * 4. If @p partition_event_end is equal to @p{partition_event_begin}:
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_01}
 *    1. Return @p{FALSE}.
 * 5. Set @p{*event} to
 *    @p{ACCESS_ONCE(part->partition_events[partition_event_begin])}.
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_02}
 * 6. If @p partition_event_begin is equal to @p{part->partition_event_max}:
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_03}
 *    1. Set @p{ACCESS_ONCE(part->partition_event_begin)} to @p{0U}.
 * 7. Otherwise: @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_04}
 *    1. Set @p{ACCESS_ONCE(part->partition_event_begin)} to
 *       @p{partition_event_begin + 1U}.
 * 8. Return @p{TRUE}. @llrref{LLRQ_PARTITION_POK_PARTITION_GET_EVENT_02}
 *
 * @calls
 * None.
 */
pok_bool_t pok_partition_get_event(jet_partition_event_t* event)
{
   pok_partition_t* part = current_partition;

   uint16_t partition_event_begin = part->partition_event_begin;
   uint16_t partition_event_end = ACCESS_ONCE(part->partition_event_end);

   if(partition_event_end == partition_event_begin) {
      return FALSE;
   }

   *event = ACCESS_ONCE(part->partition_events[partition_event_begin]);

   if (partition_event_begin == part->partition_event_max) {
      ACCESS_ONCE(part->partition_event_begin) = 0U;
   } else {
      ACCESS_ONCE(part->partition_event_begin) = partition_event_begin + 1U;
   }

   return TRUE;
}

/**
 * @funcname pok_partition_set_timer
 *
 * @description
 * Sets the time at which the current partition wants its timer event, and sets
 * the timer of the board accordingly. If the time has passed already, there may
 * be no interrupt for it: the caller looks at the time afterwards. The
 * interrupts are enabled when it is called.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in,out] The current partition.}
 * @row{timer_new, pok_time_t, [in] The time, or 0 for none.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_POK_PARTITION_SET_TIMER_01}:
 *   @p pok_partition_set_timer() shall set the time at which a partition wants
 *   its timer event.
 *   @traced_from{SRQ_JET_SCHED_005, SRQ_JET_TIME_008}
 *   @traces_to{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_01,
 *     LLRQ_PARTITION_POK_PARTITION_SET_TIMER_02}
 * - @hlrid{HLRQ_PARTITION_POK_PARTITION_SET_TIMER_02}: If the time differs from
 *   the one set before, @p pok_partition_set_timer() shall let the timer of the
 *   board interrupt no later than at this time, if it is still to come.
 *   @traced_from{SRQ_JET_TIME_004}
 *   @traces_to{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_01}: If the @p timer of the
 *   partition is not @p timer_new, @p pok_partition_set_timer() shall call, in
 *   this order, @p pok_preemption_disable(), store @p timer_new in @p timer,
 *   and call @p pok_sched_update_timer() and @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_SET_TIMER_01,
 *     HLRQ_PARTITION_POK_PARTITION_SET_TIMER_02}
 * - @llrid{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_02}: If the @p timer of the
 *   partition is @p timer_new already, @p pok_partition_set_timer() shall
 *   return without calling @p pok_sched_update_timer().
 *   @traced_from{HLRQ_PARTITION_POK_PARTITION_SET_TIMER_01}
 *
 * @design
 * 1. If @p{part->timer} is not equal to @p{timer_new}:
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_01},
 *    @llrref{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_02}
 *    1. Call @p pok_preemption_disable().
 *       @llrref{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_01}
 *    2. Set @p{part->timer} to @p timer_new.
 *       @llrref{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_01}
 *    3. Call @p pok_sched_update_timer().
 *       @llrref{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_01}
 *    4. Call @p{__pok_preemption_enable()}.
 *       @llrref{LLRQ_PARTITION_POK_PARTITION_SET_TIMER_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - pok_sched_update_timer()
 * - `__pok_preemption_enable()`
 */
void pok_partition_set_timer(pok_partition_t* part,
    pok_time_t timer_new)
{
     if(part->timer != timer_new)
     {
         pok_preemption_disable();
         part->timer = timer_new;
         pok_sched_update_timer();
         __pok_preemption_enable();
     }
}


/**
 * @funcname kernel_thread_on_event
 *
 * @description
 * The on_event operation of kernel-only partitions: never called.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_KERNEL_THREAD_ON_EVENT_01}:
 *   @p kernel_thread_on_event() shall never be called: kernel-only partitions
 *   get no events.
 *   @traced_from{SRQ_JET_PART_010}
 *   @traces_to{LLRQ_PARTITION_KERNEL_THREAD_ON_EVENT_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_KERNEL_THREAD_ON_EVENT_01}:
 *   @p kernel_thread_on_event() shall call @p pok_assertion_fail() with
 *   @p{"unreachable"}, the file and the line (@p unreachable()).
 *   @traced_from{HLRQ_PARTITION_KERNEL_THREAD_ON_EVENT_01}
 *
 * @design
 * 1. Use the macro @p unreachable().
 *    @llrref{LLRQ_PARTITION_KERNEL_THREAD_ON_EVENT_01}
 *
 * @calls
 * - pok_assertion_fail()
 */
static void kernel_thread_on_event(void)
{
    //Shouldn't be call
    unreachable();
}

#ifdef POK_NEEDS_GDB

/**
 * @funcname kernel_thread_get_number_of_threads
 *
 * @description
 * The GDB operation of kernel-only partitions: the number of threads.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition (not used).}
 * @endtable
 *
 * @return 1: the kernel thread.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_KERNEL_THREAD_GET_NUMBER_OF_THREADS_01}:
 *   @p kernel_thread_get_number_of_threads() shall return 1, the number of
 *   threads of a kernel-only partition for the GDB server.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_KERNEL_THREAD_GET_NUMBER_OF_THREADS_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_KERNEL_THREAD_GET_NUMBER_OF_THREADS_01}:
 *   @p kernel_thread_get_number_of_threads() shall return 1.
 *   @traced_from{HLRQ_PARTITION_KERNEL_THREAD_GET_NUMBER_OF_THREADS_01}
 *
 * @design
 * 1. Return @p 1.
 *    @llrref{LLRQ_PARTITION_KERNEL_THREAD_GET_NUMBER_OF_THREADS_01}
 *
 * @calls
 * None.
 */
static int32_t kernel_thread_get_number_of_threads(pok_partition_t* part)
{
   (void)part;
   return 1;
}

/**
 * @funcname kernel_thread_get_current_thread_index
 *
 * @description
 * The GDB operation of kernel-only partitions: the index of the current thread.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition (not used).}
 * @endtable
 *
 * @return 0: the kernel thread.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_KERNEL_THREAD_GET_CURRENT_THREAD_INDEX_01}:
 *   @p kernel_thread_get_current_thread_index() shall tell the GDB server that
 *   the current thread of a kernel-only partition is its thread 0.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_KERNEL_THREAD_GET_CURRENT_THREAD_INDEX_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_KERNEL_THREAD_GET_CURRENT_THREAD_INDEX_01}:
 *   @p kernel_thread_get_current_thread_index() shall return 0.
 *   @traced_from{HLRQ_PARTITION_KERNEL_THREAD_GET_CURRENT_THREAD_INDEX_01}
 *
 * @design
 * 1. Return @p 0.
 *    @llrref{LLRQ_PARTITION_KERNEL_THREAD_GET_CURRENT_THREAD_INDEX_01}
 *
 * @calls
 * None.
 */
static int32_t kernel_thread_get_current_thread_index(pok_partition_t* part)
{
   (void)part;
   return 0;
}

/**
 * @funcname kernel_thread_get_thread_at_index
 *
 * @description
 * The GDB operation of kernel-only partitions: whether there is a thread at an
 * index.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition (not used).}
 * @row{index, int32_t, [in] The index.}
 * @row{private, void **, [in] The thread's private data (not used).}
 * @endtable
 *
 * @return 0 for index 0, 1 (no thread) otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_01}: If @p index is
 *   0, @p kernel_thread_get_thread_at_index() shall return 0: a kernel-only
 *   partition has a thread there.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_01}
 * - @hlrid{HLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_02}: If @p index is
 *   not 0, @p kernel_thread_get_thread_at_index() shall return 1: a kernel-only
 *   partition has no thread there.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_02}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_01}: If @p index is
 *   0, @p kernel_thread_get_thread_at_index() shall return 0.
 *   @traced_from{HLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_01}
 * - @llrid{LLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_02}: If @p index is
 *   not 0, @p kernel_thread_get_thread_at_index() shall return 1.
 *   @traced_from{HLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_02}
 *
 * @design
 * 1. If @p index is equal to @p 0:
 *    @llrref{LLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_01}
 *    1. Return @p 0.
 * 2. Otherwise: @llrref{LLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_AT_INDEX_02}
 *    1. Return @p 1.
 *
 * @calls
 * None.
 */
static int32_t kernel_thread_get_thread_at_index(pok_partition_t* part,
     int32_t index, void** private)
{
   (void)part;
   (void)private;
   if (index == 0) {
      return 0;
   } else {
      return 1;
   }
}

/**
 * @funcname kernel_thread_get_thread_info
 *
 * @description
 * The GDB operation of kernel-only partitions: the description of the thread.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] The partition (not used).}
 * @row{index, int32_t, [in] The index (not used).}
 * @row{private, void *, [in] The thread's private data (not used).}
 * @row{print_cb, print_cb_t, [in] The function that prints the description.}
 * @row{cb_data, void *, [in] The data passed to print_cb.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{kernel_thread_name, static const char *, The description:
 *   "kernel_thread"}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_INFO_01}:
 *   @p kernel_thread_get_thread_info() shall give the GDB server the
 *   description of the thread of a kernel-only partition.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_INFO_01}
 *
 * @llr
 * - @llrid{LLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_INFO_01}:
 *   @p kernel_thread_get_thread_info() shall call @p print_cb once with
 *   @p{"kernel_thread"}, the result of @p strlen() for it and @p cb_data.
 *   @traced_from{HLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_INFO_01}
 *
 * @design
 * 1. Call the function @p print_cb with the arguments @p kernel_thread_name,
 *    @p{strlen(kernel_thread_name)} and @p cb_data.
 *    @llrref{LLRQ_PARTITION_KERNEL_THREAD_GET_THREAD_INFO_01}
 *
 * @calls
 * - @p print_cb() (indirect)
 * - strlen()
 */
static void kernel_thread_get_thread_info(pok_partition_t* part,
   int32_t index, void* private,
   print_cb_t print_cb, void* cb_data)
{
   (void)part;
   (void)private;
   (void)index;

   static const char* kernel_thread_name = "kernel_thread";

   print_cb(kernel_thread_name, strlen(kernel_thread_name), cb_data);
}

#endif /* POK_NEEDS_GDB */

const pok_part_sched_ops_t partition_sched_ops_kernel =
{
   .on_event = &kernel_thread_on_event,
#ifdef POK_NEEDS_GDB
   .get_number_of_threads = &kernel_thread_get_number_of_threads,
   .get_current_thread_index = &kernel_thread_get_current_thread_index,
   .get_thread_at_index = &kernel_thread_get_thread_at_index,
   .get_thread_info = &kernel_thread_get_thread_info
#endif /* POK_NEEDS_GDB */
};
