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

// inet_pton() of libc.

/**
 * @file
 * inet_pton().
 */

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include "network_internal.h"

/**
 * @funcname read_number
 *
 * @description
 * Reads one number of the text of an address: one to three decimal digits, also
 * zeros before others, and not more than 255.
 *
 * @params
 * @table
 * @row{text, const char *, [in] The text, which begins with the number.}
 * @row{number, uint8_t *, [out] The number, if there is one.}
 * @endtable
 *
 * @return How many digits the number has, or 0 if there is no such number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{length, size_t, How many digits are read}
 * @row{value, unsigned int, The number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_INET_PTON_READ_NUMBER_01}: If @p text begins with one to
 *   three digits that are a number of at most 255, @p read_number() shall store
 *   this number at @p number and return how many digits it has.
 *   @traced_from{SRQ_LIBC_NET_003}
 *   @traces_to{LLRQ_LIBC_INET_PTON_READ_NUMBER_01}
 * - @hlrid{HLRQ_LIBC_INET_PTON_READ_NUMBER_02}: If @p text does not begin with
 *   a digit, or its first digits, at most three, are a larger number,
 *   @p read_number() shall return 0.
 *   @traced_from{SRQ_LIBC_NET_003}
 *   @traces_to{LLRQ_LIBC_INET_PTON_READ_NUMBER_02,
 *     LLRQ_LIBC_INET_PTON_READ_NUMBER_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_INET_PTON_READ_NUMBER_01}: If the digits at the start of
 *   @p{text}, at most @p{IPV4_DIGITS_MAX}, are a decimal number that is not
 *   greater than @p{IPV4_NUMBER_MAX}, @p read_number() shall store it at
 *   @p number and return how many digits they are, which is 0 without a digit.
 *   @traced_from{HLRQ_LIBC_INET_PTON_READ_NUMBER_01,
 *     HLRQ_LIBC_INET_PTON_READ_NUMBER_02}
 * - @llrid{LLRQ_LIBC_INET_PTON_READ_NUMBER_02}: If they are a number that is
 *   greater than @p{IPV4_NUMBER_MAX}, @p read_number() shall return 0.
 *   @traced_from{HLRQ_LIBC_INET_PTON_READ_NUMBER_02}
 *
 * @design
 * 1. Set @p value to @p{0U}. @llrref{LLRQ_LIBC_INET_PTON_READ_NUMBER_01}
 * 2. Set @p length to @p{0U}. @llrref{LLRQ_LIBC_INET_PTON_READ_NUMBER_01}
 * 3. While @p length is less than @p{IPV4_DIGITS_MAX} and
 *    @p{isdigit((int) text[length])} is not equal to @p{0}:
 *    @llrref{LLRQ_LIBC_INET_PTON_READ_NUMBER_01}
 *    1. Set @p value to @p{(value * DECIMAL_BASE) + ((unsigned int)
 *       text[length] - (unsigned int) '0')}.
 *    2. Increment @p length.
 * 4. If @p value is greater than @p{IPV4_NUMBER_MAX}:
 *    @llrref{LLRQ_LIBC_INET_PTON_READ_NUMBER_02}
 *    1. Set @p length to @p{0U}.
 * 5. Set @p{*number} to @p{(uint8_t) (value & IPV4_NUMBER_MAX)}.
 *    @llrref{LLRQ_LIBC_INET_PTON_READ_NUMBER_01}
 * 6. Return @p length. @llrref{LLRQ_LIBC_INET_PTON_READ_NUMBER_01},
 *    @llrref{LLRQ_LIBC_INET_PTON_READ_NUMBER_02}
 *
 * @calls
 * - isdigit()
 */
static size_t read_number(const char *text, uint8_t *number)
{
    unsigned int value = 0U;
    size_t length = 0U;

    while ((length < IPV4_DIGITS_MAX) && (isdigit((int) text[length]) != 0)) {
        value = (value * DECIMAL_BASE) +
                ((unsigned int) text[length] - (unsigned int) '0');
        length++;
    }
    if (value > IPV4_NUMBER_MAX) {
        length = 0U;
    }
    *number = (uint8_t) (value & IPV4_NUMBER_MAX);

    return length;
}

