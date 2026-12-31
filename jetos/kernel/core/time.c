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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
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
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed:
 * the results of the kernel's services are EOK and the error numbers of POSIX
 * (<errno.h>) instead of the POK_ERRNO_* codes, and their type is int32_t
 * instead of pok_ret_e. pok_clock_gettime() gives the calendar time in
 * nanoseconds for CLOCK_REALTIME and the system time for CLOCK_MONOTONIC;
 * jet_time() adds the system time to the calendar time at boot
 * (jet_boot_calendar_time()).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: jet_on_tick() gives the main
 * console the next characters of its output buffer.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: the clocks of the processor time
 * of the processes.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the clock of the processor time of
 * the partition. An interrupt of the timer that was set to a time before the
 * end of the slot sends text to the console, also if it comes later. A
 * partition can set the calendar time: jet_clock_settime(),
 * jet_calendar_start() and jet_calendar_to_system().
 */

/**
 * @file
 * The kernel's time services: the interrupt of the timer, and the partitions'
 * clock and calendar time syscalls.
 */

#include <config.h>

#include <types.h>
#include <errno.h>

#include <core/time.h>
#include <core/uaccess.h>
#include <core/sched.h>
#include <core/sched_arinc.h>
#include <core/thread.h>
#include <core/partition_arinc.h>
#include <cons.h>

#include <asp/entries.h> /* jet_on_tick() declaration. */

/*
 * By how much the calendar time that partitions have set differs from that of
 * the clock of the board at the start of the module, in nanoseconds.
 */
static pok_time_t calendar_offset;

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
 * helpers return the kernel address of user memory as a pointer to void,
 * which is converted to the type of the object the user passed.
 */

/**
 * @funcname jet_on_tick
 *
 * @description
 * Called by the board at each interrupt of its timer, which comes when it was
 * set to (ja_timer_set()): gives the main console the next characters of its
 * output buffer, unless the timer was set to the end of the slot, and lets the
 * scheduler see that the time changed.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_TIME_JET_ON_TICK_01}: @p jet_on_tick() shall make the scheduler
 *   evaluate its decisions again at each interrupt of the timer of the board.
 *   @traced_from{SRQ_JET_TIME_004}
 *   @traces_to{LLRQ_TIME_JET_ON_TICK_01}
 * - @hlrid{HLRQ_TIME_JET_ON_TICK_02}: If the timer of the board was set to a
 *   time before the end of the current slot, @p jet_on_tick() shall first give
 *   the main console the next characters of the output buffer that it takes
 *   without waiting.
 *   @traced_from{SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_TIME_JET_ON_TICK_02}
 * - @hlrid{HLRQ_TIME_JET_ON_TICK_03}: If the timer of the board was set to the
 *   end of the current slot, @p jet_on_tick() shall write nothing to the main
 *   console, so that the next slot begins at once.
 *   @traced_from{SRQ_JET_CONS_012, SRQ_JET_SCHED_003}
 *   @traces_to{LLRQ_TIME_JET_ON_TICK_03}
 *
 * @llr
 * - @llrid{LLRQ_TIME_JET_ON_TICK_01}: @p jet_on_tick() shall call
 *   @p pok_sched_on_time_changed() once for each call.
 *   @traced_from{HLRQ_TIME_JET_ON_TICK_01}
 * - @llrid{LLRQ_TIME_JET_ON_TICK_02}: If @p pok_sched_timer_ends_slot() returns
 *   false, @p jet_on_tick() shall call @p jet_console_send() once before
 *   @p pok_sched_on_time_changed().
 *   @traced_from{HLRQ_TIME_JET_ON_TICK_02}
 * - @llrid{LLRQ_TIME_JET_ON_TICK_03}: If @p pok_sched_timer_ends_slot() returns
 *   true, @p jet_on_tick() shall not call @p jet_console_send().
 *   @traced_from{HLRQ_TIME_JET_ON_TICK_03}
 *
 * @design
 * 1. If @p pok_sched_timer_ends_slot() is false:
 *    @llrref{LLRQ_TIME_JET_ON_TICK_02}, @llrref{LLRQ_TIME_JET_ON_TICK_03}
 *    1. Call @p jet_console_send(). @llrref{LLRQ_TIME_JET_ON_TICK_02}
 * 2. Call @p pok_sched_on_time_changed(). @llrref{LLRQ_TIME_JET_ON_TICK_01}
 *
 * @calls
 * - pok_sched_timer_ends_slot()
 * - jet_console_send()
 * - pok_sched_on_time_changed()
 */
