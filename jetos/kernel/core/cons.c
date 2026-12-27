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
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: while the schedule runs, the main
 * console is written through an output buffer, in which the kernel and each
 * partition have a share (jet_console_start()): no slot is delayed by a slow
 * serial line any more. It lets the timer interrupt for the characters that the
 * device has not taken yet.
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
#include <core/partition_arinc.h>
#include <core/sched.h>
#include <asp/alloc.h>
#include <asp/arch.h>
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

static cons_output_t cons_output = { .is_direct = TRUE };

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
 * Writes bytes to a console, until all are written: it waits for the device by
 * trying again.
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
 *   console's write stream for the rest of the bytes, also after it has taken
 *   none, until all of them are written, and return the total.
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
 * @funcname cons_put
 *
 * @description
 * Adds characters to the output buffer of the main console. The caller has
 * checked that the share has room for them, and has disabled the interrupts.
 *
 * @params
 * @table
 * @row{share, uint32_t, [in] The number of the share that they are in.}
 * @row{s, const char *, [in] The characters.}
 * @row{length, size_t, [in] Their number.}
 * @endtable
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_CONS_PUT_01}: @p cons_put() shall add @p length characters
 *   at @p s to the output buffer of the main console, behind those that it has
 *   already, and count them in the share @p share.
 *   @traced_from{SRQ_JET_CONS_010, SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_CONS_PUT_01, LLRQ_CONS_CONS_PUT_02,
 *     LLRQ_CONS_CONS_PUT_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_CONS_PUT_01}: For each of the @p length characters of
 *   @p s, in their order, @p cons_put() shall store the character and @p share
 *   in the element @p wpos of @p chars of @p cons_output, and increment
 *   @p wpos.
 *   @traced_from{HLRQ_CONS_CONS_PUT_01}
 * - @llrid{LLRQ_CONS_CONS_PUT_02}: If and only if @p wpos is then @p size of
 *   @p cons_output, @p cons_put() shall set @p wpos to 0.
 *   @traced_from{HLRQ_CONS_CONS_PUT_01}
 * - @llrid{LLRQ_CONS_CONS_PUT_03}: @p cons_put() shall add @p length to
 *   @p count of @p cons_output and to the element @p share of its @p used.
 *   @traced_from{HLRQ_CONS_CONS_PUT_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p length, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_CONS_CONS_PUT_01},
 *    @llrref{LLRQ_CONS_CONS_PUT_02}
 *    1. Set @p{cons_output.chars[cons_output.wpos].c} to @p{s[i]}.
 *       @llrref{LLRQ_CONS_CONS_PUT_01}
 *    2. Set @p{cons_output.chars[cons_output.wpos].share} to
 *       @p{(uint8_t)share}. @llrref{LLRQ_CONS_CONS_PUT_01}
 *    3. Increment @p cons_output.wpos. @llrref{LLRQ_CONS_CONS_PUT_01}
 *    4. If @p cons_output.wpos is equal to @p{cons_output.size}:
 *       @llrref{LLRQ_CONS_CONS_PUT_02}
 *       1. Set @p cons_output.wpos to @p{0U}.
 * 2. Add @p{(uint32_t)length} to @p cons_output.count.
 *    @llrref{LLRQ_CONS_CONS_PUT_03}
 * 3. Add @p{(uint32_t)length} to @p{cons_output.used[share]}.
 *    @llrref{LLRQ_CONS_CONS_PUT_03}
 *
 * @calls
 * None.
 */
static void cons_put(uint32_t share, const char* s, size_t length)
{
   for(size_t i = 0U; i < length; i++)
   {
      cons_output.chars[cons_output.wpos].c = s[i];
      cons_output.chars[cons_output.wpos].share = (uint8_t)share;
      cons_output.wpos++;
      if(cons_output.wpos == cons_output.size) {
         cons_output.wpos = 0U;
      }
   }
   cons_output.count += (uint32_t)length;
   cons_output.used[share] += (uint32_t)length;
}

