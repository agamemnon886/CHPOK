/*
 *                               POK header
 *
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team
 *
 * Created by julien on Thu Jan 15 23:34:13 2009
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * boards/x86-qemu/cons.c to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 * Modified by Kirill Brazhnikov, 2026-11-01: scrolling the VGA screen
 * uses memmove(): the source and destination rows overlap, which is
 * undefined behaviour for memcpy() (MISRA C:2025 Rule 19.1).
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; internal
 * linkage for file-local definitions; the screen scroll size is computed
 * as size_t; deviations are documented where a guideline can't be
 * followed.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the cursor
 * position is an int32_t (it was a char used in arithmetic);
 * is_transmit_empty() and write_serial() have internal linkage, and
 * is_transmit_empty() returns a pok_bool_t; increments and assignments
 * are separate statements; tab_size is defined in the function that uses
 * it; iostream_write_common() doesn't modify its parameter; operands of
 * mixed precedence are parenthesized; deviations are documented where a
 * guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-04: the debug stream (second
 * serial port, used by the GDB server) writes bytes unchanged: no CR
 * before LF and no copy on the VGA screen.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the
 * file and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-13: the macros and the type are moved
 * to boards/x86_64-qemu/include/board/bsp.h; struct s_cons is the typedef
 * s_cons_t; jet_iostream_t is used by its typedef name.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/x86_64-qemu/cons.c (the board support packages are in kernel/bsps);
 * the function headers follow outb() and inb(), which call x86_outb() and
 * x86_inb(); the port numbers are converted to uint16_t at these calls.
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-17: requirements with more than one
 * "shall" are split into requirements of one "shall" each.
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE). Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the main stream takes only as many
 * bytes as the serial port takes without waiting, and none after the VGA screen
 * has scrolled.
 */

/**
 * @file
 * The consoles of the x86_64 QEMU board: the main stream on the first serial
 * port (COM1, 0x3f8) with a copy on the VGA text screen, and the debug stream
 * of the GDB server on the second serial port (COM2, 0x2f8).
 */

#include <config.h>

#include <errno.h>

#include <ioports.h>
#include <libc.h>
#include <core/debug.h>
#include <asp/cons.h>

#include "cons.h"
#include <bsp/bsp.h>

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): characters are written into
 * the VGA text buffer at its address plus their offset.
 * MISRA C:2025 Dir 1.2 deviation (this file): inb() is a GNU statement
 * expression, see <arch/ioports.h>.
 */

#ifdef POK_NEEDS_CONSOLE

static const int32_t screen_w = 80;
static const int32_t screen_h = 25;
/* MISRA C:2025 Rule 11.4 deviation: the VGA text buffer is at this physical
 * address. */
static char *const   vga_base = (char *)0xb8000;
static s_cons_t g_cons;


/**
 * @funcname is_transmit_empty
 *
 * @description
 * Tells whether a 16550 serial port can take the next byte.
 *
 * @params
 * @table
 * @row{port, int32_t, [in] The I/O base address of the serial port.}
 * @endtable
 *
 * @return TRUE if the transmit holding register is empty, FALSE otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IS_TRANSMIT_EMPTY_01}: If a 16550 serial port can take the
 *   next byte (its transmit holding register is empty), @p is_transmit_empty()
 *   shall return true.
 *   @traced_from{SRQ_JET_CONS_005}
 *   @traces_to{LLRQ_CONS_IS_TRANSMIT_EMPTY_01}
 * - @hlrid{HLRQ_CONS_IS_TRANSMIT_EMPTY_02}: If a 16550 serial port cannot take
 *   the next byte, @p is_transmit_empty() shall return false.
 *   @traced_from{SRQ_JET_CONS_005}
 *   @traces_to{LLRQ_CONS_IS_TRANSMIT_EMPTY_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IS_TRANSMIT_EMPTY_01}: If the bit @p{0x20} is set in the
 *   byte read with @p inb() from @p{port + 5}, @p is_transmit_empty() shall
 *   return true.
 *   @traced_from{HLRQ_CONS_IS_TRANSMIT_EMPTY_01}
 * - @llrid{LLRQ_CONS_IS_TRANSMIT_EMPTY_02}: If the bit @p{0x20} is not set in
 *   the byte read with @p inb() from @p{port + 5}, @p is_transmit_empty() shall
 *   return false.
 *   @traced_from{HLRQ_CONS_IS_TRANSMIT_EMPTY_02}
 *
 * @design
 * 1. Return @p{(inb((uint16_t)port + 5U) & 0x20U) != 0U}.
 *    @llrref{LLRQ_CONS_IS_TRANSMIT_EMPTY_01},
 *    @llrref{LLRQ_CONS_IS_TRANSMIT_EMPTY_02}
 *
 * @calls
 * - x86_inb()
 */
static pok_bool_t is_transmit_empty(int32_t port) {
   return (inb((uint16_t)port + 5U) & 0x20U) != 0U;
}

