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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; U suffixes for unsigned constants; overlapping
 * areas are copied in the right direction (the direction was reversed,
 * which corrupted the copy); the addresses are compared as integers;
 * deviations are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * memmove() of libpok (GCC requires it even for a freestanding
 * environment).
 */

#include <string.h>
#include <stdint.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memmove() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */

/**
 * @funcname memmove
 *
 * @description
 * Copies a block of memory that may overlap the destination (C standard): from
 * the beginning if the destination starts before the source or the areas don't
 * overlap, from the end otherwise.
 *
 * @params
 * @table
 * @row{dest, void *, [out] The destination.}
 * @row{src, const void *, [in] The source.}
 * @row{n, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return dest.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, unsigned char *, The destination, as bytes}
 * @row{d_addr, uintptr_t, The address of the destination}
 * @row{i, size_t, The index of the byte}
 * @row{s, const unsigned char *, The source, as bytes}
 * @row{s_addr, uintptr_t, The address of the source}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p d to @p{(unsigned char *) dest}.
 * 2. Set @p s to @p{(const unsigned char *) src}.
 * 3. Set @p d_addr to @p{(uintptr_t) dest}.
 * 4. Set @p s_addr to @p{(uintptr_t) src}.
 * 5. If @p d_addr is less than or equal to @p s_addr or @p d_addr is greater
 *    than or equal to @p{(s_addr + n)}:
 *    1. Set @p i to @p{0U}; then while @p i is less than @p n, repeat (after
 *       each pass: increment @p i):
 *       1. Set @p{d[i]} to @p{s[i]}.
 * 6. Otherwise:
 *    1. Set @p i to @p n.
 *    2. While @p i is greater than @p{0U}:
 *       1. Decrement @p i.
 *       2. Set @p{d[i]} to @p{s[i]}.
 * 7. Return @p dest.
 *
 * @calls
 * None.
 */
void *memmove(void* dest, const void* src, size_t n)
{
    unsigned char *d = (unsigned char *) dest;
    const unsigned char *s = (const unsigned char *) src;

    /*
     * MISRA C:2025 Rule 11.6 deviation: dest and src may point into different
     * objects, which cannot be compared as pointers (Rule 18.3). Their
     * addresses are compared as integers to choose the copy direction.
     */
    uintptr_t d_addr = (uintptr_t) dest;
    uintptr_t s_addr = (uintptr_t) src;

    if ((d_addr <= s_addr) || (d_addr >= (s_addr + n))) {
        // dest starts before src or the areas don't overlap: copy from the
        // beginning.
        for (size_t i = 0U; i < n; i++) {
            d[i] = s[i];
        }
    } else {
        // dest overlaps the end of src: copy from the end.
        size_t i = n;

        while (i > 0U) {
            i--;
            d[i] = s[i];
        }
    }
    return dest;
}
