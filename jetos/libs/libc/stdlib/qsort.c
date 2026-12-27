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
 * qsort() and qsort_r() of libc: the sort of an array, with a
 * heap sort.
 */

/**
 * @file
 * qsort() and qsort_r() of libc.
 */

#include <stdlib.h>
#include <stdbool.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard qsort() and
 * qsort_r() take the array as a pointer to void; the elements are accessed
 * through pointers to unsigned char.
 *
 * MISRA C:2025 Rule 21.9 deviation (this file): this is the qsort() of libc,
 * which the standard requires it to define.
 */

/**
 * @funcname compare
 *
 * @description
 * Compares two elements with the comparison function of qsort() or of
 * qsort_r(), whichever is given.
 *
 * @params
 * @table
 * @row{a, const void *, [in] The first element.}
 * @row{b, const void *, [in] The second element.}
 * @row{compar, int (*)(const void *x\, const void *y), [in] The comparison
 *   function of qsort(), or NULL.}
 * @row{compar_r, int (*)(const void *x\, const void *y\, void *z), [in] The
 *   comparison function of qsort_r(), or NULL.}
 * @row{arg, void *, [in] The third argument of compar_r().}
 * @endtable
 *
 * @return The result of the comparison function: less than 0, 0 or more than 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QSORT_COMPARE_01}: If @p compar_r is not @p NULL,
 *   @p compare() shall return the result of @p compar_r() for @p a, @p b and
 *   @p arg.
 *   @traced_from{SRQ_LIBC_STDLIB_014, SRQ_LIBC_STDLIB_015}
 *   @traces_to{LLRQ_LIBC_QSORT_COMPARE_01}
 * - @hlrid{HLRQ_LIBC_QSORT_COMPARE_02}: If @p compar_r is @p NULL, @p compare()
 *   shall return the result of @p compar() for @p a and @p b.
 *   @traced_from{SRQ_LIBC_STDLIB_014, SRQ_LIBC_STDLIB_015}
 *   @traces_to{LLRQ_LIBC_QSORT_COMPARE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QSORT_COMPARE_01}: If @p compar_r is not @p NULL,
 *   @p compare() shall call @p compar_r() once with @p a, @p b and @p arg, and
 *   return its result.
 *   @traced_from{HLRQ_LIBC_QSORT_COMPARE_01}
 * - @llrid{LLRQ_LIBC_QSORT_COMPARE_02}: If @p compar_r is @p NULL, @p compare()
 *   shall call @p compar() once with @p a and @p b, and return its result.
 *   @traced_from{HLRQ_LIBC_QSORT_COMPARE_02}
 *
 * @design
 * 1. If @p compar_r is not @p NULL: @llrref{LLRQ_LIBC_QSORT_COMPARE_01}
 *    1. Call the function @p compar_r with the arguments @p a, @p b and @p arg,
 *       and store the result in @p result.
 * 2. Otherwise: @llrref{LLRQ_LIBC_QSORT_COMPARE_02}
 *    1. Call the function @p compar with the arguments @p a and @p b, and store
 *       the result in @p result.
 * 3. Return @p result. @llrref{LLRQ_LIBC_QSORT_COMPARE_01},
 *    @llrref{LLRQ_LIBC_QSORT_COMPARE_02}
 *
 * @calls
 * - `compar_r()` (indirect)
 * - `compar()` (indirect)
 */
static int compare(const void *a, const void *b,
                   int (*compar)(const void *x, const void *y),
                   int (*compar_r)(const void *x, const void *y, void *z),
                   void *arg)
{
    int result;

    if (compar_r != NULL) {
        result = compar_r(a, b, arg);
    } else {
        result = compar(a, b);
    }
    return result;
}

/**
 * @funcname swap_bytes
 *
 * @description
 * Exchanges two elements of an array, byte by byte.
 *
 * @params
 * @table
 * @row{a, unsigned char *, [in,out] The first element.}
 * @row{b, unsigned char *, [in,out] The second element.}
 * @row{width, size_t, [in] The size of an element in bytes.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The offset of the byte}
 * @row{byte, unsigned char, The byte of the first element}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QSORT_SWAP_BYTES_01}: @p swap_bytes() shall exchange the
 *   @p width bytes at @p a with the @p width bytes at @p b.
 *   @traced_from{SRQ_LIBC_STDLIB_014, SRQ_LIBC_STDLIB_015}
 *   @traces_to{LLRQ_LIBC_QSORT_SWAP_BYTES_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QSORT_SWAP_BYTES_01}: @p swap_bytes() shall exchange each
 *   of the first @p width bytes at @p a with the byte at the same offset at
 *   @p b.
 *   @traced_from{HLRQ_LIBC_QSORT_SWAP_BYTES_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p width, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_LIBC_QSORT_SWAP_BYTES_01}
 *    1. Set @p byte to @p{a[i]}.
 *    2. Set @p{a[i]} to @p{b[i]}.
 *    3. Set @p{b[i]} to @p byte.
 *
 * @calls
 * None.
 */