/**
 * @funcname write_serial
 *
 * @description
 * Writes one byte to a serial port, waiting until the port can take it.
 *
 * @params
 * @table
 * @row{port, int32_t, [in] The I/O base address of the serial port.}
 * @row{a, char, [in] The byte to write.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_WRITE_SERIAL_01}: @p write_serial() shall write a byte to
 *   a serial port, waiting until the port can take it.
 *   @traced_from{SRQ_JET_CONS_005}
 *   @traces_to{LLRQ_CONS_WRITE_SERIAL_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_WRITE_SERIAL_01}: @p write_serial() shall call
 *   @p is_transmit_empty() with @p port until it returns true, and then write
 *   @p a to @p port once with @p outb().
 *   @traced_from{HLRQ_CONS_WRITE_SERIAL_01}
 *
 * @design
 * 1. While @p{is_transmit_empty(port)} is false:
 *    @llrref{LLRQ_CONS_WRITE_SERIAL_01}
 * 2. Use the macro @p{outb(port, a)}. @llrref{LLRQ_CONS_WRITE_SERIAL_01}
 *
 * @calls
 * - is_transmit_empty()
 * - x86_outb()
 */
static void write_serial(int32_t port, char a) {
   while (!is_transmit_empty(port)) {
      ;
   }

   outb(port, a);
}

/**
 * @funcname data_to_read
 *
 * @description
 * Tells whether a serial port has a received byte that can be read.
 *
 * @params
 * @table
 * @row{port, int32_t, [in] The I/O base address of the serial port.}
 * @endtable
 *
 * @return 1 if a byte was received without a FIFO error, 0 otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{flags, int32_t, The line status register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_DATA_TO_READ_01}: If a serial port has a byte that was
 *   received without an error, @p data_to_read() shall return 1.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_DATA_TO_READ_02}
 * - @hlrid{HLRQ_CONS_DATA_TO_READ_02}: If a serial port has no byte, or a byte
 *   received with an error, @p data_to_read() shall return 0.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_DATA_TO_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_DATA_TO_READ_01}: If @p{COM_LSR_DATA} is not set in the
 *   byte read with @p inb() from @p{port + COM_LSR}, or @p{COM_LSR_RFE} is set
 *   in it, @p data_to_read() shall return 0.
 *   @traced_from{HLRQ_CONS_DATA_TO_READ_02}
 * - @llrid{LLRQ_CONS_DATA_TO_READ_02}: If @p{COM_LSR_DATA} is set in the byte
 *   read with @p inb() from @p{port + COM_LSR} and @p{COM_LSR_RFE} is not set
 *   in it, @p data_to_read() shall return 1.
 *   @traced_from{HLRQ_CONS_DATA_TO_READ_01}
 *
 * @design
 * 1. Set @p flags to @p{inb((uint16_t)port + COM_LSR)}.
 *    @llrref{LLRQ_CONS_DATA_TO_READ_01}, @llrref{LLRQ_CONS_DATA_TO_READ_02}
 * 2. If @p{(flags & COM_LSR_DATA)} is equal to @p 0 or
 *    @p{((flags & COM_LSR_RFE))} is not equal to @p 0:
 *    @llrref{LLRQ_CONS_DATA_TO_READ_01}
 *    1. Return @p 0.
 * 3. Return @p 1. @llrref{LLRQ_CONS_DATA_TO_READ_02}
 *
 * @calls
 * - x86_inb()
 */
static int32_t data_to_read(int32_t port) //return 0 if no data to read
{
    int32_t flags = inb((uint16_t)port + COM_LSR);
	if (((flags & COM_LSR_DATA) == 0) || (((flags & COM_LSR_RFE)) != 0)) {
		return 0;
	}
	return 1;
}

/**
 * @funcname read_serial
 *
 * @description
 * Reads one received byte from a serial port, without waiting.
 *
 * @params
 * @table
 * @row{port, int32_t, [in] The I/O base address of the serial port.}
 * @endtable
 *
 * @return The byte (0-255), or -1 if there is none or it was received with
 *         an error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{data, int32_t, The byte read from the receive buffer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_READ_SERIAL_01}: If a serial port has received a byte
 *   without an error, @p read_serial() shall read it, without waiting, and
 *   return it.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_READ_SERIAL_02}
 * - @hlrid{HLRQ_CONS_READ_SERIAL_02}: If a serial port has received no byte, or
 *   a byte with an error, @p read_serial() shall return -1.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_READ_SERIAL_01, LLRQ_CONS_READ_SERIAL_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_READ_SERIAL_01}: If @p data_to_read() returns 0 for
 *   @p port, @p read_serial() shall return -1 without reading @p port.
 *   @traced_from{HLRQ_CONS_READ_SERIAL_02}
 * - @llrid{LLRQ_CONS_READ_SERIAL_02}: If @p data_to_read() returns a value
 *   other than 0 for @p port, and @p{COM_LSR_RFE} is not set in the byte read
 *   with @p inb() from @p{port + COM_LSR} after the byte read from @p port,
 *   @p read_serial() shall return the byte read from @p port.
 *   @traced_from{HLRQ_CONS_READ_SERIAL_01}
 * - @llrid{LLRQ_CONS_READ_SERIAL_03}: If @p data_to_read() returns a value
 *   other than 0 for @p port, and @p{COM_LSR_RFE} is set in the byte read with
 *   @p inb() from @p{port + COM_LSR} after the byte read from @p port,
 *   @p read_serial() shall return -1.
 *   @traced_from{HLRQ_CONS_READ_SERIAL_02}
 *
 * @design
 * 1. If @p{data_to_read(port)} is equal to @p 0:
 *    @llrref{LLRQ_CONS_READ_SERIAL_01}
 *    1. Return @p -1.
 * 2. Set @p data to @p{inb((uint16_t)port)}. @llrref{LLRQ_CONS_READ_SERIAL_02},
 *    @llrref{LLRQ_CONS_READ_SERIAL_03}
 * 3. If @p{(inb((uint16_t)port + COM_LSR) & (uint8_t)COM_LSR_RFE)} is equal to
 *    @p{0U}: @llrref{LLRQ_CONS_READ_SERIAL_02}
 *    1. Return @p data.
 * 4. Return @p -1. @llrref{LLRQ_CONS_READ_SERIAL_03}
 *
 * @calls
 * - data_to_read()
 * - x86_inb()
 */
