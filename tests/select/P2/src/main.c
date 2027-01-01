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
	Test of select(), partition P2: does what P1 asks for with a message to
	the port 6001.

	echo     sends the message back
	send     sleeps, and then sends a message
	take     sleeps, and then takes a message out of the port 6000
	restart  sleeps, and then restarts the partition
	quit     ends the test of P2

	It sleeps so that P1 waits already.

	MISRA C:2025 Rule 11.3 deviation (this file): the standard wants an
	address of IPv4 as one of any family.

	MISRA C:2025 Rule 21.10 deviation (this file): nanosleep() of <time.h>.
*/

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include "../../addresses.h"

#define SLEEP_TIME 60000000L

static int fails;

static void check(const char *name, int got, int want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %d, want %d)\n", name, got, want);
        fails++;
    }
}

static struct sockaddr_in address_with(uint32_t address, uint32_t port)
{
    const struct sockaddr_in result = {
        .sin_family = (sa_family_t) AF_INET,
        .sin_port = htons((uint16_t) port),
        .sin_addr = { .s_addr = htonl(address) }
    };

    return result;
}

static int open_socket(uint32_t port)
{
    const struct sockaddr_in own = address_with(INADDR_ANY, port);
    const int fildes = socket(AF_INET, SOCK_DGRAM, 0);

    check("P2 opens a port", bind(fildes, (const struct sockaddr *) &own,
                                  sizeof(own)), 0);
    return fildes;
}

static void sleep_long(void)
{
    const struct timespec interval = { .tv_sec = 0, .tv_nsec = SLEEP_TIME };

    (void) nanosleep(&interval, NULL);
}

static void answer(int fildes, const char *text)
{
    const struct sockaddr_in to = address_with(ADDRESS_ONE, PORT_FOUR);

    (void) sendto(fildes, text, strlen(text), 0, (const struct sockaddr *) &to,
                  sizeof(to));
}

int main(void)
{
    const int commands = open_socket(PORT_COMMANDS);
    const int data = open_socket(PORT_DATA);
    char text[MESSAGE_BYTES + 1U] = "";
    RETURN_CODE_TYPE ret;

    while (strcmp(text, "quit") != 0) {
        (void) memset(text, 0, sizeof(text));
        (void) recv(commands, text, MESSAGE_BYTES, 0);
        if (strcmp(text, "echo") == 0) {
            answer(commands, text);
        } else {
            sleep_long();
        }
        if (strcmp(text, "send") == 0) {
            answer(commands, "late");
        } else if (strcmp(text, "take") == 0) {
            check("P2 takes a message", (int) recv(data, text, MESSAGE_BYTES,
                                                   0), 4);
        } else if (strcmp(text, "restart") == 0) {
            SET_PARTITION_MODE(COLD_START, &ret);
        } else {
            // All is done.
        }
    }
    (void) printf("P2 DONE: %d failure(s)\n", fails);
    return 0;
}
