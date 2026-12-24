/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * discarded results are cast to void; internal linkage for file-local
 * definitions; a read character is stored as 0..255 so that it can't look
 * like the -1 "nothing read" marker.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: unused
 * parameters of the null stream are cast to void; deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: jet_console_t, jet_iostream_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: read_serial_0() and
 * read_serial_1() test whether data_to_read_0() and data_to_read_1() found a
 * character (they return 0 or 1), instead of comparing their result with -1,
 * which was always true; the result is unchanged.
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
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed:
 * the results of the kernel's services are EOK and the error numbers of POSIX
 * (<errno.h>) instead of the POK_ERRNO_* codes, and their type is int32_t
 * instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators.
 */

/**
 * @file
 * The kernel's consoles: the main console and the debug console (the GDB
 * server's), each a read and a write stream that the board provides (or a
 * null stream), and the old serial helpers built on them.
 */

#include <config.h>

#if defined (POK_NEEDS_CONSOLE) || defined (POK_NEEDS_DEBUG) || defined (POK_NEEDS_INSTRUMENTATION) || defined (POK_NEEDS_COVERAGE_INFOS)

#include <errno.h>
#include <cons.h>
#include <core/uaccess.h>
#include <asp/entries.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
 * helpers return the kernel address of user memory as a pointer to void,
 * which is converted to the type of the object the user passed.
 * MISRA C:2025 Rule 18.4 deviation (this file): the part of the string not
 * written yet starts after the bytes already written.
 */

/**
 * @funcname iostream_init
 *
 * @description
 * Initializes a stream, if it has an init operation.
 *
 * @params
 * @table
 * @row{stream, jet_iostream_t *, [in] The stream.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_INIT_01}: @p iostream_init() shall initialize a
 *   stream of a console if the stream has an initialization operation, and do
 *   nothing otherwise.
 *   @traced_from{SRQ_JET_CONS_006}
 *   @traces_to{LLRQ_CONS_IOSTREAM_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_INIT_01}: If and only if @p init of @p stream is
 *   not NULL, @p iostream_init() shall call it once.
 *   @traced_from{HLRQ_CONS_IOSTREAM_INIT_01}
 *
 * @design
 * 1. If @p{stream->init} is not NULL: @llrref{LLRQ_CONS_IOSTREAM_INIT_01}
 *    1. Call the function @p{stream->init}.
 *
 * @calls
 * - @p{stream->init()} (indirect)
 */
static void iostream_init(jet_iostream_t* stream)
{
   if(stream->init != NULL) {
      stream->init();
   }
}

/**
 * @funcname iostream_write_null
 *
 * @description
 * The write operation of the null stream: drops the bytes.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes (not used).}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return length: every byte counts as written.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_WRITE_NULL_01}: @p iostream_write_null() shall
 *   drop the bytes written to a console that the board does not provide and
 *   return their number, counting them all as written.
 *   @traced_from{SRQ_JET_CONS_006}
 *   @traces_to{LLRQ_CONS_IOSTREAM_WRITE_NULL_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_WRITE_NULL_01}: @p iostream_write_null() shall
 *   return @p length without accessing the bytes.
 *   @traced_from{HLRQ_CONS_IOSTREAM_WRITE_NULL_01}
 *
 * @design
 * 1. Return @p length. @llrref{LLRQ_CONS_IOSTREAM_WRITE_NULL_01}
 *
 * @calls
 * None.
 */
static size_t iostream_write_null(const char* s, size_t length)
{
   (void) s;
   return length;
}

/**
 * @funcname iostream_read_null
 *
 * @description
 * The read operation of the null stream: nothing comes.
 *
 * @params
 * @table
 * @row{s, char *, [out] Where the bytes would go (not used).}
 * @row{length, size_t, [in] The maximum number of bytes (not used).}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_READ_NULL_01}: @p iostream_read_null() shall give
 *   no input from a console that the board does not provide and return @p 0.
 *   @traced_from{SRQ_JET_CONS_006}
 *   @traces_to{LLRQ_CONS_IOSTREAM_READ_NULL_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_READ_NULL_01}: @p iostream_read_null() shall
 *   return @p 0 without accessing the buffer.
 *   @traced_from{HLRQ_CONS_IOSTREAM_READ_NULL_01}
 *
 * @design
 * 1. Return @p 0. @llrref{LLRQ_CONS_IOSTREAM_READ_NULL_01}
 *
 * @calls
 * None.
 */
