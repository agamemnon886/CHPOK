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

// getnameinfo() of libc.

/*
	MISRA C:2025 Rule 21.15 deviation (this file): an address of any family
	is copied into one of IPv4. The caller may have it at a place where a
	pointer to an address of IPv4 isn't allowed.
*/

/**
 * @file
 * getnameinfo().
 */

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <posix_config.h>
#include "network_internal.h"

/**
 * @funcname copy_text
 *
 * @description
 * Copies the first characters of a text into a buffer, with a 0 behind them.
 *
 * @params
 * @table
 * @row{text, const char *, [in] The text.}
 * @row{length, size_t, [in] How many characters of it.}
 * @row{buffer, char *, [out] The buffer.}
 * @row{size, socklen_t, [in] Its size, in bytes.}
 * @endtable
 *
 * @return 0, or EAI_OVERFLOW if the buffer is too small.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_COPY_TEXT_01}: If @p size is greater than
 *   @p{length}, @p copy_text() shall store the first @p length characters of
 *   @p text and a 0 at @p buffer and return 0.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_COPY_TEXT_01}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_COPY_TEXT_02}: If @p size is not greater than
 *   @p{length}, @p copy_text() shall return @p{EAI_OVERFLOW} without writing.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_COPY_TEXT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_COPY_TEXT_01}: If @p length is less than
 *   @p{size}, @p copy_text() shall copy @p length characters of @p text to
 *   @p{buffer}, set the character behind them to 0 and return 0.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_COPY_TEXT_01}
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_COPY_TEXT_02}: If @p length is not less than
 *   @p{size}, @p copy_text() shall return @p{EAI_OVERFLOW} without writing.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_COPY_TEXT_02}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_GETNAMEINFO_COPY_TEXT_01}
 * 2. If @p length is greater than or equal to @p size:
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_COPY_TEXT_02}
 *    1. Set @p error to @p{EAI_OVERFLOW}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_GETNAMEINFO_COPY_TEXT_01}
 *    1. Call @p memcpy() with the arguments @p buffer, @p text and @p length,
 *       and discard the result.
 *    2. Set @p{buffer[length]} to @p{'\0'}.
 * 4. Return @p error. @llrref{LLRQ_LIBC_GETNAMEINFO_COPY_TEXT_01},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_COPY_TEXT_02}
 *
 * @calls
 * - memcpy()
 */
static int copy_text(const char *text, size_t length, char *buffer,
                     socklen_t size)
{
    int error = 0;

    if (length >= size) {
        error = EAI_OVERFLOW;
    } else {
        (void) memcpy(buffer, text, length);
        buffer[length] = '\0';
    }

    return error;
}

/**
 * @funcname find_name
 *
 * @description
 * Finds the name of the host with an address.
 *
 * @params
 * @table
 * @row{address, const struct in_addr *, [in] The address, in network byte
 *   order.}
 * @endtable
 *
 * @return Its name in the configuration, or NULL if no host has this address.
 *
 * @globals
 * @table
 * @row{posix_config_hosts, const __libc_host_t[], The hosts of the project}
 * @row{posix_config_hosts_n, const uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a host}
 * @row{name, const char *, The name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_FIND_NAME_01}: If a host of the project has
 *   the address at @p{address}, @p find_name() shall return its name.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_01}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_FIND_NAME_02}: If no host has this address,
 *   @p find_name() shall return NULL.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_01}: If the @p address of one of the
 *   first @p{posix_config_hosts_n} elements of @p{posix_config_hosts} is the
 *   one at @p address in the byte order of the processor, @p find_name() shall
 *   return its @p{name}.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_FIND_NAME_01}
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_02}: If this is true for no element,
 *   @p find_name() shall return NULL.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_FIND_NAME_02}
 *
 * @design
 * 1. Set @p name to @p NULL. @llrref{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{posix_config_hosts_n},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_01},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_02}
 *    1. If @p{posix_config_hosts[i].address} is equal to
 *       @p{ntohl(address->s_addr)}:
 *       1. Set @p name to @p{posix_config_hosts[i].name}.
 *          @llrref{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_01}
 * 3. Return @p name. @llrref{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_01},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_FIND_NAME_02}
 *
 * @calls
 * - ntohl()
 */
