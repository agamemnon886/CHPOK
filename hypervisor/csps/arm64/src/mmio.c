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
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file and
 * its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * hv_action_e (was hv_action_t); the macros, types and declarations are in
 * arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/arm64/mmio.c (the code of the processor architecture is in
 * hypervisor/csps); system registers are accessed with read_sysreg(),
 * write_sysreg() and isb(), shared with the kernel.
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
 * conditional operator.
 */

/**
 * @file
 * Data aborts of a guest at stage 2: an access to a guest-physical address
 * that stage 2 doesn't map (stage2.c). Accesses to the emulated device pages
 * (the distributor, the PL011s that aren't passed through, the RTC) are
 * emulated from the syndrome: QEMU gives the register, the size and the
 * direction of single loads and stores (ESR_EL2.ISV). The first access to
 * each register that isn't emulated is reported. Any other access, or one
 * without a syndrome, stops the VM.
 */

#include <arch/internal.h>

static const char *const device_names[HV_MMIO_DEVICES] = {
    "GIC distributor", "UART0", "UART1", "RTC"
};

/**
 * @funcname log_unhandled
 *
 * @description
 * Reports the first access of a VM to a register of an emulated device page
 * that isn't emulated (later ones are silent).
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in] The VM.}
 * @row{device, uint32_t, [in] The emulated device.}
 * @row{offset, uint32_t, [in] The register offset in the page.}
 * @row{write, bool, [in] true for a write.}
 * @endtable
 *
 * @globals
 * @table
 * @row{device_names, const char *const[HV_MMIO_DEVICES], The names of the
 *   emulated devices}
 * @endtable
 *
 * @locals
 * @table
 * @row{word, uint32_t, The index of the register's word}
 * @row{bit, uint8_t, The word's bit in its byte of mmio_logged}
 * @row{logged, uint8_t *, The byte of mmio_logged}
 * @row{access, const char *, "read" or "write"}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MMIO_LOG_UNHANDLED_01}: @p log_unhandled() shall report the
 *   first access of a VM to a register of an emulated device that is not
 *   emulated.
 *   @traced_from{SRQ_HV_DEV_007, SRQ_HV_CON_003}
 *   @traces_to{LLRQ_MMIO_LOG_UNHANDLED_01, LLRQ_MMIO_LOG_UNHANDLED_02,
 *     LLRQ_MMIO_LOG_UNHANDLED_03}
 *
 * @llr
 * - @llrid{LLRQ_MMIO_LOG_UNHANDLED_01}: If bit @p{(offset / 4) % 8} of the byte
 *   @p{(offset / 4) / 8} of @p{mmio_logged[device]} of the VM is 0 and @p write
 *   is true, @p log_unhandled() shall set that bit and call @p hv_printf() once
 *   with @p{"[hv] %%s: %%s of %%s register 0x%%x, which isn't emulated
 *   (reported once)\n"}, the name of the VM, @p{"write"},
 *   @p{device_names[device]} and @p offset.
 *   @traced_from{HLRQ_MMIO_LOG_UNHANDLED_01}
 * - @llrid{LLRQ_MMIO_LOG_UNHANDLED_02}: If bit @p{(offset / 4) % 8} of the byte
 *   @p{(offset / 4) / 8} of @p{mmio_logged[device]} of the VM is 0 and @p write
 *   is false, @p log_unhandled() shall set that bit and call @p hv_printf()
 *   once with @p{"[hv] %%s: %%s of %%s register 0x%%x, which isn't emulated
 *   (reported once)\n"}, the name of the VM, @p{"read"},
 *   @p{device_names[device]} and @p offset.
 *   @traced_from{HLRQ_MMIO_LOG_UNHANDLED_01}
 * - @llrid{LLRQ_MMIO_LOG_UNHANDLED_03}: If bit @p{(offset / 4) % 8} of the byte
 *   @p{(offset / 4) / 8} of @p{mmio_logged[device]} of the VM is 1,
 *   @p log_unhandled() shall leave @p mmio_logged as it is and not call
 *   @p hv_printf().
 *   @traced_from{HLRQ_MMIO_LOG_UNHANDLED_01}
 *
 * @design
 * 1. Set @p word to @p{offset / 4U}. @llrref{LLRQ_MMIO_LOG_UNHANDLED_01},
 *    @llrref{LLRQ_MMIO_LOG_UNHANDLED_02}, @llrref{LLRQ_MMIO_LOG_UNHANDLED_03}
 * 2. Set @p bit to @p{(uint8_t) (1U << (word % 8U))}.
 *    @llrref{LLRQ_MMIO_LOG_UNHANDLED_01}, @llrref{LLRQ_MMIO_LOG_UNHANDLED_02},
 *    @llrref{LLRQ_MMIO_LOG_UNHANDLED_03}
 * 3. Set @p logged to the address of
 *    @p{vm->arch.mmio_logged[device][word / 8U]}.
 *    @llrref{LLRQ_MMIO_LOG_UNHANDLED_01}, @llrref{LLRQ_MMIO_LOG_UNHANDLED_02},
 *    @llrref{LLRQ_MMIO_LOG_UNHANDLED_03}
 * 4. If @p{(*logged & bit)} is equal to @p{0U}:
 *    @llrref{LLRQ_MMIO_LOG_UNHANDLED_01}, @llrref{LLRQ_MMIO_LOG_UNHANDLED_02},
 *    @llrref{LLRQ_MMIO_LOG_UNHANDLED_03}
 *    1. If @p write is true: @llrref{LLRQ_MMIO_LOG_UNHANDLED_01}
 *       1. Set @p access to @p{"write"}.
 *    2. Otherwise: @llrref{LLRQ_MMIO_LOG_UNHANDLED_02}
 *       1. Set @p access to @p{"read"}.
 *    3. Set the bits @p bit in @p{*logged}.
 *    4. Call @p hv_printf() with the arguments @p{"[hv] %%s: %%s of %%s
 *       register 0x%%x, which isn't emulated "} @p{"(reported once)\n"},
 *       @p{vm->config->name}, @p access, @p{device_names[device]} and
 *       @p offset.
 *
 * @calls
 * - hv_printf()
 */
