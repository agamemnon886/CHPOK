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
 */

/**
 * @file
 * The start of a partition: its entry, which calls main().
 */

#include <errno.h>
#include <kernel_shared_data.h>
#include <init_arinc.h>
#include <smalloc.h>
#include <core/time.h>

char* heap_current = NULL;

/* The start of the arena of malloc(): smalloc() allocates below it. */
char* heap_limit = NULL;

/**
 * @funcname pok_partition_start
 *
 * @description
 * The entry of the partition's main thread: sets the errno of every process
 * to 0, records the start of the partition for clock(), sets up the
 * user-only fields of the data shared with the kernel, the heap and the
 * allocator of malloc(), initializes the ARINC 653 objects, then runs main().
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{heap_current, char *, The end of the partition's heap used so far}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p{__errno_init()}.
 * 2. Call @p{__libc_time_init()}.
 * 3. Set @p kshd.main_thread_id to @p kshd.current_thread_id.
 * 4. Set @p kshd.error_thread_id to @p{JET_THREAD_ID_NONE}.
 * 5. Set @p heap_current to @p kshd.heap_start.
 * 6. Call @p{__malloc_init()}.
 * 7. Call @p libjet_arinc_init().
 * 8. Call @p main().
 * 9. Return @p{(0)}.
 *
 * @calls
 * - `__errno_init()`
 * - `__libc_time_init()`
 * - `__malloc_init()`
 * - libjet_arinc_init()
 * - main()
 */
int32_t pok_partition_start (void)
{
   __errno_init();
   __libc_time_init();

   // Setup user-only fields of kernel shared data.
   kshd.main_thread_id = kshd.current_thread_id;
   kshd.error_thread_id = JET_THREAD_ID_NONE;

   heap_current = kshd.heap_start;
   __malloc_init();

   libjet_arinc_init();

   (void) main(); /* main loop from user */
   return (0);
}
