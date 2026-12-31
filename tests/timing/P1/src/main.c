/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-12-31: P1 measures with a load only when
 * P2 has begun to make it.
 */

/*
	Test of the start of the slots, partition P1: measures how late its
	slots start while P2 makes a load.

	The schedule fixes when each slot of P1 begins: one time, base, plus a
	whole number of major frames. SYNC learns base from the kernel: it is a
	periodic process, whose first release is the start of a slot, and its
	deadline is that time plus its time capacity.

	DRIVER then reads the clock without a pause. The first time that it
	reads in a new frame is the real start of the slot, and its distance to
	the start of the frame is how late the slot is. A frame in which it
	never runs is a slot that P1 has lost.

	DRIVER measures with a load only when P2 has begun to make it. That can
	take more than a hundred slots: P2 may still wait for the console, which
	is slow by the clock of the computer, and the time of the system can run
	faster than that clock.

	The time follows the instructions of the system (qemu_options), so the
	host has no influence. The checks are about the time that half of the
	slots keep, and about the slots that are lost. The time of the latest
	slot is only printed: the kernel has short parts with the interrupts
	disabled, and a slot is late if it begins in one of them.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/sampling.h>
#include "../../timing.h"

#define STACK_BYTES 8192
#define SYNC_PRIORITY 20
#define DRIVER_PRIORITY 10

// The slots that are measured with each load.
#define SLOTS 100

// The slots before that, in which P2 gets to work.
#define SLOTS_BEFORE 5

// So many of them have to keep the limit.
#define SLOTS_IN_TIME (SLOTS / 2)

// The time that so many slots keep is printed, too.
#define SLOTS_MOST 90

/*
	How late a slot may start, in ns, without a load of the console and with
	one. It takes 6000 ns if the timer interrupts at the end of the slot
	before, and up to 21000 ns with SANITIZE=1 or COVERAGE=1, which make the
	code of the kernel several times as long. With a tick every 100000 ns,
	half of the slots were up to 52000 ns late on x86_64. (On arm64, all
	were late by the same time, which depends on when the schedule has
	started.)

	The kernel writes its own messages with the interrupts disabled. With
	SANITIZE=1, half of the slots were up to 51000 ns late because of that.
	If the kernel waited for the console meanwhile, most slots would be lost.
*/
#define LIMIT 30000LL
#define LIMIT_CONSOLE 50000LL
#define LIMIT_KERNEL 100000LL

/*
	The period and the time capacity of SYNC: whole frames, and so many that
	it always keeps its deadline.
*/
#define SYNC_PERIOD (100 * FRAME)

#define NS_PER_US 1000LL

// What has been measured with one load.
typedef struct {
    work_e work; // the load
    const char *name;
    int64_t limit; // how late half of the slots may start, in ns
    int64_t late[SLOTS]; // how late each slot has started, in ns
    int32_t lost; // the slots that P1 hasn't had at all
} measurement_t;

static SAMPLING_PORT_ID_TYPE work_port;
static SAMPLING_PORT_ID_TYPE doing_port;
static PROCESS_ID_TYPE driver_pid;

// The start of a slot of P1: all others are whole frames later.
static SYSTEM_TIME_TYPE base;

static int32_t fails;

static void check(const char *name, const char *subject, int64_t got,
                  int64_t limit)
{
    if (got <= limit) {
        (void) printf("TEST %s: %s: PASS\n", subject, name);
    } else {
        (void) printf("TEST %s: %s: FAIL (%lld, at most %lld)\n", subject,
                      name, (long long) got, (long long) limit);
        fails++;
    }
}

static void check_service(const char *name, RETURN_CODE_TYPE ret)
{
    check(name, "P1", (int64_t) ret, (int64_t) NO_ERROR);
}

static SYSTEM_TIME_TYPE now(void)
{
    SYSTEM_TIME_TYPE time = 0;
    RETURN_CODE_TYPE ret;

    GET_TIME(&time, &ret);
    return time;
}

/*
	Waits for the next slot of P1, and returns its first time. frame: the
	number of the frame of the last slot, which becomes that of the new one.
*/
static SYSTEM_TIME_TYPE wait_for_slot(int64_t *frame)
{
    SYSTEM_TIME_TYPE time;

    do {
        time = now();
    } while (((time - base) / FRAME) <= *frame);
    *frame = (time - base) / FRAME;
    return time;
}