void jet_on_tick(void)
{
    // Not at the end of a slot: the next one would start later.
    if(!pok_sched_timer_ends_slot()) {
        jet_console_send();
    }
    pok_sched_on_time_changed();
}

/**
 * @funcname jet_calendar_start
 *
 * @description
 * Gives the calendar time at the start of the module: that of the clock of the
 * board, plus what partitions have added since then by setting the calendar
 * time. The calendar time is this plus the system time. It is negative if a
 * partition has set a time soon after the Epoch.
 *
 * @return The time, in nanoseconds since the Epoch.
 *
 * @globals
 * @table
 * @row{calendar_offset, pok_time_t, What partitions have added to the calendar
 *   time}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_TIME_JET_CALENDAR_START_01}: @p jet_calendar_start() shall
 *   return the calendar time minus the system time.
 *   @traced_from{SRQ_JET_TIME_002, SRQ_JET_TIME_014}
 *   @traces_to{LLRQ_TIME_JET_CALENDAR_START_01}
 *
 * @llr
 * - @llrid{LLRQ_TIME_JET_CALENDAR_START_01}: @p jet_calendar_start() shall
 *   return the result of @p jet_boot_calendar_time() times @p{JET_NS_PER_SEC}
 *   plus @p{calendar_offset}.
 *   @traced_from{HLRQ_TIME_JET_CALENDAR_START_01}
 *
 * @design
 * 1. Return @p{((pok_time_t) jet_boot_calendar_time() * (pok_time_t)
 *    JET_NS_PER_SEC) + ACCESS_ONCE(calendar_offset)}.
 *    @llrref{LLRQ_TIME_JET_CALENDAR_START_01}
 *
 * @calls
 * - ja_boot_calendar_time()
 */
pok_time_t jet_calendar_start(void)
{
    return ((pok_time_t) jet_boot_calendar_time() * (pok_time_t) JET_NS_PER_SEC)
        + ACCESS_ONCE(calendar_offset);
}

/**
 * @funcname jet_calendar_to_system
 *
 * @description
 * Tells at which system time the calendar time is a given one, as long as no
 * partition sets it.
 *
 * @params
 * @table
 * @row{calendar_time, pok_time_t, [in] The calendar time, in nanoseconds since
 *   the Epoch, not negative.}
 * @endtable
 *
 * @return The system time, or JET_TIME_OVER if the module has started later.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, pok_time_t, The system time}
 * @row{start, const pok_time_t, The calendar time at the start of the module}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_TIME_JET_CALENDAR_TO_SYSTEM_01}: If the calendar time at the
 *   start of the module was before @p calendar_time,
 *   @p jet_calendar_to_system() shall return the difference, at most the
 *   largest @p{pok_time_t}.
 *   @traced_from{SRQ_JET_TIME_016}
 *   @traces_to{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_01,
 *     LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_02}
 * - @hlrid{HLRQ_TIME_JET_CALENDAR_TO_SYSTEM_02}: If it was not before
 *   @p calendar_time, @p jet_calendar_to_system() shall return 1, a time that
 *   is over.
 *   @traced_from{SRQ_JET_TIME_016}
 *   @traces_to{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_03}
 *
 * @llr
 * - @llrid{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_01}: If @p jet_calendar_start()
 *   returns a number that is not negative and less than @p{calendar_time},
 *   @p jet_calendar_to_system() shall return @p calendar_time minus this
 *   number.
 *   @traced_from{HLRQ_TIME_JET_CALENDAR_TO_SYSTEM_01}
 * - @llrid{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_02}: If @p jet_calendar_start()
 *   returns a negative number, @p jet_calendar_to_system() shall return the
 *   result of @p pok_time_add() for @p calendar_time and the opposite of this
 *   number.
 *   @traced_from{HLRQ_TIME_JET_CALENDAR_TO_SYSTEM_01}
 * - @llrid{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_03}: If @p jet_calendar_start()
 *   returns a number that is not negative and not less than @p{calendar_time},
 *   @p jet_calendar_to_system() shall return @p{JET_TIME_OVER}.
 *   @traced_from{HLRQ_TIME_JET_CALENDAR_TO_SYSTEM_02}
 *
 * @design
 * 1. Set @p start to @p jet_calendar_start().
 *    @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_01},
 *    @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_02},
 *    @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_03}
 * 2. If @p start is less than @p{0}:
 *    @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_02}
 *    1. Set @p result to @p{pok_time_add(calendar_time, -start)}.
 * 3. Otherwise: @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_01},
 *    @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_03}
 *    1. Set @p result to @p{calendar_time - start}.
 * 4. If @p result is less than @p{JET_TIME_OVER}:
 *    @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_03}
 *    1. Set @p result to @p{JET_TIME_OVER}.
 * 5. Return @p result. @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_01},
 *    @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_02},
 *    @llrref{LLRQ_TIME_JET_CALENDAR_TO_SYSTEM_03}
 *
 * @calls
 * - jet_calendar_start()
 */