static void log_unhandled(hv_vm_t *vm, uint32_t device, uint32_t offset,
                          bool write)
{
    uint32_t word = offset / 4U;
    uint8_t bit = (uint8_t) (1U << (word % 8U));
    uint8_t *logged = &vm->arch.mmio_logged[device][word / 8U];

    if ((*logged & bit) == 0U) {
        const char *access;

        if (write) {
            access = "write";
        } else {
            access = "read";
        }
        *logged |= bit;
        hv_printf("[hv] %s: %s of %s register 0x%x, which isn't emulated "
                  "(reported once)\n", vm->config->name, access,
                  device_names[device], offset);
    }
}

/**
 * @funcname device_of
 *
 * @description
 * Returns the emulated device page of a guest-physical address.
 *
 * @params
 * @table
 * @row{vm, const hv_vm_t *, [in] The VM.}
 * @row{ipa, uint64_t, [in] The guest-physical address.}
 * @endtable
 *
 * @return The device (HV_MMIO_GICD, _UART0, _UART1, _RTC), or HV_MMIO_DEVICES
 *         if the address isn't in an emulated page.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{device_pages, static const uint64_t[HV_MMIO_DEVICES], The guest-physical
 *   page of each device}
 * @row{page, uint64_t, The page of the address}
 * @row{device, uint32_t, The device found}
 * @row{i, uint32_t, The index of a device}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MMIO_DEVICE_OF_01}: If a guest physical address is in the page
 *   of the distributor, @p device_of() shall return @p{HV_MMIO_GICD}.
 *   @traced_from{SRQ_HV_DEV_003, SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_MMIO_DEVICE_OF_01}
 * - @hlrid{HLRQ_MMIO_DEVICE_OF_02}: If a guest physical address is in the page
 *   of the real-time clock, @p device_of() shall return @p{HV_MMIO_RTC}.
 *   @traced_from{SRQ_HV_DEV_003, SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_MMIO_DEVICE_OF_01}
 * - @hlrid{HLRQ_MMIO_DEVICE_OF_03}: If a guest physical address is in the page
 *   of UART 0 and the guest does not use that UART directly, @p device_of()
 *   shall return @p{HV_MMIO_UART0}.
 *   @traced_from{SRQ_HV_DEV_003, SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_MMIO_DEVICE_OF_02}
 * - @hlrid{HLRQ_MMIO_DEVICE_OF_04}: If a guest physical address is in the page
 *   of UART 1 and the guest does not use that UART directly, @p device_of()
 *   shall return @p{HV_MMIO_UART1}.
 *   @traced_from{SRQ_HV_DEV_003, SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_MMIO_DEVICE_OF_03}
 * - @hlrid{HLRQ_MMIO_DEVICE_OF_05}: If a guest physical address is in a page
 *   that is not emulated, or in the page of a UART that the guest uses
 *   directly, @p device_of() shall return @p{HV_MMIO_DEVICES} (no device).
 *   @traced_from{SRQ_HV_DEV_003, SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_MMIO_DEVICE_OF_04}
 *
 * @llr
 * - @llrid{LLRQ_MMIO_DEVICE_OF_01}: If the page of @p ipa (@p ipa with the bits
 *   @p{PAGE_OFFSET_MASK} cleared) is @p{HV_GUEST_GICD} or @p{HV_GUEST_RTC},
 *   @p device_of() shall return @p{HV_MMIO_GICD} or @p{HV_MMIO_RTC}, in this
 *   order.
 *   @traced_from{HLRQ_MMIO_DEVICE_OF_01, HLRQ_MMIO_DEVICE_OF_02}
 * - @llrid{LLRQ_MMIO_DEVICE_OF_02}: If the page of @p ipa is @p{HV_GUEST_UART0}
 *   and @p passthrough of UART 0 of the VM is false, @p device_of() shall
 *   return @p{HV_MMIO_UART0}.
 *   @traced_from{HLRQ_MMIO_DEVICE_OF_03}
 * - @llrid{LLRQ_MMIO_DEVICE_OF_03}: If the page of @p ipa is @p{HV_GUEST_UART1}
 *   and @p passthrough of UART 1 of the VM is false, @p device_of() shall
 *   return @p{HV_MMIO_UART1}.
 *   @traced_from{HLRQ_MMIO_DEVICE_OF_04}
 * - @llrid{LLRQ_MMIO_DEVICE_OF_04}: If the page of @p ipa is @p{HV_GUEST_UART0}
 *   and @p passthrough of UART 0 of the VM is true, or is @p{HV_GUEST_UART1}
 *   and @p passthrough of UART 1 is true, or is none of @p{HV_GUEST_GICD},
 *   @p{HV_GUEST_UART0}, @p{HV_GUEST_UART1} and @p{HV_GUEST_RTC}, @p device_of()
 *   shall return @p{HV_MMIO_DEVICES}.
 *   @traced_from{HLRQ_MMIO_DEVICE_OF_05}
 *
 * @design
 * 1. Set @p page to @p{ipa & ~PAGE_OFFSET_MASK}.
 *    @llrref{LLRQ_MMIO_DEVICE_OF_01}, @llrref{LLRQ_MMIO_DEVICE_OF_02},
 *    @llrref{LLRQ_MMIO_DEVICE_OF_03}, @llrref{LLRQ_MMIO_DEVICE_OF_04}
 * 2. Set @p device to @p{HV_MMIO_DEVICES}. @llrref{LLRQ_MMIO_DEVICE_OF_04}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p{HV_MMIO_DEVICES},
 *    repeat (after each pass: increment @p i): @llrref{LLRQ_MMIO_DEVICE_OF_01},
 *    @llrref{LLRQ_MMIO_DEVICE_OF_02}, @llrref{LLRQ_MMIO_DEVICE_OF_03},
 *    @llrref{LLRQ_MMIO_DEVICE_OF_04}
 *    1. If @p page is equal to @p{device_pages[i]}:
 *       @llrref{LLRQ_MMIO_DEVICE_OF_01}, @llrref{LLRQ_MMIO_DEVICE_OF_02},
 *       @llrref{LLRQ_MMIO_DEVICE_OF_03}
 *       1. Set @p device to @p i.
 * 4. If (@p device is equal to @p{HV_MMIO_UART0} and
 *    @p{vm->arch.uart[0].passthrough} is true) or (@p device is equal to
 *    @p{HV_MMIO_UART1} and @p{vm->arch.uart[1].passthrough} is true):
 *    @llrref{LLRQ_MMIO_DEVICE_OF_02}, @llrref{LLRQ_MMIO_DEVICE_OF_03},
 *    @llrref{LLRQ_MMIO_DEVICE_OF_04}
 *    1. Set @p device to @p{HV_MMIO_DEVICES}.
 * 5. Return @p device. @llrref{LLRQ_MMIO_DEVICE_OF_01},
 *    @llrref{LLRQ_MMIO_DEVICE_OF_02}, @llrref{LLRQ_MMIO_DEVICE_OF_03},
 *    @llrref{LLRQ_MMIO_DEVICE_OF_04}
 *
 * @calls
 * None.
 */
