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
 */

/*
 * The virtual real-time clock of a VM on x86_64, an MC146818 at the ports 0x70
 * (index) and 0x71 (data): its clock registers give the time of the host, read
 * from the real-time clock of the host at each access; its other registers read
 * as zero and the writes to its data port change nothing, so a VM can neither
 * set the time of the host nor read the rest of its CMOS memory.
 */

/**
 * @file
 * Virtual real-time clock (MC146818, ports 0x70-0x71) of a VM.
 */

#include <stdbool.h>
#include <stdint.h>
#include <cpu/io.h>
#include <dev/mc146818.h>
#include <arch/internal.h>

/*
 * MISRA C:2025 Dir 1.2 deviation (this file): the lock of the real-time
 * clock of the host uses the GNU atomic builtins __atomic_test_and_set()
 * and __atomic_clear(), so that the CPUs of the hypervisor access its
 * index and data ports one at a time.
 */

/*
 * The lock of the real-time clock of the host: true while a CPU accesses
 * its index and data ports.
 */
static bool host_rtc_lock;

/**
 * @funcname host_lock
 *
 * @description
 * Takes the lock of the real-time clock of the host, waiting while another CPU
 * holds it: its index and data ports must be accessed by one CPU at a time.
 *
 * @globals
 * @table
 * @row{host_rtc_lock, bool, Whether a CPU holds the lock}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VRTC_HOST_LOCK_01}: @p host_lock() shall return when the
 *   calling CPU holds the lock of the real-time clock of the host, after any
 *   other CPU that held it has released it.
 *   @traced_from{SRQ_HV_TMR_008}
 *   @traces_to{LLRQ_VRTC_HOST_LOCK_01}
 *
 * @llr
 * - @llrid{LLRQ_VRTC_HOST_LOCK_01}: @p host_lock() shall call
 *   @p{__atomic_test_and_set()} with the address of @p{host_rtc_lock} and
 *   @p{__ATOMIC_ACQUIRE} until it returns false.
 *   @traced_from{HLRQ_VRTC_HOST_LOCK_01}
 *
 * @design
 * 1. While @p{__atomic_test_and_set(&host_rtc_lock, __ATOMIC_ACQUIRE)} is true:
 *    @llrref{LLRQ_VRTC_HOST_LOCK_01}
 *
 * @calls
 * - `__atomic_test_and_set()`
 */
static void host_lock(void)
{
    while (__atomic_test_and_set(&host_rtc_lock, __ATOMIC_ACQUIRE)) {
        // Another CPU reads the clock of the host.
    }
}

/**
 * @funcname host_unlock
 *
 * @description
 * Releases the lock of the real-time clock of the host.
 *
 * @globals
 * @table
 * @row{host_rtc_lock, bool, Whether a CPU holds the lock}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VRTC_HOST_UNLOCK_01}: @p host_unlock() shall release the lock
 *   of the real-time clock of the host that the calling CPU holds.
 *   @traced_from{SRQ_HV_TMR_008}
 *   @traces_to{LLRQ_VRTC_HOST_UNLOCK_01}
 *
 * @llr
 * - @llrid{LLRQ_VRTC_HOST_UNLOCK_01}: @p host_unlock() shall call
 *   @p{__atomic_clear()} once with the address of @p{host_rtc_lock} and
 *   @p{__ATOMIC_RELEASE}.
 *   @traced_from{HLRQ_VRTC_HOST_UNLOCK_01}
 *
 * @design
 * 1. Call @p{__atomic_clear()} with the arguments @p{&host_rtc_lock} and
 *    @p{__ATOMIC_RELEASE}. @llrref{LLRQ_VRTC_HOST_UNLOCK_01}
 *
 * @calls
 * - `__atomic_clear()`
 */
static void host_unlock(void)
{
    __atomic_clear(&host_rtc_lock, __ATOMIC_RELEASE);
}

