/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * boards/x86-qemu/pit.c to x86_64 (64-bit); the system clock is based on
 * the TSC.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; the system time
 * is computed in an unsigned variable before it is converted; deviations
 * are documented where a guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: one declarator
 * per declaration; base_calendar_time is defined in the function that
 * uses it; operands of mixed precedence are parenthesized; deviations are
 * documented where a guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-04: ja_system_time_stop() and
 * ja_system_time_resume() stop the system time while the GDB server holds
 * the system.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the
 * file and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 * Modified by Kirill Brazhnikov, 2026-11-13: the macros are moved to
 * boards/x86_64-qemu/pit.h.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/x86_64-qemu/pit.c (the board support packages are in kernel/bsps);
 * the function headers follow outb() and inb(), which call x86_outb() and
 * x86_inb(); the value read from port B is compared with 0U.
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-17: the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed. The modifications are distributed
 * under the POK licence (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * The timer of the x86_64 QEMU board: the PIT (8254) interrupts the kernel
 * at POK_TIMER_FREQUENCY, and the system time is read from the TSC,
 * calibrated against the PIT at boot.
 */


#include <errno.h>
#include <core/time.h>
#include <core/sched.h>
#include <ioports.h>

#include "pic.h"

#include "pit.h"

#include <bsp/bsp.h>

#include <asp/entries.h>

/*
 * System time is read from the TSC, not counted in timer ticks: ticks
 * may be lost (e.g. QEMU on macOS delivers less than 1000 timer
 * interrupts per second), which would slow down the system time.
 */
static uint64_t tsc_freq;   /* TSC ticks per second */
static uint64_t tsc_start;  /* TSC value at boot */

#ifdef POK_NEEDS_GDB
/*
 * The system time is stopped while the GDB server holds the system: it
 * stays at the TSC value 'tsc_stopped_at', and the time spent stopped is
 * added to 'tsc_start' when the system resumes.
 */
static pok_bool_t time_stopped = FALSE;
static uint64_t tsc_stopped_at;
#endif /* POK_NEEDS_GDB */

/**
 * @funcname ja_bsp_process_timer
 *
 * @description
 * The handler of the PIT interrupt (IRQ 0): acknowledges it and lets the
 * kernel count the tick.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in] The interrupted context (not used).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_JA_BSP_PROCESS_TIMER_01}: @p ja_bsp_process_timer() shall
 *   acknowledge the interrupt of the timer and let the kernel count the tick.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_INT_005}
 *   @traces_to{LLRQ_PIT_JA_BSP_PROCESS_TIMER_01}
 *
 * @llr
 * - @llrid{LLRQ_PIT_JA_BSP_PROCESS_TIMER_01}: @p ja_bsp_process_timer() shall
 *   call @p pok_pic_eoi() once with @p{PIT_IRQ} and then @p jet_on_tick() once.
 *   @traced_from{HLRQ_PIT_JA_BSP_PROCESS_TIMER_01}
 *
 * @design
 * 1. Call @p pok_pic_eoi() with the argument @p{PIT_IRQ}.
 *    @llrref{LLRQ_PIT_JA_BSP_PROCESS_TIMER_01}
 * 2. Call @p jet_on_tick(). @llrref{LLRQ_PIT_JA_BSP_PROCESS_TIMER_01}
 *
 * @calls
 * - pok_pic_eoi()
 * - jet_on_tick()
 */
void ja_bsp_process_timer(interrupt_frame* frame)
{
   (void) frame;
   pok_pic_eoi (PIT_IRQ);

   jet_on_tick();
}

/**
 * @funcname read_tsc
 *
 * @description
 * Reads the time stamp counter of the CPU.
 *
 * @return The TSC value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{low, uint32_t, The low 32 bits of the TSC (EAX)}
 * @row{high, uint32_t, The high 32 bits of the TSC (EDX)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_READ_TSC_01}: @p read_tsc() shall give the time stamp
 *   counter of the processor.
 *   @traced_from{SRQ_JET_TIME_001}
 *   @traces_to{LLRQ_PIT_READ_TSC_01}
 *
 * @llr
 * - @llrid{LLRQ_PIT_READ_TSC_01}: @p read_tsc() shall execute the instruction
 *   @p rdtsc once and return the value it gives in EDX as the high 32 bits and
 *   the value it gives in EAX as the low 32 bits.
 *   @traced_from{HLRQ_PIT_READ_TSC_01}
 *
 * @design
 * 1. Execute the assembly code @p rdtsc. @llrref{LLRQ_PIT_READ_TSC_01}
 * 2. Return @p{((uint64_t)high << 32) | low}. @llrref{LLRQ_PIT_READ_TSC_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (read_tsc()): privileged
 * instructions are written as GNU inline assembly, each isolated in a small
 * function.
 */
static uint64_t read_tsc(void)
{
   uint32_t low;
   uint32_t high;
   asm volatile ("rdtsc" : "=a" (low), "=d" (high));
   return ((uint64_t)high << 32) | low;
}

/**
 * @funcname calibrate_tsc
 *
 * @description
 * Measures the TSC frequency against PIT channel 2: counts the TSC ticks
 * until the channel, started in mode 0 (interrupt on terminal count) for
 * 50 ms, sets its output.
 *
 * @return The TSC frequency, in ticks per second.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port_b, uint8_t, The value of port 0x61 before the measure}
 * @row{tsc_begin, uint64_t, The TSC when channel 2 starts}
 * @row{tsc_end, uint64_t, The TSC when channel 2 sets its output}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_CALIBRATE_TSC_01}: @p calibrate_tsc() shall measure the
 *   frequency of the time stamp counter against channel 2 of the 8254 timer,
 *   over 50 ms.
 *   @traced_from{SRQ_JET_BSP_002, SRQ_JET_TIME_001}
 *   @traces_to{LLRQ_PIT_CALIBRATE_TSC_01, LLRQ_PIT_CALIBRATE_TSC_02}
 *
 * @llr
 * - @llrid{LLRQ_PIT_CALIBRATE_TSC_01}: @p calibrate_tsc() shall read @p{PORT_B}
 *   with @p inb(), write the byte read to @p{PORT_B} with @p{PORT_B_SPEAKER}
 *   cleared and @p{PORT_B_GATE2} set, write @p{0xb0} to @p{PIT_BASE + 3} and
 *   the low and then the high byte of @p{CALIBRATION_PIT_TICKS} to
 *   @p{PIT_BASE + 2} (@p outb()), call @p read_tsc(), read @p{PORT_B} until
 *   @p{PORT_B_OUT2} is set in the byte read, call @p read_tsc() again, and
 *   write the first byte read back to @p{PORT_B}.
 *   @traced_from{HLRQ_PIT_CALIBRATE_TSC_01}
 * - @llrid{LLRQ_PIT_CALIBRATE_TSC_02}: @p calibrate_tsc() shall return the
 *   second result of @p read_tsc() minus the first, times @p{OSCILLATOR_RATE},
 *   divided by @p{CALIBRATION_PIT_TICKS}.
 *   @traced_from{HLRQ_PIT_CALIBRATE_TSC_01}
 *
 * @design
 * 1. Set @p port_b to @p{inb(PORT_B)}. @llrref{LLRQ_PIT_CALIBRATE_TSC_01}
 * 2. Use the macro
 *    @p{outb(PORT_B, (port_b & ~PORT_B_SPEAKER) | PORT_B_GATE2)}.
 *    @llrref{LLRQ_PIT_CALIBRATE_TSC_01}
 * 3. Use the macro @p{outb (PIT_BASE + 3, 0xb0)}.
 *    @llrref{LLRQ_PIT_CALIBRATE_TSC_01}
 * 4. Use the macro
 *    @p{outb (PIT_BASE + 2, CALIBRATION_PIT_TICKS & 0xffU)}.
 *    @llrref{LLRQ_PIT_CALIBRATE_TSC_01}
 * 5. Use the macro
 *    @p{outb (PIT_BASE + 2, (CALIBRATION_PIT_TICKS >> 8) & 0xffU)}.
 *    @llrref{LLRQ_PIT_CALIBRATE_TSC_01}
 * 6. Call @p read_tsc(), and store the result in @p tsc_begin.
 *    @llrref{LLRQ_PIT_CALIBRATE_TSC_01}, @llrref{LLRQ_PIT_CALIBRATE_TSC_02}
 * 7. While @p{(inb(PORT_B) & PORT_B_OUT2)} is equal to @p{0U}:
 *    @llrref{LLRQ_PIT_CALIBRATE_TSC_01}
 * 8. Call @p read_tsc(), and store the result in @p tsc_end.
 *    @llrref{LLRQ_PIT_CALIBRATE_TSC_01}, @llrref{LLRQ_PIT_CALIBRATE_TSC_02}
 * 9. Use the macro @p{outb(PORT_B, port_b)}. @llrref{LLRQ_PIT_CALIBRATE_TSC_01}
 * 10. Return
 *     @p{((tsc_end - tsc_begin) * OSCILLATOR_RATE) / CALIBRATION_PIT_TICKS}.
 *     @llrref{LLRQ_PIT_CALIBRATE_TSC_02}
 *
 * @calls
 * - x86_inb()
 * - x86_outb()
 * - read_tsc()
 */
static uint64_t calibrate_tsc(void)
{
   uint8_t port_b = inb(PORT_B);

   // Enable the gate of channel 2, but not the speaker.
   outb(PORT_B, (port_b & ~PORT_B_SPEAKER) | PORT_B_GATE2);

   outb (PIT_BASE + 3, 0xb0); /* Channel2, interrupt on terminal count, Set LSB then MSB */
   outb (PIT_BASE + 2, CALIBRATION_PIT_TICKS & 0xffU);
   outb (PIT_BASE + 2, (CALIBRATION_PIT_TICKS >> 8) & 0xffU);

   uint64_t tsc_begin = read_tsc();
   while ((inb(PORT_B) & PORT_B_OUT2) == 0U) {
      ;
   }
   uint64_t tsc_end = read_tsc();

   outb(PORT_B, port_b);

   return ((tsc_end - tsc_begin) * OSCILLATOR_RATE) / CALIBRATION_PIT_TICKS;
}

/**
 * @funcname pok_x86_qemu_timer_init
 *
 * @description
 * Initializes the system time and the timer interrupt: calibrates the TSC,
 * takes the boot time from it and starts PIT channel 0 at
 * POK_TIMER_FREQUENCY. Called by ja_bsp_init().
 *
 * @globals
 * @table
 * @row{tsc_freq, uint64_t, The TSC frequency, in ticks per second}
 * @row{tsc_start, uint64_t, The TSC value at boot}
 * @endtable
 *
 * @locals
 * @table
 * @row{pit_freq, uint16_t, The timer interrupt frequency}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}: @p pok_x86_qemu_timer_init()
 *   shall start the system time at boot and the periodic timer at the frequency
 *   of the build.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_BSP_002}
 *   @traces_to{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}: @p pok_x86_qemu_timer_init()
 *   shall set @p tsc_freq to the result of @p calibrate_tsc() and then
 *   @p tsc_start to the result of @p read_tsc(), write with @p outb() @p{0x34}
 *   to @p{PIT_BASE + 3} and the low and then the high byte of
 *   @p{OSCILLATOR_RATE / POK_TIMER_FREQUENCY} to @p{PIT_BASE}, and call
 *   @p pok_pic_unmask() once with @p{PIT_IRQ}.
 *   @traced_from{HLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 *
 * @design
 * 1. Call @p calibrate_tsc(), and store the result in @p tsc_freq.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * 2. Call @p read_tsc(), and store the result in @p tsc_start.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * 3. Set @p pit_freq to @p{POK_TIMER_FREQUENCY}.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * 4. Use the macro @p{outb (PIT_BASE + 3, 0x34)}.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * 5. Use the macro
 *    @p{outb (PIT_BASE, (OSCILLATOR_RATE / pit_freq) & 0xffU)}.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * 6. Use the macro
 *    @p{outb (PIT_BASE, ((OSCILLATOR_RATE / pit_freq) >> 8) & 0xffU)}.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * 7. Call @p pok_pic_unmask() with the argument @p{PIT_IRQ}.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 *
 * @calls
 * - calibrate_tsc()
 * - read_tsc()
 * - x86_outb()
 * - pok_pic_unmask()
 */
void pok_x86_qemu_timer_init(void)
{
   tsc_freq = calibrate_tsc();
   tsc_start = read_tsc();

   uint16_t pit_freq;

   pit_freq = POK_TIMER_FREQUENCY;

   outb (PIT_BASE + 3, 0x34); /* Channel0, rate generator, Set LSB then MSB */
   outb (PIT_BASE, (OSCILLATOR_RATE / pit_freq) & 0xffU);
   outb (PIT_BASE, ((OSCILLATOR_RATE / pit_freq) >> 8) & 0xffU);

   (void) pok_pic_unmask (PIT_IRQ);
}

/**
 * @funcname ja_system_time
 *
 * @description
 * Returns the system time: the time since boot, from the TSC. While the GDB
 * server holds the system, the time stays where it stopped.
 *
 * @return The time since boot, in nanoseconds; 0 before the timer is
 *         initialized.
 *
 * @globals
 * @table
 * @row{time_stopped, pok_bool_t, TRUE while the GDB server holds the system}
 * @row{tsc_freq, uint64_t, The TSC frequency, in ticks per second}
 * @row{tsc_start, uint64_t, The TSC value at boot (moved by stopped time)}
 * @row{tsc_stopped_at, uint64_t, The TSC value when the system stopped}
 * @endtable
 *
 * @locals
 * @table
 * @row{now, uint64_t, The current TSC value}
 * @row{ticks, uint64_t, The TSC ticks since boot}
 * @row{ns, uint64_t, The time since boot, in nanoseconds}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_JA_SYSTEM_TIME_01}: @p ja_system_time() shall give the
 *   system time in nanoseconds since the start, from the time stamp counter, 0
 *   before the timer is started.
 *   @traced_from{SRQ_JET_TIME_001}
 *   @traces_to{LLRQ_PIT_JA_SYSTEM_TIME_01, LLRQ_PIT_JA_SYSTEM_TIME_02}
 * - @hlrid{HLRQ_PIT_JA_SYSTEM_TIME_02}: @p ja_system_time() shall keep the
 *   system time where it stopped while the debugger holds the module.
 *   @traced_from{SRQ_JET_DBG_013}
 *   @traces_to{LLRQ_PIT_JA_SYSTEM_TIME_03}
 *
 * @llr
 * - @llrid{LLRQ_PIT_JA_SYSTEM_TIME_01}: If @p tsc_freq is 0,
 *   @p ja_system_time() shall return 0 without calling @p read_tsc().
 *   @traced_from{HLRQ_PIT_JA_SYSTEM_TIME_01}
 * - @llrid{LLRQ_PIT_JA_SYSTEM_TIME_02}: If @p tsc_freq is not 0 and
 *   @p time_stopped is false, @p ja_system_time() shall return the nanoseconds
 *   of the result of @p read_tsc() minus @p{tsc_start}: these ticks divided by
 *   @p tsc_freq, times 1000000000, plus the remainder of that division times
 *   1000000000 divided by @p tsc_freq.
 *   @traced_from{HLRQ_PIT_JA_SYSTEM_TIME_01}
 * - @llrid{LLRQ_PIT_JA_SYSTEM_TIME_03}: If @p tsc_freq is not 0 and
 *   @p time_stopped is true, @p ja_system_time() shall return the nanoseconds,
 *   computed in the same way, of @p tsc_stopped_at minus @p tsc_start.
 *   @traced_from{HLRQ_PIT_JA_SYSTEM_TIME_02}
 *
 * @design
 * 1. If @p tsc_freq is equal to @p{0U}: @llrref{LLRQ_PIT_JA_SYSTEM_TIME_01}
 *    1. Return @p 0.
 * 2. Call @p read_tsc(), and store the result in @p now.
 *    @llrref{LLRQ_PIT_JA_SYSTEM_TIME_02}, @llrref{LLRQ_PIT_JA_SYSTEM_TIME_03}
 * 3. If @p time_stopped is true: @llrref{LLRQ_PIT_JA_SYSTEM_TIME_02},
 *    @llrref{LLRQ_PIT_JA_SYSTEM_TIME_03}
 *    1. Set @p now to @p tsc_stopped_at. @llrref{LLRQ_PIT_JA_SYSTEM_TIME_03}
 * 4. Set @p ticks to @p{now - tsc_start}. @llrref{LLRQ_PIT_JA_SYSTEM_TIME_02},
 *    @llrref{LLRQ_PIT_JA_SYSTEM_TIME_03}
 * 5. Set @p ns to
 *    @p{((ticks / tsc_freq) * 1000000000ULL) + (((ticks % tsc_freq) *}
 *    @p{1000000000ULL) / tsc_freq)}. @llrref{LLRQ_PIT_JA_SYSTEM_TIME_02},
 *    @llrref{LLRQ_PIT_JA_SYSTEM_TIME_03}
 * 6. Return @p{(pok_time_t) ns}. @llrref{LLRQ_PIT_JA_SYSTEM_TIME_02},
 *    @llrref{LLRQ_PIT_JA_SYSTEM_TIME_03}
 *
 * @calls
 * - read_tsc()
 */
pok_time_t ja_system_time(void)
{
   if (tsc_freq == 0U) {
      return 0; // Timer is not initialized yet.
   }

   uint64_t now = read_tsc();
#ifdef POK_NEEDS_GDB
   if (time_stopped) {
      now = tsc_stopped_at;
   }
#endif /* POK_NEEDS_GDB */
   uint64_t ticks = now - tsc_start;

   // Split to avoid overflow: (ticks % freq) * 1e9 < freq * 1e9.
   uint64_t ns = ((ticks / tsc_freq) * 1000000000ULL)
      + (((ticks % tsc_freq) * 1000000000ULL) / tsc_freq);

   return (pok_time_t) ns;
}

/**
 * @funcname ja_calendar_time
 *
 * @description
 * Returns the calendar time: a fixed calendar time for the boot (28 November
 * 2016) plus the system time.
 *
 * @return The calendar time, in seconds since 1970.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{base_calendar_time, static time_t, The calendar time at boot}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_JA_CALENDAR_TIME_01}: @p ja_calendar_time() shall give the
 *   calendar time: a fixed date (28 November 2016) plus the system time, in
 *   seconds.
 *   @traced_from{SRQ_JET_TIME_003, SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_JA_CALENDAR_TIME_01}
 *
 * @llr
 * - @llrid{LLRQ_PIT_JA_CALENDAR_TIME_01}: @p ja_calendar_time() shall return
 *   @p base_calendar_time (1480330081) plus the result of @p ja_system_time()
 *   divided by 1000000000.
 *   @traced_from{HLRQ_PIT_JA_CALENDAR_TIME_01}
 *
 * @design
 * 1. Return @p{base_calendar_time + (time_t)(ja_system_time() / 1000000000)}.
 *    @llrref{LLRQ_PIT_JA_CALENDAR_TIME_01}
 *
 * @calls
 * - ja_system_time()
 */
time_t ja_calendar_time(void)
{
   static time_t base_calendar_time = 1480330081; // On 28.11.2016

   return base_calendar_time + (time_t)(ja_system_time() / 1000000000);
}

#ifdef POK_NEEDS_GDB
/**
 * @funcname ja_system_time_stop
 *
 * @description
 * Stops the system time while the GDB server holds the system.
 *
 * @globals
 * @table
 * @row{time_stopped, pok_bool_t, TRUE while the GDB server holds the system}
 * @row{tsc_freq, uint64_t, The TSC frequency (0 before calibration)}
 * @row{tsc_stopped_at, uint64_t, The TSC value when the system stopped}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_JA_SYSTEM_TIME_STOP_01}: @p ja_system_time_stop() shall
 *   stop the system time while the debugger holds the module.
 *   @traced_from{SRQ_JET_DBG_013}
 *   @traces_to{LLRQ_PIT_JA_SYSTEM_TIME_STOP_01}
 *
 * @llr
 * - @llrid{LLRQ_PIT_JA_SYSTEM_TIME_STOP_01}: If and only if @p tsc_freq is not
 *   0 and @p time_stopped is false, @p ja_system_time_stop() shall set
 *   @p tsc_stopped_at to the result of @p read_tsc() and @p time_stopped to
 *   @p{TRUE}.
 *   @traced_from{HLRQ_PIT_JA_SYSTEM_TIME_STOP_01}
 *
 * @design
 * 1. If @p tsc_freq is not equal to @p{0U} and @p time_stopped is false:
 *    @llrref{LLRQ_PIT_JA_SYSTEM_TIME_STOP_01}
 *    1. Call @p read_tsc(), and store the result in @p tsc_stopped_at.
 *    2. Set @p time_stopped to @p{TRUE}.
 *
 * @calls
 * - read_tsc()
 */
void ja_system_time_stop(void)
{
   if ((tsc_freq != 0U) && !time_stopped)
   {
      tsc_stopped_at = read_tsc();
      time_stopped = TRUE;
   }
}

/**
 * @funcname ja_system_time_resume
 *
 * @description
 * Resumes the system time when the GDB server lets the system go on: the
 * time spent stopped doesn't count.
 *
 * @globals
 * @table
 * @row{time_stopped, pok_bool_t, TRUE while the GDB server holds the system}
 * @row{tsc_start, uint64_t, The TSC value at boot (moved by stopped time)}
 * @row{tsc_stopped_at, uint64_t, The TSC value when the system stopped}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_JA_SYSTEM_TIME_RESUME_01}: @p ja_system_time_resume() shall
 *   resume the system time when the debugger lets the module go on, without
 *   counting the time stopped.
 *   @traced_from{SRQ_JET_DBG_013}
 *   @traces_to{LLRQ_PIT_JA_SYSTEM_TIME_RESUME_01}
 *
 * @llr
 * - @llrid{LLRQ_PIT_JA_SYSTEM_TIME_RESUME_01}: If and only if @p time_stopped
 *   is true, @p ja_system_time_resume() shall add the result of @p read_tsc()
 *   minus @p tsc_stopped_at to @p tsc_start and set @p time_stopped to
 *   @p{FALSE}.
 *   @traced_from{HLRQ_PIT_JA_SYSTEM_TIME_RESUME_01}
 *
 * @design
 * 1. If @p time_stopped is true: @llrref{LLRQ_PIT_JA_SYSTEM_TIME_RESUME_01}
 *    1. Add @p{read_tsc() - tsc_stopped_at} to @p tsc_start.
 *    2. Set @p time_stopped to @p{FALSE}.
 *
 * @calls
 * - read_tsc()
 */
void ja_system_time_resume(void)
{
   if (time_stopped)
   {
      tsc_start += read_tsc() - tsc_stopped_at;
      time_stopped = FALSE;
   }
}
#endif /* POK_NEEDS_GDB */
