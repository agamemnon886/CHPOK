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
	Test of the two environments, partition P1: a POSIX partition
	(Environment="POSIX" in config.xml). It may create processes, ports and
	its error handler in NORMAL mode. libc has no threads yet, so the test
	uses the services of ARINC 653. main() creates only the process FIRST,
	which creates everything else:

	  HIGH      has a higher priority than FIRST: it runs as soon as FIRST
	            starts it
	  LOW       has a lower one: it runs when FIRST waits
	  PERIODIC  runs in several periods
	  BIG       has a stack of 32 KiB
	  OWN       has a stack in an array of the application, which only the
	            kernel's own service can give it: ARINC 653 can't
	  ports     a queue and a sampling channel, with both ends in P1
	  error handler
	            gets an application error

	Then two processes create at the same time. CREATOR wakes up again and
	again, and creates a process each time. LOSER, with a low priority, tries
	all the time to create one with the name FIRST, which is in use. The kernel
	writes the attributes of a new process into a free place before it knows
	whether all is right. So if CREATOR could interrupt LOSER in the middle of
	that, LOSER would go on writing into the place that CREATOR has just taken.
	At the end, each process of CREATOR has to have its own attributes.

	config.xml gives the main process a stack of 16 KiB instead of 8 KiB, and
	105 KiB for all stacks: that is also checked.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stdalign.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/queueing.h>
#include <arinc653/sampling.h>
#include <arinc653/error.h>
#include <core/syscall.h>

// The stacks, in bytes. The two sizes with KIB are those of config.xml.
#define KIB 1024U
#define MAIN_STACK_BYTES (16U * KIB)
#define ALL_STACKS_BYTES (105U * KIB)
#define STACK_BYTES (8U * KIB)
#define BIG_STACK_BYTES (32U * KIB)
// The stack of OWN: its last bytes aren't used, since a stack begins at a
// multiple of 16.
#define OWN_ODD_BYTES 5U
#define OWN_ALIGNMENT 16U
// What is in the array before OWN runs.
#define OWN_FILL 0xa5U
// A process that never starts doesn't use its stack.
#define SMALL_STACK_BYTES 16U
/*
	How far a variable of the first function of a process may be from the
	top of its stack.
*/
#define NEAR_BYTES (2U * KIB)

// LOSER runs when no other process can.
#define LOSER_PRIORITY 5
#define LOW_PRIORITY 10
#define FIRST_PRIORITY 20
#define HIGH_PRIORITY 30
#define CREATOR_PRIORITY 40

// The processes of CREATOR have the priorities from RACER_PRIORITY on.
#define RACERS 60
#define RACER_PRIORITY 100
// The attributes that LOSER asks for: no other process has them.
#define WRONG_PRIORITY 77

// The largest message, and how many a queue holds, as in config.xml.
#define PORT_BYTES 8
#define PORT_MESSAGES 4
#define PORT_REFRESH (10 * SECOND)

#define MILLISECOND 1000000LL
#define SECOND (1000 * MILLISECOND)
// The schedule: PERIODIC runs once in it.
#define MAJOR_FRAME (50 * MILLISECOND)
#define PERIODS 3
// How often FIRST looks whether another process has finished.
#define MAX_WAITS 200

static volatile int32_t high_runs;
static volatile int32_t low_runs;
static volatile int32_t periodic_runs;
static volatile int32_t errors;

/*
	The addresses of variables of three processes, near the tops of their
	stacks. The stack of FIRST begins where that of the main process ends, and
	that of the error handler where that of BIG ends.
*/
static uintptr_t main_variable;
static uintptr_t big_variable;
static uintptr_t handler_variable;

static alignas(OWN_ALIGNMENT) uint8_t own_stack[STACK_BYTES];
static uintptr_t own_variable;

static PROCESS_ID_TYPE racer_pid[RACERS];
static volatile int32_t racers_created;
static volatile bool creator_done;
static volatile int32_t loser_tries;
static volatile int32_t loser_other_results;

static int32_t fails;

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

