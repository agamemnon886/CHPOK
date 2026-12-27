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
 * <uapi/jetos_errno.h>, which is removed. The calendar time at boot is read
 * from the real-time clock of the PC (rtc_register(), rtc_ready(),
 * rtc_read_clock(), rtc_value(), days_from_civil(), rtc_calendar_time()), the
 * start of the Epoch if it gives none (it was the fixed date of 28 November
 * 2016); ja_calendar_time() is renamed ja_boot_calendar_time() and gives that
 * calendar time at boot: the kernel adds the system time to it.
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator; the months of days_from_civil() are named by macros of
 * pit.h; the C17 spelling __asm__ of the keyword asm.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the PIT interrupts once, at the
 * time that ja_timer_set() is given, instead of at a fixed rate.
 */

/**
 * @file
 * The timer of the x86_64 QEMU board: the PIT (8254) interrupts the kernel at
 * the time that ja_timer_set() is given, and the system time is read from the
 * TSC, calibrated against the PIT at boot.
 */


#include <stdbool.h>
#include <errno.h>
#include <libc.h>
#include <core/time.h>
#include <core/sched.h>
#include <ioports.h>

#include "pic.h"

#include "pit.h"

#include <bsp/bsp.h>

#include <asp/entries.h>

/*
 * System time is read from the TSC: the PIT only interrupts when the kernel has
 * something to do.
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

/*
 * The calendar time at boot, in seconds since the Epoch: read from the
 * real-time clock by pok_x86_qemu_timer_init(), or the start of the Epoch.
 */
static time_t base_calendar_time = RTC_DEFAULT_CALENDAR_TIME;
#endif /* POK_NEEDS_GDB */

/**
 * @funcname ja_bsp_process_timer
 *
 * @description
 * The handler of the PIT interrupt (IRQ 0): acknowledges it and lets the
 * kernel see that the time has come.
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
 *   acknowledge the interrupt of the timer and give it to the kernel.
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
   __asm__ volatile ("rdtsc" : "=a" (low), "=d" (high));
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
 * @funcname rtc_register
 *
 * @description
 * Reads a register of the real-time clock: writes its number to the index port
 * and reads the data port.
 *
 * @params
 * @table
 * @row{index, uint8_t, [in] The number of the register.}
 * @endtable
 *
 * @return The value of the register.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_RTC_REGISTER_01}: @p rtc_register() shall return the value
 *   of the register @p index of the real-time clock.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_RTC_REGISTER_01}
 *
 * @llr
 * - @llrid{LLRQ_PIT_RTC_REGISTER_01}: @p rtc_register() shall write @p index to
 *   @p{RTC_PORT_INDEX} with @p outb(), then read @p{RTC_PORT_DATA} once with
 *   @p inb() and return the byte read.
 *   @traced_from{HLRQ_PIT_RTC_REGISTER_01}
 *
 * @design
 * 1. Use the macro @p outb() with the arguments @p{RTC_PORT_INDEX} and
 *    @p index. @llrref{LLRQ_PIT_RTC_REGISTER_01}
 * 2. Use the macro @p inb() with the argument @p{RTC_PORT_DATA}, and return the
 *    result. @llrref{LLRQ_PIT_RTC_REGISTER_01}
 *
 * @calls
 * - x86_outb()
 * - x86_inb()
 */
static uint8_t rtc_register(uint8_t index)
{
   outb(RTC_PORT_INDEX, index);
   return inb(RTC_PORT_DATA);
}

/**
 * @funcname rtc_ready
 *
 * @description
 * Waits until the real-time clock is not updating its registers (the bit
 * @p{RTC_A_UIP} of status register A clear), reading that register at most
 * @p{RTC_WAIT_TRIES} times: an absent clock, which reads as all ones, never
 * gets ready.
 *
 * @return true if the clock is not updating, false if it still was after
 * @p{RTC_WAIT_TRIES} reads.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{tries, uint32_t, The number of reads}
 * @row{ready, bool, Whether the last read had the bit clear}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_RTC_READY_01}: If status register A of the real-time clock
 *   has the bit @p{RTC_A_UIP} clear in one of @p{RTC_WAIT_TRIES} reads,
 *   @p rtc_ready() shall return true.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_RTC_READY_01, LLRQ_PIT_RTC_READY_02}
 * - @hlrid{HLRQ_PIT_RTC_READY_02}: If it has the bit set in @p{RTC_WAIT_TRIES}
 *   reads (an absent clock reads as all ones), @p rtc_ready() shall return
 *   false.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_RTC_READY_01, LLRQ_PIT_RTC_READY_03}
 *
 * @llr
 * - @llrid{LLRQ_PIT_RTC_READY_01}: @p rtc_ready() shall read status register A
 *   with @p rtc_register() while no read has had the bit @p{RTC_A_UIP} clear
 *   and fewer than @p{RTC_WAIT_TRIES} reads were made.
 *   @traced_from{HLRQ_PIT_RTC_READY_01, HLRQ_PIT_RTC_READY_02}
 * - @llrid{LLRQ_PIT_RTC_READY_02}: If a read has the bit @p{RTC_A_UIP} clear,
 *   @p rtc_ready() shall return true after that read.
 *   @traced_from{HLRQ_PIT_RTC_READY_01}
 * - @llrid{LLRQ_PIT_RTC_READY_03}: If @p{RTC_WAIT_TRIES} reads all have the bit
 *   @p{RTC_A_UIP} set, @p rtc_ready() shall return false.
 *   @traced_from{HLRQ_PIT_RTC_READY_02}
 *
 * @design
 * 1. Set @p tries to @p{0U}. @llrref{LLRQ_PIT_RTC_READY_01}
 * 2. Set @p ready to false. @llrref{LLRQ_PIT_RTC_READY_03}
 * 3. While @p ready is false and @p tries is less than @p{RTC_WAIT_TRIES}:
 *    @llrref{LLRQ_PIT_RTC_READY_01}
 *    1. Call @p rtc_register() with the argument @p{RTC_REG_STATUS_A}, and set
 *       @p ready to whether the bit @p{RTC_A_UIP} of the result is clear.
 *       @llrref{LLRQ_PIT_RTC_READY_02}
 *    2. Increment @p tries.
 * 4. Return @p ready. @llrref{LLRQ_PIT_RTC_READY_02},
 *    @llrref{LLRQ_PIT_RTC_READY_03}
 *
 * @calls
 * - rtc_register()
 */