static const char *find_name(const struct in_addr *address)
{
    const char *name = NULL;

    for (uint32_t i = 0U; i < posix_config_hosts_n; i++) {
        if (posix_config_hosts[i].address == ntohl(address->s_addr)) {
            name = posix_config_hosts[i].name;
        }
    }

    return name;
}

/**
 * @funcname write_host
 *
 * @description
 * Writes the name of the host with an address, or the address as a text if it
 * has none or the caller wants that.
 *
 * @params
 * @table
 * @row{address, const struct in_addr *, [in] The address, in network byte
 *   order.}
 * @row{flags, unsigned int, [in] The flags of getnameinfo().}
 * @row{node, char *, [out] The buffer for the name.}
 * @row{size, socklen_t, [in] Its size, in bytes.}
 * @endtable
 *
 * @return 0, EAI_NONAME or EAI_OVERFLOW.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error, or 0}
 * @row{length, size_t, The length of the name}
 * @row{name, const char *, The name, or NULL}
 * @row{text, char[], The address as a text}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_WRITE_HOST_01}: If a host has the address and
 *   @p flags has not @p{NI_NUMERICHOST}, @p write_host() shall write its name
 *   at @p{node}, or only what is before its first point if @p flags has
 *   @p{NI_NOFQDN}, and return 0.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_03}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_WRITE_HOST_02}: If no host has the address and
 *   @p flags has not @p{NI_NAMEREQD}, or a host has it and @p flags has
 *   @p{NI_NUMERICHOST}, @p write_host() shall write the address as a text at
 *   @p node and return 0.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_02}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_WRITE_HOST_03}: If no host has the address and
 *   @p flags has @p{NI_NAMEREQD}, @p write_host() shall return @p{EAI_NONAME}.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_01}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_WRITE_HOST_04}: If the buffer is too small,
 *   @p write_host() shall return @p{EAI_OVERFLOW}.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_02,
 *     LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_01}: If @p find_name() returns NULL
 *   for @p address and @p flags has the bit @p{NI_NAMEREQD}, @p write_host()
 *   shall return @p{EAI_NONAME}.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_WRITE_HOST_03}
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_02}: If @p find_name() returns NULL
 *   and @p flags has not the bit @p{NI_NAMEREQD}, or it returns a name and
 *   @p flags has the bit @p{NI_NUMERICHOST}, @p write_host() shall call
 *   @p copy_text() once with the text that @p inet_ntop() makes of @p{address},
 *   its length, @p node and @p{size}, and return the result.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_WRITE_HOST_02,
 *     HLRQ_LIBC_GETNAMEINFO_WRITE_HOST_04}
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_03}: If @p find_name() returns a
 *   name and @p flags has not the bit @p{NI_NUMERICHOST}, @p write_host() shall
 *   call @p copy_text() once with the name, its length (that of the part before
 *   its first point if @p flags has the bit @p{NI_NOFQDN}), @p node and
 *   @p{size}, and return the result.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_WRITE_HOST_01,
 *     HLRQ_LIBC_GETNAMEINFO_WRITE_HOST_04}
 *
 * @design
 * 1. Set @p name to @p{find_name(address)}.
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_01},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_02},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_03}
 * 2. If @p name is NULL and @p{(flags & (unsigned int) NI_NAMEREQD)} is not
 *    equal to @p{0U}: @llrref{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_01}
 *    1. Set @p error to @p{EAI_NONAME}.
 * 3. Otherwise, if @p name is NULL or
 *    @p{(flags & (unsigned int) NI_NUMERICHOST)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_02}
 *    1. Call @p inet_ntop() with the arguments @p{AF_INET}, @p address, @p text
 *       and @p{(socklen_t) sizeof(text)}, and discard the result.
 *    2. Set @p error to @p{copy_text(text, strlen(text), node, size)}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_03}
 *    1. Set @p length to @p{strlen(name)}.
 *    2. If @p{(flags & (unsigned int) NI_NOFQDN)} is not equal to @p{0U}:
 *       1. Set @p length to @p{strcspn(name, ".")}.
 *    3. Set @p error to @p{copy_text(name, length, node, size)}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_01},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_02},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_WRITE_HOST_03}
 *
 * @calls
 * - find_name()
 * - inet_ntop()
 * - strlen()
 * - copy_text()
 * - strcspn()
 */
