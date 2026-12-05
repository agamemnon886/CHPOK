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
 * Modified by Kirill Brazhnikov, 2026-11-08: for both architectures: the
 * lock uses the hv_arch_*() functions and the CPU's hardware number
 * (hv_arch_cpu_id()) instead of x86_64 instructions and the APIC ID. Doxygen
 * headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/src/console.c (the common code and its headers are in
 * hypervisor/core).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: the high level requirements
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
 */

/**
 * @file
 * The hypervisor's console: a serial port shared by all physical CPUs. A
 * message is written under a lock, which the CPU holding it may take again
 * (so that a fault while printing can still be reported).
 */

#include <hv/hv.h>

static uint16_t console_port = HV_PORT_NONE;

static volatile uint32_t console_locked = 0U;
static volatile uint32_t console_owner = 0U;    // CPU ID + 1, or 0
static uint32_t console_depth = 0U;

/**
 * @funcname hv_console_init
 *
 * @description
 * Uses a serial port as the hypervisor console, and initializes it. Called
 * once at boot.
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The serial port, or HV_PORT_NONE for no console.}
 * @endtable
 *
 * @globals
 * @table
 * @row{console_port, uint16_t, The console's serial port}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONSOLE_HV_CONSOLE_INIT_01}: @p hv_console_init() shall make a
 *   serial port the console of the hypervisor and set it up, or have no
 *   console.
 *   @traced_from{SRQ_HV_CON_001, SRQ_HV_CON_007}
 *   @traces_to{LLRQ_CONSOLE_HV_CONSOLE_INIT_01,
 *     LLRQ_CONSOLE_HV_CONSOLE_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_CONSOLE_HV_CONSOLE_INIT_01}: @p hv_console_init() shall set
 *   @p console_port to @p port.
 *   @traced_from{HLRQ_CONSOLE_HV_CONSOLE_INIT_01}
 * - @llrid{LLRQ_CONSOLE_HV_CONSOLE_INIT_02}: If and only if @p port is not
 *   @p{HV_PORT_NONE}, @p hv_console_init() shall call @p uart_init() once with
 *   @p port.
 *   @traced_from{HLRQ_CONSOLE_HV_CONSOLE_INIT_01}
 *
 * @design
 * 1. Set @p console_port to @p port. @llrref{LLRQ_CONSOLE_HV_CONSOLE_INIT_01}
 * 2. If @p port is not equal to @p{HV_PORT_NONE}:
 *    @llrref{LLRQ_CONSOLE_HV_CONSOLE_INIT_02}
 *    1. Call @p uart_init() with the argument @p port.
 *
 * @calls
 * - uart_init()
 */
void hv_console_init(uint16_t port)
{
    console_port = port;
    if (port != HV_PORT_NONE) {
        uart_init(port);
    }
}

/**
 * @funcname hv_console_lock
 *
 * @description
 * Takes the console lock. The CPU that holds it may take it again (so that
 * a fault while printing can be reported); each call needs an
 * hv_console_unlock().
 *
 * @globals
 * @table
 * @row{console_locked, volatile uint32_t, The lock word: 1 if taken}
 * @row{console_owner, volatile uint32_t, The holder's CPU ID + 1, or 0}
 * @row{console_depth, uint32_t, How many times the holder took the lock}
 * @endtable
 *
 * @locals
 * @table
 * @row{me, uint32_t, This CPU's ID + 1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONSOLE_HV_CONSOLE_LOCK_01}: @p hv_console_lock() shall give
 *   one CPU at a time the console, the CPU that holds it being able to take it
 *   again to report a fatal error of its own.
 *   @traced_from{SRQ_HV_CON_002, SRQ_HV_CON_008}
 *   @traces_to{LLRQ_CONSOLE_HV_CONSOLE_LOCK_01,
 *     LLRQ_CONSOLE_HV_CONSOLE_LOCK_02}
 *
 * @llr
 * - @llrid{LLRQ_CONSOLE_HV_CONSOLE_LOCK_01}: If @p console_owner is the result
 *   of @p hv_arch_cpu_id() plus 1, @p hv_console_lock() shall increment
 *   @p console_depth, without calling @p hv_arch_xchg32().
 *   @traced_from{HLRQ_CONSOLE_HV_CONSOLE_LOCK_01}
 * - @llrid{LLRQ_CONSOLE_HV_CONSOLE_LOCK_02}: If @p console_owner is not the
 *   result of @p hv_arch_cpu_id() plus 1, @p hv_console_lock() shall call
 *   @p hv_arch_xchg32() with the address of @p console_locked and 1 until it
 *   returns 0, calling @p hv_arch_relax() once after each other result, and
 *   then set @p console_owner to the result of @p hv_arch_cpu_id() plus 1 and
 *   @p console_depth to 1.
 *   @traced_from{HLRQ_CONSOLE_HV_CONSOLE_LOCK_01}
 *
 * @design
 * 1. Set @p me to @p{hv_arch_cpu_id() + 1U}.
 *    @llrref{LLRQ_CONSOLE_HV_CONSOLE_LOCK_01},
 *    @llrref{LLRQ_CONSOLE_HV_CONSOLE_LOCK_02}
 * 2. If @p console_owner is equal to @p{me}:
 *    @llrref{LLRQ_CONSOLE_HV_CONSOLE_LOCK_01}
 *    1. Increment @p console_depth.
 * 3. Otherwise: @llrref{LLRQ_CONSOLE_HV_CONSOLE_LOCK_02}
 *    1. While @p{hv_arch_xchg32(&console_locked, 1U)} is not equal to @p{0U}:
 *       1. Call @p hv_arch_relax().
 *    2. Set @p console_owner to @p me.
 *    3. Set @p console_depth to @p{1U}.
 *
 * @calls
 * - hv_arch_cpu_id()
 * - hv_arch_xchg32()
 * - hv_arch_relax()
 */
