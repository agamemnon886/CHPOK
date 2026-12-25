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
*/

/*
	Test of the wait queues of critical sections, partition P2: the services
	of ARINC 653 whose processes wait in such a queue, which are those of
	semaphores, buffers, blackboards, events and mutexes.

	A process whose time-out has ended stays in the queue until it runs again
	and takes itself out. If another process asks for the status of the
	object before that, the kernel has already taken it out. The processes
	that still wait have to stay in the queue all the same: the status counts
	them, and the object releases them.

	For each object, the processes A and B wait for it, A with a time-out and
	B without one. DRIVER has a higher priority, so that A can't run at the
	end of its time-out before DRIVER waits: DRIVER asks for the status in
	the meantime. Only then A runs, and B is released.

	The last line is "P2 DONE: <n> failure(s)" (see tests/README).
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/blackboard.h>
#include <arinc653/buffer.h>
#include <arinc653/event.h>
#include <arinc653/mutex.h>
#include <arinc653/semaphore.h>

// SYSTEM_TIME_TYPE is in nanoseconds.
#define MS 1000000LL

// The time-out of A.
#define TIME_OUT (20 * MS)

// The most waits of 1 ms for another process to come to a state.
#define MAX_WAITS 200

#define STACK_BYTES 8192
#define WAITER_PRIORITY 20
#define DRIVER_PRIORITY 30

#define MESSAGE_BYTES 4

// What a process waits for.
typedef enum {
    SEMAPHORE,          // that it is signaled
    EMPTY_BUFFER,       // a message
    FULL_BUFFER,        // room for a message
    BLACKBOARD,         // a message
    EVENT,              // that it is set
    MUTEX               // that DRIVER releases it
} object_e;

static SEMAPHORE_ID_TYPE semaphore;
static BUFFER_ID_TYPE empty_buffer;
static BUFFER_ID_TYPE full_buffer;
static BLACKBOARD_ID_TYPE blackboard;
static EVENT_ID_TYPE event;
static MUTEX_ID_TYPE mutex;

static PROCESS_ID_TYPE pid_a;
static PROCESS_ID_TYPE pid_b;

// What A and B wait for, and how their waits have ended.
static volatile object_e object;
static volatile RETURN_CODE_TYPE result_a;
static volatile RETURN_CODE_TYPE result_b;

static const APEX_BYTE message[MESSAGE_BYTES] = "abc";

// What the next checks are about.
static const char *subject = "";
static int32_t fails;

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST P2 %s: %s: PASS\n", subject, name);
    } else {
        (void) printf("TEST P2 %s: %s: FAIL (got %lld, want %lld)\n", subject,
                      name, (long long) got, (long long) want);
        fails++;
    }
}

// Checks that a service has succeeded.
static void check_service(const char *name, RETURN_CODE_TYPE ret)
{
    check(name, (int64_t) ret, (int64_t) NO_ERROR);
}

// Waits for the object of the test, and returns the result of the service.
static RETURN_CODE_TYPE wait_for_object(SYSTEM_TIME_TYPE time_out)
{
    APEX_BYTE received[MESSAGE_BYTES];
    MESSAGE_SIZE_TYPE length;
    RETURN_CODE_TYPE ret = NO_ACTION;

    switch (object) {
    case SEMAPHORE:
        WAIT_SEMAPHORE(semaphore, time_out, &ret);
        break;
    case EMPTY_BUFFER:
        RECEIVE_BUFFER(empty_buffer, time_out, received, &length, &ret);
        break;
    case FULL_BUFFER:
        SEND_BUFFER(full_buffer, message, MESSAGE_BYTES, time_out, &ret);
        break;
    case BLACKBOARD:
        READ_BLACKBOARD(blackboard, time_out, received, &length, &ret);
        break;
    case EVENT:
        WAIT_EVENT(event, time_out, &ret);
        break;
    case MUTEX:
        ACQUIRE_MUTEX(mutex, time_out, &ret);
        break;
    default:
        // There is no other object.
        break;
    }
    return ret;
}

// Asks for the status of the object: how many processes wait for it?
static int64_t waiting_processes(void)
{
    SEMAPHORE_STATUS_TYPE semaphore_status;
    BUFFER_STATUS_TYPE buffer_status;
    BLACKBOARD_STATUS_TYPE blackboard_status;
    EVENT_STATUS_TYPE event_status;
    MUTEX_STATUS_TYPE mutex_status;
    RETURN_CODE_TYPE ret = NO_ACTION;
    int64_t number = -1;

    switch (object) {
    case SEMAPHORE:
        GET_SEMAPHORE_STATUS(semaphore, &semaphore_status, &ret);
        number = (int64_t) semaphore_status.WAITING_PROCESSES;
        break;
    case EMPTY_BUFFER:
        GET_BUFFER_STATUS(empty_buffer, &buffer_status, &ret);
        number = (int64_t) buffer_status.WAITING_PROCESSES;
        break;
    case FULL_BUFFER:
        GET_BUFFER_STATUS(full_buffer, &buffer_status, &ret);
        number = (int64_t) buffer_status.WAITING_PROCESSES;
        break;
    case BLACKBOARD:
        GET_BLACKBOARD_STATUS(blackboard, &blackboard_status, &ret);
        number = (int64_t) blackboard_status.WAITING_PROCESSES;
        break;
    case EVENT:
        GET_EVENT_STATUS(event, &event_status, &ret);
        number = (int64_t) event_status.WAITING_PROCESSES;
        break;
    case MUTEX:
        GET_MUTEX_STATUS(mutex, &mutex_status, &ret);
        number = (int64_t) mutex_status.WAITING_PROCESSES;
        break;
    default:
        // There is no other object.
        break;
    }
    check_service("the status", ret);
    return number;
}

// Does what the first of the waiting processes waits for.
static void release_object(void)
{
    APEX_BYTE received[MESSAGE_BYTES];
    MESSAGE_SIZE_TYPE length;
    RETURN_CODE_TYPE ret = NO_ACTION;

    switch (object) {
    case SEMAPHORE:
        SIGNAL_SEMAPHORE(semaphore, &ret);
        break;
    case EMPTY_BUFFER:
        SEND_BUFFER(empty_buffer, message, MESSAGE_BYTES, 0, &ret);
        break;
    case FULL_BUFFER:
        RECEIVE_BUFFER(full_buffer, 0, received, &length, &ret);
        break;
    case BLACKBOARD:
        DISPLAY_BLACKBOARD(blackboard, message, MESSAGE_BYTES, &ret);
        break;
    case EVENT:
        SET_EVENT(event, &ret);
        break;
    case MUTEX:
        RELEASE_MUTEX(mutex, &ret);
        break;
    default:
        // There is no other object.
        break;
    }
    check_service("the release", ret);
}

static PROCESS_STATE_TYPE state_of(PROCESS_ID_TYPE pid)
{
    PROCESS_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    GET_PROCESS_STATUS(pid, &status, &ret);
    return status.PROCESS_STATE;
}

/*
	Lets A and B run until this process waits. It is started again if its
	time-out ended before DRIVER saw it wait.
*/
static void start_waiting(const char *name, PROCESS_ID_TYPE pid)
{
    PROCESS_STATE_TYPE state = DORMANT;
    RETURN_CODE_TYPE ret;
    int32_t i;

    for (i = 0; (i < MAX_WAITS) && (state != WAITING); i++) {
        // Without effect, unless the process has stopped.
        START(pid, &ret);
        TIMED_WAIT(MS, &ret);
        state = state_of(pid);
    }
    check(name, (int64_t) state, (int64_t) WAITING);
}

