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
	Test of the sockets of POSIX, partition P1: the byte order of the
	network, the addresses of IPv4 as texts, and the names of the hosts.

	The last line is "P1 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 21.6 deviation (this file): the test prints its
	results.

	MISRA C:2025 Rule 11.3 deviation (this file and sockets.h): the standard
	wants an address of IPv4 as one of any family.
*/

#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <netdb.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../../sockets.h"

// What a place has before a function may write to it.
#define FILL 0x5a
#define FILL_NUMBER 0x5a5a5a5aU
#define NO_FAMILY 99
// A bit that is no flag of getaddrinfo() or getnameinfo().
#define WRONG_FLAG 0x8000
#define PORT 5000
#define PORT_MAX 65535U
// More results than the heap has room for.
#define MANY 20
// The length of a buffer for a short name or a port.
#define NI_BYTES 20

typedef struct {
    const char *text;
    uint8_t bytes[4];
} address_t;

static void test_byte_order(void)
{
    const uint32_t number = htonl(0x01020304U);
    const uint16_t port = htons(0x0102U);
    const uint8_t *bytes = (const uint8_t *) &number;

    check("SRQ_LIBC_NET_001: htonl() puts the highest byte first",
          (bytes[0] == 1U) && (bytes[1] == 2U) && (bytes[2] == 3U) &&
          (bytes[3] == 4U), 1);
    bytes = (const uint8_t *) &port;
    check("  htons()", (bytes[0] == 1U) && (bytes[1] == 2U), 1);
    check("SRQ_LIBC_NET_001: ntohl() gives the number back", ntohl(number),
          0x01020304);
    check("  ntohs()", ntohs(port), 0x0102);
    check("  the largest numbers",
          (htonl(UINT32_MAX) == UINT32_MAX) && (htons(0xff00U) == 0x00ffU), 1);
}

// Returns whether an address has these bytes.
static bool has_bytes(const struct in_addr *address, const uint8_t bytes[4])
{
    const uint8_t *first = (const uint8_t *) address;

    return (first[0] == bytes[0]) && (first[1] == bytes[1]) &&
           (first[2] == bytes[2]) && (first[3] == bytes[3]);
}

// Texts that inet_ntop() writes, and that inet_pton() reads.
static void test_texts(void)
{
    static const address_t addresses[] = {
        { "0.0.0.0", { 0U, 0U, 0U, 0U } },
        { "127.0.0.1", { 127U, 0U, 0U, 1U } },
        { "10.9.100.99", { 10U, 9U, 100U, 99U } },
        { "192.168.20.105", { 192U, 168U, 20U, 105U } },
        { "255.255.255.255", { 255U, 255U, 255U, 255U } }
    };

    for (size_t i = 0U; i < (sizeof(addresses) / sizeof(addresses[0])); i++) {
        const address_t *address = &addresses[i];
        const size_t length = strlen(address->text) + 1U;
        struct in_addr number = { .s_addr = FILL_NUMBER };
        char text[INET_ADDRSTRLEN + 1];

        (void) memset(text, FILL, sizeof(text));
        (void) printf("The address %s\n", address->text);
        check("SRQ_LIBC_NET_002: inet_ntop() returns its buffer",
              inet_ntop(AF_INET, address->bytes, text, (socklen_t) length) ==
              text, 1);
        check("  the text", strcmp(text, address->text), 0);
        check("  nothing behind it", text[length], FILL);
        errno = 0;
        (void) memset(text, FILL, sizeof(text));
        check("SRQ_LIBC_NET_002: a buffer that is too small",
              inet_ntop(AF_INET, address->bytes, text,
                        (socklen_t) length - 1U) == NULL, 1);
        check("  the error", errno, ENOSPC);
        check("  nothing is written", text[0], FILL);

        check("SRQ_LIBC_NET_003: inet_pton()",
              inet_pton(AF_INET, address->text, &number), 1);
        check("  the address", has_bytes(&number, address->bytes), 1);
    }
}

static void test_wrong_texts(void)
{
    static const char *const texts[] = {
        "", ".", "1", "1.2.3", "1.2.3.", "1.2.3.4.", "1.2.3.4.5", "1..3.4",
        ".1.2.3", "256.1.1.1", "1.1.1.256", "999.1.1.1", "0001.2.3.4",
        "1.2.3.0004", " 1.2.3.4", "1.2.3.4 ", "1.2.3.-4", "0x1.2.3.4",
        "1.2.3.a", "a.2.3.4", "1,2,3,4", "::1"
    };

    for (size_t i = 0U; i < (sizeof(texts) / sizeof(texts[0])); i++) {
        struct in_addr number = { .s_addr = FILL_NUMBER };

        (void) printf("The text \"%s\"\n", texts[i]);
        check("SRQ_LIBC_NET_003: it is no address",
              inet_pton(AF_INET, texts[i], &number), 0);
        check("  nothing is written", number.s_addr, FILL_NUMBER);
    }
}

