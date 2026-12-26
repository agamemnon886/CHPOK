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
	Test of the queuing and sampling ports, partition P2: the other end of
	the channels of P1. It does what P1 tells it to (ports.h) and answers
	with the result, and P1 checks it. So the whole test can be read in
	P1/src/main.c.

	P2 creates the ports that the test checks only when P1 says so: P1 looks
	first what happens while they don't exist, after a restart of P2.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/queueing.h>
#include <arinc653/sampling.h>
#include "../../ports.h"

#define STACK_BYTES 8192
#define HELPER_PRIORITY 10

static QUEUING_PORT_ID_TYPE commands;
static QUEUING_PORT_ID_TYPE answers;
static QUEUING_PORT_ID_TYPE qout;
static QUEUING_PORT_ID_TYPE qin;
static SAMPLING_PORT_ID_TYPE sout;
static SAMPLING_PORT_ID_TYPE sin;

// Whether P1 has already told P2 to create the ports of the test.
static bool are_ports_created;

static command_t command;
static answer_t answer;

static int32_t fails;

// Checks that a service of ARINC 653 has succeeded.
static void check_service(const char *name, RETURN_CODE_TYPE ret)
{
    if (ret == NO_ERROR) {
        (void) printf("TEST P2: %s: PASS\n", name);
    } else {
        (void) printf("TEST P2: %s: FAIL (got %d)\n", name, (int) ret);
        fails++;
    }
}

// Creates the ports that the test checks.
static void create_ports(void)
{
    static const QUEUING_PORT_NAME_TYPE qout_name = "QOUT";
    static const QUEUING_PORT_NAME_TYPE qin_name = "QIN";
    static const SAMPLING_PORT_NAME_TYPE sout_name = "SOUT";
    static const SAMPLING_PORT_NAME_TYPE sin_name = "SIN";
    RETURN_CODE_TYPE ret;

    CREATE_QUEUING_PORT(qout_name, MESSAGE_SIZE, QOUT_DESTINATION, DESTINATION,
                        FIFO, &qout, &ret);
    check_service("CREATE_QUEUING_PORT(QOUT)", ret);
    CREATE_QUEUING_PORT(qin_name, MESSAGE_SIZE, QIN_SOURCE, SOURCE, FIFO, &qin,
                        &ret);
    check_service("CREATE_QUEUING_PORT(QIN)", ret);
    CREATE_SAMPLING_PORT(sout_name, MESSAGE_SIZE, DESTINATION, REFRESH, &sout,
                         &ret);
    check_service("CREATE_SAMPLING_PORT(SOUT)", ret);
    CREATE_SAMPLING_PORT(sin_name, MESSAGE_SIZE, SOURCE, REFRESH, &sin, &ret);
    check_service("CREATE_SAMPLING_PORT(SIN)", ret);
    are_ports_created = true;
}

/*
	Sends a message to QIN for each character of the command, until QIN
	refuses one. The answer says how many QIN has taken.
*/
static void send_each(void)
{
    RETURN_CODE_TYPE ret = NO_ERROR;
    int32_t n = 0;

    while ((command.text[n] != '\0') && (ret == NO_ERROR)) {
        SEND_QUEUING_MESSAGE(qin, (const APEX_BYTE *) &command.text[n], 1, 0,
                             &ret);
        if (ret == NO_ERROR) {
            n++;
        }
    }
    answer.ret = (int32_t) ret;
    answer.length = n;
}

/*
	Receives messages of QOUT until there is none, or as many as the command
	says. The answer has the first character of each, and the last return
	code.
*/
static void receive_each(void)
{
    char message[MESSAGE_SIZE] = "";
    MESSAGE_SIZE_TYPE length = 0;
    RETURN_CODE_TYPE ret = NO_ERROR;
    int32_t n = 0;

    while ((n < command.number) && (ret == NO_ERROR)) {
        RECEIVE_QUEUING_MESSAGE(qout, 0, (MESSAGE_ADDR_TYPE) message, &length,
                                &ret);
        if (ret == NO_ERROR) {
            answer.text[n] = message[0];
            n++;
        }
    }
    answer.ret = (int32_t) ret;
    answer.length = length;
}

