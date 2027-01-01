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
 * Modified by Kirill Brazhnikov, 2026-12-31: a thread has a scheduling policy,
 * time slices with SCHED_RR, and signals that it blocks or that interrupt it.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: when a thread ends, its values go
 * to their destructors.
 */

/*
	pthread_create() of libc, and what a new thread does first and last.

	A thread is a process of the partition, which the kernel creates and
	schedules. The entry point of such a process has no argument, so
	pthread_create() leaves the function of the thread and its argument in
	the element of posix_config_threads that belongs to the process, and
	thread_entry(), where each thread starts, takes them from there.

	The kernel wants a name for each process, and no two processes may have
	the same one. "pthread 3.2" is the second thread that the thread with
	the ID 3 has created. So no two threads can make the same name, although
	they don't know of each other.
*/

/**
 * @file
 * pthread_create() of libc.
 */

#include <errno.h>
#include <fenv.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../signal/signal_internal.h"
#include "pthread_internal.h"

/*
	MISRA C:2025 Rule 21.12 deviation (this file): a thread starts with the
	floating-point environment of the one that creates it, so the library
	has to read and set it.
*/

/**
 * @funcname put_number
 *
 * @description
 * Writes a number in decimal digits into the name of a thread.
 *
 * @params
 * @table
 * @row{name, char *, [in,out] The name. It has room for the 10 digits of the
 *   largest number.}
 * @row{length, size_t, [in] Where the first digit goes.}
 * @row{number, uint32_t, [in] The number.}
 * @endtable
 *
 * @return The place behind the last digit.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{end, size_t, The place of the next digit}
 * @row{power, uint32_t, The value of a 1 at this place of the number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_01}: @p put_number() shall write
 *   the decimal digits of @p number, without leading zeros and with @p{0} for
 *   the number 0, into @p name from the place @p length on, and return the
 *   place behind the last digit.
 *   @traced_from{SRQ_LIBC_PTHREAD_019}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_01,
 *     LLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_01}: @p put_number() shall find
 *   the largest power of @p{PTHREAD_DECIMAL_BASE} that is not greater than
 *   @p number, or 1 for the number 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_02}: @p put_number() shall then
 *   store in @p name, from the place @p length on, the digit of @p number for
 *   this power and for each lower one, and return the place behind the last
 *   digit.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_01}
 *
 * @design
 * 1. Set @p power to @p{1U}. @llrref{LLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_01}
 * 2. Set @p end to @p length. @llrref{LLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_02}
 * 3. While @p{(number / power)} is greater than or equal to
 *    @p{PTHREAD_DECIMAL_BASE}: @llrref{LLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_01}
 *    1. Set @p power to @p{power * PTHREAD_DECIMAL_BASE}.
 * 4. While @p power is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_02}
 *    1. Set @p{name[end]} to the character
 *       @p{(number / power) % PTHREAD_DECIMAL_BASE} of the string
 *       @p{"0123456789"}.
 *    2. Increment @p end.
 *    3. Set @p power to @p{power / PTHREAD_DECIMAL_BASE}.
 * 5. Return @p end. @llrref{LLRQ_LIBC_PTHREAD_CREATE_PUT_NUMBER_02}
 *
 * @calls
 * None.
 */
static size_t put_number(char *name, size_t length, uint32_t number)
{
    uint32_t power = 1U;
    size_t end = length;

    while ((number / power) >= PTHREAD_DECIMAL_BASE) {
        power = power * PTHREAD_DECIMAL_BASE;
    }
    while (power > 0U) {
        name[end] = "0123456789"[(number / power) % PTHREAD_DECIMAL_BASE];
        end++;
        power = power / PTHREAD_DECIMAL_BASE;
    }

    return end;
}

