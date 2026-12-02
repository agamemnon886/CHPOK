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
 * @funcname `chip_reset`
 *
 * @description
 * Resets one virtual PIC chip: nothing requested or in service, everything
 * masked, not in initialization.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `chip` | `vpic_chip_t *` | [out] The chip. |
 * | `vector_base` | `uint8_t` | [in] The vector of its IRQ 0. |
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_CHIP_RESET_01}: `chip_reset()` shall reset one emulated
 *   8259A chip: nothing requested or in service, all IRQs masked, not in
 *   initialization.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_006}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_CHIP_RESET_01}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_CHIP_RESET_01}: `chip_reset()` shall set, in the chip,
 *   `irr` and `isr` to 0, `imr` to `0xFF`, `vector_base` to the argument
 *   `vector_base`, `init_step` to `STEP_NONE`, and `single`, `icw4_needed`,
 *   `read_isr` and `auto_eoi` to false.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_CHIP_RESET_01}
 *
 * @design
 * 1. Set `chip->irr` to `0U`. \llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 2. Set `chip->isr` to `0U`. \llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 3. Set `chip->imr` to `0xFFU`. \llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 4. Set `chip->vector_base` to `vector_base`. \llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 5. Set `chip->init_step` to `STEP_NONE`. \llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 6. Set `chip->single` to `false`. \llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 7. Set `chip->icw4_needed` to `false`. \llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 8. Set `chip->read_isr` to `false`. \llrref{LLRQ_VPIC_CHIP_RESET_01}
 * 9. Set `chip->auto_eoi` to `false`. \llrref{LLRQ_VPIC_CHIP_RESET_01}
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
 * @funcname `vpic_reset`
 *
 * @description
 * Resets the virtual PIC pair of a VM, as at power-on (on load and reset).
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `pic` | `vpic_t *` | [out] The virtual PIC pair. |
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_VPIC_RESET_01}: `vpic_reset()` shall reset the emulated
 *   8259A pair of a VM as at power-on, when the VM is loaded.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_006}
 *   - \srqref{SRQ_HV_VM_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_RESET_01}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_VPIC_RESET_01}: `vpic_reset()` shall call `chip_reset()`
 *   once with `pic->chip[0]` and `0x08`, and once with `pic->chip[1]` and
 *   `0x70`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_RESET_01}
 *
 * @design
 * 1. Call `chip_reset()` with the arguments the address of `pic->chip[0]` and
 *    `0x08U`. \llrref{LLRQ_VPIC_VPIC_RESET_01}
 * 2. Call `chip_reset()` with the arguments the address of `pic->chip[1]` and
 *    `0x70U`. \llrref{LLRQ_VPIC_VPIC_RESET_01}
 *
 * @calls
 * - `chip_reset()`
 */
void vpic_reset(vpic_t *pic)
{
    // The BIOS's vectors; guests program their own.
    chip_reset(&pic->chip[0], 0x08U);
    chip_reset(&pic->chip[1], 0x70U);
}

/**
 * @funcname `chip_of`
 *
 * @description
 * Returns the chip that a PIC port belongs to.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `pic` | `vpic_t *` | [in] The virtual PIC pair. |
 * | `port` | `uint16_t` | [in] The port: 0x20-0x21 or 0xA0-0xA1. |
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
 * - \hlrid{HLRQ_VPIC_CHIP_OF_01}: `chip_of()` shall give the chip that a PIC
 *   port belongs to.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_CHIP_OF_01}
 *   - \llrref{LLRQ_VPIC_CHIP_OF_02}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_CHIP_OF_01}: If the bits `0xF0` of `port` are equal to
 *   `PIC_SLAVE`, `chip_of()` shall return the address of `pic->chip[1]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_CHIP_OF_01}
 * - \llrid{LLRQ_VPIC_CHIP_OF_02}: If the bits `0xF0` of `port` are not equal to
 *   `PIC_SLAVE`, `chip_of()` shall return the address of `pic->chip[0]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_CHIP_OF_01}
 *
 * @design
 * 1. Return the address of `pic->chip[1]` if `(port & 0xF0U)` is equal to
 *    `PIC_SLAVE`, otherwise the address of `pic->chip[0]`.
 *    \llrref{LLRQ_VPIC_CHIP_OF_01}, \llrref{LLRQ_VPIC_CHIP_OF_02}
 *
 * @calls
 * None.
 */
static vpic_chip_t *chip_of(vpic_t *pic, uint16_t port)
{
    return ((port & 0xF0U) == PIC_SLAVE) ? &pic->chip[1] : &pic->chip[0];
}

