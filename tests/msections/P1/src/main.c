/*
	Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>

	Redistribution and use in source and binary forms, with or without
	modification, are permitted provided that the following conditions
	are met:

	1. Redistributions of source code must retain the above copyright
	   notice, this list of conditions and the following disclaimer.

	2. Redistributions in binary form must reproduce the above copyright
	   notice, this list of conditions and the following disclaimer in the
	   documentation and/or other materials provided with the distribution.

	THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
	"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
	LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
	A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
	HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
	SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
	LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
	DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
	THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
	(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
	OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

	Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present
	names of the libraries.

	Modified by Kirill Brazhnikov, 2026-12-31: the checks of
	jet_msection_wait_until().
*/

/*
	Test of the wait queues of critical sections (msections), partition P1.

	The links of such a queue are in the memory of the partition, which puts
	its processes into the queue itself. The kernel follows the links when
	it counts the processes that wait (jet_msection_wq_size()) and when it
	wakes them (jet_msection_wq_notify()). Both services are checked here
	with correct queues, with processes in the queue whose wait has ended,
	and with links that only a faulty partition writes, such as a loop.

	The processes A, B and C wait in the queue; DRIVER does the rest. Its
	priority is lower than theirs: a process that it starts runs at once,
	until it waits. A process whose wait has ended has to enter the section
	again before it goes on, and it can't while DRIVER owns the section. So
	the kernel finds it in the queue although it no longer waits. In an
	application, a time-out ends such a wait. Here DRIVER ends it with
	msection_notify(), so that nothing depends on the time.

	A process removes itself from the queue at the end of its wait, as the
	services of ARINC 653 do in libarinc653. DRIVER or the kernel may have
	removed it before: then msection_wq_del() has to leave the queue as it
	is.

	The kernel looks at no more processes than the partition has created: 6,
	which are the main process, the error handler, A, B, C and DRIVER.
	longest_walks() relies on this number.

	At last, the wait until a time of a clock (jet_msection_wait_until()):
	DRIVER waits itself for the times, or wakes A. For the stop of a process
	in its critical section, B stops A.

	A check is named after the requirement that it verifies. The last line
	is "P1 DONE: <n> failure(s)" (see tests/README).
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/error.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>

/*
	MISRA C:2025 Rule 21.10 deviation (this file): it reads the clocks of
	<time.h>.
*/

#define STACK_BYTES 8192
#define WAITER_PRIORITY 20
#define DRIVER_PRIORITY 10
// Of A while B, which has WAITER_PRIORITY, stops it.
#define STOPPED_PRIORITY 15

// The processes that wait in the queue.
#define A 0
#define B 1
#define C 2
#define WAITERS 3

// An identifier of no created process, and that of the main process.
#define NOT_CREATED 100U
#define MAIN_THREAD 0U

// The number before a call: the kernel has to leave it if it refuses.
#define UNTOUCHED 77U

// Instead of a result of msection_wait(): the process hasn't come back.
#define NOT_BACK (-1)

// The most processes of a queue that are written as text.
#define TEXT_LENGTH 8

/*
	What A and B do: they wait in the queue, or, for the wait until a time,
	without it. A may start B in the section, and B stops it then.
*/
#define ROLE_QUEUE 0
#define ROLE_UNTIL 1
#define ROLE_STOPPED 2
#define ROLE_STOPPED_TIMEOUT 3

#define MILLISECOND 1000000LL
#define SECOND (1000 * MILLISECOND)
// P1 runs 50 ms, and P2 after it 50 ms, as in config.xml.
#define P2_WINDOW (50 * MILLISECOND)
// The times until which DRIVER waits: 15 ms, 30 ms, ... from now on.
#define TIMES 10
#define TIME_STEP (15 * MILLISECOND)
// A clock that doesn't exist.
#define WRONG_CLOCK 77

#define SIZE_01 "HLRQ_THREAD_JET_MSECTION_WQ_SIZE_01"
#define SIZE_02 "HLRQ_THREAD_JET_MSECTION_WQ_SIZE_02"
#define SIZE_03 "HLRQ_THREAD_JET_MSECTION_WQ_SIZE_03"
#define NOTIFY_01 "HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_01"
#define NOTIFY_02 "HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_02"
#define NOTIFY_03 "HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_03"
#define NOTIFY_04 "HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_04"
#define NOTIFY_05 "HLRQ_THREAD_JET_MSECTION_WQ_NOTIFY_05"
#define UNTIL "HLRQ_THREAD_JET_MSECTION_WAIT_UNTIL_"

