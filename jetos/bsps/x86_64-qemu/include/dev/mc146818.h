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
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * include/bsps/x86_64-qemu/dev/mc146818.h; the comments name the files by their
 * new places.
 */

/*
 * The real-time clock of the PC (a Motorola MC146818, in the CMOS memory),
 * for the kernel (jetos/bsps/x86_64-qemu), which takes its calendar time
 * from it, and the hypervisor (hypervisor/bsps/x86_64-qemu), which emulates
 * its clock registers for its VMs.
 */

#ifndef JET_DEV_MC146818_H
#define JET_DEV_MC146818_H

/**
 * @macroname RTC_PORT_INDEX
 *
 * @description
 * The I/O port of the index register: the number of the register that the data
 * port reads or writes, with the bit @p{RTC_NMI_DISABLE}.
 */
#define RTC_PORT_INDEX      0x70U

/**
 * @macroname RTC_PORT_DATA
 *
 * @description
 * The I/O port of the data register: the register that the index register
 * names.
 */
#define RTC_PORT_DATA       0x71U

/**
 * @macroname RTC_NMI_DISABLE
 *
 * @description
 * The bit of the index register that disables the non-maskable interrupt; the
 * register number is in the other 7 bits.
 */
#define RTC_NMI_DISABLE     0x80U

/**
 * @macroname RTC_INDEX_MASK
 *
 * @description
 * The bits of the index register that hold the register number.
 */
#define RTC_INDEX_MASK      0x7FU

/**
 * @macroname RTC_REG_SECONDS
 *
 * @description
 * The register of the seconds (0 to 59).
 */
#define RTC_REG_SECONDS     0x00U

/**
 * @macroname RTC_REG_MINUTES
 *
 * @description
 * The register of the minutes (0 to 59).
 */
#define RTC_REG_MINUTES     0x02U

/**
 * @macroname RTC_REG_HOURS
 *
 * @description
 * The register of the hours: 0 to 23, or 1 to 12 with the bit
 * @p{RTC_HOURS_PM} in the 12-hour mode.
 */
#define RTC_REG_HOURS       0x04U

/**
 * @macroname RTC_REG_WEEKDAY
 *
 * @description
 * The register of the day of the week (1 to 7, Sunday 1).
 */
#define RTC_REG_WEEKDAY     0x06U

/**
 * @macroname RTC_REG_DAY
 *
 * @description
 * The register of the day of the month (1 to 31).
 */
#define RTC_REG_DAY         0x07U

/**
 * @macroname RTC_REG_MONTH
 *
 * @description
 * The register of the month (1 to 12).
 */
#define RTC_REG_MONTH       0x08U

/**
 * @macroname RTC_REG_YEAR
 *
 * @description
 * The register of the year of the century (0 to 99).
 */
#define RTC_REG_YEAR        0x09U

/**
 * @macroname RTC_REG_STATUS_A
 *
 * @description
 * The status register A, with the bit @p{RTC_A_UIP}.
 */
#define RTC_REG_STATUS_A    0x0AU

/**
 * @macroname RTC_REG_STATUS_B
 *
 * @description
 * The status register B, with the bits @p{RTC_B_24H} and @p{RTC_B_BINARY}.
 */
#define RTC_REG_STATUS_B    0x0BU

/**
 * @macroname RTC_REG_CENTURY
 *
 * @description
 * The register of the century (20 for the years 2000 to 2099), kept by the PC's
 * firmware and by QEMU.
 */
#define RTC_REG_CENTURY     0x32U

/**
 * @macroname RTC_A_UIP
 *
 * @description
 * The bit of status register A that is set while the clock updates its
 * registers: they may then be inconsistent.
 */
#define RTC_A_UIP           0x80U

/**
 * @macroname RTC_B_24H
 *
 * @description
 * The bit of status register B that selects the 24-hour mode (clear: 12-hour).
 */
#define RTC_B_24H           0x02U

/**
 * @macroname RTC_B_BINARY
 *
 * @description
 * The bit of status register B that selects binary values (clear: BCD).
 */
#define RTC_B_BINARY        0x04U

/**
 * @macroname RTC_HOURS_PM
 *
 * @description
 * The bit of the hours register that marks the afternoon in the 12-hour mode.
 */
#define RTC_HOURS_PM        0x80U

/**
 * @macroname RTC_HOURS_MASK
 *
 * @description
 * The bits of the hours register that hold the hour, without
 * @p{RTC_HOURS_PM}.
 */
#define RTC_HOURS_MASK      0x7FU

#endif /* JET_DEV_MC146818_H */
