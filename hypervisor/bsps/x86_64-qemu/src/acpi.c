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
 * hypervisor/arch/x86_64/acpi.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: the low level requirements
 * name the register and range helpers that the functions call.
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: find_madt() no longer raises a
 * length shorter than the header to the header size, which had no effect: the
 * loop reads no entry of such a table.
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
 * conditional operator; find_madt() names the offsets and sizes of the tables
 * (RSDP_*, RSDT_ENTRY_SIZE, XSDT_ENTRY_SIZE).
 */

/**
 * @file
 * The local APIC IDs of the physical CPUs, from the ACPI MADT that the
 * firmware (SeaBIOS under QEMU) leaves in low memory.
 */

#include <arch/internal.h>

/**
 * @funcname read8
 *
 * @description
 * Reads a byte of the ACPI tables at a physical address (identity-mapped by
 * entry.S).
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The physical address.}
 * @endtable
 *
 * @return The byte.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, const uint8_t *, The address as a pointer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_READ8_01}: @p read8() shall read a byte of the ACPI tables
 *   at a physical address.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_READ8_01}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_READ8_01}: @p read8() shall return the byte at the address
 *   @p pa, which the hypervisor maps at the same virtual address.
 *   @traced_from{HLRQ_ACPI_READ8_01}
 *
 * @design
 * 1. Set @p p to @p{(const uint8_t *) (uintptr_t) pa}.
 *    @llrref{LLRQ_ACPI_READ8_01}
 * 2. Return the value at @p p. @llrref{LLRQ_ACPI_READ8_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (read8()): the ACPI tables are at
 * physical addresses, identity-mapped by entry.S, which have to be
 * converted to pointers.
 */
static uint8_t read8(uint64_t pa)
{
    const uint8_t *p = (const uint8_t *) (uintptr_t) pa;

    return *p;
}

/**
 * @funcname read16
 *
 * @description
 * Reads a little-endian 16-bit value of the ACPI tables, byte by byte (it
 * needn't be aligned).
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The physical address.}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_READ16_01}: @p read16() shall read a little-endian 16-bit
 *   value of the ACPI tables at any alignment.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_READ16_01}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_READ16_01}: @p read16() shall return the 16-bit value
 *   whose low byte is the result of @p read8() for @p pa and whose high byte is
 *   the result of @p read8() for @p pa plus 1.
 *   @traced_from{HLRQ_ACPI_READ16_01}
 *
 * @design
 * 1. Return @p{(uint32_t) read8(pa) | ((uint32_t) read8(pa + 1U) << 8)}.
 *    @llrref{LLRQ_ACPI_READ16_01}
 *
 * @calls
 * - read8()
 */
static uint32_t read16(uint64_t pa)
{
    return (uint32_t) read8(pa) | ((uint32_t) read8(pa + 1U) << 8);
}

/**
 * @funcname read32
 *
 * @description
 * Reads a little-endian 32-bit value of the ACPI tables.
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The physical address.}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_READ32_01}: @p read32() shall read a little-endian 32-bit
 *   value of the ACPI tables.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_READ32_01}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_READ32_01}: @p read32() shall return the 32-bit value
 *   whose low 16 bits are the result of @p read16() for @p pa and whose high 16
 *   bits are the result of @p read16() for @p pa plus 2.
 *   @traced_from{HLRQ_ACPI_READ32_01}
 *
 * @design
 * 1. Return @p{read16(pa) | (read16(pa + 2U) << 16)}.
 *    @llrref{LLRQ_ACPI_READ32_01}
 *
 * @calls
 * - read16()
 */
static uint32_t read32(uint64_t pa)
{
    return read16(pa) | (read16(pa + 2U) << 16);
}

/**
 * @funcname read64
 *
 * @description
 * Reads a little-endian 64-bit value of the ACPI tables.
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The physical address.}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_READ64_01}: @p read64() shall read a little-endian 64-bit
 *   value of the ACPI tables.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_READ64_01}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_READ64_01}: @p read64() shall return the 64-bit value
 *   whose low 32 bits are the result of @p read32() for @p pa and whose high 32
 *   bits are the result of @p read32() for @p pa plus 4.
 *   @traced_from{HLRQ_ACPI_READ64_01}
 *
 * @design
 * 1. Return @p{(uint64_t) read32(pa) | ((uint64_t) read32(pa + 4U) << 32)}.
 *    @llrref{LLRQ_ACPI_READ64_01}
 *
 * @calls
 * - read32()
 */
