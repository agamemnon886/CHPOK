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
	Test of the sockets of POSIX, partition P2: another host. It only looks
	for its own name and for that of P1.

	The last line is "P2 DONE: <n> failure(s)" (see tests/README).
*/

#include <limits.h>
#include <netdb.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arinc653/partition.h>
#include "../../sockets.h"

int main(void)
{
    char name[HOST_NAME_MAX + 1] = "";
    struct addrinfo *info = NULL;
    RETURN_CODE_TYPE ret;

    (void) gethostname(name, sizeof(name));
    check("SRQ_LIBC_NET_010: the host that P2 is",
          strcmp(name, "Display-1.cabin"), 0);
    check("SRQ_LIBC_NET_007: its address",
          getaddrinfo(name, NULL, NULL, &info), 0);
    check("  the address", address_of(info), ADDRESS_P2);
    freeaddrinfo(info);
    check("SRQ_LIBC_NET_007: P1", getaddrinfo("nav", NULL, NULL, &info), 0);
    check("  the address", address_of(info), ADDRESS_P1);
    freeaddrinfo(info);
    fails += serve_messages();
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    // P1 finds out what becomes of its messages when P2 stops.
    sleep_long();
    SET_PARTITION_MODE(IDLE, &ret);
    return 0;
}