static msection_t section;
static msection_wq_t queue;

static PROCESS_ID_TYPE driver_pid;
static PROCESS_ID_TYPE waiter_pid[WAITERS];

// Of A, B and C: the thread in the kernel, and the result of the wait.
static volatile pok_thread_id_t waiter[WAITERS];
static volatile int32_t result[WAITERS];

// What A and B do, and for A the time and its clock.
static volatile int32_t role = ROLE_QUEUE;
static clockid_t until_clock;
static pok_time_t until_time;

// Counted by the error handler.
static volatile int32_t illegal_requests;
static volatile int32_t other_errors;

// What the next checks are about.
static const char *subject = "";
static int32_t fails;

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: %s: PASS\n", name, subject);
    } else {
        (void) printf("TEST %s: %s: FAIL (got %lld, want %lld)\n", name,
                      subject, (long long) got, (long long) want);
        fails++;
    }
}

// Checks that a service of ARINC 653 has succeeded.
static void check_service(const char *name, RETURN_CODE_TYPE ret)
{
    check(name, (int64_t) ret, (int64_t) NO_ERROR);
}

/*
	Checks how many illegal requests of DRIVER the kernel has reported since
	the last call.
*/
static void check_errors(const char *name, int32_t want)
{
    check(name, illegal_requests, want);
    illegal_requests = 0;
}

static char letter_of(pok_thread_id_t id)
{
    char letter = '?';
    int32_t i;

    for (i = 0; i < WAITERS; i++) {
        if (waiter[i] == id) {
            letter = "ABC"[i];
        }
    }
    return letter;
}

/*
	Checks the links of the queue: the processes from the first to the last,
	and from the last to the first ("ABC" and "CBA").
*/
static void check_links(const char *forward, const char *backward)
{
    char text[TEXT_LENGTH + 1] = "";
    size_t n = 0;
    pok_thread_id_t id = queue.first;

    while ((id != JET_THREAD_ID_NONE) && (n < (size_t) TEXT_LENGTH)) {
        text[n] = letter_of(id);
        n++;
        id = kshd.tshd[id].wq_next;
    }
    text[n] = '\0';
    check("the queue from the first process on", strcmp(text, forward), 0);

    n = 0;
    id = queue.last;
    while ((id != JET_THREAD_ID_NONE) && (n < (size_t) TEXT_LENGTH)) {
        text[n] = letter_of(id);
        n++;
        id = kshd.tshd[id].wq_prev;
    }
    text[n] = '\0';
    check("the queue from the last process back", strcmp(text, backward), 0);
}

// Counts the waiting processes of a correct queue.
static void check_size(size_t want)
{
    size_t number = UNTOUCHED;

    check(SIZE_01 ": EOK",
          jet_msection_wq_size(&section, &queue, &number), EOK);
    check(SIZE_01 ": the number of the waiting processes",
          (int64_t) number, (int64_t) want);
    check_errors(SIZE_01 ": no error", 0);
}

// The kernel has to refuse the queue. It stays as it is.
static void check_size_refused(void)
{
    size_t number = UNTOUCHED;

    check(SIZE_03 ": EINVAL",
          jet_msection_wq_size(&section, &queue, &number), EINVAL);
    check(SIZE_03 ": no number is stored", (int64_t) number,
          (int64_t) UNTOUCHED);
    check_errors(SIZE_03 ": an illegal request", 1);
}

// The kernel wakes a process, or with is_all all, without an error.
static void check_notify(pok_bool_t is_all)
{
    check(NOTIFY_01 ", " NOTIFY_04 ": EOK",
          jet_msection_wq_notify(&section, &queue, is_all), EOK);
    check_errors(NOTIFY_04 ": no error", 0);
}

// No process waits: the kernel wakes none.
static void check_notify_none(void)
{
    check(NOTIFY_05 ": ESRCH",
          jet_msection_wq_notify(&section, &queue, TRUE), ESRCH);
    check_errors(NOTIFY_05 ": no error", 0);
}