static int write_host(const struct in_addr *address, unsigned int flags,
                      char *node, socklen_t size)
{
    const char *name = find_name(address);
    char text[INET_ADDRSTRLEN];
    size_t length;
    int error;

    if ((name == NULL) && ((flags & (unsigned int) NI_NAMEREQD) != 0U)) {
        error = EAI_NONAME;
    } else if ((name == NULL) ||
               ((flags & (unsigned int) NI_NUMERICHOST) != 0U)) {
        (void) inet_ntop(AF_INET, address, text, (socklen_t) sizeof(text));
        error = copy_text(text, strlen(text), node, size);
    } else {
        length = strlen(name);
        if ((flags & (unsigned int) NI_NOFQDN) != 0U) {
            length = strcspn(name, ".");
        }
        error = copy_text(name, length, node, size);
    }

    return error;
}

/**
 * @funcname getnameinfo
 *
 * @description
 * Finds the name of the host with an address, and the text of a port (POSIX).
 * The hosts are those of the configuration of the project (Hosts). No service
 * has a name.
 *
 * @params
 * @table
 * @row{sa, const struct sockaddr *, [in] The address of a socket.}
 * @row{salen, socklen_t, [in] Its length, in bytes.}
 * @row{node, char *, [out] The buffer for the name of the host, or NULL.}
 * @row{nodelen, socklen_t, [in] Its size, in bytes, or 0.}
 * @row{service, char *, [out] The buffer for the port, or NULL.}
 * @row{servicelen, socklen_t, [in] Its size, in bytes, or 0.}
 * @row{flags, int, [in] What the caller wants: NI_NUMERICHOST, for example.}
 * @endtable
 *
 * @return 0, or EAI_BADFLAGS, EAI_FAMILY, EAI_NONAME or EAI_OVERFLOW.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, struct sockaddr_in, The address}
 * @row{error, int, The error, or 0}
 * @row{length, const size_t, The length of the port as a text}
 * @row{text, char[], The port as a text}
 * @row{wants_node, const bool, Whether the caller wants the host}
 * @row{wants_service, const bool, Whether the caller wants the port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_01}: If @p sa is an address of
 *   IPv4, @p node is not NULL and @p nodelen is not 0, @p getnameinfo() shall
 *   write the name of the host at @p node as @p flags says, or its address as a
 *   text if it has no name.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_02}: If @p sa is an address of
 *   IPv4, @p service is not NULL and @p servicelen is not 0, @p getnameinfo()
 *   shall write its port as a decimal text at @p{service}.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_03}: If it has written all that is
 *   wanted, @p getnameinfo() shall return 0.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04,
 *     LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04}: If @p flags has a bit that is
 *   none of the flags of the standard, @p getnameinfo() shall return
 *   @p{EAI_BADFLAGS}.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_01}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}: If @p salen is less than the
 *   length of an address of IPv4, or the family of the address is another one,
 *   @p getnameinfo() shall return @p{EAI_FAMILY}.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_02}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_06}: If neither the host nor the
 *   port is wanted, or the host has no name and @p flags has @p{NI_NAMEREQD},
 *   @p getnameinfo() shall return @p{EAI_NONAME}.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_03,
 *     LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04}
 * - @hlrid{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_07}: If a buffer is too small,
 *   @p getnameinfo() shall return @p{EAI_OVERFLOW}.
 *   @traced_from{SRQ_LIBC_NET_009}
 *   @traces_to{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04,
 *     LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_01}: If @p flags has a bit that is
 *   not in @p{NI_KNOWN_FLAGS}, @p getnameinfo() shall return @p{EAI_BADFLAGS}.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04}
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_02}: If the flags are right, and
 *   @p salen is less than the size of a @p{struct sockaddr_in} or @p sa_family
 *   at @p sa is not @p{AF_INET}, @p getnameinfo() shall return @p{EAI_FAMILY}.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_03}: If these are right, and
 *   @p node is NULL or @p nodelen is 0, and @p service is NULL or @p servicelen
 *   is 0, @p getnameinfo() shall return @p{EAI_NONAME}.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_06}
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04}: If these are right, @p node
 *   is not NULL and @p nodelen is not 0, @p getnameinfo() shall call
 *   @p write_host() once with the address, @p{flags}, @p node and @p{nodelen},
 *   and return its result if it is not 0.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_01,
 *     HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_03,
 *     HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_06,
 *     HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_07}
 * - @llrid{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}: If these are right,
 *   @p service is not NULL, @p servicelen is not 0, and @p write_host() is not
 *   called or returns 0, @p getnameinfo() shall call @p copy_text() once with
 *   the digits that @p{__libc_write_number()} makes of the port, their number,
 *   @p service and @p{servicelen}, and return its result.
 *   @traced_from{HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_02,
 *     HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_03,
 *     HLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_07}
 *
 * @design
 * 1. Set @p wants_node to whether @p node is not NULL and @p nodelen is greater
 *    than @p{0U}. @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_03},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04}
 * 2. Set @p wants_service to whether @p service is not NULL and @p servicelen
 *    is greater than @p{0U}. @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_03},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}
 * 3. Set @p error to @p 0. @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}
 * 4. If @p{((unsigned int) flags & ~NI_KNOWN_FLAGS)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_01}
 *    1. Set @p error to @p{EAI_BADFLAGS}.
 * 5. Otherwise, if @p salen is less than @p{sizeof(address)} or
 *    @p{sa->sa_family} is not equal to @p{(sa_family_t) AF_INET}:
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_02}
 *    1. Set @p error to @p{EAI_FAMILY}.
 * 6. Otherwise, if @p wants_node is false and @p wants_service is false:
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_03}
 *    1. Set @p error to @p{EAI_NONAME}.
 * 7. Otherwise: @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}
 *    1. Call @p memcpy() with the arguments the address of @p address, @p sa
 *       and @p{sizeof(address)}, and discard the result.
 *    2. If @p wants_node is true: @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04}
 *       1. Set @p error to @p{write_host(&address.sin_addr, (unsigned int)
 *          flags, node, nodelen)}.
 *    3. If @p error is equal to @p 0 and @p wants_service is true:
 *       @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}
 *       1. Set @p length to
 *          @p{__libc_write_number(ntohs(address.sin_port), text)}.
 *       2. Set @p error to @p{copy_text(text, length, service, servicelen)}.
 * 8. Return @p error. @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_01},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_02},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_03},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_04},
 *    @llrref{LLRQ_LIBC_GETNAMEINFO_GETNAMEINFO_05}
 *
 * @calls
 * - memcpy()
 * - write_host()
 * - ntohs()
 * - `__libc_write_number()`
 * - copy_text()
 */
int getnameinfo(const struct sockaddr *sa, socklen_t salen, char *node,
                socklen_t nodelen, char *service, socklen_t servicelen,
                int flags)
{
    const bool wants_node = (node != NULL) && (nodelen > 0U);
    const bool wants_service = (service != NULL) && (servicelen > 0U);
    struct sockaddr_in address;
    int error = 0;

    if (((unsigned int) flags & ~NI_KNOWN_FLAGS) != 0U) {
        error = EAI_BADFLAGS;
    } else if ((salen < sizeof(address)) ||
               (sa->sa_family != (sa_family_t) AF_INET)) {
        error = EAI_FAMILY;
    } else if (!wants_node && !wants_service) {
        error = EAI_NONAME;
    } else {
        (void) memcpy(&address, sa, sizeof(address));
        if (wants_node) {
            error = write_host(&address.sin_addr, (unsigned int) flags, node,
                               nodelen);
        }
        if ((error == 0) && wants_service) {
            char text[PORT_TEXT_BYTES];
            const size_t length =
                __libc_write_number(ntohs(address.sin_port), text);

            // No service has a name.
            error = copy_text(text, length, service, servicelen);
        }
    }

    return error;
}
