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
 * Modified by Kirill Brazhnikov, 2026-11-08: moved from hypervisor/src/ to
 * arch/x86_64/. Doxygen headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and external
 * declarations are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/vpit.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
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
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator; pit_command() names the largest mode and the difference
 * of its aliases (PIT_MODE_MAX, PIT_MODE_ALIAS).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: channel 0 also raises IRQ 0 in
 * mode 0, once.
 */

/**
 * @file
 * Virtual 8254 PIT (ports 0x40-0x43) and port B (0x61). The counters are
 * computed from the TSC, so reading them costs no timer. Channel 0 in a
 * periodic mode (2 or 3) raises IRQ 0: the local APIC timer of the physical
 * CPU is programmed with the same period, and each of its interrupts becomes
 * one IRQ 0 (svm.c). Channel 2 is gated by port B bit 0, and its output is
 * port B bit 5 (used to calibrate the TSC). Channel 1 counts but drives
 * nothing. BCD counting and the read-back status are not emulated.
 */

#include <arch/internal.h>

/**
 * @funcname channel_reset
 *
 * @description
 * Resets one channel of the virtual PIT: mode 0, LSB then MSB access, no
 * count loaded, not counting.
 *
 * @params
 * @table
 * @row{ch, vpit_channel_t *, [out] The channel.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_CHANNEL_RESET_01}: @p channel_reset() shall reset one
 *   channel of the emulated 8254 timer: mode 0, low then high byte, no count
 *   loaded, not counting.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_CHANNEL_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_CHANNEL_RESET_01}: @p channel_reset() shall set, in the
 *   channel, @p mode to 0, @p access to @p{PIT_ACCESS_WORD}, @p write_msb,
 *   @p read_msb and @p latched to false, @p written_lsb and @p{latch} to 0,
 *   @p reload to @p{PIT_MAX_COUNT}, @p loaded and @p counting to false, and
 *   @p start_tsc to 0.
 *   @traced_from{HLRQ_VPIT_CHANNEL_RESET_01}
 *
 * @design
 * 1. Set @p{ch->mode} to @p{0U}. @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 2. Set @p{ch->access} to @p{PIT_ACCESS_WORD}.
 *    @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 3. Set @p{ch->write_msb} to @p false. @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 4. Set @p{ch->read_msb} to @p false. @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 5. Set @p{ch->latched} to @p false. @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 6. Set @p{ch->written_lsb} to @p{0U}. @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 7. Set @p{ch->latch} to @p{0U}. @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 8. Set @p{ch->reload} to @p{PIT_MAX_COUNT}.
 *    @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 9. Set @p{ch->loaded} to @p false. @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 10. Set @p{ch->counting} to @p false. @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 * 11. Set @p{ch->start_tsc} to @p{0U}. @llrref{LLRQ_VPIT_CHANNEL_RESET_01}
 *
 * @calls
 * None.
 */
static void channel_reset(vpit_channel_t *ch)
{
    ch->mode = 0U;
    ch->access = PIT_ACCESS_WORD;
    ch->write_msb = false;
    ch->read_msb = false;
    ch->latched = false;
    ch->written_lsb = 0U;
    ch->latch = 0U;
    ch->reload = PIT_MAX_COUNT;
    ch->loaded = false;
    ch->counting = false;
    ch->start_tsc = 0U;
}

/**
 * @funcname vpit_reset
 *
 * @description
 * Resets the virtual PIT and port B of a VM (on load and reset), and stops
 * the local APIC timer behind channel 0.
 *
 * @params
 * @table
 * @row{pit, vpit_t *, [out] The virtual PIT.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of the channel}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_VPIT_RESET_01}: @p vpit_reset() shall reset the emulated
 *   8254 timer and port B of a VM when it is loaded, and stop the timer behind
 *   channel 0.
 *   @traced_from{SRQ_HV_TMR_002, SRQ_HV_TMR_006, SRQ_HV_VM_004}
 *   @traces_to{LLRQ_VPIT_VPIT_RESET_01, LLRQ_VPIT_VPIT_RESET_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_VPIT_RESET_01}: @p vpit_reset() shall call
 *   @p channel_reset() once for each of the @p{PIT_CHANNELS} channels of
 *   @p pit.
 *   @traced_from{HLRQ_VPIT_VPIT_RESET_01}
 * - @llrid{LLRQ_VPIT_VPIT_RESET_02}: @p vpit_reset() shall set @p gate2 and
 *   @p speaker of @p pit to false and call @p lapic_timer_stop() once.
 *   @traced_from{HLRQ_VPIT_VPIT_RESET_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p{PIT_CHANNELS}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_VPIT_VPIT_RESET_01}
 *    1. Call @p channel_reset() with the address of @p{pit->channel[i]}.
 * 2. Set @p{pit->gate2} to @p false. @llrref{LLRQ_VPIT_VPIT_RESET_02}
 * 3. Set @p{pit->speaker} to @p false. @llrref{LLRQ_VPIT_VPIT_RESET_02}
 * 4. Call @p lapic_timer_stop(). @llrref{LLRQ_VPIT_VPIT_RESET_02}
 *
 * @calls
 * - channel_reset()
 * - lapic_timer_stop()
 */
void vpit_reset(vpit_t *pit)
{
    for (uint32_t i = 0U; i < PIT_CHANNELS; i++) {
        channel_reset(&pit->channel[i]);
    }
    pit->gate2 = false;
    pit->speaker = false;
    lapic_timer_stop();
}

/**
 * @funcname periodic
 *
 * @description
 * Tells whether a channel is in a periodic mode (2 or 3).
 *
 * @params
 * @table
 * @row{ch, const vpit_channel_t *, [in] The channel.}
 * @endtable
 *
 * @return true for modes 2 and 3.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_PERIODIC_01}: If a channel is in a periodic mode, 2 or 3,
 *   @p periodic() shall return true.
 *   @traced_from{SRQ_HV_TMR_002, SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_PERIODIC_01}
 * - @hlrid{HLRQ_VPIT_PERIODIC_02}: If a channel is in a mode other than 2 and
 *   3, @p periodic() shall return false.
 *   @traced_from{SRQ_HV_TMR_002, SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_PERIODIC_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_PERIODIC_01}: If @p mode of the channel is 2 or 3,
 *   @p periodic() shall return true.
 *   @traced_from{HLRQ_VPIT_PERIODIC_01}
 * - @llrid{LLRQ_VPIT_PERIODIC_02}: If @p mode of the channel is neither 2 nor
 *   3, @p periodic() shall return false.
 *   @traced_from{HLRQ_VPIT_PERIODIC_02}
 *
 * @design
 * 1. Return @p{(ch->mode == 2U) || (ch->mode == 3U)}.
 *    @llrref{LLRQ_VPIT_PERIODIC_01}, @llrref{LLRQ_VPIT_PERIODIC_02}
 *
 * @calls
 * None.
 */
static bool periodic(const vpit_channel_t *ch)
{
    return (ch->mode == 2U) || (ch->mode == 3U);
}

/**
 * @funcname interrupts
 *
 * @description
 * Tells whether a channel counts in a mode in which channel 0 raises IRQ 0:
 * once (mode 0) or periodically (modes 2 and 3).
 *
 * @params
 * @table
 * @row{ch, const vpit_channel_t *, [in] The channel.}
 * @endtable
 *
 * @return true if it does, false otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_INTERRUPTS_01}: If the mode of the channel is 0, 2 or 3,
 *   @p interrupts() shall return true.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_INTERRUPTS_01}
 * - @hlrid{HLRQ_VPIT_INTERRUPTS_02}: If the mode of the channel is none of
 *   these, @p interrupts() shall return false.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_INTERRUPTS_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_INTERRUPTS_01}: If @p mode of the channel is
 *   @p{PIT_MODE_ONCE} or @p periodic() returns true for it, @p interrupts()
 *   shall return true.
 *   @traced_from{HLRQ_VPIT_INTERRUPTS_01}
 * - @llrid{LLRQ_VPIT_INTERRUPTS_02}: If @p mode of the channel is not
 *   @p{PIT_MODE_ONCE} and @p periodic() returns false for it, @p interrupts()
 *   shall return false.
 *   @traced_from{HLRQ_VPIT_INTERRUPTS_02}
 *
 * @design
 * 1. Return @p{(ch->mode == PIT_MODE_ONCE) || periodic(ch)}.
 *    @llrref{LLRQ_VPIT_INTERRUPTS_01}, @llrref{LLRQ_VPIT_INTERRUPTS_02}
 *
 * @calls
 * - periodic()
 */