static bool rtc_ready(void)
{
   uint32_t tries = 0U;
   bool ready = false;

   while (!ready && (tries < RTC_WAIT_TRIES)) {
      ready = (rtc_register(RTC_REG_STATUS_A) & RTC_A_UIP) == 0U;
      tries++;
   }
   return ready;
}

/**
 * @funcname rtc_read_clock
 *
 * @description
 * Reads the registers of the real-time clock that give the date and the time:
 * the seconds, the minutes, the hours, the day of the month, the month, the
 * year, the century and status register B, in that order (@p{RTC_I_SECONDS} to
 * @p{RTC_I_STATUS_B}).
 *
 * @params
 * @table
 * @row{regs, uint8_t *, [out] The @p{RTC_CLOCK_REGS} values read.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{index, static const uint8_t[RTC_CLOCK_REGS], The numbers of the
 *   registers, in the order of @p regs}
 * @row{i, uint32_t, The place of a register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_RTC_READ_CLOCK_01}: @p rtc_read_clock() shall store at
 *   @p regs the values of the seconds, the minutes, the hours, the day of the
 *   month, the month, the year, the century and status register B of the
 *   real-time clock, in that order.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_RTC_READ_CLOCK_01}
 *
 * @llr
 * - @llrid{LLRQ_PIT_RTC_READ_CLOCK_01}: For each place i from 0 to
 *   @p{RTC_CLOCK_REGS} minus 1, @p rtc_read_clock() shall store at @p{regs[i]}
 *   the result of @p rtc_register(), called once with @p{index[i]}:
 *   @p{RTC_REG_SECONDS}, @p{RTC_REG_MINUTES}, @p{RTC_REG_HOURS},
 *   @p{RTC_REG_DAY}, @p{RTC_REG_MONTH}, @p{RTC_REG_YEAR}, @p{RTC_REG_CENTURY}
 *   and @p{RTC_REG_STATUS_B}.
 *   @traced_from{HLRQ_PIT_RTC_READ_CLOCK_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p{RTC_CLOCK_REGS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_PIT_RTC_READ_CLOCK_01}
 *    1. Call @p rtc_register() with the argument @p{index[i]}, and store the
 *       result in @p{regs[i]}.
 *
 * @calls
 * - rtc_register()
 */
static void rtc_read_clock(uint8_t *regs)
{
   static const uint8_t index[RTC_CLOCK_REGS] = {
      RTC_REG_SECONDS, RTC_REG_MINUTES, RTC_REG_HOURS, RTC_REG_DAY,
      RTC_REG_MONTH, RTC_REG_YEAR, RTC_REG_CENTURY, RTC_REG_STATUS_B
   };
   uint32_t i;

   for (i = 0U; i < RTC_CLOCK_REGS; i++) {
      regs[i] = rtc_register(index[i]);
   }
}

