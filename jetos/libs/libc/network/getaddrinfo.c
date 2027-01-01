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

// getaddrinfo() and freeaddrinfo() of libc.

/*
	MISRA C:2025 Rule 11.3 deviation (this file): the standard wants an
	address of IPv4 as one of any family.

	MISRA C:2025 Rule 21.3 and Rule 11.5 deviation (this file): the standard
	wants getaddrinfo() to allocate its result, and freeaddrinfo() to free
	it; calloc() returns a pointer to void.
*/

/**
 * @file
 * getaddrinfo() and freeaddrinfo().
 */

#include <arpa/inet.h>
#include <ctype.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <posix_config.h>
#include "network_internal.h"

/**
 * @funcname check_hints
 *
 * @description
 * Checks whether there can be an address as the caller of getaddrinfo() wants
 * it: one of IPv4 for messages.
 *
 * @params
 * @table
 * @row{hints, const struct addrinfo *, [in] What the caller wants.}
 * @endtable
 *
 * @return 0, EAI_BADFLAGS, EAI_FAMILY, EAI_SOCKTYPE or EAI_NONAME.
 *
 * @globals
 * @table
 * @row{posix_config_address, const uint32_t, The address of the partition, or
 *   0}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error, or 0}
 * @row{flags, const unsigned int, The flags}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_01}: If @p hints wants an address
 *   of IPv4 or of any family, for messages or for any type of socket, with UDP
 *   or with any protocol, and the partition has an address or the flag
 *   @p{AI_ADDRCONFIG} is not set, @p check_hints() shall return 0.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_06}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_02}: If the flags have a bit that
 *   is none of the flags of the standard, @p check_hints() shall return
 *   @p{EAI_BADFLAGS}.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_01}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_03}: If the family is another one,
 *   @p check_hints() shall return @p{EAI_FAMILY}.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_02}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_04}: If the type of socket is
 *   another one, @p check_hints() shall return @p{EAI_SOCKTYPE}.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_03}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_05}: If the protocol is another
 *   one, or the flag @p{AI_ADDRCONFIG} is set and the partition has no address,
 *   @p check_hints() shall return @p{EAI_NONAME}.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_04,
 *     LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_01}: If @p ai_flags of @p hints
 *   has a bit that is not in @p{AI_KNOWN_FLAGS}, @p check_hints() shall return
 *   @p{EAI_BADFLAGS}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_02}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_02}: If the flags are right and
 *   @p ai_family is neither @p{AF_UNSPEC} nor @p{AF_INET}, @p check_hints()
 *   shall return @p{EAI_FAMILY}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_03}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_03}: If these are right and
 *   @p ai_socktype is neither 0 nor @p{SOCK_DGRAM}, @p check_hints() shall
 *   return @p{EAI_SOCKTYPE}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_04}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_04}: If these are right and
 *   @p ai_protocol is neither 0 nor @p{IPPROTO_UDP}, @p check_hints() shall
 *   return @p{EAI_NONAME}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_05}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_05}: If these are right,
 *   @p ai_flags has the bit @p{AI_ADDRCONFIG} and @p{posix_config_address} is
 *   0, @p check_hints() shall return @p{EAI_NONAME}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_05}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_06}: If these are right, and
 *   @p ai_flags has not the bit @p{AI_ADDRCONFIG} or @p{posix_config_address}
 *   is not 0, @p check_hints() shall return 0.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_CHECK_HINTS_01}
 *
 * @design
 * 1. Set @p flags to @p{(unsigned int) hints->ai_flags}.
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_01},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_05},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_06}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_06}
 * 3. If @p{(flags & ~AI_KNOWN_FLAGS)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_01}
 *    1. Set @p error to @p{EAI_BADFLAGS}.
 * 4. Otherwise, if @p{hints->ai_family} is not equal to @p{AF_UNSPEC} and not
 *    equal to @p{AF_INET}: @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_02}
 *    1. Set @p error to @p{EAI_FAMILY}.
 * 5. Otherwise, if @p{hints->ai_socktype} is not equal to @p{0} and not equal
 *    to @p{SOCK_DGRAM}: @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_03}
 *    1. Set @p error to @p{EAI_SOCKTYPE}.
 * 6. Otherwise, if @p{hints->ai_protocol} is not equal to @p{0} and not equal
 *    to @p{IPPROTO_UDP}: @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_04}
 *    1. Set @p error to @p{EAI_NONAME}.
 * 7. Otherwise, if @p{(flags & (unsigned int) AI_ADDRCONFIG)} is not equal to
 *    @p{0U} and @p{posix_config_address} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_05}
 *    1. Set @p error to @p{EAI_NONAME}.
 * 8. Return @p error. @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_01},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_02},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_03},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_04},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_05},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_CHECK_HINTS_06}
 *
 * @calls
 * None.
 */