static bool interrupts(const vpit_channel_t *ch)
{
    return (ch->mode == PIT_MODE_ONCE) || periodic(ch);
}

/**
 * @funcname vpit_timer_running
 *
 * @description
 * Tells whether channel 0 raises IRQ 0, once or periodically (svm.c then turns
 * the interrupts of the local APIC timer into IRQ 0).
 *
 * @params
 * @table
 * @row{pit, const vpit_t *, [in] The virtual PIT.}
 * @endtable
 *
 * @return true if channel 0 counts in a mode that raises IRQ 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_VPIT_TIMER_RUNNING_01}: If channel 0 counts in a mode that
 *   raises IRQ 0, once or periodically, @p vpit_timer_running() shall return
 *   true.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_VPIT_TIMER_RUNNING_01}
 * - @hlrid{HLRQ_VPIT_VPIT_TIMER_RUNNING_02}: If channel 0 does not count or is
 *   not in such a mode, @p vpit_timer_running() shall return false.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_VPIT_TIMER_RUNNING_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_VPIT_TIMER_RUNNING_01}: If @p counting of channel 0 is
 *   true and @p interrupts() returns true for channel 0,
 *   @p vpit_timer_running()
 *   shall return true.
 *   @traced_from{HLRQ_VPIT_VPIT_TIMER_RUNNING_01}
 * - @llrid{LLRQ_VPIT_VPIT_TIMER_RUNNING_02}: If @p counting of channel 0 is
 *   false, or @p interrupts() returns false for channel 0,
 *   @p vpit_timer_running() shall return false.
 *   @traced_from{HLRQ_VPIT_VPIT_TIMER_RUNNING_02}
 *
 * @design
 * 1. Return @p{pit->channel[0].counting && interrupts(&pit->channel[0])}.
 *    @llrref{LLRQ_VPIT_VPIT_TIMER_RUNNING_01},
 *    @llrref{LLRQ_VPIT_VPIT_TIMER_RUNNING_02}
 *
 * @calls
 * - interrupts()
 */
bool vpit_timer_running(const vpit_t *pit)
{
    return pit->channel[0].counting && interrupts(&pit->channel[0]);
}

/**
 * @funcname elapsed
 *
 * @description
 * Returns the PIT ticks since a channel started counting, from the TSC.
 *
 * @params
 * @table
 * @row{ch, const vpit_channel_t *, [in] The channel.}
 * @endtable
 *
 * @return The PIT ticks.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_ELAPSED_01}: @p elapsed() shall give the ticks of the 8254
 *   timer since a channel started counting.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_ELAPSED_01}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_ELAPSED_01}: @p elapsed() shall return the result of
 *   @p hv_tsc_to_pit_ticks() for the result of @p x86_rdtsc() minus
 *   @p start_tsc of the channel.
 *   @traced_from{HLRQ_VPIT_ELAPSED_01}
 *
 * @design
 * 1. Call @p hv_tsc_to_pit_ticks() with the argument
 *    @p{x86_rdtsc() - ch->start_tsc}, and return its result.
 *    @llrref{LLRQ_VPIT_ELAPSED_01}
 *
 * @calls
 * - hv_tsc_to_pit_ticks()
 * - x86_rdtsc()
 */
static uint64_t elapsed(const vpit_channel_t *ch)
{
    return hv_tsc_to_pit_ticks(x86_rdtsc() - ch->start_tsc);
}

/**
 * @funcname current_count
 *
 * @description
 * Returns the count of a channel now.
 *
 * @params
 * @table
 * @row{ch, const vpit_channel_t *, [in] The channel.}
 * @endtable
 *
 * @return The 16-bit count.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, uint32_t, The count}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_CURRENT_COUNT_01}: @p current_count() shall give the
 *   present count of a channel.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_CURRENT_COUNT_01, LLRQ_VPIT_CURRENT_COUNT_02,
 *     LLRQ_VPIT_CURRENT_COUNT_03}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_CURRENT_COUNT_01}: If @p counting of the channel is false,
 *   @p current_count() shall return the low 16 bits of @p reload.
 *   @traced_from{HLRQ_VPIT_CURRENT_COUNT_01}
 * - @llrid{LLRQ_VPIT_CURRENT_COUNT_02}: If @p counting is true and
 *   @p periodic() returns true for the channel, @p current_count() shall return
 *   the low 16 bits of @p reload minus the remainder of the result of
 *   @p elapsed() divided by @p reload.
 *   @traced_from{HLRQ_VPIT_CURRENT_COUNT_01}
 * - @llrid{LLRQ_VPIT_CURRENT_COUNT_03}: If @p counting is true and
 *   @p periodic() returns false for the channel, @p current_count() shall
 *   return the low 16 bits of @p reload minus the remainder of the result of
 *   @p elapsed() divided by @p{PIT_MAX_COUNT}, modulo @p{PIT_MAX_COUNT}.
 *   @traced_from{HLRQ_VPIT_CURRENT_COUNT_01}
 *
 * @design
 * 1. If @p{ch->counting} is false: @llrref{LLRQ_VPIT_CURRENT_COUNT_01}
 *    1. Set @p count to @p{ch->reload}.
 * 2. Otherwise, if @p{periodic(ch)} is true:
 *    @llrref{LLRQ_VPIT_CURRENT_COUNT_02}
 *    1. Set @p count to @p{ch->reload - (uint32_t) (elapsed(ch) % ch->reload)}.
 * 3. Otherwise: @llrref{LLRQ_VPIT_CURRENT_COUNT_03}
 *    1. Set @p count to
 *       @p{(uint32_t) ((ch->reload - (elapsed(ch) % PIT_MAX_COUNT)) %}
 *       @p{PIT_MAX_COUNT)}.
 * 4. Return @p{(uint16_t) count}. @llrref{LLRQ_VPIT_CURRENT_COUNT_01},
 *    @llrref{LLRQ_VPIT_CURRENT_COUNT_02}, @llrref{LLRQ_VPIT_CURRENT_COUNT_03}
 *
 * @calls
 * - periodic()
 * - elapsed()
 */
static uint16_t current_count(const vpit_channel_t *ch)
{
    uint32_t count;

    if (!ch->counting) {
        count = ch->reload;
    } else if (periodic(ch)) {
        // Periodic modes reload the count when it reaches 0.
        count = ch->reload - (uint32_t) (elapsed(ch) % ch->reload);
    } else {
        // Modes 0, 1, 4, 5 count down once, then wrap around.
        count = (uint32_t) ((ch->reload - (elapsed(ch) % PIT_MAX_COUNT))
                            % PIT_MAX_COUNT);
    }
    return (uint16_t) count;
}

