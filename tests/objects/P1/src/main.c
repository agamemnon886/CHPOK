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
	Test of the largest number of objects, partition P1. It creates 256
	buffers, blackboards, semaphores, events and mutexes, as many of each
	kind as a partition may have (MAX_NUMBER_OF_BUFFERS, ...), and tries one
	more of each, which has to be refused.

	The objects and their messages are in the heap of the partition. The
	configuration tool works out its size from the numbers in config.xml
	(misc/scripts/generate). If the heap were too small, objects would be
	missing or share memory. So the process USER first gives each object a
	content of its own, and only then looks at all of them:

	  buffer      two messages with its number
	  blackboard  one message with its number
	  semaphore   its value follows from its number
	  event       every third one is up
	  mutex       its priority follows from its number

	The messages need exactly the memory that config.xml has for them
	(Data_Size): 24 bytes for a buffer, which also keeps the length of each
	message, and 8 for a blackboard.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
	MISRA C:2025 Rule 11.3 deviation (this file): ARINC 653 takes a message
	as an array of bytes.
*/

#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/buffer.h>
#include <arinc653/blackboard.h>
#include <arinc653/semaphore.h>
#include <arinc653/event.h>
#include <arinc653/mutex.h>

// How many objects of each kind the test creates: all that are possible.
#define OBJECTS 256
_Static_assert(MAX_NUMBER_OF_BUFFERS == OBJECTS, "another limit: buffers");
_Static_assert(MAX_NUMBER_OF_BLACKBOARDS == OBJECTS, "... blackboards");
_Static_assert(MAX_NUMBER_OF_SEMAPHORES == OBJECTS, "... semaphores");
_Static_assert(MAX_NUMBER_OF_EVENTS == OBJECTS, "... events");
_Static_assert(MAX_NUMBER_OF_MUTEXES == OBJECTS, "... mutexes");

// How many messages a buffer holds.
#define MESSAGES 2

// The events with a number that this one divides are up.
#define EVENTS_UP 3

// The mutexes have the priority of USER and the next higher ones.
#define USER_PRIORITY 10
#define MUTEX_PRIORITIES 100

// The stack of USER.
#define STACK_BYTES 8192

// A message: the number of its object, and which one it is there.
typedef struct {
    int32_t object;
    int32_t number;
} message_t;

static BUFFER_ID_TYPE buffer[OBJECTS];
static BLACKBOARD_ID_TYPE blackboard[OBJECTS];
static SEMAPHORE_ID_TYPE semaphore[OBJECTS];
static EVENT_ID_TYPE event[OBJECTS];
static MUTEX_ID_TYPE mutex[OBJECTS];

static int32_t fails;

static void check(const char *what, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", what);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", what,
                      (long long) got, (long long) want);
        fails++;
    }
}

static void check_ret(const char *what, RETURN_CODE_TYPE got,
                      RETURN_CODE_TYPE want)
{
    check(what, (int64_t) got, (int64_t) want);
}

// Returns the name of an object. The next call overwrites it.
static const char *name_of(const char *kind, int32_t number)
{
    static NAME_TYPE name;

    (void) snprintf(name, sizeof(name), "%s %d", kind, (int) number);
    return name;
}

/*
	Each of the next five functions creates all objects of a kind, and then
	tries one more.
*/

static void create_buffers(void)
{
    BUFFER_ID_TYPE id = 0;
    RETURN_CODE_TYPE ret;
    int32_t created = 0;
    int32_t i;

    for (i = 0; i < OBJECTS; i++) {
        CREATE_BUFFER(name_of("buffer", i),
                      (MESSAGE_SIZE_TYPE) sizeof(message_t), MESSAGES, FIFO,
                      &buffer[i], &ret);
        if (ret == NO_ERROR) {
            created++;
        }
    }
    check("CREATE_BUFFER() of all buffers", created, OBJECTS);
    CREATE_BUFFER(name_of("buffer", OBJECTS),
                  (MESSAGE_SIZE_TYPE) sizeof(message_t), MESSAGES, FIFO, &id,
                  &ret);
    check_ret("CREATE_BUFFER() of one too many", ret, INVALID_CONFIG);
}

static void create_blackboards(void)
{
    BLACKBOARD_ID_TYPE id = 0;
    RETURN_CODE_TYPE ret;
    int32_t created = 0;
    int32_t i;

    for (i = 0; i < OBJECTS; i++) {
        CREATE_BLACKBOARD(name_of("blackboard", i),
                          (MESSAGE_SIZE_TYPE) sizeof(message_t),
                          &blackboard[i], &ret);
        if (ret == NO_ERROR) {
            created++;
        }
    }
    check("CREATE_BLACKBOARD() of all blackboards", created, OBJECTS);
    CREATE_BLACKBOARD(name_of("blackboard", OBJECTS),
                      (MESSAGE_SIZE_TYPE) sizeof(message_t), &id, &ret);
    check_ret("CREATE_BLACKBOARD() of one too many", ret, INVALID_CONFIG);
}