/**
 * @funcname cons_report_lost
 *
 * @description
 * Adds the line that says how many characters of the kernel are lost to the
 * output buffer, if there are any and as soon as the share of the kernel has
 * room for it. The interrupts are disabled. It doesn't use printf() or
 * snprintf(): the console is what they are built on.
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @endtable
 *
 * @locals
 * @table
 * @row{before, static const char[10], The line before the number}
 * @row{after, static const char[36], The line behind the number}
 * @row{digits, char[CONS_LOST_DIGITS], The number, with its last digit at the
 *   end}
 * @row{i, uint32_t, The index of its first digit}
 * @row{rest, uint32_t, What is left of the number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_CONS_REPORT_LOST_01}: If characters of the kernel are lost
 *   and its share has room for 64 more, @p cons_report_lost() shall write
 *   @p{"[KERNEL] <n> characters of the kernel are lost"} as a line of the
 *   kernel, with their number for @p{<n>}, and begin to count from 0 again.
 *   @traced_from{SRQ_JET_CONS_013}
 *   @traces_to{LLRQ_CONS_CONS_REPORT_LOST_01, LLRQ_CONS_CONS_REPORT_LOST_03}
 * - @hlrid{HLRQ_CONS_CONS_REPORT_LOST_02}: If no character of the kernel is
 *   lost, or its share has no room for 64 more, @p cons_report_lost() shall
 *   write nothing.
 *   @traced_from{SRQ_JET_CONS_013}
 *   @traces_to{LLRQ_CONS_CONS_REPORT_LOST_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_CONS_REPORT_LOST_01}: If @p lost of @p cons_output is
 *   greater than 0 and the element @p{CONS_KERNEL_SHARE} of its @p used is not
 *   greater than @p{CONS_SHARE_SIZE} minus @p{CONS_LOST_SIZE},
 *   @p cons_report_lost() shall call @p cons_put() three times with
 *   @p{CONS_KERNEL_SHARE}: with @p{"[KERNEL] "}, with the digits of @p lost and
 *   with @p{" characters of the kernel are lost\n"}, each without a NUL, and
 *   set @p lost to 0.
 *   @traced_from{HLRQ_CONS_CONS_REPORT_LOST_01}
 * - @llrid{LLRQ_CONS_CONS_REPORT_LOST_02}: If @p lost of @p cons_output is 0,
 *   or the element @p{CONS_KERNEL_SHARE} of its @p used is greater than
 *   @p{CONS_SHARE_SIZE} minus @p{CONS_LOST_SIZE}, @p cons_report_lost() shall
 *   leave @p cons_output as it is.
 *   @traced_from{HLRQ_CONS_CONS_REPORT_LOST_02}
 * - @llrid{LLRQ_CONS_CONS_REPORT_LOST_03}: @p cons_report_lost() shall make the
 *   digits of @p lost in the base @p{CONS_LOST_BASE}, from the last one to the
 *   first one that is not a leading 0.
 *   @traced_from{HLRQ_CONS_CONS_REPORT_LOST_01}
 *
 * @design
 * 1. If @p cons_output.lost is greater than @p{0U} and
 *    @p{cons_output.used[CONS_KERNEL_SHARE]} is less than or equal to
 *    @p{(CONS_SHARE_SIZE - CONS_LOST_SIZE)}:
 *    @llrref{LLRQ_CONS_CONS_REPORT_LOST_01},
 *    @llrref{LLRQ_CONS_CONS_REPORT_LOST_02},
 *    @llrref{LLRQ_CONS_CONS_REPORT_LOST_03}
 *    1. Set @p i to @p{CONS_LOST_DIGITS}.
 *       @llrref{LLRQ_CONS_CONS_REPORT_LOST_03}
 *    2. Set @p rest to @p cons_output.lost.
 *       @llrref{LLRQ_CONS_CONS_REPORT_LOST_03}
 *    3. While @p rest is greater than @p{0U}:
 *       @llrref{LLRQ_CONS_CONS_REPORT_LOST_03}
 *       1. Decrement @p i.
 *       2. Set @p{digits[i]} to @p{"0123456789"[rest % CONS_LOST_BASE]}.
 *       3. Divide @p rest by @p{CONS_LOST_BASE}.
 *    4. Set @p cons_output.lost to @p{0U}.
 *       @llrref{LLRQ_CONS_CONS_REPORT_LOST_01}
 *    5. Call @p cons_put() with the arguments @p{CONS_KERNEL_SHARE}, @p before
 *       and @p{sizeof(before) - 1U}. @llrref{LLRQ_CONS_CONS_REPORT_LOST_01}
 *    6. Call @p cons_put() with the arguments @p{CONS_KERNEL_SHARE}, the
 *       address of @p{digits[i]} and @p{CONS_LOST_DIGITS - i}.
 *       @llrref{LLRQ_CONS_CONS_REPORT_LOST_01}
 *    7. Call @p cons_put() with the arguments @p{CONS_KERNEL_SHARE}, @p after
 *       and @p{sizeof(after) - 1U}. @llrref{LLRQ_CONS_CONS_REPORT_LOST_01}
 *
 * @calls
 * - cons_put()
 */
static void cons_report_lost(void)
{
   static const char before[] = "[KERNEL] ";
   static const char after[] = " characters of the kernel are lost\n";

   if((cons_output.lost > 0U)
      && (cons_output.used[CONS_KERNEL_SHARE]
          <= (CONS_SHARE_SIZE - CONS_LOST_SIZE)))
   {
      char digits[CONS_LOST_DIGITS];
      uint32_t i = CONS_LOST_DIGITS;
      uint32_t rest = cons_output.lost;

      while(rest > 0U)
      {
         i--;
         digits[i] = "0123456789"[rest % CONS_LOST_BASE];
         rest /= CONS_LOST_BASE;
      }
      cons_output.lost = 0U;
      cons_put(CONS_KERNEL_SHARE, before, sizeof(before) - 1U);
      cons_put(CONS_KERNEL_SHARE, &digits[i], CONS_LOST_DIGITS - i);
      cons_put(CONS_KERNEL_SHARE, after, sizeof(after) - 1U);
   }
}