static int32_t read_serial(int32_t port)
{
	if(data_to_read(port) == 0) {
	   return -1;
	}

   int32_t data;
	data = inb((uint16_t)port); /* COM_RX: register 0 */
	if ( (inb((uint16_t)port + COM_LSR) & (uint8_t)COM_LSR_RFE) == 0U ) {
		return data;
	}
	return -1;
}

/**
 * @funcname iostream_read_common
 *
 * @description
 * Reads the bytes that a serial port has received, up to length, without
 * waiting for more.
 *
 * @params
 * @table
 * @row{port, int32_t, [in] The I/O base address of the serial port.}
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
 * @row{data, int32_t, The byte read, or -1 if there is none}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_READ_COMMON_01}: @p iostream_read_common() shall
 *   read the bytes that a serial port has received, up to a length, without
 *   waiting for more.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_IOSTREAM_READ_COMMON_01,
 *     LLRQ_CONS_IOSTREAM_READ_COMMON_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_READ_COMMON_01}: @p iostream_read_common() shall
 *   call @p read_serial() with @p port and store each result other than -1,
 *   converted to @p char, at the next index of @p s from 0 on, until @p length
 *   results are stored, and return the number of results stored.
 *   @traced_from{HLRQ_CONS_IOSTREAM_READ_COMMON_01}
 * - @llrid{LLRQ_CONS_IOSTREAM_READ_COMMON_02}: If @p read_serial() returns -1,
 *   @p iostream_read_common() shall return the number of results stored before,
 *   without calling @p read_serial() again.
 *   @traced_from{HLRQ_CONS_IOSTREAM_READ_COMMON_01}
 *
 * @design
 * 1. Set @p i to @p 0; then while @p i is not equal to @p length, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_CONS_IOSTREAM_READ_COMMON_01}
 *    1. Call @p read_serial() with the argument @p port, and store the result
 *       in @p data.
 *    2. If @p data is equal to @p -1:
 *       @llrref{LLRQ_CONS_IOSTREAM_READ_COMMON_02}
 *       1. Leave the loop.
 *    3. Set @p{s[i]} to @p{(char)data}.
 * 2. Return @p i. @llrref{LLRQ_CONS_IOSTREAM_READ_COMMON_01},
 *    @llrref{LLRQ_CONS_IOSTREAM_READ_COMMON_02}
 *
 * @calls
 * - read_serial()
 */
static size_t iostream_read_common(int32_t port, char* s, size_t length)
{
   size_t i;

   for(i = 0; i != length; i++)
   {
      int32_t data = read_serial(port);
      if(data == -1) {
         break;
      }

      s[i] = (char)data;
   }

   return i;
}

/**
 * @funcname pok_cons_clear
 *
 * @description
 * Clears the VGA text screen with the current attribute and moves the cursor
 * to the top left corner.
 *
 * @globals
 * @table
 * @row{g_cons, s_cons_t, The cursor position and character attribute}
 * @row{screen_h, const int32_t, The number of rows of the screen}
 * @row{screen_w, const int32_t, The number of columns of the screen}
 * @row{vga_base, char *const, The address of the VGA text buffer}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, int32_t, The row being cleared}
 * @row{j, int32_t, The column being cleared}
 * @row{ptr, char *, The next byte of the text buffer}
 * @row{local_curs, static s_cons_t, Copy of the cursor being updated}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_POK_CONS_CLEAR_01}: @p pok_cons_clear() shall clear the
 *   VGA text screen with the current attribute and put the cursor at the top
 *   left corner.
 *   @traced_from{SRQ_JET_BSP_002}
 *   @traces_to{LLRQ_CONS_POK_CONS_CLEAR_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_POK_CONS_CLEAR_01}: @p pok_cons_clear() shall store 0 and
 *   then @p g_cons.cur_attr in the two bytes of each of the @p screen_h times
 *   @p screen_w cells from @p vga_base on, and set @p row and @p col of
 *   @p g_cons to 0, leaving its @p cur_attr as it is.
 *   @traced_from{HLRQ_CONS_POK_CONS_CLEAR_01}
 *
 * @design
 * 1. Set @p ptr to @p vga_base. @llrref{LLRQ_CONS_POK_CONS_CLEAR_01}
 * 2. Set @p local_curs to @p g_cons. @llrref{LLRQ_CONS_POK_CONS_CLEAR_01}
 * 3. Set @p i to @p 0; then while @p i is less than @p screen_h, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_CONS_POK_CONS_CLEAR_01}
 *    1. Set @p j to @p 0; then while @p j is less than @p screen_w, repeat
 *       (after each pass: increment @p j):
 *       1. Set @p{*ptr} to @p 0.
 *       2. Increment @p ptr.
 *       3. Set @p{*ptr} to @p g_cons.cur_attr.
 *       4. Increment @p ptr.
 * 4. Set @p local_curs.row to @p 0. @llrref{LLRQ_CONS_POK_CONS_CLEAR_01}
 * 5. Set @p local_curs.col to @p 0. @llrref{LLRQ_CONS_POK_CONS_CLEAR_01}
 * 6. Set @p g_cons to @p local_curs. @llrref{LLRQ_CONS_POK_CONS_CLEAR_01}
 *
 * @calls
 * None.
 */