static int check_hints(const struct addrinfo *hints)
{
    const unsigned int flags = (unsigned int) hints->ai_flags;
    int error = 0;

    if ((flags & ~AI_KNOWN_FLAGS) != 0U) {
        error = EAI_BADFLAGS;
    } else if ((hints->ai_family != AF_UNSPEC) &&
               (hints->ai_family != AF_INET)) {
        error = EAI_FAMILY;
    } else if ((hints->ai_socktype != 0) &&
               (hints->ai_socktype != SOCK_DGRAM)) {
        error = EAI_SOCKTYPE;
    } else if ((hints->ai_protocol != 0) &&
               (hints->ai_protocol != IPPROTO_UDP)) {
        // No address can be used with this protocol.
        error = EAI_NONAME;
    } else if (((flags & (unsigned int) AI_ADDRCONFIG) != 0U) &&
               (posix_config_address == 0U)) {
        error = EAI_NONAME;
    } else {
        // There can be an address for that.
    }

    return error;
}

/**
 * @funcname find_port
 *
 * @description
 * Finds the port of a service. A service has no name here: it is the port as a
 * decimal text.
 *
 * @params
 * @table
 * @row{servname, const char *, [in] The service, or NULL for none.}
 * @row{flags, unsigned int, [in] The flags of getaddrinfo().}
 * @row{port, uint16_t *, [out] The port, or 0 for no service.}
 * @endtable
 *
 * @return 0, EAI_SERVICE or EAI_NONAME.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error, or 0}
 * @row{length, size_t, How many digits are read}
 * @row{value, unsigned int, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_FIND_PORT_01}: If @p servname is a decimal
 *   number from 0 to 65535 as a text, @p find_port() shall store it at @p port
 *   and return 0.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_FIND_PORT_01}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_FIND_PORT_02}: If @p servname is NULL,
 *   @p find_port() shall store 0 at @p port and return 0.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_FIND_PORT_02}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_FIND_PORT_03}: If @p servname is another text,
 *   @p find_port() shall return @p{EAI_NONAME} if @p flags has
 *   @p{AI_NUMERICSERV}, and @p{EAI_SERVICE} if not.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_FIND_PORT_03,
 *     LLRQ_LIBC_GETADDRINFO_FIND_PORT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FIND_PORT_01}: If @p servname is not NULL, has
 *   at least one digit and nothing but digits, and they are a number that is
 *   not greater than @p{PORT_MAX}, @p find_port() shall store this number at
 *   @p port and return 0.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FIND_PORT_01}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FIND_PORT_02}: If @p servname is NULL,
 *   @p find_port() shall store 0 at @p port and return 0.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FIND_PORT_02}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FIND_PORT_03}: If @p servname is not NULL and
 *   is no such number, @p find_port() shall return @p{EAI_NONAME} if @p flags
 *   has the bit @p{AI_NUMERICSERV}, and @p{EAI_SERVICE} if it has not.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FIND_PORT_03}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FIND_PORT_04}: @p find_port() shall read no
 *   further digit as soon as the number is greater than @p{PORT_MAX}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FIND_PORT_03}
 *
 * @design
 * 1. Set @p value to @p{0U}. @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_02}
 * 2. Set @p length to @p{0U}. @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_01}
 * 3. Set @p error to @p 0. @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_01},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_02}
 * 4. If @p servname is not NULL: @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_01},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_03}
 *    1. While @p{isdigit((int) servname[length])} is not equal to @p{0} and
 *       @p value is less than or equal to @p{PORT_MAX}:
 *       @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_01},
 *       @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_04}
 *       1. Set @p value to @p{(value * DECIMAL_BASE) + ((unsigned int)
 *          servname[length] - (unsigned int) '0')}.
 *       2. Increment @p length.
 *    2. If @p length is equal to @p{0U}, @p{servname[length]} is not equal to
 *       @p{'\0'} or @p value is greater than @p{PORT_MAX}:
 *       @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_03}
 *       1. If @p{(flags & (unsigned int) AI_NUMERICSERV)} is not equal to
 *          @p{0U}:
 *          1. Set @p error to @p{EAI_NONAME}.
 *       2. Otherwise:
 *          1. Set @p error to @p{EAI_SERVICE}.
 * 5. Set @p{*port} to @p{(uint16_t) (value & PORT_MAX)}.
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_01},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_02}
 * 6. Return @p error. @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_01},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_02},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_PORT_03}
 *
 * @calls
 * - isdigit()
 */
