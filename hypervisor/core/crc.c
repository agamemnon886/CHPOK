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
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and declarations
 * are in include/hv/hv.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from hypervisor/src/crc.c
 * (the common code and its headers are in hypervisor/core).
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
 * Check of the hypervisor image at boot: the CRC-32 of the loaded image,
 * from hv_image_begin up to the word at hv_image_crc (hv.lds), must be the
 * one hvcrc.py wrote into that word after linking. The CRC is the one of
 * zlib and IEEE 802.3 (reflected polynomial 0x04C11DB7, initial value and
 * final XOR 0xFFFFFFFF; the CRC of "123456789" is 0xCBF43926). It detects
 * accidental corruption, not deliberate changes: whoever changes the image
 * can also change the stored CRC.
 */

#include <hv/hv.h>

// CRC of each byte value, filled by the first hv_crc32().
static uint32_t crc_table[CRC32_TABLE_SIZE];
static bool crc_table_ready = false;

/**
 * @funcname crc_table_init
 *
 * @description
 * Fills the table of the CRC-32 of each byte value, used by hv_crc32().
 *
 * @globals
 * @table
 * @row{crc_table, uint32_t[256], The CRC of each byte value}
 * @row{crc_table_ready, bool, Whether crc_table is filled}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The byte value}
 * @row{value, uint32_t, The CRC of the byte value being computed}
 * @row{bit, uint32_t, The bit being shifted out}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CRC_CRC_TABLE_INIT_01}: @p crc_table_init() shall compute the
 *   table of the CRC-32 of each byte value with the polynomial of zlib and
 *   Ethernet.
 *   @traced_from{SRQ_HV_LIB_002}
 *   @traces_to{LLRQ_CRC_CRC_TABLE_INIT_01, LLRQ_CRC_CRC_TABLE_INIT_02,
 *     LLRQ_CRC_CRC_TABLE_INIT_03}
 *
 * @llr
 * - @llrid{LLRQ_CRC_CRC_TABLE_INIT_01}: @p crc_table_init() shall set
 *   @p{crc_table[i]}, for each @p i from 0 to @p{CRC32_TABLE_SIZE} minus 1, to
 *   the value that @p i becomes after @p{BITS_PER_BYTE} steps, and then set
 *   @p crc_table_ready to true.
 *   @traced_from{HLRQ_CRC_CRC_TABLE_INIT_01}
 * - @llrid{LLRQ_CRC_CRC_TABLE_INIT_02}: If bit 0 of the value is 1 at a step,
 *   @p crc_table_init() shall replace the value with the value shifted right by
 *   1 bit and XORed with @p{CRC32_POLYNOMIAL}.
 *   @traced_from{HLRQ_CRC_CRC_TABLE_INIT_01}
 * - @llrid{LLRQ_CRC_CRC_TABLE_INIT_03}: If bit 0 of the value is 0 at a step,
 *   @p crc_table_init() shall replace the value with the value shifted right by
 *   1 bit.
 *   @traced_from{HLRQ_CRC_CRC_TABLE_INIT_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p{CRC32_TABLE_SIZE},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_CRC_CRC_TABLE_INIT_01}, @llrref{LLRQ_CRC_CRC_TABLE_INIT_02},
 *    @llrref{LLRQ_CRC_CRC_TABLE_INIT_03}
 *    1. Set @p value to @p i. @llrref{LLRQ_CRC_CRC_TABLE_INIT_01}
 *    2. Set @p bit to @p{0U}; then while @p bit is less than @p{BITS_PER_BYTE},
 *       repeat (after each pass: increment @p bit):
 *       @llrref{LLRQ_CRC_CRC_TABLE_INIT_01},
 *       @llrref{LLRQ_CRC_CRC_TABLE_INIT_02},
 *       @llrref{LLRQ_CRC_CRC_TABLE_INIT_03}
 *       1. If @p{(value & 1U)} is not equal to @p{0U}:
 *          @llrref{LLRQ_CRC_CRC_TABLE_INIT_02}
 *          1. Set @p value to @p{(value >> 1U) ^ CRC32_POLYNOMIAL}.
 *       2. Otherwise: @llrref{LLRQ_CRC_CRC_TABLE_INIT_03}
 *          1. Shift @p value right by @p{1U} bits.
 *    3. Set @p{crc_table[i]} to @p value. @llrref{LLRQ_CRC_CRC_TABLE_INIT_01}
 * 2. Set @p crc_table_ready to @p true. @llrref{LLRQ_CRC_CRC_TABLE_INIT_01}
 *
 * @calls
 * None.
 */