static uint32_t device_of(const hv_vm_t *vm, uint64_t ipa)
{
    // Emulated device pages, by guest-physical address.
    static const uint64_t device_pages[HV_MMIO_DEVICES] = {
        HV_GUEST_GICD, HV_GUEST_UART0, HV_GUEST_UART1, HV_GUEST_RTC
    };
    uint64_t page = ipa & ~PAGE_OFFSET_MASK;
    uint32_t device = HV_MMIO_DEVICES;

    for (uint32_t i = 0U; i < HV_MMIO_DEVICES; i++) {
        if (page == device_pages[i]) {
            device = i;
        }
    }
    // A PL011 that is passed through is mapped and never comes here.
    if (((device == HV_MMIO_UART0) && vm->arch.uart[0].passthrough)
        || ((device == HV_MMIO_UART1) && vm->arch.uart[1].passthrough)) {
        device = HV_MMIO_DEVICES;
    }
    return device;
}

/**
 * @funcname emulate
 *
 * @description
 * Emulates an access to an emulated device page.
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in,out] The VM.}
 * @row{device, uint32_t, [in] The emulated device.}
 * @row{offset, uint32_t, [in] The register offset.}
 * @row{size, uint32_t, [in] The access size in bytes.}
 * @row{write, bool, [in] true for a write.}
 * @row{value, uint64_t *, [out] The value written, or where the value read is
 *   stored.}
 * @endtable
 *
 * @return Whether the register is emulated.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{known, bool, Whether the register is emulated}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MMIO_EMULATE_01}: @p emulate() shall emulate an access to an
 *   emulated device with the device.
 *   @traced_from{SRQ_HV_DEV_004, SRQ_HV_DEV_007}
 *   @traces_to{LLRQ_MMIO_EMULATE_01, LLRQ_MMIO_EMULATE_03,
 *     LLRQ_MMIO_EMULATE_04}
 * - @hlrid{HLRQ_MMIO_EMULATE_02}: @p emulate() shall give zero for an access of
 *   the wrong size to a PrimeCell device, as for a register that is not
 *   emulated.
 *   @traced_from{SRQ_HV_DEV_007}
 *   @traces_to{LLRQ_MMIO_EMULATE_02}
 * - @hlrid{HLRQ_MMIO_EMULATE_03}: If the register of the access is emulated,
 *   @p emulate() shall return true.
 *   @traced_from{SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_MMIO_EMULATE_01, LLRQ_MMIO_EMULATE_03,
 *     LLRQ_MMIO_EMULATE_04}
 * - @hlrid{HLRQ_MMIO_EMULATE_04}: If the register of the access is not
 *   emulated, or the access to a PrimeCell device has the wrong size,
 *   @p emulate() shall return false.
 *   @traced_from{SRQ_HV_DEV_004, SRQ_HV_DEV_007}
 *   @traces_to{LLRQ_MMIO_EMULATE_01, LLRQ_MMIO_EMULATE_02,
 *     LLRQ_MMIO_EMULATE_03, LLRQ_MMIO_EMULATE_04}
 *
 * @llr
 * - @llrid{LLRQ_MMIO_EMULATE_01}: If @p device is @p{HV_MMIO_GICD},
 *   @p emulate() shall return the result of @p vgicd_access() for @p vm,
 *   @p offset, @p size, @p write and @p value.
 *   @traced_from{HLRQ_MMIO_EMULATE_01, HLRQ_MMIO_EMULATE_03,
 *     HLRQ_MMIO_EMULATE_04}
 * - @llrid{LLRQ_MMIO_EMULATE_02}: If @p device is not @p{HV_MMIO_GICD}, and
 *   @p size is neither 4 nor 1, or @p size is 1 and @p offset is not 0,
 *   @p emulate() shall store 0 at @p value and return false, without calling
 *   @p vrtc_access() or @p vuart_access().
 *   @traced_from{HLRQ_MMIO_EMULATE_02, HLRQ_MMIO_EMULATE_04}
 * - @llrid{LLRQ_MMIO_EMULATE_03}: If @p device is @p{HV_MMIO_RTC}, and @p size
 *   is 4, or @p size is 1 and @p offset is 0, @p emulate() shall return the
 *   result of @p vrtc_access() for @p offset, @p write and @p value.
 *   @traced_from{HLRQ_MMIO_EMULATE_01, HLRQ_MMIO_EMULATE_03,
 *     HLRQ_MMIO_EMULATE_04}
 * - @llrid{LLRQ_MMIO_EMULATE_04}: If @p device is neither @p{HV_MMIO_GICD} nor
 *   @p{HV_MMIO_RTC}, and @p size is 4, or @p size is 1 and @p offset is 0,
 *   @p emulate() shall return the result of @p vuart_access() for the UART
 *   @p device minus @p{HV_MMIO_UART0} of the VM, @p offset, @p write and
 *   @p value.
 *   @traced_from{HLRQ_MMIO_EMULATE_01, HLRQ_MMIO_EMULATE_03,
 *     HLRQ_MMIO_EMULATE_04}
 *
 * @design
 * 1. If @p device is equal to @p{HV_MMIO_GICD}: @llrref{LLRQ_MMIO_EMULATE_01}
 *    1. Call @p vgicd_access() with the arguments @p vm, @p offset, @p size,
 *       @p write and @p value, and store the result in @p known.
 * 2. Otherwise, if @p size is not equal to @p{4U} and not ((@p size is equal to
 *    @p{1U} and @p offset is equal to @p{0U})): @llrref{LLRQ_MMIO_EMULATE_02}
 *    1. Set @p{*value} to @p{0U}.
 *    2. Set @p known to @p false.
 * 3. Otherwise, if @p device is equal to @p{HV_MMIO_RTC}:
 *    @llrref{LLRQ_MMIO_EMULATE_03}
 *    1. Call @p vrtc_access() with the arguments @p offset, @p write and
 *       @p value, and store the result in @p known.
 * 4. Otherwise: @llrref{LLRQ_MMIO_EMULATE_04}
 *    1. Call @p vuart_access() with the arguments the address of
 *       @p{vm->arch.uart[device - HV_MMIO_UART0]}, @p offset, @p write and
 *       @p value, and store the result in @p known.
 * 5. Return @p known. @llrref{LLRQ_MMIO_EMULATE_01},
 *    @llrref{LLRQ_MMIO_EMULATE_02}, @llrref{LLRQ_MMIO_EMULATE_03},
 *    @llrref{LLRQ_MMIO_EMULATE_04}
 *
 * @calls
 * - vgicd_access()
 * - vrtc_access()
 * - vuart_access()
 */