static int find_port(const char *servname, unsigned int flags, uint16_t *port)
{
    unsigned int value = 0U;
    size_t length = 0U;
    int error = 0;

    if (servname != NULL) {
        while ((isdigit((int) servname[length]) != 0) && (value <= PORT_MAX)) {
            value = (value * DECIMAL_BASE) +
                    ((unsigned int) servname[length] - (unsigned int) '0');
            length++;
        }
        if ((length > 0U) && (servname[length] == '\0') &&
            (value <= PORT_MAX)) {
            // It is a port.
        } else if ((flags & (unsigned int) AI_NUMERICSERV) != 0U) {
            error = EAI_NONAME;
        } else {
            error = EAI_SERVICE;
        }
    }
    *port = (uint16_t) (value & PORT_MAX);

    return error;
}

/**
 * @funcname find_address
 *
 * @description
 * Finds the address of a host and its canonical name: the one of config.xml, or
 * the text of the address if the host is an address.
 *
 * @params
 * @table
 * @row{nodename, const char *, [in] The name of the host or its address as a
 *   text, or NULL for the partition itself.}
 * @row{flags, unsigned int, [in] The flags of getaddrinfo().}
 * @row{address, struct in_addr *, [out] The address.}
 * @row{name, const char **, [out] The canonical name, or NULL for the partition
 *   itself.}
 * @endtable
 *
 * @return 0 or EAI_NONAME.
 *
 * @globals
 * @table
 * @row{posix_config_hosts, const __libc_host_t[], The hosts of the project}
 * @row{posix_config_hosts_n, const uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error, or 0}
 * @row{i, uint32_t, The index of a host}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_01}: If @p nodename is the text
 *   of an address, @p find_address() shall store the address at @p address and
 *   @p nodename at @p name and return 0.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_02,
 *     LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_05}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_02}: If @p nodename is the name
 *   of a host of the project, capital and small letters being the same, and
 *   @p flags has not @p{AI_NUMERICHOST}, @p find_address() shall store its
 *   address at @p address and its name in the configuration at @p name and
 *   return 0.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_03}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_03}: If @p nodename is NULL,
 *   @p find_address() shall store at @p address any address (0.0.0.0) if
 *   @p flags has @p{AI_PASSIVE}, and that of the partition itself (127.0.0.1)
 *   if not, and NULL at @p name and return 0.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_01,
 *     LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_05}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_04}: If @p nodename is none of
 *   these, @p find_address() shall return @p{EAI_NONAME}.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_01}: If @p nodename is NULL,
 *   @p find_address() shall store @p{INADDR_ANY} at @p address if @p flags has
 *   the bit @p{AI_PASSIVE}, and @p{ADDRESS_LOOPBACK} if it has not, in network
 *   byte order, and return 0.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_03}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_02}: If @p inet_pton() returns 1
 *   for @p{nodename}, @p find_address() shall return 0 with the address that
 *   this function has stored at @p{address}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_01}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_03}: If @p inet_pton() does not
 *   return 1, @p flags has not the bit @p{AI_NUMERICHOST}, and @p strcasecmp()
 *   returns 0 for @p nodename and the @p name of one of the first
 *   @p{posix_config_hosts_n} elements of @p{posix_config_hosts},
 *   @p find_address() shall store its @p{address}, in network byte order, at
 *   @p address and its @p name at @p name and return 0.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_02}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_04}: If @p inet_pton() does not
 *   return 1, and @p flags has the bit @p{AI_NUMERICHOST} or there is no such
 *   element, @p find_address() shall return @p{EAI_NONAME}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_04}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_05}: If it does not find such an
 *   element, @p find_address() shall store @p nodename at @p{name}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_01,
 *     HLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_01},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_02}
 * 2. Set @p{*name} to @p nodename.
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_05}
 * 3. If @p nodename is NULL: @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_01}
 *    1. Set @p{address->s_addr} to @p{htonl(ADDRESS_LOOPBACK)}.
 *    2. If @p{(flags & (unsigned int) AI_PASSIVE)} is not equal to @p{0U}:
 *       1. Set @p{address->s_addr} to @p{htonl(INADDR_ANY)}.
 * 4. Otherwise, if @p{inet_pton(AF_INET, nodename, address)} is not equal to
 *    @p 1: @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_02},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_03},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_04}
 *    1. Set @p error to @p{EAI_NONAME}.
 *       @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_04}
 *    2. If @p{(flags & (unsigned int) AI_NUMERICHOST)} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_03},
 *       @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_04}
 *       1. Set @p i to @p{0U}; then while @p i is less than
 *          @p{posix_config_hosts_n}, repeat (after each pass: increment @p i):
 *          1. If @p{strcasecmp(posix_config_hosts[i].name, nodename)} is equal
 *             to @p{0}: @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_03}
 *             1. Set @p{address->s_addr} to
 *                @p{htonl(posix_config_hosts[i].address)}.
 *             2. Set @p{*name} to @p{posix_config_hosts[i].name}.
 *             3. Set @p error to @p 0.
 * 5. Return @p error. @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_01},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_02},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_03},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_FIND_ADDRESS_04}
 *
 * @calls
 * - htonl()
 * - inet_pton()
 * - strcasecmp()
 */
