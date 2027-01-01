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
	What the partitions of the test of sockets share: the hosts of
	config.xml, and the helpers.

	MISRA C:2025 Rule 21.6 deviation (this header): the test prints its
	results.

	MISRA C:2025 Rule 8.9 deviation (this header): each partition has its
	own number of failures, which main() prints at the end.
*/

#ifndef SOCKETS_H
#define SOCKETS_H

#include <netdb.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>

// The hosts, as in config.xml, in the byte order of the processor.
#define ADDRESS_P1 0x0a000001U
#define ADDRESS_P2 0x0a0000c8U
#define ADDRESS_GROUP 0xef010203U
#define ADDRESS_SELF 0x7f000001U

static int32_t fails;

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

// Returns the address that getaddrinfo() has given.
static inline uint32_t address_of(const struct addrinfo *info)
{
    return ntohl(((const struct sockaddr_in *) info->ai_addr)->sin_addr.s_addr);
}

// Returns its port.
static inline uint16_t port_of(const struct addrinfo *info)
{
    return ntohs(((const struct sockaddr_in *) info->ai_addr)->sin_port);
}

#endif // SOCKETS_H