/**
 * @funcname host_register
 *
 * @description
 * Reads a register of the real-time clock of the host: writes its number to the
 * index port and reads the data port, under the lock of the clock.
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
 * @table
 * @row{value, uint8_t, The value read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VRTC_HOST_REGISTER_01}: @p host_register() shall return the
 *   value of the register @p index of the real-time clock of the host, read
 *   while no other CPU accesses that clock.
 *   @traced_from{SRQ_HV_TMR_008}
 *   @traces_to{LLRQ_VRTC_HOST_REGISTER_01}
 *
 * @llr
 * - @llrid{LLRQ_VRTC_HOST_REGISTER_01}: @p host_register() shall call
 *   @p host_lock() once, then @p x86_outb() once with @p{RTC_PORT_INDEX} and
 *   @p index, then @p x86_inb() once with @p{RTC_PORT_DATA}, then
 *   @p host_unlock() once, and return the byte that @p x86_inb() returned.
 *   @traced_from{HLRQ_VRTC_HOST_REGISTER_01}
 *
 * @design
 * 1. Call @p host_lock(). @llrref{LLRQ_VRTC_HOST_REGISTER_01}
 * 2. Call @p x86_outb() with the arguments @p{RTC_PORT_INDEX} and @p index.
 *    @llrref{LLRQ_VRTC_HOST_REGISTER_01}
 * 3. Call @p x86_inb() with the argument @p{RTC_PORT_DATA}, and store the
 *    result in @p value. @llrref{LLRQ_VRTC_HOST_REGISTER_01}
 * 4. Call @p host_unlock(). @llrref{LLRQ_VRTC_HOST_REGISTER_01}
 * 5. Return @p value. @llrref{LLRQ_VRTC_HOST_REGISTER_01}
 *
 * @calls
 * - host_lock()
 * - x86_outb()
 * - x86_inb()
 * - host_unlock()
 */
static uint8_t host_register(uint8_t index)
{
    uint8_t value;

    host_lock();
    x86_outb(RTC_PORT_INDEX, index);
    value = x86_inb(RTC_PORT_DATA);
    host_unlock();
    return value;
}

/**
 * @funcname clock_register
 *
 * @description
 * Tells whether a register of the real-time clock is one of the registers of
 * its clock that the virtual clock gives: the seconds, the minutes, the hours,
 * the day of the week, the day of the month, the month, the year, the status
 * registers A and B or the century.
 *
 * @params
 * @table
 * @row{index, uint8_t, [in] The number of the register.}
 * @endtable
 *
 * @return true for a register of the clock, false for another one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VRTC_CLOCK_REGISTER_01}: If @p index is @p{RTC_REG_SECONDS},
 *   @p{RTC_REG_MINUTES}, @p{RTC_REG_HOURS}, @p{RTC_REG_WEEKDAY},
 *   @p{RTC_REG_DAY}, @p{RTC_REG_MONTH}, @p{RTC_REG_YEAR}, @p{RTC_REG_STATUS_A},
 *   @p{RTC_REG_STATUS_B} or @p{RTC_REG_CENTURY}, @p clock_register() shall
 *   return true.
 *   @traced_from{SRQ_HV_TMR_008}
 *   @traces_to{LLRQ_VRTC_CLOCK_REGISTER_01}
 * - @hlrid{HLRQ_VRTC_CLOCK_REGISTER_02}: If @p index is another register,
 *   @p clock_register() shall return false.
 *   @traced_from{SRQ_HV_TMR_009}
 *   @traces_to{LLRQ_VRTC_CLOCK_REGISTER_02}
 *
 * @llr
 * - @llrid{LLRQ_VRTC_CLOCK_REGISTER_01}: If @p index is @p{RTC_REG_SECONDS},
 *   @p{RTC_REG_MINUTES}, @p{RTC_REG_HOURS}, @p{RTC_REG_WEEKDAY},
 *   @p{RTC_REG_DAY}, @p{RTC_REG_MONTH}, @p{RTC_REG_YEAR}, @p{RTC_REG_STATUS_A},
 *   @p{RTC_REG_STATUS_B} or @p{RTC_REG_CENTURY}, @p clock_register() shall
 *   return true.
 *   @traced_from{HLRQ_VRTC_CLOCK_REGISTER_01}
 * - @llrid{LLRQ_VRTC_CLOCK_REGISTER_02}: If @p index is none of these,
 *   @p clock_register() shall return false.
 *   @traced_from{HLRQ_VRTC_CLOCK_REGISTER_02}
 *
 * @design
 * 1. Depending on @p index: @llrref{LLRQ_VRTC_CLOCK_REGISTER_01},
 *    @llrref{LLRQ_VRTC_CLOCK_REGISTER_02}
 *    1. Case @p{RTC_REG_SECONDS}, @p{RTC_REG_MINUTES}, @p{RTC_REG_HOURS},
 *       @p{RTC_REG_WEEKDAY}, @p{RTC_REG_DAY}, @p{RTC_REG_MONTH},
 *       @p{RTC_REG_YEAR}, @p{RTC_REG_STATUS_A}, @p{RTC_REG_STATUS_B} or
 *       @p{RTC_REG_CENTURY}: @llrref{LLRQ_VRTC_CLOCK_REGISTER_01}
 *       1. Set @p found to true.
 *       2. Leave the switch.
 *    2. Otherwise (default): @llrref{LLRQ_VRTC_CLOCK_REGISTER_02}
 *       1. Set @p found to false.
 *       2. Leave the switch.
 * 2. Return @p found. @llrref{LLRQ_VRTC_CLOCK_REGISTER_01},
 *    @llrref{LLRQ_VRTC_CLOCK_REGISTER_02}
 *
 * @calls
 * None.
 */
