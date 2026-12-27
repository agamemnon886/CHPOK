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
 * boards/x86-qemu/pit.h to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros of
 * boards/x86_64-qemu/pit.c are moved here.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/x86_64-qemu/pit.h (the board support packages are in kernel/bsps);
 * port B is in include/bsps/x86_64-qemu/dev/i8254.h, shared with the
 * hypervisor.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-12: the macros of the reading of the
 * real-time clock (the start of the Epoch as the default calendar time, the
 * numbers of tries, the places of the registers read, the centuries); it
 * includes <dev/mc146818.h>.
 * Modified by Kirill Brazhnikov, 2026-12-24: the months of days_from_civil()
 * (RTC_FEBRUARY, RTC_MARCH, RTC_MONTHS_PER_YEAR).
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: PIT_ONE_SHOT, PIT_MAX_TICKS and
 * PIT_MAX_DELAY.
 */

#ifndef POK_X86_QEMU_PIT_H
#define POK_X86_QEMU_PIT_H

/* System control port B, which the hypervisor uses too. */
#include <dev/i8254.h>
/* The real-time clock of the PC, which the hypervisor emulates too. */
#include <dev/mc146818.h>

/** @prototypes */
void pok_x86_qemu_timer_init (void);
/** @endprototypes */

/**
 * @macroname OSCILLATOR_RATE
 *
 * @description
 * The oscillation rate of x86 clock: the input frequency of the 8254 PIT,
 * in Hz.
 */
#define OSCILLATOR_RATE 1193180U

/**
 * @macroname PIT_BASE
 *
 * @description
 * The I/O port of the 8254 PIT's channel 0; channel 2 is at PIT_BASE + 2
 * and the mode/command register at PIT_BASE + 3.
 */
#define PIT_BASE 0x40

/**
 * @macroname PIT_ONE_SHOT
 *
 * @description
 * The command for channel 0 of the PIT: mode 0, one interrupt when the count
 * that is written next, with its low byte first, has reached 0. Each new count
 * starts it again.
 */
#define PIT_ONE_SHOT 0x30U

/**
 * @macroname PIT_MAX_TICKS
 *
 * @description
 * The largest count that a channel of the PIT is given: it has 16 bits.
 */
#define PIT_MAX_TICKS 0xffffU

/**
 * @macroname PIT_MAX_DELAY
 *
 * @description
 * The time that the PIT needs for PIT_MAX_TICKS, in ns: 54.9 ms.
 */
#define PIT_MAX_DELAY ((PIT_MAX_TICKS * JET_NS_PER_SEC) / OSCILLATOR_RATE)

/**
 * @name Port B
 * Port 0x61: PIT channel 2 gate (bit 0), speaker (bit 1), channel 2 output
 * (bit 5).
 * @{
 */

/** @} */

/**
 * @macroname CALIBRATION_PIT_TICKS
 *
 * @description
 * Duration of TSC calibration (in PIT ticks, at most 0xffff): 50 ms.
 */
#define CALIBRATION_PIT_TICKS (OSCILLATOR_RATE / 20U)

/**
 * @macroname RTC_DEFAULT_CALENDAR_TIME
 *
 * @description
 * The calendar time at boot when the real-time clock gives no valid date: the
 * start of the Epoch, 1 January 1970, 00:00:00 UTC.
 */
#define RTC_DEFAULT_CALENDAR_TIME 0

/**
 * @macroname RTC_WAIT_TRIES
 *
 * @description
 * The number of times that the kernel reads status register A of the real-time
 * clock, waiting for an update in progress to end, before it gives up.
 */
#define RTC_WAIT_TRIES 10000U

/**
 * @macroname RTC_READ_TRIES
 *
 * @description
 * The number of times that the kernel reads the clock registers twice, until
 * both reads agree, before it gives up.
 */
#define RTC_READ_TRIES 3U

/**
 * @macroname RTC_CLOCK_REGS
 *
 * @description
 * The number of registers of the real-time clock that the kernel reads: the
 * seconds, the minutes, the hours, the day, the month, the year, the century
 * and status register B, in that order.
 */
#define RTC_CLOCK_REGS 8U

/**
 * @macroname RTC_I_SECONDS
 *
 * @description
 * The place of the seconds among the registers read.
 */
#define RTC_I_SECONDS 0U

/**
 * @macroname RTC_I_MINUTES
 *
 * @description
 * The place of the minutes among the registers read.
 */
#define RTC_I_MINUTES 1U

/**
 * @macroname RTC_I_HOURS
 *
 * @description
 * The place of the hours among the registers read.
 */
#define RTC_I_HOURS 2U

/**
 * @macroname RTC_I_DAY
 *
 * @description
 * The place of the day of the month among the registers read.
 */
#define RTC_I_DAY 3U

/**
 * @macroname RTC_I_MONTH
 *
 * @description
 * The place of the month among the registers read.
 */
#define RTC_I_MONTH 4U

/**
 * @macroname RTC_I_YEAR
 *
 * @description
 * The place of the year of the century among the registers read.
 */
#define RTC_I_YEAR 5U

/**
 * @macroname RTC_I_CENTURY
 *
 * @description
 * The place of the century among the registers read.
 */
#define RTC_I_CENTURY 6U

/**
 * @macroname RTC_I_STATUS_B
 *
 * @description
 * The place of status register B among the registers read.
 */
#define RTC_I_STATUS_B 7U

/**
 * @macroname RTC_MIN_CENTURY
 *
 * @description
 * The least century that the kernel takes from the century register.
 */
#define RTC_MIN_CENTURY 19U

/**
 * @macroname RTC_MAX_CENTURY
 *
 * @description
 * The greatest century that the kernel takes from the century register.
 */
#define RTC_MAX_CENTURY 21U

/**
 * @macroname RTC_DEFAULT_CENTURY
 *
 * @description
 * The century that the kernel takes when the century register gives none from
 * @p{RTC_MIN_CENTURY} to @p{RTC_MAX_CENTURY}.
 */
#define RTC_DEFAULT_CENTURY 20U

/**
 * @name Months
 * The months that the conversion of a date to a number of days uses; 1 is
 * January.
 * @{
 */

/**
 * @macroname RTC_FEBRUARY
 *
 * @description
 * February, the last month of a year that is counted from March.
 */
#define RTC_FEBRUARY 2U

/**
 * @macroname RTC_MARCH
 *
 * @description
 * March, the first month of a year that is counted from March, so that the
 * leap day is its last day.
 */
#define RTC_MARCH 3U

/**
 * @macroname RTC_MONTHS_PER_YEAR
 *
 * @description
 * The number of months of a year.
 */
#define RTC_MONTHS_PER_YEAR 12U

/** @} */

#endif /* !__POK_X86_PIT_H_ */

