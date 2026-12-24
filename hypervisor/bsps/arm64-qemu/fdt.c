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
 * node_e (was node_t); the macros, types and declarations are in
 * arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/arm64/fdt.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps); memset() of the library
 * shared with the kernel replaces hv_memset().
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: requirements with more than one
 * "shall" are split into requirements of one "shall" each.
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
 * conditional operator; use_property() names the size of a cell
 * (FDT_CELL_SIZE).
 */

/**
 * @file
 * The host's flattened device tree, as QEMU 'virt' gives it (at the start
 * of the RAM): one pass over its structure block collects what the
 * hypervisor needs (hv_fdt_info_t): the RAM (/memory@...), the CPUs' MPIDRs
 * (/cpus/cpu@...), the GIC (/intc@...: version and register ranges), the PCI
 * configuration space (/pcie@...) and whether the second PL011 exists
 * (/pl011@9040000). Everything is checked against the size of the blob.
 */

#include <arch/internal.h>

/**
 * @funcname be32
 *
 * @description
 * Reads a big-endian 32-bit word of the device tree, byte by byte; the caller
 * checks that it is inside the blob.
 *
 * @params
 * @table
 * @row{p, const uint8_t *, [in] The blob.}
 * @row{offset, uint32_t, [in] The offset of the word.}
 * @endtable
 *
 * @return The word.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_FDT_BE32_01}: @p be32() shall read a big-endian 32-bit word of
 *   the device tree of the host at any alignment.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_BE32_01}
 *
 * @llr
 * - @llrid{LLRQ_FDT_BE32_01}: @p be32() shall return the 32-bit value whose
 *   bytes, from the most significant, are @p{p[offset]}, @p{p[offset + 1]},
 *   @p{p[offset + 2]} and @p{p[offset + 3]}.
 *   @traced_from{HLRQ_FDT_BE32_01}
 *
 * @design
 * 1. Return
 *    @p{((uint32_t) p[offset] << 24) | ((uint32_t) p[offset + 1U] << 16) |}
 *    @p{((uint32_t) p[offset + 2U] << 8) | (uint32_t) p[offset + 3U]}.
 *    @llrref{LLRQ_FDT_BE32_01}
 *
 * @calls
 * None.
 */
static uint32_t be32(const uint8_t *p, uint32_t offset)
{
    return ((uint32_t) p[offset] << 24) | ((uint32_t) p[offset + 1U] << 16)
           | ((uint32_t) p[offset + 2U] << 8) | (uint32_t) p[offset + 3U];
}

/**
 * @funcname align4
 *
 * @description
 * Rounds a size up to the 4-byte alignment of the tokens.
 *
 * @params
 * @table
 * @row{n, uint32_t, [in] The size.}
 * @endtable
 *
 * @return n rounded up to a multiple of 4.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_FDT_ALIGN4_01}: @p align4() shall round a size of the device
 *   tree up to a multiple of 4.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_ALIGN4_01}
 *
 * @llr
 * - @llrid{LLRQ_FDT_ALIGN4_01}: @p align4() shall return @p{(n + 3U) & ~3U}.
 *   @traced_from{HLRQ_FDT_ALIGN4_01}
 *
 * @design
 * 1. Return @p{(n + 3U) & ~3U}. @llrref{LLRQ_FDT_ALIGN4_01}
 *
 * @calls
 * None.
 */
static uint32_t align4(uint32_t n)
{
    return (n + 3U) & ~3U;
}

/**
 * @funcname name_is
 *
 * @description
 * Tells whether the NUL-terminated name at an offset of the blob starts with a
 * prefix, or is equal to it.
 *
 * @params
 * @table
 * @row{fdt, const fdt_t *, [in] The device tree.}
 * @row{offset, uint32_t, [in] The offset of the name.}
 * @row{limit, uint32_t, [in] The offset where the name must end (not read
 *   beyond).}
 * @row{prefix, const char *, [in] The prefix.}
 * @row{whole, bool, [in] true if the name must be equal to the prefix.}
 * @endtable
 *
 * @return true if the name matches.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index in the prefix}
 * @row{match, bool, Whether the name matches so far}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FDT_NAME_IS_01}: If a name in the device tree starts with
 *   @p prefix (or, with @p whole, is equal to it) within the limit,
 *   @p name_is() shall return true, reading nothing beyond the limit.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_NAME_IS_01, LLRQ_FDT_NAME_IS_02}
 * - @hlrid{HLRQ_FDT_NAME_IS_02}: If a name in the device tree does not start
 *   with @p prefix within the limit (or, with @p whole, is not equal to it),
 *   @p name_is() shall return false, reading nothing beyond the limit.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_NAME_IS_03, LLRQ_FDT_NAME_IS_04}
 *
 * @llr
 * - @llrid{LLRQ_FDT_NAME_IS_01}: If each character of @p prefix is equal to the
 *   byte of @p{fdt->blob} at @p offset plus its position, each of these bytes
 *   below @p limit, and @p whole is false, @p name_is() shall return true.
 *   @traced_from{HLRQ_FDT_NAME_IS_01}
 * - @llrid{LLRQ_FDT_NAME_IS_02}: If each character of @p prefix is equal to the
 *   byte of @p{fdt->blob} at @p offset plus its position, each of these bytes
 *   below @p limit, @p whole is true, and the byte after them is below @p limit
 *   and is 0, @p name_is() shall return true.
 *   @traced_from{HLRQ_FDT_NAME_IS_01}
 * - @llrid{LLRQ_FDT_NAME_IS_03}: If a character of @p prefix has its position
 *   at @p limit or beyond, or is not equal to the byte of @p{fdt->blob} at its
 *   position, @p name_is() shall return false, without reading the bytes after
 *   that position.
 *   @traced_from{HLRQ_FDT_NAME_IS_02}
 * - @llrid{LLRQ_FDT_NAME_IS_04}: If each character of @p prefix is equal to the
 *   byte of @p{fdt->blob} at @p offset plus its position, @p whole is true, and
 *   the byte after them is at @p limit or is not 0, @p name_is() shall return
 *   false.
 *   @traced_from{HLRQ_FDT_NAME_IS_02}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_FDT_NAME_IS_01},
 *    @llrref{LLRQ_FDT_NAME_IS_02}, @llrref{LLRQ_FDT_NAME_IS_03},
 *    @llrref{LLRQ_FDT_NAME_IS_04}
 * 2. Set @p match to @p true. @llrref{LLRQ_FDT_NAME_IS_01},
 *    @llrref{LLRQ_FDT_NAME_IS_02}, @llrref{LLRQ_FDT_NAME_IS_03},
 *    @llrref{LLRQ_FDT_NAME_IS_04}
 * 3. While @p match is true and @p{prefix[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_FDT_NAME_IS_01}, @llrref{LLRQ_FDT_NAME_IS_02},
 *    @llrref{LLRQ_FDT_NAME_IS_03}, @llrref{LLRQ_FDT_NAME_IS_04}
 *    1. If @p{(offset + i)} is greater than or equal to @p limit or
 *       @p{(char) fdt->blob[offset + i]} is not equal to @p{prefix[i]}:
 *       @llrref{LLRQ_FDT_NAME_IS_03}
 *       1. Set @p match to @p false.
 *    2. Increment @p i.
 * 4. If @p match is true and @p whole is true: @llrref{LLRQ_FDT_NAME_IS_01},
 *    @llrref{LLRQ_FDT_NAME_IS_02}, @llrref{LLRQ_FDT_NAME_IS_04}
 *    1. Set @p match to
 *       @p{((offset + i) < limit) && (fdt->blob[offset + i] == 0U)}.
 *       @llrref{LLRQ_FDT_NAME_IS_02}, @llrref{LLRQ_FDT_NAME_IS_04}
 * 5. Return @p match. @llrref{LLRQ_FDT_NAME_IS_01},
 *    @llrref{LLRQ_FDT_NAME_IS_02}, @llrref{LLRQ_FDT_NAME_IS_03},
 *    @llrref{LLRQ_FDT_NAME_IS_04}
 *
 * @calls
 * None.
 */
static bool name_is(const fdt_t *fdt, uint32_t offset, uint32_t limit,
                    const char *prefix, bool whole)
{
    uint32_t i = 0U;
    bool match = true;

    while (match && (prefix[i] != '\0')) {
        if (((offset + i) >= limit)
            || ((char) fdt->blob[offset + i] != prefix[i])) {
            match = false;
        }
        i++;
    }
    if (match && whole) {
        match = ((offset + i) < limit) && (fdt->blob[offset + i] == 0U);
    }
    return match;
}

