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
 * guard isn't a reserved identifier; declares pok_partition_start().
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the declaration of main() of
 * libpok/core/main.c is moved here.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: pok_partition_start() is the entry
 * of an ARINC 653 partition only.
 */

#ifndef LIBJET_ARINC_INIT_H
#define LIBJET_ARINC_INIT_H

#include <stdint.h>

/* 
 * Initialization function for ARINC.
 * 
 * Called by libjet when it is initialized.
 */
/** @prototypes */
void libjet_arinc_init(void);

/*
 * Entry point of an ARINC 653 partition (the file entry in its directory of the
 * build names it to the linker): prepares the libraries and calls main().
 */
int32_t pok_partition_start(void);
/** @endprototypes */

/*
 * The main() of an ARINC 653 partition.
 *
 * MISRA C:2025 Rule 8.3 and Rule 8.5 deviation: that of a POSIX partition has
 * the other form that C knows, with arguments
 * (jetos/libs/libc/pthread/pthread_internal.h).
 */
/** @prototypes */
int main(void);
/** @endprototypes */

#endif /* LIBJET_ARINC_INIT_H */