/**
 * @funcname jet_console_send
 *
 * @description
 * Gives the device of the main console the next characters of the output
 * buffer, as many as it takes without waiting, but at most CONS_SEND_SIZE: the
 * interrupts are disabled. Each write calls it, and so does the timer
 * interrupt.
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @row{jet_console_main, jet_console_t, The main console}
 * @endtable
 *
 * @locals
 * @table
 * @row{piece, char[CONS_SEND_SIZE], The next characters}
 * @row{length, uint32_t, Their number}
 * @row{pos, uint32_t, Where the next one is in the buffer}
 * @row{sent, uint32_t, How many of them the device has taken}
 * @row{i, uint32_t, The number of characters removed from the buffer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_SEND_01}: If the output buffer has characters,
 *   @p jet_console_send() shall give the main console the oldest ones, in their
 *   order, as many as its device takes without waiting but at most 16, and make
 *   their room free for the share that each was in.
 *   @traced_from{SRQ_JET_CONS_012, SRQ_JET_CONS_010}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_SEND_01, LLRQ_CONS_JET_CONSOLE_SEND_02,
 *     LLRQ_CONS_JET_CONSOLE_SEND_03, LLRQ_CONS_JET_CONSOLE_SEND_04}
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_SEND_02}: If characters of the kernel are
 *   lost, @p jet_console_send() shall write the line with their number as soon
 *   as the characters that it has sent make room for it.
 *   @traced_from{SRQ_JET_CONS_013}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_SEND_05}
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_SEND_03}: If the output buffer is empty,
 *   @p jet_console_send() shall write nothing.
 *   @traced_from{SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_SEND_06}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_SEND_01}: @p jet_console_send() shall copy the
 *   characters of the elements of @p chars of @p cons_output, from @p rpos on,
 *   until it has @p{CONS_SEND_SIZE} or @p count of them.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_SEND_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_SEND_02}: If and only if the index of the next
 *   element, for the copy or as @p rpos, reaches @p size of @p cons_output,
 *   @p jet_console_send() shall go on with the element 0.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_SEND_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_SEND_03}: If @p count of @p cons_output is
 *   greater than 0, @p jet_console_send() shall call the write operation of the
 *   write stream of @p jet_console_main once with the copied characters and
 *   their number.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_SEND_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_SEND_04}: For each character that this
 *   operation says it has taken, @p jet_console_send() shall decrement the
 *   element of @p used of @p cons_output for the share of the character at
 *   @p rpos and increment @p rpos, and then subtract their number from
 *   @p count.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_SEND_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_SEND_05}: If @p count of @p cons_output was
 *   greater than 0, @p jet_console_send() shall then call
 *   @p cons_report_lost() once.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_SEND_02}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_SEND_06}: If @p count of @p cons_output is 0,
 *   @p jet_console_send() shall return without calling the write operation or
 *   @p cons_report_lost().
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_SEND_03}
 *
 * @design
 * 1. Set @p length to @p{0U}. @llrref{LLRQ_CONS_JET_CONSOLE_SEND_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_SEND_06}
 * 2. Set @p pos to @p cons_output.rpos. @llrref{LLRQ_CONS_JET_CONSOLE_SEND_01}
 * 3. While @p length is less than @p{CONS_SEND_SIZE} and @p length is less than
 *    @p{cons_output.count}: @llrref{LLRQ_CONS_JET_CONSOLE_SEND_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_SEND_02}
 *    1. Set @p{piece[length]} to @p{cons_output.chars[pos].c}.
 *       @llrref{LLRQ_CONS_JET_CONSOLE_SEND_01}
 *    2. Increment @p length. @llrref{LLRQ_CONS_JET_CONSOLE_SEND_01}
 *    3. Increment @p pos. @llrref{LLRQ_CONS_JET_CONSOLE_SEND_01}
 *    4. If @p pos is equal to @p{cons_output.size}:
 *       @llrref{LLRQ_CONS_JET_CONSOLE_SEND_02}
 *       1. Set @p pos to @p{0U}.
 * 4. If @p length is greater than @p{0U}:
 *    @llrref{LLRQ_CONS_JET_CONSOLE_SEND_03},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_SEND_04},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_SEND_05},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_SEND_06}
 *    1. Call the function @p{jet_console_main.write_stream->write} with the
 *       arguments @p piece and @p length, and store the result in @p sent.
 *       @llrref{LLRQ_CONS_JET_CONSOLE_SEND_03}
 *    2. Set @p i to @p{0U}; then while @p i is less than @p sent, repeat (after
 *       each pass: increment @p i): @llrref{LLRQ_CONS_JET_CONSOLE_SEND_02},
 *       @llrref{LLRQ_CONS_JET_CONSOLE_SEND_04}
 *       1. Decrement
 *          @p{cons_output.used[cons_output.chars[cons_output.rpos].share]}.
 *          @llrref{LLRQ_CONS_JET_CONSOLE_SEND_04}
 *       2. Increment @p cons_output.rpos.
 *          @llrref{LLRQ_CONS_JET_CONSOLE_SEND_04}
 *       3. If @p cons_output.rpos is equal to @p{cons_output.size}:
 *          @llrref{LLRQ_CONS_JET_CONSOLE_SEND_02}
 *          1. Set @p cons_output.rpos to @p{0U}.
 *    3. Subtract @p sent from @p cons_output.count.
 *       @llrref{LLRQ_CONS_JET_CONSOLE_SEND_04}
 *    4. Call @p cons_report_lost(). @llrref{LLRQ_CONS_JET_CONSOLE_SEND_05}
 *
 * @calls
 * - @p{jet_console_main.write_stream->write()} (indirect)
 * - cons_report_lost()
 */
