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
 * Modified by Kirill Brazhnikov, 2026-11-01: added
 * arinc_config_nmutexes.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: a comment with the size of the
 * stack of the main process, for make stack-report.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: what libc needs for the threads of
 * a POSIX partition (<posix_config.h>).
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the length of a time slice, the
 * named semaphores, the timers and the pending signals.
 */

/* The stack of the main process has {{part.get_start_stack()}} bytes. */

#include <arinc_config.h>

#ifdef POK_NEEDS_ARINC653_BUFFER
// Maximum number of buffers.
size_t arinc_config_nbuffers = {{part.num_arinc653_buffers}};
#endif /* POK_NEEDS_ARINC653_BUFFER */

#ifdef POK_NEEDS_ARINC653_BLACKBOARD
// Maximum number of blackboards.
size_t arinc_config_nblackboards = {{part.num_arinc653_blackboards}};
#endif /* POK_NEEDS_ARINC653_BLACKBOARD */

#ifdef POK_NEEDS_ARINC653_SEMAPHORE
// Maximum number of semaphores.
size_t arinc_config_nsemaphores = {{part.num_arinc653_semaphores}};
#endif /* POK_NEEDS_ARINC653_SEMAPHORE */

#ifdef POK_NEEDS_ARINC653_EVENT
// Maximum number of events.
size_t arinc_config_nevents = {{part.num_arinc653_events}};
#endif /* POK_NEEDS_ARINC653_EVENT */

#ifdef POK_NEEDS_ARINC653_MUTEX
// Maximum number of mutexes.
size_t arinc_config_nmutexes = {{part.num_arinc653_mutexes}};
#endif /* POK_NEEDS_ARINC653_MUTEX */

#if defined(POK_NEEDS_ARINC653_BUFFER) || defined(POK_NEEDS_ARINC653_BLACKBOARD)
// Memory for messages, used by buffers and blackboards.
size_t arinc_config_messages_memory_size = {{part.buffer_data_size + part.blackboard_data_size}};
#endif /* defined(POK_NEEDS_ARINC653_BUFFER) || defined(POK_NEEDS_ARINC653_BLACKBOARD) */

{%if part.is_posix%}
#include <limits.h>
#include <posix_config.h>

/* The stack of the thread that runs main() has {{part.main_stack}} bytes. */
const uint32_t posix_config_main_stack = {{part.main_stack}};

// How long a time slice of a thread with the policy SCHED_RR is.
const struct timespec posix_config_time_slice = {
    .tv_sec = {{part.get_time_slice() // 1000000000}},
    .tv_nsec = {{part.get_time_slice() % 1000000000}}
};

// What libc keeps for each thread. The ID of a thread is its place here.
__libc_thread_t posix_config_threads[{{part.get_needed_threads()}}];

// The semaphores that sem_open() may create. An array can't be empty: without
// semaphores, it has an element that nobody uses.
__libc_named_semaphore_t posix_config_semaphores[] = {
{%for name in part.named_semaphores%}
    { .name = "{{name}}" },
{%else%}
    { .name = NULL }
{%endfor%}
};
const uint32_t posix_config_semaphores_n = {{part.named_semaphores | length}}U;

// The timers, with the one for alarm(), which is the first. An array can't be
// empty: without timers, it has an element that nobody uses.
__libc_timer_t posix_config_timers[{{[part.get_needed_timers(), 1] | max}}];
const uint32_t posix_config_timers_n = {{part.get_needed_timers()}}U;
{%if part.num_timers is not none%}
const uint32_t posix_config_alarm = 0U;
{%endif%}

// The pending signals: those of sigqueue(), and one of each timer.
siginfo_t posix_config_signals[SIGQUEUE_MAX + {{part.get_needed_timers()}}];
{%endif%}

{%if part.is_system%}
{% include 'deployment_user_system'%}
{%endif%}
