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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants.
 *
 * Modified by Kirill Brazhnikov, 2026-11-05: the debug stream (the second
 * UART, used by the GDB server) writes bytes unchanged and is used only if
 * QEMU has created the UART.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macros are moved to
 * boards/arm64-qemu/include/board/bsp.h; jet_iostream_t is used by its typedef
 * name.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/arm64-qemu/cons.c (the board support packages are in kernel/bsps);
 * the PL011 registers and the device tree offsets have their shared names
 * (PL011_DR, PL011_FR, FDT_OFF_SIZE_STRUCT).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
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
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; if and else instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the main stream takes only as many
 * bytes as the UART takes without waiting.
 */

/**
 * @file
 * The consoles of QEMU 'virt' (arm64): the main stream on the PL011 UART at
 * 0x09000000, and the debug stream of the GDB server on the second PL011
 * (0x09040000). QEMU creates the second UART only when it is run with two
 * -serial options; accessing a UART which is not there would be a fatal bus
 * error, so it is looked for in the device tree that QEMU gives to the
 * kernel.
 */

#include <config.h>
#include <libc.h>
#include <asp/cons.h>
#include <arch/ioports.h>
#include <bsp/bsp.h>

#ifdef POK_NEEDS_CONSOLE

/**
 * @funcname uart_has_room
 *
 * @description
 * Tells whether the transmit FIFO of a PL011 UART can take the next byte.
 *
 * @params
 * @table
 * @row{base, uintptr_t, [in] The address of the UART.}
 * @endtable
 *
 * @return TRUE if the transmit FIFO isn't full, FALSE if it is.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_UART_HAS_ROOM_01}: If the transmit FIFO of a PL011 UART is
 *   not full, @p uart_has_room() shall return true.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_CONS_012, SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_UART_HAS_ROOM_01}
 * - @hlrid{HLRQ_CONS_UART_HAS_ROOM_02}: If the transmit FIFO of a PL011 UART is
 *   full, @p uart_has_room() shall return false.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_CONS_012, SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_UART_HAS_ROOM_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_UART_HAS_ROOM_01}: If @p{PL011_FR_TXFF} is not set in the
 *   value that @p ja_mmio_read32() reads from @p{base + PL011_FR},
 *   @p uart_has_room() shall return true.
 *   @traced_from{HLRQ_CONS_UART_HAS_ROOM_01}
 * - @llrid{LLRQ_CONS_UART_HAS_ROOM_02}: If @p{PL011_FR_TXFF} is set in the
 *   value that @p ja_mmio_read32() reads from @p{base + PL011_FR},
 *   @p uart_has_room() shall return false.
 *   @traced_from{HLRQ_CONS_UART_HAS_ROOM_02}
 *
 * @design
 * 1. Return @p{(ja_mmio_read32(base + PL011_FR) & PL011_FR_TXFF) == 0U}.
 *    @llrref{LLRQ_CONS_UART_HAS_ROOM_01}, @llrref{LLRQ_CONS_UART_HAS_ROOM_02}
 *
 * @calls
 * - ja_mmio_read32()
 */
static pok_bool_t uart_has_room(uintptr_t base)
{
    return (ja_mmio_read32(base + PL011_FR) & PL011_FR_TXFF) == 0U;
}

/**
 * @funcname uart_putc
 *
 * @description
 * Writes one byte to a PL011 UART, waiting while its transmit FIFO is full.
 *
 * @params
 * @table
 * @row{base, uintptr_t, [in] The address of the UART.}
 * @row{c, char, [in] The byte to write.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_UART_PUTC_01}: @p uart_putc() shall write a byte to a
 *   PL011 UART, waiting while its transmit FIFO is full.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_UART_PUTC_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_UART_PUTC_01}: @p uart_putc() shall call
 *   @p uart_has_room() with @p base until it returns true, and then call
 *   @p ja_mmio_write32() once with @p{base + PL011_DR} and @p c as an unsigned
 *   byte.
 *   @traced_from{HLRQ_CONS_UART_PUTC_01}
 *
 * @design
 * 1. While @p{uart_has_room(base)} is false: @llrref{LLRQ_CONS_UART_PUTC_01}
 * 2. Call @p ja_mmio_write32() with the arguments @p{base + PL011_DR} and
 *    @p{(uint8_t)c}. @llrref{LLRQ_CONS_UART_PUTC_01}
 *
 * @calls
 * - uart_has_room()
 * - ja_mmio_write32()
 */
static void uart_putc(uintptr_t base, char c)
{
    while (!uart_has_room(base)) {
        ;
    }
    ja_mmio_write32(base + PL011_DR, (uint8_t)c);
}

