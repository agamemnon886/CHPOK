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
 * Modified by Kirill Brazhnikov, 2026-12-27: the ports LONG_OUT and LONG_IN.
 */

/*
	What both partitions of the test have to know: the ports of the
	configuration (config.xml, P1/config.xml and P2/config.xml), and the
	commands that P1 sends to P2, with the answers.
*/
#ifndef TESTS_PORTS_PORTS_H
#define TESTS_PORTS_PORTS_H

#include <stdint.h>
#include <arinc653/types.h>

/*
	The longest message of QOUT, QIN, SOUT and SIN. It isn't a multiple of 4
	bytes: the kernel lets each message of a queue begin at such a multiple.
*/
#define MESSAGE_SIZE 13

/*
	The longest message of LONG_OUT and LONG_IN. These are the two ends of a
	channel that P1 has for itself: P1 can read at once what it has written.
*/
#define LONG_SIZE 8192

/*
	The most messages at each end of the queues. The end that sends holds
	the messages for which the other end has no room. The two numbers of a
	queue differ, so that no mistake can take one for the other.

	P2 can send more messages to QIN in one time slot than the kernel can
	keep events for P1 (two more than its five queuing ports). It needs only
	one event, which says that there is something to receive.
*/
#define QOUT_SOURCE 3
#define QOUT_DESTINATION 2
#define QIN_SOURCE 2
#define QIN_DESTINATION 8

// The most messages of the channels COMMANDS and ANSWERS, at each end.
#define CONTROL_MESSAGES 4

/*
	The identifiers of ports that P1 doesn't create: UNUSED_Q and UNUSED_S
	(their places in P1/config.xml), and the ones after them, which no port
	has.
*/
#define UNUSED_Q_ID 5
#define UNUSED_S_ID 5
#define NO_Q_ID (UNUSED_Q_ID + 1)
#define NO_S_ID (UNUSED_S_ID + 1)

// The refresh period of the sampling ports: 1 s.
#define REFRESH 1000000000LL

// The characters of a command or an answer, with the last '\0'.
#define TEXT_SIZE 16

// More messages than a queue can hold: P2 receives all.
#define ALL 9

// What P2 has to do.
typedef enum {
    HELLO,         // Nothing: its answer says that it runs.
    CREATE,        // Creates QOUT, QIN, SOUT and SIN.
    SEND_EACH,     // Sends a message to QIN for each character of the text.
    SEND_WHOLE,    // Sends the text to QIN, as one message.
    RECEIVE_EACH,  // Receives up to `number` messages: their first characters.
    RECEIVE_WHOLE, // Receives one message of QOUT.
    COUNT,         // Counts the messages that QOUT has at its destination.
    CLEAR,         // Clears QOUT.
    WRITE,         // Writes the text to SIN.
    READ,          // Reads the message of SOUT.
    RESTART,       // Restarts P2, after the answer.
    FINISH         // Ends the test for P2.
} operation_e;

/*
	A command of P1. The configuration has the sizes of a command and of an
	answer, too (MaxMessageSize of COMMANDS and of ANSWERS).
*/
typedef struct {
    uint32_t serial;       // Counts the commands. The answer has the same.
    int32_t operation;     // What to do: an operation_e.
    int32_t number;        // The most messages to receive.
    char text[TEXT_SIZE];  // What to send, with a '\0' behind it.
} command_t;

// The answer of P2.
typedef struct {
    uint32_t serial;       // That of the command.
    int32_t ret;           // The return code of the last service.
    int32_t length;        // The length of a message, or a number of messages.
    int32_t validity;      // Of a message of SOUT.
    char text[TEXT_SIZE];  // What has been received, with a '\0' behind it.
} answer_t;

#define COMMAND_SIZE ((MESSAGE_SIZE_TYPE) sizeof(command_t))
#define ANSWER_SIZE ((MESSAGE_SIZE_TYPE) sizeof(answer_t))

#endif /* TESTS_PORTS_PORTS_H */