static size_t iostream_read_null(char* s, size_t length)
{
   (void) s;
   (void) length;
   return 0;
}

jet_iostream_t jet_stream_null =
{
   .write = &iostream_write_null,
   .read = &iostream_read_null
};

jet_console_t jet_console_main;
jet_console_t jet_console_debug;

/**
 * @funcname iostream_get_default
 *
 * @description
 * Returns the stream that the board provides, or the null stream if it provides
 * none.
 *
 * @params
 * @table
 * @row{arch_default, jet_iostream_t *, [in] The board's stream, or NULL.}
 * @endtable
 *
 * @return The stream to use.
 *
 * @globals
 * @table
 * @row{jet_stream_null, jet_iostream_t, The null stream}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_IOSTREAM_GET_DEFAULT_01}: If the board provides a stream
 *   for a console, @p iostream_get_default() shall return that stream.
 *   @traced_from{SRQ_JET_CONS_006, SRQ_JET_BSP_001}
 *   @traces_to{LLRQ_CONS_IOSTREAM_GET_DEFAULT_01}
 * - @hlrid{HLRQ_CONS_IOSTREAM_GET_DEFAULT_02}: If the board provides no stream
 *   for a console, @p iostream_get_default() shall return the null stream.
 *   @traced_from{SRQ_JET_CONS_006, SRQ_JET_BSP_001}
 *   @traces_to{LLRQ_CONS_IOSTREAM_GET_DEFAULT_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_IOSTREAM_GET_DEFAULT_01}: If @p arch_default is not NULL,
 *   @p iostream_get_default() shall return @p arch_default.
 *   @traced_from{HLRQ_CONS_IOSTREAM_GET_DEFAULT_01}
 * - @llrid{LLRQ_CONS_IOSTREAM_GET_DEFAULT_02}: If @p arch_default is NULL,
 *   @p iostream_get_default() shall return the address of @p jet_stream_null.
 *   @traced_from{HLRQ_CONS_IOSTREAM_GET_DEFAULT_02}
 *
 * @design
 * 1. If @p arch_default is not NULL: @llrref{LLRQ_CONS_IOSTREAM_GET_DEFAULT_01}
 *    1. Return @p arch_default.
 * 2. Otherwise: @llrref{LLRQ_CONS_IOSTREAM_GET_DEFAULT_02}
 *    1. Return the address of @p jet_stream_null.
 *
 * @calls
 * None.
 */
static jet_iostream_t* iostream_get_default(jet_iostream_t* arch_default)
{
   if(arch_default != NULL) {
      return arch_default;
   } else {
      return &jet_stream_null;
   }
}

/**
 * @funcname jet_console_init_all
 *
 * @description
 * Sets up the main and debug consoles with the board's streams and initializes
 * the streams. Called by the board at boot.
 *
 * @globals
 * @table
 * @row{ja_stream_default_read, jet_iostream_t *, The board's main read stream}
 * @row{ja_stream_default_read_debug, jet_iostream_t *, The board's debug read
 *   stream}
 * @row{ja_stream_default_write, jet_iostream_t *, The board's main write
 *   stream}
 * @row{ja_stream_default_write_debug, jet_iostream_t *, The board's debug write
 *   stream}
 * @row{jet_console_debug, jet_console_t, The debug console}
 * @row{jet_console_main, jet_console_t, The main console}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_INIT_ALL_01}: @p jet_console_init_all() shall
 *   connect the main and the debug console to the read and write streams of the
 *   board (or the null stream) and initialize the four streams.
 *   @traced_from{SRQ_JET_BOOT_003, SRQ_JET_BSP_001}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}: @p jet_console_init_all() shall
 *   set the read and write streams of @p jet_console_main and
 *   @p jet_console_debug to what @p iostream_get_default() gives for the
 *   board's default streams, then call @p iostream_init() for each of the four.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 *
 * @design
 * 1. Call @p iostream_get_default() with the argument
 *    @p ja_stream_default_read, and store the result in
 *    @p jet_console_main.read_stream.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 * 2. Call @p iostream_get_default() with the argument
 *    @p ja_stream_default_write, and store the result in
 *    @p jet_console_main.write_stream.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 * 3. Call @p iostream_get_default() with the argument
 *    @p ja_stream_default_read_debug, and store the result in
 *    @p jet_console_debug.read_stream.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 * 4. Call @p iostream_get_default() with the argument
 *    @p ja_stream_default_write_debug, and store the result in
 *    @p jet_console_debug.write_stream.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 * 5. Call @p iostream_init() with the argument @p jet_console_main.read_stream.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 * 6. Call @p iostream_init() with the argument
 *    @p jet_console_main.write_stream.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 * 7. Call @p iostream_init() with the argument
 *    @p jet_console_debug.read_stream.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 * 8. Call @p iostream_init() with the argument
 *    @p jet_console_debug.write_stream.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_INIT_ALL_01}
 *
 * @calls
 * - iostream_get_default()
 * - iostream_init()
 */
