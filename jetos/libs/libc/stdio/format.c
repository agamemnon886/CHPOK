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
 * Modified by Kirill Brazhnikov, 2026-12-12: parse_length() is renamed
 * __libc_format_length() and has external linkage: sscanf() reads the length
 * modifiers with it too.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the requirements of a wide
 * character that is none are traced from SRQ_LIBC_LOCALE_006, split from
 * SRQ_LIBC_LOCALE_005.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The conversion engine of the functions of formatted output of libc (printf(),
 * snprintf(), sprintf() and their v forms): it checks a format, takes the
 * arguments of its conversion specifications, in their order or by their
 * numbers, and writes its output with the integer, character,
 * string, pointer and count conversions; format_float.c writes the floating
 * ones.
 */

/**
 * @file
 * The conversion engine of printf() and the like.
 */

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "format.h"

/*
 * MISRA C:2025 Rule 5.10, Rule 17.1, Rule 19.2 and Rule 11.6 deviation (this
 * file): the functions that the other files of the C library call have
 * names reserved for the implementation (__libc_); the arguments of a
 * format are read with va_arg() into the union format_arg_t, each through
 * the member of its type; %p writes the address that a pointer to void
 * holds, as uintptr_t.
 */

/**
 * @funcname __libc_format_put
 *
 * @description
 * Writes a byte of the output of a conversion with the output function of its
 * state, and counts it.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{c, char, [in] The byte.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_PUT_01}: @p{__libc_format_put()}
 *   shall write @p c with @p{st->emit}, passing it @p{st->data}, and add 1 to
 *   @p{st->count}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_PUT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_PUT_01}: @p{__libc_format_put()}
 *   shall call @p{st->emit()} once with @p c and @p{st->data}, and increment
 *   @p{st->count}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_PUT_01}
 *
 * @design
 * 1. Call @p{st->emit()} with the arguments @p c and @p{st->data}.
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_PUT_01}
 * 2. Increment @p{st->count}. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_PUT_01}
 *
 * @calls
 * - @p{st->emit()} (indirect)
 */
void __libc_format_put(format_state_t *st, char c)
{
    st->emit(c, st->data);
    st->count++;
}

/**
 * @funcname __libc_format_repeat
 *
 * @description
 * Writes a byte of the output of a conversion a number of times, for the
 * padding of a field.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{c, char, [in] The byte.}
 * @row{count, size_t, [in] The number of times, maybe 0.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The number of bytes written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_REPEAT_01}:
 *   @p{__libc_format_repeat()} shall write @p count bytes @p c with
 *   @p{st->emit}, none if @p count is 0, and add @p count to @p{st->count}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_REPEAT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_REPEAT_01}:
 *   @p{__libc_format_repeat()} shall call @p{__libc_format_put()} @p count
 *   times with @p st and @p c.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_REPEAT_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p count, repeat (after
 *    each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_REPEAT_01}
 *    1. Call @p{__libc_format_put()} with the arguments @p st and @p c.
 *
 * @calls
 * - `__libc_format_put()`
 */
void __libc_format_repeat(format_state_t *st, char c, size_t count)
{
    size_t i;

    for (i = 0U; i < count; i++) {
        __libc_format_put(st, c);
    }
}

/**
 * @funcname put_literal
 *
 * @description
 * Writes a byte of the format that is not part of a conversion specification,
 * or the @p{%} of @p{%%}, unless the output already has @p{INT_MAX} bytes.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{c, char, [in] The byte.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_LITERAL_01}: If @p{st->count} is less than
 *   @p{INT_MAX}, @p put_literal() shall write @p c with @p{st->emit} and add 1
 *   to @p{st->count}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_LITERAL_01}
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_LITERAL_02}: If @p{st->count} is @p{INT_MAX},
 *   @p put_literal() shall set @p{st->error} to @p{EOVERFLOW}, writing nothing.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_LITERAL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_LITERAL_01}: If @p{st->count} is less than
 *   @p{INT_MAX}, @p put_literal() shall call @p{__libc_format_put()} once with
 *   @p st and @p c.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_LITERAL_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_LITERAL_02}: If @p{st->count} is not less than
 *   @p{INT_MAX}, @p put_literal() shall set @p{st->error} to @p{EOVERFLOW}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_LITERAL_02}
 *
 * @design
 * 1. If @p{st->count} is less than @p{(size_t)INT_MAX}:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_LITERAL_01}
 *    1. Call @p{__libc_format_put()} with the arguments @p st and @p c.
 * 2. Otherwise: @llrref{LLRQ_LIBC_FORMAT_PUT_LITERAL_02}
 *    1. Set @p{st->error} to @p{EOVERFLOW}.
 *
 * @calls
 * - `__libc_format_put()`
 */
static void put_literal(format_state_t *st, char c)
{
    if (st->count < (size_t) INT_MAX) {
        __libc_format_put(st, c);
    } else {
        st->error = EOVERFLOW;
    }
}

/**
 * @funcname __libc_format_begin
 *
 * @description
 * Starts a field of the output of a conversion: checks that the field (its
 * prefix and its body, padded to the field width) keeps the number of bytes
 * written within @p{INT_MAX}, writes the spaces before the prefix, the prefix
 * and the zeros after it, as the flags and the conversion ask, and gives the
 * number of spaces to write after the body; the caller writes the body.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{prefix, const char *, [in] The sign, the base or both, written before
 *   the zeros of the padding: a string, maybe empty.}
 * @row{body, size_t, [in] The number of bytes that the caller writes after the
 *   prefix.}
 * @row{zeros, bool, [in] Whether the flag @p{0} applies: the padding is zeros
 *   after the prefix, unless the flag @p{-} is set.}
 * @row{after, size_t *, [out] The number of spaces to write after the body.}
 * @endtable
 *
 * @return @p true if the field fits and its start is written, @p false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{prefix_len, size_t, The length of @p prefix}
 * @row{len, size_t, The length of the field without padding}
 * @row{width, size_t, The field width}
 * @row{pad, size_t, The number of bytes of padding}
 * @row{spaces, size_t, The spaces before the prefix}
 * @row{fill, size_t, The zeros after the prefix}
 * @row{i, size_t, The index of a byte of @p prefix}
 * @row{fits, bool, Whether the field fits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01}: If the length of @p prefix
 *   plus @p body, padded to the field width @p{spec->width} if that is greater,
 *   is at most @p{INT_MAX} minus @p{st->count} and the flag @p{-} is set in
 *   @p{spec->flags}, @p{__libc_format_begin()} shall write @p prefix, set
 *   @p{*after} to the number of bytes of padding, and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_04,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02}: If the length of @p prefix
 *   plus @p body, padded to the field width @p{spec->width} if that is greater,
 *   is at most @p{INT_MAX} minus @p{st->count}, the flag @p{-} is not set and
 *   @p zeros is @p true, @p{__libc_format_begin()} shall write @p prefix and
 *   then the padding as @p{'0'} bytes, set @p{*after} to 0 and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_05,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03}: If the length of @p prefix
 *   plus @p body, padded to the field width @p{spec->width} if that is greater,
 *   is at most @p{INT_MAX} minus @p{st->count}, the flag @p{-} is not set and
 *   @p zeros is @p false, @p{__libc_format_begin()} shall write the padding as
 *   spaces and then @p prefix, set @p{*after} to 0 and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_06,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_04}: If the length of @p prefix
 *   plus @p body, padded to the field width, is greater than @p{INT_MAX} minus
 *   @p{st->count}, @p{__libc_format_begin()} shall set @p{st->error} to
 *   @p{EOVERFLOW}, set @p{*after} to 0 and return @p false, writing nothing.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01}: @p{__libc_format_begin()}
 *   shall set @p{*after} to 0, and @p len to the length of @p prefix, from
 *   @p strlen(), plus @p body.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_04}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02}: If and only if
 *   @p{spec->width} is greater than @p len, @p{__libc_format_begin()} shall set
 *   @p pad to @p{spec->width} minus @p len; else @p pad is 0.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_04}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03}: If @p len plus @p pad is
 *   greater than @p{INT_MAX} minus @p{st->count}, @p{__libc_format_begin()}
 *   shall set @p{st->error} to @p{EOVERFLOW} and return @p false.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_04}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_04}: If @p len plus @p pad is
 *   not greater than @p{INT_MAX} minus @p{st->count} and @p{FORMAT_FLAG_MINUS}
 *   is set in @p{spec->flags}, @p{__libc_format_begin()} shall set @p{*after}
 *   to @p pad.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_05}: If @p len plus @p pad is
 *   not greater than @p{INT_MAX} minus @p{st->count}, @p{FORMAT_FLAG_MINUS} is
 *   not set in @p{spec->flags} and @p zeros is @p true,
 *   @p{__libc_format_begin()} shall set @p fill to @p pad.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_06}: If @p len plus @p pad is
 *   not greater than @p{INT_MAX} minus @p{st->count}, @p{FORMAT_FLAG_MINUS} is
 *   not set in @p{spec->flags} and @p zeros is @p false,
 *   @p{__libc_format_begin()} shall set @p spaces to @p pad.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}: If @p len plus @p pad is
 *   not greater than @p{INT_MAX} minus @p{st->count}, @p{__libc_format_begin()}
 *   shall call @p{__libc_format_repeat()} once with @p{' '} and @p spaces,
 *   @p{__libc_format_put()} once for each byte of @p prefix, then
 *   @p{__libc_format_repeat()} once with @p{'0'} and @p fill, and return
 *   @p true.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03}
 *
 * @design
 * 1. Call @p strlen() with the argument @p prefix, and store the result in
 *    @p prefix_len. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01}
 * 2. Set @p len to @p{prefix_len + body}.
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01}
 * 3. Set @p width to @p{(size_t)spec->width}.
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02}
 * 4. Set @p pad to @p{0U}. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02}
 * 5. Set @p spaces to @p{0U}. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_06}
 * 6. Set @p fill to @p{0U}. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_05}
 * 7. Set @p{*after} to @p{0U}. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_01}
 * 8. If @p width is greater than @p len:
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_02}
 *    1. Set @p pad to @p{width - len}.
 * 9. Set @p fits to @p{(len + pad) <= ((size_t)INT_MAX - st->count)}.
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}
 * 10. If @p fits is @p false: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03}
 *     1. Set @p{st->error} to @p{EOVERFLOW}.
 * 11. Otherwise: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_04},
 *     @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_05},
 *     @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_06},
 *     @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}
 *     1. If @p{(spec->flags & FORMAT_FLAG_MINUS)} is not equal to @p{0U}:
 *        @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_04}
 *        1. Set @p{*after} to @p pad.
 *     2. Otherwise, if @p zeros is @p true:
 *        @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_05}
 *        1. Set @p fill to @p pad.
 *     3. Otherwise: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_06}
 *        1. Set @p spaces to @p pad.
 *     4. Call @p{__libc_format_repeat()} with the arguments @p st, @p{' '} and
 *        @p spaces. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}
 *     5. Set @p i to @p{0U}; then while @p i is less than @p prefix_len, repeat
 *        (after each pass: increment @p i):
 *        @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}
 *        1. Call @p{__libc_format_put()} with the arguments @p st and
 *           @p{prefix[i]}.
 *     6. Call @p{__libc_format_repeat()} with the arguments @p st, @p{'0'} and
 *        @p fill. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}
 * 12. Return @p fits. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_03},
 *     @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_BEGIN_07}
 *
 * @calls
 * - strlen()
 * - `__libc_format_repeat()`
 * - `__libc_format_put()`
 */
bool __libc_format_begin(format_state_t *st, const format_spec_t *spec,
                         const char *prefix, size_t body, bool zeros,
                         size_t *after)
{
    size_t prefix_len = strlen(prefix);
    size_t len = prefix_len + body;
    size_t width = (size_t) spec->width;
    size_t pad = 0U;
    size_t spaces = 0U;
    size_t fill = 0U;
    size_t i;
    bool fits;

    *after = 0U;
    if (width > len) {
        pad = width - len;
    }
    fits = (len + pad) <= ((size_t) INT_MAX - st->count);
    if (!fits) {
        st->error = EOVERFLOW;
    } else {
        if ((spec->flags & FORMAT_FLAG_MINUS) != 0U) {
            *after = pad;
        } else if (zeros) {
            fill = pad;
        } else {
            spaces = pad;
        }
        __libc_format_repeat(st, ' ', spaces);
        for (i = 0U; i < prefix_len; i++) {
            __libc_format_put(st, prefix[i]);
        }
        __libc_format_repeat(st, '0', fill);
    }
    return fits;
}

/**
 * @funcname __libc_format_sign
 *
 * @description
 * Gives the sign that starts the result of a signed conversion: @p{-} for a
 * negative value, else @p{+} or a space if the flag @p{+} or space asks for
 * one.
 *
 * @params
 * @table
 * @row{spec, const format_spec_t *, [in] The conversion specification.}
 * @row{negative, bool, [in] Whether the value is negative.}
 * @endtable
 *
 * @return The sign, a string of one byte, or an empty string.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{sign, const char *, The sign}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_01}: If @p negative is @p true,
 *   @p{__libc_format_sign()} shall return @p{"-"}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_01}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_02}: If @p negative is @p false
 *   and @p{FORMAT_FLAG_PLUS} is set in @p{spec->flags},
 *   @p{__libc_format_sign()} shall return @p{"+"}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_02}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_03}: If @p negative is @p false,
 *   @p{FORMAT_FLAG_PLUS} is not set and @p{FORMAT_FLAG_SPACE} is set in
 *   @p{spec->flags}, @p{__libc_format_sign()} shall return @p{" "}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_03}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_04}: If @p negative is @p false
 *   and neither @p{FORMAT_FLAG_PLUS} nor @p{FORMAT_FLAG_SPACE} is set in
 *   @p{spec->flags}, @p{__libc_format_sign()} shall return an empty string.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_01}: If @p negative is @p true,
 *   @p{__libc_format_sign()} shall return @p{"-"}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_01}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_02}: If @p negative is @p false
 *   and @p{FORMAT_FLAG_PLUS} is set in @p{spec->flags},
 *   @p{__libc_format_sign()} shall return @p{"+"}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_02}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_03}: If @p negative is @p false,
 *   @p{FORMAT_FLAG_PLUS} is not set and @p{FORMAT_FLAG_SPACE} is set in
 *   @p{spec->flags}, @p{__libc_format_sign()} shall return @p{" "}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_03}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_04}: If @p negative is @p false
 *   and neither @p{FORMAT_FLAG_PLUS} nor @p{FORMAT_FLAG_SPACE} is set in
 *   @p{spec->flags}, @p{__libc_format_sign()} shall return @p{""}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_04}
 *
 * @design
 * 1. Set @p sign to @p{""}. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_04}
 * 2. If @p negative is @p true: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_01}
 *    1. Set @p sign to @p{"-"}.
 * 3. Otherwise, if @p{(spec->flags & FORMAT_FLAG_PLUS)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_02}
 *    1. Set @p sign to @p{"+"}.
 * 4. Otherwise, if @p{(spec->flags & FORMAT_FLAG_SPACE)} is not equal to
 *    @p{0U}: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_03}
 *    1. Set @p sign to @p{" "}.
 * 5. Return @p sign. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_01},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_02},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_03},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_04}
 *
 * @calls
 * None.
 */
const char *__libc_format_sign(const format_spec_t *spec, bool negative)
{
    const char *sign = "";

    if (negative) {
        sign = "-";
    } else if ((spec->flags & FORMAT_FLAG_PLUS) != 0U) {
        sign = "+";
    } else if ((spec->flags & FORMAT_FLAG_SPACE) != 0U) {
        sign = " ";
    } else {
        /* No sign. */
    }
    return sign;
}

/**
 * @funcname parse_number
 *
 * @description
 * Reads the decimal digits of a number of a conversion specification (an
 * argument number, a field width, a precision), none or more; a value above
 * @p{INT_MAX} stops growing, so that it can't overflow.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{index, size_t *, [in,out] The index of the first digit; then of the byte
 *   after the digits.}
 * @endtable
 *
 * @return The value of the digits, 0 for none, or a value greater than
 * @p{INT_MAX} if theirs is.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, int64_t, The value read}
 * @row{i, size_t, The index of the next byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PARSE_NUMBER_01}: If the decimal digits at
 *   @p{format[*index]}, none or more, have a value of at most @p{INT_MAX},
 *   @p parse_number() shall return that value, 0 for none, and set @p{*index}
 *   to the index of the byte after them.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PARSE_NUMBER_01,
 *     LLRQ_LIBC_FORMAT_PARSE_NUMBER_02}
 * - @hlrid{HLRQ_LIBC_FORMAT_PARSE_NUMBER_02}: If those digits have a value
 *   greater than @p{INT_MAX}, @p parse_number() shall return a value greater
 *   than @p{INT_MAX} and set @p{*index} to the index of the byte after them.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PARSE_NUMBER_01,
 *     LLRQ_LIBC_FORMAT_PARSE_NUMBER_02, LLRQ_LIBC_FORMAT_PARSE_NUMBER_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_NUMBER_01}: @p parse_number() shall read the
 *   bytes from @p{format[*index]} on while they are @p{'0'} to @p{'9'}, set
 *   @p{*index} to the index of the first other byte, and return @p value, which
 *   starts at 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_NUMBER_01,
 *     HLRQ_LIBC_FORMAT_PARSE_NUMBER_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_NUMBER_02}: For each digit read, if @p value
 *   is at most @p{INT_MAX}, @p parse_number() shall set @p value to @p value
 *   times 10 plus the value of the digit.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_NUMBER_01,
 *     HLRQ_LIBC_FORMAT_PARSE_NUMBER_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_NUMBER_03}: For each digit read, if @p value
 *   is greater than @p{INT_MAX}, @p parse_number() shall leave @p value as it
 *   is.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_NUMBER_02}
 *
 * @design
 * 1. Set @p value to @p 0. @llrref{LLRQ_LIBC_FORMAT_PARSE_NUMBER_01}
 * 2. Set @p i to @p{*index}. @llrref{LLRQ_LIBC_FORMAT_PARSE_NUMBER_01}
 * 3. While @p{format[i]} is greater than or equal to @p{'0'} and @p{format[i]}
 *    is less than or equal to @p{'9'}:
 *    @llrref{LLRQ_LIBC_FORMAT_PARSE_NUMBER_01}
 *    1. If @p value is less than or equal to @p{(int64_t)INT_MAX}:
 *       @llrref{LLRQ_LIBC_FORMAT_PARSE_NUMBER_02},
 *       @llrref{LLRQ_LIBC_FORMAT_PARSE_NUMBER_03}
 *       1. Set @p value to
 *          @p{(value * 10) + ((int64_t)format[i] - (int64_t)'0')}.
 *          @llrref{LLRQ_LIBC_FORMAT_PARSE_NUMBER_02}
 *    2. Increment @p i.
 * 4. Set @p{*index} to @p i. @llrref{LLRQ_LIBC_FORMAT_PARSE_NUMBER_01}
 * 5. Return @p value. @llrref{LLRQ_LIBC_FORMAT_PARSE_NUMBER_01}
 *
 * @calls
 * None.
 */
static int64_t parse_number(const char *format, size_t *index)
{
    int64_t value = 0;
    size_t i = *index;

    while ((format[i] >= '0') && (format[i] <= '9')) {
        if (value <= (int64_t) INT_MAX) {
            value = (value * 10) + ((int64_t) format[i] - (int64_t) '0');
        }
        i++;
    }
    *index = i;
    return value;
}