static void check_ret(const char *name, RETURN_CODE_TYPE got,
                      RETURN_CODE_TYPE want)
{
    check(name, (int64_t) got, (int64_t) want);
}

/*
	Creates an aperiodic process, but doesn't start it.

	returns    its identifier, or 0 if there is an error: ret has it
*/
static PROCESS_ID_TYPE create(const char *name, void (*entry)(void),
                              PRIORITY_TYPE priority, STACK_SIZE_TYPE stack,
                              RETURN_CODE_TYPE *ret)
{
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = stack,
        .BASE_PRIORITY = priority,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) entry,
    };

    (void) strncpy(attrs.NAME, name, sizeof(attrs.NAME));
    CREATE_PROCESS(&attrs, &pid, ret);
    return pid;
}

// Waits until a counter has reached a number, but not for ever.
static void wait_for(const volatile int32_t *counter, int32_t number)
{
    RETURN_CODE_TYPE ret;
    int32_t i;

    for (i = 0; (i < MAX_WAITS) && (*counter < number); i++) {
        TIMED_WAIT(MAJOR_FRAME, &ret);
    }
}

static void high(void)
{
    high_runs++;
    STOP_SELF();
}

static void low(void)
{
    low_runs++;
    STOP_SELF();
}

static void periodic(void)
{
    RETURN_CODE_TYPE ret;

    while (periodic_runs < PERIODS) {
        periodic_runs++;
        PERIODIC_WAIT(&ret);
    }
    STOP_SELF();
}

/*
	Whether a stack has a size: the next stack has to begin so many bytes
	below it. With the size 0: whether both addresses are near each other.

	MISRA C:2025 Rule 11.4 deviation (the callers): the distance between two
	stacks is that of two addresses, which are converted to numbers.

	upper, lower    the addresses of variables near the tops of the two stacks
*/
static bool has_size(uintptr_t upper, uintptr_t lower, uintptr_t size)
{
    uintptr_t distance = upper - lower;

    return ((distance + NEAR_BYTES) > size) &&
           (distance < (size + NEAR_BYTES));
}

static void big(void)
{
    int32_t variable = 0;

    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    big_variable = (uintptr_t) &variable;
    STOP_SELF();
}

static void own(void)
{
    int32_t variable = 0;

    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    own_variable = (uintptr_t) &variable;
    STOP_SELF();
}

static void error_handler(void)
{
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    handler_variable = (uintptr_t) &ret;
    for (;;) {
        GET_ERROR_STATUS(&status, &ret);
        if (ret != NO_ERROR) {
            break;
        }
        errors++;
    }
    STOP_SELF();
}

// The processes of CREATOR never start.
static void racer(void)
{
    STOP_SELF();
}

static void racer_name(PROCESS_NAME_TYPE name, int32_t number)
{
    (void) snprintf(name, sizeof(PROCESS_NAME_TYPE), "racer %d", (int) number);
}

static void creator(void)
{
    PROCESS_NAME_TYPE name;
    RETURN_CODE_TYPE ret;
    int32_t i;

    for (i = 0; i < RACERS; i++) {
        TIMED_WAIT(MILLISECOND, &ret);
        racer_name(name, i);
        racer_pid[i] = create(name, racer, RACER_PRIORITY + i,
                              SMALL_STACK_BYTES, &ret);
        if (ret == NO_ERROR) {
            racers_created++;
        }
    }
    creator_done = true;
    STOP_SELF();
}

static void loser(void)
{
    RETURN_CODE_TYPE ret;

    while (!creator_done) {
        (void) create("FIRST", high, WRONG_PRIORITY, STACK_BYTES, &ret);
        loser_tries++;
        if (ret != NO_ACTION) {
            loser_other_results++;
        }
    }
    STOP_SELF();
}

