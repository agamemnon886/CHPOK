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
 * end of the slot sends text to the console, also if it comes later.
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
#include <cons.h>

#include <asp/entries.h> /* jet_on_tick() declaration. */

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

#ifdef POK_NEEDS_GETTICK
/**
 * @funcname pok_clock_gettime
 *
 * @description
 * Stores the current time of a clock at a partition address, in nanoseconds
 * (the clock_gettime syscall): for CLOCK_REALTIME the calendar time (the
 * calendar time at boot plus the system time), for CLOCK_MONOTONIC the
 * system time, for CLOCK_PROCESS_CPUTIME_ID the processor time that the
 * partition has used, for the clock of a process its processor time.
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
 *   calendar time, in nanoseconds since the Epoch (the calendar time at the
 *   start of the module plus the system time), and return @p{EOK}.
 *   @traced_from{SRQ_JET_TIME_002}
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
 *   @p pok_clock_gettime() shall write at that address the result of
 *   @p jet_boot_calendar_time() times 1000000000 plus the result of
 *   @p jet_system_time(), and return @p{EOK}.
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
 *       1. Set @p{*k_val} to
 *          @p{((pok_time_t) jet_boot_calendar_time() * 1000000000) +}
 *          @p{jet_system_time()}.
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
 * - ja_boot_calendar_time()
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
         *k_val = ((pok_time_t) jet_boot_calendar_time() * 1000000000)
            + jet_system_time();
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
 * syscall): the calendar time at boot plus the system time.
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
 * - @hlrid{HLRQ_TIME_JET_TIME_01}: @p jet_time() shall store the calendar time
 *   at the partition address @p val and return @p{EOK}.
 *   @traced_from{SRQ_JET_TIME_003}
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
 *   address for @p val, @p jet_time() shall write at that address the result
 *   of @p jet_boot_calendar_time() plus the result of @p jet_system_time()
 *   divided by 1000000000, and return @p{EOK}.
 *   @traced_from{HLRQ_TIME_JET_TIME_01}
 *
 * @design
 * 1. Set @p k_val to @p{jet_user_to_kernel_typed(val)}.
 *    @llrref{LLRQ_TIME_JET_TIME_01}, @llrref{LLRQ_TIME_JET_TIME_02}
 * 2. If @p k_val is NULL: @llrref{LLRQ_TIME_JET_TIME_01}
 *    1. Return @p{EFAULT}.
 * 3. Set @p{*k_val} to
 *    @p{jet_boot_calendar_time() + (time_t)(jet_system_time() / 1000000000)}.
 *    @llrref{LLRQ_TIME_JET_TIME_02}
 * 4. Return @p{EOK}. @llrref{LLRQ_TIME_JET_TIME_02}
 *
 * @calls
 * - jet_user_to_kernel()
 * - ja_boot_calendar_time()
 * - ja_system_time()
 */
int32_t   jet_time(time_t* JET_USER val)
{
   time_t* JET_KUSER k_val = jet_user_to_kernel_typed(val);
   if(k_val == NULL) {
      return EFAULT;
   }

   *k_val = jet_boot_calendar_time()
      + (time_t)(jet_system_time() / 1000000000);

   return EOK;
}