// Lets A and B run until this process has stopped.
static void await_stop(const char *name, PROCESS_ID_TYPE pid)
{
    PROCESS_STATE_TYPE state = state_of(pid);
    RETURN_CODE_TYPE ret;
    int32_t i;

    for (i = 0; (i < MAX_WAITS) && (state != DORMANT); i++) {
        TIMED_WAIT(MS, &ret);
        state = state_of(pid);
    }
    check(name, (int64_t) state, (int64_t) DORMANT);
}

static void test_object(object_e tested, const char *name)
{
    PROCESS_STATE_TYPE state;
    RETURN_CODE_TYPE ret;

    object = tested;
    subject = name;
    result_a = NO_ACTION;
    result_b = NO_ACTION;
    start_waiting("B waits", pid_b);
    start_waiting("A waits", pid_a);

    // DRIVER doesn't wait here, so A can't run at the end of its time-out.
    do {
        state = state_of(pid_a);
    } while (state == WAITING);
    check("the time-out of A has ended", (int64_t) state, (int64_t) READY);
    check("only B is counted", waiting_processes(), 1);

    await_stop("A has stopped", pid_a);
    check("A: TIMED_OUT", (int64_t) result_a, (int64_t) TIMED_OUT);
    check("B still waits, and is counted", waiting_processes(), 1);
    release_object();
    await_stop("B has stopped", pid_b);
    check_service("B is released", result_b);
    check("nobody waits any more", waiting_processes(), 0);

    // For the next object, also if B hasn't been released.
    STOP(pid_b, &ret);
}