static void check_notify_refused(pok_bool_t is_all)
{
    check(NOTIFY_03 ": EINVAL",
          jet_msection_wq_notify(&section, &queue, is_all), EINVAL);
    check_errors(NOTIFY_03 ": an illegal request", 1);
}

/*
	Checks what msection_wait() has returned to A, B and C (NOT_BACK while
	it hasn't).
*/
static void check_results(int32_t a, int32_t b, int32_t c)
{
    check("the wait of A", result[A], a);
    check("the wait of B", result[B], b);
    check("the wait of C", result[C], c);
}

/*
	Starts A, B and C: they wait in the queue, in this order, when it
	returns. DRIVER then owns the section.
*/
static void fill_queue(void)
{
    RETURN_CODE_TYPE ret;
    int32_t i;

    msection_wq_init(&queue);
    for (i = 0; i < WAITERS; i++) {
        START(waiter_pid[i], &ret);
        check_service("START()", ret);
    }
    msection_enter(&section);
}

/*
	Leaves the section. The processes whose wait has ended go on, and finish
	before DRIVER runs again.
*/
static void leave(void)
{
    msection_leave(&section);
}

// Wakes the processes that still wait, without the queue, and leaves.
static void wake_and_leave(void)
{
    int32_t i;

    for (i = 0; i < WAITERS; i++) {
        (void) msection_notify(&section, waiter[i]);
    }
    leave();
}

/*
	Ends the wait of a process and leaves it in the queue. DRIVER owns the
	section, so the process can't go on yet.
*/
static void end_wait(int32_t i)
{
    check("the wait is ended", msection_notify(&section, waiter[i]), EOK);
}

// A correct queue: all its processes wait.
static void correct_queue(void)
{
    subject = "three processes wait";
    fill_queue();
    check_size(3);
    check_links("ABC", "CBA");

    subject = "one of three is woken";
    check_notify(FALSE);
    check(NOTIFY_01 ": the first process is woken", (int64_t) queue.first,
          (int64_t) waiter[A]);
    msection_wq_del(&queue, waiter[A]);
    check_size(2);
    check_links("BC", "CB");

    subject = "the other two are woken";
    check_notify(TRUE);
    msection_wq_del(&queue, waiter[B]);
    msection_wq_del(&queue, waiter[C]);
    check_links("", "");
    check_results(NOT_BACK, NOT_BACK, NOT_BACK);

    subject = "an empty queue";
    check_size(0);
    check_notify_none();
    leave();
    check_results(EOK, EOK, EOK);
}

// Processes in the queue whose wait has ended: the kernel removes them.
static void ended_waits(void)
{
    subject = "the waits of B and C have ended";
    fill_queue();
    end_wait(B);
    end_wait(C);
    check_links("ABC", "CBA");
    check_size(1);
    check_links("A", "A");
    leave();
    check_results(NOT_BACK, EOK, EOK);
    check_links("A", "A");
    msection_enter(&section);
    check_notify(FALSE);
    msection_wq_del(&queue, waiter[A]);
    leave();
    check_results(EOK, EOK, EOK);

    subject = "the waits of A and C have ended";
    fill_queue();
    end_wait(A);
    end_wait(C);
    check_notify(FALSE);
    check_links("BC", "CB");
    msection_wq_del(&queue, waiter[B]);
    check_notify_none();
    check_links("", "");
    leave();
    check_results(EOK, EOK, EOK);
}

// Ends the wait of a process, which then removes itself from the queue.
static void end_wait_and_leave(int32_t i)
{
    msection_enter(&section);
    end_wait(i);
    leave();
}

// The processes remove themselves, at each place of the queue.
static void own_removals(void)
{
    subject = "A, the first process, removes itself";
    fill_queue();
    leave();
    end_wait_and_leave(A);
    check_links("BC", "CB");
    subject = "C, the last process, removes itself";
    end_wait_and_leave(C);
    check_links("B", "B");
    subject = "B, the only process, removes itself";
    end_wait_and_leave(B);
    check_links("", "");
    check_results(EOK, EOK, EOK);

    subject = "B, between A and C, removes itself";
    fill_queue();
    leave();
    end_wait_and_leave(B);
    check_links("AC", "CA");

    subject = "A removes itself after the kernel";
    msection_enter(&section);
    end_wait(A);
    check_size(1);
    leave();
    check_results(EOK, EOK, NOT_BACK);
    check_links("C", "C");
    msection_enter(&section);
    check_size(1);
    check_notify(FALSE);
    leave();
    check_results(EOK, EOK, EOK);
    check_links("", "");
}

