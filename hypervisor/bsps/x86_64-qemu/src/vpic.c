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
 * hypervisor/arch/x86_64/vpic.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps).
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
 * conditional operator; chip_of() and vpic_read() name the bits of a port that
 * give the PIC (PIC_PORT_MASK).
 */

/**
 * @file
 * Virtual 8259A PIC pair (master at 0x20, slave at 0xA0, cascaded on
 * IRQ 2), as far as JetOS and similar guests use it: initialization
 * (ICW1-ICW4), the mask (OCW1), non-specific and specific EOI (OCW2), reading
 * IRR or ISR (OCW3), and automatic EOI. Interrupts are edge-triggered with
 * fixed priorities (IRQ 0 highest). Rotation, special mask mode and polling
 * are not emulated.
 */

#include <arch/internal.h>

/**
 * @funcname chip_reset
 *
 * @description
 * Resets one virtual PIC chip: nothing requested or in service, everything
 * masked, not in initialization.
 *
 * @params
 * @table
 * @row{chip, vpic_chip_t *, [out] The chip.}
 * @row{vector_base, uint8_t, [in] The vector of its IRQ 0.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_CHIP_RESET_01}: @p chip_reset() shall reset one emulated
 *   8259A chip: nothing requested or in service, all IRQs masked, not in
 *   initialization.
 *   @traced_from{SRQ_HV_INT_006}
 *   @traces_to{LLRQ_VPIC_CHIP_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_CHIP_RESET_01}: @p chip_reset() shall set, in the chip,
 *   @p irr and @p isr to 0, @p imr to @p{0xFF}, @p vector_base to the argument
 *   @p vector_base, @p init_step to @p{STEP_NONE}, and @p single,
 *   @p icw4_needed, @p read_isr and @p auto_eoi to false.
 *   @traced_from{HLRQ_VPIC_CHIP_RESET_01}
 *
 * @design
 * 1. Set @p{chip->irr} to @p{0U}. @llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 2. Set @p{chip->isr} to @p{0U}. @llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 3. Set @p{chip->imr} to @p{0xFFU}. @llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 4. Set @p{chip->vector_base} to @p vector_base.
 *    @llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 5. Set @p{chip->init_step} to @p{STEP_NONE}. @llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 6. Set @p{chip->single} to @p false. @llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 7. Set @p{chip->icw4_needed} to @p false. @llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 8. Set @p{chip->read_isr} to @p false. @llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 9. Set @p{chip->auto_eoi} to @p false. @llrref{LLRQ_VPIC_CHIP_RESET_01}
 *
 * @calls
 * None.
 */
static void chip_reset(vpic_chip_t *chip, uint8_t vector_base)
{
    chip->irr = 0U;
    chip->isr = 0U;
    chip->imr = 0xFFU;
    chip->vector_base = vector_base;
    chip->init_step = STEP_NONE;
    chip->single = false;
    chip->icw4_needed = false;
    chip->read_isr = false;
    chip->auto_eoi = false;
}

/**
 * @funcname vpic_reset
 *
 * @description
 * Resets the virtual PIC pair of a VM, as at power-on (on load and reset).
 *
 * @params
 * @table
 * @row{pic, vpic_t *, [out] The virtual PIC pair.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_VPIC_RESET_01}: @p vpic_reset() shall reset the emulated
 *   8259A pair of a VM as at power-on, when the VM is loaded.
 *   @traced_from{SRQ_HV_INT_006, SRQ_HV_VM_004}
 *   @traces_to{LLRQ_VPIC_VPIC_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_VPIC_RESET_01}: @p vpic_reset() shall call @p chip_reset()
 *   once with @p{pic->chip[0]} and @p{0x08}, and once with @p{pic->chip[1]} and
 *   @p{0x70}.
 *   @traced_from{HLRQ_VPIC_VPIC_RESET_01}
 *
 * @design
 * 1. Call @p chip_reset() with the arguments the address of @p{pic->chip[0]}
 *    and @p{0x08U}. @llrref{LLRQ_VPIC_VPIC_RESET_01}
 * 2. Call @p chip_reset() with the arguments the address of @p{pic->chip[1]}
 *    and @p{0x70U}. @llrref{LLRQ_VPIC_VPIC_RESET_01}
 *
 * @calls
 * - chip_reset()
 */
void vpic_reset(vpic_t *pic)
{
    // The BIOS's vectors; guests program their own.
    chip_reset(&pic->chip[0], 0x08U);
    chip_reset(&pic->chip[1], 0x70U);
}

/**
 * @funcname chip_of
 *
 * @description
 * Returns the chip that a PIC port belongs to.
 *
 * @params
 * @table
 * @row{pic, vpic_t *, [in] The virtual PIC pair.}
 * @row{port, uint16_t, [in] The port: 0x20-0x21 or 0xA0-0xA1.}
 * @endtable
 *
 * @return The slave for 0xAx, the master otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_CHIP_OF_01}: @p chip_of() shall give the chip that a PIC
 *   port belongs to.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_CHIP_OF_01, LLRQ_VPIC_CHIP_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_CHIP_OF_01}: If the bits @p{PIC_PORT_MASK} of @p port are
 *   equal to @p{PIC_SLAVE}, @p chip_of() shall return the address of
 *   @p{pic->chip[1]}.
 *   @traced_from{HLRQ_VPIC_CHIP_OF_01}
 * - @llrid{LLRQ_VPIC_CHIP_OF_02}: If the bits @p{PIC_PORT_MASK} of @p port are
 *   not equal to @p{PIC_SLAVE}, @p chip_of() shall return the address of
 *   @p{pic->chip[0]}.
 *   @traced_from{HLRQ_VPIC_CHIP_OF_01}
 *
 * @design
 * 1. If @p{(port & PIC_PORT_MASK)} is equal to @p{PIC_SLAVE}:
 *    @llrref{LLRQ_VPIC_CHIP_OF_01}
 *    1. Return the address of @p{pic->chip[1]}.
 * 2. Otherwise: @llrref{LLRQ_VPIC_CHIP_OF_02}
 *    1. Return the address of @p{pic->chip[0]}.
 *
 * @calls
 * None.
 */
static vpic_chip_t *chip_of(vpic_t *pic, uint16_t port)
{
    if ((port & PIC_PORT_MASK) == PIC_SLAVE) {
        return &pic->chip[1];
    } else {
        return &pic->chip[0];
    }
}