static uint64_t read64(uint64_t pa)
{
    return (uint64_t) read32(pa) | ((uint64_t) read32(pa + 4U) << 32);
}

/**
 * @funcname checksum_ok
 *
 * @description
 * Checks the checksum of an ACPI structure: its bytes add up to 0, modulo
 * 256.
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The physical address of the structure.}
 * @row{length, uint32_t, [in] Its length in bytes.}
 * @endtable
 *
 * @return true if the checksum is right.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{sum, uint8_t, The sum of the bytes so far, modulo 256}
 * @row{i, uint32_t, The index of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_CHECKSUM_OK_01}: If the bytes of an ACPI structure add up
 *   to 0 modulo 256, @p checksum_ok() shall return true.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_CHECKSUM_OK_01}
 * - @hlrid{HLRQ_ACPI_CHECKSUM_OK_02}: If the bytes of an ACPI structure do not
 *   add up to 0 modulo 256, @p checksum_ok() shall return false.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_CHECKSUM_OK_02}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_CHECKSUM_OK_01}: If the sum of the @p length bytes from
 *   @p pa, read with @p read8(), is 0 modulo 256, @p checksum_ok() shall return
 *   true.
 *   @traced_from{HLRQ_ACPI_CHECKSUM_OK_01}
 * - @llrid{LLRQ_ACPI_CHECKSUM_OK_02}: If the sum of the @p length bytes from
 *   @p pa, read with @p read8(), is not 0 modulo 256, @p checksum_ok() shall
 *   return false.
 *   @traced_from{HLRQ_ACPI_CHECKSUM_OK_02}
 *
 * @design
 * 1. Set @p sum to @p{0U}. @llrref{LLRQ_ACPI_CHECKSUM_OK_01},
 *    @llrref{LLRQ_ACPI_CHECKSUM_OK_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p length, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_ACPI_CHECKSUM_OK_01},
 *    @llrref{LLRQ_ACPI_CHECKSUM_OK_02}
 *    1. Set @p sum to @p{(uint8_t) (sum + read8(pa + i))}.
 * 3. Return @p{sum == 0U}. @llrref{LLRQ_ACPI_CHECKSUM_OK_01},
 *    @llrref{LLRQ_ACPI_CHECKSUM_OK_02}
 *
 * @calls
 * - read8()
 */
static bool checksum_ok(uint64_t pa, uint32_t length)
{
    uint8_t sum = 0U;

    for (uint32_t i = 0U; i < length; i++) {
        sum = (uint8_t) (sum + read8(pa + i));
    }
    return sum == 0U;
}

/**
 * @funcname signature_is
 *
 * @description
 * Checks whether the bytes at a physical address are a given signature.
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The physical address.}
 * @row{signature, const char *, [in] The signature's characters.}
 * @row{length, uint32_t, [in] The signature's length.}
 * @endtable
 *
 * @return true if all the bytes match.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{same, bool, Whether the bytes so far match}
 * @row{i, uint32_t, The index of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_SIGNATURE_IS_01}: If the bytes at a physical address are
 *   the signature given, @p signature_is() shall return true.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_SIGNATURE_IS_01}
 * - @hlrid{HLRQ_ACPI_SIGNATURE_IS_02}: If the bytes at a physical address
 *   differ from the signature given, @p signature_is() shall return false.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_SIGNATURE_IS_02}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_SIGNATURE_IS_01}: If each of the @p length bytes from
 *   @p pa, read with @p read8(), equals the byte of @p signature at the same
 *   position, @p signature_is() shall return true.
 *   @traced_from{HLRQ_ACPI_SIGNATURE_IS_01}
 * - @llrid{LLRQ_ACPI_SIGNATURE_IS_02}: If one of the @p length bytes from @p pa
 *   differs from the byte of @p signature at the same position,
 *   @p signature_is() shall return false, without reading the bytes after the
 *   first that differs.
 *   @traced_from{HLRQ_ACPI_SIGNATURE_IS_02}
 *
 * @design
 * 1. Set @p same to @p true. @llrref{LLRQ_ACPI_SIGNATURE_IS_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p length and @p same is
 *    true, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_ACPI_SIGNATURE_IS_01}, @llrref{LLRQ_ACPI_SIGNATURE_IS_02}
 *    1. Set @p same to @p{(read8(pa + i) == (uint8_t) signature[i])}.
 * 3. Return @p same. @llrref{LLRQ_ACPI_SIGNATURE_IS_01},
 *    @llrref{LLRQ_ACPI_SIGNATURE_IS_02}
 *
 * @calls
 * - read8()
 */