// Gives the queue a wrong link and checks that its size is refused.
static void size_with_next(const char *what, int32_t i, pok_thread_id_t next)
{
    pok_thread_id_t correct = kshd.tshd[waiter[i]].wq_next;

    subject = what;
    kshd.tshd[waiter[i]].wq_next = next;
    check_size_refused();
    kshd.tshd[waiter[i]].wq_next = correct;
}

// The number of the processes of queues that a faulty partition has linked.
static void size_of_faulty_queues(void)
{
    subject = "faulty queues";
    fill_queue();

    size_with_next("a loop of the first process", A, waiter[A]);
    size_with_next("a loop of the last process", C, waiter[C]);
    size_with_next("a loop of the last two processes", C, waiter[B]);
    kshd.tshd[waiter[A]].wq_prev = waiter[C];
    size_with_next("a loop of all processes", C, waiter[A]);
    kshd.tshd[waiter[A]].wq_prev = JET_THREAD_ID_NONE;

    size_with_next("a process that isn't created", B, NOT_CREATED);
    size_with_next("the main process in the queue", B, MAIN_THREAD);
    size_with_next("the caller in the queue", C, kshd.current_thread_id);
    subject = "the first process isn't created";
    queue.first = NOT_CREATED;
    check_size_refused();
    queue.first = waiter[A];

    subject = "the queue is correct again";
    check_size(3);
    check_links("ABC", "CBA");
    check_notify(TRUE);
    leave();
    check_results(EOK, EOK, EOK);
}

// Wakes the processes of queues that a faulty partition has linked.
static void notify_faulty_queues(void)
{
    subject = "wakes one: the first process isn't created";
    fill_queue();
    queue.first = NOT_CREATED;
    check_notify_refused(FALSE);
    queue.first = waiter[A];
    check_size(3);

    subject = "wakes all: the second process isn't created";
    kshd.tshd[waiter[A]].wq_next = NOT_CREATED;
    check_notify_refused(TRUE);
    kshd.tshd[waiter[A]].wq_next = waiter[B];
    check_size(2);

    subject = "wakes all: the main process in the queue";
    kshd.tshd[waiter[B]].wq_next = MAIN_THREAD;
    check_notify_refused(TRUE);
    kshd.tshd[waiter[B]].wq_next = waiter[C];
    check_size(1);
    check_links("C", "C");

    subject = "wakes one: a loop of this process";
    kshd.tshd[waiter[C]].wq_next = waiter[C];
    check_notify(FALSE);
    leave();
    check_results(EOK, EOK, EOK);
}

/*
	The kernel looks at 6 processes, as many as the partition has created,
	and refuses a queue that then goes on. Only a loop leads to so many. The
	walks of these four queues would end by themselves, after 6 or after 7
	processes: the kernel removes a process that no longer waits, or that it
	has woken, when it comes to it again. The names say which processes it
	comes to.
*/
static void longest_walks(void)
{
    size_t number = UNTOUCHED;

    subject = "counts A, B, C, A, B, C";
    fill_queue();
    end_wait(C);
    kshd.tshd[waiter[C]].wq_prev = JET_THREAD_ID_NONE;
    kshd.tshd[waiter[C]].wq_next = waiter[A];
    check(SIZE_03 ": 6 processes aren't too many",
          jet_msection_wq_size(&section, &queue, &number), EOK);
    check_errors(SIZE_03 ": no error", 0);
    wake_and_leave();
    check_results(EOK, EOK, EOK);

    subject = "counts A, B, C, A, B, A, B";
    fill_queue();
    end_wait(B);
    end_wait(C);
    kshd.tshd[waiter[B]].wq_prev = waiter[B];
    kshd.tshd[waiter[C]].wq_next = waiter[A];
    check_size_refused();
    wake_and_leave();
    check_results(EOK, EOK, EOK);

    subject = "wakes A, B, C, B, C, B";
    fill_queue();
    kshd.tshd[waiter[C]].wq_next = waiter[B];
    check(NOTIFY_03 ": 6 processes aren't too many",
          jet_msection_wq_notify(&section, &queue, TRUE), EOK);
    check_errors(NOTIFY_03 ": no error", 0);
    leave();
    check_results(EOK, EOK, EOK);

    subject = "wakes A, B, C, A, B, C, A";
    fill_queue();
    kshd.tshd[waiter[C]].wq_next = waiter[A];
    check_notify_refused(TRUE);
    leave();
    check_results(EOK, EOK, EOK);
}