/**
 * @funcname output
 *
 * @description
 * Returns the output (OUT) of a channel now.
 *
 * @params
 * @table
 * @row{ch, const vpit_channel_t *, [in] The channel.}
 * @endtable
 *
 * @return true if the output is high.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{out, bool, The output}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_OUTPUT_01}: If the output of a channel is high (a channel
 *   that does not count in a mode other than 0, a mode 0 count that has reached
 *   the reload value, the first half of a mode 3 period, or a counting channel
 *   in a mode other than 0 and 3), @p output() shall return true.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_OUTPUT_01, LLRQ_VPIT_OUTPUT_03, LLRQ_VPIT_OUTPUT_05,
 *     LLRQ_VPIT_OUTPUT_07}
 * - @hlrid{HLRQ_VPIT_OUTPUT_02}: If the output of a channel is low (a mode 0
 *   channel that does not count or whose count has not reached the reload
 *   value, or the second half of a mode 3 period), @p output() shall return
 *   false.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_OUTPUT_02, LLRQ_VPIT_OUTPUT_04, LLRQ_VPIT_OUTPUT_06}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_OUTPUT_01}: If @p counting of the channel is false and
 *   @p mode is not 0, @p output() shall return true.
 *   @traced_from{HLRQ_VPIT_OUTPUT_01}
 * - @llrid{LLRQ_VPIT_OUTPUT_02}: If @p counting is false and @p mode is 0,
 *   @p output() shall return false.
 *   @traced_from{HLRQ_VPIT_OUTPUT_02}
 * - @llrid{LLRQ_VPIT_OUTPUT_03}: If @p counting is true, @p mode is 0 and the
 *   result of @p elapsed() is @p reload or more, @p output() shall return true.
 *   @traced_from{HLRQ_VPIT_OUTPUT_01}
 * - @llrid{LLRQ_VPIT_OUTPUT_04}: If @p counting is true, @p mode is 0 and the
 *   result of @p elapsed() is less than @p reload, @p output() shall return
 *   false.
 *   @traced_from{HLRQ_VPIT_OUTPUT_02}
 * - @llrid{LLRQ_VPIT_OUTPUT_05}: If @p counting is true, @p mode is 3 and the
 *   remainder of the result of @p elapsed() divided by @p reload is less than
 *   @p{(reload + 1) / 2}, @p output() shall return true.
 *   @traced_from{HLRQ_VPIT_OUTPUT_01}
 * - @llrid{LLRQ_VPIT_OUTPUT_06}: If @p counting is true, @p mode is 3 and the
 *   remainder of the result of @p elapsed() divided by @p reload is not less
 *   than @p{(reload + 1) / 2}, @p output() shall return false.
 *   @traced_from{HLRQ_VPIT_OUTPUT_02}
 * - @llrid{LLRQ_VPIT_OUTPUT_07}: If @p counting is true and @p mode is neither
 *   0 nor 3, @p output() shall return true.
 *   @traced_from{HLRQ_VPIT_OUTPUT_01}
 *
 * @design
 * 1. If @p{ch->counting} is false: @llrref{LLRQ_VPIT_OUTPUT_01},
 *    @llrref{LLRQ_VPIT_OUTPUT_02}
 *    1. Set @p out to @p{ch->mode != 0U}.
 * 2. Otherwise, if @p{ch->mode} is equal to @p{0U}:
 *    @llrref{LLRQ_VPIT_OUTPUT_03}, @llrref{LLRQ_VPIT_OUTPUT_04}
 *    1. Set @p out to @p{elapsed(ch) >= ch->reload}.
 * 3. Otherwise, if @p{ch->mode} is equal to @p{3U}:
 *    @llrref{LLRQ_VPIT_OUTPUT_05}, @llrref{LLRQ_VPIT_OUTPUT_06}
 *    1. Set @p out to
 *       @p{(elapsed(ch) % ch->reload) < ((ch->reload + 1U) / 2U)}.
 * 4. Otherwise: @llrref{LLRQ_VPIT_OUTPUT_07}
 *    1. Set @p out to @p true.
 * 5. Return @p out. @llrref{LLRQ_VPIT_OUTPUT_01}, @llrref{LLRQ_VPIT_OUTPUT_02},
 *    @llrref{LLRQ_VPIT_OUTPUT_03}, @llrref{LLRQ_VPIT_OUTPUT_04},
 *    @llrref{LLRQ_VPIT_OUTPUT_05}, @llrref{LLRQ_VPIT_OUTPUT_06},
 *    @llrref{LLRQ_VPIT_OUTPUT_07}
 *
 * @calls
 * - elapsed()
 */
static bool output(const vpit_channel_t *ch)
{
    bool out;

    if (!ch->counting) {
        out = ch->mode != 0U;   // Mode 0 sets the output low
    } else if (ch->mode == 0U) {
        out = elapsed(ch) >= ch->reload;
    } else if (ch->mode == 3U) {
        out = (elapsed(ch) % ch->reload) < ((ch->reload + 1U) / 2U);
    } else {
        out = true;
    }
    return out;
}

/**
 * @funcname update_timer
 *
 * @description
 * Programs the local APIC timer of this CPU for the count of channel 0: once in
 * mode 0, with its period in a periodic mode. Stops it if channel 0 isn't
 * counting, or raises no IRQ 0 in its mode.
 *
 * @params
 * @table
 * @row{ch, const vpit_channel_t *, [in] Channel 0.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, uint64_t, The time in local APIC timer ticks}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_UPDATE_TIMER_01}: If channel 0 counts in a periodic mode,
 *   @p update_timer() shall give the guest IRQ 0 at the rate programmed for the
 *   channel, by the local APIC timer of its CPU.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_UPDATE_TIMER_01, LLRQ_VPIT_UPDATE_TIMER_02,
 *     LLRQ_VPIT_UPDATE_TIMER_03, LLRQ_VPIT_UPDATE_TIMER_05}
 * - @hlrid{HLRQ_VPIT_UPDATE_TIMER_02}: If channel 0 counts in mode 0,
 *   @p update_timer() shall give the guest IRQ 0 once, after the time
 *   programmed for the channel, by the local APIC timer of its CPU.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_UPDATE_TIMER_01, LLRQ_VPIT_UPDATE_TIMER_02,
 *     LLRQ_VPIT_UPDATE_TIMER_03, LLRQ_VPIT_UPDATE_TIMER_06}
 * - @hlrid{HLRQ_VPIT_UPDATE_TIMER_03}: If channel 0 does not count, or counts
 *   in another mode, @p update_timer() shall stop the local APIC timer of the
 *   CPU.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_UPDATE_TIMER_04}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_UPDATE_TIMER_01}: If @p counting of the channel is true,
 *   @p interrupts() returns true for it and @p reload times the result of
 *   @p hv_lapic_hz() divided by @p{HV_PIT_HZ} is 0, the count for the timer
 *   shall be 1.
 *   @traced_from{HLRQ_VPIT_UPDATE_TIMER_01, HLRQ_VPIT_UPDATE_TIMER_02}
 * - @llrid{LLRQ_VPIT_UPDATE_TIMER_02}: If @p counting is true, @p interrupts()
 *   returns true and @p reload times the result of @p hv_lapic_hz() divided by
 *   @p{HV_PIT_HZ} is more than @p{LAPIC_MAX_COUNT}, the count for the timer
 *   shall be @p{LAPIC_MAX_COUNT}.
 *   @traced_from{HLRQ_VPIT_UPDATE_TIMER_01, HLRQ_VPIT_UPDATE_TIMER_02}
 * - @llrid{LLRQ_VPIT_UPDATE_TIMER_03}: If @p counting is true, @p interrupts()
 *   returns true and @p reload times the result of @p hv_lapic_hz() divided by
 *   @p{HV_PIT_HZ} is from 1 to @p{LAPIC_MAX_COUNT}, the count for the timer
 *   shall be that value.
 *   @traced_from{HLRQ_VPIT_UPDATE_TIMER_01, HLRQ_VPIT_UPDATE_TIMER_02}
 * - @llrid{LLRQ_VPIT_UPDATE_TIMER_04}: If @p counting of the channel is false,
 *   or @p interrupts() returns false for it, @p update_timer() shall call
 *   @p lapic_timer_stop() once, without calling @p lapic_timer_periodic() or
 *   @p lapic_timer_once().
 *   @traced_from{HLRQ_VPIT_UPDATE_TIMER_03}
 * - @llrid{LLRQ_VPIT_UPDATE_TIMER_05}: If @p counting is true, @p interrupts()
 *   returns true and @p periodic() returns true, @p update_timer() shall call
 *   @p lapic_timer_periodic() once with the count for the timer.
 *   @traced_from{HLRQ_VPIT_UPDATE_TIMER_01}
 * - @llrid{LLRQ_VPIT_UPDATE_TIMER_06}: If @p counting is true, @p interrupts()
 *   returns true and @p periodic() returns false, @p update_timer() shall call
 *   @p lapic_timer_once() once with the count for the timer.
 *   @traced_from{HLRQ_VPIT_UPDATE_TIMER_02}
 *
 * @design
 * 1. If @p{ch->counting} is true and @p{interrupts(ch)} is true:
 *    @llrref{LLRQ_VPIT_UPDATE_TIMER_01}, @llrref{LLRQ_VPIT_UPDATE_TIMER_02},
 *    @llrref{LLRQ_VPIT_UPDATE_TIMER_03}
 *    1. Set @p count to
 *       @p{((uint64_t) ch->reload * hv_lapic_hz()) / HV_PIT_HZ}.
 *    2. If @p count is equal to @p{0U}: @llrref{LLRQ_VPIT_UPDATE_TIMER_01}
 *       1. Set @p count to @p{1U}.
 *    3. Otherwise, if @p count is greater than @p{LAPIC_MAX_COUNT}:
 *       @llrref{LLRQ_VPIT_UPDATE_TIMER_02}, @llrref{LLRQ_VPIT_UPDATE_TIMER_03}
 *       1. Set @p count to @p{LAPIC_MAX_COUNT}.
 *    4. If @p{periodic(ch)} is true: @llrref{LLRQ_VPIT_UPDATE_TIMER_05}
 *       1. Call @p lapic_timer_periodic() with the argument
 *          @p{(uint32_t) count}.
 *    5. Otherwise: @llrref{LLRQ_VPIT_UPDATE_TIMER_06}
 *       1. Call @p lapic_timer_once() with the argument @p{(uint32_t) count}.
 * 2. Otherwise: @llrref{LLRQ_VPIT_UPDATE_TIMER_04}
 *    1. Call @p lapic_timer_stop().
 *
 * @calls
 * - interrupts()
 * - hv_lapic_hz()
 * - periodic()
 * - lapic_timer_periodic()
 * - lapic_timer_once()
 * - lapic_timer_stop()
 */