void jet_console_send(void)
{
   char piece[CONS_SEND_SIZE];
   uint32_t length = 0U;
   uint32_t pos = cons_output.rpos;

   while((length < CONS_SEND_SIZE) && (length < cons_output.count))
   {
      piece[length] = cons_output.chars[pos].c;
      length++;
      pos++;
      if(pos == cons_output.size) {
         pos = 0U;
      }
   }

   if(length > 0U)
   {
      uint32_t sent = (uint32_t)jet_console_main.write_stream->write(piece,
                                                                    length);
      for(uint32_t i = 0U; i < sent; i++)
      {
         cons_output.used[cons_output.chars[cons_output.rpos].share]--;
         cons_output.rpos++;
         if(cons_output.rpos == cons_output.size) {
            cons_output.rpos = 0U;
         }
      }
      cons_output.count -= sent;
      cons_report_lost();
   }
}

/**
 * @funcname jet_console_write_partition
 *
 * @description
 * Writes a text of the current partition to the main console: into its share of
 * the output buffer, in pieces of at most CONS_WRITE_SIZE. When the share has
 * no room for the next piece, the partition waits in its own time, with the
 * interrupts enabled between two attempts, so that its slot can end, and helps
 * the device to empty the buffer. The interrupts are enabled when it is called.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The text.}
 * @row{length, size_t, [in] The number of its characters.}
 * @endtable
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{share, const uint32_t, The number of the share of the partition}
 * @row{done, size_t, How many characters are in the buffer}
 * @row{bytes, size_t, The number of characters of the next piece}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_01}:
 *   @p jet_console_write_partition() shall write all @p length characters at
 *   @p s into the output buffer, as text of the current partition and in their
 *   order, and up to 256 of them without the text of another write in between.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_CONS_008, SRQ_JET_CONS_010}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_01,
 *     LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_02,
 *     LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_03}
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_02}: While the partition has
 *   no room for the next characters in the output buffer,
 *   @p jet_console_write_partition() shall wait for the device in the time of
 *   the partition, with the interrupts enabled again and again.
 *   @traced_from{SRQ_JET_CONS_011}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_04,
 *     LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_05}
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_03}: If the device has not
 *   taken the whole text, @p jet_console_write_partition() shall let the timer
 *   of the board interrupt for the rest.
 *   @traced_from{SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_06}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_01}:
 *   @p jet_console_write_partition() shall repeat its attempts until it has
 *   given all @p length characters to @p cons_put(), and make none if @p length
 *   is 0.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_02}: In each attempt, the
 *   piece shall be the next @p{CONS_WRITE_SIZE} characters, or all that are
 *   left if these are fewer.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_03}: If the piece is not
 *   longer than @p{CONS_SHARE_SIZE} minus the element of @p used of
 *   @p cons_output for @p space_id of @p current_partition,
 *   @p jet_console_write_partition() shall call @p cons_put() once with this
 *   @p space_id and the piece, and go on behind it.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_04}: If the piece is longer
 *   than that, @p jet_console_write_partition() shall not call @p cons_put(),
 *   and try the same piece again in the next attempt.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_02}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_05}: In each attempt,
 *   @p jet_console_write_partition() shall call @p ja_preempt_disable() before
 *   it looks at @p used, and @p jet_console_send() once and then
 *   @p ja_preempt_enable() at the end.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_02}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_06}: In each attempt,
 *   @p jet_console_write_partition() shall call @p pok_sched_update_timer()
 *   between these two if and only if @p jet_console_is_waiting() returns true.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_03}
 *
 * @design
 * 1. Set @p share to @p{current_partition->space_id}.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_03}
 * 2. Set @p done to @p{0U}. @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_01}
 * 3. While @p done is less than @p{length}:
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_01}
 *    1. Set @p bytes to @p{length - done}.
 *       @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_02}
 *    2. If @p bytes is greater than @p{CONS_WRITE_SIZE}:
 *       @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_02}
 *       1. Set @p bytes to @p{CONS_WRITE_SIZE}.
 *    3. Call @p ja_preempt_disable().
 *       @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_05}
 *    4. If @p bytes is less than or equal to
 *       @p{(CONS_SHARE_SIZE - cons_output.used[share])}:
 *       @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_03},
 *       @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_04}
 *       1. Call @p cons_put() with the arguments @p share, the address of
 *          @p{s[done]} and @p bytes.
 *          @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_03}
 *       2. Add @p bytes to @p done.
 *          @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_03}
 *    5. Call @p jet_console_send().
 *       @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_05}
 *    6. If @p jet_console_is_waiting() is true:
 *       @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_06}
 *       1. Call @p pok_sched_update_timer().
 *    7. Call @p ja_preempt_enable().
 *       @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_PARTITION_05}
 *
 * @calls
 * - ja_preempt_disable()
 * - cons_put()
 * - jet_console_send()
 * - jet_console_is_waiting()
 * - pok_sched_update_timer()
 * - ja_preempt_enable()
 */