/*
	A process whose wait has ended is removed from the queue only if its
	neighbours are created processes.
*/
static void faulty_neighbours(void)
{
    subject = "the process before the removed one isn't created";
    fill_queue();
    end_wait(A);
    end_wait(B);
    end_wait(C);
    kshd.tshd[waiter[A]].wq_prev = NOT_CREATED;
    check_size_refused();
    check_notify_refused(TRUE);
    kshd.tshd[waiter[A]].wq_prev = JET_THREAD_ID_NONE;

    size_with_next("the process after the removed one isn't created", A,
                   NOT_CREATED);

    subject = "no process of the queue waits any more";
    check_links("ABC", "CBA");
    check_size(0);
    check_links("", "");
    leave();
    check_results(EOK, EOK, EOK);
}

// Arguments that the kernel refuses before it looks at the queue.
static void bad_arguments(void)
{
    size_t number = UNTOUCHED;

    msection_wq_init(&queue);
    subject = "the caller doesn't own the section";
    check_size_refused();
    check_notify_refused(TRUE);

    msection_enter(&section);
    subject = "a section that isn't in the memory of the partition";
    check(SIZE_02 ": EFAULT",
          jet_msection_wq_size(NULL, &queue, &number), EFAULT);
    check_errors(SIZE_02 ": an illegal request", 1);
    check(NOTIFY_02 ": EFAULT",
          jet_msection_wq_notify(NULL, &queue, TRUE), EFAULT);
    check_errors(NOTIFY_02 ": an illegal request", 1);

    subject = "a queue that isn't in the memory of the partition";
    check(SIZE_02 ": EFAULT",
          jet_msection_wq_size(&section, NULL, &number), EFAULT);
    check_errors(SIZE_02 ": an illegal request", 1);
    check(NOTIFY_02 ": EFAULT",
          jet_msection_wq_notify(&section, NULL, TRUE), EFAULT);
    check_errors(NOTIFY_02 ": an illegal request", 1);

    subject = "a result that isn't in the memory of the partition";
    check(SIZE_02 ": EFAULT",
          jet_msection_wq_size(&section, &queue, NULL), EFAULT);
    check_errors(SIZE_02 ": an illegal request", 1);
    msection_leave(&section);
}

// Returns the time of a clock in nanoseconds.
static int64_t time_of(clockid_t clk_id)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(clk_id, &value);
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

// Waits in the section until a time. DRIVER owns the section.
static int32_t wait_until(clockid_t clk_id, int64_t limit)
{
    const pok_time_t kernel_limit = limit;

    return jet_msection_wait_until(&section, clk_id, &kernel_limit);
}

// A time that is over: DRIVER keeps the section all the time.
static void check_over(clockid_t clk_id, int64_t limit)
{
    const int64_t begin = time_of(CLOCK_MONOTONIC);

    check(UNTIL "11: ETIMEDOUT", wait_until(clk_id, limit), ETIMEDOUT);
    check(UNTIL "11: at once",
          (time_of(CLOCK_MONOTONIC) - begin) < MILLISECOND, true);
    check(UNTIL "11: the section is still owned", (int64_t) section.owner,
          (int64_t) kshd.current_thread_id);
}

// Several times of a clock, in the windows of P1 and of P2.
static void check_times(clockid_t clk_id)
{
    int32_t correct = 0;

    for (int32_t i = 1; i <= TIMES; i++) {
        const int64_t limit = time_of(clk_id) + (i * TIME_STEP);

        if (wait_until(clk_id, limit) == ETIMEDOUT) {
            const int64_t late = time_of(clk_id) - limit;

            (void) printf("     %lld us too late\n",
                          (long long) (late / (MILLISECOND / 1000)));
            if ((late >= 0) && (late < (P2_WINDOW + MILLISECOND))) {
                correct++;
            }
        }
    }
    check(UNTIL "10: the wait has ended at each time", correct, TIMES);
    check(UNTIL "05: the section is owned again", (int64_t) section.owner,
          (int64_t) kshd.current_thread_id);
}

