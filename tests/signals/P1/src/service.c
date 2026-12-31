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
 * Modified by Kirill Brazhnikov, 2027-01-01: signals that come just before a
 * function begins to wait.
 */

/*
	The checks of the kernel's part: when it interrupts a thread for a
	signal, and what it does with wrong numbers. They change what the kernel
	shares with the partition, as only the library does otherwise.

	MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.

	MISRA C:2025 Rule 21.10 deviation (this file): the test reads a clock of
	<time.h>, only to make a system call.

	MISRA C:2025 Rule 11.1, Rule 11.3 and Rule 11.4 deviation (this file):
	the kernel gets addresses as integers, also wrong ones, and the address
	of a context in place of that of the arguments.
*/

#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <arinc653/error.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include "signals.h"

// A stack pointer without memory. A multiple of 16.
#define NOWHERE 0x100U
// Another one, which no address space has.
#define OUTSIDE 0x5a5a5a5a5a5a5a50U

/*
	The registers that a function keeps for its caller: their places in a
	jet_signal_context_t. The compiled code of the library doesn't change
	them, so only a changed context shows that the kernel loads them.
*/
#if defined(__x86_64__)
// rbx, and r12 to r15.
#define KEPT 5U
static const uint32_t places[KEPT] = { 1U, 11U, 12U, 13U, 14U };
#else
// x19 to x28.
#define KEPT 10U
static const uint32_t places[KEPT] = {
    19U, 20U, 21U, 22U, 23U, 24U, 25U, 26U, 27U, 28U
};
#endif
// The number in the first of these registers; the next one has one more.
#define KEPT_NUMBER 0x1234567800000000U

/*
	How many moments test_moments() tries, and how far they are apart, in
	nanoseconds. That is a bit more than a step of the timer of x86_64 (838
	ns), so that each one is at another place of the function that tries
	again and again.
*/
#define MOMENTS 256
#define MOMENT 853

static msection_t section = {
    .owner = JET_THREAD_ID_NONE,
    .msection_kernel_flags = 0U
};
static volatile int32_t calls;
// What A has seen while it was in the section.
static volatile int32_t calls_inside;
static volatile int32_t calls_before;
static volatile bool is_waiting;
// How often the function that A calls has returned.
static volatile int32_t returns;

static void count_signal(int signo)
{
    (void) signo;
    calls++;
}

static jet_thread_shared_data_t *my_data(void)
{
    return &kshd.tshd[kshd.current_thread_id];
}

/*
	A is in the section, and main() waits for it, or for the end of A. A
	says that it is in no section: then only this keeps the signal away.
*/
static void stay_inside(void)
{
    struct timespec moment;

    msection_enter(&section);
    while (!is_waiting) {
        // main() goes on at some time.
    }
    calls_inside = calls;
    my_data()->msection_count = 0U;
    // Any system call: at its end, the kernel looks for a signal.
    (void) clock_gettime(CLOCK_MONOTONIC, &moment);
    calls_before = calls;
    my_data()->msection_count = 1U;
    msection_leave(&section);
}

static void prepare(void (*function)(void))
{
    worker_t *a = worker_of('A');

    calls = 0;
    calls_inside = UNCHANGED;
    calls_before = UNCHANGED;
    is_waiting = false;
    a->set = set_of(SIGUSR1);
    a->function = function;
    start('A', LOW, "uf");
    settle();
    (void) send(SIGUSR1, 0);
    settle();
}

static void test_section(void)
{
    RETURN_CODE_TYPE ret;

    prepare(stay_inside);
    check("SRQ_JET_SIG_003: not while a thread is in a section", calls, 0);
    is_waiting = true;
    msection_enter(&section);
    msection_leave(&section);
    check("SRQ_JET_SIG_004: nor while another thread waits for the section",
          calls_before, 0);
    settle();
    check("SRQ_JET_SIG_003: but as soon as it is outside", calls, 1);

    prepare(stay_inside);
    is_waiting = true;
    STOP(process_of(worker_of('A')), &ret);
    check("  STOP() of A", (int64_t) ret, (int64_t) NO_ERROR);
    check("  A has left the section", calls_inside, 0);
    check("SRQ_JET_SIG_004: nor while another thread waits for its end",
          calls_before, 0);
    start_again('A');
    check("  A is ready again", calls, 1);
    empty_log();
}

static void use_stack(void)
{
    check("a thread without a stack goes on", 1, 0);
}

static uint64_t wrong_stack;