/**
 * @funcname `first_bit`
 *
 * @description
 * Returns the lowest set bit of an 8-bit register: the IRQ of highest
 * priority.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `bits` | `uint8_t` | [in] The register. |
 *
 * @return The bit number, or 8 if no bit is set.
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `n` | `uint32_t` | The bit being checked |
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_FIRST_BIT_01}: If a bit of an 8-bit register is set,
 *   `first_bit()` shall return the number of its lowest set bit, the IRQ of
 *   highest priority.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_FIRST_BIT_01}
 * - \hlrid{HLRQ_VPIC_FIRST_BIT_02}: If no bit of an 8-bit register is set,
 *   `first_bit()` shall return `PIC_IRQS` (8).
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_FIRST_BIT_02}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_FIRST_BIT_01}: If one of the bits 0 to `PIC_IRQS` minus 1
 *   of `bits` is set, `first_bit()` shall return the number of the lowest of
 *   them that is set.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_FIRST_BIT_01}
 * - \llrid{LLRQ_VPIC_FIRST_BIT_02}: If none of the bits 0 to `PIC_IRQS` minus 1
 *   of `bits` is set, `first_bit()` shall return `PIC_IRQS`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_FIRST_BIT_02}
 *
 * @design
 * 1. Set `n` to `0U`. \llrref{LLRQ_VPIC_FIRST_BIT_01},
 *    \llrref{LLRQ_VPIC_FIRST_BIT_02}
 * 2. While `n` is less than `PIC_IRQS` and `(bits & (1U << n))` is equal to
 *    `0U`: \llrref{LLRQ_VPIC_FIRST_BIT_01}, \llrref{LLRQ_VPIC_FIRST_BIT_02}
 *    1. Increment `n`.
 * 3. Return `n`. \llrref{LLRQ_VPIC_FIRST_BIT_01},
 *    \llrref{LLRQ_VPIC_FIRST_BIT_02}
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
 * @funcname `pic_command`
 *
 * @description
 * Handles a write to a chip's command port: ICW1 (start of
 * initialization), OCW3 (register to read) or OCW2 (end of interrupt).
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `chip` | `vpic_chip_t *` | [out] The chip. |
 * | `value` | `uint8_t` | [in] The value written. |
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `n` | `uint32_t` | The in-service IRQ of highest priority |
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_PIC_COMMAND_01}: `pic_command()` shall handle a write to
 *   the command port of a chip: the start of an initialization, the choice of
 *   the register to read, or an end of interrupt (non-specific or specific).
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *   - \llrref{LLRQ_VPIC_PIC_COMMAND_02}
 *   - \llrref{LLRQ_VPIC_PIC_COMMAND_03}
 *   - \llrref{LLRQ_VPIC_PIC_COMMAND_04}
 *   - \llrref{LLRQ_VPIC_PIC_COMMAND_05}
 *   - \llrref{LLRQ_VPIC_PIC_COMMAND_06}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_PIC_COMMAND_01}: If `ICW1_INIT` is set in `value`,
 *   `pic_command()` shall set `irr`, `isr` and `imr` of the chip to 0,
 *   `read_isr` and `auto_eoi` to false, and `init_step` to `STEP_ICW2`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_COMMAND_01}
 * - \llrid{LLRQ_VPIC_PIC_COMMAND_02}: If `ICW1_INIT` is set in `value`,
 *   `pic_command()` shall set `single` to true if `ICW1_SINGLE` is set in
 *   `value` and to false if it is not, and `icw4_needed` to true if `ICW1_ICW4`
 *   is set in `value` and to false if it is not.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_COMMAND_01}
 * - \llrid{LLRQ_VPIC_PIC_COMMAND_03}: If `ICW1_INIT` is not set in `value`, the
 *   bits `OCW3_MASK` of `value` are `OCW3_SELECT` and `OCW3_READ_REGISTER` is
 *   set in `value`, `pic_command()` shall set `read_isr` to true if
 *   `OCW3_READ_ISR` is set in `value`, and to false if it is not.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_COMMAND_01}
 * - \llrid{LLRQ_VPIC_PIC_COMMAND_04}: If `ICW1_INIT` is not set in `value`, the
 *   bits `OCW3_MASK` of `value` are not `OCW3_SELECT`, the bits `OCW2_EOI_MASK`
 *   of `value` are `OCW2_EOI` and a bit is set in `isr`, `pic_command()` shall
 *   clear the lowest bit that is set in `isr` (`first_bit()`).
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_COMMAND_01}
 * - \llrid{LLRQ_VPIC_PIC_COMMAND_05}: If `ICW1_INIT` is not set in `value`, the
 *   bits `OCW3_MASK` of `value` are not `OCW3_SELECT` and the bits
 *   `OCW2_EOI_MASK` of `value` are `OCW2_EOI | OCW2_SPECIFIC`, `pic_command()`
 *   shall clear the bit of `isr` whose number is in the bits `OCW2_LEVEL` of
 *   `value`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_COMMAND_01}
 * - \llrid{LLRQ_VPIC_PIC_COMMAND_06}: If `ICW1_INIT` is not set in `value`, and
 *   the bits `OCW3_MASK` of `value` are `OCW3_SELECT` while
 *   `OCW3_READ_REGISTER` is not set, or the bits `OCW2_EOI_MASK` of `value` are
 *   `OCW2_EOI` while no bit is set in `isr`, or `value` is none of these
 *   commands, `pic_command()` shall leave the chip as it is.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_COMMAND_01}
 *
 * @design
 * 1. If `(value & ICW1_INIT)` is not equal to `0U`:
 *    \llrref{LLRQ_VPIC_PIC_COMMAND_01}, \llrref{LLRQ_VPIC_PIC_COMMAND_02}
 *    1. Set `chip->irr` to `0U`. \llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    2. Set `chip->isr` to `0U`. \llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    3. Set `chip->imr` to `0U`. \llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    4. Set `chip->read_isr` to `false`. \llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    5. Set `chip->auto_eoi` to `false`. \llrref{LLRQ_VPIC_PIC_COMMAND_01}
 *    6. Set `chip->single` to `(value & ICW1_SINGLE) != 0U`.
 *       \llrref{LLRQ_VPIC_PIC_COMMAND_02}
 *    7. Set `chip->icw4_needed` to `(value & ICW1_ICW4) != 0U`.
 *       \llrref{LLRQ_VPIC_PIC_COMMAND_02}
 *    8. Set `chip->init_step` to `STEP_ICW2`. \llrref{LLRQ_VPIC_PIC_COMMAND_01}
 * 2. Otherwise, if `(value & OCW3_MASK)` is equal to `OCW3_SELECT`:
 *    \llrref{LLRQ_VPIC_PIC_COMMAND_03}, \llrref{LLRQ_VPIC_PIC_COMMAND_06}
 *    1. If `(value & OCW3_READ_REGISTER)` is not equal to `0U`:
 *       \llrref{LLRQ_VPIC_PIC_COMMAND_03}
 *       1. Set `chip->read_isr` to `(value & OCW3_READ_ISR) != 0U`.
 * 3. Otherwise, if `(value & OCW2_EOI_MASK)` is equal to `OCW2_EOI`:
 *    \llrref{LLRQ_VPIC_PIC_COMMAND_04}, \llrref{LLRQ_VPIC_PIC_COMMAND_06}
 *    1. Call `first_bit()` with the argument `chip->isr`, and store the result
 *       in `n`.
 *    2. If `n` is less than `PIC_IRQS`: \llrref{LLRQ_VPIC_PIC_COMMAND_04}
 *       1. Keep only the bits `(uint8_t) ~(1U << n)` of `chip->isr`.
 * 4. Otherwise, if `(value & OCW2_EOI_MASK)` is equal to
 *    `(OCW2_EOI | OCW2_SPECIFIC)`: \llrref{LLRQ_VPIC_PIC_COMMAND_05},
 *    \llrref{LLRQ_VPIC_PIC_COMMAND_06}
 *    1. Keep only the bits `(uint8_t) ~(1U << (value & OCW2_LEVEL))` of
 *       `chip->isr`.
 *
 * @calls
 * - `first_bit()`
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
 * @funcname `pic_data`
 *
 * @description
 * Handles a write to a chip's data port: the next initialization word
 * (ICW2-ICW4) during initialization, otherwise the mask (OCW1).
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `chip` | `vpic_chip_t *` | [in,out] The chip. |
 * | `value` | `uint8_t` | [in] The value written. |
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `step` | `uint8_t` | The initialization word expected |
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_PIC_DATA_01}: `pic_data()` shall handle a write to the
 *   data port of a chip: the next initialization word, or the interrupt mask.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_PIC_DATA_01}
 *   - \llrref{LLRQ_VPIC_PIC_DATA_02}
 *   - \llrref{LLRQ_VPIC_PIC_DATA_03}
 *   - \llrref{LLRQ_VPIC_PIC_DATA_04}
 *   - \llrref{LLRQ_VPIC_PIC_DATA_05}
 *   - \llrref{LLRQ_VPIC_PIC_DATA_06}
 *   - \llrref{LLRQ_VPIC_PIC_DATA_07}
 *   - \llrref{LLRQ_VPIC_PIC_DATA_08}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_PIC_DATA_01}: If `init_step` of the chip is `STEP_ICW2`,
 *   `pic_data()` shall set `vector_base` to `value` with its low 3 bits
 *   cleared.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_DATA_01}
 * - \llrid{LLRQ_VPIC_PIC_DATA_02}: If `init_step` is `STEP_ICW2` and `single`
 *   is false, `pic_data()` shall set `init_step` to `STEP_ICW3`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_DATA_01}
 * - \llrid{LLRQ_VPIC_PIC_DATA_03}: If `init_step` is `STEP_ICW2`, `single` is
 *   true and `icw4_needed` is true, `pic_data()` shall set `init_step` to
 *   `STEP_ICW4`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_DATA_01}
 * - \llrid{LLRQ_VPIC_PIC_DATA_04}: If `init_step` is `STEP_ICW2`, `single` is
 *   true and `icw4_needed` is false, `pic_data()` shall set `init_step` to
 *   `STEP_NONE`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_DATA_01}
 * - \llrid{LLRQ_VPIC_PIC_DATA_05}: If `init_step` is `STEP_ICW3` and
 *   `icw4_needed` is true, `pic_data()` shall set `init_step` to `STEP_ICW4`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_DATA_01}
 * - \llrid{LLRQ_VPIC_PIC_DATA_06}: If `init_step` is `STEP_ICW3` and
 *   `icw4_needed` is false, `pic_data()` shall set `init_step` to `STEP_NONE`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_DATA_01}
 * - \llrid{LLRQ_VPIC_PIC_DATA_07}: If `init_step` is `STEP_ICW4`, `pic_data()`
 *   shall set `auto_eoi` to true if `ICW4_AUTO_EOI` is set in `value` and to
 *   false if it is not, and `init_step` to `STEP_NONE`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_DATA_01}
 * - \llrid{LLRQ_VPIC_PIC_DATA_08}: If `init_step` is none of `STEP_ICW2`,
 *   `STEP_ICW3` and `STEP_ICW4`, `pic_data()` shall set `imr` to `value`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_PIC_DATA_01}
 *
 * @design
 * 1. Set `step` to `chip->init_step`. \llrref{LLRQ_VPIC_PIC_DATA_01},
 *    \llrref{LLRQ_VPIC_PIC_DATA_02}, \llrref{LLRQ_VPIC_PIC_DATA_03},
 *    \llrref{LLRQ_VPIC_PIC_DATA_04}, \llrref{LLRQ_VPIC_PIC_DATA_05},
 *    \llrref{LLRQ_VPIC_PIC_DATA_06}, \llrref{LLRQ_VPIC_PIC_DATA_07},
 *    \llrref{LLRQ_VPIC_PIC_DATA_08}
 * 2. If `step` is equal to `STEP_ICW2`: \llrref{LLRQ_VPIC_PIC_DATA_01},
 *    \llrref{LLRQ_VPIC_PIC_DATA_02}, \llrref{LLRQ_VPIC_PIC_DATA_03},
 *    \llrref{LLRQ_VPIC_PIC_DATA_04}
 *    1. Set `chip->vector_base` to `(uint8_t) (value & 0xF8U)`.
 *       \llrref{LLRQ_VPIC_PIC_DATA_01}
 *    2. If `chip->single` is false: \llrref{LLRQ_VPIC_PIC_DATA_02}
 *       1. Set `chip->init_step` to `STEP_ICW3`.
 *    3. Otherwise, if `chip->icw4_needed` is true:
 *       \llrref{LLRQ_VPIC_PIC_DATA_03}
 *       1. Set `chip->init_step` to `STEP_ICW4`.
 *    4. Otherwise: \llrref{LLRQ_VPIC_PIC_DATA_04}
 *       1. Set `chip->init_step` to `STEP_NONE`.
 * 3. Otherwise, if `step` is equal to `STEP_ICW3`:
 *    \llrref{LLRQ_VPIC_PIC_DATA_05}, \llrref{LLRQ_VPIC_PIC_DATA_06}
 *    1. Set `chip->init_step` to `STEP_ICW4` if `chip->icw4_needed` is true,
 *       otherwise `STEP_NONE`.
 * 4. Otherwise, if `step` is equal to `STEP_ICW4`:
 *    \llrref{LLRQ_VPIC_PIC_DATA_07}
 *    1. Set `chip->auto_eoi` to `(value & ICW4_AUTO_EOI) != 0U`.
 *    2. Set `chip->init_step` to `STEP_NONE`.
 * 5. Otherwise: \llrref{LLRQ_VPIC_PIC_DATA_08}
 *    1. Set `chip->imr` to `value`.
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
        chip->init_step = chip->icw4_needed ? STEP_ICW4 : STEP_NONE;
    } else if (step == STEP_ICW4) {
        chip->auto_eoi = (value & ICW4_AUTO_EOI) != 0U;
        chip->init_step = STEP_NONE;
    } else {
        chip->imr = value;  // OCW1
    }
}

/**
 * @funcname `vpic_write`
 *
 * @description
 * Handles a write of the guest to a PIC port.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `pic` | `vpic_t *` | [in] The virtual PIC pair. |
 * | `port` | `uint16_t` | [in] The port. |
 * | `value` | `uint8_t` | [in] The value written. |
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `chip` | `vpic_chip_t *` | The chip of the port |
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_VPIC_WRITE_01}: `vpic_write()` shall handle a write of a
 *   guest to a PIC port.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_WRITE_01}
 *   - \llrref{LLRQ_VPIC_VPIC_WRITE_02}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_VPIC_WRITE_01}: If bit 0 of `port` is 0, `vpic_write()`
 *   shall call `pic_command()` once with the chip of the port (`chip_of()`) and
 *   `value`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_WRITE_01}
 * - \llrid{LLRQ_VPIC_VPIC_WRITE_02}: If bit 0 of `port` is 1, `vpic_write()`
 *   shall call `pic_data()` once with the chip of the port (`chip_of()`) and
 *   `value`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_WRITE_01}
 *
 * @design
 * 1. Call `chip_of()` with the arguments `pic` and `port`, and store the result
 *    in `chip`. \llrref{LLRQ_VPIC_VPIC_WRITE_01},
 *    \llrref{LLRQ_VPIC_VPIC_WRITE_02}
 * 2. If `(port & 1U)` is equal to `0U`: \llrref{LLRQ_VPIC_VPIC_WRITE_01}
 *    1. Call `pic_command()` with the arguments `chip` and `value`.
 * 3. Otherwise: \llrref{LLRQ_VPIC_VPIC_WRITE_02}
 *    1. Call `pic_data()` with the arguments `chip` and `value`.
 *
 * @calls
 * - `chip_of()`
 * - `pic_command()`
 * - `pic_data()`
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
 * @funcname `vpic_read`
 *
 * @description
 * Handles a read of the guest from a PIC port: the mask from the data port,
 * the IRR or ISR (as selected by OCW3) from the command port.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `pic` | `const vpic_t *` | [in] The virtual PIC pair. |
 * | `port` | `uint16_t` | [in] The port. |
 *
 * @return The value read.
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `chip` | `const vpic_chip_t *` | The chip of the port |
 * | `value` | `uint8_t` | The value read |
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_VPIC_READ_01}: If a guest reads the data port of a chip of
 *   the pair, `vpic_read()` shall return the mask of the chip.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_READ_01}
 *   - \llrref{LLRQ_VPIC_VPIC_READ_02}
 *   - \llrref{LLRQ_VPIC_VPIC_READ_03}
 * - \hlrid{HLRQ_VPIC_VPIC_READ_02}: If a guest reads the command port of a chip
 *   that selected the service register, `vpic_read()` shall return the service
 *   register of the chip.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_READ_01}
 *   - \llrref{LLRQ_VPIC_VPIC_READ_02}
 *   - \llrref{LLRQ_VPIC_VPIC_READ_04}
 * - \hlrid{HLRQ_VPIC_VPIC_READ_03}: If a guest reads the command port of a chip
 *   that selected the request register, `vpic_read()` shall return the request
 *   register of the chip.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_READ_01}
 *   - \llrref{LLRQ_VPIC_VPIC_READ_02}
 *   - \llrref{LLRQ_VPIC_VPIC_READ_05}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_VPIC_READ_01}: If the bits `0xF0` of `port` are equal to
 *   `PIC_SLAVE`, `vpic_read()` shall read the chip `pic->chip[1]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_READ_01}
 *   - \hlrref{HLRQ_VPIC_VPIC_READ_02}
 *   - \hlrref{HLRQ_VPIC_VPIC_READ_03}
 * - \llrid{LLRQ_VPIC_VPIC_READ_02}: If the bits `0xF0` of `port` are not equal
 *   to `PIC_SLAVE`, `vpic_read()` shall read the chip `pic->chip[0]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_READ_01}
 *   - \hlrref{HLRQ_VPIC_VPIC_READ_02}
 *   - \hlrref{HLRQ_VPIC_VPIC_READ_03}
 * - \llrid{LLRQ_VPIC_VPIC_READ_03}: If bit 0 of `port` is 1, `vpic_read()`
 *   shall return `imr` of the chip.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_READ_01}
 * - \llrid{LLRQ_VPIC_VPIC_READ_04}: If bit 0 of `port` is 0 and `read_isr` of
 *   the chip is true, `vpic_read()` shall return `isr` of the chip.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_READ_02}
 * - \llrid{LLRQ_VPIC_VPIC_READ_05}: If bit 0 of `port` is 0 and `read_isr` of
 *   the chip is false, `vpic_read()` shall return `irr` of the chip.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_READ_03}
 *
 * @design
 * 1. Set `chip` to the address of `pic->chip[1]` if `(port & 0xF0U)` is equal
 *    to `PIC_SLAVE`, otherwise the address of `pic->chip[0]`.
 *    \llrref{LLRQ_VPIC_VPIC_READ_01}, \llrref{LLRQ_VPIC_VPIC_READ_02}
 * 2. If `(port & 1U)` is not equal to `0U`: \llrref{LLRQ_VPIC_VPIC_READ_03}
 *    1. Set `value` to `chip->imr`.
 * 3. Otherwise, if `chip->read_isr` is true: \llrref{LLRQ_VPIC_VPIC_READ_04}
 *    1. Set `value` to `chip->isr`.
 * 4. Otherwise: \llrref{LLRQ_VPIC_VPIC_READ_05}
 *    1. Set `value` to `chip->irr`.
 * 5. Return `value`. \llrref{LLRQ_VPIC_VPIC_READ_03},
 *    \llrref{LLRQ_VPIC_VPIC_READ_04}, \llrref{LLRQ_VPIC_VPIC_READ_05}
 *
 * @calls
 * None.
 */