// A waits until a time that is far away, and DRIVER wakes it.
static void check_woken(clockid_t clk_id, pok_time_t limit)
{
    RETURN_CODE_TYPE ret;

    role = ROLE_UNTIL;
    until_clock = clk_id;
    until_time = limit;
    START(waiter_pid[A], &ret);
    check_service("START() of A", ret);
    check("A waits", result[A], NOT_BACK);
    end_wait_and_leave(A);
    check(UNTIL "09: a notification", result[A], EOK);
}

/*
	A starts B in the section. B has a higher priority and stops A, but A
	runs until it leaves the section. It may not wait there any more.
*/
static void check_stopped(int32_t new_role, const char *name)
{
    RETURN_CODE_TYPE ret;

    role = new_role;
    until_time = INFINITE_TIME_VALUE;
    result[A] = NOT_BACK;
    START(waiter_pid[A], &ret);
    check_service("START() of A", ret);
    check(name, result[A], ECANCELED);
}

// The wait until a time of a clock.
static void waits_until(void)
{
    static msection_t other;
    pok_time_t far_away;
    LOCK_LEVEL_TYPE level;
    RETURN_CODE_TYPE ret;

    msection_init(&other);
    subject = "bad arguments";
    check(UNTIL "03: no time",
          jet_msection_wait_until(&section, CLOCK_MONOTONIC, NULL), EFAULT);
    check("HLRQ_THREAD_JET_MSECTION_WAIT_04: no time-out",
          jet_msection_wait(&section, NULL), EFAULT);
    check(UNTIL "04: no clock", wait_until(WRONG_CLOCK, 0), EINVAL);
    check_errors(UNTIL "04: no illegal request", 0);
    far_away = time_of(CLOCK_MONOTONIC) + SECOND;
    check(UNTIL "07: no section",
          jet_msection_wait_until(NULL, CLOCK_MONOTONIC, &far_away), EFAULT);
    check_errors(UNTIL "07: an illegal request", 1);
    check(UNTIL "08: the caller doesn't own the section",
          wait_until(CLOCK_MONOTONIC, far_away), EINVAL);
    check_errors(UNTIL "08: an illegal request", 1);
    msection_enter(&section);
    msection_enter(&other);
    check(UNTIL "08: the caller owns another section, too",
          wait_until(CLOCK_MONOTONIC, far_away), EINVAL);
    check_errors(UNTIL "08: an illegal request", 1);
    msection_leave(&other);

    LOCK_PREEMPTION(&level, &ret);
    check_service("LOCK_PREEMPTION()", ret);
    check(UNTIL "06: the preemption is locked",
          wait_until(CLOCK_MONOTONIC, far_away), EDEADLK);
    UNLOCK_PREEMPTION(&level, &ret);
    check_service("UNLOCK_PREEMPTION()", ret);

    subject = "times that are over";
    check_over(CLOCK_MONOTONIC, 0);
    check_over(CLOCK_MONOTONIC, time_of(CLOCK_MONOTONIC));
    check_over(CLOCK_REALTIME, time_of(CLOCK_REALTIME));
    // The module has started later than this.
    check_over(CLOCK_REALTIME, SECOND);

    subject = "times to come, CLOCK_MONOTONIC";
    check_times(CLOCK_MONOTONIC);
    subject = "times to come, CLOCK_REALTIME";
    check_times(CLOCK_REALTIME);
    msection_leave(&section);

    subject = "a time that is far away, CLOCK_MONOTONIC";
    check_woken(CLOCK_MONOTONIC, time_of(CLOCK_MONOTONIC) + (SECOND * SECOND));
    subject = "a time that is far away, CLOCK_REALTIME";
    check_woken(CLOCK_REALTIME, time_of(CLOCK_REALTIME) + (SECOND * SECOND));
    subject = "no time, CLOCK_REALTIME";
    check_woken(CLOCK_REALTIME, INFINITE_TIME_VALUE);

    subject = "a process that is being stopped";
    check_stopped(ROLE_STOPPED, UNTIL "13: ECANCELED");
    check_stopped(ROLE_STOPPED_TIMEOUT,
                  "HLRQ_THREAD_JET_MSECTION_WAIT_10: ECANCELED");

    subject = "a process that is stopped while it waits";
    role = ROLE_UNTIL;
    START(waiter_pid[A], &ret);
    check_service("START() of A", ret);
    STOP(waiter_pid[A], &ret);
    check_service("STOP() of A", ret);
    check(UNTIL "12: ECANCELED", result[A], ECANCELED);
    role = ROLE_QUEUE;
}