/**
 * @funcname parse_star
 *
 * @description
 * Reads what follows the @p{*} of a field width or a precision: nothing in an
 * unnumbered specification, or the argument number m and the @p{$} of @p{*m$}
 * in a numbered one.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{index, size_t *, [in,out] The index of the byte after the @p{*}; then of
 *   the byte after what was read.}
 * @row{number, uint32_t *, [out] m, or 0 without digits or if they are
 *   invalid.}
 * @endtable
 *
 * @return @p true if nothing or a valid @p{m$} follows the @p{*}, @p false if
 * not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{value, int64_t, The value of the digits}
 * @row{valid, bool, Whether what follows is valid}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PARSE_STAR_01}: If @p{format[*index]} is not a
 *   decimal digit, @p parse_star() shall set @p{*number} to 0 and return
 *   @p true, leaving @p{*index} as it is.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PARSE_STAR_01, LLRQ_LIBC_FORMAT_PARSE_STAR_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_PARSE_STAR_02}: If @p{format[*index]} starts
 *   decimal digits followed by @p{'$'}, whose value is from 1 to @p{NL_ARGMAX},
 *   @p parse_star() shall set @p{*number} to that value and @p{*index} to the
 *   index of the byte after the @p{'$'}, and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PARSE_STAR_01, LLRQ_LIBC_FORMAT_PARSE_STAR_02,
 *     LLRQ_LIBC_FORMAT_PARSE_STAR_03, LLRQ_LIBC_FORMAT_PARSE_STAR_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_PARSE_STAR_03}: If @p{format[*index]} starts
 *   decimal digits that are not followed by @p{'$'}, or whose value is 0 or
 *   greater than @p{NL_ARGMAX}, @p parse_star() shall set @p{*number} to 0 and
 *   @p{*index} to the index of the byte after the digits, and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PARSE_STAR_01, LLRQ_LIBC_FORMAT_PARSE_STAR_02,
 *     LLRQ_LIBC_FORMAT_PARSE_STAR_04, LLRQ_LIBC_FORMAT_PARSE_STAR_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_STAR_01}: @p parse_star() shall set
 *   @p{*number} to 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_STAR_01,
 *     HLRQ_LIBC_FORMAT_PARSE_STAR_02, HLRQ_LIBC_FORMAT_PARSE_STAR_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_STAR_02}: If and only if @p{format[*index]}
 *   is from @p{'0'} to @p{'9'}, @p parse_star() shall call @p parse_number()
 *   once with @p format and the address of the index.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_STAR_02,
 *     HLRQ_LIBC_FORMAT_PARSE_STAR_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_STAR_03}: If the byte after the digits is
 *   @p{'$'} and their value is greater than or equal to 1 and less than or
 *   equal to @p{NL_ARGMAX}, @p parse_star() shall set @p{*number} to that value
 *   and move the index past the @p{'$'}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_STAR_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_STAR_04}: If the byte after the digits is not
 *   @p{'$'}, or their value is less than 1, or greater than @p{NL_ARGMAX},
 *   @p parse_star() shall return @p false.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_STAR_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_STAR_05}: @p parse_star() shall set
 *   @p{*index} to the index reached and return @p true, unless the digits are
 *   invalid.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_STAR_01,
 *     HLRQ_LIBC_FORMAT_PARSE_STAR_02, HLRQ_LIBC_FORMAT_PARSE_STAR_03}
 *
 * @design
 * 1. Set @p i to @p{*index}. @llrref{LLRQ_LIBC_FORMAT_PARSE_STAR_05}
 * 2. Set @p valid to @p true. @llrref{LLRQ_LIBC_FORMAT_PARSE_STAR_05}
 * 3. Set @p{*number} to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_PARSE_STAR_01}
 * 4. If @p{format[i]} is greater than or equal to @p{'0'} and @p{format[i]} is
 *    less than or equal to @p{'9'}: @llrref{LLRQ_LIBC_FORMAT_PARSE_STAR_02}
 *    1. Call @p parse_number() with the arguments @p format and @p{&i}, and
 *       store the result in @p value.
 *    2. If @p{format[i]} is equal to @p{'$'} and @p value is greater than or
 *       equal to @p 1 and @p value is less than or equal to @p{NL_ARGMAX}:
 *       @llrref{LLRQ_LIBC_FORMAT_PARSE_STAR_03}
 *       1. Set @p{*number} to @p{(uint32_t)value}.
 *       2. Increment @p i.
 *    3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_PARSE_STAR_04}
 *       1. Set @p valid to @p false.
 * 5. Set @p{*index} to @p i. @llrref{LLRQ_LIBC_FORMAT_PARSE_STAR_05}
 * 6. Return @p valid. @llrref{LLRQ_LIBC_FORMAT_PARSE_STAR_04},
 *    @llrref{LLRQ_LIBC_FORMAT_PARSE_STAR_05}
 *
 * @calls
 * - parse_number()
 */
static bool parse_star(const char *format, size_t *index, uint32_t *number)
{
    size_t i = *index;
    int64_t value;
    bool valid = true;

    *number = 0U;
    if ((format[i] >= '0') && (format[i] <= '9')) {
        value = parse_number(format, &i);
        if ((format[i] == '$') && (value >= 1) && (value <= NL_ARGMAX)) {
            *number = (uint32_t) value;
            i++;
        } else {
            valid = false;
        }
    }
    *index = i;
    return valid;
}

/**
 * @funcname flag_bit
 *
 * @description
 * Gives the bit of @p{format_spec_t}'s member @p flags that a flag character of
 * a conversion specification stands for.
 *
 * @params
 * @table
 * @row{c, char, [in] A byte of the format.}
 * @endtable
 *
 * @return The bit of the flag, or 0 if the byte is not a flag.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bit, uint32_t, The bit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_FLAG_BIT_01}: If @p c is a flag character,
 *   @p flag_bit() shall return its bit: @p{FORMAT_FLAG_MINUS} for @p{'-'},
 *   @p{FORMAT_FLAG_PLUS} for @p{'+'}, @p{FORMAT_FLAG_SPACE} for @p{' '},
 *   @p{FORMAT_FLAG_HASH} for @p{'#'}, @p{FORMAT_FLAG_ZERO} for @p{'0'},
 *   @p{FORMAT_FLAG_QUOTE} for @p{'\''}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLAG_BIT_01}
 * - @hlrid{HLRQ_LIBC_FORMAT_FLAG_BIT_02}: If @p c is not one of @p{'-'},
 *   @p{'+'}, @p{' '}, @p{'#'}, @p{'0'} and @p{'\''}, @p flag_bit() shall
 *   return 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_FLAG_BIT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_FLAG_BIT_01}: @p flag_bit() shall return
 *   @p{FORMAT_FLAG_MINUS} for @p{'-'}, @p{FORMAT_FLAG_PLUS} for @p{'+'},
 *   @p{FORMAT_FLAG_SPACE} for @p{' '}, @p{FORMAT_FLAG_HASH} for @p{'#'},
 *   @p{FORMAT_FLAG_ZERO} for @p{'0'}, @p{FORMAT_FLAG_QUOTE} for @p{'\''}.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLAG_BIT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_FLAG_BIT_02}: For any other @p c, @p flag_bit()
 *   shall return 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_FLAG_BIT_02}
 *
 * @design
 * 1. Depending on @p c: @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_01},
 *    @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_02}
 *    1. Case @p{'-'}: @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_01}
 *       1. Set @p bit to @p{FORMAT_FLAG_MINUS}.
 *       2. Leave the switch.
 *    2. Case @p{'+'}: @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_01}
 *       1. Set @p bit to @p{FORMAT_FLAG_PLUS}.
 *       2. Leave the switch.
 *    3. Case @p{' '}: @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_01}
 *       1. Set @p bit to @p{FORMAT_FLAG_SPACE}.
 *       2. Leave the switch.
 *    4. Case @p{'#'}: @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_01}
 *       1. Set @p bit to @p{FORMAT_FLAG_HASH}.
 *       2. Leave the switch.
 *    5. Case @p{'0'}: @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_01}
 *       1. Set @p bit to @p{FORMAT_FLAG_ZERO}.
 *       2. Leave the switch.
 *    6. Case @p{'\''}: @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_01}
 *       1. Set @p bit to @p{FORMAT_FLAG_QUOTE}.
 *       2. Leave the switch.
 *    7. Otherwise (default): @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_02}
 *       1. Set @p bit to @p{0U}.
 *       2. Leave the switch.
 * 2. Return @p bit. @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_01},
 *    @llrref{LLRQ_LIBC_FORMAT_FLAG_BIT_02}
 *
 * @calls
 * None.
 */
static uint32_t flag_bit(char c)
{
    uint32_t bit;

    switch (c) {
        case '-':
            bit = FORMAT_FLAG_MINUS;
            break;
        case '+':
            bit = FORMAT_FLAG_PLUS;
            break;
        case ' ':
            bit = FORMAT_FLAG_SPACE;
            break;
        case '#':
            bit = FORMAT_FLAG_HASH;
            break;
        case '0':
            bit = FORMAT_FLAG_ZERO;
            break;
        case '\'':
            bit = FORMAT_FLAG_QUOTE;
            break;
        default:
            bit = 0U;
            break;
    }
    return bit;
}

/**
 * @funcname __libc_format_length
 *
 * @description
 * Reads the length modifier of a conversion specification, if there is one: for
 * the functions of formatted output and those of formatted input (sscanf()).
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{index, size_t *, [in,out] The index of the byte where a length modifier
 *   may start; then of the byte after it.}
 * @endtable
 *
 * @return The length modifier, or @p{FORMAT_LENGTH_NONE}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{length, format_length_e, The length modifier}
 * @row{i, size_t, The index of the next byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01}: If @p{format[*index]}
 *   starts a length modifier, @p{__libc_format_length()} shall return it, the
 *   longest that matches: @p{FORMAT_LENGTH_HH} for @p{hh}, @p{FORMAT_LENGTH_H}
 *   for @p{h}, @p{FORMAT_LENGTH_LL} for @p{ll}, @p{FORMAT_LENGTH_L} for @p{l},
 *   @p{FORMAT_LENGTH_J} for @p{j}, @p{FORMAT_LENGTH_Z} for @p{z},
 *   @p{FORMAT_LENGTH_T} for @p{t} and @p{FORMAT_LENGTH_BIG_L} for @p{L}, and
 *   add its length to @p{*index}.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_03,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_04,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02}: If @p{format[*index]} is
 *   none of @p{'h'}, @p{'l'}, @p{'j'}, @p{'z'}, @p{'t'} and @p{'L'},
 *   @p{__libc_format_length()} shall return @p{FORMAT_LENGTH_NONE}, leaving
 *   @p{*index} as it is.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_008}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01}: If @p{format[*index]} and
 *   the byte after it are @p{'h'}, @p{__libc_format_length()} shall return
 *   @p{FORMAT_LENGTH_HH} and add 2 to @p{*index}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02}: If @p{format[*index]} is
 *   @p{'h'} and the byte after it is not, @p{__libc_format_length()} shall
 *   return @p{FORMAT_LENGTH_H} and add 1 to @p{*index}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_03}: If @p{format[*index]} and
 *   the byte after it are @p{'l'}, @p{__libc_format_length()} shall return
 *   @p{FORMAT_LENGTH_LL} and add 2 to @p{*index}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_04}: If @p{format[*index]} is
 *   @p{'l'} and the byte after it is not, @p{__libc_format_length()} shall
 *   return @p{FORMAT_LENGTH_L} and add 1 to @p{*index}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05}: If @p{format[*index]} is
 *   @p{'j'}, @p{'z'}, @p{'t'} or @p{'L'}, @p{__libc_format_length()} shall
 *   return @p{FORMAT_LENGTH_J}, @p{FORMAT_LENGTH_Z}, @p{FORMAT_LENGTH_T} or
 *   @p{FORMAT_LENGTH_BIG_L} and add 1 to @p{*index}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_06}: For any other
 *   @p{format[*index]}, @p{__libc_format_length()} shall return
 *   @p{FORMAT_LENGTH_NONE} and leave @p{*index} as it is.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02}
 *
 * @design
 * 1. Set @p i to @p{*index}. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_03},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_04},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_06}
 * 2. Depending on @p{format[i]}:
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_03},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_04},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_06}
 *    1. Case @p{'h'}: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01},
 *       @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02}
 *       1. If @p{format[i + 1U]} is equal to @p{'h'}:
 *          @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01}
 *          1. Set @p length to @p{FORMAT_LENGTH_HH}.
 *          2. Increment @p i.
 *       2. Otherwise: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02}
 *          1. Set @p length to @p{FORMAT_LENGTH_H}.
 *       3. Increment @p i.
 *       4. Leave the switch.
 *    2. Case @p{'l'}: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_03},
 *       @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_04}
 *       1. If @p{format[i + 1U]} is equal to @p{'l'}:
 *          @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_03}
 *          1. Set @p length to @p{FORMAT_LENGTH_LL}.
 *          2. Increment @p i.
 *       2. Otherwise: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_04}
 *          1. Set @p length to @p{FORMAT_LENGTH_L}.
 *       3. Increment @p i.
 *       4. Leave the switch.
 *    3. Case @p{'j'}: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05}
 *       1. Set @p length to @p{FORMAT_LENGTH_J}.
 *       2. Increment @p i.
 *       3. Leave the switch.
 *    4. Case @p{'z'}: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05}
 *       1. Set @p length to @p{FORMAT_LENGTH_Z}.
 *       2. Increment @p i.
 *       3. Leave the switch.
 *    5. Case @p{'t'}: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05}
 *       1. Set @p length to @p{FORMAT_LENGTH_T}.
 *       2. Increment @p i.
 *       3. Leave the switch.
 *    6. Case @p{'L'}: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05}
 *       1. Set @p length to @p{FORMAT_LENGTH_BIG_L}.
 *       2. Increment @p i.
 *       3. Leave the switch.
 *    7. Otherwise (default): @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_06}
 *       1. Set @p length to @p{FORMAT_LENGTH_NONE}.
 *       2. Leave the switch.
 * 3. Set @p{*index} to @p i. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_03},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_04},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_06}
 * 4. Return @p length. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_01},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_02},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_03},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_04},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_05},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_LENGTH_06}
 *
 * @calls
 * None.
 */
format_length_e __libc_format_length(const char *format, size_t *index)
{
    format_length_e length;
    size_t i = *index;

    switch (format[i]) {
        case 'h':
            if (format[i + 1U] == 'h') {
                length = FORMAT_LENGTH_HH;
                i++;
            } else {
                length = FORMAT_LENGTH_H;
            }
            i++;
            break;
        case 'l':
            if (format[i + 1U] == 'l') {
                length = FORMAT_LENGTH_LL;
                i++;
            } else {
                length = FORMAT_LENGTH_L;
            }
            i++;
            break;
        case 'j':
            length = FORMAT_LENGTH_J;
            i++;
            break;
        case 'z':
            length = FORMAT_LENGTH_Z;
            i++;
            break;
        case 't':
            length = FORMAT_LENGTH_T;
            i++;
            break;
        case 'L':
            length = FORMAT_LENGTH_BIG_L;
            i++;
            break;
        default:
            length = FORMAT_LENGTH_NONE;
            break;
    }
    *index = i;
    return length;
}

/**
 * @funcname arg_type
 *
 * @description
 * Gives the type of the argument that a conversion specification converts, from
 * its conversion character and its length modifier.
 *
 * @params
 * @table
 * @row{spec, const format_spec_t *, [in] The conversion specification.}
 * @endtable
 *
 * @return The type of the argument, or @p{FORMAT_ARG_NONE} if the specification
 * is invalid.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{types, static const format_arg_e[7][9], The type of the argument of each
 *   row of conversions, for each length modifier, @p{FORMAT_ARG_NONE} where it
 *   doesn't apply}
 * @row{type, format_arg_e, The type}
 * @row{row, uint32_t, The row of the conversion character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_ARG_TYPE_01}: If the conversion character
 *   @p{spec->conversion} takes the length modifier @p{spec->length},
 *   @p arg_type() shall return the type of its argument: @p{%%d} and @p{%%i}:
 *   @p{int} (no length modifier, @p{hh}, @p{h}), @p{long} (@p{l}),
 *   @p{long long} (@p{ll}), @p{intmax_t} (@p{j}) and @p{ptrdiff_t} (@p{z},
 *   @p{t}); @p{%%o}, @p{%%u}, @p{%%x} and @p{%%X}: the unsigned types of those
 *   and @p{size_t}; @p{%%a}, @p{%%A}, @p{%%e}, @p{%%E}, @p{%%f}, @p{%%F},
 *   @p{%%g} and @p{%%G}: @p{double} (none, @p{l}) and @p{long double} (@p{L});
 *   @p{%%c}: @p{int} (none) and @p{wint_t} (@p{l}); @p{%%s}: a pointer to
 *   @p{char} (none) or to @p{wchar_t} (@p{l}); @p{%%p}: a pointer to @p{void}
 *   (none); @p{%%n}: a pointer to @p{int} (none), @p{signed char} (@p{hh}),
 *   @p{short} (@p{h}), @p{long} (@p{l}), @p{long long} (@p{ll}), @p{intmax_t}
 *   (@p{j}) or @p{ptrdiff_t} (@p{z}, @p{t}).
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_ARG_TYPE_01, LLRQ_LIBC_FORMAT_ARG_TYPE_02}
 * - @hlrid{HLRQ_LIBC_FORMAT_ARG_TYPE_02}: If @p{spec->conversion} is not a
 *   conversion character, or it doesn't take @p{spec->length}, @p arg_type()
 *   shall return @p{FORMAT_ARG_NONE}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_ARG_TYPE_01, LLRQ_LIBC_FORMAT_ARG_TYPE_02,
 *     LLRQ_LIBC_FORMAT_ARG_TYPE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_ARG_TYPE_01}: @p arg_type() shall take the row of
 *   @p types of @p{spec->conversion}: 0 for @p{%%d} and @p{%%i}, 1 for @p{%%o},
 *   @p{%%u}, @p{%%x} and @p{%%X}, 2 for @p{%%a}, @p{%%A}, @p{%%e}, @p{%%E},
 *   @p{%%f}, @p{%%F}, @p{%%g} and @p{%%G}, 3 for @p{%%c}, 4 for @p{%%s}, 5 for
 *   @p{%%p} and 6 for @p{%%n}.
 *   @traced_from{HLRQ_LIBC_FORMAT_ARG_TYPE_01, HLRQ_LIBC_FORMAT_ARG_TYPE_02}
 * - @llrid{LLRQ_LIBC_FORMAT_ARG_TYPE_02}: If the row is less than 7,
 *   @p arg_type() shall return the element of @p types in that row and in the
 *   column of @p{spec->length}, which is: @p{%%d} and @p{%%i}: @p{int} (no
 *   length modifier, @p{hh}, @p{h}), @p{long} (@p{l}), @p{long long} (@p{ll}),
 *   @p{intmax_t} (@p{j}) and @p{ptrdiff_t} (@p{z}, @p{t}); @p{%%o}, @p{%%u},
 *   @p{%%x} and @p{%%X}: the unsigned types of those and @p{size_t}; @p{%%a},
 *   @p{%%A}, @p{%%e}, @p{%%E}, @p{%%f}, @p{%%F}, @p{%%g} and @p{%%G}:
 *   @p{double} (none, @p{l}) and @p{long double} (@p{L}); @p{%%c}: @p{int}
 *   (none) and @p{wint_t} (@p{l}); @p{%%s}: a pointer to @p{char} (none) or to
 *   @p{wchar_t} (@p{l}); @p{%%p}: a pointer to @p{void} (none); @p{%%n}: a
 *   pointer to @p{int} (none), @p{signed char} (@p{hh}), @p{short} (@p{h}),
 *   @p{long} (@p{l}), @p{long long} (@p{ll}), @p{intmax_t} (@p{j}) or
 *   @p{ptrdiff_t} (@p{z}, @p{t}); and @p{FORMAT_ARG_NONE} for the other length
 *   modifiers.
 *   @traced_from{HLRQ_LIBC_FORMAT_ARG_TYPE_01, HLRQ_LIBC_FORMAT_ARG_TYPE_02}
 * - @llrid{LLRQ_LIBC_FORMAT_ARG_TYPE_03}: For any other @p{spec->conversion},
 *   @p arg_type() shall return @p{FORMAT_ARG_NONE}.
 *   @traced_from{HLRQ_LIBC_FORMAT_ARG_TYPE_02}
 *
 * @design
 * 1. Set @p type to @p{FORMAT_ARG_NONE}. @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_03}
 * 2. Depending on @p{spec->conversion}: @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_01},
 *    @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_03}
 *    1. Case @p{'d'} or @p{'i'}: @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_01}
 *       1. Set @p row to @p{0U}.
 *       2. Leave the switch.
 *    2. Case @p{'o'}, @p{'u'}, @p{'x'} or @p{'X'}:
 *       @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_01}
 *       1. Set @p row to @p{1U}.
 *       2. Leave the switch.
 *    3. Case @p{'a'}, @p{'A'}, @p{'e'}, @p{'E'}, @p{'f'}, @p{'F'}, @p{'g'} or
 *       @p{'G'}: @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_01}
 *       1. Set @p row to @p{2U}.
 *       2. Leave the switch.
 *    4. Case @p{'c'}: @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_01}
 *       1. Set @p row to @p{3U}.
 *       2. Leave the switch.
 *    5. Case @p{'s'}: @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_01}
 *       1. Set @p row to @p{4U}.
 *       2. Leave the switch.
 *    6. Case @p{'p'}: @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_01}
 *       1. Set @p row to @p{5U}.
 *       2. Leave the switch.
 *    7. Case @p{'n'}: @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_01}
 *       1. Set @p row to @p{6U}.
 *       2. Leave the switch.
 *    8. Otherwise (default): @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_03}
 *       1. Set @p row to @p{7U}.
 *       2. Leave the switch.
 * 3. If @p row is less than @p{7U}: @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_02}
 *    1. Set @p type to @p{types[row][(uint32_t)spec->length]}.
 * 4. Return @p type. @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_02},
 *    @llrref{LLRQ_LIBC_FORMAT_ARG_TYPE_03}
 *
 * @calls
 * None.
 */
