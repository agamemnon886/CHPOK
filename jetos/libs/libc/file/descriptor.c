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
 * Modified by Kirill Brazhnikov, 2027-01-02: a descriptor for which a file is
 * just being opened is not open.
 */

// The descriptors of a partition.

/**
 * @file
 * The descriptors of a partition.
 */

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

// The first three are those of the standard streams, as in every process.
static __libc_descriptor_t descriptors[OPEN_MAX] = {
    [STDIN_FILENO] = {
        .type = DESCRIPTOR_STREAM, .may_write = false, .object = 0U
    },
    [STDOUT_FILENO] = {
        .type = DESCRIPTOR_STREAM, .may_write = true, .object = 0U
    },
    [STDERR_FILENO] = {
        .type = DESCRIPTOR_STREAM, .may_write = true, .object = 0U
    }
};

/**
 * @funcname __libc_descriptor_find
 *
 * @description
 * Finds a free descriptor. The caller is in the critical section
 * __libc_thread_section.
 *
 * @return The lowest number that is free, or -1 if there is none.
 *
 * @globals
 * @table
 * @row{descriptors, __libc_descriptor_t[], The descriptors of the partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, int, The number}
 * @row{i, int, The number of a descriptor}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_01}: If a descriptor is
 *   free, @p{__libc_descriptor_find()} shall return the lowest number of one.
 *   @traced_from{SRQ_LIBC_FILE_005}
 *   @traces_to{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_01}
 * - @hlrid{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_02}: If none is free,
 *   @p{__libc_descriptor_find()} shall return -1.
 *   @traced_from{SRQ_LIBC_FILE_005}
 *   @traces_to{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_01}: If the @p type of
 *   one of the @p{OPEN_MAX} elements of @p{descriptors} is @p{DESCRIPTOR_FREE},
 *   @p{__libc_descriptor_find()} shall return the index of the first of them.
 *   @traced_from{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_01}
 * - @llrid{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_02}: If the @p type of
 *   no element is @p{DESCRIPTOR_FREE}, @p{__libc_descriptor_find()} shall
 *   return -1.
 *   @traced_from{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_02}
 *
 * @design
 * 1. Set @p found to @p{-1}.
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_02}
 * 2. Set @p i to @p 0; then while @p i is less than @p{OPEN_MAX} and @p found
 *    is less than @p{0}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_01},
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_02}
 *    1. If @p{descriptors[i].type} is equal to @p{DESCRIPTOR_FREE}:
 *       1. Set @p found to @p i.
 *          @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_01}
 * 3. Return @p found. @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_01},
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_FIND_02}
 *
 * @calls
 * None.
 */
int __libc_descriptor_find(void)
{
    int found = -1;

    for (int i = 0; (i < OPEN_MAX) && (found < 0); i++) {
        if (descriptors[i].type == DESCRIPTOR_FREE) {
            found = i;
        }
    }

    return found;
}

/**
 * @funcname __libc_descriptor_set
 *
 * @description
 * Sets what a descriptor refers to. The caller is in the critical section
 * __libc_thread_section.
 *
 * @params
 * @table
 * @row{fildes, int, [in] Its number, which __libc_descriptor_find() has given.}
 * @row{descriptor, __libc_descriptor_t, [in] What it refers to.}
 * @endtable
 *
 * @globals
 * @table
 * @row{descriptors, __libc_descriptor_t[], The descriptors of the partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_SET_01}:
 *   @p{__libc_descriptor_set()} shall let the descriptor @p fildes refer to
 *   what @p descriptor says.
 *   @traced_from{SRQ_LIBC_FILE_005}
 *   @traces_to{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_SET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_SET_01}:
 *   @p{__libc_descriptor_set()} shall store @p descriptor in the element
 *   @p fildes of @p{descriptors}.
 *   @traced_from{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_SET_01}
 *
 * @design
 * 1. Set @p{descriptors[fildes]} to @p descriptor.
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_SET_01}
 *
 * @calls
 * None.
 */
void __libc_descriptor_set(int fildes, __libc_descriptor_t descriptor)
{
    descriptors[fildes] = descriptor;
}