void jet_console_write_partition(const char* s, size_t length)
{
   const uint32_t share = current_partition->space_id;
   size_t done = 0U;

   while(done < length)
   {
      size_t bytes = length - done;

      if(bytes > CONS_WRITE_SIZE) {
         bytes = CONS_WRITE_SIZE;
      }
      ja_preempt_disable();
      if(bytes <= (CONS_SHARE_SIZE - cons_output.used[share]))
      {
         cons_put(share, &s[done], bytes);
         done += bytes;
      }
      jet_console_send();
      if(jet_console_is_waiting()) {
         pok_sched_update_timer();
      }
      ja_preempt_enable();
   }
}

/**
 * @funcname cons_write_now
 *
 * @description
 * Writes a text of the kernel into the output buffer without waiting, because
 * the interrupts are disabled. A text that has no room is lost as a whole, so
 * that no line is cut, and its characters are counted.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The text.}
 * @row{length, size_t, [in] The number of its characters.}
 * @endtable
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_CONS_WRITE_NOW_01}: If the share of the kernel has room
 *   for the whole text, behind the line about the characters lost before, if
 *   there are any, @p cons_write_now() shall write that line and the text into
 *   the output buffer, without waiting.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_CONS_010, SRQ_JET_CONS_013}
 *   @traces_to{LLRQ_CONS_CONS_WRITE_NOW_01, LLRQ_CONS_CONS_WRITE_NOW_02,
 *     LLRQ_CONS_CONS_WRITE_NOW_04}
 * - @hlrid{HLRQ_CONS_CONS_WRITE_NOW_02}: If the share of the kernel has no such
 *   room, @p cons_write_now() shall write nothing of the text, without waiting,
 *   and count its characters as lost.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_CONS_013}
 *   @traces_to{LLRQ_CONS_CONS_WRITE_NOW_03, LLRQ_CONS_CONS_WRITE_NOW_04}
 * - @hlrid{HLRQ_CONS_CONS_WRITE_NOW_03}: If the device has not taken the whole
 *   text, @p cons_write_now() shall let the timer of the board interrupt for
 *   the rest.
 *   @traced_from{SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_CONS_WRITE_NOW_05}
 *
 * @llr
 * - @llrid{LLRQ_CONS_CONS_WRITE_NOW_01}: @p cons_write_now() shall first call
 *   @p cons_report_lost() once.
 *   @traced_from{HLRQ_CONS_CONS_WRITE_NOW_01}
 * - @llrid{LLRQ_CONS_CONS_WRITE_NOW_02}: If @p lost of @p cons_output is then 0
 *   and @p length is not greater than @p{CONS_SHARE_SIZE} minus the element
 *   @p{CONS_KERNEL_SHARE} of its @p used, @p cons_write_now() shall call
 *   @p cons_put() once with @p{CONS_KERNEL_SHARE}, @p s and @p length.
 *   @traced_from{HLRQ_CONS_CONS_WRITE_NOW_01}
 * - @llrid{LLRQ_CONS_CONS_WRITE_NOW_03}: If @p lost of @p cons_output is then
 *   not 0, or @p length is greater than @p{CONS_SHARE_SIZE} minus the element
 *   @p{CONS_KERNEL_SHARE} of its @p used, @p cons_write_now() shall add
 *   @p length to @p lost without calling @p cons_put().
 *   @traced_from{HLRQ_CONS_CONS_WRITE_NOW_02}
 * - @llrid{LLRQ_CONS_CONS_WRITE_NOW_04}: @p cons_write_now() shall then call
 *   @p jet_console_send() once.
 *   @traced_from{HLRQ_CONS_CONS_WRITE_NOW_01, HLRQ_CONS_CONS_WRITE_NOW_02}
 * - @llrid{LLRQ_CONS_CONS_WRITE_NOW_05}: If and only if
 *   @p jet_console_is_waiting() returns true after that, @p cons_write_now()
 *   shall call @p pok_sched_update_timer() once.
 *   @traced_from{HLRQ_CONS_CONS_WRITE_NOW_03}
 *
 * @design
 * 1. Call @p cons_report_lost(). @llrref{LLRQ_CONS_CONS_WRITE_NOW_01}
 * 2. If @p cons_output.lost is equal to @p{0U} and @p length is less than or
 *    equal to @p{(CONS_SHARE_SIZE - cons_output.used[CONS_KERNEL_SHARE])}:
 *    @llrref{LLRQ_CONS_CONS_WRITE_NOW_02}
 *    1. Call @p cons_put() with the arguments @p{CONS_KERNEL_SHARE}, @p s and
 *       @p length.
 * 3. Otherwise: @llrref{LLRQ_CONS_CONS_WRITE_NOW_03}
 *    1. Add @p{(uint32_t)length} to @p cons_output.lost.
 * 4. Call @p jet_console_send(). @llrref{LLRQ_CONS_CONS_WRITE_NOW_04}
 * 5. If @p jet_console_is_waiting() is true:
 *    @llrref{LLRQ_CONS_CONS_WRITE_NOW_05}
 *    1. Call @p pok_sched_update_timer().
 *
 * @calls
 * - cons_report_lost()
 * - cons_put()
 * - jet_console_send()
 * - jet_console_is_waiting()
 * - pok_sched_update_timer()
 */
