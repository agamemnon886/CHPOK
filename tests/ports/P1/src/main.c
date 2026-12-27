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
 * Modified by Kirill Brazhnikov, 2026-12-27: long messages, from and to each
 * alignment, for the kernel's memcpy() in assembly.
 */

/*
	Test of the queuing and sampling ports, partition P1: all checks. P2 is
	the other end of each channel; it does what P1 tells it to (ports.h).

	DRIVER runs the checks one after the other. A, B, C and D wait at a
	port, where a check needs waiting processes. Their priorities are above
	that of DRIVER: a process that DRIVER starts runs until it waits, and
	one whose wait has ended finishes before DRIVER goes on.

	A message of the queues is mostly one character, so a text stands for
	the messages of a queue: "12345" are five messages, "1" is the first
	one.

	P1 starts twice:

	  first start    the creation of the ports, messages, full and
	                 empty queues, waiting processes (first come, first
	                 served at QOUT, by priority at QIN), samples, long
	                 messages, wrong arguments, CLEAR_QUEUING_PORT(), a
	                 restart of P2
	  second start   the ports are gone; waiting processes, with the
	                 other discipline at each queue; P2 clears its port,
	                 and restarts, while a process of P1 waits

	The checks named after a requirement (HLRQ_...) verify it. The standard
	isn't quoted anywhere here: compare the return codes with ARINC 653 when
	in doubt.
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
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/error.h>
#include <arinc653/queueing.h>
#include <arinc653/sampling.h>
#include <middleware/port.h>
#include "../../ports.h"

#define STACK_BYTES 8192

// The processes that wait at a port. DRIVER starts them in this order.
#define A 0
#define B 1
#define C 2
#define D 3
#define WAITERS 4

// By priority, B comes first and D second, then A and C.
#define HIGH_PRIORITY 30
#define LOW_PRIORITY 20
#define DRIVER_PRIORITY 10

/*
	The states of A, B, C and D make a text of four characters, such as
	"t1-2": A has given up after its time-out, B and D have received the
	messages "1" and "2", and C still waits.
*/
#define STILL_WAITS '-'
#define HAS_SENT 's'
#define IS_TIMED_OUT 't'
#define IS_REFUSED '?'

// A time-out: 30 ms. Its wait ends less than 5 s later, also on a busy host.
#define TIME_OUT 30000000LL
#define LATENESS 5000000000LL

// The longest time-out that isn't infinite.
#define LONGEST_TIME_OUT INT64_MAX

/*
	P2 answers within 5 s, also on a busy host. Whether it runs is asked up
	to 20 times: the first answer may take 50 ms, each other one 50 ms more
	than the one before.
*/
#define ANSWER_LIMIT 5000000000LL
#define HELLO_LIMIT 50000000LL
#define HELLOS 20

// Instead of a return code: P2 hasn't answered, or a service wasn't called.
#define NO_ANSWER (-1)
#define NOT_CALLED (-2)

// What a buffer has behind the message: the kernel has to leave it.
#define UNTOUCHED '.'

// A value that a direction and a queuing discipline don't have.
#define NO_VALUE 2

// An identifier that the services have to leave alone if they give none.
#define UNTOUCHED_ID 12345

/*
	An identifier that is too large by one of these numbers has the same low
	8 bits, or the same low 16 bits, as that of a port. A service that looks
	only at these bits would take it for the port.
*/
#define SAME_8_BITS 256
#define SAME_16_BITS 65536

/*
	The kernel copies messages in pieces of several bytes where it can, and
	in single bytes at the ends. So the test sends messages of each length
	up to four blocks of 16 bytes, from and to each place in such a block:
	the places cover every alignment.
*/
#define SHORT_SIZE 64
#define PLACES 16U

// The bytes of a long message: no value is there a second time 16 bytes later.
#define LONG_VALUES 251U

/*
	The requirement of the function with which the kernel copies a message.
	Each architecture has its own one, in assembly.
*/
#if defined(__aarch64__)
#define HLR_COPY "HLRQ_MEMCPY_ARM64_MEMCPY_01"
#else
#define HLR_COPY "HLRQ_MEMCPY_X86_64_MEMCPY_01"
#endif

static QUEUING_PORT_ID_TYPE commands;
static QUEUING_PORT_ID_TYPE answers;
static QUEUING_PORT_ID_TYPE qout;
static QUEUING_PORT_ID_TYPE qin;
static SAMPLING_PORT_ID_TYPE sout;
static SAMPLING_PORT_ID_TYPE sin;
static SAMPLING_PORT_ID_TYPE long_out;
static SAMPLING_PORT_ID_TYPE long_in;

// A long message, with space for PLACES bytes before it.
static APEX_BYTE long_message[PLACES + (size_t) LONG_SIZE];

static const QUEUING_PORT_NAME_TYPE qout_name = "QOUT";
static const QUEUING_PORT_NAME_TYPE qin_name = "QIN";
static const QUEUING_PORT_NAME_TYPE unused_q_name = "UNUSED_Q";
static const SAMPLING_PORT_NAME_TYPE sout_name = "SOUT";
static const SAMPLING_PORT_NAME_TYPE sin_name = "SIN";
static const SAMPLING_PORT_NAME_TYPE unused_s_name = "UNUSED_S";

// The last answer of P2.
static answer_t answer;

static PROCESS_ID_TYPE waiter_pid[WAITERS];

// Of A, B, C and D: whether they send or receive, their time-outs and states.
static volatile bool are_senders;
static volatile SYSTEM_TIME_TYPE time_out[WAITERS];
static volatile char state[WAITERS];

// What the services have returned to the error handler.
static volatile int32_t handler_send;
static volatile int32_t handler_receive;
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

static void check_true(const char *name, bool is_true)
{
    if (is_true) {
        (void) printf("TEST %s: %s: PASS\n", name, subject);
    } else {
        (void) printf("TEST %s: %s: FAIL\n", name, subject);
        fails++;
    }
}

static void check_text(const char *name, const char *got, const char *want)
{
    if (strcmp(got, want) == 0) {
        (void) printf("TEST %s: %s: PASS\n", name, subject);
    } else {
        (void) printf("TEST %s: %s: FAIL (got \"%s\", want \"%s\")\n", name,
                      subject, got, want);
        fails++;
    }
}

// Checks the return code of a service of ARINC 653.
static void check_ret(const char *name, RETURN_CODE_TYPE got,
                      RETURN_CODE_TYPE want)
{
    check(name, (int64_t) got, (int64_t) want);
}

// Checks that a service has succeeded.
static void check_service(const char *name, RETURN_CODE_TYPE ret)
{
    check_ret(name, ret, NO_ERROR);
}

// Checks the return code of the last service that P2 has called.
static void check_answer(const char *name, RETURN_CODE_TYPE want)
{
    check(name, answer.ret, (int64_t) want);
}

/*
	The identifier of a port in the kernel, for the system calls that the
	test makes itself: those of ARINC 653 are one more.
*/
static pok_port_id_t kernel_id(APEX_INTEGER id)
{
    APEX_INTEGER number = id - 1;

    return (pok_port_id_t) number;
}

static SYSTEM_TIME_TYPE now(void)
{
    SYSTEM_TIME_TYPE time = 0;
    RETURN_CODE_TYPE ret;

    GET_TIME(&time, &ret);
    return time;
}

/*
	Checks that a wait has lasted as long as its time-out, and not much
	longer. start: the time before it.
*/
static void check_duration(const char *name, SYSTEM_TIME_TYPE start)
{
    SYSTEM_TIME_TYPE duration = now() - start;

    if ((duration >= TIME_OUT) && (duration < (TIME_OUT + LATENESS))) {
        (void) printf("TEST %s: %s: PASS\n", name, subject);
    } else {
        (void) printf("TEST %s: %s: FAIL (%lld ns)\n", name, subject,
                      (long long) duration);
        fails++;
    }
}

/*
	Sends a command to P2 and looks for its answer until the limit. It
	doesn't wait at the port: a process can't wait in the initialization
	mode, and the test mustn't rely on the waits that it checks. Without an
	answer, ret is NO_ANSWER, and the next check of the answer fails.
*/
static void ask_within(SYSTEM_TIME_TYPE limit, operation_e operation,
                       int32_t number, const char *text)
{
    static command_t command;
    SYSTEM_TIME_TYPE end = now() + limit;
    MESSAGE_SIZE_TYPE length = 0;
    RETURN_CODE_TYPE ret;
    bool is_answered = false;

    command.serial++;
    command.operation = (int32_t) operation;
    command.number = number;
    (void) memset(command.text, 0, sizeof(command.text));
    (void) strncpy(command.text, text, sizeof(command.text) - 1U);
    SEND_QUEUING_MESSAGE(commands, (const APEX_BYTE *) &command, COMMAND_SIZE,
                         0, &ret);

    while ((!is_answered) && (now() < end)) {
        RECEIVE_QUEUING_MESSAGE(answers, 0, (MESSAGE_ADDR_TYPE) &answer,
                                &length, &ret);
        // An answer to an older command comes from a HELLO that took too long.
        is_answered = (ret == NO_ERROR) && (answer.serial == command.serial);
    }
    if (!is_answered) {
        (void) memset(&answer, 0, sizeof(answer));
        answer.ret = NO_ANSWER;
    }
}

