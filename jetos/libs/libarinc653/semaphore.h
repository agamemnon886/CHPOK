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
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: msection_t, msection_wq_t.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: moved from libpok/arinc653/ to
 * libpok/libarinc653/.
 */

#ifndef LIBJET_ARINC_SEMAPHORE_H
#define LIBJET_ARINC_SEMAPHORE_H

#include <config.h>

#ifdef POK_NEEDS_ARINC653_SEMAPHORE
#include <arinc653/types.h>
#include <arinc653/semaphore.h>
#include <msection.h>
#include <types.h>

/**
 * @typename arinc_semaphore_t
 *
 * @description
 * A semaphore of the partition (CREATE_SEMAPHORE()), in the preallocated array
 * arinc_semaphores.
 */
typedef struct {
    SEMAPHORE_NAME_TYPE semaphore_name; /**< The name of the semaphore. */
    
    /**
     * The current value of the semaphore.
     */
    SEMAPHORE_VALUE_TYPE current_value;
    /**
     * The maximum value of the semaphore.
     */
    SEMAPHORE_VALUE_TYPE maximum_value;

    /**
     * The order of the waiting processes (FIFO or PRIORITY).
     */
    QUEUING_DISCIPLINE_TYPE discipline;
    
    /**
     * Protects the semaphore (a critical section of the partition's processes).
     */
    msection_t section;
    /**
     * The processes waiting for the semaphore.
     */
    msection_wq_t process_queue;
} arinc_semaphore_t;

/* Preallocated array of semaphores. */
extern arinc_semaphore_t* arinc_semaphores;

#endif /* POK_NEEDS_ARINC653_SEMAPHORE */

#endif /* LIBJET_ARINC_SEMAPHORE_H */