/**
 * @funcname read_address
 *
 * @description
 * Reads the text of an address of IPv4: four numbers with a point between two
 * of them, and nothing else.
 *
 * @params
 * @table
 * @row{text, const char *, [in] The text.}
 * @row{address, uint8_t[], [out] The bytes of the address, if it is one.}
 * @endtable
 *
 * @return Whether the text is an address.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{end, char, What has to be behind the number}
 * @row{i, size_t, The index of the number}
 * @row{is_valid, bool, Whether all numbers so far are right}
 * @row{length, const size_t, How many digits the number has}
 * @row{next, const char *, What is not read yet}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_INET_PTON_READ_ADDRESS_01}: If @p text is an address,
 *   @p read_address() shall store its bytes at @p address, the first number
 *   first, and return true.
 *   @traced_from{SRQ_LIBC_NET_003}
 *   @traces_to{LLRQ_LIBC_INET_PTON_READ_ADDRESS_01,
 *     LLRQ_LIBC_INET_PTON_READ_ADDRESS_02}
 * - @hlrid{HLRQ_LIBC_INET_PTON_READ_ADDRESS_02}: If @p text is no address,
 *   @p read_address() shall return false.
 *   @traced_from{SRQ_LIBC_NET_003}
 *   @traces_to{LLRQ_LIBC_INET_PTON_READ_ADDRESS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_INET_PTON_READ_ADDRESS_01}: @p read_address() shall call
 *   @p read_number() for each of the @p{IPV4_BYTES} numbers, in their order,
 *   with what is behind the point of the one before, or @p text for the first
 *   one, and the place of the byte in @p{address}, as long as the numbers
 *   before are right.
 *   @traced_from{HLRQ_LIBC_INET_PTON_READ_ADDRESS_01}
 * - @llrid{LLRQ_LIBC_INET_PTON_READ_ADDRESS_02}: @p read_address() shall return
 *   true if and only if @p read_number() returns another number than 0 for each
 *   of them, and a point is behind each but the last one, and the end of the
 *   text behind the last one.
 *   @traced_from{HLRQ_LIBC_INET_PTON_READ_ADDRESS_01,
 *     HLRQ_LIBC_INET_PTON_READ_ADDRESS_02}
 *
 * @design
 * 1. Set @p next to @p text. @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_01}
 * 2. Set @p is_valid to @p{true}. @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_02}
 * 3. Set @p i to @p{0U}; then while @p is_valid is true and @p i is less than
 *    @p{IPV4_BYTES}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_01},
 *    @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_02}
 *    1. Set @p length to @p{read_number(next, &address[i])}.
 *    2. Set @p end to @p{'.'}. @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_02}
 *    3. If @p i is equal to @p{(IPV4_BYTES - 1U)}:
 *       @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_02}
 *       1. Set @p end to @p{'\0'}.
 *    4. Set @p is_valid to whether @p length is greater than @p{0U} and
 *       @p{next[length]} is equal to @p end.
 *       @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_02}
 *    5. Set @p next to the address of @p{next[length]}.
 *       @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_01}
 *    6. If @p is_valid is true and @p end is not equal to @p{'\0'}:
 *       @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_01}
 *       1. Set @p next to the address of @p{next[1]}.
 * 4. Return @p is_valid. @llrref{LLRQ_LIBC_INET_PTON_READ_ADDRESS_02}
 *
 * @calls
 * - read_number()
 */
static bool read_address(const char *text, uint8_t address[IPV4_BYTES])
{
    const char *next = text;
    bool is_valid = true;

    for (size_t i = 0U; is_valid && (i < IPV4_BYTES); i++) {
        const size_t length = read_number(next, &address[i]);
        char end = '.';

        if (i == (IPV4_BYTES - 1U)) {
            end = '\0';
        }
        is_valid = (length > 0U) && (next[length] == end);
        next = &next[length];
        if (is_valid && (end != '\0')) {
            next = &next[1];
        }
    }

    return is_valid;
}