/**
 * @funcname prop_is
 *
 * @description
 * Tells whether a property's name, at an offset of the strings block, is a
 * given name.
 *
 * @params
 * @table
 * @row{fdt, const fdt_t *, [in] The device tree.}
 * @row{nameoff, uint32_t, [in] The offset of the name in the strings block.}
 * @row{name, const char *, [in] The name.}
 * @endtable
 *
 * @return true if the names are equal.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_FDT_PROP_IS_01}: If the name of a property, in the strings
 *   block, is the name given, @p prop_is() shall return true.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_PROP_IS_01}
 * - @hlrid{HLRQ_FDT_PROP_IS_02}: If the offset of the name of a property is
 *   outside the strings block, or the name is not the name given, @p prop_is()
 *   shall return false.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_PROP_IS_02}
 *
 * @llr
 * - @llrid{LLRQ_FDT_PROP_IS_01}: If @p nameoff is less than @p strings_size of
 *   @p fdt and @p name_is() returns true for @p strings plus @p nameoff, the
 *   limit @p strings plus @p strings_size, @p name and true, @p prop_is() shall
 *   return true.
 *   @traced_from{HLRQ_FDT_PROP_IS_01}
 * - @llrid{LLRQ_FDT_PROP_IS_02}: If @p nameoff is not less than @p strings_size
 *   of @p fdt, or @p name_is() returns false for @p strings plus @p nameoff,
 *   the limit @p strings plus @p strings_size, @p name and true, @p prop_is()
 *   shall return false.
 *   @traced_from{HLRQ_FDT_PROP_IS_02}
 *
 * @design
 * 1. Return
 *    @p{(nameoff < fdt->strings_size) && name_is(fdt, fdt->strings + nameoff,}
 *    @p{fdt->strings + fdt->strings_size, name, true)}.
 *    @llrref{LLRQ_FDT_PROP_IS_01}, @llrref{LLRQ_FDT_PROP_IS_02}
 *
 * @calls
 * - name_is()
 */
static bool prop_is(const fdt_t *fdt, uint32_t nameoff, const char *name)
{
    return (nameoff < fdt->strings_size)
           && name_is(fdt, fdt->strings + nameoff,
                      fdt->strings + fdt->strings_size, name, true);
}

/**
 * @funcname value_has_string
 *
 * @description
 * Tells whether a string list property value (such as compatible) contains a
 * string.
 *
 * @params
 * @table
 * @row{fdt, const fdt_t *, [in] The device tree.}
 * @row{offset, uint32_t, [in] The offset of the value.}
 * @row{length, uint32_t, [in] The length of the value.}
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return true if one of the strings is s.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{pos, uint32_t, The offset of the string in the value}
 * @row{found, bool, Whether s was found}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FDT_VALUE_HAS_STRING_01}: If a string list value of the device
 *   tree, such as compatible, contains the string @p s, @p value_has_string()
 *   shall return true.
 *   @traced_from{SRQ_HV_BOOT_003}
 *   @traces_to{LLRQ_FDT_VALUE_HAS_STRING_01}
 * - @hlrid{HLRQ_FDT_VALUE_HAS_STRING_02}: If a string list value of the device
 *   tree is empty or does not contain the string @p s, @p value_has_string()
 *   shall return false.
 *   @traced_from{SRQ_HV_BOOT_003}
 *   @traces_to{LLRQ_FDT_VALUE_HAS_STRING_02}
 *
 * @llr
 * - @llrid{LLRQ_FDT_VALUE_HAS_STRING_01}: If @p name_is() returns true for the
 *   start of one of the strings of the @p length bytes at @p offset (each ends
 *   with a 0 byte or at @p length), the limit @p offset plus @p length, @p s
 *   and true, @p value_has_string() shall return true, without comparing the
 *   strings after it.
 *   @traced_from{HLRQ_FDT_VALUE_HAS_STRING_01}
 * - @llrid{LLRQ_FDT_VALUE_HAS_STRING_02}: If @p length is 0, or @p name_is()
 *   returns false for the start of each string of the @p length bytes at
 *   @p offset, @p value_has_string() shall return false.
 *   @traced_from{HLRQ_FDT_VALUE_HAS_STRING_02}
 *
 * @design
 * 1. Set @p pos to @p{0U}. @llrref{LLRQ_FDT_VALUE_HAS_STRING_01},
 *    @llrref{LLRQ_FDT_VALUE_HAS_STRING_02}
 * 2. Set @p found to @p false. @llrref{LLRQ_FDT_VALUE_HAS_STRING_02}
 * 3. While @p found is false and @p pos is less than @p{length}:
 *    @llrref{LLRQ_FDT_VALUE_HAS_STRING_01},
 *    @llrref{LLRQ_FDT_VALUE_HAS_STRING_02}
 *    1. Call @p name_is() with the arguments @p fdt, @p{offset + pos},
 *       @p{offset + length}, @p s and @p true, and store the result in
 *       @p found.
 *    2. While @p pos is less than @p length and @p{fdt->blob[offset + pos]} is
 *       not equal to @p{0U}:
 *       1. Increment @p pos.
 *    3. Increment @p pos.
 * 4. Return @p found. @llrref{LLRQ_FDT_VALUE_HAS_STRING_01},
 *    @llrref{LLRQ_FDT_VALUE_HAS_STRING_02}
 *
 * @calls
 * - name_is()
 */
static bool value_has_string(const fdt_t *fdt, uint32_t offset,
                             uint32_t length, const char *s)
{
    uint32_t pos = 0U;
    bool found = false;

    while (!found && (pos < length)) {
        found = name_is(fdt, offset + pos, offset + length, s, true);
        // On to the next string.
        while ((pos < length) && (fdt->blob[offset + pos] != 0U)) {
            pos++;
        }
        pos++;
    }
    return found;
}

/**
 * @funcname cells_value
 *
 * @description
 * Reads a value of one or two 32-bit cells (an address or size) of the device
 * tree.
 *
 * @params
 * @table
 * @row{fdt, const fdt_t *, [in] The device tree.}
 * @row{offset, uint32_t, [in] The offset of the value.}
 * @row{cells, uint32_t, [in] The number of cells, 1 or 2 (checked by the
 *   caller).}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint64_t, The value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FDT_CELLS_VALUE_01}: @p cells_value() shall read an address or
 *   a size of one or two 32-bit cells of the device tree.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_CELLS_VALUE_01, LLRQ_FDT_CELLS_VALUE_02}
 *
 * @llr
 * - @llrid{LLRQ_FDT_CELLS_VALUE_01}: If @p cells is 2, @p cells_value() shall
 *   return the 64-bit value whose high 32 bits are the result of @p be32() for
 *   @p{fdt->blob} and @p offset, and whose low 32 bits are the result of
 *   @p be32() for @p{fdt->blob} and @p offset plus 4.
 *   @traced_from{HLRQ_FDT_CELLS_VALUE_01}
 * - @llrid{LLRQ_FDT_CELLS_VALUE_02}: If @p cells is not 2, @p cells_value()
 *   shall return the result of @p be32() for @p{fdt->blob} and @p offset.
 *   @traced_from{HLRQ_FDT_CELLS_VALUE_01}
 *
 * @design
 * 1. Call @p be32() with the arguments @p{fdt->blob} and @p offset, and store
 *    the result in @p value. @llrref{LLRQ_FDT_CELLS_VALUE_01},
 *    @llrref{LLRQ_FDT_CELLS_VALUE_02}
 * 2. If @p cells is equal to @p{2U}: @llrref{LLRQ_FDT_CELLS_VALUE_01}
 *    1. Set @p value to @p{(value << 32) | be32(fdt->blob, offset + 4U)}.
 * 3. Return @p value. @llrref{LLRQ_FDT_CELLS_VALUE_01},
 *    @llrref{LLRQ_FDT_CELLS_VALUE_02}
 *
 * @calls
 * - be32()
 */
static uint64_t cells_value(const fdt_t *fdt, uint32_t offset,
                            uint32_t cells)
{
    uint64_t value = be32(fdt->blob, offset);

    if (cells == 2U) {
        value = (value << 32) | be32(fdt->blob, offset + 4U);
    }
    return value;
}