static void crc_table_init(void)
{
    for (uint32_t i = 0U; i < CRC32_TABLE_SIZE; i++) {
        uint32_t value = i;

        for (uint32_t bit = 0U; bit < BITS_PER_BYTE; bit++) {
            if ((value & 1U) != 0U) {
                value = (value >> 1U) ^ CRC32_POLYNOMIAL;
            } else {
                value >>= 1U;
            }
        }
        crc_table[i] = value;
    }
    crc_table_ready = true;
}

/**
 * @funcname hv_crc32
 *
 * @description
 * Computes the CRC-32 (zlib, IEEE 802.3) of a block of bytes.
 *
 * @params
 * @table
 * @row{data, const uint8_t *, [in] The bytes.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return The CRC-32.
 *
 * @globals
 * @table
 * @row{crc_table, uint32_t[256], The CRC of each byte value}
 * @row{crc_table_ready, bool, Whether crc_table is filled}
 * @endtable
 *
 * @locals
 * @table
 * @row{crc, uint32_t, The CRC so far}
 * @row{i, size_t, The index of the byte}
 * @row{index, uint32_t, The table entry for the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CRC_HV_CRC32_01}: @p hv_crc32() shall compute the CRC-32 of
 *   zlib and Ethernet of a block of bytes.
 *   @traced_from{SRQ_HV_LIB_002}
 *   @traces_to{LLRQ_CRC_HV_CRC32_01, LLRQ_CRC_HV_CRC32_02}
 *
 * @llr
 * - @llrid{LLRQ_CRC_HV_CRC32_01}: If and only if @p crc_table_ready is false,
 *   @p hv_crc32() shall call @p crc_table_init() once, before it reads
 *   @p crc_table.
 *   @traced_from{HLRQ_CRC_HV_CRC32_01}
 * - @llrid{LLRQ_CRC_HV_CRC32_02}: @p hv_crc32() shall start from the value
 *   @p{CRC32_INITIAL}, replace it, for each of the @p length bytes of @p data
 *   in their order, with the value shifted right by @p{BITS_PER_BYTE} bits and
 *   XORed with the element of @p crc_table whose index is the bits
 *   @p{BYTE_MASK} of the value XORed with the byte, and return the last value
 *   XORed with @p{CRC32_FINAL_XOR}.
 *   @traced_from{HLRQ_CRC_HV_CRC32_01}
 *
 * @design
 * 1. Set @p crc to @p{CRC32_INITIAL}. @llrref{LLRQ_CRC_HV_CRC32_02}
 * 2. If @p crc_table_ready is false: @llrref{LLRQ_CRC_HV_CRC32_01}
 *    1. Call @p crc_table_init().
 * 3. Set @p i to @p{0U}; then while @p i is less than @p length, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_CRC_HV_CRC32_02}
 *    1. Set @p index to @p{(crc ^ (uint32_t) data[i]) & BYTE_MASK}.
 *    2. Set @p crc to @p{(crc >> BITS_PER_BYTE) ^ crc_table[index]}.
 * 4. Return @p{crc ^ CRC32_FINAL_XOR}. @llrref{LLRQ_CRC_HV_CRC32_02}
 *
 * @calls
 * - crc_table_init()
 */
uint32_t hv_crc32(const uint8_t *data, size_t length)
{
    uint32_t crc = CRC32_INITIAL;

    if (!crc_table_ready) {
        crc_table_init();
    }
    for (size_t i = 0U; i < length; i++) {
        uint32_t index = (crc ^ (uint32_t) data[i]) & BYTE_MASK;

        crc = (crc >> BITS_PER_BYTE) ^ crc_table[index];
    }
    return crc ^ CRC32_FINAL_XOR;
}