/**
 * @funcname rtc_value
 *
 * @description
 * Gives the value of a register of the real-time clock: the byte itself in the
 * binary mode, the number that its two BCD digits write in the BCD mode.
 *
 * @params
 * @table
 * @row{raw, uint8_t, [in] The byte of the register.}
 * @row{binary, bool, [in] Whether the clock is in the binary mode.}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_RTC_VALUE_01}: If @p binary is true, @p rtc_value() shall
 *   return @p raw.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_RTC_VALUE_01}
 * - @hlrid{HLRQ_PIT_RTC_VALUE_02}: If @p binary is false, @p rtc_value() shall
 *   return the number that the two BCD digits of @p raw write: the high 4 bits
 *   times 10 plus the low 4 bits.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_RTC_VALUE_02}
 *
 * @llr
 * - @llrid{LLRQ_PIT_RTC_VALUE_01}: If @p binary is true, @p rtc_value() shall
 *   return @p raw.
 *   @traced_from{HLRQ_PIT_RTC_VALUE_01}
 * - @llrid{LLRQ_PIT_RTC_VALUE_02}: If @p binary is false, @p rtc_value() shall
 *   return @p raw shifted right by 4 times 10, plus @p raw AND @p{0x0F}.
 *   @traced_from{HLRQ_PIT_RTC_VALUE_02}
 *
 * @design
 * 1. Set @p value to @p raw. @llrref{LLRQ_PIT_RTC_VALUE_01}
 * 2. If @p binary is false: @llrref{LLRQ_PIT_RTC_VALUE_02}
 *    1. Set @p value to
 *       @p{(((uint32_t) raw >> 4) * 10U) + ((uint32_t) raw & 0x0FU)}.
 * 3. Return @p value. @llrref{LLRQ_PIT_RTC_VALUE_01},
 *    @llrref{LLRQ_PIT_RTC_VALUE_02}
 *
 * @calls
 * None.
 */
static uint32_t rtc_value(uint8_t raw, bool binary)
{
   uint32_t value = raw;

   if (!binary) {
      value = (((uint32_t) raw >> 4) * 10U) + ((uint32_t) raw & 0x0FU);
   }
   return value;
}

/**
 * @funcname days_from_civil
 *
 * @description
 * Gives the number of days from 1 January 1970 to a date of the Gregorian
 * calendar (the algorithm of Howard Hinnant, for the years from 1 on): the year
 * counts from March, so that the leap day ends it, and the days are counted by
 * eras of 400 years.
 *
 * @params
 * @table
 * @row{year, uint32_t, [in] The year, 1 or more.}
 * @row{month, uint32_t, [in] The month, 1 to 12.}
 * @row{day, uint32_t, [in] The day of the month, 1 to 31.}
 * @endtable
 *
 * @return The number of days, negative before 1970.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{y, uint32_t, The year, counted from March}
 * @row{era, uint32_t, The era of 400 years of @p y}
 * @row{yoe, uint32_t, The year of the era, 0 to 399}
 * @row{mp, uint32_t, The month counted from March, 0 to 11}
 * @row{doy, uint32_t, The day of the year from March, 0 to 365}
 * @row{doe, uint32_t, The day of the era, 0 to 146096}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_DAYS_FROM_CIVIL_01}: For a date of the Gregorian calendar
 *   from the year 1 on, @p days_from_civil() shall return the number of days
 *   from 1 January 1970 to that date, negative before it.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_DAYS_FROM_CIVIL_01, LLRQ_PIT_DAYS_FROM_CIVIL_02,
 *     LLRQ_PIT_DAYS_FROM_CIVIL_03}
 *
 * @llr
 * - @llrid{LLRQ_PIT_DAYS_FROM_CIVIL_01}: If @p month is @p{RTC_FEBRUARY} or
 *   less, @p days_from_civil() shall count from the year before (@p y is
 *   @p year minus 1) and from the month @p month plus @p{RTC_MONTHS_PER_YEAR}
 *   minus @p{RTC_MARCH} (@p mp).
 *   @traced_from{HLRQ_PIT_DAYS_FROM_CIVIL_01}
 * - @llrid{LLRQ_PIT_DAYS_FROM_CIVIL_02}: If @p month is more than
 *   @p{RTC_FEBRUARY}, @p days_from_civil() shall count from @p year (@p y) and
 *   from the month @p month minus @p{RTC_MARCH} (@p mp).
 *   @traced_from{HLRQ_PIT_DAYS_FROM_CIVIL_01}
 * - @llrid{LLRQ_PIT_DAYS_FROM_CIVIL_03}: @p days_from_civil() shall return
 *   @p era times 146097 plus @p doe minus 719468, where @p era is @p y divided
 *   by 400, @p yoe is @p y minus @p era times 400, @p doy is (153 times @p mp
 *   plus 2) divided by 5 plus @p day minus 1, and @p doe is @p yoe times 365
 *   plus @p yoe divided by 4 plus @p doy minus @p yoe divided by 100.
 *   @traced_from{HLRQ_PIT_DAYS_FROM_CIVIL_01}
 *
 * @design
 * 1. If @p month is less than or equal to @p{RTC_FEBRUARY}:
 *    @llrref{LLRQ_PIT_DAYS_FROM_CIVIL_01}
 *    1. Set @p y to @p{year - 1U}.
 *    2. Set @p mp to @p{(month + RTC_MONTHS_PER_YEAR) - RTC_MARCH}.
 * 2. Otherwise: @llrref{LLRQ_PIT_DAYS_FROM_CIVIL_02}
 *    1. Set @p y to @p year.
 *    2. Set @p mp to @p{month - RTC_MARCH}.
 * 3. Set @p era to @p{y / 400U}. @llrref{LLRQ_PIT_DAYS_FROM_CIVIL_03}
 * 4. Set @p yoe to @p{y - (era * 400U)}. @llrref{LLRQ_PIT_DAYS_FROM_CIVIL_03}
 * 5. Set @p doy to @p{((((153U * mp) + 2U) / 5U) + day) - 1U}.
 *    @llrref{LLRQ_PIT_DAYS_FROM_CIVIL_03}
 * 6. Set @p doe to @p{(((yoe * 365U) + (yoe / 4U)) + doy) - (yoe / 100U)}.
 *    @llrref{LLRQ_PIT_DAYS_FROM_CIVIL_03}
 * 7. Return @p{(((int64_t) era * 146097) + (int64_t) doe) - 719468}.
 *    @llrref{LLRQ_PIT_DAYS_FROM_CIVIL_03}
 *
 * @calls
 * None.
 */