static bool signature_is(uint64_t pa, const char *signature, uint32_t length)
{
    bool same = true;

    for (uint32_t i = 0U; (i < length) && same; i++) {
        same = (read8(pa + i) == (uint8_t) signature[i]);
    }
    return same;
}

/**
 * @funcname find_rsdp_in
 *
 * @description
 * Looks for the ACPI RSDP in a memory range, on 16-byte boundaries.
 *
 * @params
 * @table
 * @row{start, uint64_t, [in] The start of the range.}
 * @row{end, uint64_t, [in] The end of the range (excluded).}
 * @endtable
 *
 * @return The address of the RSDP, or 0 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, uint64_t, The address of the RSDP found, or 0}
 * @row{pa, uint64_t, The address being checked}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_FIND_RSDP_IN_01}: If a range of memory holds the ACPI root
 *   pointer, with its signature and a good checksum, on a 16-byte boundary,
 *   @p find_rsdp_in() shall return the address of the first one.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_FIND_RSDP_IN_01}
 * - @hlrid{HLRQ_ACPI_FIND_RSDP_IN_02}: If a range of memory holds no ACPI root
 *   pointer on a 16-byte boundary, @p find_rsdp_in() shall return 0.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_FIND_RSDP_IN_02}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_FIND_RSDP_IN_01}: If an address from @p{start}, in steps
 *   of 16 and below @p end, has the signature @p{"RSD PTR "} in its 8 bytes (@p
 *   signature_is()) and a good checksum of its 20 bytes (@p checksum_ok()),
 *   @p find_rsdp_in() shall return the first such address, without looking at
 *   the addresses after it.
 *   @traced_from{HLRQ_ACPI_FIND_RSDP_IN_01}
 * - @llrid{LLRQ_ACPI_FIND_RSDP_IN_02}: If each address from @p{start}, in steps
 *   of 16 and below @p end, has another signature than @p{"RSD PTR "} or a bad
 *   checksum of its 20 bytes, @p find_rsdp_in() shall return 0.
 *   @traced_from{HLRQ_ACPI_FIND_RSDP_IN_02}
 *
 * @design
 * 1. Set @p found to @p{0U}. @llrref{LLRQ_ACPI_FIND_RSDP_IN_02}
 * 2. Set @p pa to @p{start}; then while @p pa is less than @p end and @p found
 *    is equal to @p{0U}, repeat (after each pass: add @p{16U} to @p pa):
 *    @llrref{LLRQ_ACPI_FIND_RSDP_IN_01}, @llrref{LLRQ_ACPI_FIND_RSDP_IN_02}
 *    1. If @p{signature_is(pa, "RSD PTR ", 8U) && checksum_ok(pa, 20U)} holds:
 *       @llrref{LLRQ_ACPI_FIND_RSDP_IN_01}
 *       1. Set @p found to @p pa.
 * 3. Return @p found. @llrref{LLRQ_ACPI_FIND_RSDP_IN_01},
 *    @llrref{LLRQ_ACPI_FIND_RSDP_IN_02}
 *
 * @calls
 * - signature_is()
 * - checksum_ok()
 */
static uint64_t find_rsdp_in(uint64_t start, uint64_t end)
{
    uint64_t found = 0U;

    for (uint64_t pa = start; (pa < end) && (found == 0U); pa += 16U) {
        if (signature_is(pa, "RSD PTR ", 8U) && checksum_ok(pa, 20U)) {
            found = pa;
        }
    }
    return found;
}

