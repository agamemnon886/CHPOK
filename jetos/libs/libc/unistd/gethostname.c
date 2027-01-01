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

// gethostname() of libc.

/**
 * @file
 * gethostname().
 */

#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <posix_config.h>

/**
 * @funcname gethostname
 *
 * @description
 * Gives the name of the host that the partition is (POSIX): the one of the
 * configuration of the project (Hosts), or that of the partition if it is no
 * host. A name that is too long is cut off, without a 0 at its end.
 *
 * @params
 * @table
 * @row{name, char *, [out] The buffer for the name.}
 * @row{namelen, size_t, [in] Its size, in bytes.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{posix_config_host_name, const char[], The name of the host, or of the
 *   partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GETHOSTNAME_GETHOSTNAME_01}: If @p namelen is greater than
 *   the length of the name, @p gethostname() shall store the name and a 0 at
 *   @p name and return 0.
 *   @traced_from{SRQ_LIBC_NET_010}
 *   @traces_to{LLRQ_LIBC_GETHOSTNAME_GETHOSTNAME_01}
 * - @hlrid{HLRQ_LIBC_GETHOSTNAME_GETHOSTNAME_02}: If @p namelen is not greater
 *   than the length of the name, @p gethostname() shall store the first
 *   @p namelen characters of the name at @p name and return 0.
 *   @traced_from{SRQ_LIBC_NET_010}
 *   @traces_to{LLRQ_LIBC_GETHOSTNAME_GETHOSTNAME_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GETHOSTNAME_GETHOSTNAME_01}: @p gethostname() shall call
 *   @p strncpy() once with @p{name}, @p{posix_config_host_name} and
 *   @p{namelen}, and return 0.
 *   @traced_from{HLRQ_LIBC_GETHOSTNAME_GETHOSTNAME_01,
 *     HLRQ_LIBC_GETHOSTNAME_GETHOSTNAME_02}
 *
 * @design
 * 1. Call @p strncpy() with the arguments @p name, @p{posix_config_host_name}
 *    and @p namelen, and discard the result.
 *    @llrref{LLRQ_LIBC_GETHOSTNAME_GETHOSTNAME_01}
 * 2. Return @p 0. @llrref{LLRQ_LIBC_GETHOSTNAME_GETHOSTNAME_01}
 *
 * @calls
 * - strncpy()
 */
int gethostname(char *name, size_t namelen)
{
    // A name that is too long is cut off, without a 0 at its end.
    (void) strncpy(name, posix_config_host_name, namelen);

    return 0;
}
