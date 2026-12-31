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
 */

/*
	Test of the interrupts for the console, partition P2: sees when the
	timer interrupts its slots to send the text of P1.

	WATCHER reads the clock without a pause. When something interrupts it, a
	larger step comes between two readings, and when P1 has run, one that is
	as long as a slot. P2 has slots of three durations. While the console
	has text, the timer has to interrupt each of them: every 4 ms, but in
	the middle of a slot that is shorter than 8 ms. So a text is always sent
	on, however short the slots are, and no slot starts later because of it.
	When the text is out, nothing interrupts any more.

	WATCHER prints what it has seen only at the end: whatever a partition
	writes also sends some of the text.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/sampling.h>
#include "../../console.h"

#define STACK_BYTES 8192
#define WATCHER_PRIORITY 10

#define NS_PER_US 1000LL
#define NS_PER_MS 1000000LL

// A step of the clock as long as this: P1 has run, whose slots last 1 ms.
#define STEP_SLOT (900 * NS_PER_US)

// So many readings show how long a step of the clock is.
#define READINGS 100

/*
	How exact the times are, with SANITIZE=1 and COVERAGE=1, too: a slot of
	P2 begins some us before WATCHER reads the clock.
*/
#define TOLERANCE (200 * NS_PER_US)

// More interrupts than a slot has to have.
#define MOST_INTERRUPTS 3

// The slots of P2 in a major frame, and the interrupts of all slots in it.
#define SLOTS_PER_FRAME 3
#define INTERRUPTS_PER_FRAME 7U

// So many slots without an interrupt show that the text is out.
#define QUIET_SLOTS SLOTS_PER_FRAME

/*
	How many major frames the text takes at least. The console gets at most
	16 characters at each interrupt (CONS_SEND_SIZE), and as many for each
	256 characters that P1 writes (CONS_WRITE_SIZE).
*/
#define SEND_SIZE 16U
#define WRITE_SIZE 256U
#define SENT_BY_P1 (((TEXT_SIZE + WRITE_SIZE - 1U) / WRITE_SIZE) * SEND_SIZE)
#define FRAMES_LEAST ((int32_t) ((TEXT_SIZE - SENT_BY_P1) \
                                 / (INTERRUPTS_PER_FRAME * SEND_SIZE)))

/*
	How many it takes at most. A line has 65 characters on the console, with
	its carriage return, so that it needs 5 interrupts. On x86_64, no other
	line begins in the last one if the screen scrolls.
*/
#define SENDS_PER_LINE 5U
#define FRAMES_MOST \
    ((int32_t) ((LINES * SENDS_PER_LINE) / INTERRUPTS_PER_FRAME) + 1)

// The slots that WATCHER watches: some more than the text can take.
#define SLOTS ((FRAMES_MOST * SLOTS_PER_FRAME) + (2 * QUIET_SLOTS))

// What WATCHER has seen in a slot, or what it has to see.
typedef struct {
    int64_t duration; // of the slot, in ns
    int32_t interrupts; // how many there were
    int64_t times[MOST_INTERRUPTS]; // when, in ns after the start of the slot
} slot_t;

static SAMPLING_PORT_ID_TYPE step_port;
static int32_t fails;

// A step of the clock as long as this has an interrupt in it, in ns.
static int64_t step_interrupt;

// The first time in the slot that runs, and the last time that was read.
static SYSTEM_TIME_TYPE slot_start;
static SYSTEM_TIME_TYPE last_time;

static void check(const char *name, bool is_right)
{
    if (is_right) {
        (void) printf("TEST P2: %s: PASS\n", name);
    } else {
        (void) printf("TEST P2: %s: FAIL\n", name);
        fails++;
    }
}

static void check_service(const char *name, RETURN_CODE_TYPE ret)
{
    check(name, ret == NO_ERROR);
}

static SYSTEM_TIME_TYPE now(void)
{
    SYSTEM_TIME_TYPE time = 0;
    RETURN_CODE_TYPE ret;

    GET_TIME(&time, &ret);
    return time;
}

static void write_step(step_e step)
{
    int32_t content = (int32_t) step;
    RETURN_CODE_TYPE ret;

    WRITE_SAMPLING_MESSAGE(step_port, (MESSAGE_ADDR_TYPE) &content, STEP_SIZE,
                           &ret);
}

/*
	Measures the steps of the clock, 2 to 3 us, or 5 us with SANITIZE=1. The
	shortest one has no interrupt in it, and the others without one are less
	than 10 % longer. With the shortest interrupt, one that finds no text, a
	step is 1.8 times as long: the limit is between them.
*/
static void measure_steps(void)
{
    SYSTEM_TIME_TYPE before = now();
    int64_t shortest = STEP_SLOT;

    for (int32_t i = 0; i < READINGS; i++) {
        SYSTEM_TIME_TYPE time = now();

        if ((time - before) < shortest) {
            shortest = time - before;
        }
        before = time;
    }
    step_interrupt = shortest + (shortest / 2);
}

