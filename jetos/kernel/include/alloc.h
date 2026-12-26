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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 */

#ifndef JET_ALLOC_H
#define JET_ALLOC_H

#include <asp/alloc.h>

/* 
 * Allocate memory chunk of given size.
 * 
 * Returned address should be suitably alignment for any type which fit
 * into the requested size.
 * 
 * May be called only during OS initialization.
 *
 * Note: Failure to allocate memory is treated as error
 * (that is function never returns NULL).
 */
/** @prototypes */
void* jet_mem_alloc (size_t size);
/** @endprototypes */


#endif /* JET_ALLOC_H */