uint8_t vpic_read(const vpic_t *pic, uint16_t port)
{
    const vpic_chip_t *chip = ((port & 0xF0U) == PIC_SLAVE)
                                   ? &pic->chip[1] : &pic->chip[0];
    uint8_t value;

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
 * @funcname `vpic_raise`
 *
 * @description
 * Requests an interrupt (edge-triggered): sets its bit in the request
 * register of its chip.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `pic` | `vpic_t *` | [in,out] The virtual PIC pair. |
 * | `irq` | `uint32_t` | [in] The IRQ, 0-15. |
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_VPIC_RAISE_01}: `vpic_raise()` shall request an interrupt
 *   of the emulated pair.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *   - \srqref{SRQ_HV_TMR_006}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_RAISE_01}
 *   - \llrref{LLRQ_VPIC_VPIC_RAISE_02}
 *   - \llrref{LLRQ_VPIC_VPIC_RAISE_03}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_VPIC_RAISE_01}: If `irq` is less than `PIC_IRQS`,
 *   `vpic_raise()` shall set bit `irq` of `irr` of `pic->chip[0]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_RAISE_01}
 * - \llrid{LLRQ_VPIC_VPIC_RAISE_02}: If `irq` is `PIC_IRQS` or more and less
 *   than 2 times `PIC_IRQS`, `vpic_raise()` shall set bit `irq` minus
 *   `PIC_IRQS` of `irr` of `pic->chip[1]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_RAISE_01}
 * - \llrid{LLRQ_VPIC_VPIC_RAISE_03}: If `irq` is 2 times `PIC_IRQS` or more,
 *   `vpic_raise()` shall leave both chips as they are.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_RAISE_01}
 *
 * @design
 * 1. If `irq` is less than `PIC_IRQS`: \llrref{LLRQ_VPIC_VPIC_RAISE_01}
 *    1. Set the bits `(uint8_t) (1U << irq)` in `pic->chip[0].irr`.
 * 2. Otherwise, if `irq` is less than `(2U * PIC_IRQS)`:
 *    \llrref{LLRQ_VPIC_VPIC_RAISE_02}, \llrref{LLRQ_VPIC_VPIC_RAISE_03}
 *    1. Set the bits `(uint8_t) (1U << (irq - PIC_IRQS))` in
 *       `pic->chip[1].irr`.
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
 * @funcname `chip_request`
 *
 * @description
 * Returns a chip's request of highest priority that is unmasked and not
 * blocked by an interrupt in service at the same or a higher priority.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `chip` | `const vpic_chip_t *` | [in] The chip. |
 * | `extra` | `uint8_t` | [in] Request bits to add (the slave's request on the master's IRQ 2). |
 *
 * @return The IRQ of the request, or 8 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `unmasked` | `uint8_t` | The IRQs not masked |
 * | `request` | `uint32_t` | The unmasked request of highest priority |
 * | `in_service` | `uint32_t` | The in-service IRQ of highest priority |
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_CHIP_REQUEST_01}: If a chip has a request that is unmasked
 *   and not blocked by an interrupt in service at the same or a higher
 *   priority, `chip_request()` shall return the IRQ of the highest priority
 *   one.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_CHIP_REQUEST_01}
 * - \hlrid{HLRQ_VPIC_CHIP_REQUEST_02}: If a chip has no request that is
 *   unmasked and not blocked by an interrupt in service at the same or a higher
 *   priority, `chip_request()` shall return `PIC_IRQS` (8).
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_CHIP_REQUEST_02}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_CHIP_REQUEST_01}: If the lowest bit that is set in `irr`
 *   or in `extra` and is not set in `imr` has a lower number than the lowest
 *   bit that is set in `isr` (`PIC_IRQS` if no bit is set in `isr`), both found
 *   with `first_bit()`, `chip_request()` shall return the number of that bit.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_CHIP_REQUEST_01}
 * - \llrid{LLRQ_VPIC_CHIP_REQUEST_02}: If no bit is set in `irr` or in `extra`
 *   that is not set in `imr`, or the lowest such bit has no lower number than
 *   the lowest bit that is set in `isr`, `chip_request()` shall return
 *   `PIC_IRQS`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_CHIP_REQUEST_02}
 *
 * @design
 * 1. Set `unmasked` to `(uint8_t) ~chip->imr`.
 *    \llrref{LLRQ_VPIC_CHIP_REQUEST_01}, \llrref{LLRQ_VPIC_CHIP_REQUEST_02}
 * 2. Call `first_bit()` with the argument
 *    `(uint8_t) ((chip->irr | extra) & unmasked)`, and store the result in
 *    `request`. \llrref{LLRQ_VPIC_CHIP_REQUEST_01},
 *    \llrref{LLRQ_VPIC_CHIP_REQUEST_02}
 * 3. Call `first_bit()` with the argument `chip->isr`, and store the result in
 *    `in_service`. \llrref{LLRQ_VPIC_CHIP_REQUEST_01},
 *    \llrref{LLRQ_VPIC_CHIP_REQUEST_02}
 * 4. Return `request` if `request` is less than `in_service`, otherwise
 *    `PIC_IRQS`. \llrref{LLRQ_VPIC_CHIP_REQUEST_01},
 *    \llrref{LLRQ_VPIC_CHIP_REQUEST_02}
 *
 * @calls
 * - `first_bit()`
 */