static void update_timer(const vpit_channel_t *ch)
{
    if (ch->counting && interrupts(ch)) {
        // The same time in local APIC timer ticks.
        uint64_t count = ((uint64_t) ch->reload * hv_lapic_hz())
                         / HV_PIT_HZ;

        if (count == 0U) {
            count = 1U;
        } else if (count > LAPIC_MAX_COUNT) {
            count = LAPIC_MAX_COUNT;
        } else {
            // In range.
        }
        if (periodic(ch)) {
            lapic_timer_periodic((uint32_t) count);
        } else {
            lapic_timer_once((uint32_t) count);
        }
    } else {
        lapic_timer_stop();
    }
}

/**
 * @funcname start
 *
 * @description
 * Starts a channel counting if its count is loaded and its gate is on.
 *
 * @params
 * @table
 * @row{ch, vpit_channel_t *, [in,out] The channel.}
 * @row{gate, bool, [in] The channel's gate.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_START_01}: @p start() shall start a channel counting if
 *   its count is loaded and its gate is on.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_START_01, LLRQ_VPIT_START_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_START_01}: If @p loaded of the channel is true and @p gate
 *   is true, @p start() shall set @p counting to true and @p start_tsc to the
 *   result of @p x86_rdtsc().
 *   @traced_from{HLRQ_VPIT_START_01}
 * - @llrid{LLRQ_VPIT_START_02}: If @p loaded of the channel is false, or
 *   @p gate is false, @p start() shall set @p counting to false and leave
 *   @p start_tsc as it is.
 *   @traced_from{HLRQ_VPIT_START_01}
 *
 * @design
 * 1. Set @p{ch->counting} to @p{ch->loaded && gate}.
 *    @llrref{LLRQ_VPIT_START_01}, @llrref{LLRQ_VPIT_START_02}
 * 2. If @p{ch->counting} is true: @llrref{LLRQ_VPIT_START_01}
 *    1. Call @p x86_rdtsc(), and store the result in @p{ch->start_tsc}.
 *
 * @calls
 * - x86_rdtsc()
 */
static void start(vpit_channel_t *ch, bool gate)
{
    ch->counting = ch->loaded && gate;
    if (ch->counting) {
        ch->start_tsc = x86_rdtsc();
    }
}

/**
 * @funcname load
 *
 * @description
 * Loads a count into a channel and starts it; for channel 0, programs the
 * timer.
 *
 * @params
 * @table
 * @row{pit, vpit_t *, [in] The virtual PIT.}
 * @row{index, uint32_t, [in] The channel, 0-2.}
 * @row{count, uint32_t, [in] The count; 0 is 65536.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ch, vpit_channel_t *, The channel}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_LOAD_01}: @p load() shall load a count into a channel, 0
 *   meaning 65536, and start the channel.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_LOAD_01, LLRQ_VPIT_LOAD_02, LLRQ_VPIT_LOAD_03,
 *     LLRQ_VPIT_LOAD_04, LLRQ_VPIT_LOAD_05}
 * - @hlrid{HLRQ_VPIT_LOAD_02}: @p load() shall program the timer of the host
 *   for a count loaded into channel 0.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIT_LOAD_06}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_LOAD_01}: If @p count is 0, @p load() shall set @p reload
 *   of the channel @p index of @p pit to @p{PIT_MAX_COUNT}.
 *   @traced_from{HLRQ_VPIT_LOAD_01}
 * - @llrid{LLRQ_VPIT_LOAD_02}: If @p count is not 0, @p load() shall set
 *   @p reload of the channel @p index of @p pit to @p count.
 *   @traced_from{HLRQ_VPIT_LOAD_01}
 * - @llrid{LLRQ_VPIT_LOAD_03}: @p load() shall set @p loaded of the channel to
 *   true.
 *   @traced_from{HLRQ_VPIT_LOAD_01}
 * - @llrid{LLRQ_VPIT_LOAD_04}: If @p index is not 2, @p load() shall call
 *   @p start() once with the channel and true.
 *   @traced_from{HLRQ_VPIT_LOAD_01}
 * - @llrid{LLRQ_VPIT_LOAD_05}: If @p index is 2, @p load() shall call
 *   @p start() once with the channel and @p gate2 of @p pit.
 *   @traced_from{HLRQ_VPIT_LOAD_01}
 * - @llrid{LLRQ_VPIT_LOAD_06}: If and only if @p index is 0, @p load() shall
 *   call @p update_timer() once with the channel, after @p start().
 *   @traced_from{HLRQ_VPIT_LOAD_02}
 *
 * @design
 * 1. Set @p ch to the address of @p{pit->channel[index]}.
 *    @llrref{LLRQ_VPIT_LOAD_01}, @llrref{LLRQ_VPIT_LOAD_02},
 *    @llrref{LLRQ_VPIT_LOAD_03}, @llrref{LLRQ_VPIT_LOAD_04},
 *    @llrref{LLRQ_VPIT_LOAD_05}, @llrref{LLRQ_VPIT_LOAD_06}
 * 2. If @p count is equal to @p{0U}: @llrref{LLRQ_VPIT_LOAD_01}
 *    1. Set @p{ch->reload} to @p{PIT_MAX_COUNT}.
 * 3. Otherwise: @llrref{LLRQ_VPIT_LOAD_02}
 *    1. Set @p{ch->reload} to @p count.
 * 4. Set @p{ch->loaded} to @p true. @llrref{LLRQ_VPIT_LOAD_03}
 * 5. Call @p start() with the arguments @p ch and
 *    @p{(index != 2U) || pit->gate2}. @llrref{LLRQ_VPIT_LOAD_04},
 *    @llrref{LLRQ_VPIT_LOAD_05}
 * 6. If @p index is equal to @p{0U}: @llrref{LLRQ_VPIT_LOAD_06}
 *    1. Call @p update_timer() with the argument @p ch.
 *
 * @calls
 * - start()
 * - update_timer()
 */
static void load(vpit_t *pit, uint32_t index, uint32_t count)
{
    vpit_channel_t *ch = &pit->channel[index];

    if (count == 0U) {
        ch->reload = PIT_MAX_COUNT;
    } else {
        ch->reload = count;
    }
    ch->loaded = true;
    start(ch, (index != 2U) || pit->gate2);
    if (index == 0U) {
        update_timer(ch);
    }
}