void hv_console_lock(void)
{
    uint32_t me = hv_arch_cpu_id() + 1U;

    if (console_owner == me) {
        // Taken again by the holder (a fault while printing).
        console_depth++;
    } else {
        // Spin until the lock word changes from 0 (free) to 1 for us.
        while (hv_arch_xchg32(&console_locked, 1U) != 0U) {
            hv_arch_relax();
        }
        console_owner = me;
        console_depth = 1U;
    }
}

/**
 * @funcname hv_console_unlock
 *
 * @description
 * Releases the console lock taken by hv_console_lock(): the lock is free
 * when the holder has released it as many times as it took it.
 *
 * @globals
 * @table
 * @row{console_locked, volatile uint32_t, The lock word: 1 if taken}
 * @row{console_owner, volatile uint32_t, The holder's CPU ID + 1, or 0}
 * @row{console_depth, uint32_t, How many times the holder took the lock}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONSOLE_HV_CONSOLE_UNLOCK_01}: @p hv_console_unlock() shall
 *   release the console when its holder has released it as many times as it
 *   took it.
 *   @traced_from{SRQ_HV_CON_002}
 *   @traces_to{LLRQ_CONSOLE_HV_CONSOLE_UNLOCK_01,
 *     LLRQ_CONSOLE_HV_CONSOLE_UNLOCK_02}
 *
 * @llr
 * - @llrid{LLRQ_CONSOLE_HV_CONSOLE_UNLOCK_01}: @p hv_console_unlock() shall
 *   decrement @p console_depth.
 *   @traced_from{HLRQ_CONSOLE_HV_CONSOLE_UNLOCK_01}
 * - @llrid{LLRQ_CONSOLE_HV_CONSOLE_UNLOCK_02}: If and only if @p console_depth
 *   is then 0, @p hv_console_unlock() shall set @p console_owner to 0, call
 *   @p hv_arch_barrier() once and then set @p console_locked to 0.
 *   @traced_from{HLRQ_CONSOLE_HV_CONSOLE_UNLOCK_01}
 *
 * @design
 * 1. Decrement @p console_depth. @llrref{LLRQ_CONSOLE_HV_CONSOLE_UNLOCK_01}
 * 2. If @p console_depth is equal to @p{0U}:
 *    @llrref{LLRQ_CONSOLE_HV_CONSOLE_UNLOCK_02}
 *    1. Set @p console_owner to @p{0U}.
 *    2. Call @p hv_arch_barrier().
 *    3. Set @p console_locked to @p{0U}.
 *
 * @calls
 * - hv_arch_barrier()
 */
void hv_console_unlock(void)
{
    console_depth--;
    if (console_depth == 0U) {
        // The writes under the lock must be done before it is free.
        console_owner = 0U;
        hv_arch_barrier();
        console_locked = 0U;
    }
}

