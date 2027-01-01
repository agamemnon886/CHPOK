/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 */

// inet_ntop() of libc.

/*
	MISRA C:2025 Rule 11.5 deviation (this file): the standard gives
	inet_ntop() the address as a pointer to void.
*/

/**
 * @file
 * inet_ntop().
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include "network_internal.h"

/**
 * @funcname __libc_write_number
 *
 * @description
 * Writes a number of at most five digits as a decimal text, without zeros
 * before it. There is no 0 at the end of the text.
 *
 * @params
 * @table
 * @row{number, unsigned int, [in] The number, at most 99999.}
 * @row{text, char *, [out] Where its digits are written.}
 * @endtable
 *
 * @return How many digits the number has.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{digit, const unsigned int, The next digit}
 * @row{divisor, unsigned int, What gives this digit: a power of 10}
 * @row{length, size_t, How many digits are written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_01}:
 *   @p{__libc_write_number()} shall write the digits of @p number at @p{text},
 *   without zeros before them (0 has one digit), and return how many they are.
 *   @traced_from{SRQ_LIBC_NET_002, SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_01,
 *     LLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_01}: For each power of 10
 *   from @p{NUMBER_DIVISOR} down to 1, @p{__libc_write_number()} shall write
 *   the digit of @p number for it behind those that are written already, if it
 *   is not 0, or a digit is written already, or the power is 1.
 *   @traced_from{HLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_01}
 * - @llrid{LLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_02}:
 *   @p{__libc_write_number()} shall return how many digits it has written.
 *   @traced_from{HLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_01}
 *
 * @design
 * 1. Set @p divisor to @p{NUMBER_DIVISOR}.
 *    @llrref{LLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_01}
 * 2. Set @p length to @p{0U}.
 *    @llrref{LLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_02}
 * 3. While @p divisor is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_01}
 *    1. Set @p digit to @p{(number / divisor) % DECIMAL_BASE}.
 *    2. If @p digit is not equal to @p{0U}, @p length is greater than @p{0U} or
 *       @p divisor is equal to @p{1U}:
 *       1. Set @p{text[length]} to @p{"0123456789"[digit]}.
 *       2. Increment @p length.
 *    3. Divide @p divisor by @p{DECIMAL_BASE}.
 * 4. Return @p length. @llrref{LLRQ_LIBC_INET_NTOP___LIBC_WRITE_NUMBER_02}
 *
 * @calls
 * None.
 */
size_t __libc_write_number(unsigned int number, char *text)
{
    unsigned int divisor = NUMBER_DIVISOR;
    size_t length = 0U;

    while (divisor > 0U) {
        const unsigned int digit = (number / divisor) % DECIMAL_BASE;

        // The last digit is always written.
        if ((digit != 0U) || (length > 0U) || (divisor == 1U)) {
            text[length] = "0123456789"[digit];
            length++;
        }
        divisor /= DECIMAL_BASE;
    }

    return length;
}