static int64_t days_from_civil(uint32_t year, uint32_t month, uint32_t day)
{
   uint32_t y;
   uint32_t mp;

   if (month <= RTC_FEBRUARY) {
      y = year - 1U;
      mp = (month + RTC_MONTHS_PER_YEAR) - RTC_MARCH;
   } else {
      y = year;
      mp = month - RTC_MARCH;
   }

   uint32_t era = y / 400U;
   uint32_t yoe = y - (era * 400U);
   uint32_t doy = ((((153U * mp) + 2U) / 5U) + day) - 1U;
   uint32_t doe = (((yoe * 365U) + (yoe / 4U)) + doy) - (yoe / 100U);

   return (((int64_t) era * 146097) + (int64_t) doe) - 719468;
}

/**
 * @funcname rtc_calendar_time
 *
 * @description
 * Reads the calendar time from the real-time clock: reads its clock registers
 * twice, after the end of any update, until both reads agree (at most
 * @p{RTC_READ_TRIES} times), decodes them in the mode of the clock (BCD or
 * binary, 12 or 24 hours), checks the date and converts it to seconds since the
 * Epoch. The century register gives the century, @p{RTC_DEFAULT_CENTURY} if it
 * gives none from @p{RTC_MIN_CENTURY} to @p{RTC_MAX_CENTURY}.
 *
 * @params
 * @table
 * @row{t, time_t *, [out] Where the calendar time is stored, left as it is if
 *   the clock gives none.}
 * @endtable
 *
 * @return true if the calendar time is stored, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{first, uint8_t[RTC_CLOCK_REGS], The first read}
 * @row{second, uint8_t[RTC_CLOCK_REGS], The second read}
 * @row{tries, uint32_t, The number of attempts}
 * @row{hour, uint32_t, The hour, 0 to 23}
 * @row{century, uint32_t, The century}
 * @row{year, uint32_t, The year of the century}
 * @row{month, uint32_t, The month}
 * @row{day, uint32_t, The day of the month}
 * @row{minute, uint32_t, The minutes}
 * @row{sec, uint32_t, The seconds}
 * @row{clock_secs, uint32_t, The seconds of the day}
 * @row{stable, bool, Whether two reads agreed}
 * @row{binary, bool, Whether the clock is in the binary mode}
 * @row{valid, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_RTC_CALENDAR_TIME_01}: If two reads of the clock registers
 *   of the real-time clock, each after the end of any update, agree within
 *   @p{RTC_READ_TRIES} attempts and give a valid date and time (the seconds and
 *   the minutes less than 60, the hour less than 24, the day from 1 to 31, the
 *   month from 1 to 12 and the year of the century less than 100),
 *   @p rtc_calendar_time() shall store at @p t the calendar time that they
 *   give, in seconds since the Epoch (UTC), and return true.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_RTC_CALENDAR_TIME_01, LLRQ_PIT_RTC_CALENDAR_TIME_03,
 *     LLRQ_PIT_RTC_CALENDAR_TIME_04, LLRQ_PIT_RTC_CALENDAR_TIME_05,
 *     LLRQ_PIT_RTC_CALENDAR_TIME_06, LLRQ_PIT_RTC_CALENDAR_TIME_07,
 *     LLRQ_PIT_RTC_CALENDAR_TIME_08}
 * - @hlrid{HLRQ_PIT_RTC_CALENDAR_TIME_02}: If two reads agree but give a value
 *   out of its range, @p rtc_calendar_time() shall leave the value at @p t as
 *   it is and return false.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_RTC_CALENDAR_TIME_01, LLRQ_PIT_RTC_CALENDAR_TIME_03,
 *     LLRQ_PIT_RTC_CALENDAR_TIME_09}
 * - @hlrid{HLRQ_PIT_RTC_CALENDAR_TIME_03}: If no two reads agree within
 *   @p{RTC_READ_TRIES} attempts, or the clock never ends an update (as an
 *   absent clock, which reads as all ones), @p rtc_calendar_time() shall leave
 *   the value at @p t as it is and return false.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_RTC_CALENDAR_TIME_01, LLRQ_PIT_RTC_CALENDAR_TIME_02}
 *
 * @llr
 * - @llrid{LLRQ_PIT_RTC_CALENDAR_TIME_01}: @p rtc_calendar_time() shall repeat,
 *   while no two reads agreed and fewer than @p{RTC_READ_TRIES} attempts were
 *   made: if @p rtc_ready() returns true, call @p rtc_read_clock() for @p first
 *   and then for @p second, and take them as agreeing if @p memcmp() finds
 *   their @p{RTC_CLOCK_REGS} bytes equal.
 *   @traced_from{HLRQ_PIT_RTC_CALENDAR_TIME_01, HLRQ_PIT_RTC_CALENDAR_TIME_02,
 *     HLRQ_PIT_RTC_CALENDAR_TIME_03}
 * - @llrid{LLRQ_PIT_RTC_CALENDAR_TIME_02}: If no two reads agreed,
 *   @p rtc_calendar_time() shall return false without writing at @p t.
 *   @traced_from{HLRQ_PIT_RTC_CALENDAR_TIME_03}
 * - @llrid{LLRQ_PIT_RTC_CALENDAR_TIME_03}: If two reads agreed,
 *   @p rtc_calendar_time() shall decode the seconds, the minutes, the day, the
 *   month, the year and the century of @p second with @p rtc_value(), in the
 *   binary mode if the bit @p{RTC_B_BINARY} of its status register B is set,
 *   and the hour from its hours register AND @p{RTC_HOURS_MASK}.
 *   @traced_from{HLRQ_PIT_RTC_CALENDAR_TIME_01, HLRQ_PIT_RTC_CALENDAR_TIME_02}
 * - @llrid{LLRQ_PIT_RTC_CALENDAR_TIME_04}: If the bit @p{RTC_B_24H} of status
 *   register B is clear and the bit @p{RTC_HOURS_PM} of the hours register is
 *   clear, @p rtc_calendar_time() shall take the hour modulo 12.
 *   @traced_from{HLRQ_PIT_RTC_CALENDAR_TIME_01}
 * - @llrid{LLRQ_PIT_RTC_CALENDAR_TIME_05}: If the bit @p{RTC_B_24H} of status
 *   register B is clear and the bit @p{RTC_HOURS_PM} of the hours register is
 *   set, @p rtc_calendar_time() shall take the hour modulo 12 plus 12.
 *   @traced_from{HLRQ_PIT_RTC_CALENDAR_TIME_01}
 * - @llrid{LLRQ_PIT_RTC_CALENDAR_TIME_06}: If the bit @p{RTC_B_24H} of status
 *   register B is set, @p rtc_calendar_time() shall take the hour as decoded.
 *   @traced_from{HLRQ_PIT_RTC_CALENDAR_TIME_01}
 * - @llrid{LLRQ_PIT_RTC_CALENDAR_TIME_07}: If the century decoded is less than
 *   @p{RTC_MIN_CENTURY} or greater than @p{RTC_MAX_CENTURY},
 *   @p rtc_calendar_time() shall take @p{RTC_DEFAULT_CENTURY} as the century.
 *   @traced_from{HLRQ_PIT_RTC_CALENDAR_TIME_01}
 * - @llrid{LLRQ_PIT_RTC_CALENDAR_TIME_08}: If the values are in their ranges
 *   (the seconds and the minutes less than 60, the hour less than 24, the day
 *   from 1 to 31, the month from 1 to 12 and the year of the century less than
 *   100), @p rtc_calendar_time() shall store at @p t the result of
 *   @p days_from_civil() for the century times 100 plus the year, the month and
 *   the day, times 86400, plus the hour times 3600, the minutes times 60 and
 *   the seconds, and return true.
 *   @traced_from{HLRQ_PIT_RTC_CALENDAR_TIME_01}
 * - @llrid{LLRQ_PIT_RTC_CALENDAR_TIME_09}: If a value is out of its range,
 *   @p rtc_calendar_time() shall return false without writing at @p t.
 *   @traced_from{HLRQ_PIT_RTC_CALENDAR_TIME_02}
 *
 * @design
 * 1. Set @p tries to @p{0U}. @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_01}
 * 2. Set @p stable to false. @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_01},
 *    @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_02}
 * 3. Set @p valid to false. @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_02},
 *    @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_09}
 * 4. While @p stable is false and @p tries is less than @p{RTC_READ_TRIES}:
 *    @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_01}
 *    1. If the result of @p rtc_ready() is true:
 *       1. Call @p rtc_read_clock() with the argument @p first.
 *       2. Call @p rtc_read_clock() with the argument @p second.
 *       3. Call @p memcmp() with the arguments @p first, @p second and
 *          @p{sizeof(first)}, and set @p stable to whether the result is 0.
 *    2. Increment @p tries.
 * 5. If @p stable is true: @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_02},
 *    @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_03}
 *    1. Set @p binary to whether the bit @p{RTC_B_BINARY} of
 *       @p{second[RTC_I_STATUS_B]} is set.
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_03}
 *    2. Call @p rtc_value() with the arguments @p{second[RTC_I_SECONDS]} and
 *       @p binary, and store the result in @p sec.
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_03}
 *    3. Call @p rtc_value() with the arguments @p{second[RTC_I_MINUTES]} and
 *       @p binary, and store the result in @p minute.
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_03}
 *    4. Call @p rtc_value() with the arguments
 *       @p{second[RTC_I_HOURS] & RTC_HOURS_MASK} and @p binary, and store the
 *       result in @p hour. @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_03}
 *    5. If the bit @p{RTC_B_24H} of @p{second[RTC_I_STATUS_B]} is clear:
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_04},
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_05},
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_06}
 *       1. Set @p hour to @p{hour % 12U}.
 *          @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_04},
 *          @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_05}
 *       2. If the bit @p{RTC_HOURS_PM} of @p{second[RTC_I_HOURS]} is set:
 *          @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_05}
 *          1. Add @p{12U} to @p hour.
 *    6. Call @p rtc_value() with the arguments @p{second[RTC_I_DAY]} and
 *       @p binary, and store the result in @p day.
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_03}
 *    7. Call @p rtc_value() with the arguments @p{second[RTC_I_MONTH]} and
 *       @p binary, and store the result in @p month.
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_03}
 *    8. Call @p rtc_value() with the arguments @p{second[RTC_I_YEAR]} and
 *       @p binary, and store the result in @p year.
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_03}
 *    9. Call @p rtc_value() with the arguments @p{second[RTC_I_CENTURY]} and
 *       @p binary, and store the result in @p century.
 *       @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_03}
 *    10. If @p century is less than @p{RTC_MIN_CENTURY} or @p century is
 *        greater than @p{RTC_MAX_CENTURY}:
 *        @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_07}
 *        1. Set @p century to @p{RTC_DEFAULT_CENTURY}.
 *    11. Set @p valid to whether @p sec and @p minute are less than @p{60U},
 *        @p hour is less than @p{24U}, @p day is from @p{1U} to @p{31U},
 *        @p month is from @p{1U} to @p{12U} and @p year is less than @p{100U}.
 *        @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_08},
 *        @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_09}
 *    12. If @p valid is true: @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_08}
 *        1. Set @p clock_secs to @p{(hour * 3600U) + (minute * 60U) + sec}.
 *        2. Call @p days_from_civil() with the arguments
 *           @p{(century * 100U) + year}, @p month and @p day, and set @p{*t} to
 *           the result times @p 86400 plus @p clock_secs, as @p{time_t}.
 * 6. Return @p valid. @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_02},
 *    @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_08},
 *    @llrref{LLRQ_PIT_RTC_CALENDAR_TIME_09}
 *
 * @calls
 * - rtc_ready()
 * - rtc_read_clock()
 * - memcmp()
 * - rtc_value()
 * - days_from_civil()
 */
