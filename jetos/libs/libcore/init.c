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
 * Modified by Kirill Brazhnikov, 2026-12-30: jet_libs_init() and the bounds of
 * the heap are moved from main.c, where they were a part of
 * pok_partition_start(): a POSIX partition starts in another way, but its
 * libraries need the same.
 */

/**
 * @file
 * The start of the libraries of a partition, before its own code runs.
 */

#include <errno.h>
#include <kernel_shared_data.h>
#include <init_arinc.h>
#include <smalloc.h>
#include <core/partition.h>
#include <core/time.h>

char* heap_current = NULL;

/* The start of the arena of malloc(): smalloc() allocates below it. */
char* heap_limit = NULL;

/**
 * @funcname jet_libs_init
 *
 * @description
 * Prepares the libraries for the code of the partition, once at its start, in
 * its main process: sets the errno of every process to 0, records the start of
 * the partition for clock(), sets up the user-only fields of the data shared
 * with the kernel, the heap and the allocator of malloc(), and initializes the
 * ARINC 653 objects.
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
 *
 * @calls
 * - `__errno_init()`
 * - `__libc_time_init()`
 * - `__malloc_init()`
 * - libjet_arinc_init()
 */
void jet_libs_init(void)
{
   __errno_init();
   __libc_time_init();

   // Setup user-only fields of kernel shared data.
   kshd.main_thread_id = kshd.current_thread_id;
   kshd.error_thread_id = JET_THREAD_ID_NONE;

   heap_current = kshd.heap_start;
   __malloc_init();

   libjet_arinc_init();
}