static bool clock_register(uint8_t index)
{
    bool found;

    switch (index) {
        case RTC_REG_SECONDS:
        case RTC_REG_MINUTES:
        case RTC_REG_HOURS:
        case RTC_REG_WEEKDAY:
        case RTC_REG_DAY:
        case RTC_REG_MONTH:
        case RTC_REG_YEAR:
        case RTC_REG_STATUS_A:
        case RTC_REG_STATUS_B:
        case RTC_REG_CENTURY:
            found = true;
            break;
        default:
            found = false;
            break;
    }
    return found;
}

/**
 * @funcname vrtc_reset
 *
 * @description
 * Resets the virtual real-time clock of a VM when the VM is loaded: its index
 * register names the seconds.
 *
 * @params
 * @table
 * @row{rtc, vrtc_t *, [in,out] The virtual clock of the VM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VRTC_VRTC_RESET_01}: @p vrtc_reset() shall make the index
 *   register of @p rtc name the register of the seconds (0).
 *   @traced_from{SRQ_HV_TMR_008}
 *   @traces_to{LLRQ_VRTC_VRTC_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_VRTC_VRTC_RESET_01}: @p vrtc_reset() shall set @p{rtc->index}
 *   to 0.
 *   @traced_from{HLRQ_VRTC_VRTC_RESET_01}
 *
 * @design
 * 1. Set @p{rtc->index} to @p{0U}. @llrref{LLRQ_VRTC_VRTC_RESET_01}
 *
 * @calls
 * None.
 */
void vrtc_reset(vrtc_t *rtc)
{
    rtc->index = 0U;
}

/**
 * @funcname vrtc_write
 *
 * @description
 * Performs a write of a VM to a port of its virtual real-time clock: a write to
 * the index port selects a register (without the bit that disables the NMI); a
 * write to the data port changes nothing.
 *
 * @params
 * @table
 * @row{rtc, vrtc_t *, [in,out] The virtual clock of the VM.}
 * @row{port, uint16_t, [in] The port: @p{RTC_PORT_INDEX} or @p{RTC_PORT_DATA}.}
 * @row{value, uint8_t, [in] The byte written.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VRTC_VRTC_WRITE_01}: If @p port is @p{RTC_PORT_INDEX},
 *   @p vrtc_write() shall make the register number of @p value, its 7 low bits,
 *   the register that the data port of @p rtc reads.
 *   @traced_from{SRQ_HV_TMR_008}
 *   @traces_to{LLRQ_VRTC_VRTC_WRITE_01}
 * - @hlrid{HLRQ_VRTC_VRTC_WRITE_02}: If @p port is @p{RTC_PORT_DATA},
 *   @p vrtc_write() shall change neither the virtual clock nor the clock of the
 *   host.
 *   @traced_from{SRQ_HV_TMR_010}
 *   @traces_to{LLRQ_VRTC_VRTC_WRITE_02}
 *
 * @llr
 * - @llrid{LLRQ_VRTC_VRTC_WRITE_01}: If @p port is @p{RTC_PORT_INDEX},
 *   @p vrtc_write() shall set @p{rtc->index} to @p{value & RTC_INDEX_MASK}.
 *   @traced_from{HLRQ_VRTC_VRTC_WRITE_01}
 * - @llrid{LLRQ_VRTC_VRTC_WRITE_02}: If @p port is not @p{RTC_PORT_INDEX},
 *   @p vrtc_write() shall leave @p{rtc->index} as it is, without accessing a
 *   port of the host.
 *   @traced_from{HLRQ_VRTC_VRTC_WRITE_02}
 *
 * @design
 * 1. If @p port is equal to @p{RTC_PORT_INDEX}:
 *    @llrref{LLRQ_VRTC_VRTC_WRITE_01}, @llrref{LLRQ_VRTC_VRTC_WRITE_02}
 *    1. Set @p{rtc->index} to @p{value & RTC_INDEX_MASK}.
 *       @llrref{LLRQ_VRTC_VRTC_WRITE_01}
 *
 * @calls
 * None.
 */