static void pok_cons_clear (void)
{
   int32_t i;
   int32_t j;
   char  *ptr;
   /* local copy of the current cursor position */
   static s_cons_t		local_curs;

   ptr = vga_base;
   local_curs = g_cons;

   for (i = 0 ; i < screen_h ; ++i)
   {
      for (j = 0 ; j < screen_w ; ++j)
      {
         *ptr = 0;
         ++ptr;
         *ptr = g_cons.cur_attr;
         ++ptr;
      }
   }

   local_curs.row = 0;
   local_curs.col = 0;

   g_cons = local_curs; /* reset the global cursor to the new position */
}

/**
 * @funcname pok_write_vga
 *
 * @description
 * Writes one character at the cursor of the VGA text screen and moves the
 * cursor; carriage return, line feed and tab move it only. When the cursor
 * goes below the last row, the screen scrolls up by one row.
 *
 * @params
 * @table
 * @row{c, const char, [in] The character to write.}
 * @endtable
 *
 * @return TRUE if the screen has scrolled, FALSE otherwise.
 *
 * @globals
 * @table
 * @row{g_cons, s_cons_t, The cursor position and character attribute}
 * @row{screen_h, const int32_t, The number of rows of the screen}
 * @row{screen_w, const int32_t, The number of columns of the screen}
 * @row{vga_base, char *const, The address of the VGA text buffer}
 * @endtable
 *
 * @locals
 * @table
 * @row{tab_size, static const int32_t, The distance between tab stops}
 * @row{ptr, char *, The cell of the text buffer at the cursor}
 * @row{local_curs, static s_cons_t, Copy of the cursor being updated}
 * @row{i, int32_t, The column of the last row being cleared}
 * @row{row_bytes, const size_t, The size of one row of the text buffer}
 * @row{scrolled, pok_bool_t, Whether the screen has scrolled}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_POK_WRITE_VGA_01}: @p pok_write_vga() shall write a
 *   character at the cursor of the VGA text screen and move the cursor,
 *   scrolling the screen up by a line below the last row.
 *   @traced_from{SRQ_JET_BSP_002, SRQ_JET_CONS_003}
 *   @traces_to{LLRQ_CONS_POK_WRITE_VGA_04, LLRQ_CONS_POK_WRITE_VGA_05,
 *     LLRQ_CONS_POK_WRITE_VGA_06}
 * - @hlrid{HLRQ_CONS_POK_WRITE_VGA_02}: @p pok_write_vga() shall move the
 *   cursor for a carriage return, a line feed and a tab, without writing them
 *   to the screen.
 *   @traced_from{SRQ_JET_BSP_002, SRQ_JET_CONS_003}
 *   @traces_to{LLRQ_CONS_POK_WRITE_VGA_01, LLRQ_CONS_POK_WRITE_VGA_02,
 *     LLRQ_CONS_POK_WRITE_VGA_03, LLRQ_CONS_POK_WRITE_VGA_05,
 *     LLRQ_CONS_POK_WRITE_VGA_06}
 * - @hlrid{HLRQ_CONS_POK_WRITE_VGA_03}: If the screen has scrolled,
 *   @p pok_write_vga() shall return true.
 *   @traced_from{SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_POK_WRITE_VGA_07}
 * - @hlrid{HLRQ_CONS_POK_WRITE_VGA_04}: If the screen has not scrolled,
 *   @p pok_write_vga() shall return false.
 *   @traced_from{SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_POK_WRITE_VGA_08}
 *
 * @llr
 * - @llrid{LLRQ_CONS_POK_WRITE_VGA_01}: If @p c is @p{'\r'}, @p pok_write_vga()
 *   shall set the column of the cursor (@p col of @p g_cons) to 0.
 *   @traced_from{HLRQ_CONS_POK_WRITE_VGA_02}
 * - @llrid{LLRQ_CONS_POK_WRITE_VGA_02}: If @p c is @p{'\n'}, @p pok_write_vga()
 *   shall set the column of the cursor to 0 and increment its row (@p row of
 *   @p g_cons).
 *   @traced_from{HLRQ_CONS_POK_WRITE_VGA_02}
 * - @llrid{LLRQ_CONS_POK_WRITE_VGA_03}: If @p c is @p{'\t'}, @p pok_write_vga()
 *   shall add to the column of the cursor 8 minus the column modulo 8.
 *   @traced_from{HLRQ_CONS_POK_WRITE_VGA_02}
 * - @llrid{LLRQ_CONS_POK_WRITE_VGA_04}: If @p c is none of @p{'\r'}, @p{'\n'}
 *   and @p{'\t'}, @p pok_write_vga() shall store @p c and then @p cur_attr of
 *   @p g_cons in the two bytes of the cell of the cursor (at @p vga_base plus 2
 *   times @p screen_w times the row, plus 2 times the column), and increment
 *   the column.
 *   @traced_from{HLRQ_CONS_POK_WRITE_VGA_01}
 * - @llrid{LLRQ_CONS_POK_WRITE_VGA_05}: If and only if the column is then
 *   @p screen_w or more, @p pok_write_vga() shall set the column to 0 and
 *   increment the row.
 *   @traced_from{HLRQ_CONS_POK_WRITE_VGA_01, HLRQ_CONS_POK_WRITE_VGA_02}
 * - @llrid{LLRQ_CONS_POK_WRITE_VGA_06}: If and only if the row is then
 *   @p screen_h or more, @p pok_write_vga() shall call @p memmove() once to
 *   move the rows 1 to @p screen_h minus 1 of the screen to its start, store 0
 *   and @p cur_attr in the two bytes of each of the @p screen_w cells of the
 *   last row, and set the row to @p screen_h minus 1.
 *   @traced_from{HLRQ_CONS_POK_WRITE_VGA_01, HLRQ_CONS_POK_WRITE_VGA_02}
 * - @llrid{LLRQ_CONS_POK_WRITE_VGA_07}: If the row was @p screen_h or more
 *   there, @p pok_write_vga() shall return @p{TRUE}.
 *   @traced_from{HLRQ_CONS_POK_WRITE_VGA_03}
 * - @llrid{LLRQ_CONS_POK_WRITE_VGA_08}: If the row was less than @p screen_h
 *   there, @p pok_write_vga() shall return @p{FALSE}.
 *   @traced_from{HLRQ_CONS_POK_WRITE_VGA_04}
 *
 * @design
 * 1. Set @p scrolled to @p{FALSE}. @llrref{LLRQ_CONS_POK_WRITE_VGA_08}
 * 2. Set @p local_curs to @p g_cons. @llrref{LLRQ_CONS_POK_WRITE_VGA_01},
 *    @llrref{LLRQ_CONS_POK_WRITE_VGA_02}, @llrref{LLRQ_CONS_POK_WRITE_VGA_03},
 *    @llrref{LLRQ_CONS_POK_WRITE_VGA_04}, @llrref{LLRQ_CONS_POK_WRITE_VGA_05},
 *    @llrref{LLRQ_CONS_POK_WRITE_VGA_06}
 * 3. If @p c is equal to @p{'\r'}: @llrref{LLRQ_CONS_POK_WRITE_VGA_01}
 *    1. Set @p local_curs.col to @p 0.
 * 4. If @p c is equal to @p{'\n'}: @llrref{LLRQ_CONS_POK_WRITE_VGA_02}
 *    1. Set @p local_curs.col to @p 0.
 *    2. Increment @p local_curs.row.
 * 5. If @p c is equal to @p{'\t'}: @llrref{LLRQ_CONS_POK_WRITE_VGA_03}
 *    1. Add @p{tab_size - (local_curs.col % tab_size)} to @p local_curs.col.
 * 6. If @p c is not equal to @p{'\r'} and @p c is not equal to @p{'\n'} and
 *    @p c is not equal to @p{'\t'}: @llrref{LLRQ_CONS_POK_WRITE_VGA_04}
 *    1. Set @p ptr to
 *       @p{vga_base + (2 * screen_w * local_curs.row) + (2 * local_curs.col)}.
 *    2. Increment @p local_curs.col.
 *    3. Set @p{*ptr} to @p c.
 *    4. Increment @p ptr.
 *    5. Set @p{*ptr} to @p local_curs.cur_attr.
 * 7. If @p local_curs.col is greater than or equal to @p{screen_w}:
 *    @llrref{LLRQ_CONS_POK_WRITE_VGA_05}
 *    1. Set @p local_curs.col to @p 0.
 *    2. Increment @p local_curs.row.
 * 8. If @p local_curs.row is greater than or equal to @p{screen_h}:
 *    @llrref{LLRQ_CONS_POK_WRITE_VGA_06}, @llrref{LLRQ_CONS_POK_WRITE_VGA_07}
 *    1. Set @p row_bytes to @p{(size_t) screen_w * 2U}.
 *    2. Call @p memmove() with the arguments @p vga_base,
 *       @p{vga_base + row_bytes} and @p{row_bytes * ((size_t) screen_h - 1U)}.
 *    3. Set @p i to @p 0; then while @p i is less than @p screen_w, repeat
 *       (after each pass: increment @p i):
 *       1. Set @p{*(vga_base + (2 * screen_w * (screen_h - 1)) + (2 * i))} to
 *          @p 0.
 *       2. Set @p{*(vga_base + (2 * screen_w * (screen_h - 1)) + (2 * i) + 1)}
 *          to @p local_curs.cur_attr.
 *    4. Set @p local_curs.row to @p{screen_h - 1}.
 *    5. Set @p scrolled to @p{TRUE}. @llrref{LLRQ_CONS_POK_WRITE_VGA_07}
 * 9. Set @p g_cons to @p local_curs. @llrref{LLRQ_CONS_POK_WRITE_VGA_01},
 *    @llrref{LLRQ_CONS_POK_WRITE_VGA_02}, @llrref{LLRQ_CONS_POK_WRITE_VGA_03},
 *    @llrref{LLRQ_CONS_POK_WRITE_VGA_04}, @llrref{LLRQ_CONS_POK_WRITE_VGA_05},
 *    @llrref{LLRQ_CONS_POK_WRITE_VGA_06}
 * 10. Return @p scrolled. @llrref{LLRQ_CONS_POK_WRITE_VGA_07},
 *     @llrref{LLRQ_CONS_POK_WRITE_VGA_08}
 *
 * @calls
 * - memmove()
 */
