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
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: braces around
 * all if/else bodies; discarded printf() results are cast to void; the
 * printed values have the types of their formats; a negative length is
 * rejected like 0 (the last line printed the uninitialized buffer).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * hexdump(): prints memory in hex and ASCII, 16 bytes per line.
 */

#include <debug.h>
#include <stdio.h>

/**
 * @funcname hexdump
 *
 * @description
 * Prints memory in hex and ASCII, 16 bytes per line with their offset
 * (non-printable characters as dots).
 *
 * @params
 * @table
 * @row{addr, const void *, [in] The memory.}
 * @row{len, int32_t, [in] Its length.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{buff, char[17], The ASCII of the line}
 * @row{i, int32_t, The index of the byte}
 * @row{pc, const uint8_t *, The memory, as bytes}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p pc to @p{(const uint8_t*)addr}.
 * 2. If @p len is less than or equal to @p 0:
 *    1. Call @p printf() with the argument @p{"Len is zero\n"}.
 *    2. Return.
 * 3. Set @p i to @p 0; then while @p i is less than @p len, repeat (after each
 *    pass: increment @p i):
 *    1. If @p{(i % 16)} is equal to @p 0:
 *       1. If @p i is not equal to @p 0:
 *          1. Call @p printf() with the arguments @p{" %%s\n"} and @p buff.
 *       2. Call @p printf() with the arguments @p{" %04x "} and
 *          @p{(unsigned int) i}.
 *    2. Call @p printf() with the arguments @p{" %02x"} and
 *       @p{(unsigned int) pc[i]}.
 *    3. If @p{pc[i]} is less than @p{0x20U} or @p{pc[i]} is greater than
 *       @p{0x7eU}:
 *       1. Set @p{buff[i % 16]} to @p{'.'}.
 *    4. Otherwise:
 *       1. Set @p{buff[i % 16]} to @p{(char) pc[i]}.
 *    5. Set @p{buff[(i % 16) + 1]} to @p{'\0'}.
 * 4. While @p{(i % 16)} is not equal to @p 0:
 *    1. Call @p printf() with the argument @p{" "}.
 *    2. Increment @p i.
 * 5. Call @p printf() with the arguments @p{" %%s\n"} and @p buff.
 *
 * @calls
 * - printf()
 */
void hexdump (const void *addr, int32_t len)
{
    int32_t i;
    char buff[17];
    /* MISRA C:2025 Rule 11.5 deviation: the bytes of any object are dumped,
     * so it is passed as a pointer to void. */
    const uint8_t *pc = (const uint8_t*)addr;

    if (len <= 0) {
        (void) printf("Len is zero\n");
        return;
    }

    // Process every byte in the data.
    for (i = 0; i < len; i++) {
        // Multiple of 16 means new line (with line offset).

        if ((i % 16) == 0) {
            // Just don't print ASCII for the zeroth line.
            if (i != 0) {
                (void) printf("  %s\n", buff);
            }

            // Output the offset.
            (void) printf("  %04x ", (unsigned int) i);
        }

        // Now the hex code for the specific character.
        (void) printf(" %02x", (unsigned int) pc[i]);

        // And store a printable ASCII character for later.
        if ((pc[i] < 0x20U) || (pc[i] > 0x7eU)) {
            buff[i % 16] = '.';
        } else {
            buff[i % 16] = (char) pc[i];
        }
        buff[(i % 16) + 1] = '\0';
    }

    // Pad out last line if not exactly 16 characters.
    while ((i % 16) != 0) {
        (void) printf("   ");
        i++;
    }

    // And print the final ASCII bit.
    (void) printf("  %s\n", buff);
}