static format_arg_e arg_type(const format_spec_t *spec)
{
    static const format_arg_e types[7][9] = {
        { FORMAT_ARG_INT, FORMAT_ARG_INT, FORMAT_ARG_INT, FORMAT_ARG_LONG,
          FORMAT_ARG_LLONG, FORMAT_ARG_INTMAX, FORMAT_ARG_PTRDIFF,
          FORMAT_ARG_PTRDIFF, FORMAT_ARG_NONE },
        { FORMAT_ARG_UINT, FORMAT_ARG_UINT, FORMAT_ARG_UINT,
          FORMAT_ARG_ULONG, FORMAT_ARG_ULLONG, FORMAT_ARG_UINTMAX,
          FORMAT_ARG_SIZE, FORMAT_ARG_SIZE, FORMAT_ARG_NONE },
        { FORMAT_ARG_DOUBLE, FORMAT_ARG_NONE, FORMAT_ARG_NONE,
          FORMAT_ARG_DOUBLE, FORMAT_ARG_NONE, FORMAT_ARG_NONE,
          FORMAT_ARG_NONE, FORMAT_ARG_NONE, FORMAT_ARG_LDOUBLE },
        { FORMAT_ARG_INT, FORMAT_ARG_NONE, FORMAT_ARG_NONE, FORMAT_ARG_WINT,
          FORMAT_ARG_NONE, FORMAT_ARG_NONE, FORMAT_ARG_NONE,
          FORMAT_ARG_NONE, FORMAT_ARG_NONE },
        { FORMAT_ARG_STRING, FORMAT_ARG_NONE, FORMAT_ARG_NONE,
          FORMAT_ARG_WSTRING, FORMAT_ARG_NONE, FORMAT_ARG_NONE,
          FORMAT_ARG_NONE, FORMAT_ARG_NONE, FORMAT_ARG_NONE },
        { FORMAT_ARG_POINTER, FORMAT_ARG_NONE, FORMAT_ARG_NONE,
          FORMAT_ARG_NONE, FORMAT_ARG_NONE, FORMAT_ARG_NONE,
          FORMAT_ARG_NONE, FORMAT_ARG_NONE, FORMAT_ARG_NONE },
        { FORMAT_ARG_PINT, FORMAT_ARG_PSCHAR, FORMAT_ARG_PSHORT,
          FORMAT_ARG_PLONG, FORMAT_ARG_PLLONG, FORMAT_ARG_PINTMAX,
          FORMAT_ARG_PPTRDIFF, FORMAT_ARG_PPTRDIFF, FORMAT_ARG_NONE }
    };
    format_arg_e type = FORMAT_ARG_NONE;
    uint32_t row;

    switch (spec->conversion) {
        case 'd':
        case 'i':
            row = 0U;
            break;
        case 'o':
        case 'u':
        case 'x':
        case 'X':
            row = 1U;
            break;
        case 'a':
        case 'A':
        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'g':
        case 'G':
            row = 2U;
            break;
        case 'c':
            row = 3U;
            break;
        case 's':
            row = 4U;
            break;
        case 'p':
            row = 5U;
            break;
        case 'n':
            row = 6U;
            break;
        default:
            row = 7U;
            break;
    }
    if (row < 7U) {
        type = types[row][(uint32_t) spec->length];
    }
    return type;
}

/**
 * @funcname parse_spec
 *
 * @description
 * Reads a conversion specification, from the byte after its @p{%}: its argument
 * number @p{n$}, its flags, its field width, its precision, its length modifier
 * and its conversion character, and checks it.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format.}
 * @row{start, size_t, [in] The index of the byte after the @p{%}.}
 * @row{spec, format_spec_t *, [out] The specification.}
 * @row{next, size_t *, [out] The index of the byte after its conversion
 *   character, or of the null byte that ends the format.}
 * @endtable
 *
 * @return 0 for a valid specification, @p{EINVAL} for an invalid one, or
 * @p{EOVERFLOW} if its field width or precision is greater than @p{INT_MAX}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the next byte}
 * @row{value, int64_t, The digits after the @p{%}}
 * @row{width, int64_t, The field width}
 * @row{precision, int64_t, The precision}
 * @row{bit, uint32_t, The bit of a flag}
 * @row{valid, bool, Whether the specification is valid so far}
 * @row{more, bool, Whether flags and a field width may follow}
 * @row{error, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PARSE_SPEC_01}: If the conversion specification
 *   after the @p{%} at @p{format[start - 1U]} is valid and its field width and
 *   precision are at most @p{INT_MAX}, @p parse_spec() shall store in @p{*spec}
 *   its argument number n of @p{%%n$} (0 without one), its flags, its field
 *   width (0 without one), its precision (@p{FORMAT_NO_PRECISION} without one,
 *   0 for a lone @p{'.'}), whether each of them is @p{*} and the m of its
 *   @p{*m$} (0 without one), its length modifier and its conversion character,
 *   set @p{*next} to the index of the byte after the conversion character, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PARSE_SPEC_01, LLRQ_LIBC_FORMAT_PARSE_SPEC_02,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_03, LLRQ_LIBC_FORMAT_PARSE_SPEC_04,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_06, LLRQ_LIBC_FORMAT_PARSE_SPEC_07,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_08, LLRQ_LIBC_FORMAT_PARSE_SPEC_09,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_10, LLRQ_LIBC_FORMAT_PARSE_SPEC_11,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_14}
 * - @hlrid{HLRQ_LIBC_FORMAT_PARSE_SPEC_02}: If that specification has an
 *   argument number greater than @p{NL_ARGMAX}, a @p{*} followed by digits that
 *   are not a valid @p{m$}, a conversion character that is not one or that
 *   doesn't take its length modifier, or no conversion character before the end
 *   of the format, @p parse_spec() shall return @p{EINVAL}, with @p{*next} the
 *   index of the byte after what it read.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PARSE_SPEC_01, LLRQ_LIBC_FORMAT_PARSE_SPEC_02,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_03, LLRQ_LIBC_FORMAT_PARSE_SPEC_04,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_05, LLRQ_LIBC_FORMAT_PARSE_SPEC_06,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_07, LLRQ_LIBC_FORMAT_PARSE_SPEC_08,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_09, LLRQ_LIBC_FORMAT_PARSE_SPEC_10,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_11, LLRQ_LIBC_FORMAT_PARSE_SPEC_12}
 * - @hlrid{HLRQ_LIBC_FORMAT_PARSE_SPEC_03}: If that specification is valid and
 *   its field width or its precision is greater than @p{INT_MAX},
 *   @p parse_spec() shall return @p{EOVERFLOW}, with @p{*next} the index of the
 *   byte after its conversion character.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PARSE_SPEC_01, LLRQ_LIBC_FORMAT_PARSE_SPEC_02,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_03, LLRQ_LIBC_FORMAT_PARSE_SPEC_04,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_06, LLRQ_LIBC_FORMAT_PARSE_SPEC_07,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_08, LLRQ_LIBC_FORMAT_PARSE_SPEC_09,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_10, LLRQ_LIBC_FORMAT_PARSE_SPEC_11,
 *     LLRQ_LIBC_FORMAT_PARSE_SPEC_13}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_01}: @p parse_spec() shall set
 *   @p{spec->position}, @p{spec->flags}, @p{spec->width_arg} and
 *   @p{spec->precision_arg} to 0 and @p{spec->width_star} and
 *   @p{spec->precision_star} to @p false.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_02}: If and only if @p{format[start]} is
 *   from @p{'1'} to @p{'9'}, @p parse_spec() shall call @p parse_number() once
 *   to read the digits there.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_03}: If those digits are not followed by
 *   @p{'$'}, @p parse_spec() shall take their value as the field width, and
 *   read no flags and no field width after them.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_04}: If those digits are followed by
 *   @p{'$'} and their value is at most @p{NL_ARGMAX}, @p parse_spec() shall set
 *   @p{spec->position} to their value and move past the @p{'$'}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_05}: If those digits are followed by
 *   @p{'$'} and their value is greater than @p{NL_ARGMAX}, @p parse_spec()
 *   shall take the specification as invalid and move past the @p{'$'}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_06}: Unless the digits at
 *   @p{format[start]} were a field width (not followed by @p{'$'}),
 *   @p parse_spec() shall call @p flag_bit() for each byte that follows,
 *   setting its result in @p{spec->flags} while it is not 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_07}: If the digits at @p{format[start]}
 *   were not a field width and a @p{'*'} follows the flags, @p parse_spec()
 *   shall set @p{spec->width_star} to @p true, move past the @p{'*'}, call
 *   @p parse_star() once with @p format, the index and the address of
 *   @p{spec->width_arg}, and take the specification as invalid if it returns
 *   @p false.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_08}: If the digits at @p{format[start]}
 *   were not a field width and no @p{'*'} follows the flags, @p parse_spec()
 *   shall call @p parse_number() once and take its result as the field width.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_09}: If and only if the byte reached is
 *   @p{'.'} and a @p{'*'} follows it, @p parse_spec() shall move past both, set
 *   @p{spec->precision_star} to @p true, call @p parse_star() once with
 *   @p format, the index and the address of @p{spec->precision_arg}, and take
 *   the specification as invalid if it returns @p false.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_10}: If and only if the byte reached is
 *   @p{'.'} and no @p{'*'} follows it, @p parse_spec() shall move past the
 *   @p{'.'}, call @p parse_number() once and take its result as the precision;
 *   else the precision is @p{FORMAT_NO_PRECISION}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_11}: @p parse_spec() shall then set
 *   @p{spec->length} to the result of @p{__libc_format_length()}, called once,
 *   @p{spec->conversion} to the byte reached, move past it unless it is
 *   @p{'\0'}, and set @p{*next} to the index reached.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01,
 *     HLRQ_LIBC_FORMAT_PARSE_SPEC_02, HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_12}: If the specification is invalid, or
 *   it is valid and @p arg_type(), called once with @p spec, returns
 *   @p{FORMAT_ARG_NONE}, @p parse_spec() shall set @p{spec->width} to 0 and
 *   @p{spec->precision} to @p{FORMAT_NO_PRECISION}, and return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_13}: If the specification is valid,
 *   @p arg_type() doesn't return @p{FORMAT_ARG_NONE} and the field width or the
 *   precision is greater than @p{INT_MAX}, @p parse_spec() shall set
 *   @p{spec->width} to 0 and @p{spec->precision} to @p{FORMAT_NO_PRECISION},
 *   and return @p{EOVERFLOW}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PARSE_SPEC_14}: If the specification is valid,
 *   @p arg_type() doesn't return @p{FORMAT_ARG_NONE} and the field width and
 *   the precision are at most @p{INT_MAX}, @p parse_spec() shall store them in
 *   @p{spec->width} and @p{spec->precision}, and return 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_PARSE_SPEC_01}
 *
 * @design
 * 1. Set @p i to @p start. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_11}
 * 2. Set @p width to @p 0. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_08}
 * 3. Set @p precision to @p{FORMAT_NO_PRECISION}.
 *    @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_10}
 * 4. Set @p valid to @p true. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_12},
 *    @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_13},
 *    @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_14}
 * 5. Set @p more to @p true. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_06}
 * 6. Set @p error to @p 0. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_14}
 * 7. Set @p{spec->position} to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_01}
 * 8. Set @p{spec->flags} to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_01}
 * 9. Set @p{spec->width_star} to @p false.
 *    @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_01}
 * 10. Set @p{spec->width_arg} to @p{0U}.
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_01}
 * 11. Set @p{spec->precision_star} to @p false.
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_01}
 * 12. Set @p{spec->precision_arg} to @p{0U}.
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_01}
 * 13. If @p{format[i]} is greater than or equal to @p{'1'} and @p{format[i]} is
 *     less than or equal to @p{'9'}: @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_02}
 *     1. Call @p parse_number() with the arguments @p format and @p{&i}, and
 *        store the result in @p value.
 *     2. If @p{format[i]} is not equal to @p{'$'}:
 *        @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_03}
 *        1. Set @p width to @p value.
 *        2. Set @p more to @p false.
 *     3. Otherwise, if @p value is less than or equal to @p{NL_ARGMAX}:
 *        @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_04}
 *        1. Set @p{spec->position} to @p{(uint32_t)value}.
 *        2. Increment @p i.
 *     4. Otherwise: @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_05}
 *        1. Set @p valid to @p false.
 *        2. Increment @p i.
 * 14. If @p more is @p true: @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_06},
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_07},
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_08}
 *     1. Call @p flag_bit() with the argument @p{format[i]}, and store the
 *        result in @p bit. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_06}
 *     2. While @p bit is not equal to @p{0U}:
 *        @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_06}
 *        1. Set the bits @p bit in @p{spec->flags}.
 *        2. Increment @p i.
 *        3. Call @p flag_bit() with the argument @p{format[i]}, and store the
 *           result in @p bit.
 *     3. If @p{format[i]} is equal to @p{'*'}:
 *        @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_07}
 *        1. Set @p{spec->width_star} to @p true.
 *        2. Increment @p i.
 *        3. Call @p parse_star() with the arguments @p format, @p{&i} and
 *           @p{&spec->width_arg}, and set @p valid to the result and @p valid.
 *     4. Otherwise: @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_08}
 *        1. Call @p parse_number() with the arguments @p format and @p{&i}, and
 *           store the result in @p width.
 * 15. If @p{format[i]} is equal to @p{'.'}:
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_09},
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_10}
 *     1. Increment @p i.
 *     2. If @p{format[i]} is equal to @p{'*'}:
 *        @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_09}
 *        1. Set @p{spec->precision_star} to @p true.
 *        2. Increment @p i.
 *        3. Call @p parse_star() with the arguments @p format, @p{&i} and
 *           @p{&spec->precision_arg}, and set @p valid to the result and
 *           @p valid.
 *     3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_10}
 *        1. Call @p parse_number() with the arguments @p format and @p{&i}, and
 *           store the result in @p precision.
 * 16. Call @p{__libc_format_length()} with the arguments @p format and @p{&i},
 *     and store the result in @p{spec->length}.
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_11}
 * 17. Set @p{spec->conversion} to @p{format[i]}.
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_11}
 * 18. If @p{format[i]} is not equal to @p{'\0'}:
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_11}
 *     1. Increment @p i.
 * 19. Set @p{spec->width} to @p 0. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_12},
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_13}
 * 20. Set @p{spec->precision} to @p{FORMAT_NO_PRECISION}.
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_12},
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_13}
 * 21. If @p valid is @p false, or the result of @p arg_type() with the argument
 *     @p spec is equal to @p{FORMAT_ARG_NONE}:
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_12}
 *     1. Set @p error to @p{EINVAL}.
 * 22. Otherwise, if @p width is greater than @p{INT_MAX} or @p precision is
 *     greater than @p{INT_MAX}: @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_13}
 *     1. Set @p error to @p{EOVERFLOW}.
 * 23. Otherwise: @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_14}
 *     1. Set @p{spec->width} to @p{(int32_t)width}.
 *     2. Set @p{spec->precision} to @p{(int32_t)precision}.
 * 24. Set @p{*next} to @p i. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_11}
 * 25. Return @p error. @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_12},
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_13},
 *     @llrref{LLRQ_LIBC_FORMAT_PARSE_SPEC_14}
 *
 * @calls
 * - parse_number()
 * - flag_bit()
 * - parse_star()
 * - `__libc_format_length()`
 * - arg_type()
 */
static int32_t parse_spec(const char *format, size_t start,
                          format_spec_t *spec, size_t *next)
{
    size_t i = start;
    int64_t value;
    int64_t width = 0;
    int64_t precision = FORMAT_NO_PRECISION;
    uint32_t bit;
    bool valid = true;
    bool more = true;
    int32_t error = 0;

    spec->position = 0U;
    spec->flags = 0U;
    spec->width_star = false;
    spec->width_arg = 0U;
    spec->precision_star = false;
    spec->precision_arg = 0U;
    if ((format[i] >= '1') && (format[i] <= '9')) {
        value = parse_number(format, &i);
        if (format[i] != '$') {
            width = value;
            more = false;
        } else if (value <= NL_ARGMAX) {
            spec->position = (uint32_t) value;
            i++;
        } else {
            valid = false;
            i++;
        }
    }
    if (more) {
        bit = flag_bit(format[i]);
        while (bit != 0U) {
            spec->flags |= bit;
            i++;
            bit = flag_bit(format[i]);
        }
        if (format[i] == '*') {
            spec->width_star = true;
            i++;
            valid = parse_star(format, &i, &spec->width_arg) && valid;
        } else {
            width = parse_number(format, &i);
        }
    }
    if (format[i] == '.') {
        i++;
        if (format[i] == '*') {
            spec->precision_star = true;
            i++;
            valid = parse_star(format, &i, &spec->precision_arg) && valid;
        } else {
            precision = parse_number(format, &i);
        }
    }
    spec->length = __libc_format_length(format, &i);
    spec->conversion = format[i];
    if (format[i] != '\0') {
        i++;
    }
    spec->width = 0;
    spec->precision = FORMAT_NO_PRECISION;
    if (!valid || (arg_type(spec) == FORMAT_ARG_NONE)) {
        error = EINVAL;
    } else if ((width > INT_MAX) || (precision > INT_MAX)) {
        error = EOVERFLOW;
    } else {
        spec->width = (int32_t) width;
        spec->precision = (int32_t) precision;
    }
    *next = i;
    return error;
}