/**
 * @funcname hv_console_write
 *
 * @description
 * Writes characters to the console, with a carriage return before each line
 * feed. The caller holds the console lock.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The characters.}
 * @row{length, size_t, [in] The number of characters.}
 * @endtable
 *
 * @globals
 * @table
 * @row{console_port, uint16_t, The console's serial port}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONSOLE_HV_CONSOLE_WRITE_01}: @p hv_console_write() shall write
 *   characters to the console of the hypervisor, with a carriage return before
 *   each line feed, and drop them without a console.
 *   @traced_from{SRQ_HV_CON_001, SRQ_HV_CON_007, SRQ_HV_CON_002}
 *   @traces_to{LLRQ_CONSOLE_HV_CONSOLE_WRITE_01,
 *     LLRQ_CONSOLE_HV_CONSOLE_WRITE_02, LLRQ_CONSOLE_HV_CONSOLE_WRITE_03}
 *
 * @llr
 * - @llrid{LLRQ_CONSOLE_HV_CONSOLE_WRITE_01}: If @p console_port is not
 *   @p{HV_PORT_NONE}, @p hv_console_write() shall call @p uart_putc() with
 *   @p console_port and each of the @p length characters of @p s, in their
 *   order.
 *   @traced_from{HLRQ_CONSOLE_HV_CONSOLE_WRITE_01}
 * - @llrid{LLRQ_CONSOLE_HV_CONSOLE_WRITE_02}: If @p console_port is not
 *   @p{HV_PORT_NONE}, @p hv_console_write() shall call @p uart_putc() once with
 *   @p console_port and @p{'\r'} before the call for a character of @p s if and
 *   only if that character is @p{'\n'}.
 *   @traced_from{HLRQ_CONSOLE_HV_CONSOLE_WRITE_01}
 * - @llrid{LLRQ_CONSOLE_HV_CONSOLE_WRITE_03}: If @p console_port is
 *   @p{HV_PORT_NONE}, @p hv_console_write() shall return without calling
 *   @p uart_putc().
 *   @traced_from{HLRQ_CONSOLE_HV_CONSOLE_WRITE_01}
 *
 * @design
 * 1. If @p console_port is not equal to @p{HV_PORT_NONE}:
 *    @llrref{LLRQ_CONSOLE_HV_CONSOLE_WRITE_01},
 *    @llrref{LLRQ_CONSOLE_HV_CONSOLE_WRITE_02},
 *    @llrref{LLRQ_CONSOLE_HV_CONSOLE_WRITE_03}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p length, repeat
 *       (after each pass: increment @p i):
 *       @llrref{LLRQ_CONSOLE_HV_CONSOLE_WRITE_01},
 *       @llrref{LLRQ_CONSOLE_HV_CONSOLE_WRITE_02}
 *       1. If @p{s[i]} is equal to @p{'\n'}:
 *          @llrref{LLRQ_CONSOLE_HV_CONSOLE_WRITE_02}
 *          1. Call @p uart_putc() with the arguments @p console_port and
 *             @p{'\r'}.
 *       2. Call @p uart_putc() with the arguments @p console_port and @p{s[i]}.
 *          @llrref{LLRQ_CONSOLE_HV_CONSOLE_WRITE_01}
 *
 * @calls
 * - uart_putc()
 */
void hv_console_write(const char *s, size_t length)
{
    if (console_port != HV_PORT_NONE) {
        for (size_t i = 0U; i < length; i++) {
            if (s[i] == '\n') {
                uart_putc(console_port, '\r');
            }
            uart_putc(console_port, s[i]);
        }
    }
}

/**
 * @funcname hv_fatal
 *
 * @description
 * Reports a fatal error of the hypervisor on this CPU and halts the CPU.
 *
 * @params
 * @table
 * @row{message, const char *, [in] What went wrong.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONSOLE_HV_FATAL_01}: @p hv_fatal() shall report a fatal error
 *   of the hypervisor with the number of the CPU and halt that CPU.
 *   @traced_from{SRQ_HV_ERR_003}
 *   @traces_to{LLRQ_CONSOLE_HV_FATAL_01}
 *
 * @llr
 * - @llrid{LLRQ_CONSOLE_HV_FATAL_01}: @p hv_fatal() shall call, in this order,
 *   @p hv_arch_irq_disable(), @p hv_printf() with
 *   @p{"[hv] fatal error on CPU %%u: %%s\n"}, the result of @p hv_arch_cpu_id()
 *   and @p message, and @p hv_halt_forever().
 *   @traced_from{HLRQ_CONSOLE_HV_FATAL_01}
 *
 * @design
 * 1. Call @p hv_arch_irq_disable(). @llrref{LLRQ_CONSOLE_HV_FATAL_01}
 * 2. Call @p hv_printf() with the arguments
 *    @p{"[hv] fatal error on CPU %%u: %%s\n"}, @p hv_arch_cpu_id() and
 *    @p message. @llrref{LLRQ_CONSOLE_HV_FATAL_01}
 * 3. Call @p hv_halt_forever(). @llrref{LLRQ_CONSOLE_HV_FATAL_01}
 *
 * @calls
 * - hv_arch_irq_disable()
 * - hv_printf()
 * - hv_arch_cpu_id()
 * - hv_halt_forever()
 */
void hv_fatal(const char *message)
{
    hv_arch_irq_disable();
    hv_printf("[hv] fatal error on CPU %u: %s\n", hv_arch_cpu_id(),
              message);
    hv_halt_forever();
}