static pok_bool_t pok_write_vga (const char c)
{
   static const int32_t tab_size = 8;

   char*                ptr;
   static s_cons_t local_curs; /* Local copy of the curent cursor position */
   int32_t              i;
   pok_bool_t           scrolled = FALSE;

   local_curs = g_cons;

   if (c == '\r')
   {
      local_curs.col = 0;
   }

   if (c == '\n')
   {
      local_curs.col = 0;
      ++local_curs.row;
   }

   if (c == '\t')
   {
      local_curs.col += tab_size - (local_curs.col % tab_size);
   }

   if ((c != '\r') && (c != '\n') && (c != '\t'))
   {
      ptr = vga_base + (2 * screen_w * local_curs.row) + (2 * local_curs.col);
      local_curs.col++;
      *ptr = c;
      ++ptr;
      *ptr = local_curs.cur_attr;
   }

   if (local_curs.col >= screen_w)
   {
      local_curs.col = 0;
      ++local_curs.row;
   }

   if (local_curs.row >= screen_h)
   {
      // Rows 1..h-1 move up to rows 0..h-2: the areas overlap.
      const size_t row_bytes = (size_t) screen_w * 2U;

      (void) memmove (vga_base, vga_base + row_bytes,
                      row_bytes * ((size_t) screen_h - 1U));
      for (i = 0; i < screen_w; ++i)
      {
         *(vga_base + (2 * screen_w * (screen_h - 1)) + (2 * i)) = 0;
         *(vga_base + (2 * screen_w * (screen_h - 1)) + (2 * i) + 1) =
             local_curs.cur_attr;
      }
      local_curs.row = screen_h - 1;
      scrolled = TRUE;
   }

   // Reset the global cursor to the new position
   g_cons = local_curs;
   return scrolled;
}