/**
 * @funcname record_type
 *
 * @description
 * Records the type of a numbered argument that a conversion specification
 * takes, and checks that it is the type that the other specifications give it.
 *
 * @params
 * @table
 * @row{scan, format_scan_t *, [in,out] What the format says of its arguments.}
 * @row{number, uint32_t, [in] The argument number, at most @p{NL_ARGMAX}; 0 for
 *   a @p{*} without @p{m$} in a numbered specification.}
 * @row{type, format_arg_e, [in] Its type.}
 * @endtable
 *
 * @return @p true if the argument number is valid and the type the one
 * recorded, if any; @p false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{valid, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_RECORD_TYPE_01}: If @p number is 0,
 *   @p record_type() shall return @p false, leaving @p{*scan} as it is.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_RECORD_TYPE_01,
 *     LLRQ_LIBC_FORMAT_RECORD_TYPE_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_RECORD_TYPE_02}: If @p number is not 0 and no type
 *   is recorded for it, @p record_type() shall record @p type for it, raise
 *   @p{scan->count} to @p number if it is less, and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_RECORD_TYPE_01,
 *     LLRQ_LIBC_FORMAT_RECORD_TYPE_02, LLRQ_LIBC_FORMAT_RECORD_TYPE_04,
 *     LLRQ_LIBC_FORMAT_RECORD_TYPE_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_RECORD_TYPE_03}: If @p number is not 0 and @p type
 *   is recorded for it, @p record_type() shall raise @p{scan->count} to
 *   @p number if it is less, and return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_RECORD_TYPE_01,
 *     LLRQ_LIBC_FORMAT_RECORD_TYPE_03, LLRQ_LIBC_FORMAT_RECORD_TYPE_04,
 *     LLRQ_LIBC_FORMAT_RECORD_TYPE_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_RECORD_TYPE_04}: If @p number is not 0 and another
 *   type is recorded for it, @p record_type() shall raise @p{scan->count} to
 *   @p number if it is less, and return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_RECORD_TYPE_01,
 *     LLRQ_LIBC_FORMAT_RECORD_TYPE_03, LLRQ_LIBC_FORMAT_RECORD_TYPE_04,
 *     LLRQ_LIBC_FORMAT_RECORD_TYPE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_RECORD_TYPE_01}: @p record_type() shall set
 *   @p valid to @p true if @p number is not 0 and to @p false if it is.
 *   @traced_from{HLRQ_LIBC_FORMAT_RECORD_TYPE_01,
 *     HLRQ_LIBC_FORMAT_RECORD_TYPE_02, HLRQ_LIBC_FORMAT_RECORD_TYPE_03,
 *     HLRQ_LIBC_FORMAT_RECORD_TYPE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_RECORD_TYPE_02}: If @p number is not 0 and
 *   @p{scan->types[number - 1U]} is @p{FORMAT_ARG_NONE}, @p record_type() shall
 *   set it to @p type.
 *   @traced_from{HLRQ_LIBC_FORMAT_RECORD_TYPE_02}
 * - @llrid{LLRQ_LIBC_FORMAT_RECORD_TYPE_03}: If @p number is not 0 and
 *   @p{scan->types[number - 1U]} is not @p{FORMAT_ARG_NONE}, @p record_type()
 *   shall set @p valid to @p true if it is @p type and to @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_RECORD_TYPE_03,
 *     HLRQ_LIBC_FORMAT_RECORD_TYPE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_RECORD_TYPE_04}: If and only if @p number is not 0
 *   and greater than @p{scan->count}, @p record_type() shall set
 *   @p{scan->count} to @p number.
 *   @traced_from{HLRQ_LIBC_FORMAT_RECORD_TYPE_02,
 *     HLRQ_LIBC_FORMAT_RECORD_TYPE_03, HLRQ_LIBC_FORMAT_RECORD_TYPE_04}
 * - @llrid{LLRQ_LIBC_FORMAT_RECORD_TYPE_05}: @p record_type() shall return
 *   @p valid.
 *   @traced_from{HLRQ_LIBC_FORMAT_RECORD_TYPE_01,
 *     HLRQ_LIBC_FORMAT_RECORD_TYPE_02, HLRQ_LIBC_FORMAT_RECORD_TYPE_03,
 *     HLRQ_LIBC_FORMAT_RECORD_TYPE_04}
 *
 * @design
 * 1. Set @p valid to @p{number != 0U}. @llrref{LLRQ_LIBC_FORMAT_RECORD_TYPE_01}
 * 2. If @p valid is @p true: @llrref{LLRQ_LIBC_FORMAT_RECORD_TYPE_02},
 *    @llrref{LLRQ_LIBC_FORMAT_RECORD_TYPE_03},
 *    @llrref{LLRQ_LIBC_FORMAT_RECORD_TYPE_04}
 *    1. If @p{scan->types[number - 1U]} is equal to @p{FORMAT_ARG_NONE}:
 *       @llrref{LLRQ_LIBC_FORMAT_RECORD_TYPE_02}
 *       1. Set @p{scan->types[number - 1U]} to @p type.
 *    2. Otherwise: @llrref{LLRQ_LIBC_FORMAT_RECORD_TYPE_03}
 *       1. Set @p valid to @p{scan->types[number - 1U] == type}.
 *    3. If @p number is greater than @p{scan->count}:
 *       @llrref{LLRQ_LIBC_FORMAT_RECORD_TYPE_04}
 *       1. Set @p{scan->count} to @p number.
 * 3. Return @p valid. @llrref{LLRQ_LIBC_FORMAT_RECORD_TYPE_05}
 *
 * @calls
 * None.
 */
static bool record_type(format_scan_t *scan, uint32_t number,
                        format_arg_e type)
{
    bool valid = number != 0U;

    if (valid) {
        if (scan->types[number - 1U] == FORMAT_ARG_NONE) {
            scan->types[number - 1U] = type;
        } else {
            valid = scan->types[number - 1U] == type;
        }
        if (number > scan->count) {
            scan->count = number;
        }
    }
    return valid;
}

/**
 * @funcname scan_spec
 *
 * @description
 * Adds what a conversion specification says of its arguments to what the format
 * says, and checks it: a numbered specification records the types of the
 * arguments that it numbers, and a format doesn't mix numbered and unnumbered
 * specifications.
 *
 * @params
 * @table
 * @row{scan, format_scan_t *, [in,out] What the format says of its arguments.}
 * @row{spec, const format_spec_t *, [in] A valid conversion specification.}
 * @endtable
 *
 * @return @p true if the specification agrees with the others, @p false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{valid, bool, Whether its arguments are valid}
 * @row{width, bool, Whether the argument of its width is}
 * @row{precision, bool, Whether that of its precision is}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_SCAN_SPEC_01}: If @p{spec->position} is not 0,
 *   @p scan_spec() shall set @p{scan->numbered} to @p true and record, with
 *   @p record_type(), the type of the argument of @p spec for
 *   @p{spec->position}, and @p{FORMAT_ARG_INT} for @p{spec->width_arg} if
 *   @p{spec->width_star} is @p true and for @p{spec->precision_arg} if
 *   @p{spec->precision_star} is @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_SCAN_SPEC_01, LLRQ_LIBC_FORMAT_SCAN_SPEC_02,
 *     LLRQ_LIBC_FORMAT_SCAN_SPEC_03, LLRQ_LIBC_FORMAT_SCAN_SPEC_04}
 * - @hlrid{HLRQ_LIBC_FORMAT_SCAN_SPEC_02}: If @p{spec->position} is 0,
 *   @p scan_spec() shall set @p{scan->unnumbered} to @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_SCAN_SPEC_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_SCAN_SPEC_03}: If @p{spec->position} is not 0,
 *   those types agree with the ones recorded, every argument number is not 0,
 *   and @p{scan->unnumbered} is @p false, @p scan_spec() shall return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_SCAN_SPEC_04, LLRQ_LIBC_FORMAT_SCAN_SPEC_06}
 * - @hlrid{HLRQ_LIBC_FORMAT_SCAN_SPEC_04}: If @p{spec->position} is 0,
 *   @p{spec->width_arg} and @p{spec->precision_arg} are 0, and
 *   @p{scan->numbered} is @p false, @p scan_spec() shall return @p true.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_SCAN_SPEC_05, LLRQ_LIBC_FORMAT_SCAN_SPEC_06}
 * - @hlrid{HLRQ_LIBC_FORMAT_SCAN_SPEC_05}: If a type of a numbered
 *   specification disagrees with the one recorded, or its @p{*} has no @p{m$},
 *   or an unnumbered specification has a @p{*m$}, or the format has numbered
 *   and unnumbered specifications, @p scan_spec() shall return @p false.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_SCAN_SPEC_02, LLRQ_LIBC_FORMAT_SCAN_SPEC_03,
 *     LLRQ_LIBC_FORMAT_SCAN_SPEC_04, LLRQ_LIBC_FORMAT_SCAN_SPEC_05,
 *     LLRQ_LIBC_FORMAT_SCAN_SPEC_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_SPEC_01}: If @p{spec->position} is not 0,
 *   @p scan_spec() shall set @p{scan->numbered} to @p true.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_SPEC_01}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_SPEC_02}: If and only if @p{spec->position} is
 *   not 0 and @p{spec->width_star} is @p true, @p scan_spec() shall call
 *   @p record_type() once with @p scan, @p{spec->width_arg} and
 *   @p{FORMAT_ARG_INT}, and keep its result in @p width; else @p width is
 *   @p true.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_SPEC_01, HLRQ_LIBC_FORMAT_SCAN_SPEC_05}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_SPEC_03}: If and only if @p{spec->position} is
 *   not 0 and @p{spec->precision_star} is @p true, @p scan_spec() shall call
 *   @p record_type() once with @p scan, @p{spec->precision_arg} and
 *   @p{FORMAT_ARG_INT}, and keep its result in @p precision; else @p precision
 *   is @p true.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_SPEC_01, HLRQ_LIBC_FORMAT_SCAN_SPEC_05}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_SPEC_04}: If @p{spec->position} is not 0,
 *   @p scan_spec() shall call @p record_type() once with @p scan,
 *   @p{spec->position} and the result of @p arg_type() for @p spec, and set
 *   @p valid to @p true if it returns @p true and @p width and @p precision are
 *   @p true, and to @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_SPEC_01, HLRQ_LIBC_FORMAT_SCAN_SPEC_03,
 *     HLRQ_LIBC_FORMAT_SCAN_SPEC_05}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_SPEC_05}: If @p{spec->position} is 0,
 *   @p scan_spec() shall set @p{scan->unnumbered} to @p true, and @p valid to
 *   @p true if @p{spec->width_arg} and @p{spec->precision_arg} are 0 and to
 *   @p false if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_SPEC_02, HLRQ_LIBC_FORMAT_SCAN_SPEC_04,
 *     HLRQ_LIBC_FORMAT_SCAN_SPEC_05}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_SPEC_06}: If @p valid is @p true and
 *   @p{scan->numbered} and @p{scan->unnumbered} are not both @p true,
 *   @p scan_spec() shall return @p true.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_SPEC_03, HLRQ_LIBC_FORMAT_SCAN_SPEC_04}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_SPEC_07}: If @p valid is @p false, or
 *   @p{scan->numbered} and @p{scan->unnumbered} are both @p true,
 *   @p scan_spec() shall return @p false.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_SPEC_05}
 *
 * @design
 * 1. Set @p width to @p true. @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_02}
 * 2. Set @p precision to @p true. @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_03}
 * 3. If @p{spec->position} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_01},
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_02},
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_03},
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_04}
 *    1. Set @p{scan->numbered} to @p true.
 *       @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_01}
 *    2. If @p{spec->width_star} is @p true:
 *       @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_02}
 *       1. Call @p record_type() with the arguments @p scan,
 *          @p{spec->width_arg} and @p{FORMAT_ARG_INT}, and store the result in
 *          @p width.
 *    3. If @p{spec->precision_star} is @p true:
 *       @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_03}
 *       1. Call @p record_type() with the arguments @p scan,
 *          @p{spec->precision_arg} and @p{FORMAT_ARG_INT}, and store the result
 *          in @p precision.
 *    4. Call @p arg_type() with the argument @p spec, then @p record_type()
 *       with the arguments @p scan, @p{spec->position} and that result, and set
 *       @p valid to the result of @p record_type() and @p width and
 *       @p precision. @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_04}
 * 4. Otherwise: @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_05}
 *    1. Set @p{scan->unnumbered} to @p true.
 *    2. Set @p valid to
 *       @p{(spec->width_arg == 0U) && (spec->precision_arg == 0U)}.
 * 5. Return @p{valid && !(scan->numbered && scan->unnumbered)}.
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_06},
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_SPEC_07}
 *
 * @calls
 * - record_type()
 * - arg_type()
 */
static bool scan_spec(format_scan_t *scan, const format_spec_t *spec)
{
    bool valid;
    bool width = true;
    bool precision = true;

    if (spec->position != 0U) {
        scan->numbered = true;
        if (spec->width_star) {
            width = record_type(scan, spec->width_arg, FORMAT_ARG_INT);
        }
        if (spec->precision_star) {
            precision = record_type(scan, spec->precision_arg,
                                    FORMAT_ARG_INT);
        }
        valid = record_type(scan, spec->position, arg_type(spec)) &&
            width && precision;
    } else {
        scan->unnumbered = true;
        valid = (spec->width_arg == 0U) && (spec->precision_arg == 0U);
    }
    return valid && !(scan->numbered && scan->unnumbered);
}

/**
 * @funcname scan_format
 *
 * @description
 * Reads all the conversion specifications of a format before anything is
 * written: checks each of them, checks that the format doesn't mix numbered and
 * unnumbered ones, and gives the type of each numbered argument, all of them
 * from the first to the last being taken.
 *
 * @params
 * @table
 * @row{format, const char *, [in] The format, a string.}
 * @row{scan, format_scan_t *, [out] What the format says of its arguments.}
 * @endtable
 *
 * @return 0 for a valid format, else @p{EINVAL} or @p{EOVERFLOW}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{spec, format_spec_t, A conversion specification}
 * @row{i, size_t, The index of the next byte of @p format}
 * @row{k, uint32_t, The index of an argument}
 * @row{error, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_SCAN_FORMAT_01}: If every conversion specification
 *   of @p format is valid, with a field width and a precision of at most
 *   @p{INT_MAX}, and the format doesn't mix numbered and unnumbered ones, takes
 *   no numbered argument with two types and takes every argument from the first
 *   to the greatest number, @p scan_format() shall set @p{scan->numbered} and
 *   @p{scan->unnumbered} to whether it has numbered and unnumbered
 *   specifications, @p{scan->count} to the greatest number (0 without one) and
 *   @p{scan->types} to the type of each numbered argument, @p{FORMAT_ARG_NONE}
 *   after the last, and return 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_02, LLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_04, LLRQ_LIBC_FORMAT_SCAN_FORMAT_05,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_06, LLRQ_LIBC_FORMAT_SCAN_FORMAT_07,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_08}
 * - @hlrid{HLRQ_LIBC_FORMAT_SCAN_FORMAT_02}: If a conversion specification of
 *   @p format is invalid, or has a field width or precision greater than
 *   @p{INT_MAX}, @p scan_format() shall return the error that @p parse_spec()
 *   gives for the first one, @p{EINVAL} or @p{EOVERFLOW}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_02, LLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_04, LLRQ_LIBC_FORMAT_SCAN_FORMAT_05,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_08}
 * - @hlrid{HLRQ_LIBC_FORMAT_SCAN_FORMAT_03}: If @p format mixes numbered and
 *   unnumbered specifications, or takes a numbered argument with two types, or
 *   has a @p{*} without @p{m$} in a numbered specification or a @p{*m$} in an
 *   unnumbered one, @p scan_format() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_02, LLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_04, LLRQ_LIBC_FORMAT_SCAN_FORMAT_05,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_06, LLRQ_LIBC_FORMAT_SCAN_FORMAT_08}
 * - @hlrid{HLRQ_LIBC_FORMAT_SCAN_FORMAT_04}: If @p format numbers its arguments
 *   and doesn't take one of the numbers from 1 to the greatest,
 *   @p scan_format() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_02, LLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_04, LLRQ_LIBC_FORMAT_SCAN_FORMAT_05,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_06, LLRQ_LIBC_FORMAT_SCAN_FORMAT_07,
 *     LLRQ_LIBC_FORMAT_SCAN_FORMAT_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_FORMAT_01}: @p scan_format() shall set
 *   @p{scan->numbered} and @p{scan->unnumbered} to @p false, @p{scan->count} to
 *   0 and the @p{NL_ARGMAX} elements of @p{scan->types} to @p{FORMAT_ARG_NONE}.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_02, HLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_04}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_FORMAT_02}: @p scan_format() shall read the
 *   bytes of @p format from the first while the byte reached is not @p{'\0'}
 *   and @p error is 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_02, HLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_04}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_FORMAT_03}: If the byte reached is not
 *   @p{'%%'}, @p scan_format() shall move to the next one.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_02, HLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_04}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_FORMAT_04}: If the byte reached is @p{'%%'}
 *   and the next one is @p{'%%'}, @p scan_format() shall move past both.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_02, HLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_04}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_FORMAT_05}: If the byte reached is @p{'%%'}
 *   and the next one is not @p{'%%'}, @p scan_format() shall call
 *   @p parse_spec() once with @p format and the index of that next byte, store
 *   the result in @p error, and move to the index after the specification.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_02, HLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_04}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_FORMAT_06}: If and only if @p parse_spec()
 *   returns 0, @p scan_format() shall call @p scan_spec() once with @p scan and
 *   the specification, and set @p error to @p{EINVAL} if it returns @p false.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_03, HLRQ_LIBC_FORMAT_SCAN_FORMAT_04}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_FORMAT_07}: If and only if @p error is 0 after
 *   the last byte, @p scan_format() shall set @p error to @p{EINVAL} if one of
 *   the first @p{scan->count} elements of @p{scan->types} is
 *   @p{FORMAT_ARG_NONE}.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_04}
 * - @llrid{LLRQ_LIBC_FORMAT_SCAN_FORMAT_08}: @p scan_format() shall return
 *   @p error.
 *   @traced_from{HLRQ_LIBC_FORMAT_SCAN_FORMAT_01,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_02, HLRQ_LIBC_FORMAT_SCAN_FORMAT_03,
 *     HLRQ_LIBC_FORMAT_SCAN_FORMAT_04}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_02}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_02},
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_08}
 * 3. Set @p{scan->numbered} to @p false.
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_01}
 * 4. Set @p{scan->unnumbered} to @p false.
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_01}
 * 5. Set @p{scan->count} to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_01}
 * 6. Set @p k to @p{0U}; then while @p k is less than @p{(uint32_t)NL_ARGMAX},
 *    repeat (after each pass: increment @p k):
 *    @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_01}
 *    1. Set @p{scan->types[k]} to @p{FORMAT_ARG_NONE}.
 * 7. While @p{format[i]} is not equal to @p{'\0'} and @p error is equal to
 *    @p 0: @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_02}
 *    1. If @p{format[i]} is not equal to @p{'%%'}:
 *       @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_03}
 *       1. Increment @p i.
 *    2. Otherwise, if @p{format[i + 1U]} is equal to @p{'%%'}:
 *       @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_04}
 *       1. Add @p{2U} to @p i.
 *    3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_05},
 *       @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_06}
 *       1. Call @p parse_spec() with the arguments @p format, @p{i + 1U},
 *          @p{&spec} and @p{&i}, and store the result in @p error.
 *          @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_05}
 *       2. If @p error is equal to @p 0:
 *          @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_06}
 *          1. Call @p scan_spec() with the arguments @p scan and @p{&spec}; if
 *             the result is @p false:
 *             1. Set @p error to @p{EINVAL}.
 * 8. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_07}
 *    1. Set @p k to @p{0U}; then while @p k is less than @p{scan->count},
 *       repeat (after each pass: increment @p k):
 *       1. If @p{scan->types[k]} is equal to @p{FORMAT_ARG_NONE}:
 *          1. Set @p error to @p{EINVAL}.
 * 9. Return @p error. @llrref{LLRQ_LIBC_FORMAT_SCAN_FORMAT_08}
 *
 * @calls
 * - parse_spec()
 * - scan_spec()
 */
static int32_t scan_format(const char *format, format_scan_t *scan)
{
    format_spec_t spec;
    size_t i = 0U;
    uint32_t k;
    int32_t error = 0;

    scan->numbered = false;
    scan->unnumbered = false;
    scan->count = 0U;
    for (k = 0U; k < (uint32_t) NL_ARGMAX; k++) {
        scan->types[k] = FORMAT_ARG_NONE;
    }
    while ((format[i] != '\0') && (error == 0)) {
        if (format[i] != '%') {
            i++;
        } else if (format[i + 1U] == '%') {
            i += 2U;
        } else {
            error = parse_spec(format, i + 1U, &spec, &i);
            if (error == 0) {
                if (!scan_spec(scan, &spec)) {
                    error = EINVAL;
                }
            }
        }
    }
    if (error == 0) {
        for (k = 0U; k < scan->count; k++) {
            if (scan->types[k] == FORMAT_ARG_NONE) {
                error = EINVAL;
            }
        }
    }
    return error;
}