void vrtc_write(vrtc_t *rtc, uint16_t port, uint8_t value)
{
    if (port == RTC_PORT_INDEX) {
        rtc->index = value & RTC_INDEX_MASK;
    }
}

/**
 * @funcname vrtc_read
 *
 * @description
 * Performs a read of a VM from a port of its virtual real-time clock: the data
 * port gives the register of the clock of the host that the index register
 * names, if it is a register of the clock (the seconds, the minutes, the hours,
 * the day of the week, the day of the month, the month, the year, the status
 * registers A and B or the century), and 0 for another register; the index
 * port, which is write-only, reads as all ones.
 *
 * @params
 * @table
 * @row{rtc, const vrtc_t *, [in] The virtual clock of the VM.}
 * @row{port, uint16_t, [in] The port: @p{RTC_PORT_INDEX} or @p{RTC_PORT_DATA}.}
 * @endtable
 *
 * @return The byte read.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint8_t, The byte read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VRTC_VRTC_READ_01}: If @p port is @p{RTC_PORT_DATA} and the
 *   index register of @p rtc names a register of the clock (the seconds, the
 *   minutes, the hours, the day of the week, the day of the month, the month,
 *   the year, the status registers A and B or the century), @p vrtc_read()
 *   shall return that register of the real-time clock of the host.
 *   @traced_from{SRQ_HV_TMR_008}
 *   @traces_to{LLRQ_VRTC_VRTC_READ_02, LLRQ_VRTC_VRTC_READ_03}
 * - @hlrid{HLRQ_VRTC_VRTC_READ_02}: If @p port is @p{RTC_PORT_DATA} and the
 *   index register of @p rtc names another register, @p vrtc_read() shall
 *   return 0.
 *   @traced_from{SRQ_HV_TMR_009}
 *   @traces_to{LLRQ_VRTC_VRTC_READ_02, LLRQ_VRTC_VRTC_READ_04}
 * - @hlrid{HLRQ_VRTC_VRTC_READ_03}: If @p port is @p{RTC_PORT_INDEX},
 *   @p vrtc_read() shall return @p{0xFF}.
 *   @traced_from{SRQ_HV_TMR_011}
 *   @traces_to{LLRQ_VRTC_VRTC_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_VRTC_VRTC_READ_01}: If @p port is not @p{RTC_PORT_DATA},
 *   @p vrtc_read() shall return @p{0xFF}.
 *   @traced_from{HLRQ_VRTC_VRTC_READ_03}
 * - @llrid{LLRQ_VRTC_VRTC_READ_02}: If @p port is @p{RTC_PORT_DATA},
 *   @p vrtc_read() shall call @p clock_register() once with @p{rtc->index}.
 *   @traced_from{HLRQ_VRTC_VRTC_READ_01, HLRQ_VRTC_VRTC_READ_02}
 * - @llrid{LLRQ_VRTC_VRTC_READ_03}: If @p clock_register() returns true,
 *   @p vrtc_read() shall return the result of @p host_register(), called once
 *   with @p{rtc->index}.
 *   @traced_from{HLRQ_VRTC_VRTC_READ_01}
 * - @llrid{LLRQ_VRTC_VRTC_READ_04}: If @p clock_register() returns false,
 *   @p vrtc_read() shall return 0 without calling @p host_register().
 *   @traced_from{HLRQ_VRTC_VRTC_READ_02}
 *
 * @design
 * 1. Set @p value to @p{0xFFU}. @llrref{LLRQ_VRTC_VRTC_READ_01}
 * 2. If @p port is equal to @p{RTC_PORT_DATA}: @llrref{LLRQ_VRTC_VRTC_READ_02}
 *    1. If the result of @p clock_register() for @p{rtc->index} is true:
 *       @llrref{LLRQ_VRTC_VRTC_READ_03}
 *       1. Call @p host_register() with the argument @p{rtc->index}, and store
 *          the result in @p value.
 *    2. Otherwise: @llrref{LLRQ_VRTC_VRTC_READ_04}
 *       1. Set @p value to @p{0U}.
 * 3. Return @p value. @llrref{LLRQ_VRTC_VRTC_READ_01},
 *    @llrref{LLRQ_VRTC_VRTC_READ_03}, @llrref{LLRQ_VRTC_VRTC_READ_04}
 *
 * @calls
 * - clock_register()
 * - host_register()
 */
uint8_t vrtc_read(const vrtc_t *rtc, uint16_t port)
{
    uint8_t value = 0xFFU;

    if (port == RTC_PORT_DATA) {
        if (clock_register(rtc->index)) {
            value = host_register(rtc->index);
        } else {
            value = 0U;
        }
    }
    return value;
}