static bool emulate(hv_vm_t *vm, uint32_t device, uint32_t offset,
                    uint32_t size, bool write, uint64_t *value)
{
    bool known;

    if (device == HV_MMIO_GICD) {
        known = vgicd_access(vm, offset, size, write, value);
    } else if ((size != 4U) && !((size == 1U) && (offset == 0U))) {
        // The PrimeCells take word accesses (and byte ones to the data).
        *value = 0U;
        known = false;
    } else if (device == HV_MMIO_RTC) {
        known = vrtc_access(offset, write, value);
    } else {
        known = vuart_access(&vm->arch.uart[device - HV_MMIO_UART0], offset,
                             write, value);
    }
    return known;
}

/**
 * @funcname load_value
 *
 * @description
 * Keeps the low bytes of a value, sign-extended or not, as a W or X register
 * value (the result of a load, or the data of a store).
 *
 * @params
 * @table
 * @row{value, uint64_t, [in] The value.}
 * @row{size, uint32_t, [in] The access size in bytes.}
 * @row{sign, bool, [in] true to sign-extend.}
 * @row{sixty_four, bool, [in] true for an X register, false for a W one.}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bits, uint32_t, The access size in bits}
 * @row{result, uint64_t, The value}
 * @row{top, uint32_t, The top bit's number}
 * @row{sign_bit, uint64_t, The top bit}
 * @row{mask, uint64_t, The bits of the access}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MMIO_LOAD_VALUE_01}: @p load_value() shall give the value of a
 *   load or the data of a store of a size, sign-extended or not, as a 32 or
 *   64-bit register.
 *   @traced_from{SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_MMIO_LOAD_VALUE_01, LLRQ_MMIO_LOAD_VALUE_02,
 *     LLRQ_MMIO_LOAD_VALUE_03, LLRQ_MMIO_LOAD_VALUE_04}
 *
 * @llr
 * - @llrid{LLRQ_MMIO_LOAD_VALUE_01}: If @p size is less than 8, and @p sign is
 *   false or the top bit of the low @p size bytes of @p value is not set,
 *   @p load_value() shall take as the result the low @p size bytes of @p value,
 *   with the bits above them 0.
 *   @traced_from{HLRQ_MMIO_LOAD_VALUE_01}
 * - @llrid{LLRQ_MMIO_LOAD_VALUE_02}: If @p size is less than 8, @p sign is true
 *   and the top bit of the low @p size bytes of @p value is set,
 *   @p load_value() shall take as the result the low @p size bytes of @p value,
 *   with the bits above them 1.
 *   @traced_from{HLRQ_MMIO_LOAD_VALUE_01}
 * - @llrid{LLRQ_MMIO_LOAD_VALUE_03}: If @p size is 8 or more, @p load_value()
 *   shall take @p value as the result.
 *   @traced_from{HLRQ_MMIO_LOAD_VALUE_01}
 * - @llrid{LLRQ_MMIO_LOAD_VALUE_04}: @p load_value() shall return the result,
 *   with its bits 63 to 32 cleared if and only if @p sixty_four is false.
 *   @traced_from{HLRQ_MMIO_LOAD_VALUE_01}
 *
 * @design
 * 1. Set @p bits to @p{8U * size}. @llrref{LLRQ_MMIO_LOAD_VALUE_01},
 *    @llrref{LLRQ_MMIO_LOAD_VALUE_02}, @llrref{LLRQ_MMIO_LOAD_VALUE_03}
 * 2. Set @p result to @p value. @llrref{LLRQ_MMIO_LOAD_VALUE_01},
 *    @llrref{LLRQ_MMIO_LOAD_VALUE_02}, @llrref{LLRQ_MMIO_LOAD_VALUE_03}
 * 3. If @p bits is less than @p{64U}: @llrref{LLRQ_MMIO_LOAD_VALUE_01},
 *    @llrref{LLRQ_MMIO_LOAD_VALUE_02}
 *    1. Set @p top to @p{bits - 1U}.
 *    2. Set @p sign_bit to @p{1UL << top}.
 *    3. Set @p mask to @p{(sign_bit << 1) - 1U}.
 *    4. Keep only the bits @p mask of @p result.
 *    5. If @p sign is true and @p{(result & sign_bit)} is not equal to @p{0U}:
 *       @llrref{LLRQ_MMIO_LOAD_VALUE_02}
 *       1. Set the bits @p{~mask} in @p result.
 * 4. If @p sixty_four is false: @llrref{LLRQ_MMIO_LOAD_VALUE_04}
 *    1. Keep only the bits @p{0xFFFFFFFFUL} of @p result.
 * 5. Return @p result. @llrref{LLRQ_MMIO_LOAD_VALUE_04}
 *
 * @calls
 * None.
 */