/**
 * @funcname node_kind
 *
 * @description
 * Returns the kind of a node from its name and depth: the root, /memory@...,
 * /cpus, /cpus/cpu@..., the GIC (/intc@...) or /pcie@...; notes whether the
 * second PL011 (/pl011@9040000) exists.
 *
 * @params
 * @table
 * @row{fdt, const fdt_t *, [in] The device tree.}
 * @row{offset, uint32_t, [in] The offset of the node's name.}
 * @row{limit, uint32_t, [in] The end of the structure block.}
 * @row{depth, uint32_t, [in] The node's depth (1 for the root).}
 * @row{parent, node_e, [in] The kind of the parent node.}
 * @row{info, hv_fdt_info_t *, [out] The information collected (uart1).}
 * @endtable
 *
 * @return The node's kind (NODE_OTHER for the nodes not looked at).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{kind, node_e, The node's kind}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FDT_NODE_KIND_01}: If a node of the device tree is the root
 *   (depth 1), @p node_kind() shall return @p{NODE_ROOT}.
 *   @traced_from{SRQ_HV_BOOT_004, SRQ_HV_CON_006}
 *   @traces_to{LLRQ_FDT_NODE_KIND_01}
 * - @hlrid{HLRQ_FDT_NODE_KIND_02}: If a node under the root has a name that
 *   starts with @p{memory@}, @p node_kind() shall return @p{NODE_MEMORY}.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_NODE_KIND_02}
 * - @hlrid{HLRQ_FDT_NODE_KIND_03}: If a node under the root is @p cpus,
 *   @p node_kind() shall return @p{NODE_CPUS}.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_NODE_KIND_03}
 * - @hlrid{HLRQ_FDT_NODE_KIND_04}: If a node under the root has a name that
 *   starts with @p{intc@}, @p node_kind() shall return @p{NODE_GIC}.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_NODE_KIND_04}
 * - @hlrid{HLRQ_FDT_NODE_KIND_05}: If a node under the root has a name that
 *   starts with @p{pcie@}, @p node_kind() shall return @p{NODE_PCIE}.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_NODE_KIND_05}
 * - @hlrid{HLRQ_FDT_NODE_KIND_06}: If a node under @p cpus has a name that
 *   starts with @p{cpu@}, @p node_kind() shall return @p{NODE_CPU}.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_NODE_KIND_07}
 * - @hlrid{HLRQ_FDT_NODE_KIND_07}: If a node is none of these, @p node_kind()
 *   shall return @p{NODE_OTHER}.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_NODE_KIND_06, LLRQ_FDT_NODE_KIND_08}
 * - @hlrid{HLRQ_FDT_NODE_KIND_08}: If a node under the root is
 *   @p{pl011@9040000}, @p node_kind() shall note that the second PL011 exists.
 *   @traced_from{SRQ_HV_CON_006}
 *   @traces_to{LLRQ_FDT_NODE_KIND_06}
 *
 * @llr
 * - @llrid{LLRQ_FDT_NODE_KIND_01}: If @p depth is 1, @p node_kind() shall
 *   return @p{NODE_ROOT}.
 *   @traced_from{HLRQ_FDT_NODE_KIND_01}
 * - @llrid{LLRQ_FDT_NODE_KIND_02}: If @p depth is 2, @p parent is @p{NODE_ROOT}
 *   and @p name_is() returns true for the name and the prefix @p{"memory@"},
 *   @p node_kind() shall return @p{NODE_MEMORY}.
 *   @traced_from{HLRQ_FDT_NODE_KIND_02}
 * - @llrid{LLRQ_FDT_NODE_KIND_03}: If @p depth is 2, @p parent is
 *   @p{NODE_ROOT}, and @p name_is() returns false for the prefix @p{"memory@"}
 *   and true for the whole name @p{"cpus"}, @p node_kind() shall return
 *   @p{NODE_CPUS}.
 *   @traced_from{HLRQ_FDT_NODE_KIND_03}
 * - @llrid{LLRQ_FDT_NODE_KIND_04}: If @p depth is 2, @p parent is
 *   @p{NODE_ROOT}, and @p name_is() returns false for the prefix @p{"memory@"}
 *   and the whole name @p{"cpus"}, and true for the prefix @p{"intc@"},
 *   @p node_kind() shall return @p{NODE_GIC}.
 *   @traced_from{HLRQ_FDT_NODE_KIND_04}
 * - @llrid{LLRQ_FDT_NODE_KIND_05}: If @p depth is 2, @p parent is
 *   @p{NODE_ROOT}, and @p name_is() returns false for the prefix @p{"memory@"},
 *   the whole name @p{"cpus"} and the prefix @p{"intc@"}, and true for the
 *   prefix @p{"pcie@"}, @p node_kind() shall return @p{NODE_PCIE}.
 *   @traced_from{HLRQ_FDT_NODE_KIND_05}
 * - @llrid{LLRQ_FDT_NODE_KIND_06}: If @p depth is 2, @p parent is
 *   @p{NODE_ROOT}, and @p name_is() returns false for the prefixes
 *   @p{"memory@"}, @p{"intc@"} and @p{"pcie@"} and the whole name @p{"cpus"},
 *   and true for the whole name @p{"pl011@9040000"}, @p node_kind() shall set
 *   @p uart1 of @p info to true and return @p{NODE_OTHER}.
 *   @traced_from{HLRQ_FDT_NODE_KIND_07, HLRQ_FDT_NODE_KIND_08}
 * - @llrid{LLRQ_FDT_NODE_KIND_07}: If @p depth is 3, @p parent is @p{NODE_CPUS}
 *   and @p name_is() returns true for the name and the prefix @p{"cpu@"},
 *   @p node_kind() shall return @p{NODE_CPU}.
 *   @traced_from{HLRQ_FDT_NODE_KIND_06}
 * - @llrid{LLRQ_FDT_NODE_KIND_08}: If @p depth is 2 and @p parent is not
 *   @p{NODE_ROOT}, or @p depth is 2, @p parent is @p{NODE_ROOT} and
 *   @p name_is() returns false for @p{"memory@"}, @p{"cpus"}, @p{"intc@"},
 *   @p{"pcie@"} and @p{"pl011@9040000"}, or @p depth is 3 and @p parent is not
 *   @p{NODE_CPUS}, or @p depth is 3, @p parent is @p{NODE_CPUS} and
 *   @p name_is() returns false for @p{"cpu@"}, or @p depth is none of 1, 2 and
 *   3, @p node_kind() shall return @p{NODE_OTHER} and leave @p info as it is.
 *   @traced_from{HLRQ_FDT_NODE_KIND_07}
 *
 * @design
 * 1. Set @p kind to @p{NODE_OTHER}. @llrref{LLRQ_FDT_NODE_KIND_06},
 *    @llrref{LLRQ_FDT_NODE_KIND_08}
 * 2. If @p depth is equal to @p{1U}: @llrref{LLRQ_FDT_NODE_KIND_01}
 *    1. Set @p kind to @p{NODE_ROOT}.
 * 3. Otherwise, if @p depth is equal to @p{2U} and @p parent is equal to
 *    @p{NODE_ROOT}: @llrref{LLRQ_FDT_NODE_KIND_02},
 *    @llrref{LLRQ_FDT_NODE_KIND_03}, @llrref{LLRQ_FDT_NODE_KIND_04},
 *    @llrref{LLRQ_FDT_NODE_KIND_05}, @llrref{LLRQ_FDT_NODE_KIND_06},
 *    @llrref{LLRQ_FDT_NODE_KIND_08}
 *    1. If @p{name_is(fdt, offset, limit, "memory@", false)} is true:
 *       @llrref{LLRQ_FDT_NODE_KIND_02}
 *       1. Set @p kind to @p{NODE_MEMORY}.
 *    2. Otherwise, if @p{name_is(fdt, offset, limit, "cpus", true)} is true:
 *       @llrref{LLRQ_FDT_NODE_KIND_03}
 *       1. Set @p kind to @p{NODE_CPUS}.
 *    3. Otherwise, if @p{name_is(fdt, offset, limit, "intc@", false)} is true:
 *       @llrref{LLRQ_FDT_NODE_KIND_04}
 *       1. Set @p kind to @p{NODE_GIC}.
 *    4. Otherwise, if @p{name_is(fdt, offset, limit, "pcie@", false)} is true:
 *       @llrref{LLRQ_FDT_NODE_KIND_05}
 *       1. Set @p kind to @p{NODE_PCIE}.
 *    5. Otherwise, if @p{name_is(fdt, offset, limit, "pl011@9040000", true)} is
 *       true: @llrref{LLRQ_FDT_NODE_KIND_06}, @llrref{LLRQ_FDT_NODE_KIND_08}
 *       1. Set @p{info->uart1} to @p true.
 * 4. Otherwise, if @p depth is equal to @p{3U} and @p parent is equal to
 *    @p{NODE_CPUS} and @p{name_is(fdt, offset, limit, "cpu@", false)} is true:
 *    @llrref{LLRQ_FDT_NODE_KIND_07}, @llrref{LLRQ_FDT_NODE_KIND_08}
 *    1. Set @p kind to @p{NODE_CPU}.
 * 5. Return @p kind. @llrref{LLRQ_FDT_NODE_KIND_01},
 *    @llrref{LLRQ_FDT_NODE_KIND_02}, @llrref{LLRQ_FDT_NODE_KIND_03},
 *    @llrref{LLRQ_FDT_NODE_KIND_04}, @llrref{LLRQ_FDT_NODE_KIND_05},
 *    @llrref{LLRQ_FDT_NODE_KIND_06}, @llrref{LLRQ_FDT_NODE_KIND_07},
 *    @llrref{LLRQ_FDT_NODE_KIND_08}
 *
 * @calls
 * - name_is()
 */