static void swap_bytes(unsigned char *a, unsigned char *b, size_t width)
{
    size_t i;
    unsigned char byte;

    for (i = 0U; i < width; i++) {
        byte = a[i];
        a[i] = b[i];
        b[i] = byte;
    }
}

/**
 * @funcname sift_down
 *
 * @description
 * Moves an element of an array down the binary heap that the first count
 * elements form, element i having the children 2i + 1 and 2i + 2: while a child
 * is greater than the element, the element is exchanged with its greater child.
 * If the subtrees of the children of root are heaps (each element greater than
 * or equal to its children), the subtree of root then is one.
 *
 * @params
 * @table
 * @row{array, unsigned char *, [in,out] The array.}
 * @row{root, size_t, [in] The index of the element to move down.}
 * @row{count, size_t, [in] The number of elements of the heap.}
 * @row{width, size_t, [in] The size of an element in bytes.}
 * @row{compar, int (*)(const void *x\, const void *y), [in] The comparison
 *   function of qsort(), or NULL.}
 * @row{compar_r, int (*)(const void *x\, const void *y\, void *z), [in] The
 *   comparison function of qsort_r(), or NULL.}
 * @row{arg, void *, [in] The third argument of compar_r().}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{parent, size_t, The index of the element moved down}
 * @row{child, size_t, The index of its greater child}
 * @row{done, bool, Whether the element has reached its place}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QSORT_SIFT_DOWN_01}: @p sift_down() shall move the element
 *   at the index @p root of the first @p count elements of @p width bytes at
 *   @p array down their binary heap, exchanging it with its greater child while
 *   that child is greater than it in the order of @p compare(), so that the
 *   subtree of @p root is a heap if the subtrees of its children were.
 *   @traced_from{SRQ_LIBC_STDLIB_014, SRQ_LIBC_STDLIB_015}
 *   @traces_to{LLRQ_LIBC_QSORT_SIFT_DOWN_01, LLRQ_LIBC_QSORT_SIFT_DOWN_02,
 *     LLRQ_LIBC_QSORT_SIFT_DOWN_03, LLRQ_LIBC_QSORT_SIFT_DOWN_04,
 *     LLRQ_LIBC_QSORT_SIFT_DOWN_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QSORT_SIFT_DOWN_01}: @p sift_down() shall repeat the
 *   following steps, from the element at @p root, until it stops: take the
 *   child at the index 2 times the element's plus 1.
 *   @traced_from{HLRQ_LIBC_QSORT_SIFT_DOWN_01}
 * - @llrid{LLRQ_LIBC_QSORT_SIFT_DOWN_02}: If the index of the child is greater
 *   than or equal to @p count, @p sift_down() shall stop.
 *   @traced_from{HLRQ_LIBC_QSORT_SIFT_DOWN_01}
 * - @llrid{LLRQ_LIBC_QSORT_SIFT_DOWN_03}: If the index of the next child is
 *   less than @p count and @p compare() returns less than 0 for the child and
 *   the next child, @p sift_down() shall take the next child instead.
 *   @traced_from{HLRQ_LIBC_QSORT_SIFT_DOWN_01}
 * - @llrid{LLRQ_LIBC_QSORT_SIFT_DOWN_04}: If @p compare() returns less than 0
 *   for the element and the child taken, @p sift_down() shall call
 *   @p swap_bytes() once with the two and @p width, and go on from the child.
 *   @traced_from{HLRQ_LIBC_QSORT_SIFT_DOWN_01}
 * - @llrid{LLRQ_LIBC_QSORT_SIFT_DOWN_05}: If @p compare() returns 0 or more for
 *   the element and the child taken, @p sift_down() shall stop.
 *   @traced_from{HLRQ_LIBC_QSORT_SIFT_DOWN_01}
 *
 * @design
 * 1. Set @p parent to @p root. @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_01}
 * 2. Set @p done to @p false. @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_01}
 * 3. While @p done is @p false: @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_01}
 *    1. Set @p child to @p{(2U * parent) + 1U}.
 *    2. If @p child is greater than or equal to @p count:
 *       @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_02}
 *       1. Set @p done to @p true.
 *    3. Otherwise: @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_03},
 *       @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_04},
 *       @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_05}
 *       1. If @p{child + 1U} is less than @p count:
 *          @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_03}
 *          1. If the result of @p compare() with the arguments
 *             @p{&array[child * width]}, @p{&array[(child + 1U) * width]},
 *             @p compar, @p compar_r and @p arg is less than @p 0:
 *             1. Increment @p child.
 *       2. If the result of @p compare() with the arguments
 *          @p{&array[parent * width]}, @p{&array[child * width]}, @p compar,
 *          @p compar_r and @p arg is less than @p 0:
 *          @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_04}
 *          1. Call @p swap_bytes() with the arguments
 *             @p{&array[parent * width]}, @p{&array[child * width]} and
 *             @p width.
 *          2. Set @p parent to @p child.
 *       3. Otherwise: @llrref{LLRQ_LIBC_QSORT_SIFT_DOWN_05}
 *          1. Set @p done to @p true.
 *
 * @calls
 * - compare()
 * - swap_bytes()
 */