/**
 * @funcname first_bit
 *
 * @description
 * Returns the lowest set bit of an 8-bit register: the IRQ of highest
 * priority.
 *
 * @params
 * @table
 * @row{bits, uint8_t, [in] The register.}
 * @endtable
 *
 * @return The bit number, or 8 if no bit is set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{n, uint32_t, The bit being checked}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_FIRST_BIT_01}: If a bit of an 8-bit register is set,
 *   @p first_bit() shall return the number of its lowest set bit, the IRQ of
 *   highest priority.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_FIRST_BIT_01}
 * - @hlrid{HLRQ_VPIC_FIRST_BIT_02}: If no bit of an 8-bit register is set,
 *   @p first_bit() shall return @p{PIC_IRQS} (8).
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_FIRST_BIT_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_FIRST_BIT_01}: If one of the bits 0 to @p{PIC_IRQS} minus
 *   1 of @p bits is set, @p first_bit() shall return the number of the lowest
 *   of them that is set.
 *   @traced_from{HLRQ_VPIC_FIRST_BIT_01}
 * - @llrid{LLRQ_VPIC_FIRST_BIT_02}: If none of the bits 0 to @p{PIC_IRQS} minus
 *   1 of @p bits is set, @p first_bit() shall return @p{PIC_IRQS}.
 *   @traced_from{HLRQ_VPIC_FIRST_BIT_02}
 *
 * @design
 * 1. Set @p n to @p{0U}. @llrref{LLRQ_VPIC_FIRST_BIT_01},
 *    @llrref{LLRQ_VPIC_FIRST_BIT_02}
 * 2. While @p n is less than @p{PIC_IRQS} and @p{(bits & (1U << n))} is equal
 *    to @p{0U}: @llrref{LLRQ_VPIC_FIRST_BIT_01},
 *    @llrref{LLRQ_VPIC_FIRST_BIT_02}
 *    1. Increment @p n.
 * 3. Return @p n. @llrref{LLRQ_VPIC_FIRST_BIT_01},
 *    @llrref{LLRQ_VPIC_FIRST_BIT_02}
 *
 * @calls
 * None.
 */
static uint32_t first_bit(uint8_t bits)
{
    uint32_t n = 0U;

    while ((n < PIC_IRQS) && ((bits & (1U << n)) == 0U)) {
        n++;
    }
    return n;
}

/**
 * @funcname pic_command
 *
 * @description
 * Handles a write to a chip's command port: ICW1 (start of
 * initialization), OCW3 (register to read) or OCW2 (end of interrupt).
 *
 * @params
 * @table
 * @row{chip, vpic_chip_t *, [out] The chip.}
 * @row{value, uint8_t, [in] The value written.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{n, uint32_t, The in-service IRQ of highest priority}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_PIC_COMMAND_01}: @p pic_command() shall handle a write to
 *   the command port of a chip: the start of an initialization, the choice of
 *   the register to read, or an end of interrupt (non-specific or specific).
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_PIC_COMMAND_01, LLRQ_VPIC_PIC_COMMAND_02,
 *     LLRQ_VPIC_PIC_COMMAND_03, LLRQ_VPIC_PIC_COMMAND_04,
 *     LLRQ_VPIC_PIC_COMMAND_05, LLRQ_VPIC_PIC_COMMAND_06}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_PIC_COMMAND_01}: If @p{ICW1_INIT} is set in @p value,
 *   @p pic_command() shall set @p irr, @p isr and @p imr of the chip to 0,
 *   @p read_isr and @p auto_eoi to false, and @p init_step to @p{STEP_ICW2}.
 *   @traced_from{HLRQ_VPIC_PIC_COMMAND_01}
 * - @llrid{LLRQ_VPIC_PIC_COMMAND_02}: If @p{ICW1_INIT} is set in @p value,
 *   @p pic_command() shall set @p single to true if @p{ICW1_SINGLE} is set in
 *   @p value and to false if it is not, and @p icw4_needed to true if
 *   @p{ICW1_ICW4} is set in @p value and to false if it is not.
 *   @traced_from{HLRQ_VPIC_PIC_COMMAND_01}
 * - @llrid{LLRQ_VPIC_PIC_COMMAND_03}: If @p{ICW1_INIT} is not set in @p value,
 *   the bits @p{OCW3_MASK} of @p value are @p{OCW3_SELECT} and
 *   @p{OCW3_READ_REGISTER} is set in @p value, @p pic_command() shall set
 *   @p read_isr to true if @p{OCW3_READ_ISR} is set in @p value, and to false
 *   if it is not.
 *   @traced_from{HLRQ_VPIC_PIC_COMMAND_01}
 * - @llrid{LLRQ_VPIC_PIC_COMMAND_04}: If @p{ICW1_INIT} is not set in @p value,
 *   the bits @p{OCW3_MASK} of @p value are not @p{OCW3_SELECT}, the bits
 *   @p{OCW2_EOI_MASK} of @p value are @p{OCW2_EOI} and a bit is set in @p isr,
 *   @p pic_command() shall clear the lowest bit that is set in @p isr (@p
 *   first_bit()).
 *   @traced_from{HLRQ_VPIC_PIC_COMMAND_01}
 * - @llrid{LLRQ_VPIC_PIC_COMMAND_05}: If @p{ICW1_INIT} is not set in @p value,
 *   the bits @p{OCW3_MASK} of @p value are not @p{OCW3_SELECT} and the bits
 *   @p{OCW2_EOI_MASK} of @p value are @p{OCW2_EOI | OCW2_SPECIFIC},
 *   @p pic_command() shall clear the bit of @p isr whose number is in the bits
 *   @p{OCW2_LEVEL} of @p value.
 *   @traced_from{HLRQ_VPIC_PIC_COMMAND_01}
 * - @llrid{LLRQ_VPIC_PIC_COMMAND_06}: If @p{ICW1_INIT} is not set in @p value,
 *   and the bits @p{OCW3_MASK} of @p value are @p{OCW3_SELECT} while
 *   @p{OCW3_READ_REGISTER} is not set, or the bits @p{OCW2_EOI_MASK} of
 *   @p value are @p{OCW2_EOI} while no bit is set in @p isr, or @p value is
 *   none of these commands, @p pic_command() shall leave the chip as it is.
 *   @traced_from{HLRQ_VPIC_PIC_COMMAND_01}
 *
 * @design
 * 1. If @p{(value & ICW1_INIT)} is not equal to @p{0U}:
 *    @llrref{LLRQ_VPIC_PIC_COMMAND_01}, @llrref{LLRQ_VPIC_PIC_COMMAND_02}
 *    1. Set @p{chip->irr} to @p{0U}. @llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    2. Set @p{chip->isr} to @p{0U}. @llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    3. Set @p{chip->imr} to @p{0U}. @llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    4. Set @p{chip->read_isr} to @p false. @llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    5. Set @p{chip->auto_eoi} to @p false. @llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    6. Set @p{chip->single} to @p{(value & ICW1_SINGLE) != 0U}.
 *       @llrref{LLRQ_VPIC_PIC_COMMAND_02}
 *    7. Set @p{chip->icw4_needed} to @p{(value & ICW1_ICW4) != 0U}.
 *       @llrref{LLRQ_VPIC_PIC_COMMAND_02}
 *    8. Set @p{chip->init_step} to @p{STEP_ICW2}.
 *       @llrref{LLRQ_VPIC_PIC_COMMAND_01}
 * 2. Otherwise, if @p{(value & OCW3_MASK)} is equal to @p{OCW3_SELECT}:
 *    @llrref{LLRQ_VPIC_PIC_COMMAND_03}, @llrref{LLRQ_VPIC_PIC_COMMAND_06}
 *    1. If @p{(value & OCW3_READ_REGISTER)} is not equal to @p{0U}:
 *       @llrref{LLRQ_VPIC_PIC_COMMAND_03}
 *       1. Set @p{chip->read_isr} to @p{(value & OCW3_READ_ISR) != 0U}.
 * 3. Otherwise, if @p{(value & OCW2_EOI_MASK)} is equal to @p{OCW2_EOI}:
 *    @llrref{LLRQ_VPIC_PIC_COMMAND_04}, @llrref{LLRQ_VPIC_PIC_COMMAND_06}
 *    1. Call @p first_bit() with the argument @p{chip->isr}, and store the
 *       result in @p n.
 *    2. If @p n is less than @p{PIC_IRQS}: @llrref{LLRQ_VPIC_PIC_COMMAND_04}
 *       1. Keep only the bits @p{(uint8_t) ~(1U << n)} of @p{chip->isr}.
 * 4. Otherwise, if @p{(value & OCW2_EOI_MASK)} is equal to
 *    @p{(OCW2_EOI | OCW2_SPECIFIC)}: @llrref{LLRQ_VPIC_PIC_COMMAND_05},
 *    @llrref{LLRQ_VPIC_PIC_COMMAND_06}
 *    1. Keep only the bits @p{(uint8_t) ~(1U << (value & OCW2_LEVEL))} of
 *       @p{chip->isr}.
 *
 * @calls
 * - first_bit()
 */