pok_time_t jet_calendar_to_system(pok_time_t calendar_time)
{
    const pok_time_t start = jet_calendar_start();
    pok_time_t result;

    if(start < 0) {
        result = pok_time_add(calendar_time, -start);
    } else {
        result = calendar_time - start;
    }
    if(result < JET_TIME_OVER) {
        result = JET_TIME_OVER;
    }

    return result;
}

#ifdef POK_NEEDS_GETTICK
/**
 * @funcname pok_clock_gettime
 *
 * @description
 * Stores the current time of a clock at a partition address, in nanoseconds
 * (the clock_gettime syscall): for CLOCK_REALTIME the calendar time, for
 * CLOCK_MONOTONIC the system time, for CLOCK_PROCESS_CPUTIME_ID the processor
 * time that the partition has used, for the clock of a process its processor
 * time.
 *
 * @params
 * @table
 * @row{clk_id, clockid_t, [in] The clock.}
 * @row{val, pok_time_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return EOK, EFAULT (val is not a partition address) or
 *         EINVAL (another clock).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_val, pok_time_t *, Kernel address of val, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_TIME_POK_CLOCK_GETTIME_01}: For the clock @p{CLOCK_REALTIME},
 *   @p pok_clock_gettime() shall store at the partition address @p val the
 *   calendar time, in nanoseconds since the Epoch (that at the start of the
 *   module plus the system time, or the one that a partition has set plus the
 *   time since then), and return @p{EOK}.
 *   @traced_from{SRQ_JET_TIME_002, SRQ_JET_TIME_014}
 *   @traces_to{LLRQ_TIME_POK_CLOCK_GETTIME_02}
 * - @hlrid{HLRQ_TIME_POK_CLOCK_GETTIME_02}: @p pok_clock_gettime() shall refuse
 *   any other clock, also that of a process that the current partition does not
 *   have, with @p{EINVAL}.
 *   @traced_from{SRQ_JET_TIME_007}
 *   @traces_to{LLRQ_TIME_POK_CLOCK_GETTIME_03, LLRQ_TIME_POK_CLOCK_GETTIME_05}
 * - @hlrid{HLRQ_TIME_POK_CLOCK_GETTIME_03}: @p pok_clock_gettime() shall refuse
 *   an address @p val that the current partition may not write with
 *   @p{EFAULT}, without writing to memory.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_MEM_017}
 *   @traces_to{LLRQ_TIME_POK_CLOCK_GETTIME_01}
 * - @hlrid{HLRQ_TIME_POK_CLOCK_GETTIME_04}: For the clock @p{CLOCK_MONOTONIC},
 *   @p pok_clock_gettime() shall store the system time at the partition address
 *   @p val and return @p{EOK}.
 *   @traced_from{SRQ_JET_TIME_009}
 *   @traces_to{LLRQ_TIME_POK_CLOCK_GETTIME_04}
 * - @hlrid{HLRQ_TIME_POK_CLOCK_GETTIME_05}: For the clock of a process of the
 *   current partition (@p{CLOCK_THREAD_CPUTIME_FIRST}, 256, plus the ID of the
 *   process), @p pok_clock_gettime() shall store at the partition address
 *   @p val how long the process has run since its creation, in nanoseconds, and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_TIME_011}
 *   @traces_to{LLRQ_TIME_POK_CLOCK_GETTIME_06}
 * - @hlrid{HLRQ_TIME_POK_CLOCK_GETTIME_06}: For the clock
 *   @p{CLOCK_PROCESS_CPUTIME_ID}, @p pok_clock_gettime() shall store at the
 *   partition address @p val how long the processes of the current partition
 *   have run together since it started, in nanoseconds, and return @p{EOK}.
 *   @traced_from{SRQ_JET_TIME_013}
 *   @traces_to{LLRQ_TIME_POK_CLOCK_GETTIME_07}
 *
 * @llr
 * - @llrid{LLRQ_TIME_POK_CLOCK_GETTIME_01}: If @p jet_user_to_kernel_typed()
 *   returns NULL for @p val, @p pok_clock_gettime() shall return
 *   @p{EFAULT} without writing.
 *   @traced_from{HLRQ_TIME_POK_CLOCK_GETTIME_03}
 * - @llrid{LLRQ_TIME_POK_CLOCK_GETTIME_02}: If @p jet_user_to_kernel_typed()
 *   returns an address for @p val and @p clk_id is @p{CLOCK_REALTIME},
 *   @p pok_clock_gettime() shall write at that address the sum of the results
 *   of @p jet_calendar_start() and @p jet_system_time(), and return @p{EOK}.
 *   @traced_from{HLRQ_TIME_POK_CLOCK_GETTIME_01}
 * - @llrid{LLRQ_TIME_POK_CLOCK_GETTIME_03}: If @p jet_user_to_kernel_typed()
 *   returns an address for @p val and @p clk_id is none of @p{CLOCK_REALTIME},
 *   @p{CLOCK_MONOTONIC} and @p{CLOCK_PROCESS_CPUTIME_ID} and is less than
 *   @p{CLOCK_THREAD_CPUTIME_FIRST}, @p pok_clock_gettime() shall write -1 at
 *   that address and return @p{EINVAL}, without calling
 *   @p jet_thread_cpu_time().
 *   @traced_from{HLRQ_TIME_POK_CLOCK_GETTIME_02}
 * - @llrid{LLRQ_TIME_POK_CLOCK_GETTIME_04}: If @p jet_user_to_kernel_typed()
 *   returns an address for @p val and @p clk_id is @p{CLOCK_MONOTONIC},
 *   @p pok_clock_gettime() shall write the result of @p jet_system_time() at
 *   that address and return @p{EOK}.
 *   @traced_from{HLRQ_TIME_POK_CLOCK_GETTIME_04}
 * - @llrid{LLRQ_TIME_POK_CLOCK_GETTIME_05}: If @p jet_user_to_kernel_typed()
 *   returns an address for @p val, @p clk_id is not less than
 *   @p{CLOCK_THREAD_CPUTIME_FIRST} and @p jet_thread_cpu_time() doesn't return
 *   @p{EOK} for @p clk_id minus @p{CLOCK_THREAD_CPUTIME_FIRST} and that
 *   address, @p pok_clock_gettime() shall write -1 at that address and return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_TIME_POK_CLOCK_GETTIME_02}
 * - @llrid{LLRQ_TIME_POK_CLOCK_GETTIME_06}: If @p jet_user_to_kernel_typed()
 *   returns an address for @p val, @p clk_id is not less than
 *   @p{CLOCK_THREAD_CPUTIME_FIRST} and @p jet_thread_cpu_time() returns @p{EOK}
 *   for @p clk_id minus @p{CLOCK_THREAD_CPUTIME_FIRST} and that address,
 *   @p pok_clock_gettime() shall return @p{EOK} and leave the time that this
 *   function has stored as it is.
 *   @traced_from{HLRQ_TIME_POK_CLOCK_GETTIME_05}
 * - @llrid{LLRQ_TIME_POK_CLOCK_GETTIME_07}: If @p jet_user_to_kernel_typed()
 *   returns an address for @p val and @p clk_id is
 *   @p{CLOCK_PROCESS_CPUTIME_ID}, @p pok_clock_gettime() shall write the result
 *   of @p jet_partition_used_time() at that address and return @p{EOK}.
 *   @traced_from{HLRQ_TIME_POK_CLOCK_GETTIME_06}
 *
 * @design
 * 1. Set @p k_val to @p{jet_user_to_kernel_typed(val)}.
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_01},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_02},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_03}
 * 2. If @p k_val is NULL: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_01}
 *    1. Return @p{EFAULT}.
 * 3. Depending on @p{clk_id}: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_02},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_03},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_04},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_05},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_06},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_07}
 *    1. Case @p{CLOCK_REALTIME}: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_02}
 *       1. Set @p{*k_val} to @p{jet_calendar_start() + jet_system_time()}.
 *       2. Leave the switch.
 *    2. Case @p{CLOCK_MONOTONIC}: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_04}
 *       1. Set @p{*k_val} to @p jet_system_time().
 *       2. Leave the switch.
 *    3. Case @p{CLOCK_PROCESS_CPUTIME_ID}:
 *       @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_07}
 *       1. Call @p jet_partition_used_time(), and store the result in
 *          @p{*k_val}.
 *       2. Leave the switch.
 *    4. Otherwise (default): @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_03},
 *       @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_05},
 *       @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_06}
 *       1. If @p clk_id is less than @p{CLOCK_THREAD_CPUTIME_FIRST}, or
 *          @p jet_thread_cpu_time(), called with the arguments
 *          @p{(pok_thread_id_t)clk_id -
 *          (pok_thread_id_t)CLOCK_THREAD_CPUTIME_FIRST} and @p k_val, doesn't
 *          return @p{EOK}: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_03},
 *          @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_05},
 *          @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_06}
 *          1. Set @p{*k_val} to @p -1. @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_03},
 *             @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_05}
 *          2. Return @p{EINVAL}. @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_03},
 *             @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_05}
 *       2. Leave the switch. @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_06}
 * 4. Return @p{EOK}. @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_02},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_04},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_06},
 *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_07}
 *
 * @calls
 * - jet_user_to_kernel()
 * - jet_calendar_start()
 * - ja_system_time()
 * - jet_partition_used_time()
 * - jet_thread_cpu_time()
 */