static node_e node_kind(const fdt_t *fdt, uint32_t offset, uint32_t limit,
                        uint32_t depth, node_e parent, hv_fdt_info_t *info)
{
    node_e kind = NODE_OTHER;

    if (depth == 1U) {
        kind = NODE_ROOT;
    } else if ((depth == 2U) && (parent == NODE_ROOT)) {
        if (name_is(fdt, offset, limit, "memory@", false)) {
            kind = NODE_MEMORY;
        } else if (name_is(fdt, offset, limit, "cpus", true)) {
            kind = NODE_CPUS;
        } else if (name_is(fdt, offset, limit, "intc@", false)) {
            kind = NODE_GIC;
        } else if (name_is(fdt, offset, limit, "pcie@", false)) {
            kind = NODE_PCIE;
        } else if (name_is(fdt, offset, limit, "pl011@9040000", true)) {
            info->uart1 = true;
        } else {
            // Not needed.
        }
    } else if ((depth == 3U) && (parent == NODE_CPUS)
               && name_is(fdt, offset, limit, "cpu@", false)) {
        kind = NODE_CPU;
    } else {
        // Not needed.
    }
    return kind;
}

/**
 * @funcname use_property
 *
 * @description
 * Uses a property of a node: the root's cell sizes, the CPUs' MPIDRs, the RAM,
 * the PCI configuration space and the GIC's version and register ranges.
 *
 * @params
 * @table
 * @row{fdt, const fdt_t *, [in] The device tree.}
 * @row{node, node_e, [in] The kind of the node.}
 * @row{nameoff, uint32_t, [in] The offset of the property's name in the strings
 *   block.}
 * @row{value, uint32_t, [in] The offset of the property's value.}
 * @row{length, uint32_t, [in] The length of the value.}
 * @row{cells, cells_t *, [in,out] The cell sizes, updated.}
 * @row{info, hv_fdt_info_t *, [in,out] The information collected.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cells_ok, bool, Whether the root's cell sizes are 1 or 2}
 * @row{entry, uint32_t, The bytes of one (address, size) entry of a reg
 *   property, or 0}
 * @row{bases, uint64_t *[4], Where the GIC's register ranges go}
 * @row{i, uint32_t, The index of a GIC register range}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FDT_USE_PROPERTY_01}: @p use_property() shall take from the
 *   properties of the device tree the cell sizes, the affinities of the CPUs,
 *   the RAM, the PCI configuration space, and the version and register ranges
 *   of the GIC.
 *   @traced_from{SRQ_HV_BOOT_004, SRQ_HV_CPU_002, SRQ_HV_BOOT_003}
 *   @traces_to{LLRQ_FDT_USE_PROPERTY_01, LLRQ_FDT_USE_PROPERTY_02,
 *     LLRQ_FDT_USE_PROPERTY_03, LLRQ_FDT_USE_PROPERTY_04,
 *     LLRQ_FDT_USE_PROPERTY_05, LLRQ_FDT_USE_PROPERTY_06,
 *     LLRQ_FDT_USE_PROPERTY_07, LLRQ_FDT_USE_PROPERTY_08,
 *     LLRQ_FDT_USE_PROPERTY_09, LLRQ_FDT_USE_PROPERTY_10,
 *     LLRQ_FDT_USE_PROPERTY_11, LLRQ_FDT_USE_PROPERTY_12,
 *     LLRQ_FDT_USE_PROPERTY_13, LLRQ_FDT_USE_PROPERTY_14,
 *     LLRQ_FDT_USE_PROPERTY_15, LLRQ_FDT_USE_PROPERTY_16}
 *
 * @llr
 * - @llrid{LLRQ_FDT_USE_PROPERTY_01}: If @p node is @p{NODE_ROOT}, @p length is
 *   @p{FDT_CELL_SIZE} and @p prop_is() returns true for @p nameoff and
 *   @p{"#address-cells"}, @p use_property() shall set @p address_cells of
 *   @p cells to the result of @p be32() for the value.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_02}: If @p node is @p{NODE_ROOT}, @p length is
 *   @p{FDT_CELL_SIZE}, and @p prop_is() returns false for @p{"#address-cells"}
 *   and true for @p{"#size-cells"}, @p use_property() shall set @p size_cells
 *   of @p cells to the result of @p be32() for the value.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_03}: If @p node is @p{NODE_CPUS}, @p length is
 *   @p{FDT_CELL_SIZE} and @p prop_is() returns true for @p nameoff and
 *   @p{"#address-cells"}, @p use_property() shall set @p cpu_cells of @p cells
 *   to the result of @p be32() for the value.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_04}: If @p node is @p{NODE_CPU}, @p prop_is()
 *   returns true for @p{"reg"}, @p cpu_cells is 1 or 2, @p length is
 *   @p{FDT_CELL_SIZE} times @p cpu_cells and @p nb_cpus of @p info is less than
 *   @p{HV_MAX_CPUS}, @p use_property() shall set @p{mpidr[nb_cpus]} of @p info
 *   to the low 24 bits of the result of @p be32() for the last
 *   @p{FDT_CELL_SIZE} bytes of the value, and increment @p nb_cpus.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_05}: If @p node is @p{NODE_CPU}, @p prop_is()
 *   returns true for @p{"reg"}, @p cpu_cells is 1 or 2, @p length is
 *   @p{FDT_CELL_SIZE} times @p cpu_cells and @p nb_cpus of @p info is
 *   @p{HV_MAX_CPUS} or more, @p use_property() shall increment @p nb_cpus and
 *   leave @p mpidr as it is.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_06}: If @p node is @p{NODE_MEMORY},
 *   @p prop_is() returns true for @p{"reg"}, @p address_cells and @p size_cells
 *   are each 1 or 2, @p length is not less than @p{FDT_CELL_SIZE} times their
 *   sum and @p ram_size of @p info is 0, @p use_property() shall set
 *   @p ram_base to the result of @p cells_value() for the value and
 *   @p address_cells, and @p ram_size to the result of @p cells_value() for the
 *   value plus @p{FDT_CELL_SIZE} times @p address_cells and @p size_cells.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_07}: If @p node is @p{NODE_PCIE}, @p prop_is()
 *   returns true for @p{"reg"}, @p address_cells and @p size_cells are each 1
 *   or 2 and @p length is not less than @p{FDT_CELL_SIZE} times their sum,
 *   @p use_property() shall set @p ecam_base to the result of @p cells_value()
 *   for the value and @p address_cells, and @p ecam_size to the result of
 *   @p cells_value() for the value plus @p{FDT_CELL_SIZE} times
 *   @p address_cells and @p size_cells.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_08}: If @p node is @p{NODE_GIC} and
 *   @p prop_is() returns true for @p{"compatible"}, @p use_property() shall set
 *   @p gic_v2 of @p info to the result of @p value_has_string() for the value,
 *   @p length and @p{"arm,cortex-a15-gic"}.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_09}: If @p node is @p{NODE_GIC}, @p prop_is()
 *   returns false for @p{"compatible"} and true for @p{"reg"}, and
 *   @p address_cells and @p size_cells are each 1 or 2, @p use_property() shall
 *   set @p gic_regs of @p info to @p length divided by @p{FDT_CELL_SIZE} times
 *   their sum, and @p gicd, @p gicc, @p gich and @p gicv, in this order, as
 *   many as @p gic_regs and at most 4, to the results of @p cells_value() for
 *   the addresses of the entries of the value.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_10}: If @p node is @p{NODE_GIC}, @p prop_is()
 *   returns false for @p{"compatible"} and true for @p{"reg"}, @p address_cells
 *   and @p size_cells are each 1 or 2 and @p length divided by
 *   @p{FDT_CELL_SIZE} times their sum is 4 or more, @p use_property() shall set
 *   @p gicv_size of @p info to the result of @p cells_value() for the size of
 *   the fourth entry of the value.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_11}: If @p node is @p{NODE_GIC}, @p prop_is()
 *   returns false for @p{"compatible"} and true for @p{"reg"}, @p address_cells
 *   and @p size_cells are each 1 or 2 and @p length divided by
 *   @p{FDT_CELL_SIZE} times their sum is less than 4, @p use_property() shall
 *   leave @p gicv_size of @p info as it is.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_12}: If @p node is @p{NODE_ROOT} and @p length
 *   is not @p{FDT_CELL_SIZE} or @p prop_is() returns false for
 *   @p{"#address-cells"} and @p{"#size-cells"}, or @p node is @p{NODE_CPUS} and
 *   @p length is not @p{FDT_CELL_SIZE} or @p prop_is() returns false for
 *   @p{"#address-cells"}, @p use_property() shall leave @p cells and @p info as
 *   they are.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_13}: If @p node is @p{NODE_CPU}, and
 *   @p prop_is() returns false for @p{"reg"}, or @p cpu_cells is neither 1 nor
 *   2, or @p length is not @p{FDT_CELL_SIZE} times @p cpu_cells,
 *   @p use_property() shall leave @p cells and @p info as they are.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_14}: If @p node is @p{NODE_MEMORY} or
 *   @p{NODE_PCIE}, and @p prop_is() returns false for @p{"reg"}, or
 *   @p address_cells or @p size_cells is neither 1 nor 2, or @p length is less
 *   than @p{FDT_CELL_SIZE} times their sum, or @p node is @p{NODE_MEMORY} and
 *   @p ram_size of @p info is not 0, @p use_property() shall leave @p cells and
 *   @p info as they are.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_15}: If @p node is @p{NODE_GIC}, and
 *   @p prop_is() returns false for @p{"compatible"} and @p{"reg"}, or returns
 *   true for @p{"reg"} while @p address_cells or @p size_cells is neither 1 nor
 *   2, @p use_property() shall leave @p cells and @p info as they are.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 * - @llrid{LLRQ_FDT_USE_PROPERTY_16}: If @p node is none of @p{NODE_ROOT},
 *   @p{NODE_CPUS}, @p{NODE_CPU}, @p{NODE_MEMORY}, @p{NODE_PCIE} and
 *   @p{NODE_GIC}, @p use_property() shall leave @p cells and @p info as they
 *   are.
 *   @traced_from{HLRQ_FDT_USE_PROPERTY_01}
 *
 * @design
 * 1. Set @p cells_ok to
 *    @p{(cells->address_cells >= 1U) && (cells->address_cells <= 2U) &&}
 *    @p{(cells->size_cells >= 1U) && (cells->size_cells <= 2U)}.
 *    @llrref{LLRQ_FDT_USE_PROPERTY_06}, @llrref{LLRQ_FDT_USE_PROPERTY_07},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_09}, @llrref{LLRQ_FDT_USE_PROPERTY_10},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_11}, @llrref{LLRQ_FDT_USE_PROPERTY_14},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_15}
 * 2. If @p cells_ok is true: @llrref{LLRQ_FDT_USE_PROPERTY_06},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_07}, @llrref{LLRQ_FDT_USE_PROPERTY_09},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_10}, @llrref{LLRQ_FDT_USE_PROPERTY_11},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_14}
 *    1. Set @p entry to @p{(cells->address_cells + cells->size_cells) *
 *       FDT_CELL_SIZE}.
 * 3. Otherwise: @llrref{LLRQ_FDT_USE_PROPERTY_14},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_15}
 *    1. Set @p entry to @p{0U}.
 * 4. If @p node is equal to @p{NODE_ROOT} and @p length is equal to
 *    @p{FDT_CELL_SIZE}: @llrref{LLRQ_FDT_USE_PROPERTY_01},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_02}, @llrref{LLRQ_FDT_USE_PROPERTY_12}
 *    1. If @p{prop_is(fdt, nameoff, "#address-cells")} is true:
 *       @llrref{LLRQ_FDT_USE_PROPERTY_01}
 *       1. Call @p be32() with the arguments @p{fdt->blob} and @p value, and
 *          store the result in @p{cells->address_cells}.
 *    2. Otherwise, if @p{prop_is(fdt, nameoff, "#size-cells")} is true:
 *       @llrref{LLRQ_FDT_USE_PROPERTY_02}, @llrref{LLRQ_FDT_USE_PROPERTY_12}
 *       1. Call @p be32() with the arguments @p{fdt->blob} and @p value, and
 *          store the result in @p{cells->size_cells}.
 * 5. Otherwise, if @p node is equal to @p{NODE_CPUS} and @p length is equal to
 *    @p{FDT_CELL_SIZE} and @p{prop_is(fdt, nameoff, "#address-cells")} is true:
 *    @llrref{LLRQ_FDT_USE_PROPERTY_03}, @llrref{LLRQ_FDT_USE_PROPERTY_12}
 *    1. Call @p be32() with the arguments @p{fdt->blob} and @p value, and store
 *       the result in @p{cells->cpu_cells}.
 * 6. Otherwise, if @p node is equal to @p{NODE_CPU} and @p{prop_is(fdt,
 *    nameoff, "reg")} is true and @p{cells->cpu_cells} is greater than or equal
 *    to @p{1U} and @p{cells->cpu_cells} is less than or equal to @p{2U} and
 *    @p length is equal to @p{(cells->cpu_cells * FDT_CELL_SIZE)}:
 *    @llrref{LLRQ_FDT_USE_PROPERTY_04}, @llrref{LLRQ_FDT_USE_PROPERTY_05},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_13}
 *    1. If @p{info->nb_cpus} is less than @p{HV_MAX_CPUS}:
 *       @llrref{LLRQ_FDT_USE_PROPERTY_04}, @llrref{LLRQ_FDT_USE_PROPERTY_05}
 *       1. Set @p{info->mpidr[info->nb_cpus]} to @p{be32(fdt->blob, (value +
 *          length) - FDT_CELL_SIZE) & 0xFFFFFFU}.
 *    2. Increment @p{info->nb_cpus}. @llrref{LLRQ_FDT_USE_PROPERTY_04},
 *       @llrref{LLRQ_FDT_USE_PROPERTY_05}
 * 7. Otherwise, if @p node is equal to @p{NODE_MEMORY} and
 *    @p{prop_is(fdt, nameoff, "reg")} is true and @p entry is not equal to
 *    @p{0U} and @p length is greater than or equal to @p entry and
 *    @p{info->ram_size} is equal to @p{0U}: @llrref{LLRQ_FDT_USE_PROPERTY_06},
 *    @llrref{LLRQ_FDT_USE_PROPERTY_14}
 *    1. Call @p cells_value() with the arguments @p fdt, @p value and
 *       @p{cells->address_cells}, and store the result in @p{info->ram_base}.
 *    2. Call @p cells_value() with the arguments @p fdt, @p{value +
 *       (cells->address_cells * FDT_CELL_SIZE)} and @p{cells->size_cells}, and
 *       store the result in @p{info->ram_size}.
 * 8. Otherwise, if @p node is equal to @p{NODE_PCIE} and
 *    @p{prop_is(fdt, nameoff, "reg")} is true and @p entry is not equal to
 *    @p{0U} and @p length is greater than or equal to @p{entry}:
 *    @llrref{LLRQ_FDT_USE_PROPERTY_07}, @llrref{LLRQ_FDT_USE_PROPERTY_14}
 *    1. Call @p cells_value() with the arguments @p fdt, @p value and
 *       @p{cells->address_cells}, and store the result in @p{info->ecam_base}.
 *    2. Call @p cells_value() with the arguments @p fdt, @p{value +
 *       (cells->address_cells * FDT_CELL_SIZE)} and @p{cells->size_cells}, and
 *       store the result in @p{info->ecam_size}.
 * 9. Otherwise, if @p node is equal to @p{NODE_GIC} and
 *    @p{prop_is(fdt, nameoff, "compatible")} is true:
 *    @llrref{LLRQ_FDT_USE_PROPERTY_08}, @llrref{LLRQ_FDT_USE_PROPERTY_15}
 *    1. Call @p value_has_string() with the arguments @p fdt, @p value,
 *       @p length and @p{"arm,cortex-a15-gic"}, and store the result in
 *       @p{info->gic_v2}.
 * 10. Otherwise, if @p node is equal to @p{NODE_GIC} and @p{prop_is(fdt,
 *     nameoff, "reg")} is true and @p entry is not equal to @p{0U}:
 *     @llrref{LLRQ_FDT_USE_PROPERTY_09}, @llrref{LLRQ_FDT_USE_PROPERTY_10},
 *     @llrref{LLRQ_FDT_USE_PROPERTY_11}, @llrref{LLRQ_FDT_USE_PROPERTY_15},
 *     @llrref{LLRQ_FDT_USE_PROPERTY_16}
 *     1. Set @p bases to @p{{ &info->gicd, &info->gicc, &info->gich,
 *        &info->gicv }}. @llrref{LLRQ_FDT_USE_PROPERTY_09}
 *     2. Set @p{info->gic_regs} to @p{length / entry}.
 *        @llrref{LLRQ_FDT_USE_PROPERTY_09}
 *     3. Set @p i to @p{0U}; then while @p i is less than @p{info->gic_regs}
 *        and @p i is less than @p{4U}, repeat (after each pass: increment
 *        @p i): @llrref{LLRQ_FDT_USE_PROPERTY_09}
 *        1. Call @p cells_value() with the arguments @p fdt, @p{value + (i *
 *           entry)} and @p{cells->address_cells}, and store the result in
 *           @p{*bases[i]}.
 *     4. If @p{info->gic_regs} is greater than or equal to @p{4U}:
 *        @llrref{LLRQ_FDT_USE_PROPERTY_10}, @llrref{LLRQ_FDT_USE_PROPERTY_11}
 *        1. Call @p cells_value() with the arguments @p fdt, @p{value + (3U *
 *           entry) + (cells->address_cells * FDT_CELL_SIZE)} and
 *           @p{cells->size_cells}, and store the result in @p{info->gicv_size}.
 *
 * @calls
 * - prop_is()
 * - be32()
 * - cells_value()
 * - value_has_string()
 */