/**
 * @funcname read_arg
 *
 * @description
 * Reads the next argument of a list of arguments, of a given type, into the
 * member of an argument for that type.
 *
 * @params
 * @table
 * @row{ap, va_list *, [in,out] The list of arguments.}
 * @row{type, format_arg_e, [in] The type of the argument.}
 * @row{arg, format_arg_t *, [out] The argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_READ_ARG_01}: If @p type is not
 *   @p{FORMAT_ARG_NONE}, @p read_arg() shall read the next argument of @p{*ap},
 *   of the type that @p type names, and store it in the member of @p{*arg} for
 *   that type: @p i for the signed integers and @p{wint_t}, @p u for the
 *   unsigned ones, @p d, @p ld, @p s, @p ws and @p p for the others, and
 *   @p n_hh to @p n_t for the pointers of @p{%%n}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_READ_ARG_01}
 * - @hlrid{HLRQ_LIBC_FORMAT_READ_ARG_02}: If @p type is @p{FORMAT_ARG_NONE},
 *   @p read_arg() shall read no argument and leave @p{*arg} as it is.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_READ_ARG_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_READ_ARG_01}: @p read_arg() shall read the next
 *   argument of @p{*ap} with @p va_arg(), once, of the type and into the member
 *   that @p type gives: @p{FORMAT_ARG_INT}: @p{int} into @p{arg->i};
 *   @p{FORMAT_ARG_UINT}: @p{unsigned int} into @p{arg->u}; @p{FORMAT_ARG_LONG}:
 *   @p{long} into @p{arg->i}; @p{FORMAT_ARG_ULONG}: @p{unsigned long} into
 *   @p{arg->u}; @p{FORMAT_ARG_LLONG}: @p{long long} into @p{arg->i};
 *   @p{FORMAT_ARG_ULLONG}: @p{unsigned long long} into @p{arg->u};
 *   @p{FORMAT_ARG_INTMAX}: @p{intmax_t} into @p{arg->i};
 *   @p{FORMAT_ARG_UINTMAX}: @p{uintmax_t} into @p{arg->u};
 *   @p{FORMAT_ARG_PTRDIFF}: @p{ptrdiff_t} into @p{arg->i}; @p{FORMAT_ARG_SIZE}:
 *   @p{size_t} into @p{arg->u}; @p{FORMAT_ARG_DOUBLE}: @p{double} into
 *   @p{arg->d}; @p{FORMAT_ARG_LDOUBLE}: @p{long double} into @p{arg->ld};
 *   @p{FORMAT_ARG_WINT}: @p{wint_t} into @p{arg->i}; @p{FORMAT_ARG_STRING}:
 *   @p{char *} into @p{arg->s}; @p{FORMAT_ARG_WSTRING}: @p{wchar_t *} into
 *   @p{arg->ws}; @p{FORMAT_ARG_POINTER}: @p{void *} into @p{arg->p};
 *   @p{FORMAT_ARG_PSCHAR}: @p{signed char *} into @p{arg->n_hh};
 *   @p{FORMAT_ARG_PSHORT}: @p{short *} into @p{arg->n_h}; @p{FORMAT_ARG_PINT}:
 *   @p{int *} into @p{arg->n}; @p{FORMAT_ARG_PLONG}: @p{long *} into
 *   @p{arg->n_l}; @p{FORMAT_ARG_PLLONG}: @p{long long *} into @p{arg->n_ll};
 *   @p{FORMAT_ARG_PINTMAX}: @p{intmax_t *} into @p{arg->n_j};
 *   @p{FORMAT_ARG_PPTRDIFF}: @p{ptrdiff_t *} into @p{arg->n_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_READ_ARG_01}
 * - @llrid{LLRQ_LIBC_FORMAT_READ_ARG_02}: For any other @p type, @p read_arg()
 *   shall read no argument.
 *   @traced_from{HLRQ_LIBC_FORMAT_READ_ARG_02}
 *
 * @design
 * 1. Depending on @p type: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01},
 *    @llrref{LLRQ_LIBC_FORMAT_READ_ARG_02}
 *    1. Case @p{FORMAT_ARG_INT}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and @p{int},
 *          and store the result in @p{arg->i}.
 *       2. Leave the switch.
 *    2. Case @p{FORMAT_ARG_UINT}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{unsigned int}, and store the result in @p{arg->u}.
 *       2. Leave the switch.
 *    3. Case @p{FORMAT_ARG_LONG}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and @p{long},
 *          and store the result in @p{arg->i}.
 *       2. Leave the switch.
 *    4. Case @p{FORMAT_ARG_ULONG}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{unsigned long}, and store the result in @p{arg->u}.
 *       2. Leave the switch.
 *    5. Case @p{FORMAT_ARG_LLONG}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{long long}, and store the result in @p{arg->i}.
 *       2. Leave the switch.
 *    6. Case @p{FORMAT_ARG_ULLONG}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{unsigned long long}, and store the result in @p{arg->u}.
 *       2. Leave the switch.
 *    7. Case @p{FORMAT_ARG_INTMAX}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{intmax_t}, and store the result in @p{arg->i}.
 *       2. Leave the switch.
 *    8. Case @p{FORMAT_ARG_UINTMAX}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{uintmax_t}, and store the result in @p{arg->u}.
 *       2. Leave the switch.
 *    9. Case @p{FORMAT_ARG_PTRDIFF}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *       1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *          @p{ptrdiff_t}, and store the result in @p{arg->i}.
 *       2. Leave the switch.
 *    10. Case @p{FORMAT_ARG_SIZE}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{size_t}, and store the result in @p{arg->u}.
 *        2. Leave the switch.
 *    11. Case @p{FORMAT_ARG_DOUBLE}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{double}, and store the result in @p{arg->d}.
 *        2. Leave the switch.
 *    12. Case @p{FORMAT_ARG_LDOUBLE}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{long double}, and store the result in @p{arg->ld}.
 *        2. Leave the switch.
 *    13. Case @p{FORMAT_ARG_WINT}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{__WINT_TYPE__} (the type @p{wint_t}), and store the result, as
 *           @p{intmax_t}, in @p{arg->i}.
 *        2. Leave the switch.
 *    14. Case @p{FORMAT_ARG_STRING}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{char *}, and store the result in @p{arg->s}.
 *        2. Leave the switch.
 *    15. Case @p{FORMAT_ARG_WSTRING}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{wchar_t *}, and store the result in @p{arg->ws}.
 *        2. Leave the switch.
 *    16. Case @p{FORMAT_ARG_POINTER}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{void *}, and store the result in @p{arg->p}.
 *        2. Leave the switch.
 *    17. Case @p{FORMAT_ARG_PSCHAR}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{signed char *}, and store the result in @p{arg->n_hh}.
 *        2. Leave the switch.
 *    18. Case @p{FORMAT_ARG_PSHORT}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{short *}, and store the result in @p{arg->n_h}.
 *        2. Leave the switch.
 *    19. Case @p{FORMAT_ARG_PINT}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and @p{int *},
 *           and store the result in @p{arg->n}.
 *        2. Leave the switch.
 *    20. Case @p{FORMAT_ARG_PLONG}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{long *}, and store the result in @p{arg->n_l}.
 *        2. Leave the switch.
 *    21. Case @p{FORMAT_ARG_PLLONG}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{long long *}, and store the result in @p{arg->n_ll}.
 *        2. Leave the switch.
 *    22. Case @p{FORMAT_ARG_PINTMAX}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{intmax_t *}, and store the result in @p{arg->n_j}.
 *        2. Leave the switch.
 *    23. Case @p{FORMAT_ARG_PPTRDIFF}: @llrref{LLRQ_LIBC_FORMAT_READ_ARG_01}
 *        1. Use the macro @p va_arg() with the arguments @p{*ap} and
 *           @p{ptrdiff_t *}, and store the result in @p{arg->n_t}.
 *        2. Leave the switch.
 *    24. Otherwise (default): @llrref{LLRQ_LIBC_FORMAT_READ_ARG_02}
 *        1. Leave the switch.
 *
 * @calls
 * None.
 */
static void read_arg(va_list *ap, format_arg_e type, format_arg_t *arg)
{
    switch (type) {
        case FORMAT_ARG_INT:
            arg->i = va_arg(*ap, int);
            break;
        case FORMAT_ARG_UINT:
            arg->u = va_arg(*ap, unsigned int);
            break;
        case FORMAT_ARG_LONG:
            arg->i = va_arg(*ap, long);
            break;
        case FORMAT_ARG_ULONG:
            arg->u = va_arg(*ap, unsigned long);
            break;
        case FORMAT_ARG_LLONG:
            arg->i = va_arg(*ap, long long);
            break;
        case FORMAT_ARG_ULLONG:
            arg->u = va_arg(*ap, unsigned long long);
            break;
        case FORMAT_ARG_INTMAX:
            arg->i = va_arg(*ap, intmax_t);
            break;
        case FORMAT_ARG_UINTMAX:
            arg->u = va_arg(*ap, uintmax_t);
            break;
        case FORMAT_ARG_PTRDIFF:
            arg->i = va_arg(*ap, ptrdiff_t);
            break;
        case FORMAT_ARG_SIZE:
            arg->u = va_arg(*ap, size_t);
            break;
        case FORMAT_ARG_DOUBLE:
            arg->d = va_arg(*ap, double);
            break;
        case FORMAT_ARG_LDOUBLE:
            arg->ld = va_arg(*ap, long double);
            break;
        case FORMAT_ARG_WINT:
            arg->i = (intmax_t) va_arg(*ap, __WINT_TYPE__);
            break;
        case FORMAT_ARG_STRING:
            arg->s = va_arg(*ap, char *);
            break;
        case FORMAT_ARG_WSTRING:
            arg->ws = va_arg(*ap, wchar_t *);
            break;
        case FORMAT_ARG_POINTER:
            arg->p = va_arg(*ap, void *);
            break;
        case FORMAT_ARG_PSCHAR:
            arg->n_hh = va_arg(*ap, signed char *);
            break;
        case FORMAT_ARG_PSHORT:
            arg->n_h = va_arg(*ap, short *);
            break;
        case FORMAT_ARG_PINT:
            arg->n = va_arg(*ap, int *);
            break;
        case FORMAT_ARG_PLONG:
            arg->n_l = va_arg(*ap, long *);
            break;
        case FORMAT_ARG_PLLONG:
            arg->n_ll = va_arg(*ap, long long *);
            break;
        case FORMAT_ARG_PINTMAX:
            arg->n_j = va_arg(*ap, intmax_t *);
            break;
        case FORMAT_ARG_PPTRDIFF:
            arg->n_t = va_arg(*ap, ptrdiff_t *);
            break;
        default:
            /* FORMAT_ARG_NONE: no argument. */
            break;
    }
}

/**
 * @funcname get_arg
 *
 * @description
 * Gives an argument of a conversion: the next one of the list in an unnumbered
 * format, the one of a given number in a numbered format.
 *
 * @params
 * @table
 * @row{st, const format_state_t *, [in] The state of the conversion; its list
 *   of arguments is read.}
 * @row{number, uint32_t, [in] The argument number, from 1, in a numbered
 *   format.}
 * @row{type, format_arg_e, [in] The type of the argument, in an unnumbered
 *   format.}
 * @row{arg, format_arg_t *, [out] The argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_GET_ARG_01}: If @p{st->args} is not @p NULL (a
 *   numbered format), @p get_arg() shall store in @p{*arg} the argument
 *   numbered @p number, @p{st->args[number - 1U]}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_GET_ARG_01}
 * - @hlrid{HLRQ_LIBC_FORMAT_GET_ARG_02}: If @p{st->args} is @p NULL (an
 *   unnumbered format), @p get_arg() shall read the next argument of
 *   @p{*st->ap}, of the type that @p type names, into @p{*arg}, as
 *   @p read_arg() does.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_GET_ARG_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_GET_ARG_01}: If @p{st->args} is not @p NULL,
 *   @p get_arg() shall copy @p{st->args[number - 1U]} to @p{*arg}.
 *   @traced_from{HLRQ_LIBC_FORMAT_GET_ARG_01}
 * - @llrid{LLRQ_LIBC_FORMAT_GET_ARG_02}: If @p{st->args} is @p NULL,
 *   @p get_arg() shall call @p read_arg() once with @p{st->ap}, @p type and
 *   @p arg.
 *   @traced_from{HLRQ_LIBC_FORMAT_GET_ARG_02}
 *
 * @design
 * 1. If @p{st->args} is not equal to @p NULL:
 *    @llrref{LLRQ_LIBC_FORMAT_GET_ARG_01}
 *    1. Set @p{*arg} to @p{st->args[number - 1U]}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_FORMAT_GET_ARG_02}
 *    1. Call @p read_arg() with the arguments @p{st->ap}, @p type and @p arg.
 *
 * @calls
 * - read_arg()
 */
static void get_arg(const format_state_t *st, uint32_t number,
                    format_arg_e type, format_arg_t *arg)
{
    if (st->args != NULL) {
        *arg = st->args[number - 1U];
    } else {
        read_arg(st->ap, type, arg);
    }
}

/**
 * @funcname put_integer
 *
 * @description
 * Writes an integer conversion (@p{%%d}, @p{%%i}, @p{%%o}, @p{%%u}, @p{%%x},
 * @p{%%X}, and @p{%%p}): the digits of a value in its base, after a prefix
 * (sign or base) and the zeros that the precision and the flag @p{#} of @p{%%o}
 * ask for, in a field.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{value, uintmax_t, [in] The value, or the magnitude of a signed one.}
 * @row{prefix, const char *, [in] The sign or the base prefix, a string, maybe
 *   empty.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{lower, static const char[17], The digits in lowercase}
 * @row{upper, static const char[17], The digits in uppercase}
 * @row{digits, char[FORMAT_INTEGER_DIGITS], The digits, the least significant
 *   first}
 * @row{set, const char *, The digits of the base}
 * @row{base, uintmax_t, The base}
 * @row{rest, uintmax_t, The value not yet written in digits}
 * @row{n, size_t, The number of digits}
 * @row{zeros, size_t, The zeros before the digits}
 * @row{after, size_t, The spaces after the field}
 * @row{fill, bool, Whether the flag @p{0} applies}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_INTEGER_01}: @p put_integer() shall write, as
 *   the body of a field that @p{__libc_format_begin()} starts with @p prefix,
 *   the digits of @p value in base 8 for the conversion @p{'o'}, 16 with the
 *   digits @p{"0123456789abcdef"} for @p{'x'}, 16 with @p{"0123456789ABCDEF"}
 *   for @p{'X'} and 10 for the others, with zeros before them up to
 *   @p{spec->precision} digits, and no digit if @p value and
 *   @p{spec->precision} are both 0.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_INTEGER_01,
 *     LLRQ_LIBC_FORMAT_PUT_INTEGER_02, LLRQ_LIBC_FORMAT_PUT_INTEGER_03,
 *     LLRQ_LIBC_FORMAT_PUT_INTEGER_04, LLRQ_LIBC_FORMAT_PUT_INTEGER_05,
 *     LLRQ_LIBC_FORMAT_PUT_INTEGER_06, LLRQ_LIBC_FORMAT_PUT_INTEGER_07,
 *     LLRQ_LIBC_FORMAT_PUT_INTEGER_09, LLRQ_LIBC_FORMAT_PUT_INTEGER_10}
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_INTEGER_02}: If @p{spec->conversion} is @p{'o'}
 *   and the flag @p{#} is set, and those digits and zeros don't start with a 0,
 *   @p put_integer() shall write a 0 before them.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_INTEGER_08,
 *     LLRQ_LIBC_FORMAT_PUT_INTEGER_09, LLRQ_LIBC_FORMAT_PUT_INTEGER_10}
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_INTEGER_03}: @p put_integer() shall pad the
 *   field with zeros after @p prefix if the flag @p{0} is set and
 *   @p{spec->precision} is @p{FORMAT_NO_PRECISION}, and with spaces if not.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_INTEGER_09}
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_INTEGER_04}: If @p{__libc_format_begin()}
 *   returns @p false (the field doesn't fit within @p{INT_MAX} bytes),
 *   @p put_integer() shall write nothing.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_INTEGER_09,
 *     LLRQ_LIBC_FORMAT_PUT_INTEGER_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_01}: If @p{spec->conversion} is
 *   @p{'o'}, @p put_integer() shall take the base 8 and the digits @p lower.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_02}: If @p{spec->conversion} is
 *   @p{'x'}, @p put_integer() shall take the base 16 and the digits @p lower.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_03}: If @p{spec->conversion} is
 *   @p{'X'}, @p put_integer() shall take the base 16 and the digits @p upper.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_04}: If @p{spec->conversion} is none of
 *   @p{'o'}, @p{'x'} and @p{'X'}, @p put_integer() shall take the base 10 and
 *   the digits @p lower.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_05}: If @p value is not 0 or
 *   @p{spec->precision} is not 0, @p put_integer() shall store the digits of
 *   @p value in the base, at least one, the least significant first, in
 *   @p digits.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_06}: If @p value and
 *   @p{spec->precision} are both 0, @p put_integer() shall store no digit.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_07}: If and only if @p{spec->precision}
 *   is greater than 0 and greater than the number of digits, @p put_integer()
 *   shall set @p zeros to their difference; else @p zeros is 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_08}: If and only if
 *   @p{spec->conversion} is @p{'o'}, @p{FORMAT_FLAG_HASH} is set in
 *   @p{spec->flags}, @p zeros is 0, and @p value is not 0 or there is no digit,
 *   @p put_integer() shall set @p zeros to 1.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_09}: @p put_integer() shall call
 *   @p{__libc_format_begin()} once with @p st, @p spec, @p prefix, @p zeros
 *   plus the number of digits, @p fill, @p true if @p{FORMAT_FLAG_ZERO} is set
 *   and @p{spec->precision} is @p{FORMAT_NO_PRECISION} and @p false if not, and
 *   the address of @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_01,
 *     HLRQ_LIBC_FORMAT_PUT_INTEGER_02, HLRQ_LIBC_FORMAT_PUT_INTEGER_03,
 *     HLRQ_LIBC_FORMAT_PUT_INTEGER_04}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_10}: If @p{__libc_format_begin()}
 *   returns @p true, @p put_integer() shall call @p{__libc_format_repeat()}
 *   once with @p{'0'} and @p zeros, @p{__libc_format_put()} once for each
 *   digit, the most significant first, and @p{__libc_format_repeat()} once with
 *   @p{' '} and @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_01,
 *     HLRQ_LIBC_FORMAT_PUT_INTEGER_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_INTEGER_11}: If @p{__libc_format_begin()}
 *   returns @p false, @p put_integer() shall write nothing.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_INTEGER_04}
 *
 * @design
 * 1. Set @p set to @p lower. @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_01},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_02},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_04}
 * 2. Set @p base to @p{10U}. @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_04}
 * 3. Set @p rest to @p value. @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_05}
 * 4. Set @p n to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_05},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_06}
 * 5. Set @p zeros to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_07}
 * 6. If @p{spec->conversion} is equal to @p{'o'}:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_01}
 *    1. Set @p base to @p{8U}.
 * 7. Otherwise, if @p{spec->conversion} is equal to @p{'x'}:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_02}
 *    1. Set @p base to @p{16U}.
 * 8. Otherwise, if @p{spec->conversion} is equal to @p{'X'}:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_03}
 *    1. Set @p base to @p{16U}.
 *    2. Set @p set to @p upper.
 * 9. If @p value is not equal to @p{0U} or @p{spec->precision} is not equal to
 *    @p 0: @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_05},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_06}
 *    1. Repeat, while @p rest is not equal to @p{0U} after the pass:
 *       1. Set @p{digits[n]} to @p{set[rest % base]}.
 *       2. Set @p rest to @p{rest / base}.
 *       3. Increment @p n.
 * 10. If @p{spec->precision} is greater than @p 0 and
 *     @p{(size_t)spec->precision} is greater than @p n:
 *     @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_07}
 *     1. Set @p zeros to @p{(size_t)spec->precision - n}.
 * 11. If @p{spec->conversion} is equal to @p{'o'} and
 *     @p{(spec->flags & FORMAT_FLAG_HASH)} is not equal to @p{0U} and @p zeros
 *     is equal to @p{0U} and (@p value is not equal to @p{0U} or @p n is equal
 *     to @p{0U}): @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_08}
 *     1. Set @p zeros to @p{1U}.
 * 12. Set @p fill to @p{((spec->flags & FORMAT_FLAG_ZERO) != 0U) &&
 *     (spec->precision == FORMAT_NO_PRECISION)}.
 *     @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_09}
 * 13. Call @p{__libc_format_begin()} with the arguments @p st, @p spec,
 *     @p prefix, @p{zeros + n}, @p fill and @p{&after}; if the result is
 *     @p true: @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_09},
 *     @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_10},
 *     @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_11}
 *     1. Call @p{__libc_format_repeat()} with the arguments @p st, @p{'0'} and
 *        @p zeros. @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_10}
 *     2. While @p n is greater than @p{0U}:
 *        @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_10}
 *        1. Decrement @p n.
 *        2. Call @p{__libc_format_put()} with the arguments @p st and
 *           @p{digits[n]}.
 *     3. Call @p{__libc_format_repeat()} with the arguments @p st, @p{' '} and
 *        @p after. @llrref{LLRQ_LIBC_FORMAT_PUT_INTEGER_10}
 *
 * @calls
 * - `__libc_format_begin()`
 * - `__libc_format_repeat()`
 * - `__libc_format_put()`
 */
