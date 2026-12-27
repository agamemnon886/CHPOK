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
 */

/*
	Checks of memcpy(), memmove() and memset() for the libc test (partition
	P1). These functions go through the memory in pieces of several bytes
	where they can, and in single bytes at the ends. Which way they take
	depends on the addresses and on the number of bytes. So each function is
	called with each length from 0 to MOST bytes, at each place in a block
	of 16 bytes, and memmove() with each distance up to FAR bytes in both
	directions. The last calls have as many bytes as a long message.

	After each call, all bytes are compared with the ones that should be
	there: those that the function has to write, and those before and behind
	them, which it has to leave alone. The checks do this with loops of
	their own, not with other functions of libc.
*/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "mem_test.h"

// The most bytes of the calls at each place: four blocks of 16 bytes.
#define MOST 64U

/*
	The places: 16 bytes further, the functions take the same way. So the
	places cover every alignment, wherever an area begins.
*/
#define PLACES 16U

// The largest distance between the areas of memmove(): more than a block.
#define FAR 20U

// The bytes before the first place and behind the last byte: more than FAR.
#define GUARD 24U

// The memory of a call. Its size is less than UNTOUCHED: see fill().
#define AREA (GUARD + PLACES + MOST + GUARD)

// The bytes of the long call: the largest message of a port in the tests.
#define LONG 8192U

// The places of the long calls: they cover each alignment to 32 bits.
#define LONG_PLACES 4U

// What the destination has before the call. No byte of a source has it.
#define UNTOUCHED 0xeeU

// The bits of a byte: memset() uses only these of its value.
#define BYTE_BITS 0xffU

static uint8_t area[AREA];
static uint8_t wanted[AREA];
static uint8_t long_source[LONG + PLACES];
static uint8_t long_area[LONG + PLACES];

/*
	The calls since the last report, those of them that have left a wrong
	byte, and those that have returned something else than the destination.
*/
static uint32_t calls;
static uint32_t wrong_bytes;
static uint32_t wrong_results;

// Prints the result of a check and returns 1 if it failed, else 0.
static int32_t mem_check(const char *name, const char *what, uint32_t wrong)
{
    if (wrong == 0U) {
        (void) printf("TEST %s: %s (%u calls): PASS\n", name, what,
                      (unsigned) calls);
        return 0;
    } else {
        (void) printf("TEST %s: %s: FAIL (%u of %u calls are wrong)\n", name,
                      what, (unsigned) wrong, (unsigned) calls);
        return 1;
    }
}

// The two checks of the calls since the last report: returns how many failed.
static int32_t report(const char *name, const char *what)
{
    int32_t fails = mem_check(name, what, wrong_bytes);

    fails += mem_check(name, "returns the destination", wrong_results);
    calls = 0U;
    wrong_bytes = 0U;
    wrong_results = 0U;
    return fails;
}

// Gives each byte of an area its place as its value: no two are the same.
static void fill(uint8_t bytes[], size_t size)
{
    for (size_t i = 0U; i < size; i++) {
        bytes[i] = (uint8_t) i;
    }
}

// Gives all bytes of an area the same value.
static void fill_with(uint8_t bytes[], size_t size, uint8_t value)
{
    for (size_t i = 0U; i < size; i++) {
        bytes[i] = value;
    }
}

/*
	Compares the area with what it should be, and the result of the function
	with the destination, which begins at `to` in the area.
*/
static void compare(const void *result, size_t to)
{
    bool is_same = true;

    for (size_t i = 0U; i < AREA; i++) {
        if (area[i] != wanted[i]) {
            is_same = false;
        }
    }
    calls++;
    if (!is_same) {
        wrong_bytes++;
    }
    if (result != &area[to]) {
        wrong_results++;
    }
}

static int32_t test_memcpy(void)
{
    static uint8_t source[AREA];

    fill(source, AREA);
    for (size_t to = GUARD; to < (GUARD + PLACES); to++) {
        for (size_t from = GUARD; from < (GUARD + PLACES); from++) {
            fill_with(wanted, AREA, UNTOUCHED);
            for (size_t n = 0U; n <= MOST; n++) {
                // Of the last length, only the last byte is missing.
                if (n > 0U) {
                    wanted[to + n - 1U] = source[from + n - 1U];
                }
                fill_with(area, AREA, UNTOUCHED);
                compare(memcpy(&area[to], &source[from], n), to);
            }
        }
    }
    return report(HLR_MEMCPY, "each length at each place");
}