static void ask(operation_e operation, int32_t number, const char *text)
{
    ask_within(ANSWER_LIMIT, operation, number, text);
}

/*
	Waits until P2 has started: the kernel drops the commands that come
	before P2 has created its port. P2 hasn't created the ports of the test
	yet.
*/
static void find_p2(void)
{
    int32_t i = 0;

    do {
        i++;
        ask_within(i * HELLO_LIMIT, HELLO, 0, "");
    } while ((answer.ret != (int32_t) NO_ERROR) && (i < HELLOS));
    check_answer("P2 runs", NO_ERROR);
}

// P2 creates the ports of the test.
static void create_ports_of_p2(void)
{
    ask(CREATE, 0, "");
    check_answer("P2 has created its ports", NO_ERROR);
}

static void restart_p2(void)
{
    ask(RESTART, 0, "");
    check_answer("P2 restarts", NO_ERROR);
    find_p2();
}

/*
	Sends a message to QOUT for each character of the text, without waiting,
	and checks that QOUT takes all of them.
*/
static void send_each(const char *name, const char *text)
{
    RETURN_CODE_TYPE ret = NO_ERROR;
    size_t n = 0;

    while ((text[n] != '\0') && (ret == NO_ERROR)) {
        SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) &text[n], 1, 0, &ret);
        if (ret == NO_ERROR) {
            n++;
        }
    }
    check(name, (int64_t) n, (int64_t) strlen(text));
}

// P2 sends a message to QIN for each character of the text.
static void p2_sends_each(const char *text)
{
    ask(SEND_EACH, 0, text);
    check("P2 has sent the messages", answer.length, (int64_t) strlen(text));
}

/*
	Receives messages of QIN until there is none, without waiting, and
	checks their first characters.
*/
static void check_received(const char *name, const char *want)
{
    char text[TEXT_SIZE] = "";
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    RETURN_CODE_TYPE ret = NO_ERROR;
    size_t n = 0;

    while ((n < (sizeof(text) - 1U)) && (ret == NO_ERROR)) {
        RECEIVE_QUEUING_MESSAGE(qin, 0, (MESSAGE_ADDR_TYPE) message, &length,
                                &ret);
        if (ret == NO_ERROR) {
            text[n] = message[0];
            n++;
        }
    }
    text[n] = '\0';
    check_text(name, text, want);
}

// The same for the messages that P2 receives from QOUT.
static void check_p2_received(const char *name, const char *want)
{
    ask(RECEIVE_EACH, ALL, "");
    check_text(name, answer.text, want);
    check_answer("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10: P2 finds no more",
                 NOT_AVAILABLE);
}

// Checks how many messages a queue of P1 has, and how many processes wait.
static void check_numbers(QUEUING_PORT_ID_TYPE id, int32_t messages,
                          int32_t processes)
{
    QUEUING_PORT_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;

    GET_QUEUING_PORT_STATUS(id, &status, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01", ret);
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: the messages",
          status.NB_MESSAGE, messages);
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: the waiting processes",
          status.WAITING_PROCESSES, processes);
}

// Checks the states of A, B, C and D.
static void check_states(const char *name, const char *want)
{
    char text[WAITERS + 1] = "";
    size_t i;

    for (i = 0; i < (size_t) WAITERS; i++) {
        text[i] = state[i];
    }
    check_text(name, text, want);
}

/*
	Starts A, B, C and D, or only the first ones of them, to send or to
	receive. When it returns, each has got what it wants, or it waits at its
	port.
*/
static void start_waiters(bool send, size_t number)
{
    RETURN_CODE_TYPE ret;
    size_t i;

    are_senders = send;
    for (i = 0; i < (size_t) WAITERS; i++) {
        state[i] = STILL_WAITS;
    }
    for (i = 0; i < number; i++) {
        START(waiter_pid[i], &ret);
        check_service("START()", ret);
    }
}

/*
	Stops the processes that still wait, and gives all of them infinite
	time-outs again: a check that needs another one sets it before it starts
	them.
*/
static void stop_waiters(void)
{
    RETURN_CODE_TYPE ret;
    size_t i;

    for (i = 0; i < (size_t) WAITERS; i++) {
        STOP(waiter_pid[i], &ret);
        time_out[i] = INFINITE_TIME_VALUE;
    }
}