/*
	A goes on in use_stack() with a wrong stack pointer. The kernel can't
	interrupt it for the signal that comes in this moment, nor for the
	mistake that it makes then.
*/
static void lose_stack(void)
{
    jet_signal_context_t context;

    (void) memset(&context, 0, sizeof(context));
    context.pc = (uint64_t) (uintptr_t) use_stack;
    context.sp = wrong_stack;
    my_data()->signals_on = 0U;
    my_data()->signal_request = 1U;
    (void) lja_do_syscall(POK_SYSCALL_SIGNAL_RETURN,
                          (pok_syscall_args_t *) &context);
}

static void check_stack(const char *name, uint64_t stack)
{
    worker_t *a = worker_of('A');

    wrong_stack = stack;
    a->function = lose_stack;
    a->set = set_of(SIGSEGV);
    seen.errors = 0;
    calls = 0;
    start('A', LOW, "uf");
    settle();
    check(name, calls, 0);
    // Which one it is, depends on the processor.
    check("  the health monitor has an error", seen.errors, 1);
    check("  of A", (int64_t) seen.failed, (int64_t) process_of(a));
    start_again('A');
}

// What look_inside() has seen. No number of the kernel is so large.
#define UNKNOWN 0xffU
static volatile uint32_t signals_inside;

/*
	The kernel enters this function instead of the library. This is no call:
	A goes on with the system call, and the function never returns.
*/
static void look_inside(jet_signal_context_t *context)
{
    signals_inside = my_data()->signals_on;
    my_data()->signal_request = 0U;
    for (uint32_t i = 0U; i < KEPT; i++) {
        context->registers[places[i]] = KEPT_NUMBER + i;
    }
    (void) lja_do_syscall(POK_SYSCALL_SIGNAL_RETURN,
                          (pok_syscall_args_t *) context);
}

#if defined(__x86_64__)
static void read_kept(uint64_t *numbers)
{
    __asm__ volatile ("movq %%rbx, (%0)\n\tmovq %%r12, 8(%0)\n\t"
                      "movq %%r13, 16(%0)\n\tmovq %%r14, 24(%0)\n\t"
                      "movq %%r15, 32(%0)" : : "r" (numbers) : "memory");
}

// The function that calls this one keeps the registers for its own caller.
#define KEEP_REGISTERS() \
    __asm__ volatile ("" : : : "rbx", "r12", "r13", "r14", "r15")
#else
static void read_kept(uint64_t *numbers)
{
    __asm__ volatile ("stp x19, x20, [%0]\n\tstp x21, x22, [%0, #16]\n\t"
                      "stp x23, x24, [%0, #32]\n\t"
                      "stp x25, x26, [%0, #48]\n\t"
                      "stp x27, x28, [%0, #64]" : : "r" (numbers) : "memory");
}

#define KEEP_REGISTERS() \
    __asm__ volatile ("" : : : "x19", "x20", "x21", "x22", "x23", "x24", \
                      "x25", "x26", "x27", "x28")
#endif

static volatile uint32_t registers_loaded;

static void watch_registers(void)
{
    uint64_t numbers[KEPT];

    KEEP_REGISTERS();
    while (signals_inside == UNKNOWN) {
        // look_inside() comes at some time.
    }
    read_kept(numbers);
    for (uint32_t i = 0U; i < KEPT; i++) {
        if (numbers[i] == (KEPT_NUMBER + i)) {
            registers_loaded++;
        }
    }
}

static void test_places(void)
{
    const uintptr_t entry = kshd.signal_entry;
    worker_t *a = worker_of('A');

    check_stack("SRQ_JET_SIG_005: no memory at the stack pointer", NOWHERE);
    check_stack("SRQ_JET_SIG_005: a stack pointer outside every space",
                OUTSIDE);

    a->set = set_of(SIGUSR1);
    start('A', LOW, "uz");
    settle();
    kshd.signal_entry = NOWHERE;
    (void) send(SIGUSR1, 0);
    settle();
    check("SRQ_JET_SIG_005: the library isn't where it should be", calls, 0);
    kshd.signal_entry = entry;
    settle();
    check("  as soon as it is there", calls, 1);
    empty_log();

    // The library gets the signal later, with a second one.
    calls = 0;
    signals_inside = UNKNOWN;
    registers_loaded = 0U;
    a->function = watch_registers;
    start('A', LOW, "ufz");
    settle();
    kshd.signal_entry = (uintptr_t) look_inside;
    (void) send(SIGUSR1, 0);
    settle();
    check("SRQ_JET_SIG_002: no other signal can come at the entry",
          signals_inside, 0);
    check("SRQ_JET_SIG_006: the registers are those of the context",
          registers_loaded, KEPT);
    kshd.signal_entry = entry;
    (void) send(SIGUSR1, 0);
    settle();
    check("  the library handles both", calls, 2);
    empty_log();
}