// Counts the messages that wait for P2 in QOUT.
static void count(void)
{
    QUEUING_PORT_STATUS_TYPE status = { 0 };
    RETURN_CODE_TYPE ret;

    GET_QUEUING_PORT_STATUS(qout, &status, &ret);
    answer.ret = (int32_t) ret;
    answer.length = status.NB_MESSAGE;
}

// Carries out the command and answers it.
static void carry_out(void)
{
    RETURN_CODE_TYPE ret = NO_ERROR;
    VALIDITY_TYPE validity = INVALID;
    MESSAGE_SIZE_TYPE length = (MESSAGE_SIZE_TYPE) strlen(command.text);

    (void) memset(&answer, 0, sizeof(answer));
    answer.serial = command.serial;
    answer.ret = (int32_t) NO_ERROR;

    switch (command.operation) {
    case CREATE:
        create_ports();
        break;
    case SEND_EACH:
        send_each();
        break;
    case SEND_WHOLE:
        SEND_QUEUING_MESSAGE(qin, (const APEX_BYTE *) command.text, length, 0,
                             &ret);
        answer.ret = (int32_t) ret;
        break;
    case RECEIVE_EACH:
        receive_each();
        break;
    case RECEIVE_WHOLE:
        RECEIVE_QUEUING_MESSAGE(qout, 0, (MESSAGE_ADDR_TYPE) answer.text,
                                &length, &ret);
        answer.ret = (int32_t) ret;
        answer.length = length;
        break;
    case COUNT:
        count();
        break;
    case CLEAR:
        CLEAR_QUEUING_PORT(qout, &ret);
        answer.ret = (int32_t) ret;
        break;
    case WRITE:
        WRITE_SAMPLING_MESSAGE(sin, (const APEX_BYTE *) command.text, length,
                               &ret);
        answer.ret = (int32_t) ret;
        break;
    case READ:
        READ_SAMPLING_MESSAGE(sout, (MESSAGE_ADDR_TYPE) answer.text, &length,
                              &validity, &ret);
        answer.ret = (int32_t) ret;
        answer.length = length;
        answer.validity = (int32_t) validity;
        break;
    default:
        // HELLO, RESTART and FINISH: the answer is all, or comes first.
        break;
    }

    SEND_QUEUING_MESSAGE(answers, (const APEX_BYTE *) &answer, ANSWER_SIZE, 0,
                         &ret);
    if (ret != NO_ERROR) {
        check_service("the answer", ret);
    }

    if (command.operation == (int32_t) RESTART) {
        SET_PARTITION_MODE(WARM_START, &ret);
        check_service("SET_PARTITION_MODE(WARM_START)", ret);
    }
    if (command.operation == (int32_t) FINISH) {
        (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    }
}

/*
	Carries out the next command, if there is one. It doesn't wait: a
	process can't wait in the initialization mode, and the test mustn't rely
	on the services that it checks.
*/
static void look_for_command(void)
{
    MESSAGE_SIZE_TYPE length = 0;
    RETURN_CODE_TYPE ret;

    RECEIVE_QUEUING_MESSAGE(commands, 0, (MESSAGE_ADDR_TYPE) &command, &length,
                            &ret);
    if (ret == NO_ERROR) {
        carry_out();
    }
}

static void helper(void)
{
    for (;;) {
        look_for_command();
    }
}

void main(void)
{
    static const QUEUING_PORT_NAME_TYPE commands_name = "COMMANDS";
    static const QUEUING_PORT_NAME_TYPE answers_name = "ANSWERS";
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = HELPER_PRIORITY,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) helper,
        .NAME = "HELPER",
    };

    CREATE_QUEUING_PORT(commands_name, COMMAND_SIZE, CONTROL_MESSAGES,
                        DESTINATION, FIFO, &commands, &ret);
    check_service("CREATE_QUEUING_PORT(COMMANDS)", ret);
    CREATE_QUEUING_PORT(answers_name, ANSWER_SIZE, CONTROL_MESSAGES, SOURCE,
                        FIFO, &answers, &ret);
    check_service("CREATE_QUEUING_PORT(ANSWERS)", ret);
    CREATE_PROCESS(&attrs, &pid, &ret);
    check_service("CREATE_PROCESS()", ret);
    START(pid, &ret);
    check_service("START()", ret);

    while (!are_ports_created) {
        look_for_command();
    }
    SET_PARTITION_MODE(NORMAL, &ret);
    check_service("SET_PARTITION_MODE(NORMAL)", ret);
    STOP_SELF();
}