/**
 * @funcname uart_read
 *
 * @description
 * Reads the bytes that a PL011 UART has received, up to length, without
 * waiting for more.
 *
 * @params
 * @table
 * @row{base, uintptr_t, [in] The address of the UART.}
 * @row{s, char *, [out] Where the bytes are stored.}
 * @row{length, size_t, [in] The maximum number of bytes to read.}
 * @endtable
 *
 * @return The number of bytes read.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The number of bytes read so far}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_UART_READ_01}: @p uart_read() shall read the bytes that a
 *   PL011 UART has received, up to a length, without waiting for more.
 *   @traced_from{SRQ_JET_CONS_004, SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_UART_READ_01, LLRQ_CONS_UART_READ_02,
 *     LLRQ_CONS_UART_READ_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_UART_READ_01}: Until @p length bytes are stored,
 *   @p uart_read() shall read @p{base + PL011_FR} with @p ja_mmio_read32() and,
 *   if @p{PL011_FR_RXFE} is not set in the value read, store the low byte of
 *   the value read from @p{base + PL011_DR} at the next index of @p s from 0
 *   on.
 *   @traced_from{HLRQ_CONS_UART_READ_01}
 * - @llrid{LLRQ_CONS_UART_READ_02}: If @p{PL011_FR_RXFE} is not set in any of
 *   the @p length values read from @p{base + PL011_FR}, @p uart_read() shall
 *   return @p length.
 *   @traced_from{HLRQ_CONS_UART_READ_01}
 * - @llrid{LLRQ_CONS_UART_READ_03}: If @p{PL011_FR_RXFE} is set in a value read
 *   from @p{base + PL011_FR}, @p uart_read() shall return the number of bytes
 *   stored before, without reading @p{base + PL011_DR} again.
 *   @traced_from{HLRQ_CONS_UART_READ_01}
 *
 * @design
 * 1. Set @p i to @p 0; then while @p i is not equal to @p length, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_CONS_UART_READ_01}
 *    1. If @p{(ja_mmio_read32(base + PL011_FR) & PL011_FR_RXFE)} is not equal
 *       to @p{0U}: @llrref{LLRQ_CONS_UART_READ_03}
 *       1. Leave the loop.
 *    2. Set @p{s[i]} to @p{(char)ja_mmio_read32(base + PL011_DR)}.
 * 2. Return @p i. @llrref{LLRQ_CONS_UART_READ_02},
 *    @llrref{LLRQ_CONS_UART_READ_03}
 *
 * @calls
 * - ja_mmio_read32()
 */
static size_t uart_read(uintptr_t base, char* s, size_t length)
{
    size_t i;
    for (i = 0; i != length; i++)
    {
        if ((ja_mmio_read32(base + PL011_FR) & PL011_FR_RXFE) != 0U) {
            break;
        }
        s[i] = (char)ja_mmio_read32(base + PL011_DR);
    }
    return i;
}

/**
 * @funcname iostream_write
 *
 * @description
 * The write operation of the main stream: gives the first UART the next bytes
 * of a text, as many as its transmit FIFO takes without waiting, with a
 * carriage return before each line feed (as on x86, serial terminals need
 * "\r\n").
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes to write.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return The number of bytes taken, from 0 to length.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cr_sent, static pok_bool_t, Whether the carriage return of the next line
 *   feed is sent already}
 * @row{written, size_t, The number of bytes taken so far}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_WRITE_01}: @p iostream_write() shall write the
 *   first bytes of the text to the first UART, with a carriage return before
 *   each line feed, as many as the UART takes without waiting, and return the
 *   number of bytes of the text that it has written.
 *   @traced_from{SRQ_JET_CONS_003, SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_IOSTREAM_WRITE_01, LLRQ_CONS_IOSTREAM_WRITE_02,
 *     LLRQ_CONS_IOSTREAM_WRITE_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_01}: @p iostream_write() shall write bytes
 *   to @p{BOARD_UART_BASE + PL011_DR} with @p ja_mmio_write32() until it has
 *   taken all @p length bytes of @p s or @p uart_has_room() returns false for
 *   @p{BOARD_UART_BASE}, and return the number of the bytes taken.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_01}
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_02}: If the next byte of @p s is @p{'\n'}
 *   and @p cr_sent is false, @p iostream_write() shall write @p{'\r'} and set
 *   @p cr_sent to @p{TRUE}, without taking the byte.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_01}
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_03}: If the next byte of @p s is not
 *   @p{'\n'}, or @p cr_sent is true, @p iostream_write() shall write the byte,
 *   as an unsigned one, set @p cr_sent to @p{FALSE}, and take the byte.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_01}
 *
 * @design
 * 1. Set @p written to @p{0U}. @llrref{LLRQ_CONS_IOSTREAM_WRITE_01}
 * 2. While @p written is less than @p length and
 *    @p{uart_has_room(BOARD_UART_BASE)} is true:
 *    @llrref{LLRQ_CONS_IOSTREAM_WRITE_01}
 *    1. If @p{s[written]} is equal to @p{'\n'} and @p cr_sent is false:
 *       @llrref{LLRQ_CONS_IOSTREAM_WRITE_02}
 *       1. Call @p ja_mmio_write32() with the arguments
 *          @p{BOARD_UART_BASE + PL011_DR} and @p{(uint8_t)'\r'}.
 *       2. Set @p cr_sent to @p{TRUE}.
 *    2. Otherwise: @llrref{LLRQ_CONS_IOSTREAM_WRITE_03}
 *       1. Call @p ja_mmio_write32() with the arguments
 *          @p{BOARD_UART_BASE + PL011_DR} and @p{(uint8_t)s[written]}.
 *       2. Set @p cr_sent to @p{FALSE}.
 *       3. Increment @p written.
 * 3. Return @p written. @llrref{LLRQ_CONS_IOSTREAM_WRITE_01}
 *
 * @calls
 * - uart_has_room()
 * - ja_mmio_write32()
 */