/**
 * @funcname latch
 *
 * @description
 * Latches the count of a channel (counter latch or read-back command), if
 * it isn't latched already.
 *
 * @params
 * @table
 * @row{ch, vpit_channel_t *, [in,out] The channel.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_LATCH_01}: @p latch() shall latch the count of a channel,
 *   unless it is latched.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_LATCH_01}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_LATCH_01}: If and only if @p latched of the channel is
 *   false, @p latch() shall set @p{latch} to the result of @p current_count(),
 *   @p latched to true and @p read_msb to false.
 *   @traced_from{HLRQ_VPIT_LATCH_01}
 *
 * @design
 * 1. If @p{ch->latched} is false: @llrref{LLRQ_VPIT_LATCH_01}
 *    1. Call @p current_count() with the argument @p ch, and store the result
 *       in @p{ch->latch}.
 *    2. Set @p{ch->latched} to @p true.
 *    3. Set @p{ch->read_msb} to @p false.
 *
 * @calls
 * - current_count()
 */
static void latch(vpit_channel_t *ch)
{
    if (!ch->latched) {
        ch->latch = current_count(ch);
        ch->latched = true;
        ch->read_msb = false;
    }
}

/**
 * @funcname pit_command
 *
 * @description
 * Handles a write to the PIT command port: read-back, counter latch, or the
 * access and mode of a channel (which stops it until a count is written).
 *
 * @params
 * @table
 * @row{pit, vpit_t *, [in,out] The virtual PIT.}
 * @row{value, uint8_t, [in] The command.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{index, uint32_t, The channel (bits 7-6; 3 is read-back)}
 * @row{access, uint32_t, The access mode (bits 5-4)}
 * @row{i, uint32_t, The channel of a read-back}
 * @row{ch, vpit_channel_t *, The channel being programmed}
 * @row{mode, uint8_t, The operating mode (bits 3-1)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_PIT_COMMAND_01}: @p pit_command() shall handle a write to
 *   the command port: read-back, counter latch, or the access and mode of a
 *   channel, which stops it until a count is written.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_PIT_COMMAND_01, LLRQ_VPIT_PIT_COMMAND_02,
 *     LLRQ_VPIT_PIT_COMMAND_03, LLRQ_VPIT_PIT_COMMAND_04,
 *     LLRQ_VPIT_PIT_COMMAND_05, LLRQ_VPIT_PIT_COMMAND_06,
 *     LLRQ_VPIT_PIT_COMMAND_07}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_PIT_COMMAND_01}: If the bits 7 to 6 of @p value are
 *   @p{PIT_READ_BACK} and @p{READ_BACK_NO_COUNT} is not set in @p value,
 *   @p pit_command() shall call @p latch() once for each of the
 *   @p{PIT_CHANNELS} channels @p i whose bit @p i plus 1 is set in @p value,
 *   and for no other channel.
 *   @traced_from{HLRQ_VPIT_PIT_COMMAND_01}
 * - @llrid{LLRQ_VPIT_PIT_COMMAND_02}: If the bits 7 to 6 of @p value are
 *   @p{PIT_READ_BACK} and @p{READ_BACK_NO_COUNT} is set in @p value,
 *   @p pit_command() shall leave the channels as they are.
 *   @traced_from{HLRQ_VPIT_PIT_COMMAND_01}
 * - @llrid{LLRQ_VPIT_PIT_COMMAND_03}: If the bits 7 to 6 of @p value are not
 *   @p{PIT_READ_BACK} and its bits 5 to 4 are @p{PIT_ACCESS_LATCH},
 *   @p pit_command() shall call @p latch() once for the channel whose number is
 *   in the bits 7 to 6.
 *   @traced_from{HLRQ_VPIT_PIT_COMMAND_01}
 * - @llrid{LLRQ_VPIT_PIT_COMMAND_04}: If the bits 7 to 6 of @p value are not
 *   @p{PIT_READ_BACK}, its bits 5 to 4 are not @p{PIT_ACCESS_LATCH} and its
 *   bits 3 to 1 are more than @p{PIT_MODE_MAX}, @p pit_command() shall set
 *   @p mode of the channel whose number is in the bits 7 to 6 to the bits 3 to
 *   1 minus @p{PIT_MODE_ALIAS}.
 *   @traced_from{HLRQ_VPIT_PIT_COMMAND_01}
 * - @llrid{LLRQ_VPIT_PIT_COMMAND_05}: If the bits 7 to 6 of @p value are not
 *   @p{PIT_READ_BACK}, its bits 5 to 4 are not @p{PIT_ACCESS_LATCH} and its
 *   bits 3 to 1 are @p{PIT_MODE_MAX} or less, @p pit_command() shall set
 *   @p mode of the channel whose number is in the bits 7 to 6 to the bits 3
 *   to 1.
 *   @traced_from{HLRQ_VPIT_PIT_COMMAND_01}
 * - @llrid{LLRQ_VPIT_PIT_COMMAND_06}: If the bits 7 to 6 of @p value are not
 *   @p{PIT_READ_BACK} and its bits 5 to 4 are not @p{PIT_ACCESS_LATCH},
 *   @p pit_command() shall set @p access of the channel whose number is in the
 *   bits 7 to 6 to the bits 5 to 4, and its @p write_msb, @p read_msb,
 *   @p latched, @p loaded and @p counting to false.
 *   @traced_from{HLRQ_VPIT_PIT_COMMAND_01}
 * - @llrid{LLRQ_VPIT_PIT_COMMAND_07}: If and only if the bits 7 to 6 of
 *   @p value are 0 and its bits 5 to 4 are not @p{PIT_ACCESS_LATCH},
 *   @p pit_command() shall call @p update_timer() once with channel 0, after it
 *   has changed the channel.
 *   @traced_from{HLRQ_VPIT_PIT_COMMAND_01}
 *
 * @design
 * 1. Set @p index to @p{(uint32_t) value >> 6}.
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_01}, @llrref{LLRQ_VPIT_PIT_COMMAND_02},
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_03}, @llrref{LLRQ_VPIT_PIT_COMMAND_04},
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_05}, @llrref{LLRQ_VPIT_PIT_COMMAND_06},
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_07}
 * 2. Set @p access to @p{((uint32_t) value >> 4) & 3U}.
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_03}, @llrref{LLRQ_VPIT_PIT_COMMAND_04},
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_05}, @llrref{LLRQ_VPIT_PIT_COMMAND_06},
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_07}
 * 3. If @p index is equal to @p{PIT_READ_BACK}:
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_01}, @llrref{LLRQ_VPIT_PIT_COMMAND_02}
 *    1. If @p{(value & READ_BACK_NO_COUNT)} is equal to @p{0U}:
 *       @llrref{LLRQ_VPIT_PIT_COMMAND_01}
 *       1. Set @p i to @p{0U}; then while @p i is less than @p{PIT_CHANNELS},
 *          repeat (after each pass: increment @p i):
 *          1. If @p{(value & (2U << i))} is not equal to @p{0U}:
 *             1. Call @p latch() with the address of @p{pit->channel[i]}.
 * 4. Otherwise, if @p access is equal to @p{PIT_ACCESS_LATCH}:
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_03}
 *    1. Call @p latch() with the address of @p{pit->channel[index]}.
 * 5. Otherwise: @llrref{LLRQ_VPIT_PIT_COMMAND_04},
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_05}, @llrref{LLRQ_VPIT_PIT_COMMAND_06},
 *    @llrref{LLRQ_VPIT_PIT_COMMAND_07}
 *    1. Set @p ch to the address of @p{pit->channel[index]}.
 *    2. Set @p mode to @p{(uint8_t) (((uint32_t) value >> 1) & 7U)}.
 *       @llrref{LLRQ_VPIT_PIT_COMMAND_04}, @llrref{LLRQ_VPIT_PIT_COMMAND_05}
 *    3. If @p mode is greater than @p{PIT_MODE_MAX}:
 *       @llrref{LLRQ_VPIT_PIT_COMMAND_04}
 *       1. Set @p{ch->mode} to @p{(uint8_t) (mode - PIT_MODE_ALIAS)}.
 *    4. Otherwise: @llrref{LLRQ_VPIT_PIT_COMMAND_05}
 *       1. Set @p{ch->mode} to @p mode.
 *    5. Set @p{ch->access} to @p{(uint8_t) access}.
 *       @llrref{LLRQ_VPIT_PIT_COMMAND_06}
 *    6. Set @p{ch->write_msb} to @p false. @llrref{LLRQ_VPIT_PIT_COMMAND_06}
 *    7. Set @p{ch->read_msb} to @p false. @llrref{LLRQ_VPIT_PIT_COMMAND_06}
 *    8. Set @p{ch->latched} to @p false. @llrref{LLRQ_VPIT_PIT_COMMAND_06}
 *    9. Set @p{ch->loaded} to @p false. @llrref{LLRQ_VPIT_PIT_COMMAND_06}
 *    10. Set @p{ch->counting} to @p false. @llrref{LLRQ_VPIT_PIT_COMMAND_06}
 *    11. If @p index is equal to @p{0U}: @llrref{LLRQ_VPIT_PIT_COMMAND_07}
 *        1. Call @p update_timer() with the argument @p ch.
 *
 * @calls
 * - latch()
 * - update_timer()
 */