static void create_semaphores(void)
{
    SEMAPHORE_ID_TYPE id = 0;
    RETURN_CODE_TYPE ret;
    int32_t created = 0;
    int32_t i;

    for (i = 0; i < OBJECTS; i++) {
        // Its value, which is also the largest one.
        SEMAPHORE_VALUE_TYPE value = i + 1;

        CREATE_SEMAPHORE(name_of("semaphore", i), value, value, FIFO,
                         &semaphore[i], &ret);
        if (ret == NO_ERROR) {
            created++;
        }
    }
    check("CREATE_SEMAPHORE() of all semaphores", created, OBJECTS);
    CREATE_SEMAPHORE(name_of("semaphore", OBJECTS), 1, 1, FIFO, &id, &ret);
    check_ret("CREATE_SEMAPHORE() of one too many", ret, INVALID_CONFIG);
}

static void create_events(void)
{
    EVENT_ID_TYPE id = 0;
    RETURN_CODE_TYPE ret;
    int32_t created = 0;
    int32_t i;

    for (i = 0; i < OBJECTS; i++) {
        CREATE_EVENT(name_of("event", i), &event[i], &ret);
        if (ret == NO_ERROR) {
            created++;
        }
    }
    check("CREATE_EVENT() of all events", created, OBJECTS);
    CREATE_EVENT(name_of("event", OBJECTS), &id, &ret);
    check_ret("CREATE_EVENT() of one too many", ret, INVALID_CONFIG);
}

static void create_mutexes(void)
{
    MUTEX_ID_TYPE id = 0;
    RETURN_CODE_TYPE ret;
    int32_t created = 0;
    int32_t i;

    for (i = 0; i < OBJECTS; i++) {
        CREATE_MUTEX(name_of("mutex", i),
                     USER_PRIORITY + (i % MUTEX_PRIORITIES), FIFO, &mutex[i],
                     &ret);
        if (ret == NO_ERROR) {
            created++;
        }
    }
    check("CREATE_MUTEX() of all mutexes", created, OBJECTS);
    CREATE_MUTEX(name_of("mutex", OBJECTS), USER_PRIORITY, FIFO, &id, &ret);
    check_ret("CREATE_MUTEX() of one too many", ret, INVALID_CONFIG);
}

// Gives each object its content.
static void fill_all(void)
{
    message_t message;
    RETURN_CODE_TYPE ret;
    int32_t errors = 0;
    int32_t i;
    int32_t k;

    for (i = 0; i < OBJECTS; i++) {
        message.object = i;
        for (k = 0; k < MESSAGES; k++) {
            message.number = k;
            SEND_BUFFER(buffer[i], (const APEX_BYTE *) &message,
                        (MESSAGE_SIZE_TYPE) sizeof(message), 0, &ret);
            if (ret != NO_ERROR) {
                errors++;
            }
        }
        message.number = MESSAGES;
        DISPLAY_BLACKBOARD(blackboard[i], (const APEX_BYTE *) &message,
                           (MESSAGE_SIZE_TYPE) sizeof(message), &ret);
        if (ret != NO_ERROR) {
            errors++;
        }
        WAIT_SEMAPHORE(semaphore[i], 0, &ret);
        if (ret != NO_ERROR) {
            errors++;
        }
        if ((i % EVENTS_UP) == 0) {
            SET_EVENT(event[i], &ret);
            if (ret != NO_ERROR) {
                errors++;
            }
        }
    }
    check("every object gets its content", errors, 0);
}

/*
	Each of the next five functions looks at all objects of a kind, whose
	content has to be the one that they got, and finds each by its name.
*/

static void check_buffers(void)
{
    BUFFER_ID_TYPE id;
    message_t message;
    MESSAGE_SIZE_TYPE length;
    RETURN_CODE_TYPE ret;
    int32_t correct = 0;
    int32_t found = 0;
    int32_t i;
    int32_t k;

    for (i = 0; i < OBJECTS; i++) {
        for (k = 0; k < MESSAGES; k++) {
            RECEIVE_BUFFER(buffer[i], 0, (MESSAGE_ADDR_TYPE) &message, &length,
                           &ret);
            if ((ret == NO_ERROR)
                && (length == (MESSAGE_SIZE_TYPE) sizeof(message))
                && (message.object == i) && (message.number == k)) {
                correct++;
            }
        }
        GET_BUFFER_ID(name_of("buffer", i), &id, &ret);
        if ((ret == NO_ERROR) && (id == buffer[i])) {
            found++;
        }
    }
    check("every buffer has its messages", correct, OBJECTS * MESSAGES);
    check("GET_BUFFER_ID() of all buffers", found, OBJECTS);
}