static void cons_write_now(const char* s, size_t length)
{
   cons_report_lost();
   // The whole text or nothing: no line is cut. While the line about the lost
   // characters has no room, the text behind it has none either.
   if((cons_output.lost == 0U)
      && (length <= (CONS_SHARE_SIZE - cons_output.used[CONS_KERNEL_SHARE])))
   {
      cons_put(CONS_KERNEL_SHARE, s, length);
   }
   else
   {
      cons_output.lost += (uint32_t)length;
   }
   jet_console_send();
   if(jet_console_is_waiting()) {
      pok_sched_update_timer();
   }
}

/**
 * @funcname jet_console_write
 *
 * @description
 * Writes a text of the kernel to the main console: directly before the schedule
 * starts and when the module stops, and through the output buffer in between.
 * The interrupts are disabled when it is called in between.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The text.}
 * @row{length, size_t, [in] The number of its characters.}
 * @endtable
 *
 * @return length.
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @row{jet_console_main, jet_console_t, The main console}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_01}: While the main console is written
 *   directly, @p jet_console_write() shall write the text to it, waiting for
 *   the device, and return the number of characters.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_CONS_015}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_01}
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_WRITE_02}: While the output buffer is used,
 *   @p jet_console_write() shall write the text as text of the kernel if there
 *   is room, or count it as lost, without waiting, and return the number of
 *   characters.
 *   @traced_from{SRQ_JET_CONS_005, SRQ_JET_CONS_010, SRQ_JET_CONS_013}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_WRITE_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_01}: If @p is_direct of @p cons_output
 *   is true, @p jet_console_write() shall call @p jet_console_write_common()
 *   once for @p jet_console_main with @p s and @p length, and return @p length.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_WRITE_02}: If @p is_direct of @p cons_output
 *   is false, @p jet_console_write() shall call @p cons_write_now() once with
 *   @p s and @p length, and return @p length.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_WRITE_02}
 *
 * @design
 * 1. If @p cons_output.is_direct is true:
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_01}
 *    1. Call @p jet_console_write_common() with the arguments the address of
 *       @p jet_console_main, @p s and @p length.
 * 2. Otherwise: @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_02}
 *    1. Call @p cons_write_now() with the arguments @p s and @p length.
 * 3. Return @p length. @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_02}
 *
 * @calls
 * - jet_console_write_common()
 * - cons_write_now()
 */
size_t jet_console_write(const char* s, size_t length)
{
   if(cons_output.is_direct) {
      (void) jet_console_write_common(&jet_console_main, s, length);
   } else {
      cons_write_now(s, length);
   }
   return length;
}

