/*
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the scheduling policy of the
 * thread that runs main(), and signals that interrupt it. It starts the thread
 * of the timers.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: the comments say that the streams
 * of a partition can have files.
 */

/*
	The start and the end of a POSIX partition.

	The kernel starts each partition with its main process, before NORMAL
	mode. There, the main process of an ARINC 653 partition runs main(),
	which creates the other processes. The main() of a POSIX partition is a
	thread like the others: it has a priority, can wait, and creates threads
	while others run. So the main process only prepares the libraries,
	creates the thread for main() and enters NORMAL mode. It never runs
	again.
*/

/**
 * @file
 * The entry of a POSIX partition, and the thread that runs main().
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <core/partition.h>
#include <core/syscall.h>
#include <posix_config.h>
#include "../time/timer_internal.h"
#include "pthread_internal.h"

/*
	MISRA C:2025 Rule 21.6 and Rule 21.8 deviation (this file): it calls
	fflush() and abort() of libc, of which it is a part.
*/

/**
 * @funcname main_thread
 *
 * @description
 * The thread that runs main(). When main() returns, the partition ends, as a
 * process of POSIX.1-2024 does: what is still in the buffers of the output
 * streams is written, and the partition goes into IDLE mode, which stops all
 * its threads. It never returns.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{argv, char *[1], The arguments of the program: none, only NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_01}: @p main_thread() shall call
 *   @p main() once, with the arguments 0 and an array that has only @p{NULL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_003}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_02}: When @p main() returns,
 *   @p main_thread() shall write the buffered output of all streams, as
 *   @p fflush() does without a stream.
 *   @traced_from{SRQ_LIBC_PTHREAD_004}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_03}: When @p main() has returned
 *   and the output is written, @p main_thread() shall set the partition to the
 *   mode @p{IDLE}, whatever @p main() returned.
 *   @traced_from{SRQ_LIBC_PTHREAD_004}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_04}: @p main_thread() shall let
 *   signals interrupt the thread before @p main() starts.
 *   @traced_from{SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_01}: @p main_thread() shall call
 *   @p main() once with 0 and @p argv, whose only element is NULL, ignoring its
 *   result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_02}: @p main_thread() shall then
 *   call @p fflush() once with NULL, ignoring its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_03}: After that, @p main_thread()
 *   shall call @p pok_partition_set_mode_current() with
 *   @p{POK_PARTITION_MODE_IDLE}, again each time it returns, ignoring its
 *   result, and never return.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_04}: Before it calls @p main(),
 *   @p main_thread() shall call @p{__libc_signals_on()} once.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_04}
 *
 * @design
 * 1. Set @p{argv[0]} to @p NULL. @llrref{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_01}
 * 2. Call @p{__libc_signals_on()}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_04}
 * 3. Call @p main() with the arguments @p 0 and @p argv, and discard the
 *    result. @llrref{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_01}
 * 4. Call @p fflush() with the argument @p NULL, and discard the result.
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_02}
 * 5. Repeat forever: @llrref{LLRQ_LIBC_PTHREAD_MAIN_MAIN_THREAD_03}
 *    1. Call @p pok_partition_set_mode_current() with the argument
 *       @p{POK_PARTITION_MODE_IDLE}, and discard the result.
 *
 * @calls
 * - `__libc_signals_on()`
 * - main()
 * - fflush()
 * - pok_partition_set_mode_current()
 */
static void main_thread(void)
{
    char *argv[] = { NULL };

    __libc_signals_on();
    (void) main(0, argv);
    (void) fflush(NULL);
    for (;;) {
        // Setting the IDLE mode doesn't return.
        (void) pok_partition_set_mode_current(POK_PARTITION_MODE_IDLE);
    }
}