/*
	Calls the kernel itself, with arguments that libarinc653 doesn't let
	through: pok_thread_create() refuses each of them.
*/
static void test_wrong_arguments(void)
{
    static const char name[MAX_NAME_LENGTH] = "OTHER";
    const pok_thread_attr_t right = {
        .priority = HIGH_PRIORITY,
        .period = INFINITE_TIME_VALUE,
        .deadline = DEADLINE_SOFT,
        .time_capacity = INFINITE_TIME_VALUE,
        .stack_size = STACK_BYTES,
    };
    const SYSTEM_ADDRESS_TYPE entry = (SYSTEM_ADDRESS_TYPE) high;
    pok_thread_attr_t attr = right;
    pok_thread_id_t id = 0;

    check("HLRQ_THREAD_POK_THREAD_CREATE_03: no attributes",
          pok_thread_create(name, entry, NULL, &id), EFAULT);
    check("HLRQ_THREAD_POK_THREAD_CREATE_03: no name",
          pok_thread_create(NULL, entry, &right, &id), EFAULT);
    check("HLRQ_THREAD_POK_THREAD_CREATE_03: no place for the identifier",
          pok_thread_create(name, entry, &right, NULL), EFAULT);
    attr.priority = 0;
    check("HLRQ_THREAD_POK_THREAD_CREATE_02: priority 0",
          pok_thread_create(name, entry, &attr, &id), ERANGE);
    attr.priority = MAX_PRIORITY_VALUE + 1;
    check("HLRQ_THREAD_POK_THREAD_CREATE_02: priority 240",
          pok_thread_create(name, entry, &attr, &id), ERANGE);
    attr = right;
    attr.period = MAJOR_FRAME;
    check("HLRQ_THREAD_POK_THREAD_CREATE_02: periodic, but no time capacity",
          pok_thread_create(name, entry, &attr, &id), ERANGE);
}

// A process on a stack that the application gives.
static void test_own_stack(void)
{
    static const char name[MAX_NAME_LENGTH] = "OWN";
    const SYSTEM_ADDRESS_TYPE entry = (SYSTEM_ADDRESS_TYPE) own;
    pok_thread_attr_t attr = {
        .priority = HIGH_PRIORITY,
        .period = INFINITE_TIME_VALUE,
        .deadline = DEADLINE_SOFT,
        .time_capacity = INFINITE_TIME_VALUE,
        .stack_size = 0,
        .stack_addr = own_stack,
    };
    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    const uintptr_t start = (uintptr_t) own_stack;
    pok_thread_status_t status;
    SYSTEM_ADDRESS_TYPE found_entry = NULL;
    PROCESS_NAME_TYPE found_name;
    pok_thread_id_t id = 0;
    RETURN_CODE_TYPE ret;

    check("HLRQ_THREAD_POK_THREAD_CREATE_12: a stack of 0 bytes",
          pok_thread_create(name, entry, &attr, &id), EFAULT);
    // More than the partition has behind the array.
    attr.stack_size = UINT32_MAX;
    check("HLRQ_THREAD_POK_THREAD_CREATE_12: a stack that is too long",
          pok_thread_create(name, entry, &attr, &id), EFAULT);
    attr.stack_size = STACK_BYTES;
    /*
        MISRA C:2025 Rule 11.6 deviation: an address that the partition may not
        write to.
    */
    attr.stack_addr = (void *) (uintptr_t) STACK_BYTES;
    check("HLRQ_THREAD_POK_THREAD_CREATE_12: a stack outside the partition",
          pok_thread_create(name, entry, &attr, &id), EFAULT);

    (void) memset(own_stack, (int) OWN_FILL, sizeof(own_stack));
    attr.stack_addr = own_stack;
    attr.stack_size = STACK_BYTES - OWN_ODD_BYTES;
    check("SRQ_JET_MEM_025: a process with its own stack",
          pok_thread_create(name, entry, &attr, &id), EOK);
    check("HLRQ_THREAD_POK_THREAD_GET_STATUS_01: its status",
          pok_thread_get_status(id, found_name, &found_entry, &status), EOK);
    check("the status has the address of the stack",
          status.attributes.stack_addr == own_stack, true);
    check("the status has the size of the stack",
          (int64_t) status.attributes.stack_size,
          (int64_t) (STACK_BYTES - OWN_ODD_BYTES));
    START((PROCESS_ID_TYPE) id + 1, &ret);
    check_ret("START() of OWN", ret, NO_ERROR);
    check("OWN runs on its own stack",
          (own_variable > start) && (own_variable < (start + STACK_BYTES)),
          true);
    check("the stack begins at the end of the memory",
          has_size(start + STACK_BYTES, own_variable, 0U), true);
    check("nothing is written behind the last multiple of 16",
          own_stack[STACK_BYTES - OWN_ALIGNMENT], OWN_FILL);
}