// Arguments of CREATE_QUEUING_PORT() that don't agree with the configuration.
static void refused_queues(void)
{
    static const QUEUING_PORT_NAME_TYPE no_name = "NO_PORT";
    static const QUEUING_PORT_NAME_TYPE p2_name = "ONLY_P2_Q";
    QUEUING_PORT_ID_TYPE id = UNTOUCHED_ID;
    RETURN_CODE_TYPE ret;

    subject = "no port has the name";
    CREATE_QUEUING_PORT(no_name, MESSAGE_SIZE, QOUT_SOURCE, SOURCE, FIFO, &id,
                        &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_04", ret, INVALID_CONFIG);
    subject = "the name of a port of P2";
    CREATE_QUEUING_PORT(p2_name, MESSAGE_SIZE, 1, DESTINATION, FIFO, &id,
                        &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_04", ret, INVALID_CONFIG);
    subject = "the name of a sampling port";
    CREATE_QUEUING_PORT(sout_name, MESSAGE_SIZE, QOUT_SOURCE, SOURCE, FIFO,
                        &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_04", ret, INVALID_CONFIG);

    subject = "a message size that is too small";
    CREATE_QUEUING_PORT(qout_name, MESSAGE_SIZE - 1, QOUT_SOURCE, SOURCE, FIFO,
                        &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_06", ret, INVALID_CONFIG);
    subject = "a message size that is too large";
    CREATE_QUEUING_PORT(qout_name, MESSAGE_SIZE + 1, QOUT_SOURCE, SOURCE, FIFO,
                        &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_06", ret, INVALID_CONFIG);
    // The number of messages fits the direction: only the direction is wrong.
    subject = "the wrong direction";
    CREATE_QUEUING_PORT(qout_name, MESSAGE_SIZE, QOUT_DESTINATION, DESTINATION,
                        FIFO, &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_06", ret, INVALID_CONFIG);
    subject = "a source with the number of messages of its destination";
    CREATE_QUEUING_PORT(qout_name, MESSAGE_SIZE, QOUT_DESTINATION, SOURCE,
                        FIFO, &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_06", ret, INVALID_CONFIG);
    subject = "a destination with the number of messages of its source";
    CREATE_QUEUING_PORT(qin_name, MESSAGE_SIZE, QIN_SOURCE, DESTINATION, FIFO,
                        &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_06", ret, INVALID_CONFIG);

    /*
	MISRA C:2025 Rule 10.5 deviation (the next two calls): only a cast gives
	a service a direction or a discipline that doesn't exist.
    */
    subject = "a direction that doesn't exist";
    CREATE_QUEUING_PORT(qout_name, MESSAGE_SIZE, QOUT_SOURCE,
                        (PORT_DIRECTION_TYPE) NO_VALUE, FIFO, &id, &ret);
    check_ret("CREATE_QUEUING_PORT()", ret, INVALID_CONFIG);
    subject = "a discipline that doesn't exist";
    CREATE_QUEUING_PORT(qout_name, MESSAGE_SIZE, QOUT_SOURCE, SOURCE,
                        (QUEUING_DISCIPLINE_TYPE) NO_VALUE, &id, &ret);
    check_ret("CREATE_QUEUING_PORT()", ret, INVALID_CONFIG);

    subject = "none of these calls has created a port";
    GET_QUEUING_PORT_ID(no_name, &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_ID_03: NO_PORT", ret, INVALID_CONFIG);
    GET_QUEUING_PORT_ID(qout_name, &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_ID_03: QOUT", ret, INVALID_CONFIG);
    GET_QUEUING_PORT_ID(qin_name, &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_ID_03: QIN", ret, INVALID_CONFIG);
    check("the identifier", id, UNTOUCHED_ID);
}

/*
	The same for CREATE_SAMPLING_PORT(), and only what tests/apex doesn't
	check: there are the refresh periods, the wrong direction and a name
	that no port has.
*/
static void refused_samples(void)
{
    static const SAMPLING_PORT_NAME_TYPE no_name = "NO_PORT";
    static const SAMPLING_PORT_NAME_TYPE p2_name = "ONLY_P2_S";
    const pok_time_t infinite = INFINITE_TIME_VALUE;
    pok_port_id_t new_id = 0;
    SAMPLING_PORT_ID_TYPE id = UNTOUCHED_ID;
    RETURN_CODE_TYPE ret;

    subject = "the name of a port of P2";
    CREATE_SAMPLING_PORT(p2_name, MESSAGE_SIZE, DESTINATION, REFRESH, &id,
                         &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_04", ret, INVALID_CONFIG);
    subject = "a message size of 0";
    CREATE_SAMPLING_PORT(sout_name, 0, SOURCE, REFRESH, &id, &ret);
    check_ret("CREATE_SAMPLING_PORT()", ret, INVALID_CONFIG);
    subject = "a message size that is too small";
    CREATE_SAMPLING_PORT(sout_name, MESSAGE_SIZE - 1, SOURCE, REFRESH, &id,
                         &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_06", ret, INVALID_CONFIG);
    subject = "a message size that is too large";
    CREATE_SAMPLING_PORT(sout_name, MESSAGE_SIZE + 1, SOURCE, REFRESH, &id,
                         &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_06", ret, INVALID_CONFIG);
    // MISRA C:2025 Rule 10.5 deviation: see refused_queues().
    subject = "a direction that doesn't exist";
    CREATE_SAMPLING_PORT(sout_name, MESSAGE_SIZE,
                         (PORT_DIRECTION_TYPE) NO_VALUE, REFRESH, &id, &ret);
    check_ret("CREATE_SAMPLING_PORT()", ret, INVALID_CONFIG);
    // libarinc653 refuses this period itself: the test makes the system call.
    subject = "a refresh period that is infinite";
    check("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_06",
          pok_port_sampling_create(sout_name, MESSAGE_SIZE,
                                   POK_PORT_DIRECTION_OUT, &infinite,
                                   &new_id), EINVAL);

    subject = "none of these calls has created a port";
    GET_SAMPLING_PORT_ID(no_name, &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_ID_03: NO_PORT", ret,
              INVALID_CONFIG);
    GET_SAMPLING_PORT_ID(sout_name, &id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_ID_03: SOUT", ret, INVALID_CONFIG);
    check("the identifier", id, UNTOUCHED_ID);
}

/*
	Creates the ports that the test checks. The names of QOUT and SIN have
	small letters here: they are the same names.
*/
static void create_ports(QUEUING_DISCIPLINE_TYPE qout_discipline,
                         QUEUING_DISCIPLINE_TYPE qin_discipline)
{
    static const QUEUING_PORT_NAME_TYPE qout_small = "qout";
    static const SAMPLING_PORT_NAME_TYPE sin_small = "sin";
    static const SAMPLING_PORT_NAME_TYPE long_out_name = "LONG_OUT";
    static const SAMPLING_PORT_NAME_TYPE long_in_name = "LONG_IN";
    QUEUING_PORT_ID_TYPE q_id = 0;
    SAMPLING_PORT_ID_TYPE s_id = 0;
    RETURN_CODE_TYPE ret;

    subject = "the creation";
    CREATE_QUEUING_PORT(qout_small, MESSAGE_SIZE, QOUT_SOURCE, SOURCE,
                        qout_discipline, &qout, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_CREATE_01: QOUT", ret);
    CREATE_QUEUING_PORT(qin_name, MESSAGE_SIZE, QIN_DESTINATION, DESTINATION,
                        qin_discipline, &qin, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_CREATE_01: QIN", ret);
    CREATE_SAMPLING_PORT(sout_name, MESSAGE_SIZE, SOURCE, REFRESH, &sout,
                         &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_01: SOUT", ret);
    CREATE_SAMPLING_PORT(sin_small, MESSAGE_SIZE, DESTINATION, REFRESH, &sin,
                         &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_01: SIN", ret);
    CREATE_SAMPLING_PORT(long_out_name, LONG_SIZE, SOURCE, REFRESH, &long_out,
                         &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_01: LONG_OUT", ret);
    CREATE_SAMPLING_PORT(long_in_name, LONG_SIZE, DESTINATION, REFRESH,
                         &long_in, &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_01: LONG_IN", ret);

    subject = "the port exists already";
    CREATE_QUEUING_PORT(qout_name, MESSAGE_SIZE, QOUT_SOURCE, SOURCE,
                        qout_discipline, &q_id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_05", ret, NO_ACTION);
    CREATE_SAMPLING_PORT(sin_name, MESSAGE_SIZE, DESTINATION, REFRESH, &s_id,
                         &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_05", ret, NO_ACTION);

    subject = "the identifier of a port";
    GET_QUEUING_PORT_ID(qout_name, &q_id, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_ID_01", ret);
    check("HLRQ_PORT_POK_PORT_QUEUING_ID_01: QOUT", q_id, qout);
    GET_QUEUING_PORT_ID(qin_name, &q_id, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_ID_01", ret);
    check("HLRQ_PORT_POK_PORT_QUEUING_ID_01: QIN", q_id, qin);
    GET_SAMPLING_PORT_ID(sin_name, &s_id, &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_ID_01", ret);
    check("HLRQ_PORT_POK_PORT_SAMPLING_ID_01: SIN", s_id, sin);
}

// A process can't wait before the partition is in the NORMAL mode.
static void no_wait_before_normal_mode(void)
{
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = MESSAGE_SIZE;
    RETURN_CODE_TYPE ret;

    subject = "the initialization mode";
    RECEIVE_QUEUING_MESSAGE(qin, TIME_OUT, (MESSAGE_ADDR_TYPE) message,
                            &length, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11", ret, INVALID_MODE);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11: the length", length, 0);
}

// In NORMAL mode, no port can be created any more.
static void no_creation_in_normal_mode(void)
{
    QUEUING_PORT_ID_TYPE q_id = 0;
    SAMPLING_PORT_ID_TYPE s_id = 0;
    RETURN_CODE_TYPE ret;

    subject = "in NORMAL mode";
    CREATE_QUEUING_PORT(unused_q_name, MESSAGE_SIZE, 1, SOURCE, FIFO, &q_id,
                        &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CREATE_07", ret, INVALID_MODE);
    GET_QUEUING_PORT_ID(unused_q_name, &q_id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_ID_03", ret, INVALID_CONFIG);
    CREATE_SAMPLING_PORT(unused_s_name, MESSAGE_SIZE, SOURCE, REFRESH, &s_id,
                         &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_03", ret, INVALID_MODE);
    GET_SAMPLING_PORT_ID(unused_s_name, &s_id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_ID_03", ret, INVALID_CONFIG);
}

// What GET_QUEUING_PORT_STATUS() says of a port besides its messages.
static void status_of_queues(void)
{
    QUEUING_PORT_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;

    subject = "the status of QOUT";
    GET_QUEUING_PORT_STATUS(qout, &status, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01", ret);
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: MAX_NB_MESSAGE",
          status.MAX_NB_MESSAGE, QOUT_SOURCE);
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: MAX_MESSAGE_SIZE",
          status.MAX_MESSAGE_SIZE, MESSAGE_SIZE);
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: PORT_DIRECTION",
          (int64_t) status.PORT_DIRECTION, (int64_t) SOURCE);
    subject = "the status of QIN";
    GET_QUEUING_PORT_STATUS(qin, &status, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01", ret);
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: MAX_NB_MESSAGE",
          status.MAX_NB_MESSAGE, QIN_DESTINATION);
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: MAX_MESSAGE_SIZE",
          status.MAX_MESSAGE_SIZE, MESSAGE_SIZE);
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: PORT_DIRECTION",
          (int64_t) status.PORT_DIRECTION, (int64_t) DESTINATION);
}

/*
	The messages arrive whole. Five of the longest messages are in the queue
	at the same time: none may lie on another one.
*/
static void whole_messages(void)
{
    static const char letters[] = "abcde";
    char message[TEXT_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    RETURN_CODE_TYPE ret;
    size_t i;

    subject = "the longest messages from P1 to P2";
    for (i = 0; letters[i] != '\0'; i++) {
        (void) memset(message, letters[i], MESSAGE_SIZE);
        SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) message, MESSAGE_SIZE,
                             0, &ret);
        check_service("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", ret);
    }
    for (i = 0; letters[i] != '\0'; i++) {
        (void) memset(message, letters[i], MESSAGE_SIZE);
        ask(RECEIVE_WHOLE, 0, "");
        check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06: the length",
              answer.length, MESSAGE_SIZE);
        check_text("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06", answer.text,
                   message);
    }

    subject = "a short message from P2 to P1";
    ask(SEND_WHOLE, 0, "short");
    (void) memset(message, UNTOUCHED, MESSAGE_SIZE);
    message[MESSAGE_SIZE] = '\0';
    RECEIVE_QUEUING_MESSAGE(qin, 0, (MESSAGE_ADDR_TYPE) message, &length,
                            &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06", ret);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06: the length", length,
          (int64_t) strlen("short"));
    check_text("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06: no byte behind it",
               message, "short........");
}

// Three calls of SEND_QUEUING_MESSAGE() that a full queue doesn't take.
static void full_queue(void)
{
    LOCK_LEVEL_TYPE level = 0;
    SYSTEM_TIME_TYPE start;
    RETURN_CODE_TYPE ret;

    subject = "QOUT is full";
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12345");
    check_numbers(qout, QOUT_SOURCE, 0);
    ask(COUNT, 0, "");
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: the messages at P2",
          answer.length, QOUT_DESTINATION);

    SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) "x", 1, 0, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_SEND_10: no wait", ret,
              NOT_AVAILABLE);
    start = now();
    SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) "y", 1, TIME_OUT, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_SEND_07: 30 ms", ret, TIMED_OUT);
    check_duration("HLRQ_PORT_POK_PORT_QUEUING_SEND_02: 30 ms", start);
    LOCK_PREEMPTION(&level, &ret);
    check_service("LOCK_PREEMPTION()", ret);
    SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) "z", 1, TIME_OUT, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_SEND_11: preemption is locked", ret,
              INVALID_MODE);
    UNLOCK_PREEMPTION(&level, &ret);
    check_service("UNLOCK_PREEMPTION()", ret);

    subject = "QOUT is emptied";
    check_p2_received("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12345");
    check_numbers(qout, 0, 0);
}

// The same for RECEIVE_QUEUING_MESSAGE() and an empty queue.
static void empty_queue(void)
{
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = MESSAGE_SIZE;
    LOCK_LEVEL_TYPE level = 0;
    SYSTEM_TIME_TYPE start;
    RETURN_CODE_TYPE ret;

    subject = "QIN is empty";
    check_numbers(qin, 0, 0);
    RECEIVE_QUEUING_MESSAGE(qin, 0, (MESSAGE_ADDR_TYPE) message, &length,
                            &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10: no wait", ret,
              NOT_AVAILABLE);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10: the length", length, 0);

    length = MESSAGE_SIZE;
    start = now();
    RECEIVE_QUEUING_MESSAGE(qin, TIME_OUT, (MESSAGE_ADDR_TYPE) message,
                            &length, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08: 30 ms", ret, TIMED_OUT);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08: the length", length, 0);
    check_duration("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02: 30 ms", start);
    RECEIVE_QUEUING_MESSAGE(qin, 1, (MESSAGE_ADDR_TYPE) message, &length,
                            &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08: 1 ns", ret, TIMED_OUT);

    length = MESSAGE_SIZE;
    LOCK_PREEMPTION(&level, &ret);
    check_service("LOCK_PREEMPTION()", ret);
    RECEIVE_QUEUING_MESSAGE(qin, INFINITE_TIME_VALUE,
                            (MESSAGE_ADDR_TYPE) message, &length, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11: preemption is locked",
              ret, INVALID_MODE);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11: the length", length, 0);

    subject = "QIN has messages";
    p2_sends_each("12");
    check_numbers(qin, 2, 0);
    RECEIVE_QUEUING_MESSAGE(qin, INFINITE_TIME_VALUE,
                            (MESSAGE_ADDR_TYPE) message, &length, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_01: preemption is locked",
                  ret);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06: the first one", message[0],
          '1');
    UNLOCK_PREEMPTION(&level, &ret);
    check_service("UNLOCK_PREEMPTION()", ret);
    RECEIVE_QUEUING_MESSAGE(qin, INFINITE_TIME_VALUE,
                            (MESSAGE_ADDR_TYPE) message, &length, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_01", ret);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06: the second one", message[0],
          '2');
    check_received("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10: no third one", "");

    subject = "QIN and its source are full";
    p2_sends_each("1234567890");
    check_numbers(qin, QIN_DESTINATION, 0);
    ask(SEND_EACH, 0, "x");
    check_answer("HLRQ_PORT_POK_PORT_QUEUING_SEND_10: P2", NOT_AVAILABLE);
    check_received("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_02",
                   "1234567890");
}

/*
	A, B, C and D wait to send their letters to the full QOUT. P2 receives
	one message, which makes room for one letter, and then all. The
	arguments are the states after the first message, the five messages that
	P2 receives next, and the last three.
*/
static void waiting_senders(const char *states, const char *next,
                            const char *last)
{
    RETURN_CODE_TYPE ret;

    subject = "four processes wait to send";
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12345");
    start_waiters(true, WAITERS);
    check_states("HLRQ_PORT_POK_PORT_QUEUING_SEND_02", "----");
    check_numbers(qout, QOUT_SOURCE, WAITERS);
    SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) "x", 1, 0, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_SEND_10", ret, NOT_AVAILABLE);

    subject = "there is room for one of them";
    ask(RECEIVE_EACH, 1, "");
    check_text("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", answer.text, "1");
    check_states("HLRQ_PORT_POK_PORT_QUEUING_SEND_03", states);
    check_numbers(qout, QOUT_SOURCE, WAITERS - 1);

    // P2 receives exactly the five messages that the channel has now. As soon
    // as it takes one, P1 may send the next letter.
    subject = "there is room for all";
    ask(RECEIVE_EACH, QOUT_DESTINATION + QOUT_SOURCE, "");
    check_text("HLRQ_PORT_POK_PORT_QUEUING_SEND_06", answer.text, next);
    check_states("HLRQ_PORT_POK_PORT_QUEUING_SEND_06", "ssss");
    check_p2_received("HLRQ_PORT_POK_PORT_QUEUING_SEND_03", last);
    check_numbers(qout, 0, 0);
    stop_waiters();
}

/*
	A, B, C and D wait at the empty QIN. P2 sends one message, and then
	three more at once. The arguments are the states after the first one,
	and at the end.
*/
static void waiting_receivers(const char *first, const char *all)
{
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    RETURN_CODE_TYPE ret;

    subject = "four processes wait for a message";
    start_waiters(false, WAITERS);
    check_states("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02", "----");
    check_numbers(qin, 0, WAITERS);
    RECEIVE_QUEUING_MESSAGE(qin, 0, (MESSAGE_ADDR_TYPE) message, &length,
                            &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10", ret, NOT_AVAILABLE);

    subject = "a message comes for one of them";
    p2_sends_each("1");
    check_states("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_03", first);
    check_numbers(qin, 0, WAITERS - 1);

    subject = "messages come for all";
    p2_sends_each("234");
    check_states("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_03", all);
    check_numbers(qin, 0, 0);
    check_received("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01", "");
    stop_waiters();
}

/*
	A, whose time-out ends, and C, which is stopped, leave the queue. The
	messages go to the other two. B has the longest time-out.
*/
static void leaving_the_queue(void)
{
    RETURN_CODE_TYPE ret;

    subject = "one of four waiting processes has a time-out";
    time_out[A] = TIME_OUT;
    time_out[B] = LONGEST_TIME_OUT;
    start_waiters(false, WAITERS);
    TIMED_WAIT(2 * TIME_OUT, &ret);
    check_service("TIMED_WAIT()", ret);
    check_states("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08", "t---");
    check_numbers(qin, 0, WAITERS - 1);

    subject = "another one is stopped";
    STOP(waiter_pid[C], &ret);
    check_service("STOP()", ret);
    check_numbers(qin, 0, WAITERS - 2);
    p2_sends_each("12");
    check_states("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_03", "t1-2");
    check_numbers(qin, 0, 0);
    stop_waiters();
}

// The error handler can't wait, neither at a full nor at an empty queue.
static void no_wait_in_error_handler(void)
{
    char text[] = "test";
    RETURN_CODE_TYPE ret;

    subject = "in the error handler";
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12345");
    handler_send = NOT_CALLED;
    handler_receive = NOT_CALLED;
    RAISE_APPLICATION_ERROR(APPLICATION_ERROR, (MESSAGE_ADDR_TYPE) text,
                            (ERROR_MESSAGE_SIZE_TYPE) sizeof(text), &ret);
    check_service("RAISE_APPLICATION_ERROR()", ret);
    check("HLRQ_PORT_POK_PORT_QUEUING_SEND_11", handler_send,
          (int64_t) INVALID_MODE);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11", handler_receive,
          (int64_t) INVALID_MODE);
    check_p2_received("HLRQ_PORT_POK_PORT_QUEUING_SEND_11", "12345");
}

// Messages that are empty or too long, and ports of the wrong direction.
static void wrong_queuing_arguments(void)
{
    char message[MESSAGE_SIZE + 1] = "";
    MESSAGE_SIZE_TYPE length = 0;
    const pok_time_t no_wait = 0;
    RETURN_CODE_TYPE ret;

    subject = "a message of 0 bytes";
    SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) message, 0, 0, &ret);
    check_ret("SEND_QUEUING_MESSAGE()", ret, INVALID_PARAM);
    // The service refuses this length itself. The kernel has to refuse it too.
    check("HLRQ_PORT_POK_PORT_QUEUING_SEND_09",
          pok_port_queuing_send(kernel_id(qout), message, 0, &no_wait), EINVAL);
    subject = "a message of -1 bytes";
    SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) message, -1, 0, &ret);
    check_ret("SEND_QUEUING_MESSAGE()", ret, INVALID_PARAM);
    subject = "a message that is too long by one byte";
    SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) message, MESSAGE_SIZE + 1,
                         0, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_SEND_09", ret, INVALID_CONFIG);

    subject = "the port has the other direction";
    SEND_QUEUING_MESSAGE(qin, (const APEX_BYTE *) message, 1, 0, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_SEND_08", ret, INVALID_MODE);
    RECEIVE_QUEUING_MESSAGE(qout, 0, (MESSAGE_ADDR_TYPE) message, &length,
                            &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09", ret, INVALID_MODE);
    CLEAR_QUEUING_PORT(qout, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_03", ret, INVALID_MODE);

    subject = "nothing has been sent";
    check_p2_received("HLRQ_PORT_POK_PORT_QUEUING_SEND_09", "");
}

// Identifiers of no created queuing port.
static void wrong_queuing_identifiers(void)
{
    static const char *const names[] = {
        "the smallest identifier",
        "the identifier -1",
        "the identifier 0",
        "a port that isn't created",
        "a port that doesn't exist",
        "an identifier with the low 8 bits of QOUT",
        "an identifier with the low 8 bits of QIN",
        "an identifier with the low 16 bits of QOUT",
        "an identifier with the low 16 bits of QIN",
    };
    const QUEUING_PORT_ID_TYPE ids[] = {
        INT32_MIN, -1, 0, UNUSED_Q_ID, NO_Q_ID, qout + SAME_8_BITS,
        qin + SAME_8_BITS, qout + SAME_16_BITS, qin + SAME_16_BITS,
    };
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    QUEUING_PORT_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;
    size_t i;

    for (i = 0; i < (sizeof(ids) / sizeof(ids[0])); i++) {
        subject = names[i];
        SEND_QUEUING_MESSAGE(ids[i], (const APEX_BYTE *) "x", 1, 0, &ret);
        check_ret("HLRQ_PORT_POK_PORT_QUEUING_SEND_04", ret, INVALID_PARAM);
        RECEIVE_QUEUING_MESSAGE(ids[i], 0, (MESSAGE_ADDR_TYPE) message,
                                &length, &ret);
        check_ret("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_04", ret, INVALID_PARAM);
        GET_QUEUING_PORT_STATUS(ids[i], &status, &ret);
        check_ret("HLRQ_PORT_POK_PORT_QUEUING_STATUS_03", ret, INVALID_PARAM);
        CLEAR_QUEUING_PORT(ids[i], &ret);
        check_ret("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_02", ret, INVALID_PARAM);
    }
    subject = "nothing has been sent";
    check_p2_received("HLRQ_PORT_POK_PORT_QUEUING_SEND_04", "");
}

/*
	Addresses that aren't in the memory of the partition: the kernel may
	neither read nor write there. The services of ARINC 653 give the kernel
	addresses of their own for most arguments, so the test makes the system
	calls itself.
*/
static void wrong_queuing_addresses(void)
{
    pok_port_queuing_create_arg_t create = {
        .message_size = MESSAGE_SIZE,
        .max_nb_message = 1,
        .direction = POK_PORT_DIRECTION_OUT,
        .discipline = POK_QUEUING_DISCIPLINE_FIFO,
    };
    char message[MESSAGE_SIZE] = "";
    pok_port_size_t length = 0;
    pok_port_id_t id = 0;
    const pok_time_t no_wait = 0;
    MESSAGE_SIZE_TYPE service_length = 0;
    RETURN_CODE_TYPE ret;

    subject = "an address outside of the partition";
    check("HLRQ_PORT_POK_PORT_QUEUING_CREATE_03: the name",
          pok_port_queuing_create_packed(NULL, &create, &id), EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_02",
          pok_port_queuing_create_packed(unused_q_name, NULL, &id), EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_CREATE_03: the identifier",
          pok_port_queuing_create_packed(unused_q_name, &create, NULL), EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_ID_02: the name",
          pok_port_queuing_id(NULL, &id), EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_ID_02: the identifier",
          pok_port_queuing_id(qout_name, NULL), EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_02",
          pok_port_queuing_status(kernel_id(qout), NULL), EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_SEND_05: the message",
          pok_port_queuing_send(kernel_id(qout), NULL, 1, &no_wait), EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_SEND_05: the time-out",
          pok_port_queuing_send(kernel_id(qout), message, 1, NULL), EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05: the message",
          pok_port_queuing_receive(kernel_id(qin), &no_wait, NULL, &length),
          EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05: the length",
          pok_port_queuing_receive(kernel_id(qin), &no_wait, message, NULL),
          EFAULT);
    check("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05: the time-out",
          pok_port_queuing_receive(kernel_id(qin), NULL, message, &length),
          EFAULT);
    // ARINC 653 has no return code for this. JetOS returns INVALID_CONFIG.
    SEND_QUEUING_MESSAGE(qout, NULL, 1, 0, &ret);
    check_ret("SEND_QUEUING_MESSAGE()", ret, INVALID_CONFIG);
    RECEIVE_QUEUING_MESSAGE(qin, 0, NULL, &service_length, &ret);
    check_ret("RECEIVE_QUEUING_MESSAGE()", ret, INVALID_CONFIG);

    /*
	MISRA C:2025 Rule 10.5 deviation: only a cast gives the kernel a
	discipline that doesn't exist (libarinc653 refuses it before).
    */
    subject = "a discipline that doesn't exist";
    create.discipline = (pok_queuing_discipline_e) NO_VALUE;
    check("HLRQ_PORT_POK_PORT_QUEUING_CREATE_06",
          pok_port_queuing_create_packed(unused_q_name, &create, &id), EINVAL);
}

/*
	Reads SIN and checks everything that the service gives, also that no
	byte behind the message is written: want has UNTOUCHED there.
*/
static void check_sample(const char *name, const char *want, size_t length,
                         VALIDITY_TYPE validity)
{
    char message[TEXT_SIZE] = "";
    MESSAGE_SIZE_TYPE got_length = 0;
    // The opposite of what the service and the system call have to store.
    VALIDITY_TYPE got_validity = VALID;
    pok_bool_t kernel_validity = TRUE;
    pok_port_size_t kernel_length = 0;
    pok_bool_t want_validity = FALSE;
    SAMPLING_PORT_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;

    if (validity == VALID) {
        got_validity = INVALID;
        kernel_validity = FALSE;
        want_validity = TRUE;
    }
    (void) memset(message, UNTOUCHED, MESSAGE_SIZE);
    READ_SAMPLING_MESSAGE(sin, (MESSAGE_ADDR_TYPE) message, &got_length,
                          &got_validity, &ret);
    check_service(name, ret);
    check_text(name, message, want);
    check(name, got_length, (int64_t) length);
    check(name, (int64_t) got_validity, (int64_t) validity);
    check(name,
          pok_port_sampling_read(kernel_id(sin), message, &kernel_length,
                                 &kernel_validity), EOK);
    check_true(name, kernel_validity == want_validity);
    GET_SAMPLING_PORT_STATUS(sin, &status, &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01", ret);
    check("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01: LAST_MSG_VALIDITY",
          (int64_t) status.LAST_MSG_VALIDITY, (int64_t) validity);
}

// SIN has no message. The arguments of the service hold something else before.
static void check_no_sample(void)
{
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = MESSAGE_SIZE;
    VALIDITY_TYPE validity = VALID;
    SAMPLING_PORT_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;

    READ_SAMPLING_MESSAGE(sin, (MESSAGE_ADDR_TYPE) message, &length, &validity,
                          &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_READ_02", ret, NO_ACTION);
    check("HLRQ_PORT_POK_PORT_SAMPLING_READ_02: the length", length, 0);
    check("HLRQ_PORT_POK_PORT_SAMPLING_READ_02: the validity",
          (int64_t) validity, (int64_t) INVALID);
    GET_SAMPLING_PORT_STATUS(sin, &status, &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01", ret);
    check("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01: LAST_MSG_VALIDITY",
          (int64_t) status.LAST_MSG_VALIDITY, (int64_t) INVALID);
}

static void p2_writes(const char *text)
{
    ask(WRITE, 0, text);
    check_answer("HLRQ_PORT_POK_PORT_SAMPLING_WRITE_01: P2", NO_ERROR);
}

// What GET_SAMPLING_PORT_STATUS() says of a port besides the validity.
static void status_of_samples(void)
{
    SAMPLING_PORT_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;

    subject = "the status of SOUT";
    GET_SAMPLING_PORT_STATUS(sout, &status, &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01", ret);
    check("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01: PORT_DIRECTION",
          (int64_t) status.PORT_DIRECTION, (int64_t) SOURCE);
    subject = "the status of SIN";
    GET_SAMPLING_PORT_STATUS(sin, &status, &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01", ret);
    check("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01: PORT_DIRECTION",
          (int64_t) status.PORT_DIRECTION, (int64_t) DESTINATION);
    check("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01: MAX_MESSAGE_SIZE",
          status.MAX_MESSAGE_SIZE, MESSAGE_SIZE);
    check("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01: REFRESH_PERIOD",
          status.REFRESH_PERIOD, REFRESH);
}

// The samples that P1 reads: none, new ones, the latest one, an old one.
static void samples_of_p2(void)
{
    RETURN_CODE_TYPE ret;

    subject = "P2 has written nothing";
    check("HLRQ_PORT_POK_PORT_SAMPLING_CHECK_03",
          pok_port_sampling_check(kernel_id(sin)), ENOMSG);
    check_no_sample();

    subject = "P2 has written a message";
    p2_writes("first");
    check("HLRQ_PORT_POK_PORT_SAMPLING_CHECK_01",
          pok_port_sampling_check(kernel_id(sin)), EOK);
    check("HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_01",
          pok_port_sampling_check(kernel_id(sin)), ENOMSG);
    check_sample("HLRQ_PORT_POK_PORT_SAMPLING_READ_01", "first........",
                 strlen("first"), VALID);
    subject = "the same message again";
    check_sample("HLRQ_PORT_POK_PORT_SAMPLING_READ_01", "first........",
                 strlen("first"), VALID);

    subject = "P2 has written three messages";
    p2_writes("second");
    // FALSE stands for a new message: it is EOK, the result of the kernel.
    check_true("SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA()",
               SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA(sin) == FALSE);
    p2_writes("no");
    p2_writes("the longest 1");
    check_sample("HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01",
                 "the longest 1", MESSAGE_SIZE, VALID);

    subject = "the message is older than the refresh period";
    TIMED_WAIT(REFRESH, &ret);
    check_service("TIMED_WAIT()", ret);
    check_sample("HLRQ_PORT_POK_PORT_SAMPLING_READ_04", "the longest 1",
                 MESSAGE_SIZE, INVALID);

    subject = "a new message after the old one";
    p2_writes("new");
    check_sample("HLRQ_PORT_POK_PORT_SAMPLING_READ_01", "new..........",
                 strlen("new"), VALID);
}

// P2 reads SOUT: want is the latest message, "" is none.
static void check_p2_reads(const char *name, const char *want)
{
    ask(READ, 0, "");
    check_answer(name, NO_ERROR);
    check_text(name, answer.text, want);
    check(name, answer.length, (int64_t) strlen(want));
    check(name, answer.validity, (int64_t) VALID);
}

static void p1_writes(const char *text)
{
    RETURN_CODE_TYPE ret;

    WRITE_SAMPLING_MESSAGE(sout, (const APEX_BYTE *) text,
                           (MESSAGE_SIZE_TYPE) strlen(text), &ret);
    check_service("HLRQ_PORT_POK_PORT_SAMPLING_WRITE_01", ret);
}

// The samples that P1 writes, and the ones that the kernel has to refuse.
static void samples_of_p1(void)
{
    char message[MESSAGE_SIZE + 1] = "";
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    RETURN_CODE_TYPE ret;

    subject = "P1 has written nothing";
    ask(READ, 0, "");
    check_answer("HLRQ_PORT_POK_PORT_SAMPLING_READ_02: P2", NO_ACTION);

    subject = "P1 has written two messages";
    p1_writes("old");
    p1_writes("hello");
    check_p2_reads("HLRQ_PORT_POK_PORT_SAMPLING_WRITE_01", "hello");

    subject = "a message of 0 bytes";
    WRITE_SAMPLING_MESSAGE(sout, (const APEX_BYTE *) message, 0, &ret);
    check_ret("WRITE_SAMPLING_MESSAGE()", ret, INVALID_PARAM);
    check("HLRQ_PORT_POK_PORT_SAMPLING_WRITE_03",
          pok_port_sampling_write(kernel_id(sout), message, 0), EINVAL);
    subject = "a message of -1 bytes";
    WRITE_SAMPLING_MESSAGE(sout, (const APEX_BYTE *) message, -1, &ret);
    check_ret("WRITE_SAMPLING_MESSAGE()", ret, INVALID_PARAM);
    subject = "a message that is too long by one byte";
    WRITE_SAMPLING_MESSAGE(sout, (const APEX_BYTE *) message, MESSAGE_SIZE + 1,
                           &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_WRITE_03", ret, INVALID_CONFIG);

    subject = "the port has the other direction";
    WRITE_SAMPLING_MESSAGE(sin, (const APEX_BYTE *) "x", 1, &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_WRITE_04", ret, INVALID_MODE);
    READ_SAMPLING_MESSAGE(sout, (MESSAGE_ADDR_TYPE) message, &length,
                          &validity, &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_READ_05", ret, INVALID_MODE);
    check("HLRQ_PORT_POK_PORT_SAMPLING_CHECK_04",
          pok_port_sampling_check(kernel_id(sout)), ENOTSUP);

    subject = "the message is still there";
    check_p2_reads("HLRQ_PORT_POK_PORT_SAMPLING_WRITE_03", "hello");
}

/*
	Reads the message that is in the channel of P1 into the place `to` of a
	buffer. Returns whether it is the long message from the place `from` on,
	with `length` bytes, and the bytes before and behind it are untouched.
*/
static bool is_received(size_t from, size_t to, MESSAGE_SIZE_TYPE length)
{
    static APEX_BYTE long_buffer[PLACES + (size_t) LONG_SIZE + PLACES];
    // Behind the bytes that are compared.
    const size_t end = to + (size_t) length + PLACES;
    MESSAGE_SIZE_TYPE got = 0;
    VALIDITY_TYPE validity = INVALID;
    RETURN_CODE_TYPE ret;
    bool is_same;

    for (size_t i = 0U; i < end; i++) {
        long_buffer[i] = (APEX_BYTE) UNTOUCHED;
    }
    READ_SAMPLING_MESSAGE(long_in, &long_buffer[to], &got, &validity, &ret);
    is_same = (ret == NO_ERROR) && (got == length);
    for (size_t i = 0U; i < end; i++) {
        APEX_BYTE want = (APEX_BYTE) UNTOUCHED;

        if ((i >= to) && (i < (to + (size_t) length))) {
            want = long_message[from + i - to];
        }
        if (long_buffer[i] != want) {
            is_same = false;
        }
    }
    return is_same;
}

/*
	Sends a message of P1 to itself, from the place `from` of the message to
	the place `to` of the buffer. The kernel copies it twice.
*/
static bool is_copied(size_t from, size_t to, MESSAGE_SIZE_TYPE length)
{
    RETURN_CODE_TYPE ret;

    WRITE_SAMPLING_MESSAGE(long_out, &long_message[from], length, &ret);
    return (ret == NO_ERROR) && is_received(from, to, length);
}

#if defined(__x86_64__)
/*
	A partition can set the direction flag of the processor before it calls
	the kernel: the instructions with which the kernel copies a message
	would go downwards. The kernel has to clear the flag.

	MISRA C:2025 Dir 1.2 and Dir 4.3 deviation: C knows nothing of this
	flag, so the function sets and clears it in assembly.
*/
static void direction_flag(void)
{
    const pok_port_id_t id = kernel_id(long_out);
    int32_t ret;

    subject = "the direction flag is set";
    __asm__ volatile("std" : : : "cc");
    ret = pok_port_sampling_write(id, long_message, LONG_SIZE);
    __asm__ volatile("cld" : : : "cc");
    check("LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01", ret, EOK);
    check_true("LLRQ_INTERRUPT_ENTRIES_INTERRUPT_COMMON_01: the message",
               is_received(0U, 0U, LONG_SIZE));
}
#endif

// Messages of many lengths, from and to many places.
static void long_messages(void)
{
    int32_t wrong = 0;

    for (size_t i = 0U; i < sizeof(long_message); i++) {
        long_message[i] = (APEX_BYTE) (i % LONG_VALUES);
    }

    subject = "1 to 64 bytes, from and to each place";
    for (MESSAGE_SIZE_TYPE length = 1; length <= SHORT_SIZE; length++) {
        for (size_t place = 0U; place < PLACES; place++) {
            if (!is_copied(place, PLACES - 1U - place, length)) {
                wrong++;
            }
        }
    }
    check(HLR_COPY, wrong, 0);

    subject = "8192 bytes, from and to each place";
    wrong = 0;
    for (size_t place = 0U; place < PLACES; place++) {
        if (!is_copied(place, PLACES - 1U - place, LONG_SIZE)) {
            wrong++;
        }
    }
    check(HLR_COPY, wrong, 0);

#if defined(__x86_64__)
    direction_flag();
#endif
}

// Identifiers of no created sampling port.
static void wrong_sampling_identifiers(void)
{
    static const char *const names[] = {
        "the smallest identifier",
        "the identifier -1",
        "the identifier 0",
        "a port that isn't created",
        "a port that doesn't exist",
        "an identifier with the low 8 bits of SOUT",
        "an identifier with the low 8 bits of SIN",
        "an identifier with the low 16 bits of SOUT",
        "an identifier with the low 16 bits of SIN",
    };
    const SAMPLING_PORT_ID_TYPE ids[] = {
        INT32_MIN, -1, 0, UNUSED_S_ID, NO_S_ID, sout + SAME_8_BITS,
        sin + SAME_8_BITS, sout + SAME_16_BITS, sin + SAME_16_BITS,
    };
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    SAMPLING_PORT_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;
    size_t i;

    for (i = 0; i < (sizeof(ids) / sizeof(ids[0])); i++) {
        subject = names[i];
        WRITE_SAMPLING_MESSAGE(ids[i], (const APEX_BYTE *) "x", 1, &ret);
        check_ret("HLRQ_PORT_POK_PORT_SAMPLING_WRITE_02", ret, INVALID_PARAM);
        READ_SAMPLING_MESSAGE(ids[i], (MESSAGE_ADDR_TYPE) message, &length,
                              &validity, &ret);
        check_ret("HLRQ_PORT_POK_PORT_SAMPLING_READ_03", ret, INVALID_PARAM);
        GET_SAMPLING_PORT_STATUS(ids[i], &status, &ret);
        check_ret("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_02", ret, INVALID_PARAM);
        // TRUE stands for no new message, or an error.
        check_true("SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA()",
                   SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA(ids[i]) == TRUE);
    }
    subject = "a port that isn't created";
    check("HLRQ_PORT_POK_PORT_SAMPLING_CHECK_02",
          pok_port_sampling_check(kernel_id(UNUSED_S_ID)), EBADF);
}

/*
	Addresses that aren't in the memory of the partition, for the creation
	of a sampling port. The kernel looks at the mode of the partition first,
	so this has to come before the NORMAL mode.
*/
static void wrong_addresses_of_creation(void)
{
    const pok_time_t refresh = REFRESH;
    pok_port_id_t id = 0;

    subject = "an address outside of the partition";
    check("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_02: the name",
          pok_port_sampling_create(NULL, MESSAGE_SIZE, POK_PORT_DIRECTION_OUT,
                                   &refresh, &id), EFAULT);
    check("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_02: the refresh period",
          pok_port_sampling_create(unused_s_name, MESSAGE_SIZE,
                                   POK_PORT_DIRECTION_OUT, NULL, &id), EFAULT);
    check("HLRQ_PORT_POK_PORT_SAMPLING_CREATE_02: the identifier",
          pok_port_sampling_create(unused_s_name, MESSAGE_SIZE,
                                   POK_PORT_DIRECTION_OUT, &refresh, NULL),
          EFAULT);
}

// The same as wrong_queuing_addresses(), for the sampling ports.
static void wrong_sampling_addresses(void)
{
    char message[MESSAGE_SIZE] = "";
    pok_port_size_t length = 0;
    pok_bool_t validity = FALSE;
    pok_port_id_t id = 0;
    MESSAGE_SIZE_TYPE service_length = 0;
    VALIDITY_TYPE service_validity = INVALID;
    RETURN_CODE_TYPE ret;

    subject = "an address outside of the partition";
    check("HLRQ_PORT_POK_PORT_SAMPLING_ID_02: the name",
          pok_port_sampling_id(NULL, &id), EFAULT);
    check("HLRQ_PORT_POK_PORT_SAMPLING_ID_02: the identifier",
          pok_port_sampling_id(sout_name, NULL), EFAULT);
    check("HLRQ_PORT_POK_PORT_SAMPLING_STATUS_03",
          pok_port_sampling_status(kernel_id(sout), NULL), EFAULT);
    check("HLRQ_PORT_POK_PORT_SAMPLING_WRITE_05",
          pok_port_sampling_write(kernel_id(sout), NULL, 1), EFAULT);
    check("HLRQ_PORT_POK_PORT_SAMPLING_READ_06: the message",
          pok_port_sampling_read(kernel_id(sin), NULL, &length, &validity),
          EFAULT);
    check("HLRQ_PORT_POK_PORT_SAMPLING_READ_06: the length",
          pok_port_sampling_read(kernel_id(sin), message, NULL, &validity),
          EFAULT);
    check("HLRQ_PORT_POK_PORT_SAMPLING_READ_06: the validity",
          pok_port_sampling_read(kernel_id(sin), message, &length, NULL),
          EFAULT);
    WRITE_SAMPLING_MESSAGE(sout, NULL, 1, &ret);
    check_ret("WRITE_SAMPLING_MESSAGE()", ret, INVALID_CONFIG);
    READ_SAMPLING_MESSAGE(sin, NULL, &service_length, &service_validity, &ret);
    check_ret("READ_SAMPLING_MESSAGE()", ret, INVALID_CONFIG);
}

/*
	CLEAR_QUEUING_PORT() discards the messages of QIN, and nothing else: the
	messages that its source still holds come next, and a process that waits
	gets the next message.
*/
static void clear_queue(void)
{
    RETURN_CODE_TYPE ret;

    subject = "QIN is cleared";
    p2_sends_each("12");
    CLEAR_QUEUING_PORT(qin, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_01", ret);
    check_numbers(qin, 0, 0);
    p2_sends_each("3");
    check_received("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_01", "3");

    subject = "QIN is cleared while a process waits";
    start_waiters(false, 1);
    CLEAR_QUEUING_PORT(qin, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_01", ret);
    check_numbers(qin, 0, 1);
    p2_sends_each("4");
    check_states("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_05", "4---");
    stop_waiters();
    check_received("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01", "");

    subject = "QIN is cleared while its source has messages";
    p2_sends_each("1234567890");
    CLEAR_QUEUING_PORT(qin, &ret);
    check_service("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_01", ret);
    check_received("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_04", "90");
    ask(SEND_EACH, 0, "x");
    check_answer("HLRQ_PORT_POK_PORT_QUEUING_SEND_01: P2", NO_ERROR);
    check_received("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06", "x");
}

/*
	P2 clears QOUT while P1 holds two messages. They go to P2 at once, so
	the channel has room for three more messages. A fourth one would take
	the place of a message that P2 hasn't received yet.
*/
static void clear_while_the_source_has_room(void)
{
    RETURN_CODE_TYPE ret;

    subject = "P2 clears QOUT while P1 holds two messages";
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "1234");
    ask(CLEAR, 0, "");
    check_answer("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_01: P2", NO_ERROR);
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "567");
    SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) "8", 1, 0, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_SEND_10", ret, NOT_AVAILABLE);
    check_p2_received("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_04", "34567");
}

/*
	P2 clears QOUT while the queue and its source are full and A waits to
	send. P2 loses "12", which it has. It gets the messages that P1 still
	holds, and A has room.
*/
static void clear_while_a_process_sends(void)
{
    subject = "P2 clears QOUT while a process waits to send";
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12345");
    start_waiters(true, 1);
    check_states("HLRQ_PORT_POK_PORT_QUEUING_SEND_02", "----");
    ask(CLEAR, 0, "");
    check_answer("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_01: P2", NO_ERROR);
    check_states("HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02", "s---");
    // P2 has "34", and P1 "5" and "A".
    ask(COUNT, 0, "");
    check("HLRQ_PORT_POK_PORT_QUEUING_STATUS_01: the messages at P2",
          answer.length, QOUT_DESTINATION);
    check_numbers(qout, 2, 0);
    check_p2_received("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_04", "345A");
    check_numbers(qout, 0, 0);
    stop_waiters();
}

/*
	P2 restarts. Until it creates its ports again, P1 may send as much as it
	likes: the messages are lost. The sample of P2 that P1 hasn't read is
	withdrawn, so P1 reads the one before it again. A waits for a message of
	P2 all the time.
*/
static void restart_without_receiver(void)
{
    char message[TEXT_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    RETURN_CODE_TYPE ret;

    subject = "P2 has restarted, without QOUT";
    start_waiters(false, 1);
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12");
    p2_writes("read");
    check_sample("HLRQ_PORT_POK_PORT_SAMPLING_READ_01", "read.........",
                 strlen("read"), VALID);
    p2_writes("not read");
    restart_p2();
    send_each("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_04",
              "3456789");
    check_numbers(qout, 0, 0);

    subject = "P2 has created its ports again";
    create_ports_of_p2();
    check_p2_received("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01", "");
    // The restart has taken some time: the validity doesn't matter here.
    READ_SAMPLING_MESSAGE(sin, (MESSAGE_ADDR_TYPE) message, &length, &validity,
                          &ret);
    check_service("HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01", ret);
    check_text("HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01", message,
               "read");
    check("HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01", length,
          (int64_t) strlen("read"));
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12");
    check_p2_received("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12");
    check_states("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02", "----");
    p2_sends_each("3");
    check_states("HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06", "3---");
    stop_waiters();
}

/*
	P2 restarts while its queue and its source are full and A waits to send.
	The messages that P2 had are lost. As soon as P2 has its port again, it
	gets those that P1 still holds, and A has room. P2 had messages for P1,
	too: P1 receives those that are in its own queue.
*/
static void restart_with_full_queues(void)
{
    subject = "P2 restarts while a process waits to send";
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12345");
    start_waiters(true, 1);
    check_numbers(qout, QOUT_SOURCE, 1);
    p2_sends_each("1234567890");
    restart_p2();
    check_received("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01",
                   "12345678");

    subject = "P2 has created its ports again";
    create_ports_of_p2();
    check_received("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01: QIN", "");
    check_states("HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02", "s---");
    check_p2_received("HLRQ_PORT_POK_PORT_QUEUING_CREATE_08", "345A");
    check_numbers(qout, 0, 0);
    stop_waiters();
}

/*
	P1 restarts while QOUT is full: P2 receives what is in its own queue
	already. The rest of the test is in the second start.
*/
static void restart_p1(void)
{
    RETURN_CODE_TYPE ret;

    subject = "P1 restarts";
    p2_writes("before");
    check_sample("HLRQ_PORT_POK_PORT_SAMPLING_READ_01", "before.......",
                 strlen("before"), VALID);
    send_each("HLRQ_PORT_POK_PORT_QUEUING_SEND_01", "12345");
    SET_PARTITION_MODE(WARM_START, &ret);
    check_service("SET_PARTITION_MODE(WARM_START)", ret);
}

static void first_start(void)
{
    find_p2();
    create_ports_of_p2();
    no_creation_in_normal_mode();

    status_of_queues();
    whole_messages();
    full_queue();
    empty_queue();
    // First come, first served.
    waiting_senders("s---", "2345A", "BCD");
    // By priority: B, D, A, C.
    waiting_receivers("-1--", "3142");
    leaving_the_queue();
    no_wait_in_error_handler();
    wrong_queuing_arguments();
    wrong_queuing_identifiers();
    wrong_queuing_addresses();

    status_of_samples();
    samples_of_p2();
    samples_of_p1();
    long_messages();
    wrong_sampling_identifiers();
    wrong_sampling_addresses();

    clear_queue();
    restart_without_receiver();
    restart_p1();
}

static void second_start(void)
{
    // By priority: B, D, A, C.
    waiting_senders("-s--", "2345B", "DAC");
    // First come, first served.
    waiting_receivers("1---", "1234");
    leaving_the_queue();
    clear_while_the_source_has_room();
    clear_while_a_process_sends();
    restart_with_full_queues();

    subject = "the whole test";
    check("errors that the test hasn't raised", other_errors, 0);
    ask(FINISH, 0, "");
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
}

/*
	The ports of the first start are gone. P2 receives the messages that are
	in its queue. P1 hasn't created QOUT again, so the messages that it held
	at its restart don't follow, not even when P2 clears its port. What P2
	sends now is lost.
*/
static void ports_are_gone(void)
{
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    QUEUING_PORT_ID_TYPE q_id = 0;
    SAMPLING_PORT_ID_TYPE s_id = 0;
    RETURN_CODE_TYPE ret;

    subject = "P1 has restarted, without its ports";
    GET_QUEUING_PORT_ID(qout_name, &q_id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_QUEUING_INIT_01", ret, INVALID_CONFIG);
    GET_SAMPLING_PORT_ID(sin_name, &s_id, &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_INIT_01", ret, INVALID_CONFIG);
    READ_SAMPLING_MESSAGE(1, (MESSAGE_ADDR_TYPE) message, &length, &validity,
                          &ret);
    check_ret("HLRQ_PORT_POK_PORT_SAMPLING_INIT_01: the identifier 1", ret,
              INVALID_PARAM);
    check_p2_received("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01",
                      "12");
    ask(CLEAR, 0, "");
    check_answer("HLRQ_PORT_POK_PORT_QUEUING_CLEAR_01: P2", NO_ERROR);
    check_p2_received("HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_03", "");
    ask(SEND_EACH, 0, "123456789012");
    check("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_04",
          answer.length, (int64_t) strlen("123456789012"));
}

// The new ports of the second start have no message.
static void ports_are_empty(void)
{
    subject = "P1 has created its ports again";
    check_received("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01: QIN", "");
    check_numbers(qout, 0, 0);
    check_p2_received("HLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01: QOUT",
                      "");
    check_no_sample();
}

static void driver(void)
{
    PARTITION_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;

    GET_PARTITION_STATUS(&status, &ret);
    if (status.START_CONDITION == PARTITION_RESTART) {
        second_start();
    } else {
        first_start();
    }
    STOP_SELF();
}

// Sends the letter of the process to QOUT, or receives a message of QIN.
static void wait_at_port(size_t i)
{
    static const char letters[] = "ABCD";
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    RETURN_CODE_TYPE ret;
    char result = IS_REFUSED;

    if (are_senders) {
        SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) &letters[i], 1,
                             time_out[i], &ret);
        if (ret == NO_ERROR) {
            result = HAS_SENT;
        }
    } else {
        RECEIVE_QUEUING_MESSAGE(qin, time_out[i], (MESSAGE_ADDR_TYPE) message,
                                &length, &ret);
        if ((ret == NO_ERROR) && (length == 1)) {
            result = message[0];
        }
    }
    if (ret == TIMED_OUT) {
        result = IS_TIMED_OUT;
    }
    state[i] = result;
    STOP_SELF();
}

static void waiter_a(void)
{
    wait_at_port(A);
}

static void waiter_b(void)
{
    wait_at_port(B);
}

static void waiter_c(void)
{
    wait_at_port(C);
}

static void waiter_d(void)
{
    wait_at_port(D);
}

/*
	DRIVER raises an error in no_wait_in_error_handler(). It goes on when
	the error handler has finished.
*/
static void error_handler(void)
{
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    ERROR_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;

    GET_ERROR_STATUS(&status, &ret);
    while (ret == NO_ERROR) {
        if (status.ERROR_CODE != APPLICATION_ERROR) {
            other_errors++;
        }
        GET_ERROR_STATUS(&status, &ret);
    }
    SEND_QUEUING_MESSAGE(qout, (const APEX_BYTE *) "x", 1, TIME_OUT, &ret);
    handler_send = (int32_t) ret;
    RECEIVE_QUEUING_MESSAGE(qin, TIME_OUT, (MESSAGE_ADDR_TYPE) message,
                            &length, &ret);
    handler_receive = (int32_t) ret;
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

// The channels to P2 for the commands and the answers.
static void create_control_ports(void)
{
    static const QUEUING_PORT_NAME_TYPE commands_name = "COMMANDS";
    static const QUEUING_PORT_NAME_TYPE answers_name = "ANSWERS";
    RETURN_CODE_TYPE ret;

    subject = "initialization";
    CREATE_QUEUING_PORT(commands_name, COMMAND_SIZE, CONTROL_MESSAGES, SOURCE,
                        FIFO, &commands, &ret);
    check_service("CREATE_QUEUING_PORT(COMMANDS)", ret);
    CREATE_QUEUING_PORT(answers_name, ANSWER_SIZE, CONTROL_MESSAGES,
                        DESTINATION, FIFO, &answers, &ret);
    check_service("CREATE_QUEUING_PORT(ANSWERS)", ret);
}

void main(void)
{
    PARTITION_STATUS_TYPE status = { 0 };
    PROCESS_ID_TYPE driver_pid;
    RETURN_CODE_TYPE ret;

    create_control_ports();
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_service("CREATE_ERROR_HANDLER()", ret);
    waiter_pid[A] = create_process("A", waiter_a, LOW_PRIORITY);
    waiter_pid[B] = create_process("B", waiter_b, HIGH_PRIORITY);
    waiter_pid[C] = create_process("C", waiter_c, LOW_PRIORITY);
    waiter_pid[D] = create_process("D", waiter_d, HIGH_PRIORITY);
    // None runs yet: this sets their time-outs.
    stop_waiters();
    driver_pid = create_process("DRIVER", driver, DRIVER_PRIORITY);
    START(driver_pid, &ret);
    check_service("START()", ret);

    GET_PARTITION_STATUS(&status, &ret);
    check_service("GET_PARTITION_STATUS()", ret);
    if (status.START_CONDITION == PARTITION_RESTART) {
        ports_are_gone();
        create_ports(PRIORITY, FIFO);
        ports_are_empty();
    } else {
        refused_queues();
        refused_samples();
        wrong_addresses_of_creation();
        create_ports(FIFO, PRIORITY);
        no_wait_before_normal_mode();
    }

    SET_PARTITION_MODE(NORMAL, &ret);
    check_service("SET_PARTITION_MODE(NORMAL)", ret);
    STOP_SELF();
}