static bool rtc_calendar_time(time_t *t)
{
   uint8_t first[RTC_CLOCK_REGS];
   uint8_t second[RTC_CLOCK_REGS];
   uint32_t tries = 0U;
   uint32_t hour;
   uint32_t century;
   uint32_t year;
   uint32_t month;
   uint32_t day;
   uint32_t minute;
   uint32_t sec;
   uint32_t clock_secs;
   bool stable = false;
   bool binary;
   bool valid = false;

   while (!stable && (tries < RTC_READ_TRIES)) {
      if (rtc_ready()) {
         rtc_read_clock(first);
         rtc_read_clock(second);
         stable = memcmp(first, second, sizeof(first)) == 0;
      }
      tries++;
   }
   if (stable) {
      binary = (second[RTC_I_STATUS_B] & RTC_B_BINARY) != 0U;
      sec = rtc_value(second[RTC_I_SECONDS], binary);
      minute = rtc_value(second[RTC_I_MINUTES], binary);
      hour = rtc_value(second[RTC_I_HOURS] & RTC_HOURS_MASK, binary);
      if ((second[RTC_I_STATUS_B] & RTC_B_24H) == 0U) {
         hour = hour % 12U;
         if ((second[RTC_I_HOURS] & RTC_HOURS_PM) != 0U) {
            hour += 12U;
         }
      }
      day = rtc_value(second[RTC_I_DAY], binary);
      month = rtc_value(second[RTC_I_MONTH], binary);
      year = rtc_value(second[RTC_I_YEAR], binary);
      century = rtc_value(second[RTC_I_CENTURY], binary);
      if ((century < RTC_MIN_CENTURY) || (century > RTC_MAX_CENTURY)) {
         century = RTC_DEFAULT_CENTURY;
      }
      valid = (sec < 60U) && (minute < 60U) && (hour < 24U)
         && (day >= 1U) && (day <= 31U) && (month >= 1U) && (month <= 12U)
         && (year < 100U);
      if (valid) {
         clock_secs = (hour * 3600U) + (minute * 60U) + sec;
         *t = (time_t) ((days_from_civil((century * 100U) + year, month, day)
                         * 86400) + (int64_t) clock_secs);
      }
   }
   return valid;
}

