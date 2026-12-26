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
 * Modified by Kirill Brazhnikov, 2026-11-01: allocates and initializes the
 * ARINC 653 mutexes.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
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

/**
 * @file
 * Initialization of the ARINC 653 intra-partition objects: their arrays
 * and the message memory, allocated at partition start.
 */

#include <init_arinc.h>
#include "arinc_alloc.h"
#include <arinc_config.h>

#include <smalloc.h>

#include "buffer.h"
#include "blackboard.h"
#include "event.h"
#include "semaphore.h"
#include "mutex.h"

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the allocator returns its
 * memory as a pointer to void, which is converted to the type of the object
 * allocated.
 */

#ifdef POK_NEEDS_ARINC653_BUFFER
arinc_buffer_t* arinc_buffers;
#endif /* POK_NEEDS_ARINC653_BUFFER */

#ifdef POK_NEEDS_ARINC653_BLACKBOARD
arinc_blackboard_t* arinc_blackboards;
#endif /* POK_NEEDS_ARINC653_BLACKBOARD */

#ifdef POK_NEEDS_ARINC653_EVENT
arinc_event_t* arinc_events;
#endif /* POK_NEEDS_ARINC653_EVENT */

#ifdef POK_NEEDS_ARINC653_SEMAPHORE
arinc_semaphore_t* arinc_semaphores;
#endif /* POK_NEEDS_ARINC653_SEMAPHORE */

#ifdef POK_NEEDS_ARINC653_MUTEX
arinc_mutex_t* arinc_mutexes;
#endif /* POK_NEEDS_ARINC653_MUTEX */


#if defined(POK_NEEDS_ARINC653_BUFFER) || defined(POK_NEEDS_ARINC653_BLACKBOARD)
char* arinc_intra_heap = NULL;
#endif /* defined(POK_NEEDS_ARINC653_BUFFER) || defined(POK_NEEDS_ARINC653_BLACKBOARD) */

/**
 * @funcname libjet_arinc_init
 *
 * @description
 * Allocates the arrays of buffers, blackboards, semaphores, events and mutexes
 * and the message memory, of the configured sizes (at partition start).
 *
 * @globals
 * @table
 * @row{arinc_blackboards, arinc_blackboard_t *, The blackboards of the
 *   partition}
 * @row{arinc_buffers, arinc_buffer_t *, The buffers of the partition}
 * @row{arinc_config_messages_memory_size, size_t, The size of the memory for
 *   messages (configuration)}
 * @row{arinc_config_nblackboards, size_t, The maximum number of blackboards
 *   (configuration)}
 * @row{arinc_config_nbuffers, size_t, The maximum number of buffers
 *   (configuration)}
 * @row{arinc_config_nevents, size_t, The maximum number of events
 *   (configuration)}
 * @row{arinc_config_nmutexes, size_t, The maximum number of mutexes
 *   (configuration)}
 * @row{arinc_config_nsemaphores, size_t, The maximum number of semaphores
 *   (configuration)}
 * @row{arinc_events, arinc_event_t *, The events of the partition}
 * @row{arinc_intra_heap, char *, The memory for the messages of buffers and
 *   blackboards}
 * @row{arinc_mutexes, arinc_mutex_t *, The mutexes of the partition}
 * @row{arinc_semaphores, arinc_semaphore_t *, The semaphores of the partition}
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
 * 1. Call @p smalloc() with the argument
 *    @p{arinc_config_nbuffers * sizeof(*arinc_buffers)}, and store the result
 *    in @p arinc_buffers.
 * 2. Call @p smalloc() with the argument
 *    @p{arinc_config_nblackboards * sizeof(*arinc_blackboards)}, and store the
 *    result in @p arinc_blackboards.
 * 3. Call @p smalloc() with the argument
 *    @p{arinc_config_nsemaphores * sizeof(*arinc_semaphores)}, and store the
 *    result in @p arinc_semaphores.
 * 4. Call @p smalloc() with the argument
 *    @p{arinc_config_nevents * sizeof(*arinc_events)}, and store the result in
 *    @p arinc_events.
 * 5. Call @p smalloc() with the argument
 *    @p{arinc_config_nmutexes * sizeof(*arinc_mutexes)}, and store the result
 *    in @p arinc_mutexes.
 * 6. Call @p arinc_mutex_init().
 * 7. Call @p smalloc() with the argument @p arinc_config_messages_memory_size,
 *    and store the result in @p arinc_intra_heap.
 *
 * @calls
 * - smalloc()
 * - arinc_mutex_init()
 */
void libjet_arinc_init(void)
{
#ifdef POK_NEEDS_ARINC653_BUFFER
    arinc_buffers = smalloc(arinc_config_nbuffers * sizeof(*arinc_buffers));
#endif /* POK_NEEDS_ARINC653_BUFFER */

#ifdef POK_NEEDS_ARINC653_BLACKBOARD
    arinc_blackboards = smalloc(arinc_config_nblackboards * sizeof(*arinc_blackboards));
#endif /* POK_NEEDS_ARINC653_BLACKBOARD */

#ifdef POK_NEEDS_ARINC653_SEMAPHORE
    arinc_semaphores = smalloc(arinc_config_nsemaphores * sizeof(*arinc_semaphores));
#endif /* POK_NEEDS_ARINC653_SEMAPHORE */

#ifdef POK_NEEDS_ARINC653_EVENT
    arinc_events = smalloc(arinc_config_nevents * sizeof(*arinc_events));
#endif /* POK_NEEDS_ARINC653_EVENT */

#ifdef POK_NEEDS_ARINC653_MUTEX
    arinc_mutexes = smalloc(arinc_config_nmutexes * sizeof(*arinc_mutexes));
    arinc_mutex_init();
#endif /* POK_NEEDS_ARINC653_MUTEX */


#if defined(POK_NEEDS_ARINC653_BUFFER) || defined(POK_NEEDS_ARINC653_BLACKBOARD)
    arinc_intra_heap = smalloc(arinc_config_messages_memory_size);
#endif /* defined(POK_NEEDS_ARINC653_BUFFER) || defined(POK_NEEDS_ARINC653_BLACKBOARD) */
}