int32_t   pok_clock_gettime (clockid_t clk_id, pok_time_t* JET_USER val)
{
   pok_time_t* JET_KUSER k_val = jet_user_to_kernel_typed(val);
   if(k_val == NULL) {
      return EFAULT;
   }
   
   switch(clk_id) {
      case CLOCK_REALTIME:
         *k_val = jet_calendar_start() + jet_system_time();
         break;
      case CLOCK_MONOTONIC:
         *k_val = jet_system_time();
         break;
      case CLOCK_PROCESS_CPUTIME_ID:
         *k_val = jet_partition_used_time();
         break;
      default:
         // The clock of a process, or none.
         if((clk_id < CLOCK_THREAD_CPUTIME_FIRST)
            || (jet_thread_cpu_time(
                  (pok_thread_id_t)clk_id
                     - (pok_thread_id_t)CLOCK_THREAD_CPUTIME_FIRST,
                  k_val) != EOK)) {
            *k_val = -1; // Not supported
            return EINVAL;
         }
         break;
   }

   return EOK;
}
#endif

/**
 * @funcname jet_time
 *
 * @description
 * Stores the calendar time, in seconds, at a partition address (the time
 * syscall).
 *
 * @params
 * @table
 * @row{val, time_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return EOK, or EFAULT if val is not a partition address.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_val, time_t *, Kernel address of val, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_TIME_JET_TIME_01}: @p jet_time() shall store the calendar time,
 *   in whole seconds since the Epoch, at the partition address @p val and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_TIME_003, SRQ_JET_TIME_014}
 *   @traces_to{LLRQ_TIME_JET_TIME_02}
 * - @hlrid{HLRQ_TIME_JET_TIME_02}: @p jet_time() shall refuse an address @p val
 *   that the current partition may not write with @p{EFAULT}, without
 *   writing to memory.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_MEM_017}
 *   @traces_to{LLRQ_TIME_JET_TIME_01}
 *
 * @llr
 * - @llrid{LLRQ_TIME_JET_TIME_01}: If @p jet_user_to_kernel_typed() returns
 *   NULL for @p val, @p jet_time() shall return @p{EFAULT} without
 *   writing.
 *   @traced_from{HLRQ_TIME_JET_TIME_02}
 * - @llrid{LLRQ_TIME_JET_TIME_02}: If @p jet_user_to_kernel_typed() returns an
 *   address for @p val, @p jet_time() shall write at that address the sum of
 *   the results of @p jet_calendar_start() and @p jet_system_time() divided by
 *   @p{JET_NS_PER_SEC}, and return @p{EOK}.
 *   @traced_from{HLRQ_TIME_JET_TIME_01}
 *
 * @design
 * 1. Set @p k_val to @p{jet_user_to_kernel_typed(val)}.
 *    @llrref{LLRQ_TIME_JET_TIME_01}, @llrref{LLRQ_TIME_JET_TIME_02}
 * 2. If @p k_val is NULL: @llrref{LLRQ_TIME_JET_TIME_01}
 *    1. Return @p{EFAULT}.
 * 3. Set @p{*k_val} to @p{(time_t)((jet_calendar_start() + jet_system_time()) /
 *    (pok_time_t)JET_NS_PER_SEC)}. @llrref{LLRQ_TIME_JET_TIME_02}
 * 4. Return @p{EOK}. @llrref{LLRQ_TIME_JET_TIME_02}
 *
 * @calls
 * - jet_user_to_kernel()
 * - jet_calendar_start()
 * - ja_system_time()
 */