static uint32_t chip_request(const vpic_chip_t *chip, uint8_t extra)
{
    uint8_t unmasked = (uint8_t) ~chip->imr;
    uint32_t request = first_bit((uint8_t) ((chip->irr | extra)
                                            & unmasked));
    uint32_t in_service = first_bit(chip->isr);

    // Only a request of higher priority than all in service is delivered.
    return (request < in_service) ? request : PIC_IRQS;
}

/**
 * @funcname `cascade_bit`
 *
 * @description
 * Returns the IRQ 2 request bit of the master: set while the slave has a
 * request to deliver.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `pic` | `const vpic_t *` | [in] The virtual PIC pair. |
 *
 * @return The IRQ 2 bit, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `bit` | `uint8_t` | The IRQ 2 bit, or 0 |
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_CASCADE_BIT_01}: If the slave has a request to deliver,
 *   `cascade_bit()` shall return the request of IRQ 2 of the master (only bit 2
 *   set).
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_CASCADE_BIT_01}
 * - \hlrid{HLRQ_VPIC_CASCADE_BIT_02}: If the slave has no request to deliver,
 *   `cascade_bit()` shall return 0.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_CASCADE_BIT_02}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_CASCADE_BIT_01}: If `chip_request()` for `pic->chip[1]`
 *   and 0 returns less than `PIC_IRQS`, `cascade_bit()` shall return the value
 *   with only bit `PIC_CASCADE_IRQ` set.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_CASCADE_BIT_01}
 * - \llrid{LLRQ_VPIC_CASCADE_BIT_02}: If `chip_request()` for `pic->chip[1]`
 *   and 0 returns `PIC_IRQS`, `cascade_bit()` shall return 0.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_CASCADE_BIT_02}
 *
 * @design
 * 1. Set `bit` to `0U`. \llrref{LLRQ_VPIC_CASCADE_BIT_02}
 * 2. If `chip_request(&pic->chip[1], 0U)` is less than `PIC_IRQS`:
 *    \llrref{LLRQ_VPIC_CASCADE_BIT_01}
 *    1. Set `bit` to `(uint8_t) (1U << PIC_CASCADE_IRQ)`.
 * 3. Return `bit`. \llrref{LLRQ_VPIC_CASCADE_BIT_01},
 *    \llrref{LLRQ_VPIC_CASCADE_BIT_02}
 *
 * @calls
 * - `chip_request()`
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
 * @funcname `vpic_pending`
 *
 * @description
 * Tells whether the PIC pair has an interrupt to deliver to the vCPU.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `pic` | `const vpic_t *` | [in] The virtual PIC pair. |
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
 * - \hlrid{HLRQ_VPIC_VPIC_PENDING_01}: If the emulated pair has an interrupt to
 *   deliver to the guest, `vpic_pending()` shall return true.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_002}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_PENDING_01}
 * - \hlrid{HLRQ_VPIC_VPIC_PENDING_02}: If the emulated pair has no interrupt to
 *   deliver to the guest, `vpic_pending()` shall return false.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_002}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_PENDING_02}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_VPIC_PENDING_01}: If `chip_request()` for `pic->chip[0]`
 *   and the result of `cascade_bit()` returns less than `PIC_IRQS`,
 *   `vpic_pending()` shall return true.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_PENDING_01}
 * - \llrid{LLRQ_VPIC_VPIC_PENDING_02}: If `chip_request()` for `pic->chip[0]`
 *   and the result of `cascade_bit()` returns `PIC_IRQS`, `vpic_pending()`
 *   shall return false.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_PENDING_02}
 *
 * @design
 * 1. Return `chip_request(&pic->chip[0], cascade_bit(pic)) < PIC_IRQS`.
 *    \llrref{LLRQ_VPIC_VPIC_PENDING_01}, \llrref{LLRQ_VPIC_VPIC_PENDING_02}
 *
 * @calls
 * - `chip_request()`
 * - `cascade_bit()`
 */