static void test_zeros_and_families(void)
{
    struct in_addr number = { .s_addr = 0U };
    char text[INET_ADDRSTRLEN];

    check("SRQ_LIBC_NET_003: zeros before a number, which is decimal",
          inet_pton(AF_INET, "010.001.000.099", &number), 1);
    check("  the address", ntohl(number.s_addr), 0x0a010063);
    errno = 0;
    check("SRQ_LIBC_NET_003: no address family",
          inet_pton(NO_FAMILY, "1.2.3.4", &number), -1);
    check("  the error", errno, EAFNOSUPPORT);
    errno = 0;
    check("SRQ_LIBC_NET_002: no address family",
          inet_ntop(NO_FAMILY, &number, text, sizeof(text)) == NULL, 1);
    check("  the error", errno, EAFNOSUPPORT);
    check("SRQ_LIBC_NET_004: an address of a socket is as long as any",
          sizeof(struct sockaddr_in), (int64_t) sizeof(struct sockaddr));
}

// Calls getaddrinfo() with flags, and frees the result. Returns the error.
static int lookup(const char *node, const char *service, int flags)
{
    const struct addrinfo hints = { .ai_flags = flags };
    struct addrinfo *info = NULL;
    const int error = getaddrinfo(node, service, &hints, &info);

    freeaddrinfo(info);
    return error;
}

// Checks one result: the address and the port, and frees it.
static void check_lookup(const char *name, const char *node,
                         const char *service, int flags, uint32_t address,
                         uint16_t port)
{
    const struct addrinfo hints = { .ai_flags = flags };
    struct addrinfo *info = NULL;

    check(name, getaddrinfo(node, service, &hints, &info), 0);
    if (info != NULL) {
        check("  the address", address_of(info), address);
        check("  the port", port_of(info), port);
    }
    freeaddrinfo(info);
}

static void test_hosts(void)
{
    check_lookup("SRQ_LIBC_NET_007: the own name", "nav", "5000", 0,
                 ADDRESS_P1, PORT);
    check_lookup("SRQ_LIBC_NET_007: another partition", "Display-1.cabin",
                 NULL, 0, ADDRESS_P2, 0U);
    check_lookup("  capital and small letters are the same", "dISPLAY-1.CABIN",
                 "0", 0, ADDRESS_P2, 0U);
    check_lookup("  a multicast group", "all-displays", "65535", 0,
                 ADDRESS_GROUP, 65535U);
    check_lookup("  an address", "10.1.2.3", "5000",
                 AI_NUMERICHOST | AI_NUMERICSERV, 0x0a010203U, PORT);
    check_lookup("SRQ_LIBC_NET_007: no host is this partition", NULL, "5000",
                 0, ADDRESS_SELF, PORT);
    check_lookup("  for bind(), it is any address", NULL, "05000", AI_PASSIVE,
                 INADDR_ANY, PORT);
    check_lookup("  which needs no host", "nav", "1", AI_PASSIVE, ADDRESS_P1,
                 1U);
    check_lookup("  this partition has an address", "nav", "1",
                 AI_ADDRCONFIG | AI_V4MAPPED | AI_ALL, ADDRESS_P1, 1U);
}

static void test_host_errors(void)
{
    struct addrinfo hints = { .ai_family = AF_INET };
    struct addrinfo *info = NULL;

    check("SRQ_LIBC_NET_007: no such host", lookup("nobody", "1", 0),
          EAI_NONAME);
    check("  only the beginning of a name", lookup("Display-1", "1", 0),
          EAI_NONAME);
    check("  no name", lookup("", "1", 0), EAI_NONAME);
    check("  an address that is none", lookup("10.0.0.256", "1", 0),
          EAI_NONAME);
    check("  a name instead of an address", lookup("nav", "1", AI_NUMERICHOST),
          EAI_NONAME);
    check("  neither a host nor a service", lookup(NULL, NULL, 0), EAI_NONAME);
    check("SRQ_LIBC_NET_007: a service with a name", lookup("nav", "http", 0),
          EAI_SERVICE);
    check("  instead of a port", lookup("nav", "http", AI_NUMERICSERV),
          EAI_NONAME);
    check("  a port that is too large", lookup("nav", "65536", 0),
          EAI_SERVICE);
    check("  a much larger one",
          lookup("nav", "99999999999999999999999999", 0), EAI_SERVICE);
    // 1 more than what fits in 32 bits, and so 1 there.
    check("  one that is small in 32 bits", lookup("nav", "4294967297", 0),
          EAI_SERVICE);
    check("  no port", lookup("nav", "", 0), EAI_SERVICE);
    check("  a port with something behind it", lookup("nav", "80 ", 0),
          EAI_SERVICE);
    check("SRQ_LIBC_NET_007: no flag", lookup("nav", "1", WRONG_FLAG),
          EAI_BADFLAGS);

    check("SRQ_LIBC_NET_007: the family of IPv4",
          getaddrinfo("nav", "1", &hints, &info), 0);
    freeaddrinfo(info);
    hints.ai_family = NO_FAMILY;
    check("  no family", getaddrinfo("nav", "1", &hints, &info), EAI_FAMILY);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    check("  a stream", getaddrinfo("nav", "1", &hints, &info), EAI_SOCKTYPE);
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_TCP;
    check("  a protocol for streams", getaddrinfo("nav", "1", &hints, &info),
          EAI_NONAME);
    hints.ai_protocol = IPPROTO_UDP;
    check("  that for messages", getaddrinfo("nav", "1", &hints, &info), 0);
    freeaddrinfo(info);
}