void jet_console_init_all(void)
{
   jet_console_main.read_stream = iostream_get_default(ja_stream_default_read);
   jet_console_main.write_stream = iostream_get_default(ja_stream_default_write);
   jet_console_debug.read_stream = iostream_get_default(ja_stream_default_read_debug);
   jet_console_debug.write_stream = iostream_get_default(ja_stream_default_write_debug);

   iostream_init(jet_console_main.read_stream);
   iostream_init(jet_console_main.write_stream);
   iostream_init(jet_console_debug.read_stream);
   iostream_init(jet_console_debug.write_stream);
}

/**
 * @funcname jet_console_read_common
 *
 * @description
 * Reads from a console what has arrived, up to a length, without waiting for
 * more.
 *
 * @params
 * @table
 * @row{console, jet_console_t *, [in] The console.}
 * @row{s, char *, [out] Where the bytes are stored.}
 * @row{length, size_t, [in] The maximum number of bytes.}
 * @endtable
 *
 * @return The number of bytes read.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bytes, size_t, The number of bytes of one read}
 * @row{length_rest, size_t, The number of bytes still wanted}
 * @row{res, size_t, The number of bytes read so far}
 * @row{s_rest, char *, Where the next bytes go}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_READ_COMMON_01}: @p jet_console_read_common()
 *   shall read from a console the bytes that have arrived, up to a given
 *   length, without waiting for more, and give their number.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01,
 *     LLRQ_CONS_JET_CONSOLE_READ_COMMON_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01}: @p jet_console_read_common()
 *   shall call the function @p read of @p read_stream of @p console with the
 *   rest of the buffer @p s and the rest of @p length, while the rest of
 *   @p length is greater than 0, and return the total of the bytes that it
 *   gives.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_READ_COMMON_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_READ_COMMON_02}: If the function @p read gives
 *   0 bytes, @p jet_console_read_common() shall return the total without
 *   calling it again.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_READ_COMMON_01}
 *
 * @design
 * 1. Set @p res to @p 0. @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_02}
 * 2. Set @p length_rest to @p length.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_02}
 * 3. Set @p s_rest to @p s. @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_02}
 * 4. While @p length_rest is greater than @p{0U}:
 *    @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_02}
 *    1. Call the function @p{console->read_stream->read} with the arguments
 *       @p s_rest and @p length_rest, and store the result in @p bytes.
 *    2. If @p bytes is equal to @p{0U}:
 *       @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_02}
 *       1. Leave the loop.
 *    3. Add @p bytes to @p res. @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01}
 *    4. Subtract @p bytes from @p length_rest.
 *       @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01}
 *    5. Add @p bytes to @p s_rest.
 *       @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01}
 * 5. Return @p res. @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_READ_COMMON_02}
 *
 * @calls
 * - @p{console->read_stream->read()} (indirect)
 */
static size_t jet_console_read_common(jet_console_t* console, char* s,
    size_t length)
{
   size_t res = 0;
   size_t length_rest = length;
   char* s_rest = s;

   while(length_rest > 0U)
   {
      size_t bytes = console->read_stream->read(s_rest, length_rest);
      if(bytes == 0U) {
         break;
      }

      res += bytes;
      length_rest -= bytes;
      s_rest += bytes;
   }

   return res;
}
/**
 * @funcname jet_console_read
 *
 * @description
 * Reads from the main console what has arrived.
 *
 * @params
 * @table
 * @row{s, char *, [out] Where the bytes are stored.}
 * @row{length, size_t, [in] The maximum number of bytes.}
 * @endtable
 *
 * @return The number of bytes read.
 *
 * @globals
 * @table
 * @row{jet_console_main, jet_console_t, The main console}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_READ_01}: @p jet_console_read() shall read the
 *   bytes that have arrived on the main console.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_READ_01}: @p jet_console_read() shall return
 *   the result of @p jet_console_read_common() for @p jet_console_main.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_READ_01}
 *
 * @design
 * 1. Call @p jet_console_read_common() with the arguments the address of
 *    @p jet_console_main, @p s and @p length, and return its result.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_READ_01}
 *
 * @calls
 * - jet_console_read_common()
 */