static int32_t test_memmove(void)
{
    // `to` goes from FAR bytes before the source to FAR bytes behind it.
    for (size_t from = GUARD; from < (GUARD + PLACES); from++) {
        for (size_t to = from - FAR; to <= (from + FAR); to++) {
            fill(wanted, AREA);
            for (size_t n = 0U; n <= MOST; n++) {
                // The value of a byte of the source is its place.
                if (n > 0U) {
                    wanted[to + n - 1U] = (uint8_t) (from + n - 1U);
                }
                fill(area, AREA);
                compare(memmove(&area[to], &area[from], n), to);
            }
        }
    }
    return report(HLR_MEMMOVE, "each length, place and distance");
}

static int32_t test_memset(void)
{
    // The last two have more bits than a byte.
    static const int32_t values[] = { 0, 0x5a, 0xff, 0x141, -2 };

    for (size_t v = 0U; v < (sizeof(values) / sizeof(values[0])); v++) {
        uint8_t value = (uint8_t) ((uint32_t) values[v] & BYTE_BITS);

        for (size_t to = GUARD; to < (GUARD + PLACES); to++) {
            fill_with(wanted, AREA, UNTOUCHED);
            for (size_t n = 0U; n <= MOST; n++) {
                if (n > 0U) {
                    wanted[to + n - 1U] = value;
                }
                fill_with(area, AREA, UNTOUCHED);
                compare(memset(&area[to], values[v], n), to);
            }
        }
    }
    return report(HLR_MEMSET, "each length at each place");
}

/*
	Compares the long area: LONG bytes from `to` on have to be those of the
	long source from `from` on, and the others have to be untouched.
*/
static void compare_long(const void *result, size_t to, size_t from)
{
    bool is_same = true;

    for (size_t i = 0U; i < (LONG + PLACES); i++) {
        uint8_t want = UNTOUCHED;

        if ((i >= to) && (i < (to + LONG))) {
            want = long_source[i - to + from];
        }
        if (long_area[i] != want) {
            is_same = false;
        }
    }
    calls++;
    if (!is_same) {
        wrong_bytes++;
    }
    if (result != &long_area[to]) {
        wrong_results++;
    }
}

static int32_t test_long(void)
{
    const void *result;
    int32_t fails;

    // The bytes differ from those one or more blocks further.
    for (size_t i = 0U; i < (LONG + PLACES); i++) {
        long_source[i] = (uint8_t) (i % (UNTOUCHED - 1U));
    }
    for (size_t to = 0U; to < LONG_PLACES; to++) {
        for (size_t from = 0U; from < LONG_PLACES; from++) {
            fill_with(long_area, LONG + PLACES, UNTOUCHED);
            result = memcpy(&long_area[to], &long_source[from], LONG);
            compare_long(result, to, from);
        }
    }
    fails = report(HLR_MEMCPY, "8192 bytes");

    // All bytes of the area move by one place, in both directions.
    fill_with(long_area, LONG + PLACES, UNTOUCHED);
    for (size_t i = 0U; i < LONG; i++) {
        long_area[i] = long_source[i];
    }
    result = memmove(&long_area[1], long_area, LONG);
    // The first byte of the source is still there, in front of its copy.
    long_area[0] = UNTOUCHED;
    compare_long(result, 1U, 0U);
    result = memmove(long_area, &long_area[1], LONG);
    // So is its last byte now, behind the copy.
    long_area[LONG] = UNTOUCHED;
    compare_long(result, 0U, 0U);
    fails += report(HLR_MEMMOVE, "8192 bytes by one place");

    fill_with(long_area, LONG + PLACES, UNTOUCHED);
    fill_with(long_source, LONG + PLACES, 1U);
    compare_long(memset(&long_area[1], 1, LONG), 1U, 0U);
    fails += report(HLR_MEMSET, "8192 bytes");
    return fails;
}

int32_t mem_test(void)
{
    int32_t fails = test_memcpy();

    fails += test_memmove();
    fails += test_memset();
    fails += test_long();
    return fails;
}