static void pit_command(vpit_t *pit, uint8_t value)
{
    // Bits 7-6: channel (3: read-back), 5-4: access, 3-1: mode.
    uint32_t index = (uint32_t) value >> 6;
    uint32_t access = ((uint32_t) value >> 4) & 3U;

    if (index == PIT_READ_BACK) {
        // Latch the counts of the channels in bits 1-3 (no status).
        if ((value & READ_BACK_NO_COUNT) == 0U) {
            for (uint32_t i = 0U; i < PIT_CHANNELS; i++) {
                if ((value & (2U << i)) != 0U) {
                    latch(&pit->channel[i]);
                }
            }
        }
    } else if (access == PIT_ACCESS_LATCH) {
        latch(&pit->channel[index]);
    } else {
        vpit_channel_t *ch = &pit->channel[index];
        uint8_t mode = (uint8_t) (((uint32_t) value >> 1) & 7U);

        // Modes 6 and 7 are modes 2 and 3.
        if (mode > PIT_MODE_MAX) {
            ch->mode = (uint8_t) (mode - PIT_MODE_ALIAS);
        } else {
            ch->mode = mode;
        }
        ch->access = (uint8_t) access;
        ch->write_msb = false;
        ch->read_msb = false;
        ch->latched = false;
        ch->loaded = false;
        ch->counting = false;
        if (index == 0U) {
            update_timer(ch);
        }
    }
}

/**
 * @funcname write_count
 *
 * @description
 * Writes a byte of a channel's count, as its access mode says: LSB only,
 * MSB only, or LSB then MSB.
 *
 * @params
 * @table
 * @row{pit, vpit_t *, [in] The virtual PIT.}
 * @row{index, uint32_t, [in] The channel, 0-2.}
 * @row{value, uint8_t, [in] The byte.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ch, vpit_channel_t *, The channel}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_WRITE_COUNT_01}: @p write_count() shall write a byte of
 *   the count of a channel as its access mode says: low only, high only, or low
 *   then high.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_WRITE_COUNT_01, LLRQ_VPIT_WRITE_COUNT_02,
 *     LLRQ_VPIT_WRITE_COUNT_03, LLRQ_VPIT_WRITE_COUNT_04}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_WRITE_COUNT_01}: If @p access of the channel @p index is
 *   @p{PIT_ACCESS_LSB}, @p write_count() shall call @p load() once with @p pit,
 *   @p index and @p value.
 *   @traced_from{HLRQ_VPIT_WRITE_COUNT_01}
 * - @llrid{LLRQ_VPIT_WRITE_COUNT_02}: If @p access of the channel is
 *   @p{PIT_ACCESS_MSB}, @p write_count() shall call @p load() once with @p pit,
 *   @p index and @p value times 256.
 *   @traced_from{HLRQ_VPIT_WRITE_COUNT_01}
 * - @llrid{LLRQ_VPIT_WRITE_COUNT_03}: If @p access of the channel is neither
 *   @p{PIT_ACCESS_LSB} nor @p{PIT_ACCESS_MSB} and @p write_msb is false,
 *   @p write_count() shall set @p written_lsb to @p value and @p write_msb to
 *   true, without calling @p load().
 *   @traced_from{HLRQ_VPIT_WRITE_COUNT_01}
 * - @llrid{LLRQ_VPIT_WRITE_COUNT_04}: If @p access of the channel is neither
 *   @p{PIT_ACCESS_LSB} nor @p{PIT_ACCESS_MSB} and @p write_msb is true,
 *   @p write_count() shall set @p write_msb to false and call @p load() once
 *   with @p pit, @p index and @p written_lsb plus @p value times 256.
 *   @traced_from{HLRQ_VPIT_WRITE_COUNT_01}
 *
 * @design
 * 1. Set @p ch to the address of @p{pit->channel[index]}.
 *    @llrref{LLRQ_VPIT_WRITE_COUNT_01}, @llrref{LLRQ_VPIT_WRITE_COUNT_02},
 *    @llrref{LLRQ_VPIT_WRITE_COUNT_03}, @llrref{LLRQ_VPIT_WRITE_COUNT_04}
 * 2. If @p{ch->access} is equal to @p{PIT_ACCESS_LSB}:
 *    @llrref{LLRQ_VPIT_WRITE_COUNT_01}
 *    1. Call @p load() with the arguments @p pit, @p index and @p value.
 * 3. Otherwise, if @p{ch->access} is equal to @p{PIT_ACCESS_MSB}:
 *    @llrref{LLRQ_VPIT_WRITE_COUNT_02}
 *    1. Call @p load() with the arguments @p pit, @p index and
 *       @p{(uint32_t) value << 8}.
 * 4. Otherwise, if @p{ch->write_msb} is false:
 *    @llrref{LLRQ_VPIT_WRITE_COUNT_03}
 *    1. Set @p{ch->written_lsb} to @p value.
 *    2. Set @p{ch->write_msb} to @p true.
 * 5. Otherwise: @llrref{LLRQ_VPIT_WRITE_COUNT_04}
 *    1. Set @p{ch->write_msb} to @p false.
 *    2. Call @p load() with the arguments @p pit, @p index and
 *       @p{(uint32_t) ch->written_lsb | ((uint32_t) value << 8)}.
 *
 * @calls
 * - load()
 */
static void write_count(vpit_t *pit, uint32_t index, uint8_t value)
{
    vpit_channel_t *ch = &pit->channel[index];

    if (ch->access == PIT_ACCESS_LSB) {
        load(pit, index, value);
    } else if (ch->access == PIT_ACCESS_MSB) {
        load(pit, index, (uint32_t) value << 8);
    } else if (!ch->write_msb) {
        ch->written_lsb = value;
        ch->write_msb = true;
    } else {
        ch->write_msb = false;
        load(pit, index, (uint32_t) ch->written_lsb
                         | ((uint32_t) value << 8));
    }
}