static void pic_command(vpic_chip_t *chip, uint8_t value)
{
    if ((value & ICW1_INIT) != 0U) {
        chip->irr = 0U;
        chip->isr = 0U;
        chip->imr = 0U;
        chip->read_isr = false;
        chip->auto_eoi = false;
        chip->single = (value & ICW1_SINGLE) != 0U;
        chip->icw4_needed = (value & ICW1_ICW4) != 0U;
        chip->init_step = STEP_ICW2;
    } else if ((value & OCW3_MASK) == OCW3_SELECT) {
        if ((value & OCW3_READ_REGISTER) != 0U) {
            chip->read_isr = (value & OCW3_READ_ISR) != 0U;
        }
    } else if ((value & OCW2_EOI_MASK) == OCW2_EOI) {
        uint32_t n = first_bit(chip->isr);

        if (n < PIC_IRQS) {
            chip->isr &= (uint8_t) ~(1U << n);
        }
    } else if ((value & OCW2_EOI_MASK) == (OCW2_EOI | OCW2_SPECIFIC)) {
        chip->isr &= (uint8_t) ~(1U << (value & OCW2_LEVEL));
    } else {
        // Rotation and priority commands are ignored.
    }
}

/**
 * @funcname pic_data
 *
 * @description
 * Handles a write to a chip's data port: the next initialization word
 * (ICW2-ICW4) during initialization, otherwise the mask (OCW1).
 *
 * @params
 * @table
 * @row{chip, vpic_chip_t *, [in,out] The chip.}
 * @row{value, uint8_t, [in] The value written.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{step, uint8_t, The initialization word expected}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_PIC_DATA_01}: @p pic_data() shall handle a write to the
 *   data port of a chip: the next initialization word, or the interrupt mask.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_PIC_DATA_01, LLRQ_VPIC_PIC_DATA_02,
 *     LLRQ_VPIC_PIC_DATA_03, LLRQ_VPIC_PIC_DATA_04, LLRQ_VPIC_PIC_DATA_05,
 *     LLRQ_VPIC_PIC_DATA_06, LLRQ_VPIC_PIC_DATA_07, LLRQ_VPIC_PIC_DATA_08}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_PIC_DATA_01}: If @p init_step of the chip is
 *   @p{STEP_ICW2}, @p pic_data() shall set @p vector_base to @p value with its
 *   low 3 bits cleared.
 *   @traced_from{HLRQ_VPIC_PIC_DATA_01}
 * - @llrid{LLRQ_VPIC_PIC_DATA_02}: If @p init_step is @p{STEP_ICW2} and
 *   @p single is false, @p pic_data() shall set @p init_step to @p{STEP_ICW3}.
 *   @traced_from{HLRQ_VPIC_PIC_DATA_01}
 * - @llrid{LLRQ_VPIC_PIC_DATA_03}: If @p init_step is @p{STEP_ICW2}, @p single
 *   is true and @p icw4_needed is true, @p pic_data() shall set @p init_step to
 *   @p{STEP_ICW4}.
 *   @traced_from{HLRQ_VPIC_PIC_DATA_01}
 * - @llrid{LLRQ_VPIC_PIC_DATA_04}: If @p init_step is @p{STEP_ICW2}, @p single
 *   is true and @p icw4_needed is false, @p pic_data() shall set @p init_step
 *   to @p{STEP_NONE}.
 *   @traced_from{HLRQ_VPIC_PIC_DATA_01}
 * - @llrid{LLRQ_VPIC_PIC_DATA_05}: If @p init_step is @p{STEP_ICW3} and
 *   @p icw4_needed is true, @p pic_data() shall set @p init_step to
 *   @p{STEP_ICW4}.
 *   @traced_from{HLRQ_VPIC_PIC_DATA_01}
 * - @llrid{LLRQ_VPIC_PIC_DATA_06}: If @p init_step is @p{STEP_ICW3} and
 *   @p icw4_needed is false, @p pic_data() shall set @p init_step to
 *   @p{STEP_NONE}.
 *   @traced_from{HLRQ_VPIC_PIC_DATA_01}
 * - @llrid{LLRQ_VPIC_PIC_DATA_07}: If @p init_step is @p{STEP_ICW4},
 *   @p pic_data() shall set @p auto_eoi to true if @p{ICW4_AUTO_EOI} is set in
 *   @p value and to false if it is not, and @p init_step to @p{STEP_NONE}.
 *   @traced_from{HLRQ_VPIC_PIC_DATA_01}
 * - @llrid{LLRQ_VPIC_PIC_DATA_08}: If @p init_step is none of @p{STEP_ICW2},
 *   @p{STEP_ICW3} and @p{STEP_ICW4}, @p pic_data() shall set @p imr to
 *   @p value.
 *   @traced_from{HLRQ_VPIC_PIC_DATA_01}
 *
 * @design
 * 1. Set @p step to @p{chip->init_step}. @llrref{LLRQ_VPIC_PIC_DATA_01},
 *    @llrref{LLRQ_VPIC_PIC_DATA_02}, @llrref{LLRQ_VPIC_PIC_DATA_03},
 *    @llrref{LLRQ_VPIC_PIC_DATA_04}, @llrref{LLRQ_VPIC_PIC_DATA_05},
 *    @llrref{LLRQ_VPIC_PIC_DATA_06}, @llrref{LLRQ_VPIC_PIC_DATA_07},
 *    @llrref{LLRQ_VPIC_PIC_DATA_08}
 * 2. If @p step is equal to @p{STEP_ICW2}: @llrref{LLRQ_VPIC_PIC_DATA_01},
 *    @llrref{LLRQ_VPIC_PIC_DATA_02}, @llrref{LLRQ_VPIC_PIC_DATA_03},
 *    @llrref{LLRQ_VPIC_PIC_DATA_04}
 *    1. Set @p{chip->vector_base} to @p{(uint8_t) (value & 0xF8U)}.
 *       @llrref{LLRQ_VPIC_PIC_DATA_01}
 *    2. If @p{chip->single} is false: @llrref{LLRQ_VPIC_PIC_DATA_02}
 *       1. Set @p{chip->init_step} to @p{STEP_ICW3}.
 *    3. Otherwise, if @p{chip->icw4_needed} is true:
 *       @llrref{LLRQ_VPIC_PIC_DATA_03}
 *       1. Set @p{chip->init_step} to @p{STEP_ICW4}.
 *    4. Otherwise: @llrref{LLRQ_VPIC_PIC_DATA_04}
 *       1. Set @p{chip->init_step} to @p{STEP_NONE}.
 * 3. Otherwise, if @p step is equal to @p{STEP_ICW3}:
 *    @llrref{LLRQ_VPIC_PIC_DATA_05}, @llrref{LLRQ_VPIC_PIC_DATA_06}
 *    1. If @p{chip->icw4_needed} is true: @llrref{LLRQ_VPIC_PIC_DATA_05}
 *       1. Set @p{chip->init_step} to @p{STEP_ICW4}.
 *    2. Otherwise: @llrref{LLRQ_VPIC_PIC_DATA_06}
 *       1. Set @p{chip->init_step} to @p{STEP_NONE}.
 * 4. Otherwise, if @p step is equal to @p{STEP_ICW4}:
 *    @llrref{LLRQ_VPIC_PIC_DATA_07}
 *    1. Set @p{chip->auto_eoi} to @p{(value & ICW4_AUTO_EOI) != 0U}.
 *    2. Set @p{chip->init_step} to @p{STEP_NONE}.
 * 5. Otherwise: @llrref{LLRQ_VPIC_PIC_DATA_08}
 *    1. Set @p{chip->imr} to @p value.
 *
 * @calls
 * None.
 */