/**
 * @funcname inet_ntop
 *
 * @description
 * Writes an address of IPv4 as a text (POSIX): its four bytes as decimal
 * numbers, with points between them.
 *
 * @params
 * @table
 * @row{af, int, [in] The address family: AF_INET.}
 * @row{src, const void *, [in] The address, in network byte order.}
 * @row{dst, char *, [out] The buffer for the text.}
 * @row{size, socklen_t, [in] The size of the buffer, in bytes.}
 * @endtable
 *
 * @return dst, or NULL with errno set to EAFNOSUPPORT or ENOSPC.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, const uint8_t *, The bytes of the address}
 * @row{i, size_t, The index of a byte}
 * @row{length, size_t, The length of the text}
 * @row{result, const char *, The result}
 * @row{text, char[], The text}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_INET_NTOP_INET_NTOP_01}: If @p af is @p{AF_INET} and the
 *   buffer has room for the text of the address at @p src and a 0,
 *   @p inet_ntop() shall write both at @p dst and return @p{dst}.
 *   @traced_from{SRQ_LIBC_NET_002}
 *   @traces_to{LLRQ_LIBC_INET_NTOP_INET_NTOP_01,
 *     LLRQ_LIBC_INET_NTOP_INET_NTOP_02}
 * - @hlrid{HLRQ_LIBC_INET_NTOP_INET_NTOP_02}: If @p af is not @p{AF_INET},
 *   @p inet_ntop() shall set @p errno to @p{EAFNOSUPPORT} and return NULL.
 *   @traced_from{SRQ_LIBC_NET_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_INET_NTOP_INET_NTOP_04}
 * - @hlrid{HLRQ_LIBC_INET_NTOP_INET_NTOP_03}: If the buffer is too small,
 *   @p inet_ntop() shall set @p errno to @p{ENOSPC} and return NULL without
 *   writing to it.
 *   @traced_from{SRQ_LIBC_NET_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_INET_NTOP_INET_NTOP_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_INET_NTOP_INET_NTOP_01}: If @p af is @p{AF_INET},
 *   @p inet_ntop() shall make a text of the results of
 *   @p{__libc_write_number()} for the @p{IPV4_BYTES} bytes at @p{src}, with a
 *   point between two of them and a 0 at the end.
 *   @traced_from{HLRQ_LIBC_INET_NTOP_INET_NTOP_01}
 * - @llrid{LLRQ_LIBC_INET_NTOP_INET_NTOP_02}: If this text, with its 0, is not
 *   longer than @p{size}, @p inet_ntop() shall copy it to @p dst and return
 *   @p{dst}.
 *   @traced_from{HLRQ_LIBC_INET_NTOP_INET_NTOP_01}
 * - @llrid{LLRQ_LIBC_INET_NTOP_INET_NTOP_03}: If this text, with its 0, is
 *   longer than @p{size}, @p inet_ntop() shall set @p errno to @p{ENOSPC} and
 *   return NULL.
 *   @traced_from{HLRQ_LIBC_INET_NTOP_INET_NTOP_03}
 * - @llrid{LLRQ_LIBC_INET_NTOP_INET_NTOP_04}: If @p af is not @p{AF_INET},
 *   @p inet_ntop() shall set @p errno to @p{EAFNOSUPPORT} and return NULL.
 *   @traced_from{HLRQ_LIBC_INET_NTOP_INET_NTOP_02}
 *
 * @design
 * 1. Set @p address to @p src. @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_01}
 * 2. Set @p result to @p NULL. @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_03},
 *    @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_04}
 * 3. Set @p length to @p{0U}. @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_01}
 * 4. If @p af is not equal to @p{AF_INET}:
 *    @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_04}
 *    1. Set @p errno to @p{EAFNOSUPPORT}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_01},
 *    @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_02},
 *    @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_03}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p{IPV4_BYTES}, repeat
 *       (after each pass: increment @p i):
 *       @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_01}
 *       1. Add @p{__libc_write_number(address[i], &text[length])} to @p length.
 *       2. Set @p{text[length]} to @p{'.'}.
 *       3. Increment @p length.
 *    2. Set @p{text[length - 1U]} to @p{'\0'}.
 *       @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_01}
 *    3. If @p length is greater than @p size:
 *       @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_03}
 *       1. Set @p errno to @p{ENOSPC}.
 *    4. Otherwise: @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_02}
 *       1. Call @p memcpy() with the arguments @p dst, @p text and @p length,
 *          and discard the result.
 *       2. Set @p result to @p dst.
 * 6. Return @p result. @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_02},
 *    @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_03},
 *    @llrref{LLRQ_LIBC_INET_NTOP_INET_NTOP_04}
 *
 * @calls
 * - `__errno_location()`
 * - `__libc_write_number()`
 * - memcpy()
 */
const char *inet_ntop(int af, const void *src, char *dst, socklen_t size)
{
    const uint8_t *address = src;
    const char *result = NULL;
    char text[INET_ADDRSTRLEN];
    size_t length = 0U;

    if (af != AF_INET) {
        errno = EAFNOSUPPORT;
    } else {
        for (size_t i = 0U; i < IPV4_BYTES; i++) {
            length += __libc_write_number(address[i], &text[length]);
            // A point behind each number, and at last the end of the text.
            text[length] = '.';
            length++;
        }
        text[length - 1U] = '\0';

        if (length > size) {
            errno = ENOSPC;
        } else {
            (void) memcpy(dst, text, length);
            result = dst;
        }
    }

    return result;
}