/**
 * @funcname __libc_posix_start
 *
 * @description
 * The entry of the main process of a POSIX partition: prepares the libraries,
 * creates the thread that runs main(), and the one that waits for the timers if
 * there are some, and enters NORMAL mode, in which they run. It never returns.
 * (The entry of an ARINC 653 partition is pok_partition_start() of libcore.)
 *
 * @globals
 * @table
 * @row{posix_config_main_stack, const uint32_t, The size of the stack of
 *   main()}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{posix_config_timers_n, const uint32_t, How many timers there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{attr, const pok_thread_attr_t, The attributes of the thread}
 * @row{id, pok_thread_id_t, Its ID}
 * @row{name, static const char[30], Its name: "main()"}
 * @row{no_delay, const pok_time_t, It starts at once: 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_01}:
 *   @p{__libc_posix_start()} shall prepare the libraries, and then create a
 *   thread with the name @p{main()}, the policy @p{SCHED_FIFO}, the priority
 *   119 and a stack of the size that the configuration gives (@p{MainStack}),
 *   which runs @p main() in @p{NORMAL} mode.
 *   @traced_from{SRQ_LIBC_PTHREAD_003, SRQ_LIBC_PTHREAD_019}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_01,
 *     LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02,
 *     LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}: If the kernel can't
 *   create the thread, @p{__libc_posix_start()} shall end the partition as
 *   @p abort() does.
 *   @traced_from{SRQ_LIBC_PTHREAD_003}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_03}: If the configuration
 *   gives the partition timers, @p{__libc_posix_start()} shall create the
 *   thread of the library that waits for them.
 *   @traced_from{SRQ_LIBC_TIMER_016}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_05}
 * - @hlrid{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_04}: If the configuration
 *   gives the partition no timers, @p{__libc_posix_start()} shall create no
 *   other thread.
 *   @traced_from{SRQ_LIBC_TIMER_016}
 *   @traces_to{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_01}:
 *   @p{__libc_posix_start()} shall call @p jet_libs_init() once, before all
 *   other functions.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}:
 *   @p{__libc_posix_start()} shall call @p pok_thread_create() once with
 *   @p name, @p main_thread(), the priority @p{PTHREAD_PRIORITY_MAIN}, an
 *   infinite period and time capacity, a soft deadline, the stack size
 *   @p{posix_config_main_stack} and no stack address.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_03}: If
 *   @p pok_thread_create() doesn't return @p{EOK}, @p{__libc_posix_start()}
 *   shall call @p abort(), which never returns.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_04}: If
 *   @p pok_thread_create() returns @p{EOK}, @p{__libc_posix_start()} shall set
 *   @p priority of the element of @p{posix_config_threads} for the new process
 *   to @p{PTHREAD_PRIORITY_MAIN} and its @p policy to @p{SCHED_FIFO}, call
 *   @p pok_thread_delayed_start() once with the process and a delay of 0, and
 *   then @p pok_partition_set_mode_current() with
 *   @p{POK_PARTITION_MODE_NORMAL}, again each time it returns, ignoring the
 *   results, and never return.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_05}: If
 *   @p{posix_config_timers_n} is greater than 0, @p{__libc_posix_start()} shall
 *   call @p{__libc_timer_start()} once before NORMAL mode.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_06}: If
 *   @p{posix_config_timers_n} is 0, @p{__libc_posix_start()} shall not call
 *   @p{__libc_timer_start()}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_04}
 *
 * @design
 * 1. Set @p{attr.priority} to @p{(uint8_t) PTHREAD_PRIORITY_MAIN}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}
 * 2. Set @p{attr.period} to @p{POK_TIME_INFINITY}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}
 * 3. Set @p{attr.deadline} to @p{DEADLINE_SOFT}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}
 * 4. Set @p{attr.time_capacity} to @p{POK_TIME_INFINITY}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}
 * 5. Set @p{attr.stack_size} to @p{posix_config_main_stack}.
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}
 * 6. Set @p{attr.stack_addr} to @p NULL.
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}
 * 7. Set @p no_delay to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_04}
 * 8. Set @p id to @p{0U}. @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02}
 * 9. Call @p jet_libs_init().
 *    @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_01}
 * 10. If @p{pok_thread_create(name, (void *) main_thread, &attr, &id)} is not
 *     equal to @p{EOK}: @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_02},
 *     @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_03}
 *     1. Call @p abort().
 * 11. Set @p{posix_config_threads[id].priority} to
 *     @p{(uint8_t) PTHREAD_PRIORITY_MAIN}.
 *     @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_04}
 * 12. Set @p{posix_config_threads[id].policy} to @p{(uint8_t) SCHED_FIFO}.
 *     @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_04}
 * 13. Call @p pok_thread_delayed_start() with the arguments @p id and the
 *     address of @p no_delay, and discard the result.
 *     @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_04}
 * 14. If @p{posix_config_timers_n} is greater than @p{0U}:
 *     @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_05},
 *     @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_06}
 *     1. Call @p{__libc_timer_start()}.
 *        @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_05}
 * 15. Repeat forever: @llrref{LLRQ_LIBC_PTHREAD_MAIN___LIBC_POSIX_START_04}
 *     1. Call @p pok_partition_set_mode_current() with the argument
 *        @p{POK_PARTITION_MODE_NORMAL}, and discard the result.
 *
 * @calls
 * - jet_libs_init()
 * - pok_thread_create()
 * - abort()
 * - pok_thread_delayed_start()
 * - `__libc_timer_start()`
 * - pok_partition_set_mode_current()
 */
void __libc_posix_start(void)
{
    static const char name[MAX_NAME_LENGTH] = "main()";
    const pok_thread_attr_t attr = {
        .priority = (uint8_t) PTHREAD_PRIORITY_MAIN,
        .period = POK_TIME_INFINITY,
        .deadline = DEADLINE_SOFT,
        .time_capacity = POK_TIME_INFINITY,
        .stack_size = posix_config_main_stack,
        .stack_addr = NULL
    };
    const pok_time_t no_delay = 0;
    pok_thread_id_t id = 0U;

    jet_libs_init();

    /*
	MISRA C:2025 Rule 11.1 deviation: the kernel takes the entry point of a
	process as an address.
    */
    if (pok_thread_create(name, (void *) main_thread, &attr, &id) != EOK) {
        // The configuration has the place and the stack: this can't happen.
        abort();
    }
    posix_config_threads[id].priority = (uint8_t) PTHREAD_PRIORITY_MAIN;
    posix_config_threads[id].policy = (uint8_t) SCHED_FIFO;
    (void) pok_thread_delayed_start(id, &no_delay);
    if (posix_config_timers_n > 0U) {
        __libc_timer_start();
    }
    for (;;) {
        // The thread runs now, and this process never again.
        (void) pok_partition_set_mode_current(POK_PARTITION_MODE_NORMAL);
    }
}