bool vpic_pending(const vpic_t *pic)
{
    return chip_request(&pic->chip[0], cascade_bit(pic)) < PIC_IRQS;
}

/**
 * @funcname `acknowledge`
 *
 * @description
 * Acknowledges a request of a chip, as the CPU's interrupt acknowledge
 * does: it moves from the IRR to the ISR (not with automatic EOI).
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `chip` | `vpic_chip_t *` | [in,out] The chip. |
 * | `n` | `uint32_t` | [in] The IRQ of the chip. |
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `bit` | `uint8_t` | The IRQ's bit |
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_ACKNOWLEDGE_01}: `acknowledge()` shall acknowledge a
 *   request of a chip as the processor does: it moves from the request to the
 *   service register, unless the chip ends interrupts by itself.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_ACKNOWLEDGE_01}
 *   - \llrref{LLRQ_VPIC_ACKNOWLEDGE_02}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_ACKNOWLEDGE_01}: `acknowledge()` shall clear bit `n` of
 *   `irr` of the chip.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_ACKNOWLEDGE_01}
 * - \llrid{LLRQ_VPIC_ACKNOWLEDGE_02}: If and only if `auto_eoi` of the chip is
 *   false, `acknowledge()` shall set bit `n` of `isr` of the chip.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_ACKNOWLEDGE_01}
 *
 * @design
 * 1. Set `bit` to `(uint8_t) (1U << n)`. \llrref{LLRQ_VPIC_ACKNOWLEDGE_01},
 *    \llrref{LLRQ_VPIC_ACKNOWLEDGE_02}
 * 2. Keep only the bits `(uint8_t) ~bit` of `chip->irr`.
 *    \llrref{LLRQ_VPIC_ACKNOWLEDGE_01}
 * 3. If `chip->auto_eoi` is false: \llrref{LLRQ_VPIC_ACKNOWLEDGE_02}
 *    1. Set the bits `bit` in `chip->isr`.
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
 * @funcname `vpic_next`
 *
 * @description
 * Takes the interrupt to deliver next: acknowledges it and gives its
 * vector.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `pic` | `vpic_t *` | [in] The virtual PIC pair. |
 * | `vector` | `uint8_t *` | [out] Where the vector is stored. |
 *
 * @return false if there is no interrupt to deliver.
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `master` | `vpic_chip_t *` | The master chip |
 * | `slave` | `vpic_chip_t *` | The slave chip |
 * | `n` | `uint32_t` | The master's request |
 * | `found` | `bool` | Whether there is an interrupt |
 * | `m` | `uint32_t` | The slave's request |
 *
 * @hlr
 * - \hlrid{HLRQ_VPIC_VPIC_NEXT_01}: If the emulated pair has an interrupt to
 *   deliver, `vpic_next()` shall take it, store its vector at `vector` and
 *   return true.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_002}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_NEXT_02}
 *   - \llrref{LLRQ_VPIC_VPIC_NEXT_03}
 * - \hlrid{HLRQ_VPIC_VPIC_NEXT_02}: If the emulated pair has no interrupt to
 *   deliver, `vpic_next()` shall return false without taking one.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_INT_002}
 *
 *   Traces To:
 *   - \llrref{LLRQ_VPIC_VPIC_NEXT_01}
 *
 * @llr
 * - \llrid{LLRQ_VPIC_VPIC_NEXT_01}: If `chip_request()` for the master
 *   (`pic->chip[0]`) and the result of `cascade_bit()` returns `PIC_IRQS`,
 *   `vpic_next()` shall return false, without calling `acknowledge()` or
 *   writing at `vector`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_NEXT_02}
 * - \llrid{LLRQ_VPIC_VPIC_NEXT_02}: If `chip_request()` for the master and the
 *   result of `cascade_bit()` returns `PIC_CASCADE_IRQ`, `vpic_next()` shall
 *   call `acknowledge()` once for the master with that IRQ and once for the
 *   slave (`pic->chip[1]`) with the result of `chip_request()` for the slave
 *   and 0, store the slave's `vector_base` plus that result at `vector`,
 *   truncated to 8 bits, and return true.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_NEXT_01}
 * - \llrid{LLRQ_VPIC_VPIC_NEXT_03}: If `chip_request()` for the master and the
 *   result of `cascade_bit()` returns an IRQ below `PIC_IRQS` other than
 *   `PIC_CASCADE_IRQ`, `vpic_next()` shall call `acknowledge()` once for the
 *   master with that IRQ, store the master's `vector_base` plus the IRQ at
 *   `vector`, truncated to 8 bits, and return true.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_VPIC_VPIC_NEXT_01}
 *
 * @design
 * 1. Set `master` to the address of `pic->chip[0]`.
 *    \llrref{LLRQ_VPIC_VPIC_NEXT_01}, \llrref{LLRQ_VPIC_VPIC_NEXT_02},
 *    \llrref{LLRQ_VPIC_VPIC_NEXT_03}
 * 2. Set `slave` to the address of `pic->chip[1]`.
 *    \llrref{LLRQ_VPIC_VPIC_NEXT_02}
 * 3. Call `chip_request()` with the arguments `master` and `cascade_bit(pic)`,
 *    and store the result in `n`. \llrref{LLRQ_VPIC_VPIC_NEXT_01},
 *    \llrref{LLRQ_VPIC_VPIC_NEXT_02}, \llrref{LLRQ_VPIC_VPIC_NEXT_03}
 * 4. Set `found` to `n < PIC_IRQS`. \llrref{LLRQ_VPIC_VPIC_NEXT_01},
 *    \llrref{LLRQ_VPIC_VPIC_NEXT_02}, \llrref{LLRQ_VPIC_VPIC_NEXT_03}
 * 5. If `found` is true: \llrref{LLRQ_VPIC_VPIC_NEXT_02},
 *    \llrref{LLRQ_VPIC_VPIC_NEXT_03}
 *    1. If `n` is equal to `PIC_CASCADE_IRQ`: \llrref{LLRQ_VPIC_VPIC_NEXT_02}
 *       1. Call `chip_request()` with the arguments `slave` and `0U`, and store
 *          the result in `m`.
 *       2. Call `acknowledge()` with the arguments `master` and `n`.
 *       3. Call `acknowledge()` with the arguments `slave` and `m`.
 *       4. Set `*vector` to `(uint8_t) (slave->vector_base + m)`.
 *    2. Otherwise: \llrref{LLRQ_VPIC_VPIC_NEXT_03}
 *       1. Call `acknowledge()` with the arguments `master` and `n`.
 *       2. Set `*vector` to `(uint8_t) (master->vector_base + n)`.
 * 6. Return `found`. \llrref{LLRQ_VPIC_VPIC_NEXT_01},
 *    \llrref{LLRQ_VPIC_VPIC_NEXT_02}, \llrref{LLRQ_VPIC_VPIC_NEXT_03}
 *
 * @calls
 * - `chip_request()`
 * - `cascade_bit()`
 * - `acknowledge()`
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