/**
 * @funcname iostream_write_common
 *
 * @description
 * Gives a serial port the next bytes of a text, without waiting: none if its
 * transmit FIFO isn't empty, or else as many as the FIFO has room for. A line
 * feed is sent as a carriage return and a line feed. The bytes also go to the
 * VGA screen; after a byte that scrolls the screen, which takes long, the
 * function takes no more.
 *
 * @params
 * @table
 * @row{port, int32_t, [in] The I/O base address of the serial port.}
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
 * @row{room, uint32_t, How many bytes the FIFO still takes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_WRITE_COMMON_01}: If the serial port can take
 *   bytes, @p iostream_write_common() shall write the first bytes of the text
 *   to it, each line feed as a carriage return and a line feed, and to the VGA
 *   screen, at most 16 on the line and none after the screen has scrolled, and
 *   return the number of bytes of the text that it has written.
 *   @traced_from{SRQ_JET_CONS_003, SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_IOSTREAM_WRITE_COMMON_01,
 *     LLRQ_CONS_IOSTREAM_WRITE_COMMON_02, LLRQ_CONS_IOSTREAM_WRITE_COMMON_03,
 *     LLRQ_CONS_IOSTREAM_WRITE_COMMON_05}
 * - @hlrid{HLRQ_CONS_IOSTREAM_WRITE_COMMON_02}: If the serial port can take no
 *   byte, @p iostream_write_common() shall return 0 without waiting.
 *   @traced_from{SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_IOSTREAM_WRITE_COMMON_04}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_COMMON_01}: If @p is_transmit_empty()
 *   returns true for @p port, @p iostream_write_common() shall write bytes to
 *   @p port with @p outb() until it has written @p{COM_FIFO_SIZE} or has taken
 *   all @p length bytes of @p s, and return the number of the bytes taken.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_COMMON_01}
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_COMMON_02}: If the next byte of @p s is
 *   @p{'\n'} and @p cr_sent is false, @p iostream_write_common() shall write
 *   @p{'\r'} and set @p cr_sent to @p{TRUE}, without taking the byte.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_COMMON_01}
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_COMMON_03}: If the next byte of @p s is not
 *   @p{'\n'}, or @p cr_sent is true, @p iostream_write_common() shall write the
 *   byte, set @p cr_sent to @p{FALSE}, call @p pok_write_vga() once with the
 *   byte, and take it.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_COMMON_01}
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_COMMON_04}: If @p is_transmit_empty()
 *   returns false for @p port, @p iostream_write_common() shall return 0
 *   without calling @p outb() or @p pok_write_vga().
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_COMMON_02}
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_COMMON_05}: If @p pok_write_vga() returns
 *   true, @p iostream_write_common() shall write no byte after this one.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_COMMON_01}
 *
 * @design
 * 1. Set @p written to @p{0U}. @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_01},
 *    @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_04}
 * 2. Set @p room to @p{0U}. @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_04}
 * 3. If @p{is_transmit_empty(port)} is true:
 *    @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_01},
 *    @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_04}
 *    1. Set @p room to @p{COM_FIFO_SIZE}.
 * 4. While @p written is less than @p length and @p room is greater than
 *    @p{0U}: @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_01},
 *    @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_04}
 *    1. Decrement @p room. @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_01}
 *    2. If @p{s[written]} is equal to @p{'\n'} and @p cr_sent is false:
 *       @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_02}
 *       1. Use the macro @p{outb(port, '\r')}.
 *       2. Set @p cr_sent to @p{TRUE}.
 *    3. Otherwise: @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_03}
 *       1. Use the macro @p{outb(port, s[written])}.
 *       2. Set @p cr_sent to @p{FALSE}.
 *       3. If @p{pok_write_vga(s[written])} is true:
 *          @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_03},
 *          @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_05}
 *          1. Set @p room to @p{0U}.
 *             @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_05}
 *       4. Increment @p written.
 * 5. Return @p written. @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_01},
 *    @llrref{LLRQ_CONS_IOSTREAM_WRITE_COMMON_04}
 *
 * @calls
 * - is_transmit_empty()
 * - x86_outb()
 * - pok_write_vga()
 */