/**
 * @funcname __libc_descriptor_look
 *
 * @description
 * Tells what a descriptor refers to. Called in the critical section of the
 * threads.
 *
 * @params
 * @table
 * @row{fildes, int, [in] Its number, which may be any number.}
 * @endtable
 *
 * @return What it refers to: DESCRIPTOR_FREE as its type if it is not open yet
 *         or any more, or if there is no such descriptor.
 *
 * @globals
 * @table
 * @row{descriptors, __libc_descriptor_t[], The descriptors of the partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{descriptor, __libc_descriptor_t, What it refers to}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_01}: If @p fildes is
 *   from 0 to 31, @p{__libc_descriptor_look()} shall return what the descriptor
 *   refers to.
 *   @traced_from{SRQ_LIBC_FILE_005, SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_01}
 * - @hlrid{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_02}: If @p fildes is
 *   another number, @p{__libc_descriptor_look()} shall return a descriptor that
 *   is not open.
 *   @traced_from{SRQ_LIBC_FILE_005, SRQ_LIBC_NET_012}
 *   @traces_to{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_02}
 * - @hlrid{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_03}: If a thread is just
 *   opening a file for the descriptor @p{fildes}, @p{__libc_descriptor_look()}
 *   shall return a descriptor that is not open.
 *   @traced_from{SRQ_LIBC_FILE_031}
 *   @traces_to{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_01}: If @p fildes is not
 *   negative and less than @p{OPEN_MAX}, and the @p type of the element
 *   @p fildes of @p descriptors is not @p{DESCRIPTOR_RESERVED},
 *   @p{__libc_descriptor_look()} shall return a copy of the element.
 *   @traced_from{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_01}
 * - @llrid{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_02}: If @p fildes is
 *   negative or not less than @p{OPEN_MAX}, @p{__libc_descriptor_look()} shall
 *   return a descriptor with the @p type @p{DESCRIPTOR_FREE}, false in
 *   @p may_write and 0 in @p object.
 *   @traced_from{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_02}
 * - @llrid{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_03}: If the @p type of
 *   the element is @p{DESCRIPTOR_RESERVED}, @p{__libc_descriptor_look()} shall
 *   return the same descriptor as for a number without an element.
 *   @traced_from{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_03}
 *
 * @design
 * 1. Set @p descriptor to a descriptor with the @p type @p{DESCRIPTOR_FREE},
 *    @p may_write @p{false} and @p object @p{0U}.
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_02},
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_03}
 * 2. If @p fildes is greater than or equal to @p{0} and less than @p{OPEN_MAX},
 *    and @p{descriptors[fildes].type} is not equal to @p{DESCRIPTOR_RESERVED}:
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_01}
 *    1. Set @p descriptor to @p{descriptors[fildes]}.
 * 3. Return @p descriptor.
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_01},
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_02},
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_LOOK_03}
 *
 * @calls
 * None.
 */
__libc_descriptor_t __libc_descriptor_look(int fildes)
{
    __libc_descriptor_t descriptor = {
        .type = DESCRIPTOR_FREE,
        .may_write = false,
        .object = 0U
    };

    if ((fildes >= 0) && (fildes < OPEN_MAX) &&
        (descriptors[fildes].type != DESCRIPTOR_RESERVED)) {
        descriptor = descriptors[fildes];
    }

    return descriptor;
}

/**
 * @funcname __libc_descriptor_get
 *
 * @description
 * Tells what a descriptor refers to.
 *
 * @params
 * @table
 * @row{fildes, int, [in] Its number, which may be any number.}
 * @endtable
 *
 * @return What it refers to: DESCRIPTOR_FREE as its type if it is not open, or
 *         if there is no such descriptor.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @endtable
 *
 * @locals
 * @table
 * @row{descriptor, __libc_descriptor_t, What it refers to}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_01}: If @p fildes is from
 *   0 to 31, @p{__libc_descriptor_get()} shall return what the descriptor
 *   refers to.
 *   @traced_from{SRQ_LIBC_FILE_005}
 *   @traces_to{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_01}
 * - @hlrid{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_02}: If @p fildes is
 *   another number, @p{__libc_descriptor_get()} shall return a descriptor that
 *   is not open.
 *   @traced_from{SRQ_LIBC_FILE_005}
 *   @traces_to{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_01}:
 *   @p{__libc_descriptor_get()} shall call @p{__libc_descriptor_look()} once
 *   with @p fildes in the critical section @p{__libc_thread_section}, and
 *   return its result.
 *   @traced_from{HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_01,
 *     HLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_02}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_01}
 * 2. Set @p descriptor to @p{__libc_descriptor_look(fildes)}.
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_01}
 * 3. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_01}
 * 4. Return @p descriptor.
 *    @llrref{LLRQ_LIBC_DESCRIPTOR___LIBC_DESCRIPTOR_GET_01}
 *
 * @calls
 * - msection_enter()
 * - `__libc_descriptor_look()`
 * - msection_leave()
 */
__libc_descriptor_t __libc_descriptor_get(int fildes)
{
    __libc_descriptor_t descriptor;

    msection_enter(&__libc_thread_section);
    descriptor = __libc_descriptor_look(fildes);
    msection_leave(&__libc_thread_section);

    return descriptor;
}