static size_t iostream_write(const char* s, size_t length)
{
    // Whether the carriage return of the next line feed is sent already.
    static pok_bool_t cr_sent = FALSE;
    size_t written = 0U;

    while ((written < length) && uart_has_room(BOARD_UART_BASE))
    {
        // Same as on x86: serial terminals need "\r\n".
        if ((s[written] == '\n') && !cr_sent) {
            ja_mmio_write32(BOARD_UART_BASE + PL011_DR, (uint8_t)'\r');
            cr_sent = TRUE;
        } else {
            ja_mmio_write32(BOARD_UART_BASE + PL011_DR, (uint8_t)s[written]);
            cr_sent = FALSE;
            written++;
        }
    }
    return written;
}

/**
 * @funcname iostream_read
 *
 * @description
 * The read operation of the main stream: reads from the first UART.
 *
 * @params
 * @table
 * @row{s, char *, [out] Where the bytes are stored.}
 * @row{length, size_t, [in] The maximum number of bytes to read.}
 * @endtable
 *
 * @return The number of bytes read.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_READ_01}: @p iostream_read() shall read the main
 *   console from the first UART.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_IOSTREAM_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_READ_01}: @p iostream_read() shall return the
 *   result of @p uart_read() for @p{BOARD_UART_BASE}, @p s and @p length.
 *   @traced_from{HLRQ_CONS_IOSTREAM_READ_01}
 *
 * @design
 * 1. Call @p uart_read() with the arguments @p{BOARD_UART_BASE}, @p s and
 *    @p length, and return its result. @llrref{LLRQ_CONS_IOSTREAM_READ_01}
 *
 * @calls
 * - uart_read()
 */
static size_t iostream_read(char* s, size_t length)
{
    return uart_read(BOARD_UART_BASE, s, length);
}

static jet_iostream_t arm64_stream_main =
{
    .write = &iostream_write,
    .read = &iostream_read,
    .init = NULL // QEMU's PL011 needs no setup.
};

/**
 * @funcname fdt_be32
 *
 * @description
 * Reads a big-endian 32-bit value of the device tree, byte by byte (so that
 * it needn't be aligned).
 *
 * @params
 * @table
 * @row{p, const uint8_t *, [in] The address of the value.}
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
 * - @hlrid{HLRQ_CONS_FDT_BE32_01}: @p fdt_be32() shall read a big-endian 32-bit
 *   value of the device tree, at any alignment.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_FDT_BE32_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_FDT_BE32_01}: @p fdt_be32() shall return the 32-bit value
 *   whose bytes, from the most significant one on, are @p{p[0]}, @p{p[1]},
 *   @p{p[2]} and @p{p[3]}.
 *   @traced_from{HLRQ_CONS_FDT_BE32_01}
 *
 * @design
 * 1. Return @p{((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
 *    ((uint32_t)p[2] << 8)} @p{| (uint32_t)p[3]}.
 *    @llrref{LLRQ_CONS_FDT_BE32_01}
 *
 * @calls
 * None.
 */