/**
 * @funcname jet_console_start
 *
 * @description
 * Creates the output buffer of the main console, with a share for the kernel
 * and one for each partition, and uses it from now on. Called once, just before
 * the schedule starts: from then on, the timer interrupt empties the buffer.
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @row{pok_partitions_arinc_n, const uint8_t, The number of partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{shares, uint32_t, The number of shares}
 * @row{i, uint32_t, The number of a share}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_START_01}: @p jet_console_start() shall create
 *   an empty output buffer for the main console, with room for 2048 characters
 *   of the kernel and as many of each partition, and let the console be written
 *   through it.
 *   @traced_from{SRQ_JET_CONS_010, SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_START_01, LLRQ_CONS_JET_CONSOLE_START_02,
 *     LLRQ_CONS_JET_CONSOLE_START_03}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_START_01}: @p jet_console_start() shall set
 *   @p size of @p cons_output to @p{CONS_SHARE_SIZE} times one more than
 *   @p pok_partitions_arinc_n, and @p chars to memory for so many elements that
 *   @p ja_mem_alloc_aligned() gives with the alignment @p{JA_STACK_ALIGN}.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_START_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_START_02}: @p jet_console_start() shall set
 *   @p used of @p cons_output to memory of @p ja_mem_alloc_aligned() for one
 *   element more than @p pok_partitions_arinc_n, and each element to 0.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_START_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_START_03}: @p jet_console_start() shall then
 *   set @p is_direct of @p cons_output to @p{FALSE}.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_START_01}
 *
 * @design
 * 1. Set @p shares to @p{(uint32_t)pok_partitions_arinc_n + 1U}.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_START_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_START_02}
 * 2. Set @p cons_output.size to @p{shares * CONS_SHARE_SIZE}.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_START_01}
 * 3. Call @p ja_mem_alloc_aligned() with the arguments
 *    @p{cons_output.size * sizeof(cons_char_t)} and @p{JA_STACK_ALIGN}, and
 *    store the result in @p cons_output.chars.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_START_01}
 * 4. Call @p ja_mem_alloc_aligned() with the arguments
 *    @p{shares * sizeof(uint32_t)} and @p{__alignof__(uint32_t)}, and store the
 *    result in @p cons_output.used. @llrref{LLRQ_CONS_JET_CONSOLE_START_02}
 * 5. Set @p i to @p{0U}; then while @p i is less than @p shares, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_CONS_JET_CONSOLE_START_02}
 *    1. Set @p{cons_output.used[i]} to @p{0U}.
 * 6. Set @p cons_output.is_direct to @p{FALSE}.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_START_03}
 *
 * @calls
 * - ja_mem_alloc_aligned()
 */
/*
 * MISRA C:2025 Rule 11.5 deviation: the allocator returns its memory as a
 * pointer to void, which is converted to the type of the object allocated.
 */
void jet_console_start(void)
{
   uint32_t shares = (uint32_t)pok_partitions_arinc_n + 1U;

   cons_output.size = shares * CONS_SHARE_SIZE;
   cons_output.chars = ja_mem_alloc_aligned(
      cons_output.size * sizeof(cons_char_t), JA_STACK_ALIGN);
   cons_output.used = ja_mem_alloc_aligned(shares * sizeof(uint32_t),
      __alignof__(uint32_t));
   for(uint32_t i = 0U; i < shares; i++) {
      cons_output.used[i] = 0U;
   }
   cons_output.is_direct = FALSE;
}

/**
 * @funcname jet_console_flush
 *
 * @description
 * Writes the whole output buffer to the main console, waiting for the device:
 * when the module stops, is reset or is held by the debugger, so that no slot
 * is delayed by it. The interrupts are disabled when it is called.
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_FLUSH_01}: @p jet_console_flush() shall write
 *   all characters of the output buffer to the main console, waiting for the
 *   device.
 *   @traced_from{SRQ_JET_CONS_014}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_FLUSH_01}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_FLUSH_01}: @p jet_console_flush() shall call
 *   @p jet_console_send() until @p count of @p cons_output is 0.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_FLUSH_01}
 *
 * @design
 * 1. While @p cons_output.count is greater than @p{0U}:
 *    @llrref{LLRQ_CONS_JET_CONSOLE_FLUSH_01}
 *    1. Call @p jet_console_send().
 *
 * @calls
 * - jet_console_send()
 */
void jet_console_flush(void)
{
   while(cons_output.count > 0U) {
      jet_console_send();
   }
}

/**
 * @funcname jet_console_set_direct
 *
 * @description
 * Chooses whether the main console is written directly or through its output
 * buffer. When the module stops, the console has to be written directly: no
 * timer interrupt empties the buffer any more. The interrupts are disabled when
 * it is called.
 *
 * @params
 * @table
 * @row{is_direct, pok_bool_t, [in] Whether it is written directly.}
 * @endtable
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_SET_DIRECT_01}: If @p is_direct is true,
 *   @p jet_console_set_direct() shall write the whole output buffer to the main
 *   console and let the console be written directly from then on.
 *   @traced_from{SRQ_JET_CONS_014, SRQ_JET_CONS_015}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_SET_DIRECT_01,
 *     LLRQ_CONS_JET_CONSOLE_SET_DIRECT_02}
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_SET_DIRECT_02}: If @p is_direct is false,
 *   @p jet_console_set_direct() shall let the main console be written through
 *   the output buffer from then on.
 *   @traced_from{SRQ_JET_CONS_010}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_SET_DIRECT_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_SET_DIRECT_01}: If and only if @p is_direct is
 *   true, @p jet_console_set_direct() shall first call @p jet_console_flush()
 *   once.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_SET_DIRECT_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_SET_DIRECT_02}: @p jet_console_set_direct()
 *   shall set @p is_direct of @p cons_output to @p is_direct.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_SET_DIRECT_01,
 *     HLRQ_CONS_JET_CONSOLE_SET_DIRECT_02}
 *
 * @design
 * 1. If @p is_direct is true: @llrref{LLRQ_CONS_JET_CONSOLE_SET_DIRECT_01}
 *    1. Call @p jet_console_flush().
 * 2. Set @p cons_output.is_direct to @p is_direct.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_SET_DIRECT_02}
 *
 * @calls
 * - jet_console_flush()
 */