/**
 * @funcname find_rsdp
 *
 * @description
 * Finds the ACPI RSDP: in the first KiB of the EBDA, then in the BIOS area
 * 0xE0000-0xFFFFF.
 *
 * @return The address of the RSDP, or 0 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ebda, uint64_t, The address of the EBDA (from its segment at 0x40E)}
 * @row{rsdp, uint64_t, The address of the RSDP, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_FIND_RSDP_01}: @p find_rsdp() shall find the ACPI root
 *   pointer: in the first KiB of the extended BIOS data area, then in the BIOS
 *   area @p{0xE0000} to @p{0xFFFFF}.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_FIND_RSDP_01, LLRQ_ACPI_FIND_RSDP_02,
 *     LLRQ_ACPI_FIND_RSDP_03}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_FIND_RSDP_01}: If the EBDA address (16 times the 16-bit
 *   value at @p{EBDA_SEGMENT_PTR}, read with @p read16()) is not 0 and
 *   @p find_rsdp_in() for the 1024 bytes from it returns an address other than
 *   0, @p find_rsdp() shall return that address, without searching the BIOS
 *   area.
 *   @traced_from{HLRQ_ACPI_FIND_RSDP_01}
 * - @llrid{LLRQ_ACPI_FIND_RSDP_02}: If the EBDA address is 0, @p find_rsdp()
 *   shall return the result of @p find_rsdp_in() for @p{BIOS_AREA_START} to
 *   @p{BIOS_AREA_END}, without searching at the EBDA address.
 *   @traced_from{HLRQ_ACPI_FIND_RSDP_01}
 * - @llrid{LLRQ_ACPI_FIND_RSDP_03}: If the EBDA address is not 0 and
 *   @p find_rsdp_in() for the 1024 bytes from it returns 0, @p find_rsdp()
 *   shall return the result of @p find_rsdp_in() for @p{BIOS_AREA_START} to
 *   @p{BIOS_AREA_END}.
 *   @traced_from{HLRQ_ACPI_FIND_RSDP_01}
 *
 * @design
 * 1. Set @p ebda to @p{(uint64_t) read16(EBDA_SEGMENT_PTR) << 4}.
 *    @llrref{LLRQ_ACPI_FIND_RSDP_01}, @llrref{LLRQ_ACPI_FIND_RSDP_02},
 *    @llrref{LLRQ_ACPI_FIND_RSDP_03}
 * 2. Set @p rsdp to @p{0U}. @llrref{LLRQ_ACPI_FIND_RSDP_02}
 * 3. If @p ebda is not equal to @p{0U}: @llrref{LLRQ_ACPI_FIND_RSDP_01},
 *    @llrref{LLRQ_ACPI_FIND_RSDP_03}
 *    1. Call @p find_rsdp_in() with the arguments @p ebda and @p{ebda + 1024U},
 *       and store the result in @p rsdp.
 * 4. If @p rsdp is equal to @p{0U}: @llrref{LLRQ_ACPI_FIND_RSDP_02},
 *    @llrref{LLRQ_ACPI_FIND_RSDP_03}
 *    1. Call @p find_rsdp_in() with the arguments @p{BIOS_AREA_START} and
 *       @p{BIOS_AREA_END}, and store the result in @p rsdp.
 * 5. Return @p rsdp. @llrref{LLRQ_ACPI_FIND_RSDP_01},
 *    @llrref{LLRQ_ACPI_FIND_RSDP_02}, @llrref{LLRQ_ACPI_FIND_RSDP_03}
 *
 * @calls
 * - read16()
 * - find_rsdp_in()
 */
static uint64_t find_rsdp(void)
{
    uint64_t ebda = (uint64_t) read16(EBDA_SEGMENT_PTR) << 4;
    uint64_t rsdp = 0U;

    if (ebda != 0U) {
        rsdp = find_rsdp_in(ebda, ebda + 1024U);
    }
    if (rsdp == 0U) {
        rsdp = find_rsdp_in(BIOS_AREA_START, BIOS_AREA_END);
    }
    return rsdp;
}