size_t jet_console_read(char* s, size_t length)
{
   return jet_console_read_common(&jet_console_main, s, length);
}
/**
 * @funcname jet_console_read_debug
 *
 * @description
 * Reads from the debug console (the GDB server's) what has arrived.
 *
 * @params
 * @table
 * @row{s, char *, [out] Where the bytes are stored.}
 * @row{length, size_t, [in] The maximum number of bytes.}
 * @endtable
 *
 * @return The number of bytes read.
 *
 * @globals
 * @table
 * @row{jet_console_debug, jet_console_t, The debug console}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_READ_DEBUG_01}: @p jet_console_read_debug()
 *   shall read the bytes that have arrived on the debug console.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_READ_DEBUG_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_READ_DEBUG_01}: @p jet_console_read_debug()
 *   shall return the result of @p jet_console_read_common() for
 *   @p jet_console_debug.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_READ_DEBUG_01}
 *
 * @design
 * 1. Call @p jet_console_read_common() with the arguments the address of
 *    @p jet_console_debug, @p s and @p length, and return its result.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_READ_DEBUG_01}
 *
 * @calls
 * - jet_console_read_common()
 */
size_t jet_console_read_debug(char* s, size_t length)
{
   return jet_console_read_common(&jet_console_debug, s, length);
}

/**
 * @funcname jet_console_write_common
 *
 * @description
 * Writes bytes to a console, until all are written.
 *
 * @params
 * @table
 * @row{console, jet_console_t *, [in] The console.}
 * @row{s, const char *, [in] The bytes.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return The number of bytes written (length).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bytes, size_t, The number of bytes of one write}
 * @row{length_rest, size_t, The number of bytes left}
 * @row{res, size_t, The number of bytes written so far}
 * @row{s_rest, const char *, The next bytes to write}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_COMMON_01}:
 *   @p jet_console_write_common() shall write all the given bytes to a console
 *   and give their number.
 *   @traced_from{SRQ_JET_CONS_005}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_COMMON_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_COMMON_01}:
 *   @p jet_console_write_common() shall call the write operation of the
 *   console's write stream for the rest of the bytes until all of them are
 *   written, and return the total.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_COMMON_01}
 *
 * @design
 * 1. Set @p res to @p 0. @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_COMMON_01}
 * 2. Set @p length_rest to @p length.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_COMMON_01}
 * 3. Set @p s_rest to @p s. @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_COMMON_01}
 * 4. While @p length_rest is greater than @p{0U}:
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_COMMON_01}
 *    1. Call the function @p{console->write_stream->write} with the arguments
 *       @p s_rest and @p length_rest, and store the result in @p bytes.
 *    2. Add @p bytes to @p res.
 *    3. Subtract @p bytes from @p length_rest.
 *    4. Add @p bytes to @p s_rest.
 * 5. Return @p res. @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_COMMON_01}
 *
 * @calls
 * - @p{console->write_stream->write()} (indirect)
 */
static size_t jet_console_write_common(jet_console_t* console,
   const char* s, size_t length)
{
   size_t res = 0;
   size_t length_rest = length;
   const char* s_rest = s;

   while(length_rest > 0U)
   {
      size_t bytes = console->write_stream->write(s_rest, length_rest);

      res += bytes;
      length_rest -= bytes;
      s_rest += bytes;
   }

   return res;
}

/**
 * @funcname jet_console_write
 *
 * @description
 * Writes bytes to the main console.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return The number of bytes written.
 *
 * @globals
 * @table
 * @row{jet_console_main, jet_console_t, The main console}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_01}: @p jet_console_write() shall write
 *   bytes to the main console.
 *   @traced_from{SRQ_JET_CONS_005}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_01}: @p jet_console_write() shall return
 *   the result of @p jet_console_write_common() for @p jet_console_main.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_01}
 *
 * @design
 * 1. Call @p jet_console_write_common() with the arguments the address of
 *    @p jet_console_main, @p s and @p length, and return its result.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_01}
 *
 * @calls
 * - jet_console_write_common()
 */
size_t jet_console_write(const char* s, size_t length)
{
   return jet_console_write_common(&jet_console_main, s, length);
}