static void pic_data(vpic_chip_t *chip, uint8_t value)
{
    uint8_t step = chip->init_step;

    if (step == STEP_ICW2) {
        // Vector of IRQ 0 of the chip (the low 3 bits are the IRQ).
        chip->vector_base = (uint8_t) (value & 0xF8U);
        if (!chip->single) {
            chip->init_step = STEP_ICW3;
        } else if (chip->icw4_needed) {
            chip->init_step = STEP_ICW4;
        } else {
            chip->init_step = STEP_NONE;
        }
    } else if (step == STEP_ICW3) {
        // The cascade wiring is fixed (slave on IRQ 2): nothing to keep.
        if (chip->icw4_needed) {
            chip->init_step = STEP_ICW4;
        } else {
            chip->init_step = STEP_NONE;
        }
    } else if (step == STEP_ICW4) {
        chip->auto_eoi = (value & ICW4_AUTO_EOI) != 0U;
        chip->init_step = STEP_NONE;
    } else {
        chip->imr = value;  // OCW1
    }
}

/**
 * @funcname vpic_write
 *
 * @description
 * Handles a write of the guest to a PIC port.
 *
 * @params
 * @table
 * @row{pic, vpic_t *, [in] The virtual PIC pair.}
 * @row{port, uint16_t, [in] The port.}
 * @row{value, uint8_t, [in] The value written.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{chip, vpic_chip_t *, The chip of the port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_VPIC_WRITE_01}: @p vpic_write() shall handle a write of a
 *   guest to a PIC port.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_VPIC_WRITE_01, LLRQ_VPIC_VPIC_WRITE_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_VPIC_WRITE_01}: If bit 0 of @p port is 0, @p vpic_write()
 *   shall call @p pic_command() once with the chip of the port (@p chip_of())
 *   and @p value.
 *   @traced_from{HLRQ_VPIC_VPIC_WRITE_01}
 * - @llrid{LLRQ_VPIC_VPIC_WRITE_02}: If bit 0 of @p port is 1, @p vpic_write()
 *   shall call @p pic_data() once with the chip of the port (@p chip_of()) and
 *   @p value.
 *   @traced_from{HLRQ_VPIC_VPIC_WRITE_01}
 *
 * @design
 * 1. Call @p chip_of() with the arguments @p pic and @p port, and store the
 *    result in @p chip. @llrref{LLRQ_VPIC_VPIC_WRITE_01},
 *    @llrref{LLRQ_VPIC_VPIC_WRITE_02}
 * 2. If @p{(port & 1U)} is equal to @p{0U}: @llrref{LLRQ_VPIC_VPIC_WRITE_01}
 *    1. Call @p pic_command() with the arguments @p chip and @p value.
 * 3. Otherwise: @llrref{LLRQ_VPIC_VPIC_WRITE_02}
 *    1. Call @p pic_data() with the arguments @p chip and @p value.
 *
 * @calls
 * - chip_of()
 * - pic_command()
 * - pic_data()
 */