void jet_console_set_direct(pok_bool_t is_direct)
{
   if(is_direct) {
      jet_console_flush();
   }
   cons_output.is_direct = is_direct;
}

/**
 * @funcname jet_console_is_waiting
 *
 * @description
 * Tells whether the output buffer has characters that the device of the main
 * console hasn't taken yet: the timer then has to interrupt for the next ones.
 *
 * @return TRUE if it has, FALSE if it is empty.
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_IS_WAITING_01}: If the output buffer of the
 *   main console has characters, @p jet_console_is_waiting() shall return true.
 *   @traced_from{SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_IS_WAITING_01}
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_IS_WAITING_02}: If the output buffer of the
 *   main console is empty, @p jet_console_is_waiting() shall return false.
 *   @traced_from{SRQ_JET_CONS_012}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_IS_WAITING_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_IS_WAITING_01}: If @p count of @p cons_output
 *   is greater than 0, @p jet_console_is_waiting() shall return true.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_IS_WAITING_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_IS_WAITING_02}: If @p count of @p cons_output
 *   is 0, @p jet_console_is_waiting() shall return false.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_IS_WAITING_02}
 *
 * @design
 * 1. Return @p{cons_output.count > 0U}.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_IS_WAITING_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_IS_WAITING_02}
 *
 * @calls
 * None.
 */
pok_bool_t jet_console_is_waiting(void)
{
   return cons_output.count > 0U;
}

/**
 * @funcname jet_console_has_room
 *
 * @description
 * Tells whether the kernel can write CONS_KERNEL_ROOM characters to the main
 * console without losing any. printf() waits for that before a message if the
 * interrupts were enabled. They are disabled when it is called.
 *
 * @return TRUE if there is room, FALSE otherwise.
 *
 * @globals
 * @table
 * @row{cons_output, cons_output_t, The output buffer}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_HAS_ROOM_01}: If the main console is written
 *   directly, or the kernel has room for 1024 more characters in the output
 *   buffer, @p jet_console_has_room() shall return true.
 *   @traced_from{SRQ_JET_CONS_005}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_HAS_ROOM_01}
 * - @hlrid{HLRQ_CONS_JET_CONSOLE_HAS_ROOM_02}: If the main console is written
 *   through the output buffer and the kernel has no room for 1024 more
 *   characters in it, @p jet_console_has_room() shall return false.
 *   @traced_from{SRQ_JET_CONS_005}
 *   @traces_to{LLRQ_CONS_JET_CONSOLE_HAS_ROOM_02}
 *
 * @llr
 * - @llrid{LLRQ_CONS_JET_CONSOLE_HAS_ROOM_01}: If @p is_direct of
 *   @p cons_output is true, or @p{CONS_SHARE_SIZE} minus the element
 *   @p{CONS_KERNEL_SHARE} of its @p used is @p{CONS_KERNEL_ROOM} or more,
 *   @p jet_console_has_room() shall return true.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_HAS_ROOM_01}
 * - @llrid{LLRQ_CONS_JET_CONSOLE_HAS_ROOM_02}: If @p is_direct of
 *   @p cons_output is false and @p{CONS_SHARE_SIZE} minus the element
 *   @p{CONS_KERNEL_SHARE} of its @p used is less than @p{CONS_KERNEL_ROOM},
 *   @p jet_console_has_room() shall return false.
 *   @traced_from{HLRQ_CONS_JET_CONSOLE_HAS_ROOM_02}
 *
 * @design
 * 1. Return whether @p cons_output.is_direct is true or
 *    @p{(CONS_SHARE_SIZE - cons_output.used[CONS_KERNEL_SHARE])} is greater
 *    than or equal to @p{CONS_KERNEL_ROOM}.
 *    @llrref{LLRQ_CONS_JET_CONSOLE_HAS_ROOM_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_HAS_ROOM_02}
 *
 * @calls
 * None.
 */
pok_bool_t jet_console_has_room(void)
{
   return cons_output.is_direct
      || ((CONS_SHARE_SIZE - cons_output.used[CONS_KERNEL_SHARE])
          >= CONS_KERNEL_ROOM);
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
 *   @traced_from{SRQ_JET_CONS_001, SRQ_JET_CONS_008, SRQ_JET_CONS_011}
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
 *   @p jet_console_write_user() shall call @p jet_console_write_partition()
 *   once with that address and @p length, and return @p{EOK}.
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
 *    3. Call @p jet_console_write_partition() with the arguments @p k_s and
 *       @p length. @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_USER_03}
 * 2. Return @p{EOK}. @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_USER_01},
 *    @llrref{LLRQ_CONS_JET_CONSOLE_WRITE_USER_03}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_console_write_partition()
 */
int32_t jet_console_write_user(const char* JET_USER s, size_t length)
{
   if(length != 0U) {
      const char* JET_KUSER k_s = jet_user_to_kernel_ro(s, length);
      if(k_s == NULL) {
         return EFAULT;
      }

      jet_console_write_partition(k_s, length);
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