/**
 * @funcname pok_x86_qemu_timer_init
 *
 * @description
 * Initializes the system time, the calendar time and the timer interrupt:
 * calibrates the TSC, takes the boot time from it, reads the calendar time
 * from the real-time clock (the start of the Epoch if it gives none) and
 * prepares PIT channel 0 for ja_timer_set(). Called by ja_bsp_init().
 *
 * @globals
 * @table
 * @row{tsc_freq, uint64_t, The TSC frequency, in ticks per second}
 * @row{tsc_start, uint64_t, The TSC value at boot}
 * @row{base_calendar_time, time_t, The calendar time at boot}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}: @p pok_x86_qemu_timer_init()
 *   shall start the system time at boot, and prepare the timer for interrupts
 *   that come once, without an interrupt so far.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_BSP_002}
 *   @traces_to{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * - @hlrid{HLRQ_PIT_POK_X86_QEMU_TIMER_INIT_02}: @p pok_x86_qemu_timer_init()
 *   shall take as the calendar time at boot the calendar time of the real-time
 *   clock if it gives a valid one, and the start of the Epoch
 *   (@p{RTC_DEFAULT_CALENDAR_TIME}, 0) if it does not.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}: @p pok_x86_qemu_timer_init()
 *   shall set @p tsc_freq to the result of @p calibrate_tsc() and then
 *   @p tsc_start to the result of @p read_tsc(), write with @p outb()
 *   @p{PIT_ONE_SHOT} to @p{PIT_BASE + 3}, and call @p pok_pic_unmask() once
 *   with @p{PIT_IRQ}.
 *   @traced_from{HLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * - @llrid{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_02}: After setting @p tsc_start,
 *   @p pok_x86_qemu_timer_init() shall call @p rtc_calendar_time() once with
 *   the address of @p{base_calendar_time}, which keeps
 *   @p{RTC_DEFAULT_CALENDAR_TIME} if it stores nothing.
 *   @traced_from{HLRQ_PIT_POK_X86_QEMU_TIMER_INIT_02}
 *
 * @design
 * 1. Call @p calibrate_tsc(), and store the result in @p tsc_freq.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * 2. Call @p read_tsc(), and store the result in @p tsc_start.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * 3. Call @p rtc_calendar_time() with the address of
 *    @p{base_calendar_time}, and discard the result.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_02}
 * 4. Use the macro @p{outb (PIT_BASE + 3, PIT_ONE_SHOT)}.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 * 5. Call @p pok_pic_unmask() with the argument @p{PIT_IRQ}.
 *    @llrref{LLRQ_PIT_POK_X86_QEMU_TIMER_INIT_01}
 *
 * @calls
 * - calibrate_tsc()
 * - read_tsc()
 * - rtc_calendar_time()
 * - x86_outb()
 * - pok_pic_unmask()
 */