static void use_property(const fdt_t *fdt, node_e node, uint32_t nameoff,
                         uint32_t value, uint32_t length, cells_t *cells,
                         hv_fdt_info_t *info)
{
    bool cells_ok = (cells->address_cells >= 1U)
                    && (cells->address_cells <= 2U)
                    && (cells->size_cells >= 1U) && (cells->size_cells <= 2U);
    // Bytes of one (address, size) entry of a reg property; 0: not known.
    uint32_t entry;

    if (cells_ok) {
        entry = (cells->address_cells + cells->size_cells) * FDT_CELL_SIZE;
    } else {
        entry = 0U;
    }

    if ((node == NODE_ROOT) && (length == FDT_CELL_SIZE)) {
        if (prop_is(fdt, nameoff, "#address-cells")) {
            cells->address_cells = be32(fdt->blob, value);
        } else if (prop_is(fdt, nameoff, "#size-cells")) {
            cells->size_cells = be32(fdt->blob, value);
        } else {
            // Not needed.
        }
    } else if ((node == NODE_CPUS) && (length == FDT_CELL_SIZE)
               && prop_is(fdt, nameoff, "#address-cells")) {
        cells->cpu_cells = be32(fdt->blob, value);
    } else if ((node == NODE_CPU) && prop_is(fdt, nameoff, "reg")
               && (cells->cpu_cells >= 1U) && (cells->cpu_cells <= 2U)
               && (length == (cells->cpu_cells * FDT_CELL_SIZE))) {
        // Affinity levels 0-2 of the MPIDR (the last cell).
        if (info->nb_cpus < HV_MAX_CPUS) {
            info->mpidr[info->nb_cpus] =
                be32(fdt->blob, (value + length) - FDT_CELL_SIZE) & 0xFFFFFFU;
        }
        info->nb_cpus++;
    } else if ((node == NODE_MEMORY) && prop_is(fdt, nameoff, "reg")
               && (entry != 0U) && (length >= entry)
               && (info->ram_size == 0U)) {
        info->ram_base = cells_value(fdt, value, cells->address_cells);
        info->ram_size = cells_value(fdt, value
                                     + (cells->address_cells * FDT_CELL_SIZE),
                                     cells->size_cells);
    } else if ((node == NODE_PCIE) && prop_is(fdt, nameoff, "reg")
               && (entry != 0U) && (length >= entry)) {
        info->ecam_base = cells_value(fdt, value, cells->address_cells);
        info->ecam_size = cells_value(fdt, value
                                      + (cells->address_cells * FDT_CELL_SIZE),
                                      cells->size_cells);
    } else if ((node == NODE_GIC) && prop_is(fdt, nameoff, "compatible")) {
        info->gic_v2 = value_has_string(fdt, value, length,
                                        "arm,cortex-a15-gic");
    } else if ((node == NODE_GIC) && prop_is(fdt, nameoff, "reg")
               && (entry != 0U)) {
        // Distributor, CPU interface, and with the virtualization
        // extensions the virtual interface control and virtual CPU
        // interface.
        uint64_t *bases[4] = { &info->gicd, &info->gicc, &info->gich,
                               &info->gicv };

        info->gic_regs = length / entry;
        for (uint32_t i = 0U; (i < info->gic_regs) && (i < 4U); i++) {
            *bases[i] = cells_value(fdt, value + (i * entry),
                                    cells->address_cells);
        }
        if (info->gic_regs >= 4U) {
            info->gicv_size = cells_value(fdt, value + (3U * entry)
                + (cells->address_cells * FDT_CELL_SIZE), cells->size_cells);
        }
    } else {
        // Not needed.
    }
}