/**
 * @funcname read_count
 *
 * @description
 * Reads a byte of a channel's latched or current count, as its access mode
 * says.
 *
 * @params
 * @table
 * @row{ch, vpit_channel_t *, [in,out] The channel.}
 * @endtable
 *
 * @return The byte.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, uint16_t, The latched or current count}
 * @row{value, uint8_t, The byte read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_READ_COUNT_01}: @p read_count() shall give a byte of the
 *   latched or present count of a channel as its access mode says.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_READ_COUNT_01, LLRQ_VPIT_READ_COUNT_02,
 *     LLRQ_VPIT_READ_COUNT_03, LLRQ_VPIT_READ_COUNT_04,
 *     LLRQ_VPIT_READ_COUNT_05, LLRQ_VPIT_READ_COUNT_06}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_READ_COUNT_01}: If @p latched of the channel is true,
 *   @p read_count() shall take @p{latch} as the count.
 *   @traced_from{HLRQ_VPIT_READ_COUNT_01}
 * - @llrid{LLRQ_VPIT_READ_COUNT_02}: If @p latched of the channel is false,
 *   @p read_count() shall take the result of @p current_count() as the count.
 *   @traced_from{HLRQ_VPIT_READ_COUNT_01}
 * - @llrid{LLRQ_VPIT_READ_COUNT_03}: If @p access of the channel is
 *   @p{PIT_ACCESS_LSB}, @p read_count() shall return the low byte of the count
 *   and set @p latched to false.
 *   @traced_from{HLRQ_VPIT_READ_COUNT_01}
 * - @llrid{LLRQ_VPIT_READ_COUNT_04}: If @p access of the channel is
 *   @p{PIT_ACCESS_MSB}, @p read_count() shall return the high byte of the count
 *   and set @p latched to false.
 *   @traced_from{HLRQ_VPIT_READ_COUNT_01}
 * - @llrid{LLRQ_VPIT_READ_COUNT_05}: If @p access of the channel is neither
 *   @p{PIT_ACCESS_LSB} nor @p{PIT_ACCESS_MSB} and @p read_msb is false,
 *   @p read_count() shall return the low byte of the count and set @p read_msb
 *   to true.
 *   @traced_from{HLRQ_VPIT_READ_COUNT_01}
 * - @llrid{LLRQ_VPIT_READ_COUNT_06}: If @p access of the channel is neither
 *   @p{PIT_ACCESS_LSB} nor @p{PIT_ACCESS_MSB} and @p read_msb is true,
 *   @p read_count() shall return the high byte of the count and set @p read_msb
 *   and @p latched to false.
 *   @traced_from{HLRQ_VPIT_READ_COUNT_01}
 *
 * @design
 * 1. If @p{ch->latched} is true: @llrref{LLRQ_VPIT_READ_COUNT_01}
 *    1. Set @p count to @p{ch->latch}.
 * 2. Otherwise: @llrref{LLRQ_VPIT_READ_COUNT_02}
 *    1. Call @p current_count() with the argument @p ch, and store the result
 *       in @p count.
 * 3. If @p{ch->access} is equal to @p{PIT_ACCESS_LSB}:
 *    @llrref{LLRQ_VPIT_READ_COUNT_03}
 *    1. Set @p value to @p{(uint8_t) count}.
 *    2. Set @p{ch->latched} to @p false.
 * 4. Otherwise, if @p{ch->access} is equal to @p{PIT_ACCESS_MSB}:
 *    @llrref{LLRQ_VPIT_READ_COUNT_04}
 *    1. Set @p value to @p{(uint8_t) (count >> 8)}.
 *    2. Set @p{ch->latched} to @p false.
 * 5. Otherwise, if @p{ch->read_msb} is false: @llrref{LLRQ_VPIT_READ_COUNT_05}
 *    1. Set @p value to @p{(uint8_t) count}.
 *    2. Set @p{ch->read_msb} to @p true.
 * 6. Otherwise: @llrref{LLRQ_VPIT_READ_COUNT_06}
 *    1. Set @p value to @p{(uint8_t) (count >> 8)}.
 *    2. Set @p{ch->read_msb} to @p false.
 *    3. Set @p{ch->latched} to @p false.
 * 7. Return @p value. @llrref{LLRQ_VPIT_READ_COUNT_03},
 *    @llrref{LLRQ_VPIT_READ_COUNT_04}, @llrref{LLRQ_VPIT_READ_COUNT_05},
 *    @llrref{LLRQ_VPIT_READ_COUNT_06}
 *
 * @calls
 * - current_count()
 */
static uint8_t read_count(vpit_channel_t *ch)
{
    uint16_t count;
    uint8_t value;

    if (ch->latched) {
        count = ch->latch;
    } else {
        count = current_count(ch);
    }

    if (ch->access == PIT_ACCESS_LSB) {
        value = (uint8_t) count;
        ch->latched = false;
    } else if (ch->access == PIT_ACCESS_MSB) {
        value = (uint8_t) (count >> 8);
        ch->latched = false;
    } else if (!ch->read_msb) {
        value = (uint8_t) count;
        ch->read_msb = true;
    } else {
        value = (uint8_t) (count >> 8);
        ch->read_msb = false;
        ch->latched = false;
    }
    return value;
}

/**
 * @funcname vpit_write
 *
 * @description
 * Handles a write of the guest to a PIT port.
 *
 * @params
 * @table
 * @row{pit, vpit_t *, [in,out] The virtual PIT.}
 * @row{port, uint16_t, [in] The port, 0x40-0x43.}
 * @row{value, uint8_t, [in] The value written.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_VPIT_WRITE_01}: @p vpit_write() shall handle a write of a
 *   guest to a port of the timer.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_VPIT_WRITE_01, LLRQ_VPIT_VPIT_WRITE_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_VPIT_WRITE_01}: If @p port is @p{PIT_COMMAND},
 *   @p vpit_write() shall call @p pit_command() once with @p pit and @p value.
 *   @traced_from{HLRQ_VPIT_VPIT_WRITE_01}
 * - @llrid{LLRQ_VPIT_VPIT_WRITE_02}: If @p port is not @p{PIT_COMMAND},
 *   @p vpit_write() shall call @p write_count() once with @p pit, @p port minus
 *   @p{PIT_CHANNEL0} and @p value.
 *   @traced_from{HLRQ_VPIT_VPIT_WRITE_01}
 *
 * @design
 * 1. If @p port is equal to @p{PIT_COMMAND}: @llrref{LLRQ_VPIT_VPIT_WRITE_01}
 *    1. Call @p pit_command() with the arguments @p pit and @p value.
 * 2. Otherwise: @llrref{LLRQ_VPIT_VPIT_WRITE_02}
 *    1. Call @p write_count() with the arguments @p pit,
 *       @p{(uint32_t) port - PIT_CHANNEL0} and @p value.
 *
 * @calls
 * - pit_command()
 * - write_count()
 */
void vpit_write(vpit_t *pit, uint16_t port, uint8_t value)
{
    if (port == PIT_COMMAND) {
        pit_command(pit, value);
    } else {
        write_count(pit, (uint32_t) port - PIT_CHANNEL0, value);
    }
}

/**
 * @funcname vpit_read
 *
 * @description
 * Handles a read of the guest from a PIT port.
 *
 * @params
 * @table
 * @row{pit, vpit_t *, [in,out] The virtual PIT.}
 * @row{port, uint16_t, [in] The port, 0x40-0x43.}
 * @endtable
 *
 * @return A byte of the channel's count, or 0xFF for the command port.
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
 * - @hlrid{HLRQ_VPIT_VPIT_READ_01}: If a guest reads the port of a channel of
 *   the timer, @p vpit_read() shall return the next byte of the count of the
 *   channel.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_VPIT_READ_02}
 * - @hlrid{HLRQ_VPIT_VPIT_READ_02}: If a guest reads the command port of the
 *   timer, @p vpit_read() shall return @p{0xFF}.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_VPIT_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_VPIT_READ_01}: If @p port is @p{PIT_COMMAND},
 *   @p vpit_read() shall return @p{0xFF}, without calling @p read_count().
 *   @traced_from{HLRQ_VPIT_VPIT_READ_02}
 * - @llrid{LLRQ_VPIT_VPIT_READ_02}: If @p port is not @p{PIT_COMMAND},
 *   @p vpit_read() shall return the result of @p read_count() for the channel
 *   @p port minus @p{PIT_CHANNEL0} of @p pit.
 *   @traced_from{HLRQ_VPIT_VPIT_READ_01}
 *
 * @design
 * 1. Set @p value to @p{0xFFU}. @llrref{LLRQ_VPIT_VPIT_READ_01}
 * 2. If @p port is not equal to @p{PIT_COMMAND}:
 *    @llrref{LLRQ_VPIT_VPIT_READ_02}
 *    1. Call @p read_count() with the address of
 *       @p{pit->channel[(uint32_t) port - PIT_CHANNEL0]}, and store the result
 *       in @p value.
 * 3. Return @p value. @llrref{LLRQ_VPIT_VPIT_READ_01},
 *    @llrref{LLRQ_VPIT_VPIT_READ_02}
 *
 * @calls
 * - read_count()
 */
uint8_t vpit_read(vpit_t *pit, uint16_t port)
{
    uint8_t value = 0xFFU;   // The command port can't be read

    if (port != PIT_COMMAND) {
        value = read_count(&pit->channel[(uint32_t) port - PIT_CHANNEL0]);
    }
    return value;
}