/**
 * @funcname inet_pton
 *
 * @description
 * Reads an address of IPv4 from a text (POSIX). Its numbers are decimal, also
 * with zeros before them.
 *
 * @params
 * @table
 * @row{af, int, [in] The address family: AF_INET.}
 * @row{src, const char *, [in] The text.}
 * @row{dst, void *, [out] The address, in network byte order.}
 * @endtable
 *
 * @return 1, 0 if the text is no address, or -1 with errno set to EAFNOSUPPORT.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, uint8_t[], The bytes of the address}
 * @row{result, int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_INET_PTON_INET_PTON_01}: If @p af is @p{AF_INET} and
 *   @p src is four numbers from 0 to 255, each of one to three digits, with a
 *   point between two of them, @p inet_pton() shall store the address at @p dst
 *   and return 1.
 *   @traced_from{SRQ_LIBC_NET_003}
 *   @traces_to{LLRQ_LIBC_INET_PTON_INET_PTON_01}
 * - @hlrid{HLRQ_LIBC_INET_PTON_INET_PTON_02}: If @p af is @p{AF_INET} and
 *   @p src is another text, @p inet_pton() shall return 0 without writing at
 *   @p{dst}.
 *   @traced_from{SRQ_LIBC_NET_003}
 *   @traces_to{LLRQ_LIBC_INET_PTON_INET_PTON_02}
 * - @hlrid{HLRQ_LIBC_INET_PTON_INET_PTON_03}: If @p af is not @p{AF_INET},
 *   @p inet_pton() shall set @p errno to @p{EAFNOSUPPORT} and return -1.
 *   @traced_from{SRQ_LIBC_NET_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_INET_PTON_INET_PTON_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_INET_PTON_INET_PTON_01}: If @p af is @p{AF_INET} and
 *   @p read_address() returns true for @p{src}, @p inet_pton() shall copy the
 *   @p{IPV4_BYTES} bytes that it has stored to @p dst and return 1.
 *   @traced_from{HLRQ_LIBC_INET_PTON_INET_PTON_01}
 * - @llrid{LLRQ_LIBC_INET_PTON_INET_PTON_02}: If @p af is @p{AF_INET} and
 *   @p read_address() returns false for @p{src}, @p inet_pton() shall return 0
 *   without writing at @p{dst}.
 *   @traced_from{HLRQ_LIBC_INET_PTON_INET_PTON_02}
 * - @llrid{LLRQ_LIBC_INET_PTON_INET_PTON_03}: If @p af is not @p{AF_INET},
 *   @p inet_pton() shall set @p errno to @p{EAFNOSUPPORT} and return -1.
 *   @traced_from{HLRQ_LIBC_INET_PTON_INET_PTON_03}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_INET_PTON_INET_PTON_02}
 * 2. If @p af is not equal to @p{AF_INET}:
 *    @llrref{LLRQ_LIBC_INET_PTON_INET_PTON_03}
 *    1. Set @p errno to @p{EAFNOSUPPORT}.
 *    2. Set @p result to @p{-1}.
 * 3. Otherwise, if @p{read_address(src, address)} is true:
 *    @llrref{LLRQ_LIBC_INET_PTON_INET_PTON_01},
 *    @llrref{LLRQ_LIBC_INET_PTON_INET_PTON_02}
 *    1. Call @p memcpy() with the arguments @p dst, @p address and
 *       @p{sizeof(address)}, and discard the result.
 *       @llrref{LLRQ_LIBC_INET_PTON_INET_PTON_01}
 *    2. Set @p result to @p 1. @llrref{LLRQ_LIBC_INET_PTON_INET_PTON_01}
 * 4. Return @p result. @llrref{LLRQ_LIBC_INET_PTON_INET_PTON_01},
 *    @llrref{LLRQ_LIBC_INET_PTON_INET_PTON_02},
 *    @llrref{LLRQ_LIBC_INET_PTON_INET_PTON_03}
 *
 * @calls
 * - `__errno_location()`
 * - read_address()
 * - memcpy()
 */
int inet_pton(int af, const char *src, void *dst)
{
    uint8_t address[IPV4_BYTES];
    int result = 0;

    if (af != AF_INET) {
        errno = EAFNOSUPPORT;
        result = -1;
    } else if (read_address(src, address)) {
        (void) memcpy(dst, address, sizeof(address));
        result = 1;
    } else {
        // The text is no address: dst stays as it is.
    }

    return result;
}