static void sift_down(unsigned char *array, size_t root, size_t count,
                      size_t width,
                      int (*compar)(const void *x, const void *y),
                      int (*compar_r)(const void *x, const void *y, void *z),
                      void *arg)
{
    size_t parent = root;
    size_t child;
    bool done = false;

    while (!done) {
        child = (2U * parent) + 1U;
        if (child >= count) {
            done = true;
        } else {
            if ((child + 1U) < count) {
                if (compare(&array[child * width],
                            &array[(child + 1U) * width],
                            compar, compar_r, arg) < 0) {
                    child++;
                }
            }
            if (compare(&array[parent * width], &array[child * width],
                        compar, compar_r, arg) < 0) {
                swap_bytes(&array[parent * width], &array[child * width],
                           width);
                parent = child;
            } else {
                done = true;
            }
        }
    }
}

/**
 * @funcname sort
 *
 * @description
 * Sorts an array into ascending order with a heap sort, which takes a time
 * bounded by nel log nel calls of the comparison and needs no memory and no
 * recursion: the array is made a heap, then its greatest element is moved to
 * the end, one at a time.
 *
 * @params
 * @table
 * @row{array, unsigned char *, [in,out] The array.}
 * @row{nel, size_t, [in] The number of elements.}
 * @row{width, size_t, [in] The size of an element in bytes.}
 * @row{compar, int (*)(const void *x\, const void *y), [in] The comparison
 *   function of qsort(), or NULL.}
 * @row{compar_r, int (*)(const void *x\, const void *y\, void *z), [in] The
 *   comparison function of qsort_r(), or NULL.}
 * @row{arg, void *, [in] The third argument of compar_r().}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{start, size_t, The index of the next element made a heap}
 * @row{end, size_t, The number of elements still in the heap}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QSORT_SORT_01}: @p sort() shall sort the @p nel elements
 *   of @p width bytes at @p array into the ascending order of @p compare(),
 *   calling it only with elements of the array, and not at all if @p nel is 0
 *   or 1.
 *   @traced_from{SRQ_LIBC_STDLIB_014, SRQ_LIBC_STDLIB_015}
 *   @traces_to{LLRQ_LIBC_QSORT_SORT_01, LLRQ_LIBC_QSORT_SORT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QSORT_SORT_01}: @p sort() shall call @p sift_down() once
 *   for each index from @p{nel / 2 - 1} down to 0, with that index as the root
 *   and @p nel as the count.
 *   @traced_from{HLRQ_LIBC_QSORT_SORT_01}
 * - @llrid{LLRQ_LIBC_QSORT_SORT_02}: @p sort() shall then, for each index
 *   @p end from @p{nel - 1} down to 1, call @p swap_bytes() once with the first
 *   element, the element at @p end and @p width, then @p sift_down() once with
 *   the root 0 and @p end as the count.
 *   @traced_from{HLRQ_LIBC_QSORT_SORT_01}
 *
 * @design
 * 1. Set @p start to @p{nel / 2U}. @llrref{LLRQ_LIBC_QSORT_SORT_01}
 * 2. Set @p end to @p nel. @llrref{LLRQ_LIBC_QSORT_SORT_02}
 * 3. While @p start is greater than @p{0U}: @llrref{LLRQ_LIBC_QSORT_SORT_01}
 *    1. Decrement @p start.
 *    2. Call @p sift_down() with the arguments @p array, @p start, @p nel,
 *       @p width, @p compar, @p compar_r and @p arg.
 * 4. While @p end is greater than @p{1U}: @llrref{LLRQ_LIBC_QSORT_SORT_02}
 *    1. Decrement @p end.
 *    2. Call @p swap_bytes() with the arguments @p array,
 *       @p{&array[end * width]} and @p width.
 *    3. Call @p sift_down() with the arguments @p array, @p{0U}, @p end,
 *       @p width, @p compar, @p compar_r and @p arg.
 *
 * @calls
 * - sift_down()
 * - swap_bytes()
 */
