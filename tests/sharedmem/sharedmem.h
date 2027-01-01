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
	What the partitions of the test of shared memory share: the addresses,
	and the helpers.

	MISRA C:2025 Rule 21.6 deviation (this header): the test prints its
	results.

	MISRA C:2025 Rule 8.9 deviation (this header): each partition has its
	own number of failures, which main() prints at the end.
*/

#ifndef SHAREDMEM_H
#define SHAREDMEM_H

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/queueing.h>
#include <arinc653/types.h>

#define MILLISECOND 1000000LL
// The schedule, as in config.xml.
#define MAJOR_FRAME (40 * MILLISECOND)
// The block Shared_RAM, as in config.xml.
#define SHARED_ADDRESS 0xe0000000U
#define SHARED_BYTES 0x2800
#define PAGE_BYTES 4096
// The same as a length.
#define PAGE_LENGTH 4096U
// Where nothing is mapped.
#define NOWHERE 0x100U
/*
	What P1 writes into it: a number at the start and one at the start of
	the second page. P3 changes the last one.
*/
#define FIRST_NUMBER 0x11111111U
#define SECOND_NUMBER 0x22222222U
#define NEW_NUMBER 0x33333333U
#define NUMBER_OF_P3 0x44444444U
#define NUMBERS_PER_PAGE (PAGE_BYTES / 4)
// The messages between the partitions, as in config.xml.
#define MESSAGE_BYTES 4
#define MESSAGES 4

static int32_t fails;

// Checks a number, and prints the result.
static inline void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

// Returns the error number of a function that has returned -1, or 0.
static inline int error_of(int result)
{
    int error = 0;

    if (result == -1) {
        error = errno;
    }
    errno = 0;

    return error;
}

static inline QUEUING_PORT_ID_TYPE create_port(const char *name,
                                               PORT_DIRECTION_TYPE direction)
{
    QUEUING_PORT_NAME_TYPE port_name = "";
    QUEUING_PORT_ID_TYPE port = 0;
    RETURN_CODE_TYPE ret;

    (void) snprintf(port_name, sizeof(port_name), "%s", name);
    CREATE_QUEUING_PORT(port_name, MESSAGE_BYTES, MESSAGES, direction, FIFO,
                        &port, &ret);
    check("CREATE_QUEUING_PORT()", (int64_t) ret, (int64_t) NO_ERROR);
    return port;
}

// Tells another partition that it can go on.
static inline void send_message(QUEUING_PORT_ID_TYPE port)
{
    static uint8_t message[MESSAGE_BYTES];
    RETURN_CODE_TYPE ret;

    SEND_QUEUING_MESSAGE(port, message, MESSAGE_BYTES, 0, &ret);
    check("SEND_QUEUING_MESSAGE()", (int64_t) ret, (int64_t) NO_ERROR);
}

// Waits until another partition does that.
static inline void await_message(QUEUING_PORT_ID_TYPE port)
{
    uint8_t message[MESSAGE_BYTES];
    MESSAGE_SIZE_TYPE length;
    RETURN_CODE_TYPE ret;

    RECEIVE_QUEUING_MESSAGE(port, INFINITE_TIME_VALUE, message, &length, &ret);
    check("RECEIVE_QUEUING_MESSAGE()", (int64_t) ret, (int64_t) NO_ERROR);
}

#endif // SHAREDMEM_H
