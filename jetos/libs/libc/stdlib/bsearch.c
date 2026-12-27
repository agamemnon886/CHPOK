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
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * bsearch() of libc: the binary search of a sorted array.
 */

/**
 * @file
 * bsearch() of libc.
 */

#include <stdlib.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard bsearch() takes
 * and returns pointers to void; the elements are accessed through pointers to
 * unsigned char.
 *
 * MISRA C:2025 Rule 21.9 deviation (this file): this is the bsearch() of libc,
 * which the standard requires it to define.
 */

/**
 * @funcname bsearch
 *
 * @description
 * Searches a sorted array for an element that matches a key, with a binary
 * search (C standard). compar() is called with the key as its first argument
 * and an element as its second, and returns less than 0, 0 or more than 0 if
 * the key is less than, matches or is greater than the element; the array must
 * be sorted in that order.
 *
 * @params
 * @table
 * @row{key, const void *, [in] The key, given to compar() as is.}
 * @row{base, const void *, [in] The array, given to compar() element by
 *   element.}
 * @row{nel, size_t, [in] The number of elements.}
 * @row{width, size_t, [in] The size of an element in bytes.}
 * @row{compar, int (*)(const void *x\, const void *y), [in] The comparison
 *   function.}
 * @endtable
 *
 * @return A pointer to an element that matches the key, or NULL if there is
 * none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{array, const unsigned char *, The array, as bytes}
 * @row{found, const unsigned char *, The element found}
 * @row{low, size_t, The index of the first element of the range searched}
 * @row{high, size_t, The index after its last element}
 * @row{mid, size_t, The index of its middle element}
 * @row{order, int, The result of compar()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_BSEARCH_BSEARCH_01}: If an element of the array at
 *   @p base, of @p nel elements of @p width bytes sorted in the order of
 *   @p compar(), matches @p key, that is @p compar() returns 0 for @p key and
 *   it, @p bsearch() shall return a pointer to such an element.
 *   @traced_from{SRQ_LIBC_STDLIB_013}
 *   @traces_to{LLRQ_LIBC_BSEARCH_BSEARCH_01, LLRQ_LIBC_BSEARCH_BSEARCH_04}
 * - @hlrid{HLRQ_LIBC_BSEARCH_BSEARCH_02}: If no element of the array at @p base
 *   matches @p key, @p nel being 0 included, @p bsearch() shall return @p NULL.
 *   @traced_from{SRQ_LIBC_STDLIB_013}
 *   @traces_to{LLRQ_LIBC_BSEARCH_BSEARCH_01, LLRQ_LIBC_BSEARCH_BSEARCH_02,
 *     LLRQ_LIBC_BSEARCH_BSEARCH_03, LLRQ_LIBC_BSEARCH_BSEARCH_05}
 * - @hlrid{HLRQ_LIBC_BSEARCH_BSEARCH_03}: @p bsearch() shall call @p compar()
 *   only with @p key as its first argument and an element of the array as its
 *   second, and not at all if @p nel is 0.
 *   @traced_from{SRQ_LIBC_STDLIB_013}
 *   @traces_to{LLRQ_LIBC_BSEARCH_BSEARCH_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_BSEARCH_BSEARCH_01}: @p bsearch() shall call @p compar()
 *   once with @p key and the middle element of the range of elements that it
 *   searches, from all @p nel elements at first, the middle element being at
 *   the index of the first plus half the number of elements, rounded down,
 *   until the range is empty or @p compar() returns 0.
 *   @traced_from{HLRQ_LIBC_BSEARCH_BSEARCH_01, HLRQ_LIBC_BSEARCH_BSEARCH_02,
 *     HLRQ_LIBC_BSEARCH_BSEARCH_03}
 * - @llrid{LLRQ_LIBC_BSEARCH_BSEARCH_02}: If @p compar() returns less than 0,
 *   @p bsearch() shall go on with the elements of the range before the middle
 *   one.
 *   @traced_from{HLRQ_LIBC_BSEARCH_BSEARCH_02}
 * - @llrid{LLRQ_LIBC_BSEARCH_BSEARCH_03}: If @p compar() returns more than 0,
 *   @p bsearch() shall go on with the elements of the range after the middle
 *   one.
 *   @traced_from{HLRQ_LIBC_BSEARCH_BSEARCH_02}
 * - @llrid{LLRQ_LIBC_BSEARCH_BSEARCH_04}: If @p compar() returns 0,
 *   @p bsearch() shall return the address of the middle element.
 *   @traced_from{HLRQ_LIBC_BSEARCH_BSEARCH_01}
 * - @llrid{LLRQ_LIBC_BSEARCH_BSEARCH_05}: If the range is empty, @p bsearch()
 *   shall return @p NULL.
 *   @traced_from{HLRQ_LIBC_BSEARCH_BSEARCH_02}
 *
 * @design
 * 1. Set @p array to @p{(const unsigned char *)base}.
 *    @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_01}
 * 2. Set @p found to @p NULL. @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_05}
 * 3. Set @p low to @p{0U}. @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_01}
 * 4. Set @p high to @p nel. @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_01}
 * 5. While @p found is @p NULL and @p low is less than @p high:
 *    @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_01}
 *    1. Set @p mid to @p{low + ((high - low) / 2U)}.
 *    2. Call the function @p compar with the arguments @p key and
 *       @p{&array[mid * width]}, and store the result in @p order.
 *    3. If @p order is less than @p 0: @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_02}
 *       1. Set @p high to @p mid.
 *    4. Otherwise, if @p order is greater than @p 0:
 *       @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_03}
 *       1. Set @p low to @p{mid + 1U}.
 *    5. Otherwise: @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_04}
 *       1. Set @p found to @p{&array[mid * width]}.
 * 6. Return @p found, as @p{void *}. @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_04},
 *    @llrref{LLRQ_LIBC_BSEARCH_BSEARCH_05}
 *
 * @calls
 * - `compar()` (indirect)
 */
void *bsearch(const void *key, const void *base, size_t nel,
              size_t width, int (*compar)(const void *x, const void *y))
{
    const unsigned char *array = (const unsigned char *) base;
    const unsigned char *found = NULL;
    size_t low = 0U;
    size_t high = nel;
    size_t mid;
    int order;

    while ((found == NULL) && (low < high)) {
        mid = low + ((high - low) / 2U);
        order = compar(key, &array[mid * width]);
        if (order < 0) {
            high = mid;
        } else if (order > 0) {
            low = mid + 1U;
        } else {
            found = &array[mid * width];
        }
    }
    /*
     * MISRA C:2025 Rule 11.8 deviation: the standard bsearch() returns a
     * pointer to void into the array it gets as a pointer to const.
     */
    return (void *) found;
}