static uint64_t load_value(uint64_t value, uint32_t size, bool sign,
                           bool sixty_four)
{
    uint32_t bits = 8U * size;
    uint64_t result = value;

    if (bits < 64U) {
        uint32_t top = bits - 1U;
        uint64_t sign_bit = 1UL << top;
        uint64_t mask = (sign_bit << 1) - 1U;

        result &= mask;
        if (sign && ((result & sign_bit) != 0U)) {
            result |= ~mask;
        }
    }
    if (!sixty_four) {
        result &= 0xFFFFFFFFUL;
    }
    return result;
}

/**
 * @funcname mmio_abort
 *
 * @description
 * Handles a data abort of the guest at stage 2: emulates the access to an
 * emulated device page and goes on after the instruction, or stops the VM.
 *
 * @params
 * @table
 * @row{vcpu, hv_vcpu_t *, [in,out] The vCPU.}
 * @row{esr, uint64_t, [in] ESR_EL2 of the abort.}
 * @endtable
 *
 * @return HV_CONTINUE, or HV_STOP.
 *
 * @globals
 * @table
 * @row{device_names, const char *const[HV_MMIO_DEVICES], The names of the
 *   emulated devices}
 * @endtable
 *
 * @locals
 * @table
 * @row{vm, hv_vm_t *, The vCPU's VM}
 * @row{regs, hv_guest_regs_t *, The guest's registers}
 * @row{hpfar, uint64_t, HPFAR_EL2: the faulting page}
 * @row{far, uint64_t, FAR_EL2: the faulting address}
 * @row{ipa, uint64_t, The guest-physical address}
 * @row{device, uint32_t, The emulated device}
 * @row{action, hv_action_e, What the run loop does next}
 * @row{sas, uint32_t, The access size field (log2)}
 * @row{size, uint32_t, The access size in bytes}
 * @row{reg, uint32_t, The register of the access (31: XZR)}
 * @row{write, bool, Whether it is a write}
 * @row{offset, uint32_t, The offset in the page}
 * @row{value, uint64_t, The value written or read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MMIO_MMIO_ABORT_01}: If a guest accesses an emulated device
 *   with an instruction that has a syndrome, @p mmio_abort() shall emulate the
 *   access, make the guest go on after the instruction and return
 *   @p{HV_CONTINUE}.
 *   @traced_from{SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_MMIO_MMIO_ABORT_03, LLRQ_MMIO_MMIO_ABORT_04,
 *     LLRQ_MMIO_MMIO_ABORT_05, LLRQ_MMIO_MMIO_ABORT_06,
 *     LLRQ_MMIO_MMIO_ABORT_07, LLRQ_MMIO_MMIO_ABORT_08}
 * - @hlrid{HLRQ_MMIO_MMIO_ABORT_02}: If a guest accesses an address outside its
 *   RAM and devices, or a device by an instruction without a syndrome,
 *   @p mmio_abort() shall print a message and its registers for the VM and
 *   return @p{HV_STOP}.
 *   @traced_from{SRQ_HV_MEM_002, SRQ_HV_ERR_001, SRQ_HV_DEV_008}
 *   @traces_to{LLRQ_MMIO_MMIO_ABORT_01, LLRQ_MMIO_MMIO_ABORT_02}
 *
 * @llr
 * - @llrid{LLRQ_MMIO_MMIO_ABORT_01}: If @p device_of() returns
 *   @p{HV_MMIO_DEVICES} for the guest physical address (the bits of HPFAR_EL2
 *   from @p{HPFAR_FIPA_SHIFT} up, shifted left by 12, with the bits
 *   @p{PAGE_OFFSET_MASK} of FAR_EL2), or @p{ESR_S1PTW} is set in @p esr,
 *   @p mmio_abort() shall call @p hv_printf() with @p{"[hv] %%s: access to
 *   guest-physical address 0x%%lx outside its RAM (ESR 0x%%lx)\n"}, the name of
 *   the VM, the address and @p esr, then @p hv_report_state() with @p vcpu, and
 *   return @p{HV_STOP}.
 *   @traced_from{HLRQ_MMIO_MMIO_ABORT_02}
 * - @llrid{LLRQ_MMIO_MMIO_ABORT_02}: If @p device_of() returns a device for the
 *   guest physical address, @p{ESR_S1PTW} is not set and @p{ESR_ISV} is not set
 *   in @p esr, @p mmio_abort() shall call @p hv_printf() with @p{"[hv] %%s:
 *   access to %%s at 0x%%lx by an instruction that can't be emulated (ESR
 *   0x%%lx)\n"}, the name of the VM, @p device_names of the device, the address
 *   and @p esr, then @p hv_report_state() with @p vcpu, and return @p{HV_STOP}.
 *   @traced_from{HLRQ_MMIO_MMIO_ABORT_02}
 * - @llrid{LLRQ_MMIO_MMIO_ABORT_03}: If @p device_of() returns a device,
 *   @p{ESR_S1PTW} is not set, @p{ESR_ISV} and @p{ESR_WNR} are set in @p esr and
 *   the register of the access (the field at @p{ESR_SRT_SHIFT}) is not
 *   @p{REG_XZR}, @p mmio_abort() shall call @p emulate() once with the VM, the
 *   device, the bits @p{PAGE_OFFSET_MASK} of the address, the size (1 shifted
 *   left by the field at @p{ESR_SAS_SHIFT}), true and the result of
 *   @p load_value() for that register of the guest, the size, false and true.
 *   @traced_from{HLRQ_MMIO_MMIO_ABORT_01}
 * - @llrid{LLRQ_MMIO_MMIO_ABORT_04}: If @p device_of() returns a device,
 *   @p{ESR_S1PTW} is not set, @p{ESR_ISV} and @p{ESR_WNR} are set in @p esr and
 *   the register of the access is @p{REG_XZR}, @p mmio_abort() shall call
 *   @p emulate() once with the VM, the device, the bits @p{PAGE_OFFSET_MASK} of
 *   the address, the size, true and the value 0.
 *   @traced_from{HLRQ_MMIO_MMIO_ABORT_01}
 * - @llrid{LLRQ_MMIO_MMIO_ABORT_05}: If @p device_of() returns a device,
 *   @p{ESR_S1PTW} is not set, @p{ESR_ISV} is set and @p{ESR_WNR} is not set in
 *   @p esr, @p mmio_abort() shall call @p emulate() once with the VM, the
 *   device, the bits @p{PAGE_OFFSET_MASK} of the address, the size, false and a
 *   value of 0 to replace.
 *   @traced_from{HLRQ_MMIO_MMIO_ABORT_01}
 * - @llrid{LLRQ_MMIO_MMIO_ABORT_06}: If and only if @p device_of() returns a
 *   device, @p{ESR_S1PTW} is not set, @p{ESR_ISV} is set, @p{ESR_WNR} is not
 *   set in @p esr and the register of the access is not @p{REG_XZR},
 *   @p mmio_abort() shall store in that register of the guest the result of
 *   @p load_value() for the value that @p emulate() gives, the size, whether
 *   @p{ESR_SSE} is set and whether @p{ESR_SF} is set in @p esr.
 *   @traced_from{HLRQ_MMIO_MMIO_ABORT_01}
 * - @llrid{LLRQ_MMIO_MMIO_ABORT_07}: If and only if @p emulate() returns false,
 *   @p mmio_abort() shall call @p log_unhandled() once with the VM, the device,
 *   the bits @p{PAGE_OFFSET_MASK} of the address and whether @p{ESR_WNR} is set
 *   in @p esr.
 *   @traced_from{HLRQ_MMIO_MMIO_ABORT_01}
 * - @llrid{LLRQ_MMIO_MMIO_ABORT_08}: If @p device_of() returns a device,
 *   @p{ESR_S1PTW} is not set and @p{ESR_ISV} is set in @p esr, @p mmio_abort()
 *   shall add 4 to @p elr of the guest and return @p{HV_CONTINUE}.
 *   @traced_from{HLRQ_MMIO_MMIO_ABORT_01}
 *
 * @design
 * 1. Set @p vm to @p{vcpu->vm}. @llrref{LLRQ_MMIO_MMIO_ABORT_01},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_02}, @llrref{LLRQ_MMIO_MMIO_ABORT_03},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_04}, @llrref{LLRQ_MMIO_MMIO_ABORT_05},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_06}, @llrref{LLRQ_MMIO_MMIO_ABORT_07},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_08}
 * 2. Set @p regs to the address of @p{vcpu->arch.regs}.
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_03}, @llrref{LLRQ_MMIO_MMIO_ABORT_06},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_08}
 * 3. Set @p hpfar to @p{read_sysreg(hpfar_el2)}.
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_01}, @llrref{LLRQ_MMIO_MMIO_ABORT_02},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_03}, @llrref{LLRQ_MMIO_MMIO_ABORT_04},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_05}
 * 4. Set @p far to @p{read_sysreg(far_el2)}. @llrref{LLRQ_MMIO_MMIO_ABORT_01},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_02}, @llrref{LLRQ_MMIO_MMIO_ABORT_03},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_04}, @llrref{LLRQ_MMIO_MMIO_ABORT_05}
 * 5. Set @p ipa to
 *    @p{((hpfar >> HPFAR_FIPA_SHIFT) << 12) | (far & PAGE_OFFSET_MASK)}.
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_01}, @llrref{LLRQ_MMIO_MMIO_ABORT_02},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_03}, @llrref{LLRQ_MMIO_MMIO_ABORT_04},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_05}
 * 6. Call @p device_of() with the arguments @p vm and @p ipa, and store the
 *    result in @p device. @llrref{LLRQ_MMIO_MMIO_ABORT_01},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_02}, @llrref{LLRQ_MMIO_MMIO_ABORT_03},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_04}, @llrref{LLRQ_MMIO_MMIO_ABORT_05},
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_07}
 * 7. Set @p action to @p{HV_CONTINUE}. @llrref{LLRQ_MMIO_MMIO_ABORT_08}
 * 8. If @p device is equal to @p{HV_MMIO_DEVICES} or @p{(esr & ESR_S1PTW)} is
 *    not equal to @p{0U}: @llrref{LLRQ_MMIO_MMIO_ABORT_01}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] %%s: access to guest-physical address 0x%%lx "}
 *       @p{"outside its RAM (ESR 0x%%lx)\n"}, @p{vm->config->name}, @p ipa and
 *       @p esr.
 *    2. Call @p hv_report_state() with the argument @p vcpu.
 *    3. Set @p action to @p{HV_STOP}.
 * 9. Otherwise, if @p{(esr & ESR_ISV)} is equal to @p{0U}:
 *    @llrref{LLRQ_MMIO_MMIO_ABORT_02}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] %%s: access to %%s at 0x%%lx by an instruction "}
 *       @p{"that can't be emulated (ESR 0x%%lx)\n"}, @p{vm->config->name},
 *       @p{device_names[device]}, @p ipa and @p esr.
 *    2. Call @p hv_report_state() with the argument @p vcpu.
 *    3. Set @p action to @p{HV_STOP}.
 * 10. Otherwise: @llrref{LLRQ_MMIO_MMIO_ABORT_03},
 *     @llrref{LLRQ_MMIO_MMIO_ABORT_04}, @llrref{LLRQ_MMIO_MMIO_ABORT_05},
 *     @llrref{LLRQ_MMIO_MMIO_ABORT_06}, @llrref{LLRQ_MMIO_MMIO_ABORT_07},
 *     @llrref{LLRQ_MMIO_MMIO_ABORT_08}
 *     1. Set @p sas to @p{(uint32_t) ((esr >> ESR_SAS_SHIFT) & ESR_SAS_MASK)}.
 *     2. Set @p size to @p{(uint32_t) 1U << sas}.
 *     3. Set @p reg to @p{(uint32_t) ((esr >> ESR_SRT_SHIFT) & ESR_SRT_MASK)}.
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_03}, @llrref{LLRQ_MMIO_MMIO_ABORT_04},
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_06}
 *     4. Set @p write to @p{(esr & ESR_WNR) != 0U}.
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_03}, @llrref{LLRQ_MMIO_MMIO_ABORT_04},
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_05}, @llrref{LLRQ_MMIO_MMIO_ABORT_06},
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_07}
 *     5. Set @p offset to @p{(uint32_t) (ipa & PAGE_OFFSET_MASK)}.
 *     6. Set @p value to @p{0U}. @llrref{LLRQ_MMIO_MMIO_ABORT_04},
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_05}
 *     7. If @p write is true and @p reg is not equal to @p{REG_XZR}:
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_03}, @llrref{LLRQ_MMIO_MMIO_ABORT_04},
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_05}
 *        1. Call @p load_value() with the arguments @p{regs->x[reg]}, @p size,
 *           @p false and @p true, and store the result in @p value.
 *     8. If @p{emulate(vm, device, offset, size, write, &value)} is false:
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_03}, @llrref{LLRQ_MMIO_MMIO_ABORT_04},
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_05}, @llrref{LLRQ_MMIO_MMIO_ABORT_07}
 *        1. Call @p log_unhandled() with the arguments @p vm, @p device,
 *           @p offset and @p write.
 *     9. If @p write is false and @p reg is not equal to @p{REG_XZR}:
 *        @llrref{LLRQ_MMIO_MMIO_ABORT_06}
 *        1. Call @p load_value() with the arguments @p value, @p size,
 *           @p{(esr & ESR_SSE) != 0U} and @p{(esr & ESR_SF) != 0U}, and store
 *           the result in @p{regs->x[reg]}.
 *     10. Add @p{4U} to @p{regs->elr}. @llrref{LLRQ_MMIO_MMIO_ABORT_08}
 * 11. Return @p action. @llrref{LLRQ_MMIO_MMIO_ABORT_01},
 *     @llrref{LLRQ_MMIO_MMIO_ABORT_02}, @llrref{LLRQ_MMIO_MMIO_ABORT_08}
 *
 * @calls
 * - device_of()
 * - hv_printf()
 * - hv_report_state()
 * - load_value()
 * - emulate()
 * - log_unhandled()
 */