static size_t iostream_write_common (int32_t port, const char *s, size_t length)
{
    // Whether the carriage return of the next line feed is sent already.
    static pok_bool_t cr_sent = FALSE;
    size_t written = 0U;
    uint32_t room = 0U;

    if (is_transmit_empty(port)) {
        room = COM_FIFO_SIZE;
    }
    while ((written < length) && (room > 0U)) {
        room--;
        if ((s[written] == '\n') && !cr_sent) {
            outb(port, '\r');
            cr_sent = TRUE;
        } else {
            outb(port, s[written]);
            cr_sent = FALSE;
            if (pok_write_vga(s[written])) {
                room = 0U; // Scrolling takes long: once is enough.
            }
            written++;
        }
    }
    return written;
}

/**
 * @funcname iostream_init_common
 *
 * @description
 * Initializes the VGA screen and a serial port: 38400 baud, 8 data bits, no
 * parity, one stop bit, FIFOs enabled.
 *
 * @params
 * @table
 * @row{port, int32_t, [in] The I/O base address of the serial port.}
 * @endtable
 *
 * @globals
 * @table
 * @row{g_cons, s_cons_t, The cursor position and character attribute}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_INIT_COMMON_01}: @p iostream_init_common() shall
 *   clear the VGA screen and set up a serial port at 38400 baud, 8 data bits,
 *   no parity, one stop bit, with its FIFOs and no interrupts.
 *   @traced_from{SRQ_JET_BSP_002, SRQ_JET_BOOT_003}
 *   @traces_to{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}: @p iostream_init_common() shall
 *   call @p pok_cons_clear() once, set @p g_cons.cur_attr to @p{0x07}, and then
 *   write with @p outb(), in this order, @p{0x00} to @p{port + 1}, @p{0x80} to
 *   @p{port + 3}, @p{0x03} to @p port, @p{0x00} to @p{port + 1}, @p{0x03} to
 *   @p{port + 3}, @p{0xC7} to @p{port + 2} and @p{0x0B} to @p{port + 4}.
 *   @traced_from{HLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 *
 * @design
 * 1. Call @p pok_cons_clear(). @llrref{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 * 2. Set @p g_cons.cur_attr to @p{(char) 0x07U}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 * 3. Use the macro @p{outb((uint16_t)port + 1U, 0x00)}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 * 4. Use the macro @p{outb((uint16_t)port + 3U, 0x80)}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 * 5. Use the macro @p{outb((uint16_t)port, 0x03)}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 * 6. Use the macro @p{outb((uint16_t)port + 1U, 0x00)}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 * 7. Use the macro @p{outb((uint16_t)port + 3U, 0x03)}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 * 8. Use the macro @p{outb((uint16_t)port + 2U, 0xC7)}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 * 9. Use the macro @p{outb((uint16_t)port + 4U, 0x0B)}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_COMMON_01}
 *
 * @calls
 * - pok_cons_clear()
 * - x86_outb()
 */
static void iostream_init_common (int32_t port)
{
   /* Init VGA screen */
   pok_cons_clear ();
   g_cons.cur_attr = (char) 0x07U; // Light grey on black.
   /* To be fixed : init serial */
   outb((uint16_t)port + 1U, 0x00);    // Disable all interrupts
   outb((uint16_t)port + 3U, 0x80);    // Enable DLAB (set baud rate divisor)
   outb((uint16_t)port, 0x03);    // Set divisor to 3 (lo byte) 38400 baud
   outb((uint16_t)port + 1U, 0x00);    //                  (hi byte)
   outb((uint16_t)port + 3U, 0x03);    // 8 bits, no parity, one stop bit
   // Enable FIFO, clear them, with 14-byte threshold
   outb((uint16_t)port + 2U, 0xC7);
   outb((uint16_t)port + 4U, 0x0B);    // IRQs enabled, RTS/DSR set
}

/**
 * @funcname iostream_read_main
 *
 * @description
 * The read operation of the main stream: reads from the first serial port.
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
 * - @hlrid{HLRQ_CONS_IOSTREAM_READ_MAIN_01}: @p iostream_read_main() shall read
 *   the main console from the first serial port.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_IOSTREAM_READ_MAIN_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_READ_MAIN_01}: @p iostream_read_main() shall
 *   return the result of @p iostream_read_common() for @p{COM0}, @p s and
 *   @p length.
 *   @traced_from{HLRQ_CONS_IOSTREAM_READ_MAIN_01}
 *
 * @design
 * 1. Call @p iostream_read_common() with the arguments @p{COM0}, @p s and
 *    @p length, and return its result. @llrref{LLRQ_CONS_IOSTREAM_READ_MAIN_01}
 *
 * @calls
 * - iostream_read_common()
 */
static size_t iostream_read_main(char* s, size_t length)
{
    return iostream_read_common(COM0, s, length);
}
/**
 * @funcname iostream_write_main
 *
 * @description
 * The write operation of the main stream: writes to the first serial port
 * and the VGA screen what the port takes without waiting.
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
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_WRITE_MAIN_01}: @p iostream_write_main() shall
 *   write the main console to the first serial port and the VGA screen, without
 *   waiting, and return the number of bytes written.
 *   @traced_from{SRQ_JET_CONS_012, SRQ_JET_CONS_003}
 *   @traces_to{LLRQ_CONS_IOSTREAM_WRITE_MAIN_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_MAIN_01}: @p iostream_write_main() shall
 *   return the result of @p iostream_write_common() for @p{COM0}, @p s and
 *   @p length.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_MAIN_01}
 *
 * @design
 * 1. Call @p iostream_write_common() with the arguments @p{COM0}, @p s and
 *    @p length, and return its result.
 *    @llrref{LLRQ_CONS_IOSTREAM_WRITE_MAIN_01}
 *
 * @calls
 * - iostream_write_common()
 */
