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
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: wait_for_route() instead of
 * jet_socket_wait_room().
 */

/*
	Test of sockets, partition P2: does what P1 asks for, with the system
	calls of the kernel. Each message to the port 6000 is a command, whose
	first letter says what to do; the answer goes to its sender.

	e  sends the message back
	g  sends back what has come at the port 7000, or "none"
	j  joins the multicast group with the port 7000
	l  leaves it
	f  sends three messages to the small port of P1, which has room for two,
	   and then the three results
	m  sends as many messages to the port of P1 as it can have
	r  restarts the partition
	w  sends six messages to the small port of P1, and waits for room
	z  sleeps, and then restarts the partition
	q  ends the test of P2

	MISRA C:2025 Rule 21.10 deviation (this file): nanosleep() of <time.h>.
*/

#include <string.h>
#include <time.h>
#include <arinc653/partition.h>
#include "../../sockets.h"

// Room for a message to the port 7000.
#define GROUP_SIZE 64U
// How many messages the command f sends.
#define FILL_COUNT 3U
// How many messages the command m sends.
#define MANY 8U
// How many messages the command w sends, and how long z sleeps.
#define WAIT_COUNT 6U
#define SLEEP_TIME (200LL * 1000000LL)

// The texts of the messages of the commands f and m: one byte each.
static const char texts[] = "01234567";

static uint32_t open_own_port(uint32_t number)
{
    jet_socket_status_t status = { .id = 0U };

    check("SRQ_JET_IPC_024: P2 opens a port", jet_socket_open(number, &status),
          EOK);
    return status.id;
}

static void answer(const jet_socket_message_t *message, const void *data,
                   size_t size)
{
    (void) send_message(message->address, message->port, PORT_DISPLAY, data,
                        size);
}

static void answer_result(const jet_socket_message_t *message, int32_t result)
{
    answer(message, &result, sizeof(result));
}

static void fill(const jet_socket_message_t *message)
{
    int32_t results[FILL_COUNT];

    for (uint32_t i = 0U; i < FILL_COUNT; i++) {
        results[i] = send_message(ADDRESS_P1, PORT_SMALL, 0U, &texts[i], 1U);
    }
    answer(message, results, sizeof(results));
}

static void send_many(const jet_socket_message_t *message)
{
    for (uint32_t i = 0U; i < MANY; i++) {
        answer(message, &texts[i], 1U);
    }
}

static void answer_group(const jet_socket_message_t *message, uint32_t group)
{
    char data[GROUP_SIZE];
    jet_socket_message_t received;

    if (jet_socket_receive(group, data, sizeof(data), 0U, &received) == EOK) {
        answer(message, data, received.size);
    } else {
        answer(message, "none", 4U);
    }
}

// Waits for room before each message. The thread has the section.
static void send_slowly(msection_t *section)
{
    const pok_time_t never = POK_TIME_INFINITY;
    const jet_socket_route_t route = { .address = ADDRESS_P1,
                                       .port = PORT_SMALL };

    int32_t waits = 0;

    for (uint32_t i = 0U; i < WAIT_COUNT; i++) {
        while (jet_socket_send(&texts[i], 1U, &route) == ENOBUFS) {
            if (wait_for_route(section, &route, 1U, &never) == EOK) {
                waits++;
            }
        }
    }
    check("SRQ_JET_IPC_031: P2 has waited for room", waits > 0, 1);
}

void sleep_long(void)
{
    const struct timespec interval = { .tv_nsec = SLEEP_TIME };

    (void) nanosleep(&interval, NULL);
}

int32_t serve_messages(void)
{
    const uint32_t display = open_own_port(PORT_DISPLAY);
    const uint32_t group = open_own_port(PORT_GROUP);
    jet_socket_message_t message;
    msection_t section;
    char data[DISPLAY_SIZE];
    RETURN_CODE_TYPE ret;

    msection_init(&section);
    data[0] = '\0';
    while (data[0] != 'q') {
        check("SRQ_JET_IPC_025: P2 gets a command",
              receive_message(&section, display, data, sizeof(data), &message,
                              POK_TIME_INFINITY), EOK);
        switch (data[0]) {
        case 'e':
            answer(&message, data, message.size);
            break;
        case 'g':
            answer_group(&message, group);
            break;
        case 'j':
            answer_result(&message,
                          jet_socket_join(group, ADDRESS_GROUP, TRUE));
            break;
        case 'l':
            answer_result(&message,
                          jet_socket_join(group, ADDRESS_GROUP, FALSE));
            break;
        case 'f':
            fill(&message);
            break;
        case 'm':
            send_many(&message);
            break;
        case 'w':
            msection_enter(&section);
            send_slowly(&section);
            msection_leave(&section);
            break;
        case 'z':
            sleep_long();
            SET_PARTITION_MODE(COLD_START, &ret);
            break;
        case 'r':
            SET_PARTITION_MODE(COLD_START, &ret);
            check("SET_PARTITION_MODE()", (int64_t) ret, (int64_t) NO_ERROR);
            break;
        default:
            // q: the end.
            break;
        }
    }
    return fails;
}