static uint32_t fdt_be32(const uint8_t* p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
        | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

/**
 * @funcname fdt_align
 *
 * @description
 * Rounds a size up to a multiple of 4: the tokens and names of the device
 * tree are aligned to 4 bytes.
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
 * - @hlrid{HLRQ_CONS_FDT_ALIGN_01}: @p fdt_align() shall round a size of the
 *   device tree up to a multiple of 4.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_FDT_ALIGN_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_FDT_ALIGN_01}: @p fdt_align() shall return
 *   @p{(n + 3U) & ~3U}.
 *   @traced_from{HLRQ_CONS_FDT_ALIGN_01}
 *
 * @design
 * 1. Return @p{(n + 3U) & ~3U}. @llrref{LLRQ_CONS_FDT_ALIGN_01}
 *
 * @calls
 * None.
 */
static uint32_t fdt_align(uint32_t n)
{
    return (n + 3U) & ~3U;
}

/**
 * @funcname fdt_block_has_node
 *
 * @description
 * Tells whether the node called name is in the structure block
 * [begin, begin + size) of a device tree. Nothing outside the block is
 * read, so a damaged tree doesn't make it read anywhere else.
 *
 * @params
 * @table
 * @row{fdt, const uint8_t *, [in] The device tree.}
 * @row{begin, uint32_t, [in] The offset of the structure block.}
 * @row{size, uint32_t, [in] The size of the structure block.}
 * @row{name, const char *, [in] The node name to look for, with its unit
 *   address.}
 * @endtable
 *
 * @return TRUE if the node is there, FALSE otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, pok_bool_t, Whether the node was found}
 * @row{pos, uint32_t, The offset of the next token}
 * @row{end, uint32_t, The offset of the end of the block}
 * @row{token, uint32_t, The token being read}
 * @row{n, uint32_t, The length of the node name being read}
 * @row{same, pok_bool_t, Whether the node name read so far matches}
 * @row{left, uint32_t, The bytes left in the block after a FDT_PROP}
 * @row{length, uint32_t, The length of a property value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_FDT_BLOCK_HAS_NODE_01}: If a node with the name @p name is
 *   in the structure block of a device tree, before any data of the block that
 *   is not valid, @p fdt_block_has_node() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_FDT_BLOCK_HAS_NODE_01,
 *     LLRQ_CONS_FDT_BLOCK_HAS_NODE_02, LLRQ_CONS_FDT_BLOCK_HAS_NODE_03,
 *     LLRQ_CONS_FDT_BLOCK_HAS_NODE_05, LLRQ_CONS_FDT_BLOCK_HAS_NODE_06,
 *     LLRQ_CONS_FDT_BLOCK_HAS_NODE_08}
 * - @hlrid{HLRQ_CONS_FDT_BLOCK_HAS_NODE_02}: If no node with the name @p name
 *   is in the structure block of a device tree before its end or before data of
 *   the block that is not valid, @p fdt_block_has_node() shall return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_FDT_BLOCK_HAS_NODE_01,
 *     LLRQ_CONS_FDT_BLOCK_HAS_NODE_03, LLRQ_CONS_FDT_BLOCK_HAS_NODE_04,
 *     LLRQ_CONS_FDT_BLOCK_HAS_NODE_05, LLRQ_CONS_FDT_BLOCK_HAS_NODE_06,
 *     LLRQ_CONS_FDT_BLOCK_HAS_NODE_07, LLRQ_CONS_FDT_BLOCK_HAS_NODE_08}
 * - @hlrid{HLRQ_CONS_FDT_BLOCK_HAS_NODE_03}: @p fdt_block_has_node() shall read
 *   nothing outside the structure block.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_FDT_BLOCK_HAS_NODE_04,
 *     LLRQ_CONS_FDT_BLOCK_HAS_NODE_08}
 *
 * @llr
 * - @llrid{LLRQ_CONS_FDT_BLOCK_HAS_NODE_01}: @p fdt_block_has_node() shall read
 *   the tokens (@p fdt_be32()) of the block of @p size bytes at the offset
 *   @p begin of @p fdt, from its start on, while the node is not found and at
 *   least 4 bytes of the block are left, and then return whether the node was
 *   found (@p{FALSE} if it read no token).
 *   @traced_from{HLRQ_CONS_FDT_BLOCK_HAS_NODE_01,
 *     HLRQ_CONS_FDT_BLOCK_HAS_NODE_02}
 * - @llrid{LLRQ_CONS_FDT_BLOCK_HAS_NODE_02}: If a token is @p{FDT_BEGIN_NODE}
 *   and the string that follows it, up to a 0 byte inside the block, is equal
 *   to @p name, @p fdt_block_has_node() shall return @p{TRUE}.
 *   @traced_from{HLRQ_CONS_FDT_BLOCK_HAS_NODE_01}
 * - @llrid{LLRQ_CONS_FDT_BLOCK_HAS_NODE_03}: If a token is @p{FDT_BEGIN_NODE}
 *   and the string that follows it has a character that differs from the
 *   character of @p name at the same index, is longer than @p name, is shorter
 *   than @p name or has no 0 byte inside the block, @p fdt_block_has_node()
 *   shall go on with the token that follows the string and its 0 byte, rounded
 *   up with @p fdt_align().
 *   @traced_from{HLRQ_CONS_FDT_BLOCK_HAS_NODE_01,
 *     HLRQ_CONS_FDT_BLOCK_HAS_NODE_02}
 * - @llrid{LLRQ_CONS_FDT_BLOCK_HAS_NODE_04}: If a token is @p{FDT_PROP} and
 *   fewer than 8 bytes of the block are left after it, or the length that
 *   follows it (@p fdt_be32()) is greater than the bytes left after the token
 *   minus 8, @p fdt_block_has_node() shall read no further token.
 *   @traced_from{HLRQ_CONS_FDT_BLOCK_HAS_NODE_02,
 *     HLRQ_CONS_FDT_BLOCK_HAS_NODE_03}
 * - @llrid{LLRQ_CONS_FDT_BLOCK_HAS_NODE_05}: If a token is @p{FDT_PROP}, at
 *   least 8 bytes of the block are left after it and the length that follows it
 *   is not greater than the bytes left after the token minus 8,
 *   @p fdt_block_has_node() shall go on with the token 8 bytes plus the length,
 *   rounded up with @p fdt_align(), after the property token.
 *   @traced_from{HLRQ_CONS_FDT_BLOCK_HAS_NODE_01,
 *     HLRQ_CONS_FDT_BLOCK_HAS_NODE_02}
 * - @llrid{LLRQ_CONS_FDT_BLOCK_HAS_NODE_06}: If a token is @p{FDT_END_NODE} or
 *   @p{FDT_NOP}, @p fdt_block_has_node() shall go on with the token that
 *   follows it.
 *   @traced_from{HLRQ_CONS_FDT_BLOCK_HAS_NODE_01,
 *     HLRQ_CONS_FDT_BLOCK_HAS_NODE_02}
 * - @llrid{LLRQ_CONS_FDT_BLOCK_HAS_NODE_07}: If a token is none of
 *   @p{FDT_BEGIN_NODE}, @p{FDT_PROP}, @p{FDT_END_NODE} and @p{FDT_NOP},
 *   @p fdt_block_has_node() shall read no further token.
 *   @traced_from{HLRQ_CONS_FDT_BLOCK_HAS_NODE_02}
 * - @llrid{LLRQ_CONS_FDT_BLOCK_HAS_NODE_08}: If and only if the position after
 *   a token and its data is past the end of the block, @p fdt_block_has_node()
 *   shall take the end of the block as the position, so that it reads no
 *   further token.
 *   @traced_from{HLRQ_CONS_FDT_BLOCK_HAS_NODE_01,
 *     HLRQ_CONS_FDT_BLOCK_HAS_NODE_02, HLRQ_CONS_FDT_BLOCK_HAS_NODE_03}
 *
 * @design
 * 1. Set @p found to @p{FALSE}. @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_01}
 * 2. Set @p pos to @p begin. @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_01}
 * 3. Set @p end to @p{begin + size}. @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_01}
 * 4. While @p found is false and @p{(end - pos)} is greater than or equal to
 *    @p{4U}: @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_01}
 *    1. Call @p fdt_be32() with the address of @p{fdt[pos]}, and store the
 *       result in @p token.
 *    2. Add @p{4U} to @p pos.
 *    3. If @p token is equal to @p{FDT_BEGIN_NODE}:
 *       @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_02},
 *       @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_03}
 *       1. Set @p n to @p{0U}.
 *       2. Set @p same to @p{TRUE}.
 *       3. While @p{(pos + n)} is less than @p end and @p{fdt[pos + n]} is not
 *          equal to @p{0U}:
 *          1. If @p same is true and (@p{name[n]} is equal to @p{'\0'} or
 *             @p{(char)fdt[pos + n]} is not equal to @p{name[n]}):
 *             1. Set @p same to @p{FALSE}.
 *          2. Increment @p n.
 *       4. Set @p found to @p{same && ((pos + n) < end) && (name[n] == '\0')}.
 *       5. Add @p{fdt_align(n + 1U)} to @p pos.
 *    4. Otherwise, if @p token is equal to @p{FDT_PROP}:
 *       @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_04},
 *       @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_05}
 *       1. Set @p left to @p{end - pos}.
 *       2. If @p left is less than @p{8U}:
 *          @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_04}
 *          1. Set @p pos to @p end.
 *       3. Otherwise: @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_04},
 *          @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_05}
 *          1. Call @p fdt_be32() with the address of @p{fdt[pos]}, and store
 *             the result in @p length.
 *          2. If @p length is greater than @p{(left - 8U)}:
 *             @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_04}
 *             1. Set @p pos to @p end.
 *          3. Otherwise: @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_05}
 *             1. Add @p{8U + fdt_align(length)} to @p pos.
 *    5. Otherwise, if @p token is equal to @p{FDT_END_NODE} or @p token is
 *       equal to @p{FDT_NOP}: @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_06}
 *    6. Otherwise: @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_07}
 *       1. Set @p pos to @p end.
 *    7. If @p pos is greater than @p{end}:
 *       @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_08}
 *       1. Set @p pos to @p end.
 * 5. Return @p found. @llrref{LLRQ_CONS_FDT_BLOCK_HAS_NODE_01}
 *
 * @calls
 * - fdt_be32()
 * - fdt_align()
 */
static pok_bool_t fdt_block_has_node(const uint8_t* fdt, uint32_t begin,
    uint32_t size, const char* name)
{
    pok_bool_t found = FALSE;
    uint32_t pos = begin;
    uint32_t end = begin + size;

    while (!found && ((end - pos) >= 4U))
    {
        uint32_t token = fdt_be32(&fdt[pos]);

        pos += 4U;

        if (token == FDT_BEGIN_NODE)
        {
            uint32_t n = 0U;
            pok_bool_t same = TRUE;

            // The name is a string, up to its NUL.
            while (((pos + n) < end) && (fdt[pos + n] != 0U))
            {
                if (same && ((name[n] == '\0')
                    || ((char)fdt[pos + n] != name[n])))
                {
                    same = FALSE;
                }
                n++;
            }
            found = same && ((pos + n) < end) && (name[n] == '\0');
            pos += fdt_align(n + 1U);
        }
        else if (token == FDT_PROP)
        {
            // Length of the value and the name of the property, the value.
            uint32_t left = end - pos;

            if (left < 8U)
            {
                pos = end;
            }
            else
            {
                uint32_t length = fdt_be32(&fdt[pos]);

                if (length > (left - 8U)) {
                    pos = end;
                } else {
                    pos += 8U + fdt_align(length);
                }
            }
        }
        else if ((token == FDT_END_NODE) || (token == FDT_NOP))
        {
            // No data.
        }
        else
        {
            pos = end; // The end of the tree, or garbage.
        }

        if (pos > end) {
            pos = end;
        }
    }

    return found;
}

/**
 * @funcname fdt_has_node
 *
 * @description
 * Tells whether the device tree that QEMU gives to the kernel (at the start
 * of RAM) has the node called name. The tree is read byte by byte, so that
 * it can be read with the MMU off too.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The node name to look for, with its unit
 *   address.}
 * @endtable
 *
 * @return TRUE if the node is there, FALSE otherwise (also if there is no
 *         valid device tree).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fdt, const uint8_t *, The device tree}
 * @row{found, pok_bool_t, Whether the node was found}
 * @row{total, uint32_t, The size of the device tree}
 * @row{begin, uint32_t, The offset of the structure block}
 * @row{size, uint32_t, The size of the structure block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_FDT_HAS_NODE_01}: If the device tree that QEMU gives the
 *   kernel at the start of the RAM is valid and has a node with the name
 *   @p name, @p fdt_has_node() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_FDT_HAS_NODE_01}
 * - @hlrid{HLRQ_CONS_FDT_HAS_NODE_02}: If the device tree at the start of the
 *   RAM is valid and has no node with the name @p name, @p fdt_has_node() shall
 *   return @p{FALSE}.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_FDT_HAS_NODE_01}
 * - @hlrid{HLRQ_CONS_FDT_HAS_NODE_03}: If there is no valid device tree at the
 *   start of the RAM (no magic number, or sizes out of their bounds),
 *   @p fdt_has_node() shall return @p{FALSE} without looking for the node.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_CONS_FDT_HAS_NODE_02, LLRQ_CONS_FDT_HAS_NODE_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_FDT_HAS_NODE_01}: If the value at @p{BOARD_DTB_BASE} (@p
 *   fdt_be32()) is @p{FDT_MAGIC}, the total size (at @p{FDT_OFF_TOTALSIZE}) is
 *   not greater than @p{FDT_SIZE_MAX} and not less than @p{FDT_HEADER_SIZE},
 *   the offset of the structure block (at @p{FDT_OFF_STRUCT}) is not greater
 *   than the total size, and the size of the block (at @p{FDT_OFF_SIZE_STRUCT})
 *   is not greater than the total size minus the offset, @p fdt_has_node()
 *   shall return the result of @p fdt_block_has_node() for the tree, the
 *   offset, the size and @p name.
 *   @traced_from{HLRQ_CONS_FDT_HAS_NODE_01, HLRQ_CONS_FDT_HAS_NODE_02}
 * - @llrid{LLRQ_CONS_FDT_HAS_NODE_02}: If the value at @p{BOARD_DTB_BASE} (@p
 *   fdt_be32()) is not @p{FDT_MAGIC}, @p fdt_has_node() shall return @p{FALSE}
 *   without reading the sizes.
 *   @traced_from{HLRQ_CONS_FDT_HAS_NODE_03}
 * - @llrid{LLRQ_CONS_FDT_HAS_NODE_03}: If the value at @p{BOARD_DTB_BASE} is
 *   @p{FDT_MAGIC} and the total size is greater than @p{FDT_SIZE_MAX} or less
 *   than @p{FDT_HEADER_SIZE}, or the offset of the structure block is greater
 *   than the total size, or the size of the block is greater than the total
 *   size minus the offset, @p fdt_has_node() shall return @p{FALSE} without
 *   calling @p fdt_block_has_node().
 *   @traced_from{HLRQ_CONS_FDT_HAS_NODE_03}
 *
 * @design
 * 1. Set @p fdt to @p{(const uint8_t*)BOARD_DTB_BASE}.
 *    @llrref{LLRQ_CONS_FDT_HAS_NODE_01}, @llrref{LLRQ_CONS_FDT_HAS_NODE_02},
 *    @llrref{LLRQ_CONS_FDT_HAS_NODE_03}
 * 2. Set @p found to @p{FALSE}. @llrref{LLRQ_CONS_FDT_HAS_NODE_02},
 *    @llrref{LLRQ_CONS_FDT_HAS_NODE_03}
 * 3. If @p{fdt_be32(fdt)} is equal to @p{FDT_MAGIC}:
 *    @llrref{LLRQ_CONS_FDT_HAS_NODE_01}, @llrref{LLRQ_CONS_FDT_HAS_NODE_02},
 *    @llrref{LLRQ_CONS_FDT_HAS_NODE_03}
 *    1. Call @p fdt_be32() with the address of @p{fdt[FDT_OFF_TOTALSIZE]}, and
 *       store the result in @p total. @llrref{LLRQ_CONS_FDT_HAS_NODE_01},
 *       @llrref{LLRQ_CONS_FDT_HAS_NODE_03}
 *    2. Call @p fdt_be32() with the address of @p{fdt[FDT_OFF_STRUCT]}, and
 *       store the result in @p begin. @llrref{LLRQ_CONS_FDT_HAS_NODE_01},
 *       @llrref{LLRQ_CONS_FDT_HAS_NODE_03}
 *    3. Call @p fdt_be32() with the address of @p{fdt[FDT_OFF_SIZE_STRUCT]},
 *       and store the result in @p size. @llrref{LLRQ_CONS_FDT_HAS_NODE_01},
 *       @llrref{LLRQ_CONS_FDT_HAS_NODE_03}
 *    4. If @p total is less than or equal to @p{FDT_SIZE_MAX} and @p total is
 *       greater than or equal to @p{FDT_HEADER_SIZE} and @p begin is less than
 *       or equal to @p total and @p size is less than or equal to
 *       @p{(total - begin)}: @llrref{LLRQ_CONS_FDT_HAS_NODE_01},
 *       @llrref{LLRQ_CONS_FDT_HAS_NODE_03}
 *       1. Call @p fdt_block_has_node() with the arguments @p fdt, @p begin,
 *          @p size and @p name, and store the result in @p found.
 *          @llrref{LLRQ_CONS_FDT_HAS_NODE_01}
 * 4. Return @p found. @llrref{LLRQ_CONS_FDT_HAS_NODE_01},
 *    @llrref{LLRQ_CONS_FDT_HAS_NODE_02}, @llrref{LLRQ_CONS_FDT_HAS_NODE_03}
 *
 * @calls
 * - fdt_be32()
 * - fdt_block_has_node()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation: the device tree is at a physical
 * address, which is converted to a pointer to bytes. It is read byte by
 * byte, so that it can be read with the MMU off too.
 */
static pok_bool_t fdt_has_node(const char* name)
{
    const uint8_t* fdt = (const uint8_t*)BOARD_DTB_BASE;
    pok_bool_t found = FALSE;

    if (fdt_be32(fdt) == FDT_MAGIC)
    {
        uint32_t total = fdt_be32(&fdt[FDT_OFF_TOTALSIZE]);
        uint32_t begin = fdt_be32(&fdt[FDT_OFF_STRUCT]);
        uint32_t size = fdt_be32(&fdt[FDT_OFF_SIZE_STRUCT]);

        if ((total <= FDT_SIZE_MAX) && (total >= FDT_HEADER_SIZE)
            && (begin <= total) && (size <= (total - begin)))
        {
            found = fdt_block_has_node(fdt, begin, size, name);
        }
    }

    return found;
}

/* Whether the second UART exists (known after uart1_probe()). */
static pok_bool_t uart1_present = FALSE;

/**
 * @funcname uart1_probe
 *
 * @description
 * The init operation of the debug stream: finds out once whether the second
 * UART exists. It is called for the read and the write stream, at each
 * console init.
 *
 * @globals
 * @table
 * @row{uart1_present, pok_bool_t, Whether the second UART exists}
 * @endtable
 *
 * @locals
 * @table
 * @row{uart1_probed, static pok_bool_t, Whether the device tree was read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_UART1_PROBE_01}: @p uart1_probe() shall find out once
 *   whether the second UART exists, from the device tree.
 *   @traced_from{SRQ_JET_BSP_003, SRQ_JET_CONS_006}
 *   @traces_to{LLRQ_CONS_UART1_PROBE_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_UART1_PROBE_01}: If and only if @p uart1_probed is false,
 *   @p uart1_probe() shall set @p uart1_present to the result of
 *   @p fdt_has_node() for @p{BOARD_UART1_NODE} and @p uart1_probed to @p{TRUE}.
 *   @traced_from{HLRQ_CONS_UART1_PROBE_01}
 *
 * @design
 * 1. If @p uart1_probed is false: @llrref{LLRQ_CONS_UART1_PROBE_01}
 *    1. Call @p fdt_has_node() with the argument @p{BOARD_UART1_NODE}, and
 *       store the result in @p uart1_present.
 *    2. Set @p uart1_probed to @p{TRUE}.
 *
 * @calls
 * - fdt_has_node()
 */
static void uart1_probe(void)
{
    static pok_bool_t uart1_probed = FALSE;

    if (!uart1_probed)
    {
        uart1_present = fdt_has_node(BOARD_UART1_NODE);
        uart1_probed = TRUE;
    }
}

/**
 * @funcname debug_write
 *
 * @description
 * The write operation of the debug stream: writes the bytes of the GDB
 * protocol to the second UART unchanged, if it exists.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes to write.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return length (the bytes are dropped if there is no second UART).
 *
 * @globals
 * @table
 * @row{uart1_present, pok_bool_t, Whether the second UART exists}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the byte being written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_DEBUG_WRITE_01}: If the second UART exists,
 *   @p debug_write() shall write the bytes of the debug console unchanged to it
 *   and return their number.
 *   @traced_from{SRQ_JET_CONS_007, SRQ_JET_CONS_006}
 *   @traces_to{LLRQ_CONS_DEBUG_WRITE_01}
 * - @hlrid{HLRQ_CONS_DEBUG_WRITE_02}: If the second UART does not exist,
 *   @p debug_write() shall drop the bytes of the debug console and return their
 *   number.
 *   @traced_from{SRQ_JET_CONS_007, SRQ_JET_CONS_006}
 *   @traces_to{LLRQ_CONS_DEBUG_WRITE_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_DEBUG_WRITE_01}: If @p uart1_present is true,
 *   @p debug_write() shall call @p uart_putc() with @p{BOARD_UART1_BASE} and
 *   each of the @p length bytes of @p s, in their order, and return @p length.
 *   @traced_from{HLRQ_CONS_DEBUG_WRITE_01}
 * - @llrid{LLRQ_CONS_DEBUG_WRITE_02}: If @p uart1_present is false,
 *   @p debug_write() shall return @p length without calling @p uart_putc().
 *   @traced_from{HLRQ_CONS_DEBUG_WRITE_02}
 *
 * @design
 * 1. If @p uart1_present is true: @llrref{LLRQ_CONS_DEBUG_WRITE_01},
 *    @llrref{LLRQ_CONS_DEBUG_WRITE_02}
 *    1. Set @p i to @p 0; then while @p i is less than @p length, repeat (after
 *       each pass: increment @p i): @llrref{LLRQ_CONS_DEBUG_WRITE_01}
 *       1. Call @p uart_putc() with the arguments @p{BOARD_UART1_BASE} and
 *          @p{s[i]}.
 * 2. Return @p length. @llrref{LLRQ_CONS_DEBUG_WRITE_01},
 *    @llrref{LLRQ_CONS_DEBUG_WRITE_02}
 *
 * @calls
 * - uart_putc()
 */
static size_t debug_write(const char* s, size_t length)
{
    if (uart1_present)
    {
        for (size_t i = 0; i < length; i++)
        {
            uart_putc(BOARD_UART1_BASE, s[i]);
        }
    }
    return length;
}

/**
 * @funcname debug_read
 *
 * @description
 * The read operation of the debug stream: reads from the second UART, if it
 * exists.
 *
 * @params
 * @table
 * @row{s, char *, [out] Where the bytes are stored.}
 * @row{length, size_t, [in] The maximum number of bytes to read.}
 * @endtable
 *
 * @return The number of bytes read (0 if there is no second UART).
 *
 * @globals
 * @table
 * @row{uart1_present, pok_bool_t, Whether the second UART exists}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_DEBUG_READ_01}: If the second UART exists, @p debug_read()
 *   shall read the debug console from it and return the number of bytes read.
 *   @traced_from{SRQ_JET_CONS_004, SRQ_JET_CONS_006}
 *   @traces_to{LLRQ_CONS_DEBUG_READ_01}
 * - @hlrid{HLRQ_CONS_DEBUG_READ_02}: If the second UART does not exist,
 *   @p debug_read() shall return 0.
 *   @traced_from{SRQ_JET_CONS_004, SRQ_JET_CONS_006}
 *   @traces_to{LLRQ_CONS_DEBUG_READ_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_DEBUG_READ_01}: If @p uart1_present is true,
 *   @p debug_read() shall return the result of @p uart_read() for
 *   @p{BOARD_UART1_BASE}, @p s and @p length.
 *   @traced_from{HLRQ_CONS_DEBUG_READ_01}
 * - @llrid{LLRQ_CONS_DEBUG_READ_02}: If @p uart1_present is false,
 *   @p debug_read() shall return 0 without calling @p uart_read().
 *   @traced_from{HLRQ_CONS_DEBUG_READ_02}
 *
 * @design
 * 1. If @p uart1_present is true: @llrref{LLRQ_CONS_DEBUG_READ_01}
 *    1. Call @p uart_read() with the arguments @p{BOARD_UART1_BASE}, @p s and
 *       @p length, and return its result.
 * 2. Otherwise: @llrref{LLRQ_CONS_DEBUG_READ_02}
 *    1. Return @p{0U}.
 *
 * @calls
 * - uart_read()
 */
static size_t debug_read(char* s, size_t length)
{
    if (uart1_present) {
        return uart_read(BOARD_UART1_BASE, s, length);
    } else {
        return 0U;
    }
}

static jet_iostream_t arm64_stream_debug =
{
    .write = &debug_write,
    .read = &debug_read,
    .init = &uart1_probe
};

jet_iostream_t* ja_stream_default_read = &arm64_stream_main;
jet_iostream_t* ja_stream_default_write = &arm64_stream_main;
jet_iostream_t* ja_stream_default_read_debug = &arm64_stream_debug;
jet_iostream_t* ja_stream_default_write_debug = &arm64_stream_debug;

#else

jet_iostream_t* ja_stream_default_read = NULL;
jet_iostream_t* ja_stream_default_write = NULL;
jet_iostream_t* ja_stream_default_read_debug = NULL;
jet_iostream_t* ja_stream_default_write_debug = NULL;

#endif /* POK_NEEDS_CONSOLE */