static void check_blackboards(void)
{
    BLACKBOARD_ID_TYPE id;
    message_t message;
    MESSAGE_SIZE_TYPE length;
    RETURN_CODE_TYPE ret;
    int32_t correct = 0;
    int32_t found = 0;
    int32_t i;

    for (i = 0; i < OBJECTS; i++) {
        READ_BLACKBOARD(blackboard[i], 0, (MESSAGE_ADDR_TYPE) &message,
                        &length, &ret);
        if ((ret == NO_ERROR)
            && (length == (MESSAGE_SIZE_TYPE) sizeof(message))
            && (message.object == i) && (message.number == MESSAGES)) {
            correct++;
        }
        GET_BLACKBOARD_ID(name_of("blackboard", i), &id, &ret);
        if ((ret == NO_ERROR) && (id == blackboard[i])) {
            found++;
        }
    }
    check("every blackboard has its message", correct, OBJECTS);
    check("GET_BLACKBOARD_ID() of all blackboards", found, OBJECTS);
}

static void check_semaphores(void)
{
    SEMAPHORE_ID_TYPE id;
    SEMAPHORE_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;
    int32_t correct = 0;
    int32_t found = 0;
    int32_t i;

    for (i = 0; i < OBJECTS; i++) {
        GET_SEMAPHORE_STATUS(semaphore[i], &status, &ret);
        // fill_all() has waited once for it.
        if ((ret == NO_ERROR) && (status.CURRENT_VALUE == i)
            && (status.MAXIMUM_VALUE == (i + 1))) {
            correct++;
        }
        GET_SEMAPHORE_ID(name_of("semaphore", i), &id, &ret);
        if ((ret == NO_ERROR) && (id == semaphore[i])) {
            found++;
        }
    }
    check("every semaphore has its value", correct, OBJECTS);
    check("GET_SEMAPHORE_ID() of all semaphores", found, OBJECTS);
}

static void check_events(void)
{
    EVENT_ID_TYPE id;
    EVENT_STATUS_TYPE status;
    EVENT_STATE_TYPE want;
    RETURN_CODE_TYPE ret;
    int32_t correct = 0;
    int32_t found = 0;
    int32_t i;

    for (i = 0; i < OBJECTS; i++) {
        if ((i % EVENTS_UP) == 0) {
            want = UP;
        } else {
            want = DOWN;
        }
        GET_EVENT_STATUS(event[i], &status, &ret);
        if ((ret == NO_ERROR) && (status.EVENT_STATE == want)) {
            correct++;
        }
        GET_EVENT_ID(name_of("event", i), &id, &ret);
        if ((ret == NO_ERROR) && (id == event[i])) {
            found++;
        }
    }
    check("every event has its state", correct, OBJECTS);
    check("GET_EVENT_ID() of all events", found, OBJECTS);
}

static void check_mutexes(void)
{
    MUTEX_ID_TYPE id;
    MUTEX_STATUS_TYPE status;
    PROCESS_ID_TYPE me = 0;
    RETURN_CODE_TYPE ret;
    int32_t correct = 0;
    int32_t found = 0;
    int32_t released = 0;
    int32_t i;

    GET_MY_ID(&me, &ret);
    check_ret("GET_MY_ID()", ret, NO_ERROR);
    // A process can own only one mutex at a time.
    for (i = 0; i < OBJECTS; i++) {
        ACQUIRE_MUTEX(mutex[i], 0, &ret);
        if (ret == NO_ERROR) {
            GET_MUTEX_STATUS(mutex[i], &status, &ret);
            if ((ret == NO_ERROR) && (status.MUTEX_OWNER == me)
                && (status.LOCK_COUNT == 1)
                && (status.MUTEX_PRIORITY
                    == (USER_PRIORITY + (i % MUTEX_PRIORITIES)))) {
                correct++;
            }
        }
        RELEASE_MUTEX(mutex[i], &ret);
        if (ret == NO_ERROR) {
            released++;
        }
        GET_MUTEX_ID(name_of("mutex", i), &id, &ret);
        if ((ret == NO_ERROR) && (id == mutex[i])) {
            found++;
        }
    }
    check("ACQUIRE_MUTEX() of each mutex, which has its priority", correct,
          OBJECTS);
    check("RELEASE_MUTEX() of each mutex", released, OBJECTS);
    check("GET_MUTEX_ID() of all mutexes", found, OBJECTS);
}

static void user(void)
{
    fill_all();
    check_buffers();
    check_blackboards();
    check_semaphores();
    check_events();
    check_mutexes();
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

void main(void)
{
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .NAME = "USER",
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = USER_PRIORITY,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) user,
    };
    PROCESS_ID_TYPE pid = 0;
    RETURN_CODE_TYPE ret;

    create_buffers();
    create_blackboards();
    create_semaphores();
    create_events();
    create_mutexes();

    CREATE_PROCESS(&attrs, &pid, &ret);
    check_ret("CREATE_PROCESS()", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START()", ret, NO_ERROR);
    SET_PARTITION_MODE(NORMAL, &ret);
    check_ret("SET_PARTITION_MODE()", ret, NO_ERROR);
    STOP_SELF();
}
