/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
	What P1 and P2 of the test of files have in common: the messages with
	which P1 lets P2 do something, and P2 answers.

	MISRA C:2025 Rule 8.7 deviation (this header): each partition uses its
	functions in one file only.
*/

#ifndef MESSAGES_H
#define MESSAGES_H

#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/queueing.h>

#define MESSAGE_BYTES 4
#define MESSAGES 4

// The size of the file "pattern", whose bytes have all the same value.
#define PATTERN_SIZE (40U * 1024U)
// The size of the files "hello" and "held", and the value of the bytes of held.
#define HELLO_SIZE 3000U
#define HELD_VALUE 0x68U
// The length of the schedule: each partition runs once in this time.
#define MAJOR_FRAME 16000000
// A path with many directories, each of which is in the one before.
#define DEEP_PATH "w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w/w"
#define DEEP_COUNT 28U
// A file that is never in the last one of them.
#define NEVER_PATH DEEP_PATH "/never"

// What P1 wants P2 to do.
#define COMMAND_LOOK 1U // Look at the volumes, and create a file.
#define COMMAND_SCAN 2U // Read the file "pattern" until there is a "stop".
#define COMMAND_HOLD 3U // Open the file "held".
#define COMMAND_CHECK 4U // Read it, and close it.
#define COMMAND_WALK 5U // Look for NEVER_PATH until there is a "stop".
#define COMMAND_RESTART 6U // Open the file "held", and start again.
#define COMMAND_WATCH 7U // Look when its windows begin until there is a "stop".
#define COMMAND_LIST 8U // Read the names of the volume deep until then.
#define COMMAND_QUIT 9U // End the test.

// How many names there are in the volume deep for the last two. P1 renames the
// first one all the time, and removes and creates the last one.
#define NAMES 250U

static inline QUEUING_PORT_ID_TYPE create_port(const char *name,
                                               PORT_DIRECTION_TYPE direction)
{
    QUEUING_PORT_NAME_TYPE port_name = "";
    QUEUING_PORT_ID_TYPE port = 0;
    RETURN_CODE_TYPE ret;

    (void) snprintf(port_name, sizeof(port_name), "%s", name);
    CREATE_QUEUING_PORT(port_name, MESSAGE_BYTES, MESSAGES, direction, FIFO,
                        &port, &ret);
    if (ret != NO_ERROR) {
        (void) printf("TEST CREATE_QUEUING_PORT(): FAIL (got %d)\n", (int) ret);
    }
    return port;
}

static inline void send_number(QUEUING_PORT_ID_TYPE port, uint32_t number)
{
    uint8_t message[MESSAGE_BYTES] = {
        (uint8_t) number, (uint8_t) (number >> 8U), (uint8_t) (number >> 16U),
        (uint8_t) (number >> 24U)
    };
    RETURN_CODE_TYPE ret;

    SEND_QUEUING_MESSAGE(port, message, MESSAGE_BYTES, 0, &ret);
    if (ret != NO_ERROR) {
        (void) printf("TEST SEND_QUEUING_MESSAGE(): FAIL (got %d)\n",
                      (int) ret);
    }
}

static inline uint32_t await_number(QUEUING_PORT_ID_TYPE port)
{
    uint8_t message[MESSAGE_BYTES] = { 0U, 0U, 0U, 0U };
    MESSAGE_SIZE_TYPE length = 0;
    RETURN_CODE_TYPE ret;

    RECEIVE_QUEUING_MESSAGE(port, INFINITE_TIME_VALUE, message, &length, &ret);
    if (ret != NO_ERROR) {
        (void) printf("TEST RECEIVE_QUEUING_MESSAGE(): FAIL (got %d)\n",
                      (int) ret);
    }
    return message[0] | ((uint32_t) message[1] << 8U)
        | ((uint32_t) message[2] << 16U) | ((uint32_t) message[3] << 24U);
}

#endif // MESSAGES_H
