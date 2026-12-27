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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the formatting
 * code is rewritten like libpok's printf_emitter.c (fixed-width and Boolean
 * types, a parsed conversion specification, one break per switch clause,
 * characters emitted as char); vprintf(), which had a non-standard
 * signature, is now the static format_output(); the commented-out
 * floating-point code is removed. %p and %z now read a pointer and a size_t
 * (they read an unsigned int, which truncated 64-bit values), and the most
 * negative %d value is printed without overflow. snprintf() takes a size_t
 * and returns the number of characters written, as documented in libc.h (it
 * returned the space left).
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: digits is
 * defined in the function that uses it; deviations are documented where a
 * guideline can't be followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro and the types are moved
 * to kernel/include/libc.h, and the structures are typedefs (s_file_t,
 * s_sprintf_t, emitter_t, format_spec_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/printf.c
 * (kernel/libc is split up: the routines only the kernel uses are in
 * kernel/core); the formatter is jet_format() of common/format.c, shared with
 * the hypervisor; the kernel's own formatter functions are removed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design.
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
 * Modified by Kirill Brazhnikov, 2026-12-24: the type of a cast in snprintf()
 * is written with the keyword signed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from kernel/core/printf.c;
 * the comments name the files by their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: printf() waits until the main
 * console has room for its message if interrupts are enabled when it is called.
 */

/**
 * @file
 * printf() and snprintf() of the kernel, on the formatter that the kernel
 * shares with the hypervisor (jet_format(), jetos/kernel/core/format.c): %%s,
 * %%p, %%x, %%d, %%i, %%u, %%c and %%, with a field width, the 0 flag, a
 * precision for strings and the l, ll and z length modifiers. printf() writes
 * to the main console, one message at a time.
 */

#include <config.h>

#if defined (POK_NEEDS_DEBUG) || defined (POK_NEEDS_INSTRUMENTATION) || defined (POK_NEEDS_COVERAGE_INFOS)

#include <types.h>
#include <libc.h>
/*
 * MISRA C:2025 Rule 17.1 deviation (this file): printf() and snprintf() are
 * the kernel's formatted output; their arguments are read with va_arg(), by
 * jet_format().
 */
#include <stdarg.h>
#include <common/format.h>
#include <asp/arch.h>
#include <cons.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the callback gets its
 * private data as a pointer to void, which points to the object named by the
 * type it is converted to.
 */

/*
 * buffered I/O
 */

/**
 * @funcname buf_flush
 *
 * @description
 * Writes the buffered characters of printf() to the main console, with
 * interrupts disabled (so that messages don't mix), and empties the buffer.
 *
 * @params
 * @table
 * @row{file, s_file_t *, [in,out] The buffer.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{need_critical_section, pok_bool_t, Whether interrupts were enabled}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_BUF_FLUSH_01}: @p buf_flush() shall write the buffered
 *   text of the formatted output to the main console with interrupts disabled,
 *   and empty the buffer.
 *   @traced_from{SRQ_JET_CONS_002}
 *   @traces_to{LLRQ_PRINTF_BUF_FLUSH_01, LLRQ_PRINTF_BUF_FLUSH_02,
 *     LLRQ_PRINTF_BUF_FLUSH_03}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_BUF_FLUSH_01}: If @p ja_preempt_enabled() returns true,
 *   @p buf_flush() shall call @p ja_preempt_disable() before
 *   @p pok_cons_write() and @p ja_preempt_enable() after it.
 *   @traced_from{HLRQ_PRINTF_BUF_FLUSH_01}
 * - @llrid{LLRQ_PRINTF_BUF_FLUSH_02}: If @p ja_preempt_enabled() returns false,
 *   @p buf_flush() shall call neither @p ja_preempt_disable() nor
 *   @p ja_preempt_enable().
 *   @traced_from{HLRQ_PRINTF_BUF_FLUSH_01}
 * - @llrid{LLRQ_PRINTF_BUF_FLUSH_03}: @p buf_flush() shall call
 *   @p pok_cons_write() once with @p buff and @p pos of @p file, and then set
 *   @p pos of @p file to 0.
 *   @traced_from{HLRQ_PRINTF_BUF_FLUSH_01}
 *
 * @design
 * 1. Call @p ja_preempt_enabled(), and store the result in
 *    @p need_critical_section. @llrref{LLRQ_PRINTF_BUF_FLUSH_01},
 *    @llrref{LLRQ_PRINTF_BUF_FLUSH_02}
 * 2. If @p need_critical_section is true: @llrref{LLRQ_PRINTF_BUF_FLUSH_01},
 *    @llrref{LLRQ_PRINTF_BUF_FLUSH_02}
 *    1. Call @p ja_preempt_disable(). @llrref{LLRQ_PRINTF_BUF_FLUSH_01}
 * 3. Call @p pok_cons_write() with the arguments @p{file->buff} and
 *    @p{file->pos}. @llrref{LLRQ_PRINTF_BUF_FLUSH_03}
 * 4. If @p need_critical_section is true: @llrref{LLRQ_PRINTF_BUF_FLUSH_01},
 *    @llrref{LLRQ_PRINTF_BUF_FLUSH_02}
 *    1. Call @p ja_preempt_enable(). @llrref{LLRQ_PRINTF_BUF_FLUSH_01}
 * 5. Set @p{file->pos} to @p{0U}. @llrref{LLRQ_PRINTF_BUF_FLUSH_03}
 *
 * @calls
 * - ja_preempt_enabled()
 * - ja_preempt_disable()
 * - pok_cons_write()
 * - ja_preempt_enable()
 */
static void buf_flush(s_file_t *file)
{
    /*
     * Normally, we do not want `printf` strings messed from different partitions.
     * 
     * Disable interrupts if they are not currently disabled.
     */
    pok_bool_t need_critical_section = ja_preempt_enabled();
    
    if(need_critical_section) {
        ja_preempt_disable();
    }
    (void) pok_cons_write (file->buff, file->pos);
    if(need_critical_section) {
        ja_preempt_enable();
    }

    file->pos = 0U;
}

/**
 * @funcname init_buffered_output
 *
 * @description
 * Returns the empty output buffer of printf().
 *
 * @return The buffer.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{res, static s_file_t, The buffer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_INIT_BUFFERED_OUTPUT_01}: @p init_buffered_output()
 *   shall give an empty output buffer for the formatted output.
 *   @traced_from{SRQ_JET_CONS_002}
 *   @traces_to{LLRQ_PRINTF_INIT_BUFFERED_OUTPUT_01}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_INIT_BUFFERED_OUTPUT_01}: @p init_buffered_output()
 *   shall set the position of its static buffer to 0 and return its address.
 *   @traced_from{HLRQ_PRINTF_INIT_BUFFERED_OUTPUT_01}
 *
 * @design
 * 1. Set @p res.pos to @p{0U}. @llrref{LLRQ_PRINTF_INIT_BUFFERED_OUTPUT_01}
 * 2. Return the address of @p res. @llrref{LLRQ_PRINTF_INIT_BUFFERED_OUTPUT_01}
 *
 * @calls
 * None.
 */
static s_file_t* init_buffered_output(void)
{
    static s_file_t res;

    res.pos = 0U;
    return &res;
}

/**
 * @funcname buf_putc
 *
 * @description
 * The character output of printf(): adds a character to the buffer, writing the
 * buffer out when it is full.
 *
 * @params
 * @table
 * @row{c, char, [in] The character.}
 * @row{out, void *, [in,out] The buffer.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, s_file_t *, The buffer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_BUF_PUTC_01}: @p buf_putc() shall add a character of the
 *   formatted output to the buffer, and write the buffer out when it is full.
 *   @traced_from{SRQ_JET_CONS_002}
 *   @traces_to{LLRQ_PRINTF_BUF_PUTC_01, LLRQ_PRINTF_BUF_PUTC_02}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_BUF_PUTC_01}: @p buf_putc() shall store @p c at
 *   @p{buff[pos]} of the output that @p out points to and increment its @p pos.
 *   @traced_from{HLRQ_PRINTF_BUF_PUTC_01}
 * - @llrid{LLRQ_PRINTF_BUF_PUTC_02}: If and only if @p pos is then
 *   @p{BUF_SIZE}, @p buf_putc() shall call @p buf_flush() once with the output.
 *   @traced_from{HLRQ_PRINTF_BUF_PUTC_01}
 *
 * @design
 * 1. Set @p file to @p out. @llrref{LLRQ_PRINTF_BUF_PUTC_01}
 * 2. Set @p{file->buff[file->pos]} to @p c. @llrref{LLRQ_PRINTF_BUF_PUTC_01}
 * 3. Increment @p{file->pos}. @llrref{LLRQ_PRINTF_BUF_PUTC_01}
 * 4. If @p{file->pos} is equal to @p{BUF_SIZE}:
 *    @llrref{LLRQ_PRINTF_BUF_PUTC_02}
 *    1. Call @p buf_flush() with the argument @p file.
 *
 * @calls
 * - buf_flush()
 */
static void buf_putc(char c, void *out)
{
    s_file_t * file = out;

    file->buff[file->pos] = c;
    file->pos++;

    if (file->pos == BUF_SIZE) {
        buf_flush(file);
    }
}

/**
 * @funcname sprintf_putc
 *
 * @description
 * The character output of snprintf(): adds a character to the destination, if
 * there is room (one byte stays for the NUL).
 *
 * @params
 * @table
 * @row{c, char, [in] The character.}
 * @row{out, void *, [in,out] The destination and its size.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{out_s, s_sprintf_t *, The destination}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_SPRINTF_PUTC_01}: @p sprintf_putc() shall add a
 *   character of the formatted output to the destination buffer only while it
 *   has room for it and the final NUL.
 *   @traced_from{SRQ_JET_LIB_002}
 *   @traces_to{LLRQ_PRINTF_SPRINTF_PUTC_01, LLRQ_PRINTF_SPRINTF_PUTC_02}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_SPRINTF_PUTC_01}: If @p written plus 1 is less than
 *   @p size of the output that @p out points to, @p sprintf_putc() shall store
 *   @p c at @p{ptr[written]} and increment @p written.
 *   @traced_from{HLRQ_PRINTF_SPRINTF_PUTC_01}
 * - @llrid{LLRQ_PRINTF_SPRINTF_PUTC_02}: If @p written plus 1 is not less than
 *   @p size, @p sprintf_putc() shall leave the output as it is.
 *   @traced_from{HLRQ_PRINTF_SPRINTF_PUTC_01}
 *
 * @design
 * 1. Set @p out_s to @p out. @llrref{LLRQ_PRINTF_SPRINTF_PUTC_01},
 *    @llrref{LLRQ_PRINTF_SPRINTF_PUTC_02}
 * 2. If @p{(out_s->written + 1U)} is less than @p{out_s->size}:
 *    @llrref{LLRQ_PRINTF_SPRINTF_PUTC_01}, @llrref{LLRQ_PRINTF_SPRINTF_PUTC_02}
 *    1. Set @p{out_s->ptr[out_s->written]} to @p c.
 *       @llrref{LLRQ_PRINTF_SPRINTF_PUTC_01}
 *    2. Increment @p{out_s->written}. @llrref{LLRQ_PRINTF_SPRINTF_PUTC_01}
 *
 * @calls
 * None.
 */
static void sprintf_putc(char c, void *out)
{
    s_sprintf_t *out_s = out;

    // The last byte of the buffer is kept for the terminating '\0'.
    if ((out_s->written + 1U) < out_s->size) {
        out_s->ptr[out_s->written] = c;
        out_s->written++;
    }
}

/**
 * @funcname close_buffered_output
 *
 * @description
 * Writes out what remains in the buffer of printf().
 *
 * @params
 * @table
 * @row{file, s_file_t *, [in,out] The buffer.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_CLOSE_BUFFERED_OUTPUT_01}: @p close_buffered_output()
 *   shall write out the rest of the buffered formatted output.
 *   @traced_from{SRQ_JET_CONS_002}
 *   @traces_to{LLRQ_PRINTF_CLOSE_BUFFERED_OUTPUT_01}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_CLOSE_BUFFERED_OUTPUT_01}: @p close_buffered_output()
 *   shall call @p buf_flush() for the buffer.
 *   @traced_from{HLRQ_PRINTF_CLOSE_BUFFERED_OUTPUT_01}
 *
 * @design
 * 1. Call @p buf_flush() with the argument @p file.
 *    @llrref{LLRQ_PRINTF_CLOSE_BUFFERED_OUTPUT_01}
 *
 * @calls
 * - buf_flush()
 */
static void close_buffered_output(s_file_t *file)
{
    buf_flush(file);
}


/**
 * @funcname printf
 *
 * @description
 * Formatted output to the main console (C standard, with the conversions of
 * jet_format()), written as one message with preemption disabled. If preemption
 * was enabled, it first waits until the message has room.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{..., ..., [in] The arguments of the conversions.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{args, va_list, The variable arguments}
 * @row{out_file, s_file_t *, The output buffer}
 * @row{preempt_enabled, pok_bool_t, Whether preemption was enabled}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_PRINTF_01}: @p printf() shall write formatted text, with
 *   the conversions of the shared formatter, to the main console as one
 *   message, with preemption disabled while it is formatted and written, and
 *   return 0.
 *   @traced_from{SRQ_JET_CONS_002, SRQ_JET_LIB_002}
 *   @traces_to{LLRQ_PRINTF_PRINTF_01, LLRQ_PRINTF_PRINTF_02,
 *     LLRQ_PRINTF_PRINTF_04}
 * - @hlrid{HLRQ_PRINTF_PRINTF_02}: If preemption is enabled, @p printf() shall
 *   wait, before it writes, until the main console has room for a message.
 *   @traced_from{SRQ_JET_CONS_005}
 *   @traces_to{LLRQ_PRINTF_PRINTF_03}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_PRINTF_01}: @p printf() shall call
 *   @p ja_preempt_disable(), then @p jet_format() with @p{buf_putc}, the result
 *   of @p init_buffered_output(), @p format and the list of the arguments that
 *   follow it, then @p close_buffered_output() with that output, and return 0.
 *   @traced_from{HLRQ_PRINTF_PRINTF_01}
 * - @llrid{LLRQ_PRINTF_PRINTF_02}: @p printf() shall call
 *   @p ja_preempt_enable() at the end if and only if @p ja_preempt_enabled()
 *   returned true at entry.
 *   @traced_from{HLRQ_PRINTF_PRINTF_01}
 * - @llrid{LLRQ_PRINTF_PRINTF_03}: If @p ja_preempt_enabled() returned true at
 *   entry, @p printf() shall call, before @p init_buffered_output() and as long
 *   as @p jet_console_has_room() returns false, @p jet_console_send(),
 *   @p ja_preempt_enable() and @p ja_preempt_disable(), in this order.
 *   @traced_from{HLRQ_PRINTF_PRINTF_02}
 * - @llrid{LLRQ_PRINTF_PRINTF_04}: If @p ja_preempt_enabled() returned false at
 *   entry, @p printf() shall not call @p jet_console_has_room().
 *   @traced_from{HLRQ_PRINTF_PRINTF_01}
 *
 * @design
 * 1. Call @p ja_preempt_enabled(), and store the result in @p preempt_enabled.
 *    @llrref{LLRQ_PRINTF_PRINTF_02}, @llrref{LLRQ_PRINTF_PRINTF_03},
 *    @llrref{LLRQ_PRINTF_PRINTF_04}
 * 2. Call @p ja_preempt_disable(). @llrref{LLRQ_PRINTF_PRINTF_01}
 * 3. While @p preempt_enabled is true and @p jet_console_has_room() is false:
 *    @llrref{LLRQ_PRINTF_PRINTF_03}, @llrref{LLRQ_PRINTF_PRINTF_04}
 *    1. Call @p jet_console_send(). @llrref{LLRQ_PRINTF_PRINTF_03}
 *    2. Call @p ja_preempt_enable(). @llrref{LLRQ_PRINTF_PRINTF_03}
 *    3. Call @p ja_preempt_disable(). @llrref{LLRQ_PRINTF_PRINTF_03}
 * 4. Call @p init_buffered_output(), and store the result in @p out_file.
 *    @llrref{LLRQ_PRINTF_PRINTF_01}
 * 5. Use the macro @p va_start() with the arguments @p args and @p format.
 *    @llrref{LLRQ_PRINTF_PRINTF_01}
 * 6. Call @p jet_format() with the arguments @p{buf_putc}, @p out_file,
 *    @p format and the address of @p args. @llrref{LLRQ_PRINTF_PRINTF_01}
 * 7. Use the macro @p va_end() with the argument @p args.
 *    @llrref{LLRQ_PRINTF_PRINTF_01}
 * 8. Call @p close_buffered_output() with the argument @p out_file.
 *    @llrref{LLRQ_PRINTF_PRINTF_01}
 * 9. If @p preempt_enabled is true: @llrref{LLRQ_PRINTF_PRINTF_02}
 *    1. Call @p ja_preempt_enable().
 * 10. Return @p 0. @llrref{LLRQ_PRINTF_PRINTF_01}
 *
 * @calls
 * - ja_preempt_enabled()
 * - ja_preempt_disable()
 * - jet_console_has_room()
 * - jet_console_send()
 * - ja_preempt_enable()
 * - init_buffered_output()
 * - jet_format()
 * - close_buffered_output()
 */
int printf(const char *format, ...)
{
    pok_bool_t preempt_enabled = ja_preempt_enabled();

    ja_preempt_disable();
    // Without interrupts, it can't wait: a text that has no room is lost.
    while(preempt_enabled && !jet_console_has_room())
    {
        jet_console_send();
        ja_preempt_enable();
        ja_preempt_disable();
    }

    va_list args;
    s_file_t* out_file = init_buffered_output();

    va_start(args, format);
    jet_format(buf_putc, out_file, format, &args);
    va_end(args);

    close_buffered_output(out_file);

    if(preempt_enabled) {
        ja_preempt_enable();
    }

    return 0;
}

/**
 * @funcname snprintf
 *
 * @description
 * Formatted output into a buffer of a size, NUL-terminated (C standard, with
 * the conversions of jet_format()); the output is cut to the size.
 *
 * @params
 * @table
 * @row{dst, char *, [out] The buffer.}
 * @row{size, size_t, [in] Its size.}
 * @row{format, const char *, [in] The format.}
 * @row{..., ..., [in] The arguments of the conversions.}
 * @endtable
 *
 * @return The number of characters written (without the NUL).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{args, va_list, The variable arguments}
 * @row{out, s_sprintf_t, The buffer and what was written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PRINTF_SNPRINTF_01}: @p snprintf() shall format text into a
 *   buffer of a given size, cut to the size and terminated by a NUL, and give
 *   the number of characters written.
 *   @traced_from{SRQ_JET_LIB_002}
 *   @traces_to{LLRQ_PRINTF_SNPRINTF_01, LLRQ_PRINTF_SNPRINTF_02,
 *     LLRQ_PRINTF_SNPRINTF_03}
 *
 * @llr
 * - @llrid{LLRQ_PRINTF_SNPRINTF_01}: @p snprintf() shall call @p jet_format()
 *   once with @p{sprintf_putc}, an output of @p dst, @p size and no characters
 *   written, @p format and the list of the arguments that follow it, and return
 *   the number of characters written.
 *   @traced_from{HLRQ_PRINTF_SNPRINTF_01}
 * - @llrid{LLRQ_PRINTF_SNPRINTF_02}: If @p size is greater than 0,
 *   @p snprintf() shall store @p{'\0'} at @p dst after the characters written.
 *   @traced_from{HLRQ_PRINTF_SNPRINTF_01}
 * - @llrid{LLRQ_PRINTF_SNPRINTF_03}: If @p size is 0, @p snprintf() shall write
 *   nothing at @p dst.
 *   @traced_from{HLRQ_PRINTF_SNPRINTF_01}
 *
 * @design
 * 1. Set @p out.ptr to @p dst. @llrref{LLRQ_PRINTF_SNPRINTF_01}
 * 2. Set @p out.size to @p size. @llrref{LLRQ_PRINTF_SNPRINTF_01}
 * 3. Set @p out.written to @p{0U}. @llrref{LLRQ_PRINTF_SNPRINTF_01}
 * 4. Use the macro @p va_start() with the arguments @p args and @p format.
 *    @llrref{LLRQ_PRINTF_SNPRINTF_01}
 * 5. Call @p jet_format() with the arguments @p{sprintf_putc}, the address of
 *    @p out, @p format and the address of @p args.
 *    @llrref{LLRQ_PRINTF_SNPRINTF_01}
 * 6. Use the macro @p va_end() with the argument @p args.
 *    @llrref{LLRQ_PRINTF_SNPRINTF_01}
 * 7. If @p size is greater than @p{0U}: @llrref{LLRQ_PRINTF_SNPRINTF_02},
 *    @llrref{LLRQ_PRINTF_SNPRINTF_03}
 *    1. Set @p{dst[out.written]} to @p{'\0'}. @llrref{LLRQ_PRINTF_SNPRINTF_02}
 * 8. Return @p{(signed int) out.written}. @llrref{LLRQ_PRINTF_SNPRINTF_01}
 *
 * @calls
 * - jet_format()
 */
int snprintf(char *dst, size_t size, const char *format, ...)
{
    s_sprintf_t out;
    out.ptr = dst;
    out.size = size;
    out.written = 0U;

    va_list args;
    va_start(args, format);
    jet_format(sprintf_putc, &out, format, &args);
    va_end(args);

    if (size > 0U) {
        dst[out.written] = '\0';
    }

    // The count doesn't fit into int only for outputs of 2 GiB or more.
    return (signed int) out.written;
}


#endif