/**
 * @funcname jet_console_write_debug
 *
 * @description
 * Writes bytes to the debug console (the GDB server's).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return The number of bytes written.
 *
 * @globals
 * @table
 * @row{jet_console_debug, jet_console_t, The debug console}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_DEBUG_01}: @p jet_console_write_debug()
 *   shall write bytes to the debug console unchanged.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_CONS_007}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_DEBUG_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_DEBUG_01}: @p jet_console_write_debug()
 *   shall return the result of @p jet_console_write_common() for
 *   @p jet_console_debug.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_DEBUG_01}
 *
 * @design
 * 1. Call @p jet_console_write_common() with the arguments the address of
 *    @p jet_console_debug, @p s and @p length, and return its result.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_DEBUG_01}
 *
 * @calls
 * - jet_console_write_common()
 */
size_t jet_console_write_debug(const char* s, size_t length)
{
   return jet_console_write_common(&jet_console_debug, s, length);
}


/**
 * @funcname jet_console_write_user
 *
 * @description
 * Writes a partition's bytes to the main console (the console write syscall).
 *
 * @params
 * @table
 * @row{s, const char * JET_USER, [in] Partition address of the bytes.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return EOK, or EFAULT if the bytes aren't readable by the
 *         partition.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_s, const char *, Kernel address of the bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_USER_01}: @p jet_console_write_user()
 *   shall write the bytes that the current partition gives to the main console,
 *   as they are, and return @p{EOK}.
 *   @traced_from{SRQ_JET_CONS_001, SRQ_JET_CONS_008}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_USER_01,
 *     LLRQ_CONS_JET_CONSOLE_WRITE_USER_03}
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_USER_02}: @p jet_console_write_user()
 *   shall refuse bytes that the current partition may not read with
 *   @p{EFAULT}, without writing anything.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_MEM_017}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_USER_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_USER_01}: If @p length is 0,
 *   @p jet_console_write_user() shall return @p{EOK} without calling
 *   @p jet_user_to_kernel_ro().
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_USER_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_USER_02}: If @p length is not 0 and
 *   @p jet_user_to_kernel_ro() returns NULL for @p s and @p length,
 *   @p jet_console_write_user() shall return @p{EFAULT} without
 *   writing.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_USER_02}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_USER_03}: If @p length is not 0 and
 *   @p jet_user_to_kernel_ro() returns an address for @p s and @p length,
 *   @p jet_console_write_user() shall call @p jet_console_write() once with
 *   that address and @p length, and return @p{EOK}.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_USER_01}
 *
 * @design
 * 1. If @p length is not equal to @p{0U}:
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_USER_02},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_USER_03}
 *    1. Call @p jet_user_to_kernel_ro() with the arguments @p s and @p length,
 *       and store the result in @p k_s.
 *    2. If @p k_s is NULL: @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_USER_02}
 *       1. Return @p{EFAULT}.
 *    3. Call @p jet_console_write() with the arguments @p k_s and @p length.
 *       @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_USER_03}
 * 2. Return @p{EOK}. @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_USER_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_USER_03}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_console_write()
 */
int32_t jet_console_write_user(const char* JET_USER s, size_t length)
{
   if(length != 0U) {
      const char* JET_KUSER k_s = jet_user_to_kernel_ro(s, length);
      if(k_s == NULL) {
         return EFAULT;
      }

      (void) jet_console_write(k_s, length);
   }
   return EOK;
}


/**
 * @funcname pok_cons_write
 *
 * @description
 * Writes bytes to the main console (kept for the old callers).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return TRUE.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_POK_CONS_WRITE_01}: @p pok_cons_write() shall write bytes
 *   to the main console for its old callers and return @p{TRUE}.
 *   @traced_from{SRQ_JET_CONS_005}
 *   @traces_to{LLRQ_CONS_POK_CONS_WRITE_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_POK_CONS_WRITE_01}: @p pok_cons_write() shall call
 *   @p jet_console_write() with the bytes and return @p{TRUE}.
 *   @traced_from{HLRQ_CONS_POK_CONS_WRITE_01}
 *
 * @design
 * 1. Call @p jet_console_write() with the arguments @p s and @p length.
 *    @llrref{LLRQ_CONS_POK_CONS_WRITE_01}
 * 2. Return @p{TRUE}. @llrref{LLRQ_CONS_POK_CONS_WRITE_01}
 *
 * @calls
 * - jet_console_write()
 */
