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
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/src/printf.c (the common code and its headers are in
 * hypervisor/core); the formatter is jet_format() of common/format.c, shared
 * with the kernel; buffer_put() is its output function.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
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
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the comments speak of the
 * compiler, which is clang now, instead of GCC.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the comments name the files by
 * their new places.
 */

/**
 * @file
 * Formatted output of the hypervisor: hv_printf() writes one message to the
 * hypervisor console, under the console lock, so that the messages of different
 * CPUs don't mix. The formatter is jet_format() (jetos/kernel/core/format.c),
 * which the kernel uses too.
 */

#include <hv/hv.h>

/*
 * MISRA C:2025 Rule 17.1 deviation (this file): hv_printf() takes
 * variable arguments, which jet_format() reads with va_arg(); the compiler
 * checks each call against its format (HV_PRINTF).
 * MISRA C:2025 Rule 11.5 deviation (this file): buffer_put() gets the
 * output buffer of hv_printf() as a pointer to void, through jet_format().
 */
#include <stdarg.h>
#include <common/format.h>

/**
 * @funcname flush
 *
 * @description
 * Writes the buffered characters to the console and empties the buffer.
 *
 * @params
 * @table
 * @row{out, output_t *, [in,out] The output buffer.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_FLUSH_01}: @p flush() shall write the buffered
 *   characters of a message to the console and empty the buffer.
 *   @traced_from{SRQ_HV_CON_002}
 *   @traces_to{LLRQ_PRINTF_FLUSH_01}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_FLUSH_01}: @p flush() shall call @p hv_console_write()
 *   once with @p buffer and @p length of @p out, and then set @p length of
 *   @p out to 0.
 *   @traced_from{HLRQ_PRINTF_FLUSH_01}
 *
 * @design
 * 1. Call @p hv_console_write() with the arguments @p{out->buffer} and
 *    @p{out->length}. @llrref{LLRQ_PRINTF_FLUSH_01}
 * 2. Set @p{out->length} to @p{0U}. @llrref{LLRQ_PRINTF_FLUSH_01}
 *
 * @calls
 * - hv_console_write()
 */
static void flush(output_t *out)
{
    hv_console_write(out->buffer, out->length);
    out->length = 0U;
}

/**
 * @funcname buffer_put
 *
 * @description
 * Adds a character to the output buffer, writing the buffer out first when
 * it is full: the function to which jet_format() gives the characters of
 * hv_printf().
 *
 * @params
 * @table
 * @row{c, char, [in] The character.}
 * @row{data, void *, [in,out] The output buffer (an output_t).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{out, output_t *, The output buffer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_BUFFER_PUT_01}: @p buffer_put() shall add a character of
 *   the formatted output to the buffer, writing the buffer out first when it is
 *   full.
 *   @traced_from{SRQ_HV_CON_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_PRINTF_BUFFER_PUT_01, LLRQ_PRINTF_BUFFER_PUT_02}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_BUFFER_PUT_01}: If and only if @p length of the output
 *   that @p data points to is @p{OUT_BUFFER_SIZE}, @p buffer_put() shall call
 *   @p flush() once with the output, before it stores @p c.
 *   @traced_from{HLRQ_PRINTF_BUFFER_PUT_01}
 * - @llrid{LLRQ_PRINTF_BUFFER_PUT_02}: @p buffer_put() shall store @p c in
 *   @p buffer of the output at the index @p length (the value after @p flush(),
 *   if it is called), and then increment @p length.
 *   @traced_from{HLRQ_PRINTF_BUFFER_PUT_01}
 *
 * @design
 * 1. Set @p out to @p data. @llrref{LLRQ_PRINTF_BUFFER_PUT_01},
 *    @llrref{LLRQ_PRINTF_BUFFER_PUT_02}
 * 2. If @p{out->length} is equal to @p{OUT_BUFFER_SIZE}:
 *    @llrref{LLRQ_PRINTF_BUFFER_PUT_01}
 *    1. Call @p flush() with the argument @p out.
 * 3. Set @p{out->buffer[out->length]} to @p c.
 *    @llrref{LLRQ_PRINTF_BUFFER_PUT_02}
 * 4. Increment @p{out->length}. @llrref{LLRQ_PRINTF_BUFFER_PUT_02}
 *
 * @calls
 * - flush()
 */
static void buffer_put(char c, void *data)
{
    output_t *out = data;

    if (out->length == OUT_BUFFER_SIZE) {
        flush(out);
    }
    out->buffer[out->length] = c;
    out->length++;
}

/**
 * @funcname hv_printf
 *
 * @description
 * Formatted output to the hypervisor console (the conversions of
 * jet_format()), written as one message under the console lock.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{..., ..., [in] The arguments of the conversions.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{out, output_t, The output buffer}
 * @row{args, va_list, The variable arguments}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_HV_PRINTF_01}: @p hv_printf() shall write formatted text
 *   to the console of the hypervisor as one message, with the conversions of
 *   the shared formatter.
 *   @traced_from{SRQ_HV_CON_002, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_PRINTF_HV_PRINTF_01}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_HV_PRINTF_01}: @p hv_printf() shall set @p length of a
 *   local output to 0 and then call, in this order, @p hv_console_lock(),
 *   @p jet_format() with @p{buffer_put}, the address of the output, @p format
 *   and the address of the list of the arguments that follow @p format,
 *   @p flush() with the address of the output, and @p hv_console_unlock().
 *   @traced_from{HLRQ_PRINTF_HV_PRINTF_01}
 *
 * @design
 * 1. Set @p out.length to @p{0U}. @llrref{LLRQ_PRINTF_HV_PRINTF_01}
 * 2. Call @p hv_console_lock(). @llrref{LLRQ_PRINTF_HV_PRINTF_01}
 * 3. Use the macro @p va_start() with the arguments @p args and @p format.
 *    @llrref{LLRQ_PRINTF_HV_PRINTF_01}
 * 4. Call @p jet_format() with the arguments @p{buffer_put}, the address of
 *    @p out, @p format and the address of @p args.
 *    @llrref{LLRQ_PRINTF_HV_PRINTF_01}
 * 5. Use the macro @p va_end() with the argument @p args.
 *    @llrref{LLRQ_PRINTF_HV_PRINTF_01}
 * 6. Call @p flush() with the address of @p out.
 *    @llrref{LLRQ_PRINTF_HV_PRINTF_01}
 * 7. Call @p hv_console_unlock(). @llrref{LLRQ_PRINTF_HV_PRINTF_01}
 *
 * @calls
 * - hv_console_lock()
 * - jet_format()
 * - flush()
 * - hv_console_unlock()
 */
void hv_printf(const char *format, ...)
{
    output_t out;
    va_list args;

    out.length = 0U;
    hv_console_lock();
    va_start(args, format);
    jet_format(buffer_put, &out, format, &args);
    va_end(args);
    flush(&out);
    hv_console_unlock();
}
