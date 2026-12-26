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
 * Modified by Kirill Brazhnikov, 2026-12-07: the tables are const and have
 * names reserved for the implementation (__libc_ctype_*); the classes are
 * uint8_t (were unsigned char).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: this file is a source now. It was
 * generated from ctype_c.yaml and templates/ctype_tables_h.tpl, which are
 * removed. It has an include guard.
 */

#ifndef LIBJET_CTYPE_TABLES_C_H
#define LIBJET_CTYPE_TABLES_C_H

#include <stdint.h>
#include "ctype_internal.h"

/*
 * MISRA C:2025 Rule 5.10 deviation (this header): the tables of the C
 * library have names reserved for the implementation (__libc_).
 */

extern const uint8_t __libc_ctype_class_C[CTYPE_TABLE_SIZE];

extern const int __libc_ctype_lower_C[CTYPE_TABLE_SIZE];

extern const int __libc_ctype_upper_C[CTYPE_TABLE_SIZE];

#endif /* LIBJET_CTYPE_TABLES_C_H */