static void driver(void)
{
    RETURN_CODE_TYPE ret;

    test_object(SEMAPHORE, "semaphore");
    test_object(EMPTY_BUFFER, "empty buffer");
    subject = "full buffer";
    SEND_BUFFER(full_buffer, message, MESSAGE_BYTES, 0, &ret);
    check_service("filled", ret);
    test_object(FULL_BUFFER, "full buffer");
    test_object(BLACKBOARD, "blackboard");
    test_object(EVENT, "event");
    subject = "mutex";
    ACQUIRE_MUTEX(mutex, 0, &ret);
    check_service("acquired by DRIVER", ret);
    test_object(MUTEX, "mutex");

    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

static void process_a(void)
{
    result_a = wait_for_object(TIME_OUT);
    STOP_SELF();
}

static void process_b(void)
{
    result_b = wait_for_object(INFINITE_TIME_VALUE);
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
    static const SEMAPHORE_NAME_TYPE semaphore_name = "SEMAPHORE";
    static const BUFFER_NAME_TYPE empty_buffer_name = "EMPTY_BUFFER";
    static const BUFFER_NAME_TYPE full_buffer_name = "FULL_BUFFER";
    static const BLACKBOARD_NAME_TYPE blackboard_name = "BLACKBOARD";
    static const EVENT_NAME_TYPE event_name = "EVENT";
    static const MUTEX_NAME_TYPE mutex_name = "MUTEX";
    PROCESS_ID_TYPE driver_pid;
    RETURN_CODE_TYPE ret;

    subject = "initialization";
    CREATE_SEMAPHORE(semaphore_name, 0, 1, FIFO, &semaphore, &ret);
    check_service("CREATE_SEMAPHORE()", ret);
    CREATE_BUFFER(empty_buffer_name, MESSAGE_BYTES, 1, FIFO, &empty_buffer,
                  &ret);
    check_service("CREATE_BUFFER()", ret);
    CREATE_BUFFER(full_buffer_name, MESSAGE_BYTES, 1, FIFO, &full_buffer,
                  &ret);
    check_service("CREATE_BUFFER()", ret);
    CREATE_BLACKBOARD(blackboard_name, MESSAGE_BYTES, &blackboard, &ret);
    check_service("CREATE_BLACKBOARD()", ret);
    CREATE_EVENT(event_name, &event, &ret);
    check_service("CREATE_EVENT()", ret);
    CREATE_MUTEX(mutex_name, DRIVER_PRIORITY, FIFO, &mutex, &ret);
    check_service("CREATE_MUTEX()", ret);

    pid_a = create_process("A", process_a, WAITER_PRIORITY);
    pid_b = create_process("B", process_b, WAITER_PRIORITY);
    driver_pid = create_process("DRIVER", driver, DRIVER_PRIORITY);
    START(driver_pid, &ret);
    check_service("START()", ret);
    SET_PARTITION_MODE(NORMAL, &ret);
    check_service("SET_PARTITION_MODE()", ret);
    STOP_SELF();
}