int32_t   jet_time(time_t* JET_USER val)
{
   time_t* JET_KUSER k_val = jet_user_to_kernel_typed(val);
   if(k_val == NULL) {
      return EFAULT;
   }

   *k_val = (time_t)((jet_calendar_start() + jet_system_time())
      / (pok_time_t)JET_NS_PER_SEC);

   return EOK;
}

/**
 * @funcname set_calendar_time
 *
 * @description
 * Sets the calendar time, which all partitions share. The clock of the board
 * keeps its time, so the old one is back after a reset of the module.
 *
 * The scheduler of each partition looks at the waits of its processes as soon
 * as the partition runs again (sched_arinc()): the function sets the flag for
 * events of all partitions, which takes no place in their queues. One that has
 * not started resets it.
 *
 * @params
 * @table
 * @row{calendar_time, pok_time_t, [in] The time, in nanoseconds since the
 *   Epoch, from 0 to JET_CALENDAR_TIME_MAX.}
 * @endtable
 *
 * @globals
 * @table
 * @row{calendar_offset, pok_time_t, What partitions have added to the calendar
 *   time}
 * @row{pok_partitions_arinc, pok_partition_arinc_t[], The partitions}
 * @row{pok_partitions_arinc_n, const uint8_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_TIME_SET_CALENDAR_TIME_01}: @p set_calendar_time() shall give
 *   the calendar time the value @p calendar_time for all partitions.
 *   @traced_from{SRQ_JET_TIME_014}
 *   @traces_to{LLRQ_TIME_SET_CALENDAR_TIME_01, LLRQ_TIME_SET_CALENDAR_TIME_03}
 * - @hlrid{HLRQ_TIME_SET_CALENDAR_TIME_02}: @p set_calendar_time() shall let
 *   the scheduler of each partition work out again when the waits of its
 *   processes end.
 *   @traced_from{SRQ_JET_TIME_016}
 *   @traces_to{LLRQ_TIME_SET_CALENDAR_TIME_02}
 *
 * @llr
 * - @llrid{LLRQ_TIME_SET_CALENDAR_TIME_01}: @p set_calendar_time() shall add to
 *   @p calendar_offset the difference of @p calendar_time and the sum of
 *   @p jet_calendar_start() and @p jet_system_time().
 *   @traced_from{HLRQ_TIME_SET_CALENDAR_TIME_01}
 * - @llrid{LLRQ_TIME_SET_CALENDAR_TIME_02}: @p set_calendar_time() shall set
 *   @p is_event of @p base_part of each of the first @p{pok_partitions_arinc_n}
 *   elements of @p{pok_partitions_arinc} to @p{TRUE}.
 *   @traced_from{HLRQ_TIME_SET_CALENDAR_TIME_02}
 * - @llrid{LLRQ_TIME_SET_CALENDAR_TIME_03}: @p set_calendar_time() shall do
 *   both between a call of @p pok_preemption_disable() and one of
 *   @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_TIME_SET_CALENDAR_TIME_01}
 *
 * @design
 * 1. Call @p pok_preemption_disable(). @llrref{LLRQ_TIME_SET_CALENDAR_TIME_03}
 * 2. Add @p{calendar_time - (jet_calendar_start() + jet_system_time())} to
 *    @p{calendar_offset}. @llrref{LLRQ_TIME_SET_CALENDAR_TIME_01}
 * 3. Set @p i to @p{0U}; then while @p i is less than
 *    @p{pok_partitions_arinc_n}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_TIME_SET_CALENDAR_TIME_02}
 *    1. Set @p{pok_partitions_arinc[i].base_part.is_event} to @p{TRUE}.
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_TIME_SET_CALENDAR_TIME_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - jet_calendar_start()
 * - ja_system_time()
 * - `__pok_preemption_enable()`
 */