void vpic_write(vpic_t *pic, uint16_t port, uint8_t value)
{
    vpic_chip_t *chip = chip_of(pic, port);

    if ((port & 1U) == 0U) {
        pic_command(chip, value);
    } else {
        pic_data(chip, value);
    }
}

/**
 * @funcname vpic_read
 *
 * @description
 * Handles a read of the guest from a PIC port: the mask from the data port,
 * the IRR or ISR (as selected by OCW3) from the command port.
 *
 * @params
 * @table
 * @row{pic, const vpic_t *, [in] The virtual PIC pair.}
 * @row{port, uint16_t, [in] The port.}
 * @endtable
 *
 * @return The value read.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{chip, const vpic_chip_t *, The chip of the port}
 * @row{value, uint8_t, The value read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_VPIC_READ_01}: If a guest reads the data port of a chip of
 *   the pair, @p vpic_read() shall return the mask of the chip.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_VPIC_READ_01, LLRQ_VPIC_VPIC_READ_02,
 *     LLRQ_VPIC_VPIC_READ_03}
 * - @hlrid{HLRQ_VPIC_VPIC_READ_02}: If a guest reads the command port of a chip
 *   that selected the service register, @p vpic_read() shall return the service
 *   register of the chip.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_VPIC_READ_01, LLRQ_VPIC_VPIC_READ_02,
 *     LLRQ_VPIC_VPIC_READ_04}
 * - @hlrid{HLRQ_VPIC_VPIC_READ_03}: If a guest reads the command port of a chip
 *   that selected the request register, @p vpic_read() shall return the request
 *   register of the chip.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_VPIC_READ_01, LLRQ_VPIC_VPIC_READ_02,
 *     LLRQ_VPIC_VPIC_READ_05}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_VPIC_READ_01}: If the bits @p{PIC_PORT_MASK} of @p port
 *   are equal to @p{PIC_SLAVE}, @p vpic_read() shall read the chip
 *   @p{pic->chip[1]}.
 *   @traced_from{HLRQ_VPIC_VPIC_READ_01, HLRQ_VPIC_VPIC_READ_02,
 *     HLRQ_VPIC_VPIC_READ_03}
 * - @llrid{LLRQ_VPIC_VPIC_READ_02}: If the bits @p{PIC_PORT_MASK} of @p port
 *   are not equal to @p{PIC_SLAVE}, @p vpic_read() shall read the chip
 *   @p{pic->chip[0]}.
 *   @traced_from{HLRQ_VPIC_VPIC_READ_01, HLRQ_VPIC_VPIC_READ_02,
 *     HLRQ_VPIC_VPIC_READ_03}
 * - @llrid{LLRQ_VPIC_VPIC_READ_03}: If bit 0 of @p port is 1, @p vpic_read()
 *   shall return @p imr of the chip.
 *   @traced_from{HLRQ_VPIC_VPIC_READ_01}
 * - @llrid{LLRQ_VPIC_VPIC_READ_04}: If bit 0 of @p port is 0 and @p read_isr of
 *   the chip is true, @p vpic_read() shall return @p isr of the chip.
 *   @traced_from{HLRQ_VPIC_VPIC_READ_02}
 * - @llrid{LLRQ_VPIC_VPIC_READ_05}: If bit 0 of @p port is 0 and @p read_isr of
 *   the chip is false, @p vpic_read() shall return @p irr of the chip.
 *   @traced_from{HLRQ_VPIC_VPIC_READ_03}
 *
 * @design
 * 1. If @p{(port & PIC_PORT_MASK)} is equal to @p{PIC_SLAVE}:
 *    @llrref{LLRQ_VPIC_VPIC_READ_01}
 *    1. Set @p chip to the address of @p{pic->chip[1]}.
 * 2. Otherwise: @llrref{LLRQ_VPIC_VPIC_READ_02}
 *    1. Set @p chip to the address of @p{pic->chip[0]}.
 * 3. If @p{(port & 1U)} is not equal to @p{0U}: @llrref{LLRQ_VPIC_VPIC_READ_03}
 *    1. Set @p value to @p{chip->imr}.
 * 4. Otherwise, if @p{chip->read_isr} is true: @llrref{LLRQ_VPIC_VPIC_READ_04}
 *    1. Set @p value to @p{chip->isr}.
 * 5. Otherwise: @llrref{LLRQ_VPIC_VPIC_READ_05}
 *    1. Set @p value to @p{chip->irr}.
 * 6. Return @p value. @llrref{LLRQ_VPIC_VPIC_READ_03},
 *    @llrref{LLRQ_VPIC_VPIC_READ_04}, @llrref{LLRQ_VPIC_VPIC_READ_05}
 *
 * @calls
 * None.
 */
uint8_t vpic_read(const vpic_t *pic, uint16_t port)
{
    const vpic_chip_t *chip;
    uint8_t value;

    if ((port & PIC_PORT_MASK) == PIC_SLAVE) {
        chip = &pic->chip[1];
    } else {
        chip = &pic->chip[0];
    }

    if ((port & 1U) != 0U) {
        value = chip->imr;
    } else if (chip->read_isr) {
        value = chip->isr;
    } else {
        value = chip->irr;
    }
    return value;
}