static void test_result(void)
{
    const struct addrinfo hints = { .ai_flags = AI_CANONNAME };
    struct addrinfo *info = NULL;

    check("SRQ_LIBC_NET_007: without hints",
          getaddrinfo("nav", "5000", NULL, &info), 0);
    check("  the family", info->ai_family, AF_INET);
    check("  the type", info->ai_socktype, SOCK_DGRAM);
    check("  the protocol", info->ai_protocol, IPPROTO_UDP);
    check("  the length", info->ai_addrlen, sizeof(struct sockaddr_in));
    check("  the family of the address", info->ai_addr->sa_family, AF_INET);
    check("  no canonical name", info->ai_canonname == NULL, 1);
    check("  only one address", info->ai_next == NULL, 1);
    freeaddrinfo(info);

    check("SRQ_LIBC_NET_007: the canonical name",
          getaddrinfo("DISPLAY-1.cabin", NULL, &hints, &info), 0);
    check("  is the one of config.xml",
          strcmp(info->ai_canonname, "Display-1.cabin"), 0);
    freeaddrinfo(info);
    check("  of an address", getaddrinfo("10.0.0.1", NULL, &hints, &info), 0);
    check("  is its text", strcmp(info->ai_canonname, "10.0.0.1"), 0);
    freeaddrinfo(info);
    check("  without a host", getaddrinfo(NULL, "1", &hints, &info), 0);
    check("  there is none", info->ai_canonname == NULL, 1);
    freeaddrinfo(info);
}

// Takes all of the heap, and gives it back with one list.
static void test_memory(void)
{
    struct addrinfo *first = NULL;
    struct addrinfo *info = NULL;
    int error = 0;
    int count = 0;

    while ((error == 0) && (count < MANY)) {
        error = getaddrinfo("nav", "1", NULL, &info);
        if (error == 0) {
            info->ai_next = first;
            first = info;
            count++;
        }
    }
    check("SRQ_LIBC_NET_007: no memory any more", error, EAI_MEMORY);
    check("  there was some", count > 1, 1);
    errno = FILL;
    freeaddrinfo(first);
    check("SRQ_LIBC_NET_008: freeaddrinfo() doesn't change errno", errno,
          FILL);
    first = NULL;
    for (int i = 0; i < count; i++) {
        error = getaddrinfo("nav", "1", NULL, &info);
        if (error == 0) {
            info->ai_next = first;
            first = info;
        }
    }
    check("SRQ_LIBC_NET_008: it has freed all of a list", error, 0);
    freeaddrinfo(first);
}

static struct sockaddr_in socket_address(uint32_t address, uint16_t port)
{
    const struct sockaddr_in result = {
        .sin_family = (sa_family_t) AF_INET,
        .sin_port = htons(port),
        .sin_addr = { .s_addr = htonl(address) }
    };

    return result;
}

// Checks the name and the service of an address.
static void check_names(const char *name, uint32_t address, int flags,
                        const char *node, const char *service)
{
    const struct sockaddr_in wanted = socket_address(address, PORT);
    char host[HOST_NAME_MAX + 1] = "";
    char port[NI_BYTES] = "";

    check(name, getnameinfo((const struct sockaddr *) &wanted, sizeof(wanted),
                            host, sizeof(host), port, sizeof(port), flags), 0);
    check("  the host", strcmp(host, node), 0);
    check("  the service", strcmp(port, service), 0);
}