static int find_address(const char *nodename, unsigned int flags,
                        struct in_addr *address, const char **name)
{
    int error = 0;

    *name = nodename;
    if (nodename == NULL) {
        address->s_addr = htonl(ADDRESS_LOOPBACK);
        if ((flags & (unsigned int) AI_PASSIVE) != 0U) {
            address->s_addr = htonl(INADDR_ANY);
        }
    } else if (inet_pton(AF_INET, nodename, address) != 1) {
        error = EAI_NONAME;
        if ((flags & (unsigned int) AI_NUMERICHOST) == 0U) {
            for (uint32_t i = 0U; i < posix_config_hosts_n; i++) {
                if (strcasecmp(posix_config_hosts[i].name, nodename) == 0) {
                    address->s_addr = htonl(posix_config_hosts[i].address);
                    *name = posix_config_hosts[i].name;
                    error = 0;
                }
            }
        }
    } else {
        // It is an address.
    }

    return error;
}

/**
 * @funcname getaddrinfo
 *
 * @description
 * Finds the address of a host and the port of a service (POSIX). The hosts are
 * those of the configuration of the project (Hosts), so nothing is sent to find
 * one.
 *
 * There is always one result: an address of IPv4 for messages. The function
 * allocates it, and freeaddrinfo() frees it.
 *
 * @params
 * @table
 * @row{nodename, const char *, [in] The host: its name or its address as a
 *   text, or NULL for the partition itself.}
 * @row{servname, const char *, [in] The service: a port as a text, or NULL for
 *   none.}
 * @row{hints, const struct addrinfo *, [in] What the caller wants, or NULL for
 *   anything.}
 * @row{res, struct addrinfo **, [out] The result.}
 * @endtable
 *
 * @return 0, or EAI_BADFLAGS, EAI_FAMILY, EAI_SOCKTYPE, EAI_NONAME, EAI_SERVICE
 *         or EAI_MEMORY.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, struct in_addr, The address of the host}
 * @row{error, int, The error, or 0}
 * @row{flags, unsigned int, The flags}
 * @row{name, const char *, The canonical name of the host, or NULL}
 * @row{no_hints, static const struct addrinfo, What a caller wants who says
 *   nothing}
 * @row{port, uint16_t, The port}
 * @row{result, __libc_addrinfo_t *, The result}
 * @row{wanted, const struct addrinfo *, What the caller wants}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_01}: If there are the host
 *   @p nodename and the service @p servname as @p hints wants them,
 *   @p getaddrinfo() shall store at @p res the address of an allocated
 *   structure with their address and port, the family @p{AF_INET}, the type
 *   @p{SOCK_DGRAM}, the protocol @p{IPPROTO_UDP} and no next structure, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_04,
 *     LLRQ_LIBC_GETADDRINFO_GETADDRINFO_05}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_02}: If @p hints has the flag
 *   @p{AI_CANONNAME} and @p nodename is not NULL, the structure shall have the
 *   canonical name of the host, and NULL in any other case.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_06}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_03}: If @p nodename and
 *   @p servname are both NULL, @p getaddrinfo() shall return @p{EAI_NONAME}.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_01}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_04}: If there is no such host, no
 *   such service, or no address as @p hints wants it, @p getaddrinfo() shall
 *   return the error that says so (@p{EAI_BADFLAGS}, @p{EAI_FAMILY},
 *   @p{EAI_SOCKTYPE}, @p{EAI_NONAME} or @p{EAI_SERVICE}).
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_02,
 *     LLRQ_LIBC_GETADDRINFO_GETADDRINFO_03}
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_05}: If there is no memory for the
 *   structure, @p getaddrinfo() shall return @p{EAI_MEMORY}.
 *   @traced_from{SRQ_LIBC_NET_007}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_01}: If @p nodename and
 *   @p servname are both NULL, @p getaddrinfo() shall return @p{EAI_NONAME}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_03}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_02}: If one of them is not NULL,
 *   @p getaddrinfo() shall call @p check_hints() once with @p{hints}, or with a
 *   structure that has @p{AF_UNSPEC} and 0 in all other members if @p hints is
 *   NULL, and return its result if it is not 0.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_04}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_03}: If @p check_hints() returns
 *   0, @p getaddrinfo() shall call @p find_port() once with @p servname and the
 *   flags, and, if this returns 0, @p find_address() once with @p nodename and
 *   the flags, and return the first result that is not 0.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_04}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_04}: If all three return 0,
 *   @p getaddrinfo() shall call @p calloc() once for one @p{__libc_addrinfo_t}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_01}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_05}: If @p calloc() does not
 *   return NULL, @p getaddrinfo() shall set in the structure @p sin_family of
 *   @p address to @p{AF_INET}, its @p sin_port to the port in network byte
 *   order and its @p sin_addr to the address; @p ai_family of @p info to
 *   @p{AF_INET}, its @p ai_socktype to @p{SOCK_DGRAM}, its @p ai_protocol to
 *   @p{IPPROTO_UDP}, its @p ai_addrlen to the size of @p address and its
 *   @p ai_addr to that of @p{address}, leave the other members 0, store the
 *   address of @p info at @p res and return 0.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_01}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_06}: If @p calloc() does not
 *   return NULL, the flags have the bit @p{AI_CANONNAME} and @p find_address()
 *   has stored another name than NULL, @p getaddrinfo() shall copy at most
 *   @p{HOST_NAME_MAX} characters of it to @p name of the structure and set
 *   @p ai_canonname of @p info to this copy.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_02}
 * - @llrid{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_07}: If @p calloc() returns NULL,
 *   @p getaddrinfo() shall return @p{EAI_MEMORY}.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_GETADDRINFO_05}
 *
 * @design
 * 1. Set @p no_hints to a structure with @p{AF_UNSPEC} in @p ai_family and 0 in
 *    all other members (static). @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_02}
 * 2. Set @p wanted to @p hints. @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_02}
 * 3. Set @p name to @p NULL. @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_06}
 * 4. Set @p address to a structure with 0 in @p s_addr.
 *    @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_03}
 * 5. Set @p port to @p{0U}. @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_03}
 * 6. Set @p error to @p{EAI_NONAME}.
 *    @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_01}
 * 7. If @p wanted is NULL: @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_02}
 *    1. Set @p wanted to the address of @p no_hints.
 * 8. Set @p flags to @p{(unsigned int) wanted->ai_flags}.
 *    @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_03},
 *    @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_06}
 * 9. If @p nodename is not NULL or @p servname is not NULL:
 *    @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_02}
 *    1. Set @p error to @p{check_hints(wanted)}.
 * 10. If @p error is equal to @p 0:
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_03}
 *     1. Set @p error to @p{find_port(servname, flags, &port)}.
 * 11. If @p error is equal to @p 0:
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_03}
 *     1. Set @p error to @p{find_address(nodename, flags, &address, &name)}.
 * 12. If @p error is equal to @p 0:
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_04},
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_05},
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_06},
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_07}
 *     1. Set @p result to @p{calloc(1U, sizeof(*result))}.
 *        @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_04}
 *     2. If @p result is NULL: @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_07}
 *        1. Set @p error to @p{EAI_MEMORY}.
 *     3. Otherwise: @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_05}
 *        1. Set @p{result->address.sin_family} to @p{(sa_family_t) AF_INET}.
 *        2. Set @p{result->address.sin_port} to @p{htons(port)}.
 *        3. Set @p{result->address.sin_addr} to @p address.
 *        4. Set @p{result->info.ai_family} to @p{AF_INET}.
 *        5. Set @p{result->info.ai_socktype} to @p{SOCK_DGRAM}.
 *        6. Set @p{result->info.ai_protocol} to @p{IPPROTO_UDP}.
 *        7. Set @p{result->info.ai_addrlen} to
 *           @p{(socklen_t) sizeof(result->address)}.
 *        8. Set @p{result->info.ai_addr} to the address of @p{result->address}.
 *        9. If @p name is not NULL and
 *           @p{(flags & (unsigned int) AI_CANONNAME)} is not equal to @p{0U}:
 *           @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_06}
 *           1. Call @p strncpy() with the arguments @p{result->name}, @p name
 *              and @p{HOST_NAME_MAX}, and discard the result.
 *           2. Set @p{result->info.ai_canonname} to @p{result->name}.
 *        10. Set @p{*res} to the address of @p{result->info}.
 * 13. Return @p error. @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_01},
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_02},
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_03},
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_05},
 *     @llrref{LLRQ_LIBC_GETADDRINFO_GETADDRINFO_07}
 *
 * @calls
 * - check_hints()
 * - find_port()
 * - find_address()
 * - calloc()
 * - htons()
 * - strncpy()
 */