pok_bool_t pok_cons_write (const char* s,
                       size_t length)
{
   (void) jet_console_write(s, length);

   return TRUE;
}
/**
 * @funcname pok_cons_write_1
 *
 * @description
 * Writes bytes to the debug console (kept for the old callers).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The bytes.}
 * @row{length, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return TRUE.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_POK_CONS_WRITE_1_01}: @p pok_cons_write_1() shall write
 *   bytes to the debug console for its old callers and return @p{TRUE}.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_CONS_007}
 *   @traces_to{LLRQ_CONS_POK_CONS_WRITE_1_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_POK_CONS_WRITE_1_01}: @p pok_cons_write_1() shall call
 *   @p jet_console_write_debug() with the bytes and return @p{TRUE}.
 *   @traced_from{HLRQ_CONS_POK_CONS_WRITE_1_01}
 *
 * @design
 * 1. Call @p jet_console_write_debug() with the arguments @p s and @p length.
 *    @llrref{LLRQ_CONS_POK_CONS_WRITE_1_01}
 * 2. Return @p{TRUE}. @llrref{LLRQ_CONS_POK_CONS_WRITE_1_01}
 *
 * @calls
 * - jet_console_write_debug()
 */
pok_bool_t pok_cons_write_1 (const char* s,
                       size_t length)
{
   (void) jet_console_write_debug(s, length);

   return TRUE;
}

/*
 * Contains character which has been read in 'data_to_read_*'
 *
 * If no character has been read in the last `data_to_read_*` call,
 * or character is already consumed by `read_serial_*`, this is -1.
 */
static int32_t char_to_read_main = -1;
static int32_t char_to_read_debug = -1;

/**
 * @funcname data_to_read_0
 *
 * @description
 * Tells whether the main console has a character to read, reading it ahead if
 * needed (the old serial interface).
 *
 * @return 1 if a character is there, 0 otherwise.
 *
 * @globals
 * @table
 * @row{char_to_read_main, int32_t, The character read ahead from the main
 *   console, or -1}
 * @endtable
 *
 * @locals
 * @table
 * @row{ch, char, The character read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_DATA_TO_READ_0_01}: If the main console has a character to
 *   read, @p data_to_read_0() shall return 1, keeping the character that it
 *   read ahead for the next read.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_DATA_TO_READ_0_01, LLRQ_CONS_DATA_TO_READ_0_02}
 * - @hlrid{HLRQ_CONS_DATA_TO_READ_0_02}: If the main console has no character
 *   to read, @p data_to_read_0() shall return 0.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_DATA_TO_READ_0_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_DATA_TO_READ_0_01}: If @p char_to_read_main is not -1,
 *   @p data_to_read_0() shall return 1 without calling @p jet_console_read().
 *   @traced_from{HLRQ_CONS_DATA_TO_READ_0_01}
 * - @llrid{LLRQ_CONS_DATA_TO_READ_0_02}: If @p char_to_read_main is -1 and
 *   @p jet_console_read() returns a value other than 0 for a byte and 1,
 *   @p data_to_read_0() shall set @p char_to_read_main to that byte as an
 *   unsigned value and return 1.
 *   @traced_from{HLRQ_CONS_DATA_TO_READ_0_01}
 * - @llrid{LLRQ_CONS_DATA_TO_READ_0_03}: If @p char_to_read_main is -1 and
 *   @p jet_console_read() returns 0, @p data_to_read_0() shall return 0 and
 *   leave @p char_to_read_main as it is.
 *   @traced_from{HLRQ_CONS_DATA_TO_READ_0_02}
 *
 * @design
 * 1. If @p char_to_read_main is not equal to @p -1:
 *    @llrref{LLRQ_CONS_DATA_TO_READ_0_01}
 *    1. Return @p 1.
 * 2. If @p{jet_console_read(&ch, 1)} is not equal to @p{0U}:
 *    @llrref{LLRQ_CONS_DATA_TO_READ_0_02}, @llrref{LLRQ_CONS_DATA_TO_READ_0_03}
 *    1. Set @p char_to_read_main to @p{(int32_t)(uint8_t)ch}.
 *       @llrref{LLRQ_CONS_DATA_TO_READ_0_02}
 *    2. Return @p 1. @llrref{LLRQ_CONS_DATA_TO_READ_0_02}
 * 3. Return @p 0. @llrref{LLRQ_CONS_DATA_TO_READ_0_03}
 *
 * @calls
 * - jet_console_read()
 */
int32_t data_to_read_0(void)
{
   if(char_to_read_main != -1) {
      return 1;
   }

   char ch;
   if(jet_console_read(&ch, 1) != 0U)
   {
      char_to_read_main = (int32_t)(uint8_t)ch;
      return 1;
   }

   return 0;
}