static void driver(void)
{
    correct_queue();
    ended_waits();
    own_removals();
    bad_arguments();
    size_of_faulty_queues();
    notify_faulty_queues();
    longest_walks();
    faulty_neighbours();
    waits_until();

    subject = "the whole test";
    check("errors of another kind or process", other_errors, 0);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

// Waits once in the queue of the section.
static void wait_in_queue(int32_t i)
{
    waiter[i] = kshd.current_thread_id;
    result[i] = NOT_BACK;
    msection_enter(&section);
    msection_wq_add(&queue, JET_THREAD_ID_NONE);
    result[i] = msection_wait(&section, INFINITE_TIME_VALUE);
    msection_wq_del(&queue, waiter[i]);
    msection_leave(&section);
    STOP_SELF();
}

// Waits once without the queue, until a time.
static void wait_for_time(void)
{
    pok_time_t timeout = INFINITE_TIME_VALUE;
    RETURN_CODE_TYPE ret;

    waiter[A] = kshd.current_thread_id;
    result[A] = NOT_BACK;
    if (role != ROLE_UNTIL) {
        // So that B runs as soon as it is started.
        SET_PRIORITY(waiter_pid[A], STOPPED_PRIORITY, &ret);
    }
    msection_enter(&section);
    if (role != ROLE_UNTIL) {
        START(waiter_pid[B], &ret);
    }
    if (role == ROLE_STOPPED_TIMEOUT) {
        result[A] = jet_msection_wait(&section, &timeout);
    } else {
        result[A] = jet_msection_wait_until(&section, until_clock,
                                            &until_time);
    }
    msection_leave(&section);
    STOP_SELF();
}

static void waiter_a(void)
{
    if (role == ROLE_QUEUE) {
        wait_in_queue(A);
    } else {
        wait_for_time();
    }
}

static void waiter_b(void)
{
    RETURN_CODE_TYPE ret;

    if (role == ROLE_QUEUE) {
        wait_in_queue(B);
    } else {
        STOP(waiter_pid[A], &ret);
        STOP_SELF();
    }
}

static void waiter_c(void)
{
    wait_in_queue(C);
}

/*
	Counts the errors. DRIVER goes on after it, with the result of its call.
*/
static void error_handler(void)
{
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    for (;;) {
        GET_ERROR_STATUS(&status, &ret);
        if (ret != NO_ERROR) {
            break;
        }
        if ((status.ERROR_CODE == ILLEGAL_REQUEST)
            && (status.FAILED_PROCESS_ID == driver_pid)) {
            illegal_requests++;
        } else {
            other_errors++;
        }
    }
    STOP_SELF();
}

static PROCESS_ID_TYPE create_process(const char *name, void (*entry)(void),
                                      PRIORITY_TYPE priority)
{
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = priority,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) entry,
    };

    (void) snprintf(attrs.NAME, sizeof(attrs.NAME), "%s", name);
    CREATE_PROCESS(&attrs, &pid, &ret);
    check_service("CREATE_PROCESS()", ret);
    return pid;
}

void main(void)
{
    RETURN_CODE_TYPE ret;

    subject = "initialization";
    msection_init(&section);
    msection_wq_init(&queue);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_service("CREATE_ERROR_HANDLER()", ret);
    waiter_pid[A] = create_process("A", waiter_a, WAITER_PRIORITY);
    waiter_pid[B] = create_process("B", waiter_b, WAITER_PRIORITY);
    waiter_pid[C] = create_process("C", waiter_c, WAITER_PRIORITY);
    driver_pid = create_process("DRIVER", driver, DRIVER_PRIORITY);
    START(driver_pid, &ret);
    check_service("START()", ret);
    SET_PARTITION_MODE(NORMAL, &ret);
    check_service("SET_PARTITION_MODE()", ret);
    STOP_SELF();
}