int getaddrinfo(const char *nodename, const char *servname,
                const struct addrinfo *hints, struct addrinfo **res)
{
    static const struct addrinfo no_hints = { .ai_family = AF_UNSPEC };
    const struct addrinfo *wanted = hints;
    const char *name = NULL;
    struct in_addr address = { .s_addr = 0U };
    uint16_t port = 0U;
    unsigned int flags;
    int error = EAI_NONAME;

    if (wanted == NULL) {
        wanted = &no_hints;
    }
    flags = (unsigned int) wanted->ai_flags;

    if ((nodename != NULL) || (servname != NULL)) {
        error = check_hints(wanted);
    }
    if (error == 0) {
        error = find_port(servname, flags, &port);
    }
    if (error == 0) {
        error = find_address(nodename, flags, &address, &name);
    }
    if (error == 0) {
        __libc_addrinfo_t *result = calloc(1U, sizeof(*result));

        if (result == NULL) {
            error = EAI_MEMORY;
        } else {
            result->address.sin_family = (sa_family_t) AF_INET;
            result->address.sin_port = htons(port);
            result->address.sin_addr = address;
            result->info.ai_family = AF_INET;
            result->info.ai_socktype = SOCK_DGRAM;
            result->info.ai_protocol = IPPROTO_UDP;
            result->info.ai_addrlen = (socklen_t) sizeof(result->address);
            result->info.ai_addr = (struct sockaddr *) &result->address;
            if ((name != NULL) &&
                ((flags & (unsigned int) AI_CANONNAME) != 0U)) {
                (void) strncpy(result->name, name, HOST_NAME_MAX);
                result->info.ai_canonname = result->name;
            }
            *res = &result->info;
        }
    }

    return error;
}

