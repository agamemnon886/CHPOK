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
 * Modified by Kirill Brazhnikov, 2027-01-01: wait_for_ports() instead of
 * jet_socket_wait().
 */

/*
	Test of the sockets of POSIX, partition P3: one that is no host, but
	knows the others.

	The last line is "P3 DONE: <n> failure(s)" (see tests/README).
*/

#include <limits.h>
#include <netdb.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../../sockets.h"

// P3 has no <Sockets>: it may do nothing with them.
static void test_no_sockets(void)
{
    const pok_time_t limit = 0;
    jet_socket_status_t status;
    jet_socket_message_t message;
    msection_t section;
    char letter = 'a';

    check("SRQ_JET_IPC_024: P3 has no ports",
          jet_socket_open(PORT_NAV, &status), EACCES);
    check("  not any port", jet_socket_open(0U, &status), EADDRINUSE);
    check("  none to close", jet_socket_close(0U), EBADF);
    check("SRQ_JET_IPC_029: P3 may not join a group",
          jet_socket_join(0U, ADDRESS_GROUP, TRUE), EBADF);
    check("SRQ_JET_IPC_027: P3 may not send to P1",
          send_message(ADDRESS_P1, PORT_NAV, 0U, &letter, 1U), EACCES);
    check("  to itself", send_message(ADDRESS_SELF, PORT_NAV, 0U, &letter, 1U),
          EACCES);
    check("  to the address 0", send_message(0U, 0U, 0U, &letter, 1U), EACCES);
    check("  to the group",
          send_message(ADDRESS_GROUP, PORT_GROUP, 0U, &letter, 1U), EACCES);
    check("SRQ_JET_IPC_025: P3 can't receive",
          jet_socket_receive(0U, &letter, 1U, 0U, &message), EBADF);
    msection_init(&section);
    msection_enter(&section);
    check("SRQ_JET_IPC_030: P3 can't wait",
          wait_for_ports(&section, 1U, &limit), EBADF);
    msection_leave(&section);
}

int main(void)
{
    const struct addrinfo hints = { .ai_flags = AI_ADDRCONFIG };
    char name[HOST_NAME_MAX + 1] = "";
    struct addrinfo *info = NULL;

    (void) gethostname(name, sizeof(name));
    check("SRQ_LIBC_NET_010: P3 is no host: the name of the partition",
          strcmp(name, "P3"), 0);
    check("SRQ_LIBC_NET_007: it is no host",
          getaddrinfo(name, NULL, NULL, &info), EAI_NONAME);
    check("  P1 is one", getaddrinfo("nav", NULL, NULL, &info), 0);
    check("  the address", address_of(info), ADDRESS_P1);
    freeaddrinfo(info);
    check("SRQ_LIBC_NET_007: P3 has no address itself",
          getaddrinfo("nav", NULL, &hints, &info), EAI_NONAME);
    test_no_sockets();
    (void) printf("P3 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