/**
 * @funcname thread_entry
 *
 * @description
 * The entry point of each thread that pthread_create() makes: takes over the
 * floating-point environment of the creating thread, calls the function of the
 * thread, and, when this function returns, gives the values of the thread to
 * their destructors and ends it. It never returns.
 *
 * A thread that has ended keeps its element of posix_config_threads. It blocks
 * all signals, so that none is given to it.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition: the ID of the current process}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{self, __libc_thread_t *, What libc keeps for this thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_01}: @p thread_entry() shall
 *   call the function of the thread once, with its argument.
 *   @traced_from{SRQ_LIBC_PTHREAD_005}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_02}: When the function of the
 *   thread starts, the thread shall have the floating-point environment that
 *   the creating thread had in @p pthread_create().
 *   @traced_from{SRQ_LIBC_PTHREAD_006}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_03}: When the function of the
 *   thread returns, @p thread_entry() shall end the thread.
 *   @traced_from{SRQ_LIBC_PTHREAD_007}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_04}: When the function of the
 *   thread has returned, the thread shall count as one that blocks every
 *   signal.
 *   @traced_from{SRQ_LIBC_SIGNAL_022}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_05}: @p thread_entry() shall
 *   let signals interrupt the thread before its function starts.
 *   @traced_from{SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_05}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_06}: When the function of the
 *   thread returns, @p thread_entry() shall give each value that the thread has
 *   for a key with a destructor to this destructor, before the thread ends.
 *   @traced_from{SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_01}: @p thread_entry() shall
 *   call @p fesetenv() once with @p environment of the element of
 *   @p{posix_config_threads} for @p{kshd.current_thread_id}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_02}: @p thread_entry() shall
 *   then call @p start of this element once with @p arg, ignoring its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_03}: After that,
 *   @p thread_entry() shall call @p pok_thread_stop(), again each time it
 *   returns, ignoring its result, and never return.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_04}: After the function of the
 *   thread, and before the thread ends, @p thread_entry() shall set @p blocked
 *   of the element to @p{SIGNALS_ALL}, once, in the critical section
 *   @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_05}: Before it calls the
 *   function of the thread, @p thread_entry() shall call
 *   @p{__libc_signals_on()} once.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_05}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_06}: After the function of the
 *   thread, and before it sets @p blocked, @p thread_entry() shall call
 *   @p{__libc_values_end()} once.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_06}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_02}
 * 2. Call @p fesetenv() with the address of @p{self->environment}, and discard
 *    the result. @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_01}
 * 3. Call @p{__libc_signals_on()}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_05}
 * 4. Call the function @p{self->start} with the argument @p{self->arg}, and
 *    discard the result. @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_02}
 * 5. Call @p{__libc_values_end()}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_06}
 * 6. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_04}
 * 7. Set @p{self->blocked} to @p{SIGNALS_ALL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_04}
 * 8. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_04}
 * 9. Repeat forever: @llrref{LLRQ_LIBC_PTHREAD_CREATE_THREAD_ENTRY_03}
 *    1. Call @p pok_thread_stop(), and discard the result.
 *
 * @calls
 * - fesetenv()
 * - `__libc_signals_on()`
 * - `self->start()` (indirect)
 * - `__libc_values_end()`
 * - msection_enter()
 * - msection_leave()
 * - pok_thread_stop()
 */
static void thread_entry(void)
{
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];

    (void) fesetenv(&self->environment);
    __libc_signals_on();
    (void) self->start(self->arg);
    __libc_values_end();
    msection_enter(&__libc_thread_section);
    self->blocked = SIGNALS_ALL;
    msection_leave(&__libc_thread_section);
    for (;;) {
        // This ends the thread, so it doesn't return.
        (void) pok_thread_stop();
    }
}