static void put_integer(format_state_t *st, const format_spec_t *spec,
                        uintmax_t value, const char *prefix)
{
    static const char lower[] = "0123456789abcdef";
    static const char upper[] = "0123456789ABCDEF";
    char digits[FORMAT_INTEGER_DIGITS];
    const char *set = lower;
    uintmax_t base = 10U;
    uintmax_t rest = value;
    size_t n = 0U;
    size_t zeros = 0U;
    size_t after;
    bool fill;

    if (spec->conversion == 'o') {
        base = 8U;
    } else if (spec->conversion == 'x') {
        base = 16U;
    } else if (spec->conversion == 'X') {
        base = 16U;
        set = upper;
    } else {
        /* Decimal. */
    }
    if ((value != 0U) || (spec->precision != 0)) {
        do {
            digits[n] = set[rest % base];
            rest /= base;
            n++;
        } while (rest != 0U);
    }
    if ((spec->precision > 0) && ((size_t) spec->precision > n)) {
        zeros = (size_t) spec->precision - n;
    }
    if ((spec->conversion == 'o') &&
        ((spec->flags & FORMAT_FLAG_HASH) != 0U) && (zeros == 0U) &&
        ((value != 0U) || (n == 0U))) {
        zeros = 1U;
    }
    fill = ((spec->flags & FORMAT_FLAG_ZERO) != 0U) &&
        (spec->precision == FORMAT_NO_PRECISION);
    if (__libc_format_begin(st, spec, prefix, zeros + n, fill, &after)) {
        __libc_format_repeat(st, '0', zeros);
        while (n > 0U) {
            n--;
            __libc_format_put(st, digits[n]);
        }
        __libc_format_repeat(st, ' ', after);
    }
}

/**
 * @funcname put_signed
 *
 * @description
 * Writes a conversion @p{%%d} or @p{%%i}: a signed integer in decimal, after
 * its sign.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{arg, intmax_t, [in] The argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, intmax_t, The value converted}
 * @row{magnitude, uintmax_t, Its absolute value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_SIGNED_01}: @p put_signed() shall write the
 *   value of @p arg, converted to @p{signed char} for the length modifier
 *   @p{hh}, to @p{short} for @p{h}, and as it is for the others, in decimal
 *   after the sign that @p{__libc_format_sign()} gives for it, as
 *   @p put_integer() writes it with that sign as its prefix.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_SIGNED_01, LLRQ_LIBC_FORMAT_PUT_SIGNED_02,
 *     LLRQ_LIBC_FORMAT_PUT_SIGNED_03, LLRQ_LIBC_FORMAT_PUT_SIGNED_04,
 *     LLRQ_LIBC_FORMAT_PUT_SIGNED_05, LLRQ_LIBC_FORMAT_PUT_SIGNED_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_SIGNED_01}: If @p{spec->length} is
 *   @p{FORMAT_LENGTH_HH}, @p put_signed() shall set @p value to @p arg
 *   converted to @p{int8_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_SIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_SIGNED_02}: If @p{spec->length} is
 *   @p{FORMAT_LENGTH_H}, @p put_signed() shall set @p value to @p arg converted
 *   to @p{int16_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_SIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_SIGNED_03}: If @p{spec->length} is neither
 *   @p{FORMAT_LENGTH_HH} nor @p{FORMAT_LENGTH_H}, @p put_signed() shall set
 *   @p value to @p arg.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_SIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_SIGNED_04}: If @p value is negative,
 *   @p put_signed() shall set @p magnitude to 0 minus @p value converted to
 *   @p{uintmax_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_SIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_SIGNED_05}: If @p value is not negative,
 *   @p put_signed() shall set @p magnitude to @p value.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_SIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_SIGNED_06}: @p put_signed() shall call
 *   @p{__libc_format_sign()} once with @p spec and whether @p value is
 *   negative, and @p put_integer() once with @p st, @p spec, @p magnitude and
 *   the result of @p{__libc_format_sign()}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_SIGNED_01}
 *
 * @design
 * 1. Set @p value to @p arg. @llrref{LLRQ_LIBC_FORMAT_PUT_SIGNED_03}
 * 2. If @p{spec->length} is equal to @p{FORMAT_LENGTH_HH}:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_SIGNED_01}
 *    1. Set @p value to @p{(int8_t)arg}.
 * 3. Otherwise, if @p{spec->length} is equal to @p{FORMAT_LENGTH_H}:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_SIGNED_02}
 *    1. Set @p value to @p{(int16_t)arg}.
 * 4. If @p value is less than @p 0: @llrref{LLRQ_LIBC_FORMAT_PUT_SIGNED_04}
 *    1. Set @p magnitude to @p{0U - (uintmax_t)value}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_FORMAT_PUT_SIGNED_05}
 *    1. Set @p magnitude to @p{(uintmax_t)value}.
 * 6. Call @p{__libc_format_sign()} with the arguments @p spec and
 *    @p{value < 0}, then @p put_integer() with the arguments @p st, @p spec,
 *    @p magnitude and that result. @llrref{LLRQ_LIBC_FORMAT_PUT_SIGNED_06}
 *
 * @calls
 * - `__libc_format_sign()`
 * - put_integer()
 */
static void put_signed(format_state_t *st, const format_spec_t *spec,
                       intmax_t arg)
{
    intmax_t value = arg;
    uintmax_t magnitude;

    if (spec->length == FORMAT_LENGTH_HH) {
        value = (int8_t) arg;
    } else if (spec->length == FORMAT_LENGTH_H) {
        value = (int16_t) arg;
    } else {
        /* The value as it was passed. */
    }
    if (value < 0) {
        magnitude = 0U - (uintmax_t) value;
    } else {
        magnitude = (uintmax_t) value;
    }
    put_integer(st, spec, magnitude, __libc_format_sign(spec, value < 0));
}

/**
 * @funcname put_unsigned
 *
 * @description
 * Writes a conversion @p{%%o}, @p{%%u}, @p{%%x} or @p{%%X}: an unsigned
 * integer, after the prefix @p{0x} or @p{0X} that the flag @p{#} asks for.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{arg, uintmax_t, [in] The argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uintmax_t, The value converted}
 * @row{prefix, const char *, The prefix}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}: @p put_unsigned() shall write the
 *   value of @p arg, converted to @p{unsigned char} for the length modifier
 *   @p{hh}, to @p{unsigned short} for @p{h}, and as it is for the others, as
 *   @p put_integer() writes it, with the prefix @p{"0x"} for @p{'x'} and
 *   @p{"0X"} for @p{'X'} if the flag @p{#} is set and the value is not 0, and
 *   no prefix if not.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_01,
 *     LLRQ_LIBC_FORMAT_PUT_UNSIGNED_02, LLRQ_LIBC_FORMAT_PUT_UNSIGNED_03,
 *     LLRQ_LIBC_FORMAT_PUT_UNSIGNED_04, LLRQ_LIBC_FORMAT_PUT_UNSIGNED_05,
 *     LLRQ_LIBC_FORMAT_PUT_UNSIGNED_06, LLRQ_LIBC_FORMAT_PUT_UNSIGNED_07,
 *     LLRQ_LIBC_FORMAT_PUT_UNSIGNED_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}: If @p{spec->length} is
 *   @p{FORMAT_LENGTH_HH}, @p put_unsigned() shall set @p value to @p arg
 *   converted to @p{uint8_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_02}: If @p{spec->length} is
 *   @p{FORMAT_LENGTH_H}, @p put_unsigned() shall set @p value to @p arg
 *   converted to @p{uint16_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_03}: If @p{spec->length} is neither
 *   @p{FORMAT_LENGTH_HH} nor @p{FORMAT_LENGTH_H}, @p put_unsigned() shall set
 *   @p value to @p arg.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_04}: If @p{FORMAT_FLAG_HASH} is set in
 *   @p{spec->flags}, @p value is not 0 and @p{spec->conversion} is @p{'x'},
 *   @p put_unsigned() shall take the prefix @p{"0x"}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_05}: If @p{FORMAT_FLAG_HASH} is set in
 *   @p{spec->flags}, @p value is not 0 and @p{spec->conversion} is @p{'X'},
 *   @p put_unsigned() shall take the prefix @p{"0X"}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_06}: If @p{FORMAT_FLAG_HASH} is set in
 *   @p{spec->flags}, @p value is not 0 and @p{spec->conversion} is neither
 *   @p{'x'} nor @p{'X'}, @p put_unsigned() shall take the prefix @p{""}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_07}: If @p{FORMAT_FLAG_HASH} is not
 *   set in @p{spec->flags} or @p value is 0, @p put_unsigned() shall take the
 *   prefix @p{""}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_08}: @p put_unsigned() shall call
 *   @p put_integer() once with @p st, @p spec, @p value and the prefix.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}
 *
 * @design
 * 1. Set @p value to @p arg. @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_03}
 * 2. Set @p prefix to @p{""}. @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_06},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_07}
 * 3. If @p{spec->length} is equal to @p{FORMAT_LENGTH_HH}:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_01}
 *    1. Set @p value to @p{(uint8_t)arg}.
 * 4. Otherwise, if @p{spec->length} is equal to @p{FORMAT_LENGTH_H}:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_02}
 *    1. Set @p value to @p{(uint16_t)arg}.
 * 5. If @p{(spec->flags & FORMAT_FLAG_HASH)} is not equal to @p{0U} and
 *    @p value is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_04},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_05},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_06}
 *    1. If @p{spec->conversion} is equal to @p{'x'}:
 *       @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_04}
 *       1. Set @p prefix to @p{"0x"}.
 *    2. Otherwise, if @p{spec->conversion} is equal to @p{'X'}:
 *       @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_05}
 *       1. Set @p prefix to @p{"0X"}.
 * 6. Call @p put_integer() with the arguments @p st, @p spec, @p value and
 *    @p prefix. @llrref{LLRQ_LIBC_FORMAT_PUT_UNSIGNED_08}
 *
 * @calls
 * - put_integer()
 */
static void put_unsigned(format_state_t *st, const format_spec_t *spec,
                         uintmax_t arg)
{
    uintmax_t value = arg;
    const char *prefix = "";

    if (spec->length == FORMAT_LENGTH_HH) {
        value = (uint8_t) arg;
    } else if (spec->length == FORMAT_LENGTH_H) {
        value = (uint16_t) arg;
    } else {
        /* The value as it was passed. */
    }
    if (((spec->flags & FORMAT_FLAG_HASH) != 0U) && (value != 0U)) {
        if (spec->conversion == 'x') {
            prefix = "0x";
        } else if (spec->conversion == 'X') {
            prefix = "0X";
        } else {
            /* No prefix for 'o' and 'u'. */
        }
    }
    put_integer(st, spec, value, prefix);
}

/**
 * @funcname put_char
 *
 * @description
 * Writes a conversion @p{%%c}, a byte, or @p{%%lc}, a wide character converted
 * to the byte of the C locale with the same code, in a field.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{arg, intmax_t, [in] The argument: an @p{int}, or a @p{wint_t} for
 *   @p{%%lc}.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{after, size_t, The spaces after the field}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_CHAR_01}: If @p{spec->length} is
 *   @p{FORMAT_LENGTH_L} and @p arg is less than 0 or greater than
 *   @p{UCHAR_MAX}, @p put_char() shall set @p{st->error} to @p{EILSEQ}, writing
 *   nothing.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_LOCALE_006}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_CHAR_01}
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_CHAR_02}: If @p{spec->length} is not
 *   @p{FORMAT_LENGTH_L}, or @p arg is from 0 to @p{UCHAR_MAX}, @p put_char()
 *   shall write @p arg converted to @p{unsigned char}, in a field that
 *   @p{__libc_format_begin()} starts with no prefix and spaces for its padding.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_LOCALE_005}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_CHAR_02, LLRQ_LIBC_FORMAT_PUT_CHAR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_CHAR_01}: If @p{spec->length} is
 *   @p{FORMAT_LENGTH_L} and @p arg is less than 0 or greater than
 *   @p{UCHAR_MAX}, @p put_char() shall set @p{st->error} to @p{EILSEQ}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_CHAR_01}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_CHAR_02}: If @p{spec->length} is not
 *   @p{FORMAT_LENGTH_L}, or @p arg is from 0 to @p{UCHAR_MAX}, @p put_char()
 *   shall call @p{__libc_format_begin()} once with @p st, @p spec, @p{""}, 1,
 *   @p false and the address of @p after, and, if it returns @p true, call
 *   @p{__libc_format_put()} once with @p arg converted to @p{uint8_t} and then
 *   to @p{char}, and @p{__libc_format_repeat()} once with @p{' '} and @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_CHAR_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_CHAR_03}: If @p{__libc_format_begin()} returns
 *   @p false, @p put_char() shall write nothing.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_CHAR_02}
 *
 * @design
 * 1. If @p{spec->length} is equal to @p{FORMAT_LENGTH_L} and (@p arg is less
 *    than @p 0 or @p arg is greater than @p{(intmax_t)UCHAR_MAX}):
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_CHAR_01}
 *    1. Set @p{st->error} to @p{EILSEQ}.
 * 2. Otherwise, if the result of @p{__libc_format_begin()} with the arguments
 *    @p st, @p spec, @p{""}, @p{1U}, @p false and @p{&after} is @p true:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_CHAR_02},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_CHAR_03}
 *    1. Call @p{__libc_format_put()} with the arguments @p st and
 *       @p{(char)(uint8_t)arg}. @llrref{LLRQ_LIBC_FORMAT_PUT_CHAR_02}
 *    2. Call @p{__libc_format_repeat()} with the arguments @p st, @p{' '} and
 *       @p after. @llrref{LLRQ_LIBC_FORMAT_PUT_CHAR_02}
 *
 * @calls
 * - `__libc_format_begin()`
 * - `__libc_format_put()`
 * - `__libc_format_repeat()`
 */
static void put_char(format_state_t *st, const format_spec_t *spec,
                     intmax_t arg)
{
    size_t after;

    if ((spec->length == FORMAT_LENGTH_L) &&
        ((arg < 0) || (arg > (intmax_t) UCHAR_MAX))) {
        st->error = EILSEQ;
    } else if (__libc_format_begin(st, spec, "", 1U, false, &after)) {
        __libc_format_put(st, (char) (uint8_t) arg);
        __libc_format_repeat(st, ' ', after);
    } else {
        /* The error is set. */
    }
}

/**
 * @funcname limit_of
 *
 * @description
 * Gives the greatest number of bytes that a conversion @p{%%s} or @p{%%ls}
 * writes: its precision, or no limit without one.
 *
 * @params
 * @table
 * @row{spec, const format_spec_t *, [in] The conversion specification.}
 * @endtable
 *
 * @return The precision, or @p{SIZE_MAX} without one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{limit, size_t, The limit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_LIMIT_OF_01}: If @p{spec->precision} is not
 *   negative, @p limit_of() shall return it.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_LIMIT_OF_01}
 * - @hlrid{HLRQ_LIBC_FORMAT_LIMIT_OF_02}: If @p{spec->precision} is negative
 *   (@p{FORMAT_NO_PRECISION}), @p limit_of() shall return @p{SIZE_MAX}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_LIMIT_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_LIMIT_OF_01}: If @p{spec->precision} is greater
 *   than or equal to 0, @p limit_of() shall return it, as @p{size_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_LIMIT_OF_01}
 * - @llrid{LLRQ_LIBC_FORMAT_LIMIT_OF_02}: If @p{spec->precision} is less than
 *   0, @p limit_of() shall return @p{SIZE_MAX}.
 *   @traced_from{HLRQ_LIBC_FORMAT_LIMIT_OF_02}
 *
 * @design
 * 1. Set @p limit to @p{SIZE_MAX}. @llrref{LLRQ_LIBC_FORMAT_LIMIT_OF_02}
 * 2. If @p{spec->precision} is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_LIMIT_OF_01}
 *    1. Set @p limit to @p{(size_t)spec->precision}.
 * 3. Return @p limit. @llrref{LLRQ_LIBC_FORMAT_LIMIT_OF_01},
 *    @llrref{LLRQ_LIBC_FORMAT_LIMIT_OF_02}
 *
 * @calls
 * None.
 */
static size_t limit_of(const format_spec_t *spec)
{
    size_t limit = SIZE_MAX;

    if (spec->precision >= 0) {
        limit = (size_t) spec->precision;
    }
    return limit;
}

/**
 * @funcname put_string
 *
 * @description
 * Writes a conversion @p{%%s}: the bytes of a string, at most as many as the
 * precision, in a field.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{arg, const char *, [in] The string, or NULL.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{s, const char *, The string written}
 * @row{limit, size_t, The greatest number of bytes}
 * @row{len, size_t, The number of bytes written}
 * @row{i, size_t, The index of a byte}
 * @row{after, size_t, The spaces after the field}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_STRING_01}: If @p arg is not @p NULL,
 *   @p put_string() shall write the bytes of @p arg before its null byte, at
 *   most @p{spec->precision} of them if it is not negative, reading no byte
 *   after them, in a field that @p{__libc_format_begin()} starts with no prefix
 *   and spaces for its padding.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_STRING_02, LLRQ_LIBC_FORMAT_PUT_STRING_03,
 *     LLRQ_LIBC_FORMAT_PUT_STRING_04}
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_STRING_02}: If @p arg is @p NULL,
 *   @p put_string() shall write the string @p{"(null)"} as it writes a string.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_STRING_01, LLRQ_LIBC_FORMAT_PUT_STRING_02,
 *     LLRQ_LIBC_FORMAT_PUT_STRING_03, LLRQ_LIBC_FORMAT_PUT_STRING_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_STRING_01}: If and only if @p arg is @p NULL,
 *   @p put_string() shall take the string @p{"(null)"} instead of it.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_STRING_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_STRING_02}: @p put_string() shall count the
 *   bytes of the string before its null byte while the count is less than the
 *   result of @p limit_of(), called once with @p spec.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_STRING_01,
 *     HLRQ_LIBC_FORMAT_PUT_STRING_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_STRING_03}: @p put_string() shall call
 *   @p{__libc_format_begin()} once with @p st, @p spec, @p{""}, the count,
 *   @p false and the address of @p after, and, if it returns @p true, call
 *   @p{__libc_format_put()} once for each byte counted and
 *   @p{__libc_format_repeat()} once with @p{' '} and @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_STRING_01,
 *     HLRQ_LIBC_FORMAT_PUT_STRING_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_STRING_04}: If @p{__libc_format_begin()}
 *   returns @p false, @p put_string() shall write nothing.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_STRING_01,
 *     HLRQ_LIBC_FORMAT_PUT_STRING_02}
 *
 * @design
 * 1. Set @p s to @p arg. @llrref{LLRQ_LIBC_FORMAT_PUT_STRING_01}
 * 2. Call @p limit_of() with the argument @p spec, and store the result in
 *    @p limit. @llrref{LLRQ_LIBC_FORMAT_PUT_STRING_02}
 * 3. Set @p len to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_PUT_STRING_02}
 * 4. If @p s is equal to @p NULL: @llrref{LLRQ_LIBC_FORMAT_PUT_STRING_01}
 *    1. Set @p s to @p{"(null)"}.
 * 5. While @p len is less than @p limit and @p{s[len]} is not equal to
 *    @p{'\0'}: @llrref{LLRQ_LIBC_FORMAT_PUT_STRING_02}
 *    1. Increment @p len.
 * 6. Call @p{__libc_format_begin()} with the arguments @p st, @p spec, @p{""},
 *    @p len, @p false and @p{&after}; if the result is @p true:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_STRING_03},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_STRING_04}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p len, repeat (after
 *       each pass: increment @p i): @llrref{LLRQ_LIBC_FORMAT_PUT_STRING_03}
 *       1. Call @p{__libc_format_put()} with the arguments @p st and @p{s[i]}.
 *    2. Call @p{__libc_format_repeat()} with the arguments @p st, @p{' '} and
 *       @p after. @llrref{LLRQ_LIBC_FORMAT_PUT_STRING_03}
 *
 * @calls
 * - limit_of()
 * - `__libc_format_begin()`
 * - `__libc_format_put()`
 * - `__libc_format_repeat()`
 */
static void put_string(format_state_t *st, const format_spec_t *spec,
                       const char *arg)
{
    const char *s = arg;
    size_t limit = limit_of(spec);
    size_t len = 0U;
    size_t i;
    size_t after;

    if (s == NULL) {
        s = "(null)";
    }
    while ((len < limit) && (s[len] != '\0')) {
        len++;
    }
    if (__libc_format_begin(st, spec, "", len, false, &after)) {
        for (i = 0U; i < len; i++) {
            __libc_format_put(st, s[i]);
        }
        __libc_format_repeat(st, ' ', after);
    }
}