/**
 * @funcname vpic_raise
 *
 * @description
 * Requests an interrupt (edge-triggered): sets its bit in the request
 * register of its chip.
 *
 * @params
 * @table
 * @row{pic, vpic_t *, [in,out] The virtual PIC pair.}
 * @row{irq, uint32_t, [in] The IRQ, 0-15.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_VPIC_RAISE_01}: @p vpic_raise() shall request an interrupt
 *   of the emulated pair.
 *   @traced_from{SRQ_HV_INT_001, SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_VPIC_VPIC_RAISE_01, LLRQ_VPIC_VPIC_RAISE_02,
 *     LLRQ_VPIC_VPIC_RAISE_03}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_VPIC_RAISE_01}: If @p irq is less than @p{PIC_IRQS},
 *   @p vpic_raise() shall set bit @p irq of @p irr of @p{pic->chip[0]}.
 *   @traced_from{HLRQ_VPIC_VPIC_RAISE_01}
 * - @llrid{LLRQ_VPIC_VPIC_RAISE_02}: If @p irq is @p{PIC_IRQS} or more and less
 *   than 2 times @p{PIC_IRQS}, @p vpic_raise() shall set bit @p irq minus
 *   @p{PIC_IRQS} of @p irr of @p{pic->chip[1]}.
 *   @traced_from{HLRQ_VPIC_VPIC_RAISE_01}
 * - @llrid{LLRQ_VPIC_VPIC_RAISE_03}: If @p irq is 2 times @p{PIC_IRQS} or more,
 *   @p vpic_raise() shall leave both chips as they are.
 *   @traced_from{HLRQ_VPIC_VPIC_RAISE_01}
 *
 * @design
 * 1. If @p irq is less than @p{PIC_IRQS}: @llrref{LLRQ_VPIC_VPIC_RAISE_01}
 *    1. Set the bits @p{(uint8_t) (1U << irq)} in @p{pic->chip[0].irr}.
 * 2. Otherwise, if @p irq is less than @p{(2U * PIC_IRQS)}:
 *    @llrref{LLRQ_VPIC_VPIC_RAISE_02}, @llrref{LLRQ_VPIC_VPIC_RAISE_03}
 *    1. Set the bits @p{(uint8_t) (1U << (irq - PIC_IRQS))} in
 *       @p{pic->chip[1].irr}.
 *
 * @calls
 * None.
 */
void vpic_raise(vpic_t *pic, uint32_t irq)
{
    if (irq < PIC_IRQS) {
        pic->chip[0].irr |= (uint8_t) (1U << irq);
    } else if (irq < (2U * PIC_IRQS)) {
        pic->chip[1].irr |= (uint8_t) (1U << (irq - PIC_IRQS));
    } else {
        // No such IRQ.
    }
}

/**
 * @funcname chip_request
 *
 * @description
 * Returns a chip's request of highest priority that is unmasked and not
 * blocked by an interrupt in service at the same or a higher priority.
 *
 * @params
 * @table
 * @row{chip, const vpic_chip_t *, [in] The chip.}
 * @row{extra, uint8_t, [in] Request bits to add (the slave's request on the
 *   master's IRQ 2).}
 * @endtable
 *
 * @return The IRQ of the request, or 8 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{unmasked, uint8_t, The IRQs not masked}
 * @row{request, uint32_t, The unmasked request of highest priority}
 * @row{in_service, uint32_t, The in-service IRQ of highest priority}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_CHIP_REQUEST_01}: If a chip has a request that is unmasked
 *   and not blocked by an interrupt in service at the same or a higher
 *   priority, @p chip_request() shall return the IRQ of the highest priority
 *   one.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_CHIP_REQUEST_01}
 * - @hlrid{HLRQ_VPIC_CHIP_REQUEST_02}: If a chip has no request that is
 *   unmasked and not blocked by an interrupt in service at the same or a higher
 *   priority, @p chip_request() shall return @p{PIC_IRQS} (8).
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_CHIP_REQUEST_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_CHIP_REQUEST_01}: If the lowest bit that is set in @p irr
 *   or in @p extra and is not set in @p imr has a lower number than the lowest
 *   bit that is set in @p isr (@p{PIC_IRQS} if no bit is set in @p isr), both
 *   found with @p first_bit(), @p chip_request() shall return the number of
 *   that bit.
 *   @traced_from{HLRQ_VPIC_CHIP_REQUEST_01}
 * - @llrid{LLRQ_VPIC_CHIP_REQUEST_02}: If no bit is set in @p irr or in
 *   @p extra that is not set in @p imr, or the lowest such bit has no lower
 *   number than the lowest bit that is set in @p isr, @p chip_request() shall
 *   return @p{PIC_IRQS}.
 *   @traced_from{HLRQ_VPIC_CHIP_REQUEST_02}
 *
 * @design
 * 1. Set @p unmasked to @p{(uint8_t) ~chip->imr}.
 *    @llrref{LLRQ_VPIC_CHIP_REQUEST_01}, @llrref{LLRQ_VPIC_CHIP_REQUEST_02}
 * 2. Call @p first_bit() with the argument
 *    @p{(uint8_t) ((chip->irr | extra) & unmasked)}, and store the result in
 *    @p request. @llrref{LLRQ_VPIC_CHIP_REQUEST_01},
 *    @llrref{LLRQ_VPIC_CHIP_REQUEST_02}
 * 3. Call @p first_bit() with the argument @p{chip->isr}, and store the result
 *    in @p in_service. @llrref{LLRQ_VPIC_CHIP_REQUEST_01},
 *    @llrref{LLRQ_VPIC_CHIP_REQUEST_02}
 * 4. If @p request is less than @p in_service:
 *    @llrref{LLRQ_VPIC_CHIP_REQUEST_01}
 *    1. Return @p request.
 * 5. Otherwise: @llrref{LLRQ_VPIC_CHIP_REQUEST_02}
 *    1. Return @p{PIC_IRQS}.
 *
 * @calls
 * - first_bit()
 */
static uint32_t chip_request(const vpic_chip_t *chip, uint8_t extra)
{
    uint8_t unmasked = (uint8_t) ~chip->imr;
    uint32_t request = first_bit((uint8_t) ((chip->irr | extra)
                                            & unmasked));
    uint32_t in_service = first_bit(chip->isr);

    // Only a request of higher priority than all in service is delivered.
    if (request < in_service) {
        return request;
    } else {
        return PIC_IRQS;
    }
}