void pok_x86_qemu_timer_init(void)
{
   tsc_freq = calibrate_tsc();
   tsc_start = read_tsc();
   (void) rtc_calendar_time(&base_calendar_time);

   // No count yet: the first interrupt is that of ja_timer_set().
   outb (PIT_BASE + 3, PIT_ONE_SHOT);

   (void) pok_pic_unmask (PIT_IRQ);
}

/**
 * @funcname ja_timer_set
 *
 * @description
 * Lets the PIT interrupt once, at a system time or as soon as possible after
 * it. The PIT counts at most PIT_MAX_TICKS: if the time is farther away, the
 * interrupt comes earlier, and the kernel sets the timer again. Called with
 * interrupts disabled.
 *
 * @params
 * @table
 * @row{time, pok_time_t, [in] The system time.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{now, pok_time_t, The current system time}
 * @row{count, uint64_t, The count for the PIT}
 * @row{delay, uint64_t, The time until the interrupt, in ns}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_JA_TIMER_SET_01}: If the system time @p time is to come
 *   within 54.9 ms, @p ja_timer_set() shall let the timer interrupt once at
 *   this time, not before it and at most one period of the 8254 timer (0.84 us)
 *   after it.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_BSP_002}
 *   @traces_to{LLRQ_PIT_JA_TIMER_SET_01, LLRQ_PIT_JA_TIMER_SET_04}
 * - @hlrid{HLRQ_PIT_JA_TIMER_SET_02}: If the system time @p time is farther
 *   away, @p ja_timer_set() shall let the timer interrupt once in 54.9 ms.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_BSP_002}
 *   @traces_to{LLRQ_PIT_JA_TIMER_SET_02, LLRQ_PIT_JA_TIMER_SET_04}
 * - @hlrid{HLRQ_PIT_JA_TIMER_SET_03}: If the system time @p time has come
 *   already, @p ja_timer_set() shall let the timer interrupt once, at once.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_BSP_002}
 *   @traces_to{LLRQ_PIT_JA_TIMER_SET_03, LLRQ_PIT_JA_TIMER_SET_04}
 *
 * @llr
 * - @llrid{LLRQ_PIT_JA_TIMER_SET_01}: If @p time is greater than the result of
 *   @p ja_system_time() and their difference is less than @p{PIT_MAX_DELAY},
 *   the count shall be the difference times @p{OSCILLATOR_RATE} divided by
 *   @p{JET_NS_PER_SEC}, plus 1.
 *   @traced_from{HLRQ_PIT_JA_TIMER_SET_01}
 * - @llrid{LLRQ_PIT_JA_TIMER_SET_02}: If @p time is greater than the result of
 *   @p ja_system_time() and their difference is @p{PIT_MAX_DELAY} or more, the
 *   count shall be @p{PIT_MAX_TICKS}.
 *   @traced_from{HLRQ_PIT_JA_TIMER_SET_02}
 * - @llrid{LLRQ_PIT_JA_TIMER_SET_03}: If @p time is not greater than the result
 *   of @p ja_system_time(), the count shall be 1.
 *   @traced_from{HLRQ_PIT_JA_TIMER_SET_03}
 * - @llrid{LLRQ_PIT_JA_TIMER_SET_04}: @p ja_timer_set() shall write with
 *   @p outb() the low byte and then the high byte of the count to
 *   @p{PIT_BASE}.
 *   @traced_from{HLRQ_PIT_JA_TIMER_SET_01, HLRQ_PIT_JA_TIMER_SET_02,
 *     HLRQ_PIT_JA_TIMER_SET_03}
 *
 * @design
 * 1. Call @p ja_system_time(), and store the result in @p now.
 *    @llrref{LLRQ_PIT_JA_TIMER_SET_01}, @llrref{LLRQ_PIT_JA_TIMER_SET_02},
 *    @llrref{LLRQ_PIT_JA_TIMER_SET_03}
 * 2. Set @p count to @p{1U}. @llrref{LLRQ_PIT_JA_TIMER_SET_03}
 * 3. If @p time is greater than @p{now}: @llrref{LLRQ_PIT_JA_TIMER_SET_01},
 *    @llrref{LLRQ_PIT_JA_TIMER_SET_02}
 *    1. Set @p delay to @p{(uint64_t) time - (uint64_t) now}.
 *    2. If @p delay is greater than or equal to @p{PIT_MAX_DELAY}:
 *       @llrref{LLRQ_PIT_JA_TIMER_SET_02}
 *       1. Set @p count to @p{PIT_MAX_TICKS}.
 *    3. Otherwise: @llrref{LLRQ_PIT_JA_TIMER_SET_01}
 *       1. Set @p count to
 *          @p{((delay * OSCILLATOR_RATE) / JET_NS_PER_SEC) + 1U}.
 * 4. Use the macro @p{outb (PIT_BASE, count & 0xffU)}.
 *    @llrref{LLRQ_PIT_JA_TIMER_SET_04}
 * 5. Use the macro @p{outb (PIT_BASE, (count >> 8) & 0xffU)}.
 *    @llrref{LLRQ_PIT_JA_TIMER_SET_04}
 *
 * @calls
 * - ja_system_time()
 * - x86_outb()
 */