/**
 * @funcname put_wide
 *
 * @description
 * Writes a conversion @p{%%ls}: the wide characters of a wide string, each
 * converted to the byte of the C locale with the same code, at most as many as
 * the precision, in a field.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{arg, const wchar_t *, [in] The wide string, or NULL.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ws, const wchar_t *, The wide string written}
 * @row{limit, size_t, The greatest number of bytes}
 * @row{len, size_t, The number of bytes written}
 * @row{i, size_t, The index of a wide character}
 * @row{after, size_t, The spaces after the field}
 * @row{code, int64_t, The code of a wide character}
 * @row{valid, bool, Whether the codes are those of bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_WIDE_01}: If @p arg is not @p NULL and each of
 *   its wide characters before its null wide character, at most
 *   @p{spec->precision} of them if it is not negative, has a code from 0 to
 *   @p{UCHAR_MAX}, @p put_wide() shall write each of them as the byte of that
 *   code, in a field that @p{__libc_format_begin()} starts with no prefix and
 *   spaces for its padding, reading no wide character after them.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_LOCALE_005}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_WIDE_02, LLRQ_LIBC_FORMAT_PUT_WIDE_03,
 *     LLRQ_LIBC_FORMAT_PUT_WIDE_05, LLRQ_LIBC_FORMAT_PUT_WIDE_06}
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_WIDE_02}: If one of those wide characters has a
 *   code less than 0 or greater than @p{UCHAR_MAX}, @p put_wide() shall set
 *   @p{st->error} to @p{EILSEQ}, writing nothing.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_LOCALE_006}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_WIDE_02, LLRQ_LIBC_FORMAT_PUT_WIDE_04}
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_WIDE_03}: If @p arg is @p NULL, @p put_wide()
 *   shall write the wide string @p{L"(null)"} as it writes a wide string.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_LOCALE_005}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_WIDE_01, LLRQ_LIBC_FORMAT_PUT_WIDE_02,
 *     LLRQ_LIBC_FORMAT_PUT_WIDE_03, LLRQ_LIBC_FORMAT_PUT_WIDE_05,
 *     LLRQ_LIBC_FORMAT_PUT_WIDE_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_WIDE_01}: If and only if @p arg is @p NULL,
 *   @p put_wide() shall take the wide string @p{L"(null)"} instead of it.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_WIDE_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_WIDE_02}: @p put_wide() shall read the wide
 *   characters of the wide string while no code is invalid, the count is less
 *   than the result of @p limit_of(), called once with @p spec, and the wide
 *   character reached is not @p{L'\0'}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_WIDE_01, HLRQ_LIBC_FORMAT_PUT_WIDE_02,
 *     HLRQ_LIBC_FORMAT_PUT_WIDE_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_WIDE_03}: If the code of the wide character
 *   reached, as @p{int64_t}, is from 0 to @p{UCHAR_MAX}, @p put_wide() shall
 *   count it.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_WIDE_01, HLRQ_LIBC_FORMAT_PUT_WIDE_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_WIDE_04}: If the code of the wide character
 *   reached is less than 0 or greater than @p{UCHAR_MAX}, @p put_wide() shall
 *   set @p{st->error} to @p{EILSEQ}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_WIDE_02}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_WIDE_05}: If no code is invalid, @p put_wide()
 *   shall call @p{__libc_format_begin()} once with @p st, @p spec, @p{""}, the
 *   count, @p false and the address of @p after, and, if it returns @p true,
 *   call @p{__libc_format_put()} once with each wide character counted
 *   converted to @p{uint8_t} and then to @p{char}, and
 *   @p{__libc_format_repeat()} once with @p{' '} and @p after.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_WIDE_01, HLRQ_LIBC_FORMAT_PUT_WIDE_03}
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_WIDE_06}: If @p{__libc_format_begin()} returns
 *   @p false, @p put_wide() shall write nothing.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_WIDE_01, HLRQ_LIBC_FORMAT_PUT_WIDE_03}
 *
 * @design
 * 1. Set @p ws to @p arg. @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_01}
 * 2. Call @p limit_of() with the argument @p spec, and store the result in
 *    @p limit. @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_02}
 * 3. Set @p len to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_02}
 * 4. Set @p valid to @p true. @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_02}
 * 5. If @p ws is equal to @p NULL: @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_01}
 *    1. Set @p ws to @p{L"(null)"}.
 * 6. While @p valid is @p true and @p len is less than @p limit and @p{ws[len]}
 *    is not equal to @p{L'\0'}: @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_02}
 *    1. Set @p code to @p{(int64_t)ws[len]}.
 *       @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_03},
 *       @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_04}
 *    2. If @p code is less than @p 0 or @p code is greater than
 *       @p{(int64_t)UCHAR_MAX}: @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_04}
 *       1. Set @p valid to @p false.
 *    3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_03}
 *       1. Increment @p len.
 * 7. If @p valid is @p false: @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_04}
 *    1. Set @p{st->error} to @p{EILSEQ}.
 * 8. Otherwise, if the result of @p{__libc_format_begin()} with the arguments
 *    @p st, @p spec, @p{""}, @p len, @p false and @p{&after} is @p true:
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_05},
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_06}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p len, repeat (after
 *       each pass: increment @p i): @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_05}
 *       1. Call @p{__libc_format_put()} with the arguments @p st and
 *          @p{(char)(uint8_t)ws[i]}.
 *    2. Call @p{__libc_format_repeat()} with the arguments @p st, @p{' '} and
 *       @p after. @llrref{LLRQ_LIBC_FORMAT_PUT_WIDE_05}
 *
 * @calls
 * - limit_of()
 * - `__libc_format_begin()`
 * - `__libc_format_put()`
 * - `__libc_format_repeat()`
 */
static void put_wide(format_state_t *st, const format_spec_t *spec,
                     const wchar_t *arg)
{
    const wchar_t *ws = arg;
    size_t limit = limit_of(spec);
    size_t len = 0U;
    size_t i;
    size_t after;
    int64_t code;
    bool valid = true;

    if (ws == NULL) {
        ws = L"(null)";
    }
    while (valid && (len < limit) && (ws[len] != L'\0')) {
        code = (int64_t) ws[len];
        if ((code < 0) || (code > (int64_t) UCHAR_MAX)) {
            valid = false;
        } else {
            len++;
        }
    }
    if (!valid) {
        st->error = EILSEQ;
    } else if (__libc_format_begin(st, spec, "", len, false, &after)) {
        for (i = 0U; i < len; i++) {
            __libc_format_put(st, (char) (uint8_t) ws[i]);
        }
        __libc_format_repeat(st, ' ', after);
    } else {
        /* The error is set. */
    }
}

/**
 * @funcname put_pointer
 *
 * @description
 * Writes a conversion @p{%%p}: @p{0x} and the address that a pointer holds in
 * lowercase hexadecimal, in a field padded with spaces.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification, its
 *   width and precision read.}
 * @row{arg, const void *, [in] The pointer.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{hex, format_spec_t, The specification of the digits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_PUT_POINTER_01}: @p put_pointer() shall write
 *   @p{"0x"} and the address that @p arg holds in lowercase hexadecimal digits,
 *   without leading zeros (one 0 for @p NULL), in a field padded with spaces,
 *   on the right if the flag @p{-} is set and on the left if not, the other
 *   flags and the precision having no effect.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_STDIO_007}
 *   @traces_to{LLRQ_LIBC_FORMAT_PUT_POINTER_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_PUT_POINTER_01}: @p put_pointer() shall call
 *   @p put_integer() once with @p st, a copy of @p spec whose flags are only
 *   @p{FORMAT_FLAG_MINUS} if it is set, whose precision is
 *   @p{FORMAT_NO_PRECISION} and whose conversion is @p{'x'}, the address held
 *   by @p arg as @p{uintptr_t}, and @p{"0x"}.
 *   @traced_from{HLRQ_LIBC_FORMAT_PUT_POINTER_01}
 *
 * @design
 * 1. Set @p hex to @p{*spec}. @llrref{LLRQ_LIBC_FORMAT_PUT_POINTER_01}
 * 2. Set @p{hex.flags} to @p{spec->flags & FORMAT_FLAG_MINUS}.
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_POINTER_01}
 * 3. Set @p{hex.precision} to @p{FORMAT_NO_PRECISION}.
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_POINTER_01}
 * 4. Set @p{hex.conversion} to @p{'x'}.
 *    @llrref{LLRQ_LIBC_FORMAT_PUT_POINTER_01}
 * 5. Call @p put_integer() with the arguments @p st, @p{&hex},
 *    @p{(uintptr_t)arg} and @p{"0x"}. @llrref{LLRQ_LIBC_FORMAT_PUT_POINTER_01}
 *
 * @calls
 * - put_integer()
 */
static void put_pointer(format_state_t *st, const format_spec_t *spec,
                        const void *arg)
{
    format_spec_t hex = *spec;

    hex.flags = spec->flags & FORMAT_FLAG_MINUS;
    hex.precision = FORMAT_NO_PRECISION;
    hex.conversion = 'x';
    put_integer(st, &hex, (uintptr_t) arg, "0x");
}

/**
 * @funcname store_count
 *
 * @description
 * Does a conversion @p{%%n}: stores the number of bytes written so far in the
 * object of the argument, of the type of its length modifier.
 *
 * @params
 * @table
 * @row{st, const format_state_t *, [in] The state of the conversion.}
 * @row{spec, const format_spec_t *, [in] The conversion specification.}
 * @row{arg, const format_arg_t *, [in] The argument, a pointer to the object.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_STORE_COUNT_01}: @p store_count() shall store
 *   @p{st->count}, the number of bytes written so far, in the object that the
 *   argument points to: a @p{signed char} for the length modifier @p{hh}, a
 *   @p{short} for @p{h}, a @p{long} for @p{l}, a @p{long long} for @p{ll}, an
 *   @p{intmax_t} for @p{j}, a @p{ptrdiff_t} for @p{z} and @p{t}, and an @p{int}
 *   without one.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_STORE_COUNT_01,
 *     LLRQ_LIBC_FORMAT_STORE_COUNT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_STORE_COUNT_01}: @p store_count() shall store
 *   @p{st->count} in the object that @p spec's length modifier gives:
 *   @p{FORMAT_LENGTH_HH}: @p{*arg->n_hh}, as @p{signed char};
 *   @p{FORMAT_LENGTH_H}: @p{*arg->n_h}, as @p{short}; @p{FORMAT_LENGTH_L}:
 *   @p{*arg->n_l}, as @p{long}; @p{FORMAT_LENGTH_LL}: @p{*arg->n_ll}, as
 *   @p{long long}; @p{FORMAT_LENGTH_J}: @p{*arg->n_j}, as @p{intmax_t};
 *   @p{FORMAT_LENGTH_Z} and @p{FORMAT_LENGTH_T}: @p{*arg->n_t}, as
 *   @p{ptrdiff_t}.
 *   @traced_from{HLRQ_LIBC_FORMAT_STORE_COUNT_01}
 * - @llrid{LLRQ_LIBC_FORMAT_STORE_COUNT_02}: For any other @p{spec->length},
 *   @p store_count() shall store @p{st->count} in @p{*arg->n}, as @p{int}.
 *   @traced_from{HLRQ_LIBC_FORMAT_STORE_COUNT_01}
 *
 * @design
 * 1. Depending on @p{spec->length}: @llrref{LLRQ_LIBC_FORMAT_STORE_COUNT_01},
 *    @llrref{LLRQ_LIBC_FORMAT_STORE_COUNT_02}
 *    1. Case @p{FORMAT_LENGTH_HH}: @llrref{LLRQ_LIBC_FORMAT_STORE_COUNT_01}
 *       1. Set @p{*arg->n_hh} to @p{(signed char)st->count}.
 *       2. Leave the switch.
 *    2. Case @p{FORMAT_LENGTH_H}: @llrref{LLRQ_LIBC_FORMAT_STORE_COUNT_01}
 *       1. Set @p{*arg->n_h} to @p{(short)st->count}.
 *       2. Leave the switch.
 *    3. Case @p{FORMAT_LENGTH_L}: @llrref{LLRQ_LIBC_FORMAT_STORE_COUNT_01}
 *       1. Set @p{*arg->n_l} to @p{(long)st->count}.
 *       2. Leave the switch.
 *    4. Case @p{FORMAT_LENGTH_LL}: @llrref{LLRQ_LIBC_FORMAT_STORE_COUNT_01}
 *       1. Set @p{*arg->n_ll} to @p{(long long)st->count}.
 *       2. Leave the switch.
 *    5. Case @p{FORMAT_LENGTH_J}: @llrref{LLRQ_LIBC_FORMAT_STORE_COUNT_01}
 *       1. Set @p{*arg->n_j} to @p{(intmax_t)st->count}.
 *       2. Leave the switch.
 *    6. Case @p{FORMAT_LENGTH_Z} or @p{FORMAT_LENGTH_T}:
 *       @llrref{LLRQ_LIBC_FORMAT_STORE_COUNT_01}
 *       1. Set @p{*arg->n_t} to @p{(ptrdiff_t)st->count}.
 *       2. Leave the switch.
 *    7. Otherwise (default): @llrref{LLRQ_LIBC_FORMAT_STORE_COUNT_02}
 *       1. Set @p{*arg->n} to @p{(int)st->count}.
 *       2. Leave the switch.
 *
 * @calls
 * None.
 */
static void store_count(const format_state_t *st, const format_spec_t *spec,
                        const format_arg_t *arg)
{
    switch (spec->length) {
        case FORMAT_LENGTH_HH:
            *arg->n_hh = (signed char) st->count;
            break;
        case FORMAT_LENGTH_H:
            *arg->n_h = (short) st->count;
            break;
        case FORMAT_LENGTH_L:
            *arg->n_l = (long) st->count;
            break;
        case FORMAT_LENGTH_LL:
            *arg->n_ll = (long long) st->count;
            break;
        case FORMAT_LENGTH_J:
            *arg->n_j = (intmax_t) st->count;
            break;
        case FORMAT_LENGTH_Z:
        case FORMAT_LENGTH_T:
            *arg->n_t = (ptrdiff_t) st->count;
            break;
        default:
            *arg->n = (int) st->count;
            break;
    }
}

/**
 * @funcname convert_spec
 *
 * @description
 * Does a conversion specification of a valid format: takes its field width and
 * precision from their arguments if they are @p{*}, takes the argument that it
 * converts, and writes its result.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{parsed, const format_spec_t *, [in] The conversion specification, as
 *   @p parse_spec() read it.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{spec, format_spec_t, The specification, with its width and precision}
 * @row{arg, format_arg_t, An argument}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_CONVERT_SPEC_01}: If the field width of @p parsed
 *   is @p{*}, @p convert_spec() shall take it from its @p{int} argument, the
 *   next one or the one numbered @p{parsed->width_arg}: as it is if it is not
 *   negative, or as the flag @p{-} and its absolute value if it is negative and
 *   not less than @p{-INT_MAX}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_CONVERT_SPEC_01,
 *     LLRQ_LIBC_FORMAT_CONVERT_SPEC_02, LLRQ_LIBC_FORMAT_CONVERT_SPEC_03,
 *     LLRQ_LIBC_FORMAT_CONVERT_SPEC_05}
 * - @hlrid{HLRQ_LIBC_FORMAT_CONVERT_SPEC_02}: If that argument is less than
 *   @p{-INT_MAX}, @p convert_spec() shall set @p{st->error} to @p{EOVERFLOW},
 *   writing nothing.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_CONVERT_SPEC_02,
 *     LLRQ_LIBC_FORMAT_CONVERT_SPEC_04, LLRQ_LIBC_FORMAT_CONVERT_SPEC_11}
 * - @hlrid{HLRQ_LIBC_FORMAT_CONVERT_SPEC_03}: If the precision of @p parsed is
 *   @p{*}, @p convert_spec() shall take it from its @p{int} argument, the next
 *   one or the one numbered @p{parsed->precision_arg}: as it is if it is not
 *   negative, or as no precision if it is negative.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_CONVERT_SPEC_06,
 *     LLRQ_LIBC_FORMAT_CONVERT_SPEC_07}
 * - @hlrid{HLRQ_LIBC_FORMAT_CONVERT_SPEC_04}: @p convert_spec() shall then take
 *   the argument that @p parsed converts, the next one or the one numbered
 *   @p{parsed->position}, and write its conversion: with @p put_signed() for
 *   @p{%%d} and @p{%%i}, @p put_unsigned() for @p{%%o}, @p{%%u}, @p{%%x} and
 *   @p{%%X}, @p put_char() for @p{%%c}, @p put_wide() for @p{%%ls},
 *   @p put_string() for @p{%%s}, @p put_pointer() for @p{%%p}, @p store_count()
 *   for @p{%%n} and @p{__libc_format_float()} for the others.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_CONVERT_SPEC_01,
 *     LLRQ_LIBC_FORMAT_CONVERT_SPEC_08, LLRQ_LIBC_FORMAT_CONVERT_SPEC_09,
 *     LLRQ_LIBC_FORMAT_CONVERT_SPEC_10, LLRQ_LIBC_FORMAT_CONVERT_SPEC_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_01}: @p convert_spec() shall copy
 *   @p{*parsed} to @p spec.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_01,
 *     HLRQ_LIBC_FORMAT_CONVERT_SPEC_04}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_02}: If and only if
 *   @p{spec.width_star} is @p true, @p convert_spec() shall call @p get_arg()
 *   once with @p st, @p{spec.width_arg}, @p{FORMAT_ARG_INT} and the address of
 *   @p arg.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_01,
 *     HLRQ_LIBC_FORMAT_CONVERT_SPEC_02}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_03}: If @p{spec.width_star} is @p true
 *   and @p{arg.i} is negative and not less than @p{-INT_MAX}, @p convert_spec()
 *   shall set @p{FORMAT_FLAG_MINUS} in @p{spec.flags} and @p{spec.width} to
 *   minus @p{arg.i}.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_01}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_04}: If @p{spec.width_star} is @p true
 *   and @p{arg.i} is less than @p{-INT_MAX}, @p convert_spec() shall set
 *   @p{FORMAT_FLAG_MINUS} in @p{spec.flags} and @p{st->error} to @p{EOVERFLOW}.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_02}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_05}: If @p{spec.width_star} is @p true
 *   and @p{arg.i} is not negative, @p convert_spec() shall set @p{spec.width}
 *   to @p{arg.i}.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_01}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_06}: If and only if
 *   @p{spec.precision_star} is @p true, @p convert_spec() shall call
 *   @p get_arg() once with @p st, @p{spec.precision_arg}, @p{FORMAT_ARG_INT}
 *   and the address of @p arg, and set @p{spec.precision} to
 *   @p{FORMAT_NO_PRECISION} if @p{arg.i} is negative.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_07}: If @p{spec.precision_star} is
 *   @p true and @p{arg.i} is not negative, @p convert_spec() shall set
 *   @p{spec.precision} to @p{arg.i}.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_03}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_08}: @p convert_spec() shall call
 *   @p get_arg() once with @p st, @p{spec.position}, the result of
 *   @p arg_type() for @p spec and the address of @p arg.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_04}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_09}: If @p{st->error} is then 0,
 *   @p convert_spec() shall call, once, with @p st and the address of @p spec:
 *   @p put_signed() with @p{arg.i} for @p{'d'} and @p{'i'}; @p put_unsigned()
 *   with @p{arg.u} for @p{'o'}, @p{'u'}, @p{'x'} and @p{'X'}; @p put_char()
 *   with @p{arg.i} for @p{'c'}; @p put_pointer() with @p{arg.p} for @p{'p'};
 *   @p store_count() with the address of @p arg for @p{'n'}; and
 *   @p{__libc_format_float()} with the address of @p arg for any other
 *   conversion character.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_04}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_10}: If @p{st->error} is 0 and
 *   @p{spec.conversion} is @p{'s'}, @p convert_spec() shall call @p put_wide()
 *   once with @p st, the address of @p spec and @p{arg.ws} if @p{spec.length}
 *   is @p{FORMAT_LENGTH_L}, and @p put_string() once with @p st, the address of
 *   @p spec and @p{arg.s} if not.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_04}
 * - @llrid{LLRQ_LIBC_FORMAT_CONVERT_SPEC_11}: If @p{st->error} is not 0,
 *   @p convert_spec() shall write nothing.
 *   @traced_from{HLRQ_LIBC_FORMAT_CONVERT_SPEC_02,
 *     HLRQ_LIBC_FORMAT_CONVERT_SPEC_04}
 *
 * @design
 * 1. Set @p spec to @p{*parsed}. @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_01}
 * 2. If @p{spec.width_star} is @p true:
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_02},
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_03},
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_04},
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_05}
 *    1. Call @p get_arg() with the arguments @p st, @p{spec.width_arg},
 *       @p{FORMAT_ARG_INT} and @p{&arg}.
 *       @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_02}
 *    2. If @p{arg.i} is less than @p 0:
 *       @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_03},
 *       @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_04}
 *       1. Set the bits @p{FORMAT_FLAG_MINUS} in @p{spec.flags}.
 *       2. If @p{arg.i} is less than @p{-(intmax_t)INT_MAX}:
 *          @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_04}
 *          1. Set @p{st->error} to @p{EOVERFLOW}.
 *       3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_03}
 *          1. Set @p{spec.width} to @p{(int32_t)-arg.i}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_05}
 *       1. Set @p{spec.width} to @p{(int32_t)arg.i}.
 * 3. If @p{spec.precision_star} is @p true:
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_06},
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_07}
 *    1. Call @p get_arg() with the arguments @p st, @p{spec.precision_arg},
 *       @p{FORMAT_ARG_INT} and @p{&arg}.
 *       @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_06}
 *    2. If @p{arg.i} is less than @p 0:
 *       @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_06}
 *       1. Set @p{spec.precision} to @p{FORMAT_NO_PRECISION}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_07}
 *       1. Set @p{spec.precision} to @p{(int32_t)arg.i}.
 * 4. Call @p arg_type() with the argument @p{&spec}, then @p get_arg() with the
 *    arguments @p st, @p{spec.position}, that result and @p{&arg}.
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_08}
 * 5. If @p{st->error} is equal to @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_09},
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_10},
 *    @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_11}
 *    1. Depending on @p{spec.conversion}:
 *       1. Case @p{'d'} or @p{'i'}: @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_09}
 *          1. Call @p put_signed() with the arguments @p st, @p{&spec} and
 *             @p{arg.i}.
 *          2. Leave the switch.
 *       2. Case @p{'o'}, @p{'u'}, @p{'x'} or @p{'X'}:
 *          @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_09}
 *          1. Call @p put_unsigned() with the arguments @p st, @p{&spec} and
 *             @p{arg.u}.
 *          2. Leave the switch.
 *       3. Case @p{'c'}: @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_09}
 *          1. Call @p put_char() with the arguments @p st, @p{&spec} and
 *             @p{arg.i}.
 *          2. Leave the switch.
 *       4. Case @p{'s'}: @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_10}
 *          1. If @p{spec.length} is equal to @p{FORMAT_LENGTH_L}:
 *             1. Call @p put_wide() with the arguments @p st, @p{&spec} and
 *                @p{arg.ws}.
 *          2. Otherwise:
 *             1. Call @p put_string() with the arguments @p st, @p{&spec} and
 *                @p{arg.s}.
 *          3. Leave the switch.
 *       5. Case @p{'p'}: @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_09}
 *          1. Call @p put_pointer() with the arguments @p st, @p{&spec} and
 *             @p{arg.p}.
 *          2. Leave the switch.
 *       6. Case @p{'n'}: @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_09}
 *          1. Call @p store_count() with the arguments @p st, @p{&spec} and
 *             @p{&arg}.
 *          2. Leave the switch.
 *       7. Otherwise (default): @llrref{LLRQ_LIBC_FORMAT_CONVERT_SPEC_09}
 *          1. Call @p{__libc_format_float()} with the arguments @p st,
 *             @p{&spec} and @p{&arg}.
 *          2. Leave the switch.
 *
 * @calls
 * - get_arg()
 * - arg_type()
 * - put_signed()
 * - put_unsigned()
 * - put_char()
 * - put_wide()
 * - put_string()
 * - put_pointer()
 * - store_count()
 * - `__libc_format_float()`
 */