static void measure(measurement_t *m)
{
    int64_t frame = (now() - base) / FRAME;
    int32_t n = 0;

    write_work(work_port, m->work);
    while (read_work(doing_port) != m->work) {
        (void) wait_for_slot(&frame);
    }
    for (int32_t i = 0; i < SLOTS_BEFORE; i++) {
        (void) wait_for_slot(&frame);
    }
    while (n < SLOTS) {
        int64_t expected = frame + 1;
        SYSTEM_TIME_TYPE time = wait_for_slot(&frame);

        // The slots that P1 hasn't had are as late as a frame is long.
        while ((expected < frame) && (n < SLOTS)) {
            m->late[n] = FRAME;
            m->lost++;
            n++;
            expected++;
        }
        if (n < SLOTS) {
            m->late[n] = (time - base) % FRAME;
            n++;
        }
    }
    write_work(work_port, WORK_QUIET);
}

// Sorts the times, the shortest first.
static void sort_times(int64_t times[], int32_t n)
{
    for (int32_t i = 1; i < n; i++) {
        int64_t time = times[i];
        int32_t place = i;

        // The longer ones before it move up by one place.
        while ((place > 0) && (times[place - 1] > time)) {
            times[place] = times[place - 1];
            place--;
        }
        times[place] = time;
    }
}

static void report(measurement_t *m)
{
    sort_times(m->late, SLOTS);
    (void) printf("timing: %s: %d slots late by at most (us): %d of them "
                  "%lld, %d %lld, all %lld; %d lost\n", m->name, SLOTS,
                  SLOTS_IN_TIME,
                  (long long) (m->late[SLOTS_IN_TIME - 1] / NS_PER_US),
                  SLOTS_MOST,
                  (long long) (m->late[SLOTS_MOST - 1] / NS_PER_US),
                  (long long) (m->late[SLOTS - 1] / NS_PER_US), (int) m->lost);
    check("half of the slots start in time (ns)", m->name,
          m->late[SLOTS_IN_TIME - 1], m->limit);
    check("no slots are lost", m->name, m->lost, 0);
}

static void driver(void)
{
    // The reports are short: only a console that is still busy makes them wait.
    static measurement_t measurements[] = {
        { .work = WORK_QUIET, .name = "no load", .limit = LIMIT },
        { .work = WORK_MESSAGES, .name = "messages", .limit = LIMIT },
        { .work = WORK_CONSOLE, .name = "console",
          .limit = LIMIT_CONSOLE },
        { .work = WORK_REPORTS, .name = "reports",
          .limit = LIMIT_CONSOLE },
        { .work = WORK_KERNEL, .name = "messages of the kernel",
          .limit = LIMIT_KERNEL }
    };
    const size_t n = sizeof(measurements) / sizeof(measurements[0]);

    for (size_t i = 0U; i < n; i++) {
        measure(&measurements[i]);
    }
    // Only now: what P1 prints would be a load, too.
    for (size_t i = 0U; i < n; i++) {
        report(&measurements[i]);
    }
    write_work(work_port, WORK_END);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

// Its first release is the start of a slot of P1.
static void sync(void)
{
    PROCESS_STATUS_TYPE status = { 0 };
    PROCESS_ID_TYPE pid = 0;
    RETURN_CODE_TYPE ret;

    GET_MY_ID(&pid, &ret);
    GET_PROCESS_STATUS(pid, &status, &ret);
    base = status.DEADLINE_TIME - status.ATTRIBUTES.TIME_CAPACITY;
    START(driver_pid, &ret);
    STOP_SELF();
}

static PROCESS_ID_TYPE create_process(const char *name, void (*entry)(void),
                                      PRIORITY_TYPE priority,
                                      SYSTEM_TIME_TYPE period)
{
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = period,
        .TIME_CAPACITY = period,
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
    static const SAMPLING_PORT_NAME_TYPE work_name = "WORK";
    static const SAMPLING_PORT_NAME_TYPE doing_name = "DOING";
    PROCESS_ID_TYPE sync_pid;
    RETURN_CODE_TYPE ret;

    CREATE_SAMPLING_PORT(work_name, WORK_SIZE, SOURCE, REFRESH, &work_port,
                         &ret);
    check_service("CREATE_SAMPLING_PORT(WORK)", ret);
    CREATE_SAMPLING_PORT(doing_name, WORK_SIZE, DESTINATION, REFRESH,
                         &doing_port, &ret);
    check_service("CREATE_SAMPLING_PORT(DOING)", ret);
    driver_pid = create_process("DRIVER", driver, DRIVER_PRIORITY,
                                INFINITE_TIME_VALUE);
    sync_pid = create_process("SYNC", sync, SYNC_PRIORITY, SYNC_PERIOD);
    START(sync_pid, &ret);
    check_service("START()", ret);
    SET_PARTITION_MODE(NORMAL, &ret);
    STOP_SELF();
}