static void note_return(void)
{
    returns++;
}

static void sleep_long(void)
{
    const struct timespec interval = { .tv_sec = 10, .tv_nsec = 0 };

    (void) nanosleep(&interval, NULL);
    returns++;
}

/*
	As long as the library isn't where it should be, a function that waits
	for a signal tries again and again. The signal is then handled at the
	moment at which main() changes this: at each one, the function has to
	see that. It also has to when it has looked for it just before, and is
	about to wait.
*/
static void test_moments(const char *name, const char *steps,
                         void (*function)(void))
{
    const uintptr_t entry = kshd.signal_entry;
    int32_t overlooked = 0;

    worker_of('A')->function = function;
    for (int64_t i = 0; i < MOMENTS; i++) {
        RETURN_CODE_TYPE ret;

        returns = 0;
        start('A', LOW, steps);
        settle();
        kshd.signal_entry = NOWHERE;
        (void) send(SIGUSR1, 0);
        TIMED_WAIT(MILLISECOND + (i * MOMENT), &ret);
        kshd.signal_entry = entry;
        settle();
        if (returns == 0) {
            overlooked++;
            // Another signal lets it go on.
            (void) send(SIGUSR1, 0);
            settle();
        }
        empty_log();
    }
    check(name, overlooked, 0);
}

static void test_all_moments(void)
{
    worker_of('A')->set = set_of(SIGUSR2);
    start('A', LOW, "b");
    settle();
    test_moments("SRQ_LIBC_SIGNAL_031: pause() overlooks no signal", "zf",
                 note_return);
    test_moments("SRQ_LIBC_SIGNAL_032: nor does sigsuspend()", "yf",
                 note_return);
    test_moments("SRQ_LIBC_SIGNAL_029: nor does sigwaitinfo()", "if",
                 note_return);
    test_moments("SRQ_LIBC_SIGNAL_029: nor does sem_wait()", "lf", note_return);
    test_moments("SRQ_LIBC_TIMER_003: nor does nanosleep()", "f", sleep_long);
}

// jet_signal_return() with something that isn't a context.
static void test_return(void)
{
    jet_signal_context_t context;

    (void) memset(&context, 0, sizeof(context));
    check("SRQ_JET_SIG_006: no memory at the address of the context",
          lja_do_syscall(POK_SYSCALL_SIGNAL_RETURN,
                         (pok_syscall_args_t *) NOWHERE), EFAULT);
    context.pc = NOWHERE;
    check("SRQ_JET_SIG_006: it goes on where no code can be",
          lja_do_syscall(POK_SYSCALL_SIGNAL_RETURN,
                         (pok_syscall_args_t *) &context), EFAULT);
}

static void *look_at_start(void *arg)
{
    calls_before = calls;
    return arg;
}

// The signal is there before the thread runs for the first time.
static void test_new_thread(void)
{
    const struct sched_param param = { .sched_priority = LOW };
    const sigset_t all = blocked_signals();
    const sigset_t others = all & ~set_of(SIGUSR1);
    pthread_attr_t attr;
    pthread_t id;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    calls = 0;
    calls_before = UNCHANGED;
    (void) pthread_sigmask(SIG_SETMASK, &others, NULL);
    check("  pthread_create()", pthread_create(&id, &attr, look_at_start, NULL),
          0);
    (void) pthread_sigmask(SIG_SETMASK, &all, NULL);
    (void) send(SIGUSR1, 0);
    check("  main() blocks the signal", calls, 0);
    settle();
    check("SRQ_LIBC_SIGNAL_028: a new thread handles it before its function",
          calls_before, 1);
}

void test_service(void)
{
    const struct sigaction action = { .sa_handler = count_signal };
    const struct sigaction by_default = { .sa_handler = SIG_DFL };

    check("  sigaction()", sigaction(SIGUSR1, &action, NULL), 0);
    check("  sigaction()", sigaction(SIGSEGV, &action, NULL), 0);
    test_section();
    test_places();
    test_all_moments();
    test_return();
    worker_of('A')->set = all_signals();
    start('A', LOW, "b");
    settle();
    empty_log();
    test_new_thread();
    check("  sigaction()", sigaction(SIGUSR1, &by_default, NULL), 0);
    check("  sigaction()", sigaction(SIGSEGV, &by_default, NULL), 0);
}