static void convert_spec(format_state_t *st, const format_spec_t *parsed)
{
    format_spec_t spec = *parsed;
    format_arg_t arg;

    if (spec.width_star) {
        get_arg(st, spec.width_arg, FORMAT_ARG_INT, &arg);
        if (arg.i < 0) {
            spec.flags |= FORMAT_FLAG_MINUS;
            if (arg.i < -(intmax_t) INT_MAX) {
                st->error = EOVERFLOW;
            } else {
                spec.width = (int32_t) -arg.i;
            }
        } else {
            spec.width = (int32_t) arg.i;
        }
    }
    if (spec.precision_star) {
        get_arg(st, spec.precision_arg, FORMAT_ARG_INT, &arg);
        if (arg.i < 0) {
            spec.precision = FORMAT_NO_PRECISION;
        } else {
            spec.precision = (int32_t) arg.i;
        }
    }
    get_arg(st, spec.position, arg_type(&spec), &arg);
    if (st->error == 0) {
        switch (spec.conversion) {
            case 'd':
            case 'i':
                put_signed(st, &spec, arg.i);
                break;
            case 'o':
            case 'u':
            case 'x':
            case 'X':
                put_unsigned(st, &spec, arg.u);
                break;
            case 'c':
                put_char(st, &spec, arg.i);
                break;
            case 's':
                if (spec.length == FORMAT_LENGTH_L) {
                    put_wide(st, &spec, arg.ws);
                } else {
                    put_string(st, &spec, arg.s);
                }
                break;
            case 'p':
                put_pointer(st, &spec, arg.p);
                break;
            case 'n':
                store_count(st, &spec, &arg);
                break;
            default:
                __libc_format_float(st, &spec, &arg);
                break;
        }
    }
}

/**
 * @funcname run
 *
 * @description
 * Writes the output of a valid format: its ordinary bytes, a @p{%} for each
 * @p{%%}, and the result of each conversion specification, until its end or the
 * first error.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{format, const char *, [in] The format, checked by @p scan_format().}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{spec, format_spec_t, A conversion specification}
 * @row{i, size_t, The index of the next byte of @p format}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_RUN_01}: @p run() shall write, in their order, each
 *   byte of @p format before its null byte that is not part of a conversion
 *   specification, a @p{'%%'} for each @p{%%}, and the result of each
 *   conversion specification, as @p convert_spec() writes it, stopping at the
 *   first error stored in @p{st->error}.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_RUN_01, LLRQ_LIBC_FORMAT_RUN_02,
 *     LLRQ_LIBC_FORMAT_RUN_03, LLRQ_LIBC_FORMAT_RUN_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_RUN_01}: @p run() shall read the bytes of @p format
 *   from the first while the byte reached is not @p{'\0'} and @p{st->error}
 *   is 0.
 *   @traced_from{HLRQ_LIBC_FORMAT_RUN_01}
 * - @llrid{LLRQ_LIBC_FORMAT_RUN_02}: If the byte reached is not @p{'%%'},
 *   @p run() shall call @p put_literal() once with @p st and that byte, and
 *   move to the next one.
 *   @traced_from{HLRQ_LIBC_FORMAT_RUN_01}
 * - @llrid{LLRQ_LIBC_FORMAT_RUN_03}: If the byte reached is @p{'%%'} and the
 *   next one is @p{'%%'}, @p run() shall call @p put_literal() once with @p st
 *   and @p{'%%'}, and move past both.
 *   @traced_from{HLRQ_LIBC_FORMAT_RUN_01}
 * - @llrid{LLRQ_LIBC_FORMAT_RUN_04}: If the byte reached is @p{'%%'} and the
 *   next one is not @p{'%%'}, @p run() shall call @p parse_spec() once with
 *   @p format and the index of the next byte, ignoring its result, then
 *   @p convert_spec() once with @p st and the specification, and move to the
 *   byte after the specification.
 *   @traced_from{HLRQ_LIBC_FORMAT_RUN_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_FORMAT_RUN_01}
 * 2. While @p{format[i]} is not equal to @p{'\0'} and @p{st->error} is equal to
 *    @p 0: @llrref{LLRQ_LIBC_FORMAT_RUN_01}
 *    1. If @p{format[i]} is not equal to @p{'%%'}:
 *       @llrref{LLRQ_LIBC_FORMAT_RUN_02}
 *       1. Call @p put_literal() with the arguments @p st and @p{format[i]}.
 *       2. Increment @p i.
 *    2. Otherwise, if @p{format[i + 1U]} is equal to @p{'%%'}:
 *       @llrref{LLRQ_LIBC_FORMAT_RUN_03}
 *       1. Call @p put_literal() with the arguments @p st and @p{'%%'}.
 *       2. Add @p{2U} to @p i.
 *    3. Otherwise: @llrref{LLRQ_LIBC_FORMAT_RUN_04}
 *       1. Call @p parse_spec() with the arguments @p format, @p{i + 1U},
 *          @p{&spec} and @p{&i}, and discard the result.
 *       2. Call @p convert_spec() with the arguments @p st and @p{&spec}.
 *
 * @calls
 * - put_literal()
 * - parse_spec()
 * - convert_spec()
 */
static void run(format_state_t *st, const char *format)
{
    format_spec_t spec;
    size_t i = 0U;

    while ((format[i] != '\0') && (st->error == 0)) {
        if (format[i] != '%') {
            put_literal(st, format[i]);
            i++;
        } else if (format[i + 1U] == '%') {
            put_literal(st, '%');
            i += 2U;
        } else {
            (void) parse_spec(format, i + 1U, &spec, &i);
            convert_spec(st, &spec);
        }
    }
}

/**
 * @funcname run_numbered
 *
 * @description
 * Writes the output of a valid numbered format: reads all its arguments first,
 * in their order, then writes the output taking each argument by its number.
 *
 * @params
 * @table
 * @row{st, format_state_t *, [in,out] The state of the conversion.}
 * @row{format, const char *, [in] The format, checked by @p scan_format().}
 * @row{scan, const format_scan_t *, [in] The types of its arguments.}
 * @row{ap, va_list *, [in,out] The list of arguments.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{args, format_arg_t[NL_ARGMAX], The arguments}
 * @row{k, uint32_t, The index of an argument}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT_RUN_NUMBERED_01}: @p run_numbered() shall read the
 *   arguments 1 to @p{scan->count} of @p{*ap}, in their order, each with its
 *   type in @p{scan->types}, and then write the output of @p format as @p run()
 *   does, taking each argument of a conversion by its number from those, and
 *   set @p{st->args} back to @p NULL.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT_RUN_NUMBERED_01,
 *     LLRQ_LIBC_FORMAT_RUN_NUMBERED_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT_RUN_NUMBERED_01}: @p run_numbered() shall call
 *   @p read_arg() once for each @p k from 0 to @p{scan->count} minus 1, with
 *   @p ap, @p{scan->types[k]} and the address of @p{args[k]}.
 *   @traced_from{HLRQ_LIBC_FORMAT_RUN_NUMBERED_01}
 * - @llrid{LLRQ_LIBC_FORMAT_RUN_NUMBERED_02}: @p run_numbered() shall then set
 *   @p{st->args} to @p args, call @p run() once with @p st and @p format, and
 *   set @p{st->args} to @p NULL.
 *   @traced_from{HLRQ_LIBC_FORMAT_RUN_NUMBERED_01}
 *
 * @design
 * 1. Set @p k to @p{0U}; then while @p k is less than @p{scan->count}, repeat
 *    (after each pass: increment @p k):
 *    @llrref{LLRQ_LIBC_FORMAT_RUN_NUMBERED_01}
 *    1. Call @p read_arg() with the arguments @p ap, @p{scan->types[k]} and
 *       @p{&args[k]}.
 * 2. Set @p{st->args} to @p args. @llrref{LLRQ_LIBC_FORMAT_RUN_NUMBERED_02}
 * 3. Call @p run() with the arguments @p st and @p format.
 *    @llrref{LLRQ_LIBC_FORMAT_RUN_NUMBERED_02}
 * 4. Set @p{st->args} to @p NULL. @llrref{LLRQ_LIBC_FORMAT_RUN_NUMBERED_02}
 *
 * @calls
 * - read_arg()
 * - run()
 */
static void run_numbered(format_state_t *st, const char *format,
                         const format_scan_t *scan, va_list *ap)
{
    format_arg_t args[NL_ARGMAX];
    uint32_t k;

    for (k = 0U; k < scan->count; k++) {
        read_arg(ap, scan->types[k], &args[k]);
    }
    st->args = args;
    run(st, format);
    st->args = NULL;
}

/**
 * @funcname __libc_format
 *
 * @description
 * Writes the output of a format and its arguments, byte by byte, with an output
 * function: the engine of printf(), snprintf(), sprintf() and their v forms. A
 * format is checked whole before anything is written; a numbered format has its
 * arguments read first.
 *
 * @params
 * @table
 * @row{emit, format_emit_fn_t, [in] The function that writes a byte.}
 * @row{data, void *, [in] The data of the output, passed to @p emit.}
 * @row{format, const char *, [in] The format, a string.}
 * @row{ap, va_list, [in] The arguments to convert.}
 * @endtable
 *
 * @return The number of bytes written, or -1 with @p errno set if there is an
 * error.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{st, format_state_t, The state of the conversion}
 * @row{scan, format_scan_t, What the format says of its arguments}
 * @row{args, va_list, A copy of @p ap}
 * @row{result, int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_01}: If @p format is valid (every
 *   conversion specification valid, with a field width and a precision of at
 *   most @p{INT_MAX}, no mix of numbered and unnumbered ones, no numbered
 *   argument taken with two types or left out), its output is at most
 *   @p{INT_MAX} bytes, every wide character of its @p{%%lc} and @p{%%ls}
 *   conversions has a code from 0 to @p{UCHAR_MAX} and the memory that a
 *   floating conversion asks for is available, @p{__libc_format()} shall write
 *   the output of @p format and of the arguments of @p ap with @p emit, passing
 *   it @p data, return the number of bytes written, and leave @p errno as it
 *   is.
 *   @traced_from{SRQ_LIBC_STDIO_001}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_02, LLRQ_LIBC_FORMAT___LIBC_FORMAT_03,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_04, LLRQ_LIBC_FORMAT___LIBC_FORMAT_05,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_06}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_02}: If @p format is not valid,
 *   @p{__libc_format()} shall write nothing, set @p errno to @p{EINVAL}, or to
 *   @p{EOVERFLOW} for a field width or a precision greater than @p{INT_MAX},
 *   and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_02, LLRQ_LIBC_FORMAT___LIBC_FORMAT_05,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_07}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_03}: If @p format is valid (every
 *   conversion specification valid, with a field width and a precision of at
 *   most @p{INT_MAX}, no mix of numbered and unnumbered ones, no numbered
 *   argument taken with two types or left out) and its output would have more
 *   than @p{INT_MAX} bytes, @p{__libc_format()} shall write the output before
 *   the byte or the field that would go past @p{INT_MAX}, set @p errno to
 *   @p{EOVERFLOW} and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_02, LLRQ_LIBC_FORMAT___LIBC_FORMAT_03,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_04, LLRQ_LIBC_FORMAT___LIBC_FORMAT_05,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_07}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_04}: If @p format is valid (every
 *   conversion specification valid, with a field width and a precision of at
 *   most @p{INT_MAX}, no mix of numbered and unnumbered ones, no numbered
 *   argument taken with two types or left out) and a wide character of a
 *   @p{%%lc} or @p{%%ls} conversion has a code less than 0 or greater than
 *   @p{UCHAR_MAX}, @p{__libc_format()} shall write the output before that
 *   conversion, set @p errno to @p{EILSEQ} and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_ERRNO_003, SRQ_LIBC_LOCALE_006}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_02, LLRQ_LIBC_FORMAT___LIBC_FORMAT_03,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_04, LLRQ_LIBC_FORMAT___LIBC_FORMAT_05,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_07}
 * - @hlrid{HLRQ_LIBC_FORMAT___LIBC_FORMAT_05}: If @p format is valid (every
 *   conversion specification valid, with a field width and a precision of at
 *   most @p{INT_MAX}, no mix of numbered and unnumbered ones, no numbered
 *   argument taken with two types or left out) and a floating conversion needs
 *   memory that @p malloc() can't give, @p{__libc_format()} shall write the
 *   output before that conversion, set @p errno to @p{ENOMEM} and return -1.
 *   @traced_from{SRQ_LIBC_STDIO_001, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_02, LLRQ_LIBC_FORMAT___LIBC_FORMAT_03,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_04, LLRQ_LIBC_FORMAT___LIBC_FORMAT_05,
 *     LLRQ_LIBC_FORMAT___LIBC_FORMAT_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01}: @p{__libc_format()} shall set
 *   @p{st.emit} to @p emit, @p{st.data} to @p data, @p{st.count} to 0 and
 *   @p{st.ap} and @p{st.args} to @p NULL, and copy @p ap to @p args with
 *   @p va_copy().
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_02, HLRQ_LIBC_FORMAT___LIBC_FORMAT_03,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_04, HLRQ_LIBC_FORMAT___LIBC_FORMAT_05}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_02}: @p{__libc_format()} shall call
 *   @p scan_format() once with @p format and the address of @p scan, and store
 *   the result in @p{st.error}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_02, HLRQ_LIBC_FORMAT___LIBC_FORMAT_03,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_04, HLRQ_LIBC_FORMAT___LIBC_FORMAT_05}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_03}: If @p{st.error} is then 0 and
 *   @p{scan.numbered} is @p true, @p{__libc_format()} shall call
 *   @p run_numbered() once with the address of @p st, @p format, the address of
 *   @p scan and the address of @p args.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_03, HLRQ_LIBC_FORMAT___LIBC_FORMAT_04,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_05}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_04}: If @p{st.error} is then 0 and
 *   @p{scan.numbered} is @p false, @p{__libc_format()} shall set @p{st.ap} to
 *   the address of @p args and call @p run() once with the address of @p st and
 *   @p format.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_03, HLRQ_LIBC_FORMAT___LIBC_FORMAT_04,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_05}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_05}: @p{__libc_format()} shall end
 *   @p args with @p va_end().
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_01,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_02, HLRQ_LIBC_FORMAT___LIBC_FORMAT_03,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_04, HLRQ_LIBC_FORMAT___LIBC_FORMAT_05}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_06}: If @p{st.error} is 0 at the end,
 *   @p{__libc_format()} shall return @p{st.count}, as @p{int}.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_01}
 * - @llrid{LLRQ_LIBC_FORMAT___LIBC_FORMAT_07}: If @p{st.error} is not 0 at the
 *   end, @p{__libc_format()} shall set @p errno to it and return -1.
 *   @traced_from{HLRQ_LIBC_FORMAT___LIBC_FORMAT_02,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_03, HLRQ_LIBC_FORMAT___LIBC_FORMAT_04,
 *     HLRQ_LIBC_FORMAT___LIBC_FORMAT_05}
 *
 * @design
 * 1. Set @p result to @p{-1}. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_07}
 * 2. Set @p{st.emit} to @p emit. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01}
 * 3. Set @p{st.data} to @p data. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01}
 * 4. Set @p{st.count} to @p{0U}. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01}
 * 5. Set @p{st.ap} to @p NULL. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01}
 * 6. Set @p{st.args} to @p NULL. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01}
 * 7. Use the macro @p va_copy() with the arguments @p args and @p ap.
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_01}
 * 8. Call @p scan_format() with the arguments @p format and @p{&scan}, and
 *    store the result in @p{st.error}.
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_02}
 * 9. If @p{st.error} is equal to @p 0:
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_03},
 *    @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_04}
 *    1. If @p{scan.numbered} is @p true:
 *       @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_03}
 *       1. Call @p run_numbered() with the arguments @p{&st}, @p format,
 *          @p{&scan} and @p{&args}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_04}
 *       1. Set @p{st.ap} to @p{&args}.
 *       2. Call @p run() with the arguments @p{&st} and @p format.
 * 10. Use the macro @p va_end() with the argument @p args.
 *     @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_05}
 * 11. If @p{st.error} is equal to @p 0:
 *     @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_06}
 *     1. Set @p result to @p{(int)st.count}.
 * 12. Otherwise: @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_07}
 *     1. Set @p errno to @p{st.error}.
 * 13. Return @p result. @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_06},
 *     @llrref{LLRQ_LIBC_FORMAT___LIBC_FORMAT_07}
 *
 * @calls
 * - scan_format()
 * - run_numbered()
 * - run()
 * - `__errno_location()`
 */
int __libc_format(format_emit_fn_t emit, void *data, const char *format,
                  va_list ap)
{
    format_state_t st;
    format_scan_t scan;
    va_list args;
    int result = -1;

    st.emit = emit;
    st.data = data;
    st.count = 0U;
    st.ap = NULL;
    st.args = NULL;
    va_copy(args, ap);
    st.error = scan_format(format, &scan);
    if (st.error == 0) {
        if (scan.numbered) {
            run_numbered(&st, format, &scan, &args);
        } else {
            st.ap = &args;
            run(&st, format);
        }
    }
    va_end(args);
    if (st.error == 0) {
        result = (int) st.count;
    } else {
        errno = st.error;
    }
    return result;
}