static void sort(unsigned char *array, size_t nel, size_t width,
                 int (*compar)(const void *x, const void *y),
                 int (*compar_r)(const void *x, const void *y, void *z),
                 void *arg)
{
    size_t start = nel / 2U;
    size_t end = nel;

    /* Make the array a heap, from the last parent to the first. */
    while (start > 0U) {
        start--;
        sift_down(array, start, nel, width, compar, compar_r, arg);
    }
    /* Move the greatest element to the end, one at a time. */
    while (end > 1U) {
        end--;
        swap_bytes(array, &array[end * width], width);
        sift_down(array, 0U, end, width, compar, compar_r, arg);
    }
}

/**
 * @funcname qsort
 *
 * @description
 * Sorts an array into the ascending order of a comparison function (C
 * standard). compar() is called with two elements and returns less than 0, 0 or
 * more than 0 if the first is less than, equal to or greater than the second;
 * the order of equal elements is not kept.
 *
 * @params
 * @table
 * @row{base, void *, [in,out] The array.}
 * @row{nel, size_t, [in] The number of elements.}
 * @row{width, size_t, [in] The size of an element in bytes.}
 * @row{compar, int (*)(const void *x\, const void *y), [in] The comparison
 *   function.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QSORT_QSORT_01}: @p qsort() shall sort the @p nel elements
 *   of @p width bytes at @p base into the ascending order of @p compar(),
 *   calling @p compar() only with pointers to two elements of the array.
 *   @traced_from{SRQ_LIBC_STDLIB_014}
 *   @traces_to{LLRQ_LIBC_QSORT_QSORT_01}
 * - @hlrid{HLRQ_LIBC_QSORT_QSORT_02}: If @p nel is 0 or 1, @p qsort() shall
 *   leave the array as it is and not call @p compar().
 *   @traced_from{SRQ_LIBC_STDLIB_014}
 *   @traces_to{LLRQ_LIBC_QSORT_QSORT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QSORT_QSORT_01}: @p qsort() shall call @p sort() once with
 *   @p base, @p nel, @p width, @p compar, @p NULL and @p NULL.
 *   @traced_from{HLRQ_LIBC_QSORT_QSORT_01, HLRQ_LIBC_QSORT_QSORT_02}
 *
 * @design
 * 1. Call @p sort() with the arguments @p{(unsigned char *)base}, @p nel,
 *    @p width, @p compar, @p NULL and @p NULL.
 *    @llrref{LLRQ_LIBC_QSORT_QSORT_01}
 *
 * @calls
 * - sort()
 */
void qsort(void *base, size_t nel, size_t width,
           int (*compar)(const void *x, const void *y))
{
    sort((unsigned char *) base, nel, width, compar, NULL, NULL);
}

/**
 * @funcname qsort_r
 *
 * @description
 * Sorts an array as qsort() does, passing a pointer of the caller to each call
 * of the comparison function as its third argument (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{base, void *, [in,out] The array.}
 * @row{nel, size_t, [in] The number of elements.}
 * @row{width, size_t, [in] The size of an element in bytes.}
 * @row{compar, int (*)(const void *x\, const void *y\, void *z), [in] The
 *   comparison function.}
 * @row{arg, void *, [in] The third argument of compar().}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QSORT_QSORT_R_01}: @p qsort_r() shall sort the @p nel
 *   elements of @p width bytes at @p base into the ascending order of
 *   @p compar(), calling @p compar() only with pointers to two elements of the
 *   array and @p arg.
 *   @traced_from{SRQ_LIBC_STDLIB_015}
 *   @traces_to{LLRQ_LIBC_QSORT_QSORT_R_01}
 * - @hlrid{HLRQ_LIBC_QSORT_QSORT_R_02}: If @p nel is 0 or 1, @p qsort_r() shall
 *   leave the array as it is and not call @p compar().
 *   @traced_from{SRQ_LIBC_STDLIB_015}
 *   @traces_to{LLRQ_LIBC_QSORT_QSORT_R_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QSORT_QSORT_R_01}: @p qsort_r() shall call @p sort() once
 *   with @p base, @p nel, @p width, @p NULL, @p compar and @p arg.
 *   @traced_from{HLRQ_LIBC_QSORT_QSORT_R_01, HLRQ_LIBC_QSORT_QSORT_R_02}
 *
 * @design
 * 1. Call @p sort() with the arguments @p{(unsigned char *)base}, @p nel,
 *    @p width, @p NULL, @p compar and @p arg.
 *    @llrref{LLRQ_LIBC_QSORT_QSORT_R_01}
 *
 * @calls
 * - sort()
 */
void qsort_r(void *base, size_t nel, size_t width,
             int (*compar)(const void *x, const void *y, void *z),
             void *arg)
{
    sort((unsigned char *) base, nel, width, NULL, compar, arg);
}