/**
 * @funcname cascade_bit
 *
 * @description
 * Returns the IRQ 2 request bit of the master: set while the slave has a
 * request to deliver.
 *
 * @params
 * @table
 * @row{pic, const vpic_t *, [in] The virtual PIC pair.}
 * @endtable
 *
 * @return The IRQ 2 bit, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bit, uint8_t, The IRQ 2 bit, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_CASCADE_BIT_01}: If the slave has a request to deliver,
 *   @p cascade_bit() shall return the request of IRQ 2 of the master (only bit
 *   2 set).
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_CASCADE_BIT_01}
 * - @hlrid{HLRQ_VPIC_CASCADE_BIT_02}: If the slave has no request to deliver,
 *   @p cascade_bit() shall return 0.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_CASCADE_BIT_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_CASCADE_BIT_01}: If @p chip_request() for @p{pic->chip[1]}
 *   and 0 returns less than @p{PIC_IRQS}, @p cascade_bit() shall return the
 *   value with only bit @p{PIC_CASCADE_IRQ} set.
 *   @traced_from{HLRQ_VPIC_CASCADE_BIT_01}
 * - @llrid{LLRQ_VPIC_CASCADE_BIT_02}: If @p chip_request() for @p{pic->chip[1]}
 *   and 0 returns @p{PIC_IRQS}, @p cascade_bit() shall return 0.
 *   @traced_from{HLRQ_VPIC_CASCADE_BIT_02}
 *
 * @design
 * 1. Set @p bit to @p{0U}. @llrref{LLRQ_VPIC_CASCADE_BIT_02}
 * 2. If @p{chip_request(&pic->chip[1], 0U)} is less than @p{PIC_IRQS}:
 *    @llrref{LLRQ_VPIC_CASCADE_BIT_01}
 *    1. Set @p bit to @p{(uint8_t) (1U << PIC_CASCADE_IRQ)}.
 * 3. Return @p bit. @llrref{LLRQ_VPIC_CASCADE_BIT_01},
 *    @llrref{LLRQ_VPIC_CASCADE_BIT_02}
 *
 * @calls
 * - chip_request()
 */
static uint8_t cascade_bit(const vpic_t *pic)
{
    uint8_t bit = 0U;

    if (chip_request(&pic->chip[1], 0U) < PIC_IRQS) {
        bit = (uint8_t) (1U << PIC_CASCADE_IRQ);
    }
    return bit;
}

/**
 * @funcname vpic_pending
 *
 * @description
 * Tells whether the PIC pair has an interrupt to deliver to the vCPU.
 *
 * @params
 * @table
 * @row{pic, const vpic_t *, [in] The virtual PIC pair.}
 * @endtable
 *
 * @return true if an interrupt can be delivered.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_VPIC_PENDING_01}: If the emulated pair has an interrupt to
 *   deliver to the guest, @p vpic_pending() shall return true.
 *   @traced_from{SRQ_HV_INT_002}
 *   @traces_to{LLRQ_VPIC_VPIC_PENDING_01}
 * - @hlrid{HLRQ_VPIC_VPIC_PENDING_02}: If the emulated pair has no interrupt to
 *   deliver to the guest, @p vpic_pending() shall return false.
 *   @traced_from{SRQ_HV_INT_002}
 *   @traces_to{LLRQ_VPIC_VPIC_PENDING_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_VPIC_PENDING_01}: If @p chip_request() for
 *   @p{pic->chip[0]} and the result of @p cascade_bit() returns less than
 *   @p{PIC_IRQS}, @p vpic_pending() shall return true.
 *   @traced_from{HLRQ_VPIC_VPIC_PENDING_01}
 * - @llrid{LLRQ_VPIC_VPIC_PENDING_02}: If @p chip_request() for
 *   @p{pic->chip[0]} and the result of @p cascade_bit() returns @p{PIC_IRQS},
 *   @p vpic_pending() shall return false.
 *   @traced_from{HLRQ_VPIC_VPIC_PENDING_02}
 *
 * @design
 * 1. Return @p{chip_request(&pic->chip[0], cascade_bit(pic)) < PIC_IRQS}.
 *    @llrref{LLRQ_VPIC_VPIC_PENDING_01}, @llrref{LLRQ_VPIC_VPIC_PENDING_02}
 *
 * @calls
 * - chip_request()
 * - cascade_bit()
 */
bool vpic_pending(const vpic_t *pic)
{
    return chip_request(&pic->chip[0], cascade_bit(pic)) < PIC_IRQS;
}

/**
 * @funcname acknowledge
 *
 * @description
 * Acknowledges a request of a chip, as the CPU's interrupt acknowledge
 * does: it moves from the IRR to the ISR (not with automatic EOI).
 *
 * @params
 * @table
 * @row{chip, vpic_chip_t *, [in,out] The chip.}
 * @row{n, uint32_t, [in] The IRQ of the chip.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bit, uint8_t, The IRQ's bit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_ACKNOWLEDGE_01}: @p acknowledge() shall acknowledge a
 *   request of a chip as the processor does: it moves from the request to the
 *   service register, unless the chip ends interrupts by itself.
 *   @traced_from{SRQ_HV_INT_001}
 *   @traces_to{LLRQ_VPIC_ACKNOWLEDGE_01, LLRQ_VPIC_ACKNOWLEDGE_02}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_ACKNOWLEDGE_01}: @p acknowledge() shall clear bit @p n of
 *   @p irr of the chip.
 *   @traced_from{HLRQ_VPIC_ACKNOWLEDGE_01}
 * - @llrid{LLRQ_VPIC_ACKNOWLEDGE_02}: If and only if @p auto_eoi of the chip is
 *   false, @p acknowledge() shall set bit @p n of @p isr of the chip.
 *   @traced_from{HLRQ_VPIC_ACKNOWLEDGE_01}
 *
 * @design
 * 1. Set @p bit to @p{(uint8_t) (1U << n)}. @llrref{LLRQ_VPIC_ACKNOWLEDGE_01},
 *    @llrref{LLRQ_VPIC_ACKNOWLEDGE_02}
 * 2. Keep only the bits @p{(uint8_t) ~bit} of @p{chip->irr}.
 *    @llrref{LLRQ_VPIC_ACKNOWLEDGE_01}
 * 3. If @p{chip->auto_eoi} is false: @llrref{LLRQ_VPIC_ACKNOWLEDGE_02}
 *    1. Set the bits @p bit in @p{chip->isr}.
 *
 * @calls
 * None.
 */
