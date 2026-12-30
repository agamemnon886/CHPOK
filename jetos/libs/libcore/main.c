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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: discarded
 * results are cast to void; the partition entry point is
 * pok_partition_start (no reserved name).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the declaration of main() is moved
 * to libpok/include/init_arinc.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The file is moved from libpok/core/ to libpok/libcore/.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: pok_partition_start() first sets
 * the errno of every process to 0 (__errno_init()).
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: pok_partition_start() sets up the
 * allocator of malloc() (__malloc_init()) once the heap starts; heap_limit,
 * the start of the arena of malloc(), is defined here.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: pok_partition_start() records the
 * start of the partition for clock() (__libc_time_init()).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: the start of the libraries is
 * moved to init.c (jet_libs_init()). This is the entry of an ARINC 653
 * partition only.
 */

/**
 * @file
 * The start of an ARINC 653 partition: its entry, which calls main().
 */

#include <init_arinc.h>
#include <core/partition.h>

/**
 * @funcname pok_partition_start
 *
 * @description
 * The entry of the main process of an ARINC 653 partition: prepares the
 * libraries, then runs main(). (That of a POSIX partition is
 * @p{__libc_posix_start()} of libc.)
 *
 * @return 0.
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
 * 1. Call @p jet_libs_init().
 * 2. Call @p main().
 * 3. Return @p{(0)}.
 *
 * @calls
 * - jet_libs_init()
 * - main()
 */
int32_t pok_partition_start (void)
{
   jet_libs_init();

   (void) main(); /* main loop from user */
   return (0);
}