/**
 * @funcname hv_image_check
 *
 * @description
 * Checks the CRC-32 of the hypervisor image at boot against the one stored
 * after linking. If it isn't the stored one, prints both and halts.
 *
 * @globals
 * @table
 * @row{hv_image_begin, const uint8_t[], The start of the loaded image (hv.lds)}
 * @row{hv_image_crc, const uint32_t, The stored CRC-32 (hv.lds, hvcrc.py)}
 * @endtable
 *
 * @locals
 * @table
 * @row{begin, uintptr_t, The address of the start of the image}
 * @row{end, uintptr_t, The address of the stored CRC}
 * @row{size, size_t, The size of the checked part}
 * @row{expected, uint32_t, The stored CRC-32}
 * @row{actual, uint32_t, The CRC-32 of the image}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CRC_HV_IMAGE_CHECK_01}: @p hv_image_check() shall compute the
 *   CRC-32 of the hypervisor image and stop the hypervisor, after printing both
 *   values, if it differs from the one stored when the image was linked.
 *   @traced_from{SRQ_HV_BOOT_002, SRQ_HV_BOOT_007, SRQ_HV_CFG_005}
 *   @traces_to{LLRQ_CRC_HV_IMAGE_CHECK_01, LLRQ_CRC_HV_IMAGE_CHECK_02}
 * - @hlrid{HLRQ_CRC_HV_IMAGE_CHECK_02}: @p hv_image_check() shall report a good
 *   check on the console with the size of the image.
 *   @traced_from{SRQ_HV_BOOT_006}
 *   @traces_to{LLRQ_CRC_HV_IMAGE_CHECK_03}
 *
 * @llr
 * - @llrid{LLRQ_CRC_HV_IMAGE_CHECK_01}: @p hv_image_check() shall call
 *   @p hv_crc32() once with @p hv_image_begin and the number of bytes from
 *   @p hv_image_begin to the address of @p hv_image_crc.
 *   @traced_from{HLRQ_CRC_HV_IMAGE_CHECK_01}
 * - @llrid{LLRQ_CRC_HV_IMAGE_CHECK_02}: If the result of @p hv_crc32() is not
 *   @p hv_image_crc, @p hv_image_check() shall call @p hv_printf() once with
 *   @p{"[hv] image CRC-32 mismatch: expected 0x%08x, actual 0x%08x\n"},
 *   @p hv_image_crc and the result, and then @p hv_fatal() with
 *   @p{"the hypervisor image is corrupted"}.
 *   @traced_from{HLRQ_CRC_HV_IMAGE_CHECK_01}
 * - @llrid{LLRQ_CRC_HV_IMAGE_CHECK_03}: If the result of @p hv_crc32() is
 *   @p hv_image_crc, @p hv_image_check() shall call @p hv_printf() once with
 *   @p{"[hv] image CRC-32 0x%08x OK (%%zu KiB)\n"}, the result and the number
 *   of bytes given to @p hv_crc32() shifted right by 10 bits, without calling
 *   @p hv_fatal().
 *   @traced_from{HLRQ_CRC_HV_IMAGE_CHECK_02}
 *
 * @design
 * 1. Set @p begin to @p{(uintptr_t) hv_image_begin}.
 *    @llrref{LLRQ_CRC_HV_IMAGE_CHECK_01}, @llrref{LLRQ_CRC_HV_IMAGE_CHECK_03}
 * 2. Set @p end to @p{(uintptr_t) &hv_image_crc}.
 *    @llrref{LLRQ_CRC_HV_IMAGE_CHECK_01}, @llrref{LLRQ_CRC_HV_IMAGE_CHECK_03}
 * 3. Set @p size to @p{(size_t) (end - begin)}.
 *    @llrref{LLRQ_CRC_HV_IMAGE_CHECK_01}, @llrref{LLRQ_CRC_HV_IMAGE_CHECK_03}
 * 4. Set @p expected to @p hv_image_crc. @llrref{LLRQ_CRC_HV_IMAGE_CHECK_02}
 * 5. Call @p hv_crc32() with the arguments @p hv_image_begin and @p size, and
 *    store the result in @p actual. @llrref{LLRQ_CRC_HV_IMAGE_CHECK_01},
 *    @llrref{LLRQ_CRC_HV_IMAGE_CHECK_02}, @llrref{LLRQ_CRC_HV_IMAGE_CHECK_03}
 * 6. If @p actual is not equal to @p{expected}:
 *    @llrref{LLRQ_CRC_HV_IMAGE_CHECK_02}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] image CRC-32 mismatch: expected 0x%08x, " "actual 0x%08x\n"},
 *       @p expected and @p actual.
 *    2. Call @p hv_fatal() with the argument
 *       @p{"the hypervisor image is corrupted"}.
 * 7. Call @p hv_printf() with the arguments
 *    @p{"[hv] image CRC-32 0x%08x OK (%%zu KiB)\n"}, @p actual and
 *    @p{size >> 10U}. @llrref{LLRQ_CRC_HV_IMAGE_CHECK_03}
 *
 * @calls
 * - hv_crc32()
 * - hv_printf()
 * - hv_fatal()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (hv_image_check()): the size of the
 * checked part is the distance between two linker addresses, which
 * aren't in one C object, so they are converted to integers.
 */
void hv_image_check(void)
{
    uintptr_t begin = (uintptr_t) hv_image_begin;
    uintptr_t end = (uintptr_t) &hv_image_crc;
    size_t size = (size_t) (end - begin);
    uint32_t expected = hv_image_crc;
    uint32_t actual = hv_crc32(hv_image_begin, size);

    if (actual != expected) {
        hv_printf("[hv] image CRC-32 mismatch: expected 0x%08x, "
                  "actual 0x%08x\n", expected, actual);
        hv_fatal("the hypervisor image is corrupted");
    }
    hv_printf("[hv] image CRC-32 0x%08x OK (%zu KiB)\n", actual,
              size >> 10U);
}