/**
 * @funcname vpit_write_port_b
 *
 * @description
 * Handles a write of the guest to port B: the gate of channel 2 and the
 * speaker bit.
 *
 * @params
 * @table
 * @row{pit, vpit_t *, [in,out] The virtual PIT.}
 * @row{value, uint8_t, [in] The value written.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{gate, bool, The new gate of channel 2 (bit 0)}
 * @row{ch, vpit_channel_t *, Channel 2}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_VPIT_WRITE_PORT_B_01}: @p vpit_write_port_b() shall handle
 *   a write of a guest to port B: the gate of channel 2 and the speaker bit.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_VPIT_WRITE_PORT_B_01, LLRQ_VPIT_VPIT_WRITE_PORT_B_02,
 *     LLRQ_VPIT_VPIT_WRITE_PORT_B_03, LLRQ_VPIT_VPIT_WRITE_PORT_B_04}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_VPIT_WRITE_PORT_B_01}: @p vpit_write_port_b() shall set
 *   @p speaker of @p pit to true if @p{PORT_B_SPEAKER} is set in @p value and
 *   to false if it is not, and, after it has handled channel 2, @p gate2 to
 *   true if @p{PORT_B_GATE2} is set in @p value and to false if it is not.
 *   @traced_from{HLRQ_VPIT_VPIT_WRITE_PORT_B_01}
 * - @llrid{LLRQ_VPIT_VPIT_WRITE_PORT_B_02}: If @p{PORT_B_GATE2} is set in
 *   @p value and @p gate2 of @p pit is false, @p vpit_write_port_b() shall call
 *   @p start() once with channel 2 and true.
 *   @traced_from{HLRQ_VPIT_VPIT_WRITE_PORT_B_01}
 * - @llrid{LLRQ_VPIT_VPIT_WRITE_PORT_B_03}: If @p{PORT_B_GATE2} is not set in
 *   @p value, @p vpit_write_port_b() shall set @p counting of channel 2 to
 *   false.
 *   @traced_from{HLRQ_VPIT_VPIT_WRITE_PORT_B_01}
 * - @llrid{LLRQ_VPIT_VPIT_WRITE_PORT_B_04}: If @p{PORT_B_GATE2} is set in
 *   @p value and @p gate2 of @p pit is true, @p vpit_write_port_b() shall leave
 *   channel 2 as it is.
 *   @traced_from{HLRQ_VPIT_VPIT_WRITE_PORT_B_01}
 *
 * @design
 * 1. Set @p gate to @p{(value & PORT_B_GATE2) != 0U}.
 *    @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_01},
 *    @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_02},
 *    @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_03},
 *    @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_04}
 * 2. Set @p ch to the address of @p{pit->channel[2]}.
 *    @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_02},
 *    @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_03}
 * 3. Set @p{pit->speaker} to @p{(value & PORT_B_SPEAKER) != 0U}.
 *    @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_01}
 * 4. If @p gate is true and @p{pit->gate2} is false:
 *    @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_02}
 *    1. Call @p start() with the arguments @p ch and @p true.
 * 5. Otherwise, if @p gate is false: @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_03},
 *    @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_04}
 *    1. Set @p{ch->counting} to @p false.
 * 6. Set @p{pit->gate2} to @p gate. @llrref{LLRQ_VPIT_VPIT_WRITE_PORT_B_01}
 *
 * @calls
 * - start()
 */
void vpit_write_port_b(vpit_t *pit, uint8_t value)
{
    bool gate = (value & PORT_B_GATE2) != 0U;
    vpit_channel_t *ch = &pit->channel[2];

    pit->speaker = (value & PORT_B_SPEAKER) != 0U;
    if (gate && !pit->gate2) {
        start(ch, true);    // Rising edge: counting (re)starts
    } else if (!gate) {
        ch->counting = false;   // Gate off: channel 2 stops
    } else {
        // The gate stays on.
    }
    pit->gate2 = gate;
}

/**
 * @funcname vpit_read_port_b
 *
 * @description
 * Handles a read of the guest from port B: the gate and speaker bits, the
 * refresh toggle (about every 15 us) and the output of channel 2.
 *
 * @params
 * @table
 * @row{pit, const vpit_t *, [in] The virtual PIT.}
 * @endtable
 *
 * @return The value of port B.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint8_t, The value of port B}
 * @row{now, uint64_t, The time in PIT ticks}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIT_VPIT_READ_PORT_B_01}: @p vpit_read_port_b() shall give a
 *   guest port B: the gate and speaker bits, the refresh toggle and the output
 *   of channel 2.
 *   @traced_from{SRQ_HV_TMR_002}
 *   @traces_to{LLRQ_VPIT_VPIT_READ_PORT_B_01, LLRQ_VPIT_VPIT_READ_PORT_B_02,
 *     LLRQ_VPIT_VPIT_READ_PORT_B_03, LLRQ_VPIT_VPIT_READ_PORT_B_04,
 *     LLRQ_VPIT_VPIT_READ_PORT_B_05}
 *
 * @llr
 * - @llrid{LLRQ_VPIT_VPIT_READ_PORT_B_01}: If and only if @p gate2 of @p pit is
 *   true, @p vpit_read_port_b() shall set @p{PORT_B_GATE2} in the value that it
 *   returns.
 *   @traced_from{HLRQ_VPIT_VPIT_READ_PORT_B_01}
 * - @llrid{LLRQ_VPIT_VPIT_READ_PORT_B_02}: If and only if @p speaker of @p pit
 *   is true, @p vpit_read_port_b() shall set @p{PORT_B_SPEAKER} in the value
 *   that it returns.
 *   @traced_from{HLRQ_VPIT_VPIT_READ_PORT_B_01}
 * - @llrid{LLRQ_VPIT_VPIT_READ_PORT_B_03}: If and only if the result of
 *   @p hv_tsc_to_pit_ticks() for the result of @p x86_rdtsc(), divided by
 *   @p{REFRESH_PIT_TICKS}, is odd, @p vpit_read_port_b() shall set
 *   @p{PORT_B_REFRESH} in the value that it returns.
 *   @traced_from{HLRQ_VPIT_VPIT_READ_PORT_B_01}
 * - @llrid{LLRQ_VPIT_VPIT_READ_PORT_B_04}: If and only if @p output() returns
 *   true for channel 2, @p vpit_read_port_b() shall set @p{PORT_B_OUT2} in the
 *   value that it returns.
 *   @traced_from{HLRQ_VPIT_VPIT_READ_PORT_B_01}
 * - @llrid{LLRQ_VPIT_VPIT_READ_PORT_B_05}: @p vpit_read_port_b() shall return 0
 *   in the bits other than @p{PORT_B_GATE2}, @p{PORT_B_SPEAKER},
 *   @p{PORT_B_REFRESH} and @p{PORT_B_OUT2}.
 *   @traced_from{HLRQ_VPIT_VPIT_READ_PORT_B_01}
 *
 * @design
 * 1. Set @p value to @p{0U}. @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_05}
 * 2. Call @p hv_tsc_to_pit_ticks() with the argument @p x86_rdtsc(), and store
 *    the result in @p now. @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_03}
 * 3. If @p{pit->gate2} is true: @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_01}
 *    1. Set the bits @p{PORT_B_GATE2} in @p value.
 * 4. If @p{pit->speaker} is true: @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_02}
 *    1. Set the bits @p{PORT_B_SPEAKER} in @p value.
 * 5. If @p{((now / REFRESH_PIT_TICKS) % 2U)} is not equal to @p{0U}:
 *    @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_03}
 *    1. Set the bits @p{PORT_B_REFRESH} in @p value.
 * 6. If @p{output(&pit->channel[2])} is true:
 *    @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_04}
 *    1. Set the bits @p{PORT_B_OUT2} in @p value.
 * 7. Return @p value. @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_01},
 *    @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_02},
 *    @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_03},
 *    @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_04},
 *    @llrref{LLRQ_VPIT_VPIT_READ_PORT_B_05}
 *
 * @calls
 * - hv_tsc_to_pit_ticks()
 * - x86_rdtsc()
 * - output()
 */
uint8_t vpit_read_port_b(const vpit_t *pit)
{
    uint8_t value = 0U;
    uint64_t now = hv_tsc_to_pit_ticks(x86_rdtsc());

    if (pit->gate2) {
        value |= PORT_B_GATE2;
    }
    if (pit->speaker) {
        value |= PORT_B_SPEAKER;
    }
    if (((now / REFRESH_PIT_TICKS) % 2U) != 0U) {
        value |= PORT_B_REFRESH;
    }
    if (output(&pit->channel[2])) {
        value |= PORT_B_OUT2;
    }
    return value;
}