/**
 * @funcname freeaddrinfo
 *
 * @description
 * Frees a list of results of getaddrinfo() (POSIX), also a part of one, or one
 * that the application has put together.
 *
 * @params
 * @table
 * @row{ai, struct addrinfo *, [in] The first structure of the list, or NULL.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{current, struct addrinfo *, The structure to free}
 * @row{next, struct addrinfo *, The one after it, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETADDRINFO_FREEADDRINFO_01}: @p freeaddrinfo() shall free
 *   the memory of the structure at @p ai and of all structures that follow it
 *   in the list, without changing @p{errno}.
 *   @traced_from{SRQ_LIBC_NET_008}
 *   @traces_to{LLRQ_LIBC_GETADDRINFO_FREEADDRINFO_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETADDRINFO_FREEADDRINFO_01}: @p freeaddrinfo() shall call
 *   @p free() once for the structure at @p ai and for each one that @p ai_next
 *   of the one before refers to, until this is NULL, and read @p ai_next of
 *   each before that.
 *   @traced_from{HLRQ_LIBC_GETADDRINFO_FREEADDRINFO_01}
 *
 * @design
 * 1. Set @p next to @p ai. @llrref{LLRQ_LIBC_GETADDRINFO_FREEADDRINFO_01}
 * 2. While @p next is not NULL: @llrref{LLRQ_LIBC_GETADDRINFO_FREEADDRINFO_01}
 *    1. Set @p current to @p next.
 *    2. Set @p next to @p{current->ai_next}.
 *    3. Call @p free() with the argument @p current.
 *
 * @calls
 * - free()
 */
void freeaddrinfo(struct addrinfo *ai)
{
    struct addrinfo *next = ai;

    while (next != NULL) {
        struct addrinfo *current = next;

        next = current->ai_next;
        // It is the first member of what getaddrinfo() has allocated.
        free(current);
    }
}