/**
 * @funcname fdt_read
 *
 * @description
 * Reads the host's device tree in one pass over its structure block, collecting
 * the RAM, CPUs, GIC, PCI configuration space and second UART.
 *
 * @params
 * @table
 * @row{address, uint64_t, [in] The physical address of the device tree.}
 * @row{info, hv_fdt_info_t *, [out] Where the information is stored.}
 * @endtable
 *
 * @return false if there is no valid device tree there.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fdt, fdt_t, The blob and its strings block}
 * @row{cells, cells_t, The cell sizes (defaults 2, 1, 1)}
 * @row{stack, node_e[DEPTH_MAX], The kinds of the nodes being read}
 * @row{depth, uint32_t, The depth of the node}
 * @row{pos, uint32_t, The offset of the next token}
 * @row{end, uint32_t, The end of the structure block}
 * @row{ok, bool, Whether the tree is valid so far}
 * @row{done, bool, Whether FDT_END was read}
 * @row{token, uint32_t, The token}
 * @row{name, uint32_t, The offset of a node's name}
 * @row{parent, node_e, The kind of the parent node}
 * @row{length, uint32_t, The length of a property's value}
 * @row{nameoff, uint32_t, The offset of a property's name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_FDT_FDT_READ_01}: If the device tree of the host is valid,
 *   @p fdt_read() shall collect in one pass the RAM, the CPUs, the GIC, the PCI
 *   configuration space and the second UART, reading nothing outside the tree,
 *   and return true.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_FDT_READ_01, LLRQ_FDT_FDT_READ_04,
 *     LLRQ_FDT_FDT_READ_06, LLRQ_FDT_FDT_READ_08, LLRQ_FDT_FDT_READ_10,
 *     LLRQ_FDT_FDT_READ_12, LLRQ_FDT_FDT_READ_13}
 * - @hlrid{HLRQ_FDT_FDT_READ_02}: If there is no valid device tree at the
 *   address (a wrong magic number, or a header, a block or a token out of its
 *   bounds), @p fdt_read() shall return false.
 *   @traced_from{SRQ_HV_BOOT_004}
 *   @traces_to{LLRQ_FDT_FDT_READ_02, LLRQ_FDT_FDT_READ_03,
 *     LLRQ_FDT_FDT_READ_05, LLRQ_FDT_FDT_READ_07, LLRQ_FDT_FDT_READ_09,
 *     LLRQ_FDT_FDT_READ_11, LLRQ_FDT_FDT_READ_14}
 *
 * @llr
 * - @llrid{LLRQ_FDT_FDT_READ_01}: @p fdt_read() shall set every byte of @p info
 *   to 0 with @p memset() before it reads the tree.
 *   @traced_from{HLRQ_FDT_FDT_READ_01}
 * - @llrid{LLRQ_FDT_FDT_READ_02}: If the 32-bit big-endian word at @p address
 *   (@p be32()) is not @p{FDT_MAGIC}, @p fdt_read() shall return false.
 *   @traced_from{HLRQ_FDT_FDT_READ_02}
 * - @llrid{LLRQ_FDT_FDT_READ_03}: If the total size (the word at
 *   @p{FDT_OFF_TOTALSIZE}) is more than @p{FDT_SIZE_MAX} or less than
 *   @p{FDT_HEADER_SIZE}, or the version (at @p{FDT_OFF_VERSION}) is less than
 *   @p{FDT_VERSION_MIN}, or the offset of the structure block (at
 *   @p{FDT_OFF_STRUCT}) or its end (the offset plus the word at
 *   @p{FDT_OFF_SIZE_STRUCT}) is more than the total size, or the end is less
 *   than the offset, or the offset of the strings block (at
 *   @p{FDT_OFF_STRINGS}) is more than the total size, or its size (at
 *   @p{FDT_OFF_SIZE_STRINGS}) is more than the total size minus its offset,
 *   @p fdt_read() shall return false.
 *   @traced_from{HLRQ_FDT_FDT_READ_02}
 * - @llrid{LLRQ_FDT_FDT_READ_04}: @p fdt_read() shall read the tokens of the
 *   structure block in order, each a 32-bit big-endian word, until the token
 *   @p{FDT_END} or a failure, starting at depth 0 with 2 address cells, 1 size
 *   cell and 1 CPU cell in @p cells.
 *   @traced_from{HLRQ_FDT_FDT_READ_01}
 * - @llrid{LLRQ_FDT_FDT_READ_05}: If fewer than 4 bytes are left in the
 *   structure block for a token, @p fdt_read() shall return false.
 *   @traced_from{HLRQ_FDT_FDT_READ_02}
 * - @llrid{LLRQ_FDT_FDT_READ_06}: If the token is @p{FDT_BEGIN_NODE}, the name
 *   after it has a 0 byte before the end of the block and the depth is less
 *   than @p{DEPTH_MAX}, @p fdt_read() shall increment the depth, store as the
 *   kind of the node the result of @p node_kind() for the name, the end of the
 *   block, the depth, the kind of the node around it (@p{NODE_OTHER} at
 *   depth 0) and @p info, and go on after the name and its 0 byte, rounded up
 *   to a multiple of 4 with @p align4().
 *   @traced_from{HLRQ_FDT_FDT_READ_01}
 * - @llrid{LLRQ_FDT_FDT_READ_07}: If the token is @p{FDT_BEGIN_NODE} and the
 *   name after it has no 0 byte before the end of the block, or the depth is
 *   @p{DEPTH_MAX}, @p fdt_read() shall return false.
 *   @traced_from{HLRQ_FDT_FDT_READ_02}
 * - @llrid{LLRQ_FDT_FDT_READ_08}: If the token is @p{FDT_END_NODE} and the
 *   depth is not 0, @p fdt_read() shall decrement the depth.
 *   @traced_from{HLRQ_FDT_FDT_READ_01}
 * - @llrid{LLRQ_FDT_FDT_READ_09}: If the token is @p{FDT_END_NODE} and the
 *   depth is 0, @p fdt_read() shall return false.
 *   @traced_from{HLRQ_FDT_FDT_READ_02}
 * - @llrid{LLRQ_FDT_FDT_READ_10}: If the token is @p{FDT_PROP}, at least 8
 *   bytes follow it in the block, the length (the first word after it) is not
 *   more than the bytes left after the two words, and the depth is not 0,
 *   @p fdt_read() shall call @p use_property() once with the kind of the node
 *   around it, the offset of the name (the second word), the offset of the
 *   value, the length, @p cells and @p info, and go on after the value, rounded
 *   up to a multiple of 4 with @p align4().
 *   @traced_from{HLRQ_FDT_FDT_READ_01}
 * - @llrid{LLRQ_FDT_FDT_READ_11}: If the token is @p{FDT_PROP} and fewer than 8
 *   bytes follow it in the block, or the length is more than the bytes left
 *   after the two words, or the depth is 0, @p fdt_read() shall return false.
 *   @traced_from{HLRQ_FDT_FDT_READ_02}
 * - @llrid{LLRQ_FDT_FDT_READ_12}: If the token is @p{FDT_NOP}, @p fdt_read()
 *   shall go on with the next token.
 *   @traced_from{HLRQ_FDT_FDT_READ_01}
 * - @llrid{LLRQ_FDT_FDT_READ_13}: If the token is @p{FDT_END}, @p fdt_read()
 *   shall return true.
 *   @traced_from{HLRQ_FDT_FDT_READ_01}
 * - @llrid{LLRQ_FDT_FDT_READ_14}: If the token is none of @p{FDT_BEGIN_NODE},
 *   @p{FDT_END_NODE}, @p{FDT_PROP}, @p{FDT_NOP} and @p{FDT_END}, @p fdt_read()
 *   shall return false.
 *   @traced_from{HLRQ_FDT_FDT_READ_02}
 *
 * @design
 * 1. Set @p cells to @p{{ 2U, 1U, 1U }}. @llrref{LLRQ_FDT_FDT_READ_04}
 * 2. Set @p depth to @p{0U}. @llrref{LLRQ_FDT_FDT_READ_04}
 * 3. Set @p ok to @p true. @llrref{LLRQ_FDT_FDT_READ_04}
 * 4. Set @p done to @p false. @llrref{LLRQ_FDT_FDT_READ_04}
 * 5. Call @p memset() with the arguments @p info, @p 0 and @p{sizeof(*info)}.
 *    @llrref{LLRQ_FDT_FDT_READ_01}
 * 6. Set @p fdt.blob to @p{(const uint8_t *) (uintptr_t) address}.
 *    @llrref{LLRQ_FDT_FDT_READ_02}, @llrref{LLRQ_FDT_FDT_READ_03},
 *    @llrref{LLRQ_FDT_FDT_READ_04}
 * 7. If @p{be32(fdt.blob, 0U)} is not equal to @p{FDT_MAGIC}:
 *    @llrref{LLRQ_FDT_FDT_READ_02}
 *    1. Return @p false.
 * 8. Call @p be32() with the arguments @p fdt.blob and @p{FDT_OFF_TOTALSIZE},
 *    and store the result in @p fdt.size. @llrref{LLRQ_FDT_FDT_READ_03}
 * 9. Call @p be32() with the arguments @p fdt.blob and @p{FDT_OFF_STRUCT}, and
 *    store the result in @p pos. @llrref{LLRQ_FDT_FDT_READ_03}
 * 10. Set @p end to @p{pos + be32(fdt.blob, FDT_OFF_SIZE_STRUCT)}.
 *     @llrref{LLRQ_FDT_FDT_READ_03}
 * 11. Call @p be32() with the arguments @p fdt.blob and @p{FDT_OFF_STRINGS},
 *     and store the result in @p fdt.strings. @llrref{LLRQ_FDT_FDT_READ_03}
 * 12. Call @p be32() with the arguments @p fdt.blob and
 *     @p{FDT_OFF_SIZE_STRINGS}, and store the result in @p fdt.strings_size.
 *     @llrref{LLRQ_FDT_FDT_READ_03}
 * 13. If @p fdt.size is greater than @p{FDT_SIZE_MAX} or @p fdt.size is less
 *     than @p{FDT_HEADER_SIZE} or @p{be32(fdt.blob, FDT_OFF_VERSION)} is less
 *     than @p{FDT_VERSION_MIN} or @p pos is greater than @p fdt.size or @p end
 *     is greater than @p fdt.size or @p end is less than @p pos or
 *     @p fdt.strings is greater than @p fdt.size or @p fdt.strings_size is
 *     greater than @p{(fdt.size - fdt.strings)}: @llrref{LLRQ_FDT_FDT_READ_03}
 *     1. Return @p false.
 * 14. While @p ok is true and @p done is false: @llrref{LLRQ_FDT_FDT_READ_04}
 *     1. Set @p token to @p{FDT_END + 1U}. @llrref{LLRQ_FDT_FDT_READ_05}
 *     2. If @p{(pos + 4U)} is less than or equal to @p{end}:
 *        @llrref{LLRQ_FDT_FDT_READ_04}, @llrref{LLRQ_FDT_FDT_READ_05}
 *        1. Call @p be32() with the arguments @p fdt.blob and @p pos, and store
 *           the result in @p token.
 *        2. Add @p{4U} to @p pos.
 *     3. If @p token is equal to @p{FDT_BEGIN_NODE}:
 *        @llrref{LLRQ_FDT_FDT_READ_06}, @llrref{LLRQ_FDT_FDT_READ_07}
 *        1. Set @p name to @p pos.
 *        2. If @p depth is greater than @p{0U}:
 *           1. Set @p parent to @p{stack[depth - 1U]}.
 *        3. Otherwise:
 *           1. Set @p parent to @p{NODE_OTHER}.
 *        4. While @p pos is less than @p end and @p{fdt.blob[pos]} is not equal
 *           to @p{0U}:
 *           1. Increment @p pos.
 *        5. If @p pos is greater than or equal to @p end or @p depth is greater
 *           than or equal to @p{DEPTH_MAX}: @llrref{LLRQ_FDT_FDT_READ_07}
 *           1. Set @p ok to @p false.
 *        6. Otherwise: @llrref{LLRQ_FDT_FDT_READ_06}
 *           1. Increment @p depth.
 *           2. Call @p node_kind() with the arguments the address of @p fdt,
 *              @p name, @p end, @p depth, @p parent and @p info, and store the
 *              result in @p{stack[depth - 1U]}.
 *           3. Set @p pos to @p{name + align4((pos - name) + 1U)}.
 *     4. Otherwise, if @p token is equal to @p{FDT_END_NODE}:
 *        @llrref{LLRQ_FDT_FDT_READ_08}, @llrref{LLRQ_FDT_FDT_READ_09}
 *        1. If @p depth is equal to @p{0U}: @llrref{LLRQ_FDT_FDT_READ_09}
 *           1. Set @p ok to @p false.
 *        2. Otherwise: @llrref{LLRQ_FDT_FDT_READ_08}
 *           1. Decrement @p depth.
 *     5. Otherwise, if @p token is equal to @p{FDT_PROP}:
 *        @llrref{LLRQ_FDT_FDT_READ_10}, @llrref{LLRQ_FDT_FDT_READ_11}
 *        1. If @p{(pos + 8U)} is greater than @p{end}:
 *           @llrref{LLRQ_FDT_FDT_READ_11}
 *           1. Set @p ok to @p false.
 *        2. Otherwise: @llrref{LLRQ_FDT_FDT_READ_10},
 *           @llrref{LLRQ_FDT_FDT_READ_11}
 *           1. Call @p be32() with the arguments @p fdt.blob and @p pos, and
 *              store the result in @p length.
 *           2. Call @p be32() with the arguments @p fdt.blob and @p{pos + 4U},
 *              and store the result in @p nameoff.
 *           3. Add @p{8U} to @p pos.
 *           4. If @p length is greater than @p{(end - pos)} or @p depth is
 *              equal to @p{0U}: @llrref{LLRQ_FDT_FDT_READ_11}
 *              1. Set @p ok to @p false.
 *           5. Otherwise: @llrref{LLRQ_FDT_FDT_READ_10}
 *              1. Call @p use_property() with the arguments the address of
 *                 @p fdt, @p{stack[depth - 1U]}, @p nameoff, @p pos, @p length,
 *                 the address of @p cells and @p info.
 *              2. Add @p{align4(length)} to @p pos.
 *     6. Otherwise, if @p token is equal to @p{FDT_NOP}:
 *        @llrref{LLRQ_FDT_FDT_READ_12}
 *     7. Otherwise, if @p token is equal to @p{FDT_END}:
 *        @llrref{LLRQ_FDT_FDT_READ_13}
 *        1. Set @p done to @p true.
 *     8. Otherwise: @llrref{LLRQ_FDT_FDT_READ_05},
 *        @llrref{LLRQ_FDT_FDT_READ_14}
 *        1. Set @p ok to @p false.
 * 15. Return @p{ok && done}. @llrref{LLRQ_FDT_FDT_READ_05},
 *     @llrref{LLRQ_FDT_FDT_READ_07}, @llrref{LLRQ_FDT_FDT_READ_09},
 *     @llrref{LLRQ_FDT_FDT_READ_11}, @llrref{LLRQ_FDT_FDT_READ_13},
 *     @llrref{LLRQ_FDT_FDT_READ_14}
 *
 * @calls
 * - memset()
 * - be32()
 * - node_kind()
 * - align4()
 * - use_property()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (fdt_read()): QEMU puts the device
 * tree at a physical address (identity-mapped), converted to a pointer.
 */