/**
 * @funcname pthread_create
 *
 * @description
 * Creates a thread and starts it (POSIX.1-2024). It has a place of its own in
 * the partition (the element Threads of config.xml), which it keeps when it has
 * ended: no function of the profile gives it back.
 *
 * The new thread may run before this function returns, if its priority is
 * higher.
 *
 * @params
 * @table
 * @row{thread, pthread_t *, [out] Where the ID of the new thread is stored.}
 * @row{attr, const pthread_attr_t *, [in] Its attributes, or NULL for the
 *   default ones.}
 * @row{start_routine, void *(*)(void *), [in] The function that it runs.}
 * @row{arg, void *, [in] The argument of this function.}
 * @endtable
 *
 * @return 0; EAGAIN if the partition has no place or no memory for the stack of
 *         another thread; EINVAL if the attributes can't be used.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition: the ID of the current process}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{created, __libc_thread_t *, What libc keeps for the new thread}
 * @row{id, pok_thread_id_t, The ID of the new thread}
 * @row{kernel_attr, pok_thread_attr_t, Its attributes for the kernel}
 * @row{length, size_t, The length of the name so far}
 * @row{name, char[30], The name of the new thread}
 * @row{no_delay, const pok_time_t, The new thread starts at once: 0}
 * @row{result, int, The number to return}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @row{used, pthread_attr_t, The attributes, or the default ones}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_01}: If @p attr is NULL or
 *   initialized attributes, and the partition has a place and the stack for
 *   another thread, @p pthread_create() shall create and start a thread that
 *   calls @p start_routine with @p arg, store its ID at @p thread before it
 *   runs, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_005}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03,
 *     LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_02}: If @p attr is NULL or
 *   its attribute inheritsched is @p{PTHREAD_INHERIT_SCHED}, the thread that
 *   @p pthread_create() creates shall have the policy and the priority of the
 *   calling thread.
 *   @traced_from{SRQ_LIBC_PTHREAD_005, SRQ_LIBC_PTHREAD_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_01,
 *     LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}: If the attribute
 *   inheritsched of @p attr is @p{PTHREAD_EXPLICIT_SCHED}, the thread that
 *   @p pthread_create() creates shall have the policy and the priority of the
 *   attributes.
 *   @traced_from{SRQ_LIBC_PTHREAD_005, SRQ_LIBC_PTHREAD_013,
 *     SRQ_LIBC_PTHREAD_014, SRQ_LIBC_PTHREAD_015}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_04}: The thread that
 *   @p pthread_create() creates shall have the stack of the attributes: the
 *   memory that @p pthread_attr_setstack() has set, or, without that, as many
 *   bytes of the memory for the stacks of the partition as their size says:
 *   8192 if @p pthread_attr_setstacksize() has set none.
 *   @traced_from{SRQ_LIBC_PTHREAD_005, SRQ_LIBC_PTHREAD_011,
 *     SRQ_LIBC_PTHREAD_017, SRQ_LIBC_PTHREAD_061}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_01,
 *     LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05}: If the partition has as
 *   many threads as its configuration gives, or its memory for stacks has no
 *   room for the stack, @p pthread_create() shall return @p{EAGAIN} without
 *   creating a thread.
 *   @traced_from{SRQ_LIBC_PTHREAD_005, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_07}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_06}: If @p attr is not NULL
 *   and its attributes are not initialized, @p pthread_create() shall return
 *   @p{EINVAL} without creating a thread.
 *   @traced_from{SRQ_LIBC_PTHREAD_005, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_06}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_07}: If the partition may
 *   not write to the memory of the stack of the attributes, or if the thread
 *   should inherit the priority of a process that is not a thread of
 *   @p pthread_create() or @p main(), @p pthread_create() shall return
 *   @p{EINVAL} without creating a thread.
 *   @traced_from{SRQ_LIBC_PTHREAD_005, SRQ_LIBC_PTHREAD_017,
 *     SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_08}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_08}: The process of the
 *   thread that @p pthread_create() creates shall have the name @p{pthread}, a
 *   space, the ID of the calling thread, a point and the number of the threads
 *   that this one has created with it.
 *   @traced_from{SRQ_LIBC_PTHREAD_019}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}: If the policy of the
 *   thread that @p pthread_create() creates is @p{SCHED_RR}, this thread shall
 *   have time slices.
 *   @traced_from{SRQ_LIBC_PTHREAD_024}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_10}
 * - @hlrid{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_10}: The thread that
 *   @p pthread_create() creates shall block the signals that the calling thread
 *   blocks.
 *   @traced_from{SRQ_LIBC_PTHREAD_043}
 *   @traces_to{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_01}: If @p attr is NULL,
 *   @p pthread_create() shall call @p pthread_attr_init() once and use the
 *   attributes that it gives, else those at @p attr.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_02,
 *     HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_02}: If @p{__inheritsched}
 *   of the attributes is @p{PTHREAD_INHERIT_SCHED}, @p pthread_create() shall
 *   take the policy and the priority that @p{__libc_thread_get_sched()} gives
 *   for the calling thread.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}: If @p attr is NULL or
 *   @p{__state} of @p attr is @p{PTHREAD_ATTR_VALID}, @p pthread_create() shall
 *   call @p pok_thread_create() once with the name, @p thread_entry(), an
 *   infinite period and time capacity, a soft deadline, the priority, and
 *   @p{__stacksize} and @p{__stackaddr} of the attributes.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_01,
 *     HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_04}: If @p{__inheritsched}
 *   of the attributes is not @p{PTHREAD_INHERIT_SCHED}, @p pthread_create()
 *   shall take @p{__policy} and @p{__priority} of the attributes.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05}: If
 *   @p pok_thread_create() returns @p{EOK}, @p pthread_create() shall store in
 *   the element of @p{posix_config_threads} for the new process
 *   @p start_routine, @p arg, the policy, the priority and, with @p fegetenv(),
 *   the floating-point environment, increment @p created of the calling thread,
 *   store the ID in @p{__id} of @p thread, then call
 *   @p pok_thread_delayed_start() once with it and a delay of 0, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_06}: If @p attr is not NULL
 *   and @p{__state} of @p attr is not @p{PTHREAD_ATTR_VALID},
 *   @p pthread_create() shall return @p{EINVAL} without calling
 *   @p pok_thread_create().
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_06}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_07}: If
 *   @p pok_thread_create() returns @p{EAGAIN} or @p{ENOMEM},
 *   @p pthread_create() shall return @p{EAGAIN}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_08}: If
 *   @p pok_thread_create() returns neither @p{EOK} nor @p{EAGAIN} nor
 *   @p{ENOMEM}, @p pthread_create() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_07}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}: @p pthread_create()
 *   shall make the name of @p{"pthread "}, @p{kshd.current_thread_id}, a point,
 *   and @p created of the calling thread plus 1, the numbers with
 *   @p put_number().
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_08}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_10}: If and only if the
 *   policy is @p{SCHED_RR}, @p pthread_create() shall call
 *   @p jet_thread_set_schedparam() once with the ID of the new process, the
 *   priority and 1, before it starts it.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}
 * - @llrid{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_11}: If
 *   @p pok_thread_create() returns @p{EOK}, @p pthread_create() shall set
 *   @p blocked of the element for the new process to that of the calling
 *   thread, before its @p priority and before it starts the process.
 *   @traced_from{HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_10}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05},
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}
 * 2. Set @p name to @p{"pthread "}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}
 * 3. Set @p length to @p{strlen(name)}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}
 * 4. Set @p id to @p{0U}. @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05}
 * 5. Set @p no_delay to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05}
 * 6. If @p attr is NULL: @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_01}
 *    1. Call @p pthread_attr_init() with the address of @p used, and discard
 *       the result.
 * 7. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_01}
 *    1. Set @p used to @p{*attr}.
 * 8. If @p{used.__inheritsched} is equal to @p{PTHREAD_INHERIT_SCHED}:
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_04}
 *    1. Call @p{__libc_thread_get_sched()} with the arguments
 *       @p{kshd.current_thread_id} and the addresses of @p{used.__policy} and
 *       @p{used.__priority}.
 *       @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_02}
 * 9. Set @p kernel_attr.priority to @p{(uint8_t) used.__priority}.
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_04}
 * 10. Set @p kernel_attr.period to @p{POK_TIME_INFINITY}.
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}
 * 11. Set @p kernel_attr.time_capacity to @p{POK_TIME_INFINITY}.
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}
 * 12. Set @p kernel_attr.deadline to @p{DEADLINE_SOFT}.
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}
 * 13. Set @p kernel_attr.stack_size to @p{(uint32_t) used.__stacksize}.
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}
 * 14. Set @p kernel_attr.stack_addr to @p{used.__stackaddr}.
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}
 * 15. Call @p put_number() with the arguments @p name, @p length and
 *     @p{kshd.current_thread_id}, and store the result in @p length.
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}
 * 16. Set @p{name[length]} to @p{'.'}.
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}
 * 17. Call @p put_number() with the arguments @p name, @p{length + 1U} and
 *     @p{self->created + 1U}, and discard the result.
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_09}
 * 18. If @p{used.__state} is not equal to @p{PTHREAD_ATTR_VALID}:
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_06}
 *     1. Set @p result to @p{EINVAL}.
 * 19. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03},
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05},
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_07},
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_08}
 *     1. Depending on @p{pok_thread_create(name, (void *) thread_entry,
 *        &kernel_attr, &id)}:
 *        @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03}
 *        1. Case @p{EOK}: @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05}
 *           1. Set @p created to the address of @p{posix_config_threads[id]}.
 *           2. Set @p{created->start} to @p start_routine.
 *           3. Set @p{created->arg} to @p arg.
 *           4. Set @p{created->policy} to @p{(uint8_t) used.__policy}.
 *           5. Call @p fegetenv() with the address of @p{created->environment},
 *              and discard the result.
 *           6. Increment @p{self->created}.
 *           7. Call @p msection_enter() with the address of
 *              @p{__libc_thread_section}.
 *              @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_11}
 *           8. Set @p{created->blocked} to @p{self->blocked}.
 *              @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_11}
 *           9. Set @p{created->priority} to @p kernel_attr.priority.
 *           10. Call @p msection_leave() with the address of
 *               @p{__libc_thread_section}.
 *               @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_11}
 *           11. Set @p{thread->__id} to @p id.
 *           12. If @p{used.__policy} is equal to @p{SCHED_RR}:
 *               @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_10}
 *               1. Call @p jet_thread_set_schedparam() with the arguments
 *                  @p id, @p kernel_attr.priority and @p{1U}, and discard the
 *                  result.
 *           13. Call @p pok_thread_delayed_start() with the arguments @p id and
 *               the address of @p no_delay, and discard the result.
 *           14. Set @p result to @p 0.
 *           15. Leave the switch.
 *        2. Case @p{EAGAIN}, case @p{ENOMEM}:
 *           @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_07}
 *           1. Set @p result to @p{EAGAIN}.
 *           2. Leave the switch.
 *        3. Default: @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_08}
 *           1. Set @p result to @p{EINVAL}.
 *           2. Leave the switch.
 * 20. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05},
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_06},
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_07},
 *     @llrref{LLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_08}
 *
 * @calls
 * - strlen()
 * - pthread_attr_init()
 * - `__libc_thread_get_sched()`
 * - put_number()
 * - pok_thread_create()
 * - fegetenv()
 * - msection_enter()
 * - msection_leave()
 * - lja_do_syscall()
 * - pok_thread_delayed_start()
 */
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg)
{
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    __libc_thread_t *created;
    char name[MAX_NAME_LENGTH] = "pthread ";
    size_t length = strlen(name);
    pok_thread_id_t id = 0U;
    pok_thread_attr_t kernel_attr;
    pthread_attr_t used;
    const pok_time_t no_delay = 0;
    int result;

    if (attr == NULL) {
        (void) pthread_attr_init(&used);
    } else {
        used = *attr;
    }

    if (used.__inheritsched == PTHREAD_INHERIT_SCHED) {
        __libc_thread_get_sched(kshd.current_thread_id, &used.__policy,
                                &used.__priority);
    }
    kernel_attr.priority = (uint8_t) used.__priority;
    kernel_attr.period = POK_TIME_INFINITY;
    kernel_attr.time_capacity = POK_TIME_INFINITY;
    kernel_attr.deadline = DEADLINE_SOFT;
    kernel_attr.stack_size = (uint32_t) used.__stacksize;
    kernel_attr.stack_addr = used.__stackaddr;

    length = put_number(name, length, kshd.current_thread_id);
    name[length] = '.';
    (void) put_number(name, length + 1U, self->created + 1U);

    if (used.__state != PTHREAD_ATTR_VALID) {
        result = EINVAL;
    } else {
	/*
	MISRA C:2025 Rule 11.1 deviation: the kernel takes the entry point of a
	process as an address.
	*/
        switch (pok_thread_create(name, (void *) thread_entry, &kernel_attr,
                                  &id)) {
        case EOK:
            created = &posix_config_threads[id];
            created->start = start_routine;
            created->arg = arg;
            created->policy = (uint8_t) used.__policy;
            (void) fegetenv(&created->environment);
            self->created++;
            // With a priority, it is a thread to which a signal can go.
            msection_enter(&__libc_thread_section);
            created->blocked = self->blocked;
            created->priority = kernel_attr.priority;
            msection_leave(&__libc_thread_section);
            // The new thread may run at once, so its ID is stored before.
            thread->__id = id;
            if (used.__policy == SCHED_RR) {
                (void) jet_thread_set_schedparam(id, kernel_attr.priority, 1U);
            }
            (void) pok_thread_delayed_start(id, &no_delay);
            result = 0;
            break;
        case EAGAIN:
        case ENOMEM:
            result = EAGAIN;
            break;
        default:
            result = EINVAL;
            break;
        }
    }

    return result;
}