static void test_names(void)
{
    check_names("SRQ_LIBC_NET_009: getnameinfo()", ADDRESS_P2, 0,
                "Display-1.cabin", "5000");
    check_names("  the first part of the name", ADDRESS_P2, NI_NOFQDN,
                "Display-1", "5000");
    check_names("  a name without a point", ADDRESS_P1, NI_NOFQDN, "nav",
                "5000");
    check_names("  the address", ADDRESS_P2,
                NI_NUMERICHOST | NI_NUMERICSERV | NI_NUMERICSCOPE,
                "10.0.0.200", "5000");
    check_names("  also if it must have a name", ADDRESS_P2,
                NI_NUMERICHOST | NI_NAMEREQD, "10.0.0.200", "5000");
    check_names("  a multicast group", ADDRESS_GROUP, NI_DGRAM | NI_NAMEREQD,
                "all-displays", "5000");
    check_names("  an address without a name", ADDRESS_SELF, 0, "127.0.0.1",
                "5000");
}

static int name_error(uint32_t address, socklen_t length, socklen_t nodelen,
                      socklen_t servicelen, int flags)
{
    const struct sockaddr_in wanted = socket_address(address, PORT);
    char host[NI_BYTES];
    char port[NI_BYTES];

    return getnameinfo((const struct sockaddr *) &wanted, length, host,
                       nodelen, port, servicelen, flags);
}

static void test_name_errors(void)
{
    const socklen_t length = (socklen_t) sizeof(struct sockaddr_in);
    struct sockaddr_in wrong = socket_address(ADDRESS_P1, PORT);
    char host[NI_BYTES] = "";

    check("SRQ_LIBC_NET_009: an address that must have a name",
          name_error(ADDRESS_SELF, length, NI_BYTES, NI_BYTES, NI_NAMEREQD),
          EAI_NONAME);
    check("  nothing is wanted", name_error(ADDRESS_P1, length, 0U, 0U, 0),
          EAI_NONAME);
    check("  no flag",
          name_error(ADDRESS_P1, length, NI_BYTES, NI_BYTES, WRONG_FLAG),
          EAI_BADFLAGS);
    check("  an address that is too short",
          name_error(ADDRESS_P1, length - 1U, NI_BYTES, NI_BYTES, 0),
          EAI_FAMILY);
    check("  a buffer that is too small for \"nav\"",
          name_error(ADDRESS_P1, length, 3U, 0U, 0), EAI_OVERFLOW);
    check("  also if there is room for the service",
          name_error(ADDRESS_P1, length, 3U, NI_BYTES, 0), EAI_OVERFLOW);
    check("  one that is just large enough",
          name_error(ADDRESS_P1, length, 4U, 0U, 0), 0);
    check("  one that is too small for \"5000\"",
          name_error(ADDRESS_P1, length, 0U, 4U, 0), EAI_OVERFLOW);
    check("  one that is just large enough",
          name_error(ADDRESS_P1, length, 0U, 5U, 0), 0);
    check("SRQ_LIBC_NET_009: only the host",
          getnameinfo((const struct sockaddr *) &wrong, length, host,
                      sizeof(host), NULL, sizeof(host), 0), 0);
    check("  its name", strcmp(host, "nav"), 0);
    check("  only the service",
          getnameinfo((const struct sockaddr *) &wrong, length, NULL,
                      sizeof(host), host, sizeof(host), 0), 0);
    check("  its port", strcmp(host, "5000"), 0);
    wrong.sin_port = htons(PORT_MAX);
    check("SRQ_LIBC_NET_009: the largest port",
          getnameinfo((const struct sockaddr *) &wrong, length, NULL, 0U, host,
                      sizeof(host), 0), 0);
    check("  its text", strcmp(host, "65535"), 0);
    wrong.sin_family = (sa_family_t) NO_FAMILY;
    check("SRQ_LIBC_NET_009: no family",
          getnameinfo((const struct sockaddr *) &wrong, length, host,
                      sizeof(host), NULL, 0U, 0), EAI_FAMILY);
}

static void test_own_name(void)
{
    char name[HOST_NAME_MAX + 1];

    (void) memset(name, FILL, sizeof(name));
    check("SRQ_LIBC_NET_010: gethostname()", gethostname(name, sizeof(name)),
          0);
    check("  the host that P1 is", strcmp(name, "nav"), 0);
    (void) memset(name, FILL, sizeof(name));
    check("SRQ_LIBC_NET_010: a buffer that is too small",
          gethostname(name, 2U), 0);
    check("  the name is cut off", strncmp(name, "na", 2U), 0);
    check("  nothing behind it", name[2], FILL);
}

int main(void)
{
    test_byte_order();
    test_texts();
    test_wrong_texts();
    test_zeros_and_families();
    test_hosts();
    test_host_errors();
    test_result();
    test_memory();
    test_names();
    test_name_errors();
    test_own_name();
    fails += test_functions();
    fails += test_messages();
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