/**
 * @funcname find_madt
 *
 * @description
 * Finds the MADT ("APIC" table) listed in the RSDT or, from ACPI 2.0 on, in
 * the XSDT.
 *
 * @params
 * @table
 * @row{rsdp, uint64_t, [in] The address of the RSDP.}
 * @endtable
 *
 * @return The address of the MADT, or 0 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{xsdt, bool, Whether the 64-bit XSDT is used}
 * @row{sdt, uint64_t, The address of the RSDT or XSDT}
 * @row{entry_size, uint32_t, The size of a table address: 4 or 8}
 * @row{length, uint32_t, The length of the RSDT or XSDT}
 * @row{madt, uint64_t, The address of the MADT, or 0}
 * @row{off, uint32_t, The offset of the table address being read}
 * @row{table, uint64_t, A table address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_FIND_MADT_01}: If the root table (the XSDT from ACPI 2.0
 *   on, the RSDT otherwise) lists the table of the interrupt controllers
 *   (MADT), @p find_madt() shall return its address.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_FIND_MADT_01, LLRQ_ACPI_FIND_MADT_02,
 *     LLRQ_ACPI_FIND_MADT_04}
 * - @hlrid{HLRQ_ACPI_FIND_MADT_02}: If the root table is too short or lists no
 *   table of the interrupt controllers, @p find_madt() shall return 0.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_FIND_MADT_01, LLRQ_ACPI_FIND_MADT_02,
 *     LLRQ_ACPI_FIND_MADT_03, LLRQ_ACPI_FIND_MADT_05}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_FIND_MADT_01}: If the revision (the byte at @p rsdp plus
 *   @p{RSDP_REVISION}, @p read8()) is @p{RSDP_REVISION_XSDT} or more and the
 *   64-bit address at @p rsdp plus @p{RSDP_XSDT} (@p read64()) is not 0,
 *   @p find_madt() shall use that address as the root table (the XSDT), whose
 *   entries are 64-bit addresses.
 *   @traced_from{HLRQ_ACPI_FIND_MADT_01, HLRQ_ACPI_FIND_MADT_02}
 * - @llrid{LLRQ_ACPI_FIND_MADT_02}: If the revision (the byte at @p rsdp plus
 *   @p{RSDP_REVISION}, @p read8()) is less than @p{RSDP_REVISION_XSDT}, or the
 *   64-bit address at @p rsdp plus @p{RSDP_XSDT} is 0, @p find_madt() shall use
 *   the 32-bit address at @p rsdp plus @p{RSDP_RSDT} (@p read32()) as the root
 *   table (the RSDT), whose entries are 32-bit addresses.
 *   @traced_from{HLRQ_ACPI_FIND_MADT_01, HLRQ_ACPI_FIND_MADT_02}
 * - @llrid{LLRQ_ACPI_FIND_MADT_03}: If the length of the root table (the 32-bit
 *   value at its offset 4, @p read32()) is less than @p{SDT_HEADER_SIZE},
 *   @p find_madt() shall read no entry and return 0.
 *   @traced_from{HLRQ_ACPI_FIND_MADT_02}
 * - @llrid{LLRQ_ACPI_FIND_MADT_04}: If an entry of the root table, from the
 *   offset @p{SDT_HEADER_SIZE} and whole within the length of the table, is the
 *   address of a table whose first 4 bytes are @p{"APIC"} (@p signature_is()),
 *   @p find_madt() shall return the first such address, without reading the
 *   entries after it.
 *   @traced_from{HLRQ_ACPI_FIND_MADT_01}
 * - @llrid{LLRQ_ACPI_FIND_MADT_05}: If no entry of the root table, from the
 *   offset @p{SDT_HEADER_SIZE} and whole within the length of the table, is the
 *   address of a table whose first 4 bytes are @p{"APIC"}, @p find_madt() shall
 *   return 0.
 *   @traced_from{HLRQ_ACPI_FIND_MADT_02}
 *
 * @design
 * 1. Set @p xsdt to @p{(read8(rsdp + RSDP_REVISION) >= RSDP_REVISION_XSDT) &&
 *    (read64(rsdp + RSDP_XSDT) != 0U)}. @llrref{LLRQ_ACPI_FIND_MADT_01},
 *    @llrref{LLRQ_ACPI_FIND_MADT_02}
 * 2. Set @p madt to @p{0U}. @llrref{LLRQ_ACPI_FIND_MADT_03},
 *    @llrref{LLRQ_ACPI_FIND_MADT_05}
 * 3. If @p xsdt is true: @llrref{LLRQ_ACPI_FIND_MADT_01}
 *    1. Call @p read64() with the argument @p{rsdp + RSDP_XSDT}, and store the
 *       result in @p sdt.
 *    2. Set @p entry_size to @p{XSDT_ENTRY_SIZE}.
 * 4. Otherwise: @llrref{LLRQ_ACPI_FIND_MADT_02}
 *    1. Set @p sdt to @p{(uint64_t) read32(rsdp + RSDP_RSDT)}.
 *    2. Set @p entry_size to @p{RSDT_ENTRY_SIZE}.
 * 5. Call @p read32() with the argument @p{sdt + 4U}, and store the result in
 *    @p length. @llrref{LLRQ_ACPI_FIND_MADT_03},
 *    @llrref{LLRQ_ACPI_FIND_MADT_04}, @llrref{LLRQ_ACPI_FIND_MADT_05}
 * 6. Set @p off to @p{SDT_HEADER_SIZE}; then while @p{(off + entry_size)} is
 *    less than or equal to @p length and @p madt is equal to @p{0U}, repeat
 *    (after each pass: add @p entry_size to @p off):
 *    @llrref{LLRQ_ACPI_FIND_MADT_03}, @llrref{LLRQ_ACPI_FIND_MADT_04},
 *    @llrref{LLRQ_ACPI_FIND_MADT_05}
 *    1. If @p xsdt is true: @llrref{LLRQ_ACPI_FIND_MADT_01}
 *       1. Call @p read64() with the argument @p{sdt + off}, and store the
 *          result in @p table.
 *    2. Otherwise: @llrref{LLRQ_ACPI_FIND_MADT_02}
 *       1. Set @p table to @p{(uint64_t) read32(sdt + off)}.
 *    3. If @p{signature_is(table, "APIC", 4U)} is true:
 *       @llrref{LLRQ_ACPI_FIND_MADT_04}
 *       1. Set @p madt to @p table.
 * 7. Return @p madt. @llrref{LLRQ_ACPI_FIND_MADT_03},
 *    @llrref{LLRQ_ACPI_FIND_MADT_04}, @llrref{LLRQ_ACPI_FIND_MADT_05}
 *
 * @calls
 * - read8()
 * - read64()
 * - read32()
 * - signature_is()
 */