static void test_processes(void)
{
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .NAME = "PERIODIC",
        .PERIOD = MAJOR_FRAME,
        .TIME_CAPACITY = MAJOR_FRAME,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = HIGH_PRIORITY,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) periodic,
    };
    PROCESS_STATUS_TYPE status;
    PROCESS_ID_TYPE pid;
    PROCESS_ID_TYPE found;
    RETURN_CODE_TYPE ret;

    pid = create("HIGH", high, HIGH_PRIORITY, STACK_BYTES, &ret);
    check_ret("SRQ_JET_PART_020: CREATE_PROCESS() in NORMAL mode", ret,
              NO_ERROR);
    GET_PROCESS_STATUS(pid, &status, &ret);
    check_ret("GET_PROCESS_STATUS() of the new process", ret, NO_ERROR);
    check("the new process is dormant", (int64_t) status.PROCESS_STATE,
          (int64_t) DORMANT);
    check("the new process has its priority",
          status.ATTRIBUTES.BASE_PRIORITY, HIGH_PRIORITY);
    GET_PROCESS_ID("HIGH", &found, &ret);
    check_ret("GET_PROCESS_ID() of the new process", ret, NO_ERROR);
    check("GET_PROCESS_ID() finds the new process", found, pid);
    START(pid, &ret);
    check_ret("START() of the new process", ret, NO_ERROR);
    check("the new process has run before FIRST goes on", high_runs, 1);

    // The checks of the arguments are the same as before NORMAL mode.
    (void) create("high", high, HIGH_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() with a name in use", ret, NO_ACTION);
    (void) create("OTHER", high, MAX_PRIORITY_VALUE + 1, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() with a wrong priority", ret, INVALID_PARAM);
    (void) create("OTHER", NULL, HIGH_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() without a function", ret, INVALID_PARAM);
    (void) create("OTHER", high, HIGH_PRIORITY, ALL_STACKS_BYTES, &ret);
    check_ret("CREATE_PROCESS() with a stack as large as all together", ret,
              INVALID_CONFIG);

    test_wrong_arguments();

    pid = create("LOW", low, LOW_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() of LOW", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of LOW", ret, NO_ERROR);
    check("LOW doesn't run before FIRST waits", low_runs, 0);
    wait_for(&low_runs, 1);
    check("LOW runs when FIRST waits", low_runs, 1);

    CREATE_PROCESS(&attrs, &pid, &ret);
    check_ret("CREATE_PROCESS() of PERIODIC", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of PERIODIC", ret, NO_ERROR);
    wait_for(&periodic_runs, PERIODS);
    check("PERIODIC runs in each period", periodic_runs, PERIODS);

    pid = create("BIG", big, HIGH_PRIORITY, BIG_STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() with a stack of 32 KiB", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of BIG", ret, NO_ERROR);
}

static void test_ports(void)
{
    APEX_BYTE message[PORT_BYTES] = "ab";
    QUEUING_PORT_ID_TYPE source = 0;
    QUEUING_PORT_ID_TYPE destination = 0;
    SAMPLING_PORT_ID_TYPE sampling_source = 0;
    SAMPLING_PORT_ID_TYPE sampling_destination = 0;
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    RETURN_CODE_TYPE ret;

    CREATE_QUEUING_PORT("QOUT", PORT_BYTES, PORT_MESSAGES, SOURCE, FIFO,
                        &source, &ret);
    check_ret("SRQ_JET_PART_020: CREATE_QUEUING_PORT() in NORMAL mode", ret,
              NO_ERROR);
    CREATE_QUEUING_PORT("QOUT", PORT_BYTES, PORT_MESSAGES, SOURCE, FIFO,
                        &source, &ret);
    check_ret("CREATE_QUEUING_PORT() twice", ret, NO_ACTION);
    SEND_QUEUING_MESSAGE(source, message, 1, 0, &ret);
    check_ret("SEND_QUEUING_MESSAGE() before the destination is there", ret,
              NO_ERROR);
    CREATE_QUEUING_PORT("QIN", PORT_BYTES + 1, PORT_MESSAGES, DESTINATION,
                        FIFO, &destination, &ret);
    check_ret("CREATE_QUEUING_PORT() with a wrong size", ret, INVALID_CONFIG);
    CREATE_QUEUING_PORT("QIN", PORT_BYTES, PORT_MESSAGES, DESTINATION, FIFO,
                        &destination, &ret);
    check_ret("CREATE_QUEUING_PORT() of the destination", ret, NO_ERROR);
    RECEIVE_QUEUING_MESSAGE(destination, 0, message, &length, &ret);
    check_ret("a message to a port that isn't created is lost", ret,
              NOT_AVAILABLE);
    SEND_QUEUING_MESSAGE(source, message, 1, 0, &ret);
    check_ret("SEND_QUEUING_MESSAGE()", ret, NO_ERROR);
    message[0] = 0;
    RECEIVE_QUEUING_MESSAGE(destination, 0, message, &length, &ret);
    check_ret("RECEIVE_QUEUING_MESSAGE()", ret, NO_ERROR);
    check("RECEIVE_QUEUING_MESSAGE(): the length", length, 1);
    check("RECEIVE_QUEUING_MESSAGE(): the message", message[0], 'a');

    CREATE_SAMPLING_PORT("SOUT", PORT_BYTES, SOURCE, PORT_REFRESH,
                         &sampling_source, &ret);
    check_ret("SRQ_JET_PART_020: CREATE_SAMPLING_PORT() in NORMAL mode", ret,
              NO_ERROR);
    CREATE_SAMPLING_PORT("SOUT", PORT_BYTES, SOURCE, PORT_REFRESH,
                         &sampling_source, &ret);
    check_ret("CREATE_SAMPLING_PORT() twice", ret, NO_ACTION);
    CREATE_SAMPLING_PORT("SIN", PORT_BYTES, DESTINATION, PORT_REFRESH,
                         &sampling_destination, &ret);
    check_ret("CREATE_SAMPLING_PORT() of the destination", ret, NO_ERROR);
    WRITE_SAMPLING_MESSAGE(sampling_source, message, 2, &ret);
    check_ret("WRITE_SAMPLING_MESSAGE()", ret, NO_ERROR);
    message[1] = 0;
    READ_SAMPLING_MESSAGE(sampling_destination, message, &length, &validity,
                          &ret);
    check_ret("READ_SAMPLING_MESSAGE()", ret, NO_ERROR);
    check("READ_SAMPLING_MESSAGE(): the length", length, 2);
    check("READ_SAMPLING_MESSAGE(): the message", message[1], 'b');
    check("READ_SAMPLING_MESSAGE(): the validity", (int64_t) validity,
          (int64_t) VALID);
}

static void test_error_handler(void)
{
    static const APEX_BYTE message[] = "an error for the error handler";
    RETURN_CODE_TYPE ret;

    CONFIGURE_ERROR_HANDLER(PROCESSES_PAUSE, CORE_AFFINITY_NO_PREFERENCE,
                            &ret);
    check_ret("CONFIGURE_ERROR_HANDLER() without one", ret, INVALID_CONFIG);
    CREATE_ERROR_HANDLER(NULL, STACK_BYTES, &ret);
    check_ret("CREATE_ERROR_HANDLER() without a function", ret,
              INVALID_CONFIG);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler,
                         ALL_STACKS_BYTES, &ret);
    check_ret("CREATE_ERROR_HANDLER() with a stack as large as all together",
              ret, INVALID_CONFIG);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_ret("SRQ_JET_PART_020: CREATE_ERROR_HANDLER() in NORMAL mode", ret,
              NO_ERROR);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_ret("CREATE_ERROR_HANDLER() twice", ret, NO_ACTION);
    CONFIGURE_ERROR_HANDLER(PROCESSES_SCHEDULED, CORE_AFFINITY_NO_PREFERENCE,
                            &ret);
    check_ret("SRQ_JET_PART_020: CONFIGURE_ERROR_HANDLER() in NORMAL mode",
              ret, NO_ERROR);
    RAISE_APPLICATION_ERROR(APPLICATION_ERROR, message,
                            (ERROR_MESSAGE_SIZE_TYPE) sizeof(message), &ret);
    check_ret("RAISE_APPLICATION_ERROR()", ret, NO_ERROR);
    check("the error handler has run, for one error", errors, 1);
    check("BIG has a stack of 32 KiB",
          has_size(big_variable, handler_variable, BIG_STACK_BYTES), true);
}

// Two processes create at the same time.
static void test_race(void)
{
    PROCESS_STATUS_TYPE status;
    PROCESS_NAME_TYPE name;
    PROCESS_ID_TYPE pid;
    RETURN_CODE_TYPE ret;
    int32_t correct = 0;
    int32_t i;

    pid = create("LOSER", loser, LOSER_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() of LOSER", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of LOSER", ret, NO_ERROR);
    pid = create("CREATOR", creator, CREATOR_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() of CREATOR", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of CREATOR", ret, NO_ERROR);
    wait_for(&racers_created, RACERS);
    check("CREATOR has created all its processes", racers_created, RACERS);
    check("LOSER has tried it at least as often", loser_tries >= RACERS, true);
    check("LOSER was refused each time, as the name is in use",
          loser_other_results, 0);

    for (i = 0; i < RACERS; i++) {
        racer_name(name, i);
        GET_PROCESS_STATUS(racer_pid[i], &status, &ret);
        if ((ret == NO_ERROR) && (racer_pid[i] == (racer_pid[0] + i)) &&
            (strcmp(status.ATTRIBUTES.NAME, name) == 0) &&
            (status.ATTRIBUTES.BASE_PRIORITY == (RACER_PRIORITY + i)) &&
            (status.ATTRIBUTES.STACK_SIZE == SMALL_STACK_BYTES) &&
            (status.ATTRIBUTES.ENTRY_POINT == (SYSTEM_ADDRESS_TYPE) racer)) {
            correct++;
        }
    }
    check("SRQ_JET_PART_021: each process of CREATOR has its attributes",
          correct, RACERS);

    (void) create("LAST", high, HIGH_PRIORITY, SMALL_STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() of the last process", ret, NO_ERROR);
    (void) create("OTHER", high, HIGH_PRIORITY, SMALL_STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() of one process too many", ret,
              INVALID_CONFIG);
}

static void first(void)
{
    PARTITION_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    GET_PARTITION_STATUS(&status, &ret);
    check_ret("GET_PARTITION_STATUS()", ret, NO_ERROR);
    check("the partition is in NORMAL mode", (int64_t) status.OPERATING_MODE,
          (int64_t) NORMAL);
    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    check("the main process has a stack of 16 KiB",
          has_size(main_variable, (uintptr_t) &ret, MAIN_STACK_BYTES), true);

    test_processes();
    test_own_stack();
    test_ports();
    test_error_handler();
    test_race();
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

void main(void)
{
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid;

    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    main_variable = (uintptr_t) &ret;

    pid = create("FIRST", first, FIRST_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() before NORMAL mode", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() before NORMAL mode", ret, NO_ERROR);
    SET_PARTITION_MODE(NORMAL, &ret);
    check_ret("SET_PARTITION_MODE()", ret, NO_ERROR);
    STOP_SELF();
}
