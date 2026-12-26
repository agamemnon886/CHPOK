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
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: braces around
 * all if/else/loop bodies; operands of mixed precedence are
 * parenthesized; deviations are documented where a guideline can't be
 * followed; the element count and the free index are int32_t, like the -1
 * that marks an empty pool.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the struct types are used by their
 * typedef names.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * Pools of elements of a fixed size, allocated at initialization, with a
 * free list.
 */

#include <mem.h>
#include <smalloc.h>
#include <pool.h>


/**
 * @funcname get_pool_elem
 *
 * @description
 * Returns the element of a pool at an index (elements are stride bytes apart in
 * the pool's byte array).
 *
 * @params
 * @table
 * @row{pool, pool_t *, [in] The pool.}
 * @row{idx, int32_t, [in] The index.}
 * @endtable
 *
 * @return The element.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Return @p{(pool_elem_t *) (&pool->data[(size_t) idx * pool->stride])}.
 *
 * @calls
 * None.
 */
static pool_elem_t *get_pool_elem(pool_t *pool, int32_t idx)
{
    /* MISRA C:2025 Rule 11.3 deviation: the elements are laid out in a
     * byte array, stride bytes apart (aligned to uintptr_t). */
    return (pool_elem_t *) (&pool->data[(size_t) idx * pool->stride]);
}

/**
 * @funcname jet_pool_create
 *
 * @description
 * Creates a pool of elements of a size, all free.
 *
 * @params
 * @table
 * @row{elem_size, size_t, [in] The size of an element.}
 * @row{num, int32_t, [in] The number of elements.}
 * @endtable
 *
 * @return The pool.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{elem, pool_elem_t *, An element}
 * @row{i, int32_t, The index of an element}
 * @row{pool, pool_t *, The pool}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p smalloc() with the argument @p{sizeof(*pool)}, and store the
 *    result in @p pool.
 * 2. Set @p{pool->elem_size} to @p elem_size.
 * 3. Set @p{pool->num} to @p num.
 * 4. Set @p{pool->stride} to
 *    @p{ALIGN_UP(pool->elem_size + sizeof(pool_elem_t), sizeof(uintptr_t))}.
 * 5. Call @p smalloc() with the argument @p{pool->stride * (size_t) num}, and
 *    store the result in @p{pool->data}.
 * 6. Set @p{pool->free_elem_idx} to @p 0.
 * 7. Set @p i to @p 0; then while @p i is less than @p{(num - 1)}, repeat
 *    (after each pass: increment @p i):
 *    1. Call @p get_pool_elem() with the arguments @p pool and @p i, and store
 *       the result in @p elem.
 *    2. Set @p{elem->next_free_idx} to @p{i + 1}.
 *    3. Set @p{elem->idx} to @p i.
 * 8. Call @p get_pool_elem() with the arguments @p pool and @p{num - 1}, and
 *    store the result in @p elem.
 * 9. Set @p{elem->next_free_idx} to @p -1.
 * 10. Return @p pool.
 *
 * @calls
 * - smalloc()
 * - get_pool_elem()
 */
pool_t *jet_pool_create(size_t elem_size, int32_t num)
{
    pool_t *pool;
    pool_elem_t *elem;

    pool = smalloc(sizeof(*pool));

    pool->elem_size = elem_size;
    pool->num = num;
    pool->stride = ALIGN_UP(pool->elem_size + sizeof(pool_elem_t),
                            sizeof(uintptr_t));
    pool->data = smalloc(pool->stride * (size_t) num);
    pool->free_elem_idx = 0;

    for (int32_t i = 0; i < (num - 1); i++) {
       elem = get_pool_elem(pool, i);
       elem->next_free_idx = i + 1;
       elem->idx = i;
    }
    elem = get_pool_elem(pool, num - 1);
    elem->next_free_idx = -1;

    return pool;
}

/**
 * @funcname jet_pool_get_free_elem
 *
 * @description
 * Takes a free element of a pool.
 *
 * @params
 * @table
 * @row{pool, pool_t *, [in,out] The pool.}
 * @endtable
 *
 * @return The element, or NULL if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{elem, pool_elem_t *, The element}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{pool->free_elem_idx} is equal to @p -1:
 *    1. Return @p NULL.
 * 2. Call @p get_pool_elem() with the arguments @p pool and
 *    @p{pool->free_elem_idx}, and store the result in @p elem.
 * 3. Set @p{elem->is_free} to @p 0.
 * 4. Set @p{pool->free_elem_idx} to @p{elem->next_free_idx}.
 * 5. Return @p elem.
 *
 * @calls
 * - get_pool_elem()
 */
pool_elem_t * jet_pool_get_free_elem(pool_t *pool)
{
    if (pool->free_elem_idx == -1) {
        return NULL;
    }

    pool_elem_t *elem = get_pool_elem(pool, pool->free_elem_idx);
    elem->is_free = 0;
    pool->free_elem_idx = elem->next_free_idx;
    return elem;
}

/**
 * @funcname jet_pool_free_elem
 *
 * @description
 * Returns an element to its pool.
 *
 * @params
 * @table
 * @row{pool, pool_t *, [in,out] The pool.}
 * @row{elem, pool_elem_t *, [in,out] The element.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p{elem->is_free} to @p 1.
 * 2. Set @p{elem->next_free_idx} to @p{pool->free_elem_idx}.
 * 3. Set @p{pool->free_elem_idx} to @p{elem->idx}.
 *
 * @calls
 * None.
 */
void jet_pool_free_elem(pool_t *pool, pool_elem_t *elem)
{
    elem->is_free = 1;
    elem->next_free_idx = pool->free_elem_idx;
    pool->free_elem_idx = elem->idx;
}