/**
 * @funcname read_serial_0
 *
 * @description
 * Reads a character of the main console (the old serial interface).
 *
 * @return The character, or -1 if there is none.
 *
 * @globals
 * @table
 * @row{char_to_read_main, int32_t, The character read ahead from the main
 *   console, or -1}
 * @endtable
 *
 * @locals
 * @table
 * @row{res, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_READ_SERIAL_0_01}: If a character of the main console has
 *   arrived, @p read_serial_0() shall return it, once.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_READ_SERIAL_0_01, LLRQ_CONS_READ_SERIAL_0_02}
 * - @hlrid{HLRQ_CONS_READ_SERIAL_0_02}: If no character of the main console has
 *   arrived, @p read_serial_0() shall return @p -1.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_READ_SERIAL_0_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_READ_SERIAL_0_01}: @p read_serial_0() shall call
 *   @p data_to_read_0() once.
 *   @traced_from{HLRQ_CONS_READ_SERIAL_0_01}
 * - @llrid{LLRQ_CONS_READ_SERIAL_0_02}: If @p data_to_read_0() returns a value
 *   other than 0, @p read_serial_0() shall return @p char_to_read_main and set
 *   @p char_to_read_main to -1.
 *   @traced_from{HLRQ_CONS_READ_SERIAL_0_01}
 * - @llrid{LLRQ_CONS_READ_SERIAL_0_03}: If @p data_to_read_0() returns 0,
 *   @p read_serial_0() shall return -1 and leave @p char_to_read_main as it is.
 *   @traced_from{HLRQ_CONS_READ_SERIAL_0_02}
 *
 * @design
 * 1. Set @p res to @p -1. @llrref{LLRQ_CONS_READ_SERIAL_0_03}
 * 2. If @p data_to_read_0() is not equal to @p 0:
 *    @llrref{LLRQ_CONS_READ_SERIAL_0_01}, @llrref{LLRQ_CONS_READ_SERIAL_0_02},
 *    @llrref{LLRQ_CONS_READ_SERIAL_0_03}
 *    1. Set @p res to @p char_to_read_main. @llrref{LLRQ_CONS_READ_SERIAL_0_02}
 *    2. Set @p char_to_read_main to @p -1. @llrref{LLRQ_CONS_READ_SERIAL_0_02}
 * 3. Return @p res. @llrref{LLRQ_CONS_READ_SERIAL_0_02},
 *    @llrref{LLRQ_CONS_READ_SERIAL_0_03}
 *
 * @calls
 * - data_to_read_0()
 */
int32_t read_serial_0(void)
{
   int32_t res = -1;

   if(data_to_read_0() != 0)
   {
      res = char_to_read_main;
      char_to_read_main = -1;
   }

   return res;
}

/**
 * @funcname data_to_read_1
 *
 * @description
 * Tells whether the debug console has a character to read, reading it ahead if
 * needed (the old serial interface).
 *
 * @return 1 if a character is there, 0 otherwise.
 *
 * @globals
 * @table
 * @row{char_to_read_debug, int32_t, The character read ahead from the debug
 *   console, or -1}
 * @endtable
 *
 * @locals
 * @table
 * @row{ch, char, The character read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_DATA_TO_READ_1_01}: If the debug console has a character
 *   to read, @p data_to_read_1() shall return 1, keeping the character that it
 *   read ahead for the next read.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_DATA_TO_READ_1_01, LLRQ_CONS_DATA_TO_READ_1_02}
 * - @hlrid{HLRQ_CONS_DATA_TO_READ_1_02}: If the debug console has no character
 *   to read, @p data_to_read_1() shall return 0.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_DATA_TO_READ_1_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_DATA_TO_READ_1_01}: If @p char_to_read_debug is not -1,
 *   @p data_to_read_1() shall return 1 without calling
 *   @p jet_console_read_debug().
 *   @traced_from{HLRQ_CONS_DATA_TO_READ_1_01}
 * - @llrid{LLRQ_CONS_DATA_TO_READ_1_02}: If @p char_to_read_debug is -1 and
 *   @p jet_console_read_debug() returns a value other than 0 for a byte and 1,
 *   @p data_to_read_1() shall set @p char_to_read_debug to that byte as an
 *   unsigned value and return 1.
 *   @traced_from{HLRQ_CONS_DATA_TO_READ_1_01}
 * - @llrid{LLRQ_CONS_DATA_TO_READ_1_03}: If @p char_to_read_debug is -1 and
 *   @p jet_console_read_debug() returns 0, @p data_to_read_1() shall return 0
 *   and leave @p char_to_read_debug as it is.
 *   @traced_from{HLRQ_CONS_DATA_TO_READ_1_02}
 *
 * @design
 * 1. If @p char_to_read_debug is not equal to @p -1:
 *    @llrref{LLRQ_CONS_DATA_TO_READ_1_01}
 *    1. Return @p 1.
 * 2. If @p{jet_console_read_debug(&ch, 1)} is not equal to @p{0U}:
 *    @llrref{LLRQ_CONS_DATA_TO_READ_1_02}, @llrref{LLRQ_CONS_DATA_TO_READ_1_03}
 *    1. Set @p char_to_read_debug to @p{(int32_t)(uint8_t)ch}.
 *       @llrref{LLRQ_CONS_DATA_TO_READ_1_02}
 *    2. Return @p 1. @llrref{LLRQ_CONS_DATA_TO_READ_1_02}
 * 3. Return @p 0. @llrref{LLRQ_CONS_DATA_TO_READ_1_03}
 *
 * @calls
 * - jet_console_read_debug()
 */