static void acknowledge(vpic_chip_t *chip, uint32_t n)
{
    uint8_t bit = (uint8_t) (1U << n);

    chip->irr &= (uint8_t) ~bit;
    if (!chip->auto_eoi) {
        chip->isr |= bit;
    }
}

/**
 * @funcname vpic_next
 *
 * @description
 * Takes the interrupt to deliver next: acknowledges it and gives its
 * vector.
 *
 * @params
 * @table
 * @row{pic, vpic_t *, [in] The virtual PIC pair.}
 * @row{vector, uint8_t *, [out] Where the vector is stored.}
 * @endtable
 *
 * @return false if there is no interrupt to deliver.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{master, vpic_chip_t *, The master chip}
 * @row{slave, vpic_chip_t *, The slave chip}
 * @row{n, uint32_t, The master's request}
 * @row{found, bool, Whether there is an interrupt}
 * @row{m, uint32_t, The slave's request}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VPIC_VPIC_NEXT_01}: If the emulated pair has an interrupt to
 *   deliver, @p vpic_next() shall take it, store its vector at @p vector and
 *   return true.
 *   @traced_from{SRQ_HV_INT_002}
 *   @traces_to{LLRQ_VPIC_VPIC_NEXT_02, LLRQ_VPIC_VPIC_NEXT_03}
 * - @hlrid{HLRQ_VPIC_VPIC_NEXT_02}: If the emulated pair has no interrupt to
 *   deliver, @p vpic_next() shall return false without taking one.
 *   @traced_from{SRQ_HV_INT_002}
 *   @traces_to{LLRQ_VPIC_VPIC_NEXT_01}
 *
 * @llr
 * - @llrid{LLRQ_VPIC_VPIC_NEXT_01}: If @p chip_request() for the master
 *   (@p{pic->chip[0]}) and the result of @p cascade_bit() returns @p{PIC_IRQS},
 *   @p vpic_next() shall return false, without calling @p acknowledge() or
 *   writing at @p vector.
 *   @traced_from{HLRQ_VPIC_VPIC_NEXT_02}
 * - @llrid{LLRQ_VPIC_VPIC_NEXT_02}: If @p chip_request() for the master and the
 *   result of @p cascade_bit() returns @p{PIC_CASCADE_IRQ}, @p vpic_next()
 *   shall call @p acknowledge() once for the master with that IRQ and once for
 *   the slave (@p{pic->chip[1]}) with the result of @p chip_request() for the
 *   slave and 0, store the slave's @p vector_base plus that result at
 *   @p vector, truncated to 8 bits, and return true.
 *   @traced_from{HLRQ_VPIC_VPIC_NEXT_01}
 * - @llrid{LLRQ_VPIC_VPIC_NEXT_03}: If @p chip_request() for the master and the
 *   result of @p cascade_bit() returns an IRQ below @p{PIC_IRQS} other than
 *   @p{PIC_CASCADE_IRQ}, @p vpic_next() shall call @p acknowledge() once for
 *   the master with that IRQ, store the master's @p vector_base plus the IRQ at
 *   @p vector, truncated to 8 bits, and return true.
 *   @traced_from{HLRQ_VPIC_VPIC_NEXT_01}
 *
 * @design
 * 1. Set @p master to the address of @p{pic->chip[0]}.
 *    @llrref{LLRQ_VPIC_VPIC_NEXT_01}, @llrref{LLRQ_VPIC_VPIC_NEXT_02},
 *    @llrref{LLRQ_VPIC_VPIC_NEXT_03}
 * 2. Set @p slave to the address of @p{pic->chip[1]}.
 *    @llrref{LLRQ_VPIC_VPIC_NEXT_02}
 * 3. Call @p chip_request() with the arguments @p master and
 *    @p{cascade_bit(pic)}, and store the result in @p n.
 *    @llrref{LLRQ_VPIC_VPIC_NEXT_01}, @llrref{LLRQ_VPIC_VPIC_NEXT_02},
 *    @llrref{LLRQ_VPIC_VPIC_NEXT_03}
 * 4. Set @p found to @p{n < PIC_IRQS}. @llrref{LLRQ_VPIC_VPIC_NEXT_01},
 *    @llrref{LLRQ_VPIC_VPIC_NEXT_02}, @llrref{LLRQ_VPIC_VPIC_NEXT_03}
 * 5. If @p found is true: @llrref{LLRQ_VPIC_VPIC_NEXT_02},
 *    @llrref{LLRQ_VPIC_VPIC_NEXT_03}
 *    1. If @p n is equal to @p{PIC_CASCADE_IRQ}:
 *       @llrref{LLRQ_VPIC_VPIC_NEXT_02}
 *       1. Call @p chip_request() with the arguments @p slave and @p{0U}, and
 *          store the result in @p m.
 *       2. Call @p acknowledge() with the arguments @p master and @p n.
 *       3. Call @p acknowledge() with the arguments @p slave and @p m.
 *       4. Set @p{*vector} to @p{(uint8_t) (slave->vector_base + m)}.
 *    2. Otherwise: @llrref{LLRQ_VPIC_VPIC_NEXT_03}
 *       1. Call @p acknowledge() with the arguments @p master and @p n.
 *       2. Set @p{*vector} to @p{(uint8_t) (master->vector_base + n)}.
 * 6. Return @p found. @llrref{LLRQ_VPIC_VPIC_NEXT_01},
 *    @llrref{LLRQ_VPIC_VPIC_NEXT_02}, @llrref{LLRQ_VPIC_VPIC_NEXT_03}
 *
 * @calls
 * - chip_request()
 * - cascade_bit()
 * - acknowledge()
 */
bool vpic_next(vpic_t *pic, uint8_t *vector)
{
    vpic_chip_t *master = &pic->chip[0];
    vpic_chip_t *slave = &pic->chip[1];
    uint32_t n = chip_request(master, cascade_bit(pic));
    bool found = n < PIC_IRQS;

    if (found) {
        if (n == PIC_CASCADE_IRQ) {
            // IRQ 2 is the slave: its request gives the vector.
            uint32_t m = chip_request(slave, 0U);

            acknowledge(master, n);
            acknowledge(slave, m);
            *vector = (uint8_t) (slave->vector_base + m);
        } else {
            acknowledge(master, n);
            *vector = (uint8_t) (master->vector_base + n);
        }
    }
    return found;
}