// Watches the slot that runs, until the next one of P2 has begun.
static void watch_slot(slot_t *slot)
{
    bool is_over = false;

    slot->interrupts = 0;
    while (!is_over) {
        SYSTEM_TIME_TYPE time = now();
        int64_t step = time - last_time;

        if (step >= STEP_SLOT) {
            slot->duration = last_time - slot_start;
            slot_start = time;
            is_over = true;
        } else if ((step >= step_interrupt)
                   && (slot->interrupts < MOST_INTERRUPTS)) {
            slot->times[slot->interrupts] = last_time - slot_start;
            slot->interrupts++;
        } else {
            // Nothing has interrupted WATCHER.
        }
        last_time = time;
    }
}

/*
	Waits until the console has sent everything that was written before.
	Returns whether the interrupts have ended then.
*/
static bool wait_until_quiet(void)
{
    int32_t quiet = 0;

    slot_start = now();
    last_time = slot_start;
    for (int32_t i = 0; (i < SLOTS) && (quiet < QUIET_SLOTS); i++) {
        slot_t slot;

        watch_slot(&slot);
        if (slot.interrupts == 0) {
            quiet++;
        } else {
            quiet = 0;
        }
    }
    return quiet == QUIET_SLOTS;
}

static bool is_near(int64_t time, int64_t expected_time)
{
    return (time > (expected_time - TOLERANCE))
        && (time < (expected_time + TOLERANCE));
}

// Whether a slot has had exactly the interrupts that it has to have.
static bool is_as_expected(const slot_t *slot, const slot_t *want)
{
    bool is_right = slot->interrupts == want->interrupts;

    for (int32_t i = 0; is_right && (i < want->interrupts); i++) {
        is_right = is_near(slot->times[i], want->times[i]);
    }
    return is_right;
}

/*
	Checks the slots of one duration, from the number first to the one
	before the number last, in which the text ends: that one can have an
	interrupt less.
*/
static void check_slots(const slot_t slots[], int32_t first, int32_t last,
                        const slot_t *want)
{
    int32_t seen = 0;
    int32_t right = 0;
    char name[64];

    for (int32_t i = first; i < last; i++) {
        if (is_near(slots[i].duration, want->duration)) {
            seen++;
            if (is_as_expected(&slots[i], want)) {
                right++;
            }
        }
    }
    (void) printf("console: %d of %d slots of %d ms are interrupted in time\n",
                  (int) right, (int) seen,
                  (int) (want->duration / NS_PER_MS));
    (void) snprintf(name, sizeof(name), "the interrupts in a slot of %d ms",
                    (int) (want->duration / NS_PER_MS));
    check(name, (seen >= (FRAMES_LEAST - 1)) && (right == seen));
}

static void report(const slot_t slots[], bool is_quiet)
{
    // While the console has text: the slots of P2, as in config.xml.
    static const slot_t expected[SLOTS_PER_FRAME] = {
        { .duration = NS_PER_MS, .interrupts = 1,
          .times = { 500 * NS_PER_US, 0, 0 } },
        { .duration = 4 * NS_PER_MS, .interrupts = 1,
          .times = { 2 * NS_PER_MS, 0, 0 } },
        { .duration = 10 * NS_PER_MS, .interrupts = 2,
          .times = { 4 * NS_PER_MS, 8 * NS_PER_MS, 0 } }
    };
    int32_t first = SLOTS;
    int32_t last = -1;

    for (int32_t i = 0; i < SLOTS; i++) {
        if (slots[i].interrupts > 0) {
            if (first == SLOTS) {
                first = i;
            }
            last = i;
        }
    }
    for (int32_t i = 0; i < SLOTS_PER_FRAME; i++) {
        check_slots(slots, first, last, &expected[i]);
    }
    (void) printf("console: the text is sent in %d slots\n",
                  (int) (last - first + 1));
    check("the text is sent in time",
          (last - first) < (FRAMES_MOST * SLOTS_PER_FRAME));
    check("no interrupts before the text", is_quiet);
    check("no interrupts after the text",
          (last >= 0) && ((last + QUIET_SLOTS) < SLOTS));
}

static void watcher(void)
{
    static slot_t slots[SLOTS];
    bool is_quiet;

    measure_steps();
    is_quiet = wait_until_quiet();
    write_step(STEP_WRITE);
    last_time = now();
    for (int32_t i = 0; i < SLOTS; i++) {
        watch_slot(&slots[i]);
    }
    report(slots, is_quiet);
    write_step(STEP_END);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    (void) fflush(stdout);
    STOP_SELF();
}

void main(void)
{
    static const SAMPLING_PORT_NAME_TYPE step_name = "STEP";
    PROCESS_ID_TYPE pid = 0;
    RETURN_CODE_TYPE ret;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .NAME = "WATCHER",
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = WATCHER_PRIORITY,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) watcher,
    };

    CREATE_SAMPLING_PORT(step_name, STEP_SIZE, SOURCE, REFRESH, &step_port,
                         &ret);
    check_service("CREATE_SAMPLING_PORT(STEP)", ret);
    CREATE_PROCESS(&attrs, &pid, &ret);
    check_service("CREATE_PROCESS()", ret);
    START(pid, &ret);
    check_service("START()", ret);
    (void) fflush(stdout);
    SET_PARTITION_MODE(NORMAL, &ret);
    STOP_SELF();
}