static uint64_t find_madt(uint64_t rsdp)
{
    // ACPI 2.0 and later (revision >= 2) have the 64-bit XSDT.
    bool xsdt = (read8(rsdp + RSDP_REVISION) >= RSDP_REVISION_XSDT)
                && (read64(rsdp + RSDP_XSDT) != 0U);
    uint64_t sdt;
    uint32_t entry_size;
    uint64_t madt = 0U;

    if (xsdt) {
        sdt = read64(rsdp + RSDP_XSDT);
        entry_size = XSDT_ENTRY_SIZE;
    } else {
        sdt = (uint64_t) read32(rsdp + RSDP_RSDT);
        entry_size = RSDT_ENTRY_SIZE;
    }

    uint32_t length = read32(sdt + 4U);

    /*
     * The table's header is followed by the addresses of the other tables;
     * a table shorter than its header has none.
     */
    for (uint32_t off = SDT_HEADER_SIZE;
         ((off + entry_size) <= length) && (madt == 0U);
         off += entry_size) {
        uint64_t table;

        if (xsdt) {
            table = read64(sdt + off);
        } else {
            table = (uint64_t) read32(sdt + off);
        }
        if (signature_is(table, "APIC", 4U)) {
            madt = table;
        }
    }
    return madt;
}

/**
 * @funcname acpi_find_cpus
 *
 * @description
 * Fills a list with the local APIC IDs of the enabled CPUs in the MADT, at
 * most max of them. Stops the hypervisor if there is no MADT.
 *
 * @params
 * @table
 * @row{apic_ids, uint32_t[], [out] Where the APIC IDs are stored.}
 * @row{max, uint32_t, [in] The maximum number of CPUs.}
 * @endtable
 *
 * @return The number of CPUs found.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{rsdp, uint64_t, The address of the RSDP, or 0}
 * @row{madt, uint64_t, The address of the MADT, or 0}
 * @row{count, uint32_t, The number of CPUs found}
 * @row{length, uint32_t, The length of the MADT}
 * @row{off, uint32_t, The offset of the entry being read}
 * @row{type, uint32_t, The type of the entry}
 * @row{entry_length, uint32_t, The length of the entry}
 * @row{flags, uint32_t, The flags of a CPU entry}
 * @row{apic_id, uint32_t, The APIC ID of a CPU entry}
 * @row{cpu, bool, Whether the entry is a CPU}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ACPI_ACPI_FIND_CPUS_01}: @p acpi_find_cpus() shall list the
 *   local APIC IDs of the enabled CPUs that the ACPI tables describe, at most a
 *   maximum.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_ACPI_ACPI_FIND_CPUS_03, LLRQ_ACPI_ACPI_FIND_CPUS_04,
 *     LLRQ_ACPI_ACPI_FIND_CPUS_05, LLRQ_ACPI_ACPI_FIND_CPUS_06,
 *     LLRQ_ACPI_ACPI_FIND_CPUS_07, LLRQ_ACPI_ACPI_FIND_CPUS_08}
 * - @hlrid{HLRQ_ACPI_ACPI_FIND_CPUS_02}: @p acpi_find_cpus() shall stop the
 *   hypervisor with a message if there is no table of the interrupt
 *   controllers.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_ACPI_ACPI_FIND_CPUS_01, LLRQ_ACPI_ACPI_FIND_CPUS_02}
 *
 * @llr
 * - @llrid{LLRQ_ACPI_ACPI_FIND_CPUS_01}: If @p find_rsdp() returns 0,
 *   @p acpi_find_cpus() shall call @p hv_fatal() with @p{"no ACPI MADT found"},
 *   without calling @p find_madt().
 *   @traced_from{HLRQ_ACPI_ACPI_FIND_CPUS_02}
 * - @llrid{LLRQ_ACPI_ACPI_FIND_CPUS_02}: If @p find_rsdp() returns an address
 *   other than 0 and @p find_madt() for it returns 0, @p acpi_find_cpus() shall
 *   call @p hv_fatal() with @p{"no ACPI MADT found"}.
 *   @traced_from{HLRQ_ACPI_ACPI_FIND_CPUS_02}
 * - @llrid{LLRQ_ACPI_ACPI_FIND_CPUS_03}: @p acpi_find_cpus() shall read the
 *   entries of the MADT from the offset @p{MADT_ENTRIES}, the type of an entry
 *   in its first byte and its length in its second (@p read8()), while the
 *   first 2 bytes of an entry are within the length of the MADT (the 32-bit
 *   value at its offset 4, @p read32()) and fewer than @p max IDs are stored,
 *   and return the number of IDs stored.
 *   @traced_from{HLRQ_ACPI_ACPI_FIND_CPUS_01}
 * - @llrid{LLRQ_ACPI_ACPI_FIND_CPUS_04}: If an entry has the type
 *   @p{MADT_LOCAL_APIC}, a length of 8 or more and @p{MADT_CPU_ENABLED} set in
 *   the 32-bit flags at its offset 4, @p acpi_find_cpus() shall store the byte
 *   at its offset 3 in the next free element of @p apic_ids.
 *   @traced_from{HLRQ_ACPI_ACPI_FIND_CPUS_01}
 * - @llrid{LLRQ_ACPI_ACPI_FIND_CPUS_05}: If an entry has the type
 *   @p{MADT_LOCAL_X2APIC}, a length of 16 or more and @p{MADT_CPU_ENABLED} set
 *   in the 32-bit flags at its offset 8, @p acpi_find_cpus() shall store the
 *   32-bit value at its offset 4 in the next free element of @p apic_ids.
 *   @traced_from{HLRQ_ACPI_ACPI_FIND_CPUS_01}
 * - @llrid{LLRQ_ACPI_ACPI_FIND_CPUS_06}: If an entry has the type
 *   @p{MADT_LOCAL_APIC} and a length below 8, or the type @p{MADT_LOCAL_X2APIC}
 *   and a length below 16, or another type, or @p{MADT_CPU_ENABLED} is not set
 *   in its flags, @p acpi_find_cpus() shall store nothing in @p apic_ids for
 *   it.
 *   @traced_from{HLRQ_ACPI_ACPI_FIND_CPUS_01}
 * - @llrid{LLRQ_ACPI_ACPI_FIND_CPUS_07}: If the length of an entry is less than
 *   2, @p acpi_find_cpus() shall read no entry after it.
 *   @traced_from{HLRQ_ACPI_ACPI_FIND_CPUS_01}
 * - @llrid{LLRQ_ACPI_ACPI_FIND_CPUS_08}: If the length of an entry is 2 or
 *   more, @p acpi_find_cpus() shall read the next entry at the offset of the
 *   entry plus its length.
 *   @traced_from{HLRQ_ACPI_ACPI_FIND_CPUS_01}
 *
 * @design
 * 1. Call @p find_rsdp(), and store the result in @p rsdp.
 *    @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_01}, @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_02}
 * 2. Set @p count to @p{0U}. @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_03}
 * 3. If @p rsdp is not equal to @p{0U}: @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_02}
 *    1. Call @p find_madt() with the argument @p rsdp, and store the result in
 *       @p madt.
 * 4. Otherwise: @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_01}
 *    1. Set @p madt to @p{0U}.
 * 5. If @p madt is equal to @p{0U}: @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_01},
 *    @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_02}
 *    1. Call @p hv_fatal() with the argument @p{"no ACPI MADT found"}.
 * 6. Call @p read32() with the argument @p{madt + 4U}, and store the result in
 *    @p length. @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_03}
 * 7. Set @p off to @p{MADT_ENTRIES}. @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_03}
 * 8. While @p{(off + 2U)} is less than or equal to @p length and @p count is
 *    less than @p{max}: @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_03}
 *    1. Call @p read8() with the argument @p{madt + off}, and store the result
 *       in @p type. @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_04},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_05},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_06}
 *    2. Call @p read8() with the argument @p{madt + off + 1U}, and store the
 *       result in @p entry_length. @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_04},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_05},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_06},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_07},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_08}
 *    3. Set @p flags to @p{0U}. @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_06}
 *    4. Set @p apic_id to @p{0U}. @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_06}
 *    5. Set @p cpu to @p false. @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_06}
 *    6. If @p type is equal to @p{MADT_LOCAL_APIC} and @p entry_length is
 *       greater than or equal to @p{8U}: @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_04},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_06}
 *       1. Call @p read8() with the argument @p{madt + off + 3U}, and store the
 *          result in @p apic_id.
 *       2. Call @p read32() with the argument @p{madt + off + 4U}, and store
 *          the result in @p flags.
 *       3. Set @p cpu to @p true.
 *    7. Otherwise, if @p type is equal to @p{MADT_LOCAL_X2APIC} and
 *       @p entry_length is greater than or equal to @p{16U}:
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_05},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_06}
 *       1. Call @p read32() with the argument @p{madt + off + 4U}, and store
 *          the result in @p apic_id.
 *       2. Call @p read32() with the argument @p{madt + off + 8U}, and store
 *          the result in @p flags.
 *       3. Set @p cpu to @p true.
 *    8. If @p cpu is true and @p{(flags & MADT_CPU_ENABLED)} is not equal to
 *       @p{0U}: @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_04},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_05},
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_06}
 *       1. Set @p{apic_ids[count]} to @p apic_id.
 *       2. Increment @p count.
 *    9. If @p entry_length is less than @p{2U}:
 *       @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_07}
 *       1. Set @p off to @p length.
 *    10. Otherwise: @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_08}
 *        1. Add @p entry_length to @p off.
 * 9. Return @p count. @llrref{LLRQ_ACPI_ACPI_FIND_CPUS_03}
 *
 * @calls
 * - find_rsdp()
 * - find_madt()
 * - hv_fatal()
 * - read32()
 * - read8()
 */