void ja_timer_set(pok_time_t time)
{
   pok_time_t now = ja_system_time();
   uint64_t count = 1U;

   if (time > now) {
      uint64_t delay = (uint64_t) time - (uint64_t) now;

      if (delay >= PIT_MAX_DELAY) {
         count = PIT_MAX_TICKS;
      } else {
         // Rounded up: the interrupt doesn't come before the time.
         count = ((delay * OSCILLATOR_RATE) / JET_NS_PER_SEC) + 1U;
      }
   }

   outb (PIT_BASE, count & 0xffU);
   outb (PIT_BASE, (count >> 8) & 0xffU);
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
 * @funcname ja_boot_calendar_time
 *
 * @description
 * Returns the calendar time at boot: read from the real-time clock, or the
 * start of the Epoch if it gave none.
 *
 * @return The calendar time at boot, in seconds since the Epoch.
 *
 * @globals
 * @table
 * @row{base_calendar_time, time_t, The calendar time at boot}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PIT_JA_BOOT_CALENDAR_TIME_01}: @p ja_boot_calendar_time()
 *   shall give the calendar time at boot, in seconds since the Epoch: that of
 *   the real-time clock, or the start of the Epoch if it gave none.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_PIT_JA_BOOT_CALENDAR_TIME_01}
 *
 * @llr
 * - @llrid{LLRQ_PIT_JA_BOOT_CALENDAR_TIME_01}: @p ja_boot_calendar_time() shall
 *   return @p{base_calendar_time}.
 *   @traced_from{HLRQ_PIT_JA_BOOT_CALENDAR_TIME_01}
 *
 * @design
 * 1. Return @p{base_calendar_time}.
 *    @llrref{LLRQ_PIT_JA_BOOT_CALENDAR_TIME_01}
 *
 * @calls
 * None.
 */
time_t ja_boot_calendar_time(void)
{
   return base_calendar_time;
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