int32_t data_to_read_1(void)
{
   if(char_to_read_debug != -1) {
      return 1;
   }

   char ch;
   if(jet_console_read_debug(&ch, 1) != 0U)
   {
      char_to_read_debug = (int32_t)(uint8_t)ch;
      return 1;
   }

   return 0;
}
/**
 * @funcname read_serial_1
 *
 * @description
 * Reads a character of the debug console (the old serial interface).
 *
 * @return The character, or -1 if there is none.
 *
 * @globals
 * @table
 * @row{char_to_read_debug, int32_t, The character read ahead from the debug
 *   console, or -1}
 * @endtable
 *
 * @locals
 * @table
 * @row{res, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_READ_SERIAL_1_01}: If a character of the debug console has
 *   arrived, @p read_serial_1() shall return it, once.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_READ_SERIAL_1_01, LLRQ_CONS_READ_SERIAL_1_02}
 * - @hlrid{HLRQ_CONS_READ_SERIAL_1_02}: If no character of the debug console
 *   has arrived, @p read_serial_1() shall return @p -1.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONS_READ_SERIAL_1_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_READ_SERIAL_1_01}: @p read_serial_1() shall call
 *   @p data_to_read_1() once.
 *   @traced_from{HLRQ_CONS_READ_SERIAL_1_01}
 * - @llrid{LLRQ_CONS_READ_SERIAL_1_02}: If @p data_to_read_1() returns a value
 *   other than 0, @p read_serial_1() shall return @p char_to_read_debug and set
 *   @p char_to_read_debug to -1.
 *   @traced_from{HLRQ_CONS_READ_SERIAL_1_01}
 * - @llrid{LLRQ_CONS_READ_SERIAL_1_03}: If @p data_to_read_1() returns 0,
 *   @p read_serial_1() shall return -1 and leave @p char_to_read_debug as it
 *   is.
 *   @traced_from{HLRQ_CONS_READ_SERIAL_1_02}
 *
 * @design
 * 1. Set @p res to @p -1. @llrref{LLRQ_CONS_READ_SERIAL_1_03}
 * 2. If @p data_to_read_1() is not equal to @p 0:
 *    @llrref{LLRQ_CONS_READ_SERIAL_1_01}, @llrref{LLRQ_CONS_READ_SERIAL_1_02},
 *    @llrref{LLRQ_CONS_READ_SERIAL_1_03}
 *    1. Set @p res to @p char_to_read_debug.
 *       @llrref{LLRQ_CONS_READ_SERIAL_1_02}
 *    2. Set @p char_to_read_debug to @p -1. @llrref{LLRQ_CONS_READ_SERIAL_1_02}
 * 3. Return @p res. @llrref{LLRQ_CONS_READ_SERIAL_1_02},
 *    @llrref{LLRQ_CONS_READ_SERIAL_1_03}
 *
 * @calls
 * - data_to_read_1()
 */
int32_t read_serial_1(void)
{
   int32_t res = -1;

   if(data_to_read_1() != 0)
   {
      res = char_to_read_debug;
      char_to_read_debug = -1;
   }

   return res;
}

#endif /* POK_NEEDS_CONSOLE, POK_NEEDS_DEBUG */