static size_t iostream_write_main(const char* s, size_t length)
{
   return iostream_write_common(COM0, s, length);
}
/**
 * @funcname iostream_init_main
 *
 * @description
 * The init operation of the main stream: initializes the screen and the
 * first serial port.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_INIT_MAIN_01}: @p iostream_init_main() shall
 *   initialize the screen and the first serial port for the main console.
 *   @traced_from{SRQ_JET_BOOT_003}
 *   @traces_to{LLRQ_CONS_IOSTREAM_INIT_MAIN_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_INIT_MAIN_01}: @p iostream_init_main() shall call
 *   @p iostream_init_common() once with @p{COM0}.
 *   @traced_from{HLRQ_CONS_IOSTREAM_INIT_MAIN_01}
 *
 * @design
 * 1. Call @p iostream_init_common() with the argument @p{COM0}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_MAIN_01}
 *
 * @calls
 * - iostream_init_common()
 */
static void iostream_init_main(void)
{
   iostream_init_common(COM0);
}

static jet_iostream_t x86_stream_main =
{
    .write = &iostream_write_main,
    .read = &iostream_read_main,
    .init = &iostream_init_main
};


/**
 * @funcname iostream_read_debug
 *
 * @description
 * The read operation of the debug stream (the GDB server): reads from the
 * second serial port.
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
 * - @hlrid{HLRQ_CONS_IOSTREAM_READ_DEBUG_01}: @p iostream_read_debug() shall
 *   read the debug console from the second serial port.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_IOSTREAM_READ_DEBUG_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_READ_DEBUG_01}: @p iostream_read_debug() shall
 *   return the result of @p iostream_read_common() for @p{COM1}, @p s and
 *   @p length.
 *   @traced_from{HLRQ_CONS_IOSTREAM_READ_DEBUG_01}
 *
 * @design
 * 1. Call @p iostream_read_common() with the arguments @p{COM1}, @p s and
 *    @p length, and return its result.
 *    @llrref{LLRQ_CONS_IOSTREAM_READ_DEBUG_01}
 *
 * @calls
 * - iostream_read_common()
 */
static size_t iostream_read_debug(char* s, size_t length)
{
    return iostream_read_common(COM1, s, length);
}
/**
 * @funcname iostream_write_debug
 *
 * @description
 * The write operation of the debug stream (the GDB server): writes the bytes
 * to the second serial port unchanged, because the GDB protocol needs them
 * so, and not on the screen.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes to write.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return length.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the byte being written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_WRITE_DEBUG_01}: @p iostream_write_debug() shall
 *   write the bytes of the debug console to the second serial port unchanged,
 *   and not to the screen, and return their number.
 *   @traced_from{SRQ_JET_CONS_007}
 *   @traces_to{LLRQ_CONS_IOSTREAM_WRITE_DEBUG_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_DEBUG_01}: @p iostream_write_debug() shall
 *   call @p write_serial() with @p{COM1} and each of the @p length bytes of
 *   @p s, in their order, and return @p length.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_DEBUG_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p length, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_CONS_IOSTREAM_WRITE_DEBUG_01}
 *    1. Call @p write_serial() with the arguments @p{COM1} and @p{s[i]}.
 * 2. Return @p length. @llrref{LLRQ_CONS_IOSTREAM_WRITE_DEBUG_01}
 *
 * @calls
 * - write_serial()
 */
static size_t iostream_write_debug(const char* s, size_t length)
{
   for (size_t i = 0U; i < length; i++) {
      write_serial(COM1, s[i]);
   }

   return length;
}
/**
 * @funcname iostream_init_debug
 *
 * @description
 * The init operation of the debug stream: initializes the screen and the
 * second serial port.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_INIT_DEBUG_01}: @p iostream_init_debug() shall
 *   initialize the screen and the second serial port for the debug console.
 *   @traced_from{SRQ_JET_BOOT_003}
 *   @traces_to{LLRQ_CONS_IOSTREAM_INIT_DEBUG_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_INIT_DEBUG_01}: @p iostream_init_debug() shall
 *   call @p iostream_init_common() once with @p{COM1}.
 *   @traced_from{HLRQ_CONS_IOSTREAM_INIT_DEBUG_01}
 *
 * @design
 * 1. Call @p iostream_init_common() with the argument @p{COM1}.
 *    @llrref{LLRQ_CONS_IOSTREAM_INIT_DEBUG_01}
 *
 * @calls
 * - iostream_init_common()
 */
static void iostream_init_debug(void)
{
   iostream_init_common(COM1);
}

static jet_iostream_t x86_stream_debug =
{
    .write = &iostream_write_debug,
    .read = &iostream_read_debug,
    .init = &iostream_init_debug
};

jet_iostream_t* ja_stream_default_read = &x86_stream_main;
jet_iostream_t* ja_stream_default_write = &x86_stream_main;
jet_iostream_t* ja_stream_default_read_debug = &x86_stream_debug;
jet_iostream_t* ja_stream_default_write_debug = &x86_stream_debug;

#else

jet_iostream_t* ja_stream_default_read = NULL;
jet_iostream_t* ja_stream_default_write = NULL;
jet_iostream_t* ja_stream_default_read_debug = NULL;
jet_iostream_t* ja_stream_default_write_debug = NULL;

#endif
