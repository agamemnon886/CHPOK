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

#ifndef LIBJET_ASP_ALIGNMENT_H
#define LIBJET_ASP_ALIGNMENT_H

#include <types.h>

/* 
 * Return maximum alignment for object with given-or-less size.
 */
/** @prototypes */
size_t libja_mem_get_alignment(size_t obj_size);
/** @endprototypes */

#endif /* LIBJET_ASP_ALIGNMENT_H */