static void set_calendar_time(pok_time_t calendar_time)
{
    pok_preemption_disable();
    calendar_offset += calendar_time
        - (jet_calendar_start() + jet_system_time());
    for(uint32_t i = 0U; i < pok_partitions_arinc_n; i++) {
        pok_partitions_arinc[i].base_part.is_event = TRUE;
    }
    __pok_preemption_enable();
}

/**
 * @funcname jet_clock_settime
 *
 * @description
 * Sets the calendar time (the clock_settime syscall), if the configuration
 * allows the current partition to do that (SetCalendarTime in config.xml).
 *
 * @params
 * @table
 * @row{clk_id, clockid_t, [in] The clock: CLOCK_REALTIME.}
 * @row{val, const pok_time_t * JET_USER, [in] Partition address of the time, in
 *   nanoseconds since the Epoch.}
 * @endtable
 *
 * @return EOK; EFAULT if val is not a partition address; EINVAL for another
 *         clock, and for a time that is negative or later than
 *         JET_CALENDAR_TIME_MAX; EPERM if the partition may not set the time.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{calendar_time, pok_time_t, The time}
 * @row{k_val, const pok_time_t *, Kernel address of val, or NULL}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_TIME_JET_CLOCK_SETTIME_01}: If @p clk_id is @p{CLOCK_REALTIME},
 *   the time at @p val is from 0 to 8589934592 seconds, and the current
 *   partition may set the calendar time, @p jet_clock_settime() shall set it to
 *   this time and return @p{EOK}.
 *   @traced_from{SRQ_JET_TIME_014, SRQ_JET_CFG_030}
 *   @traces_to{LLRQ_TIME_JET_CLOCK_SETTIME_04}
 * - @hlrid{HLRQ_TIME_JET_CLOCK_SETTIME_02}: If the partition may not read the
 *   time at @p val, @p jet_clock_settime() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_TIME_JET_CLOCK_SETTIME_01}
 * - @hlrid{HLRQ_TIME_JET_CLOCK_SETTIME_03}: If @p clk_id is another clock, or
 *   the time at @p val is negative or later than 8589934592 seconds,
 *   @p jet_clock_settime() shall return @p{EINVAL} and leave the calendar time
 *   as it is.
 *   @traced_from{SRQ_JET_TIME_015}
 *   @traces_to{LLRQ_TIME_JET_CLOCK_SETTIME_02}
 * - @hlrid{HLRQ_TIME_JET_CLOCK_SETTIME_04}: If @p clk_id and the time are
 *   right, but the current partition may not set the calendar time,
 *   @p jet_clock_settime() shall return @p{EPERM} and leave the calendar time
 *   as it is.
 *   @traced_from{SRQ_JET_TIME_015, SRQ_JET_CFG_030}
 *   @traces_to{LLRQ_TIME_JET_CLOCK_SETTIME_03}
 * - @hlrid{HLRQ_TIME_JET_CLOCK_SETTIME_05}: If it sets the calendar time,
 *   @p jet_clock_settime() shall let the waits of the processes of the current
 *   partition for a calendar time that has come end before it returns.
 *   @traced_from{SRQ_JET_TIME_016}
 *   @traces_to{LLRQ_TIME_JET_CLOCK_SETTIME_04}
 *
 * @llr
 * - @llrid{LLRQ_TIME_JET_CLOCK_SETTIME_01}: If @p jet_user_to_kernel_typed_ro()
 *   returns NULL for @p val, @p jet_clock_settime() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_TIME_JET_CLOCK_SETTIME_02}
 * - @llrid{LLRQ_TIME_JET_CLOCK_SETTIME_02}: If @p val is readable, and
 *   @p clk_id is not @p{CLOCK_REALTIME}, or the value at @p val is less than 0
 *   or greater than @p{JET_CALENDAR_TIME_MAX}, @p jet_clock_settime() shall
 *   return @p{EINVAL}.
 *   @traced_from{HLRQ_TIME_JET_CLOCK_SETTIME_03}
 * - @llrid{LLRQ_TIME_JET_CLOCK_SETTIME_03}: If these checks pass and
 *   @p sets_calendar_time of the partition is false, @p jet_clock_settime()
 *   shall return @p{EPERM}.
 *   @traced_from{HLRQ_TIME_JET_CLOCK_SETTIME_04}
 * - @llrid{LLRQ_TIME_JET_CLOCK_SETTIME_04}: If these checks pass and
 *   @p sets_calendar_time of the partition is true, @p jet_clock_settime()
 *   shall call @p set_calendar_time() once with the value, between
 *   @p pok_preemption_local_disable() and @p pok_preemption_local_enable(), and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_TIME_JET_CLOCK_SETTIME_01,
 *     HLRQ_TIME_JET_CLOCK_SETTIME_05}
 *
 * @design
 * 1. Set @p k_val to @p{jet_user_to_kernel_typed_ro(val)}.
 *    @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_01}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_04}
 * 3. If @p k_val is NULL: @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_01}
 *    1. Return @p{EFAULT}.
 * 4. Set @p calendar_time to @p{*k_val}.
 *    @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_02},
 *    @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_04}
 * 5. If @p clk_id is not equal to @p{CLOCK_REALTIME}, or @p calendar_time is
 *    less than @p{0} or greater than @p{JET_CALENDAR_TIME_MAX}:
 *    @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_02}
 *    1. Set @p ret to @p{EINVAL}.
 * 6. Otherwise, if @p{current_partition_arinc->sets_calendar_time} is false:
 *    @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_03}
 *    1. Set @p ret to @p{EPERM}.
 * 7. Otherwise: @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_04}
 *    1. Call @p pok_preemption_local_disable().
 *    2. Call @p set_calendar_time() with the argument @p calendar_time.
 *    3. Call @p pok_preemption_local_enable().
 * 8. Return @p ret. @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_02},
 *    @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_03},
 *    @llrref{LLRQ_TIME_JET_CLOCK_SETTIME_04}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - pok_preemption_local_disable()
 * - set_calendar_time()
 * - pok_preemption_local_enable()
 */
int32_t jet_clock_settime(clockid_t clk_id, const pok_time_t* JET_USER val)
{
    const pok_time_t* JET_KUSER k_val = jet_user_to_kernel_typed_ro(val);
    pok_time_t calendar_time;
    int32_t ret = EOK;

    if(k_val == NULL) {
        return EFAULT;
    }

    calendar_time = *k_val;
    if((clk_id != CLOCK_REALTIME) || (calendar_time < 0)
        || (calendar_time > JET_CALENDAR_TIME_MAX)) {
        ret = EINVAL;
    }
    else if(!current_partition_arinc->sets_calendar_time) {
        ret = EPERM;
    }
    else {
        pok_preemption_local_disable();
        set_calendar_time(calendar_time);
        // The processes of this partition.
        pok_preemption_local_enable();
    }

    return ret;
}