bool fdt_read(uint64_t address, hv_fdt_info_t *info)
{
    fdt_t fdt;
    cells_t cells = { 2U, 1U, 1U };
    node_e stack[DEPTH_MAX];
    uint32_t depth = 0U;
    uint32_t pos;
    uint32_t end;
    bool ok = true;
    bool done = false;

    (void) memset(info, 0, sizeof(*info));
    fdt.blob = (const uint8_t *) (uintptr_t) address;
    if (be32(fdt.blob, 0U) != FDT_MAGIC) {
        return false;
    }
    fdt.size = be32(fdt.blob, FDT_OFF_TOTALSIZE);
    pos = be32(fdt.blob, FDT_OFF_STRUCT);
    end = pos + be32(fdt.blob, FDT_OFF_SIZE_STRUCT);
    fdt.strings = be32(fdt.blob, FDT_OFF_STRINGS);
    fdt.strings_size = be32(fdt.blob, FDT_OFF_SIZE_STRINGS);
    if ((fdt.size > FDT_SIZE_MAX) || (fdt.size < FDT_HEADER_SIZE)
        || (be32(fdt.blob, FDT_OFF_VERSION) < FDT_VERSION_MIN)
        || (pos > fdt.size) || (end > fdt.size) || (end < pos)
        || (fdt.strings > fdt.size)
        || (fdt.strings_size > (fdt.size - fdt.strings))) {
        return false;
    }

    while (ok && !done) {
        uint32_t token = FDT_END + 1U;      // Not a token

        if ((pos + 4U) <= end) {
            token = be32(fdt.blob, pos);
            pos += 4U;
        }
        if (token == FDT_BEGIN_NODE) {
            uint32_t name = pos;
            node_e parent;

            if (depth > 0U) {
                parent = stack[depth - 1U];
            } else {
                parent = NODE_OTHER;
            }
            while ((pos < end) && (fdt.blob[pos] != 0U)) {
                pos++;
            }
            if ((pos >= end) || (depth >= DEPTH_MAX)) {
                ok = false;
            } else {
                depth++;
                stack[depth - 1U] = node_kind(&fdt, name, end, depth,
                                              parent, info);
                pos = name + align4((pos - name) + 1U);
            }
        } else if (token == FDT_END_NODE) {
            if (depth == 0U) {
                ok = false;
            } else {
                depth--;
            }
        } else if (token == FDT_PROP) {
            uint32_t length;
            uint32_t nameoff;

            if ((pos + 8U) > end) {
                ok = false;
            } else {
                length = be32(fdt.blob, pos);
                nameoff = be32(fdt.blob, pos + 4U);
                pos += 8U;
                if ((length > (end - pos)) || (depth == 0U)) {
                    ok = false;
                } else {
                    use_property(&fdt, stack[depth - 1U], nameoff, pos,
                                 length, &cells, info);
                    pos += align4(length);
                }
            }
        } else if (token == FDT_NOP) {
            // Nothing.
        } else if (token == FDT_END) {
            done = true;
        } else {
            ok = false;
        }
    }
    return ok && done;
}