uint32_t acpi_find_cpus(uint32_t apic_ids[], uint32_t max)
{
    uint64_t rsdp = find_rsdp();
    uint64_t madt;
    uint32_t count = 0U;

    if (rsdp != 0U) {
        madt = find_madt(rsdp);
    } else {
        madt = 0U;
    }
    if (madt == 0U) {
        hv_fatal("no ACPI MADT found");
    }

    uint32_t length = read32(madt + 4U);
    uint32_t off = MADT_ENTRIES;

    // Entries: type, length, then the type's fields.
    while (((off + 2U) <= length) && (count < max)) {
        uint32_t type = read8(madt + off);
        uint32_t entry_length = read8(madt + off + 1U);
        uint32_t flags = 0U;
        uint32_t apic_id = 0U;
        bool cpu = false;

        if ((type == MADT_LOCAL_APIC) && (entry_length >= 8U)) {
            apic_id = read8(madt + off + 3U);
            flags = read32(madt + off + 4U);
            cpu = true;
        } else if ((type == MADT_LOCAL_X2APIC) && (entry_length >= 16U)) {
            apic_id = read32(madt + off + 4U);
            flags = read32(madt + off + 8U);
            cpu = true;
        } else {
            // Other entries (I/O APIC, overrides, NMI) are not used.
        }
        // Disabled CPUs (only "online capable") can't be started.
        if (cpu && ((flags & MADT_CPU_ENABLED) != 0U)) {
            apic_ids[count] = apic_id;
            count++;
        }
        if (entry_length < 2U) {
            off = length;   // Malformed entry: stop
        } else {
            off += entry_length;
        }
    }
    return count;
}