hv_action_e mmio_abort(hv_vcpu_t *vcpu, uint64_t esr)
{
    hv_vm_t *vm = vcpu->vm;
    hv_guest_regs_t *regs = &vcpu->arch.regs;
    uint64_t hpfar = read_sysreg(hpfar_el2);
    uint64_t far = read_sysreg(far_el2);
    uint64_t ipa = ((hpfar >> HPFAR_FIPA_SHIFT) << 12)
                   | (far & PAGE_OFFSET_MASK);
    uint32_t device = device_of(vm, ipa);
    hv_action_e action = HV_CONTINUE;

    if ((device == HV_MMIO_DEVICES) || ((esr & ESR_S1PTW) != 0U)) {
        hv_printf("[hv] %s: access to guest-physical address 0x%lx "
                  "outside its RAM (ESR 0x%lx)\n", vm->config->name, ipa,
                  esr);
        hv_report_state(vcpu);
        action = HV_STOP;
    } else if ((esr & ESR_ISV) == 0U) {
        hv_printf("[hv] %s: access to %s at 0x%lx by an instruction "
                  "that can't be emulated (ESR 0x%lx)\n", vm->config->name,
                  device_names[device], ipa, esr);
        hv_report_state(vcpu);
        action = HV_STOP;
    } else {
        uint32_t sas = (uint32_t) ((esr >> ESR_SAS_SHIFT) & ESR_SAS_MASK);
        uint32_t size = (uint32_t) 1U << sas;
        uint32_t reg = (uint32_t) ((esr >> ESR_SRT_SHIFT) & ESR_SRT_MASK);
        bool write = (esr & ESR_WNR) != 0U;
        uint32_t offset = (uint32_t) (ipa & PAGE_OFFSET_MASK);
        uint64_t value = 0U;

        if (write && (reg != REG_XZR)) {
            value = load_value(regs->x[reg], size, false, true);
        }
        if (!emulate(vm, device, offset, size, write, &value)) {
            log_unhandled(vm, device, offset, write);
        }
        if (!write && (reg != REG_XZR)) {
            regs->x[reg] = load_value(value, size, (esr & ESR_SSE) != 0U,
                                      (esr & ESR_SF) != 0U);
        }
        regs->elr += 4U;        // Past the load or store
    }
    return action;
}
