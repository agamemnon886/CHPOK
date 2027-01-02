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
 * Modified by Kirill Brazhnikov, 2027-01-02: files.
 */

/*
	select() of libc: a wait until one of several sockets is ready.

	A socket is ready for reading if recv() wouldn't wait for it, and ready
	for writing if send() wouldn't. All that is found in one call of look(),
	in the critical section of the threads. If nothing is ready, the kernel
	lets the thread wait for all of it at once, and the thread looks again
	when it goes on: somebody else may have been faster.

	MISRA C:2025 Rule 21.10 deviation (this file): a time limit is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * select().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <sys/select.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../file/file_internal.h"
#include "../pthread/pthread_internal.h"
#include "../time/time_internal.h"
#include "network_internal.h"

/**
 * @funcname bits_of
 *
 * @description
 * Gives the descriptors of a set for which select() is to look.
 *
 * @params
 * @table
 * @row{set, const fd_set *, [in] The set, or NULL for none.}
 * @row{nfds, int, [in] How many descriptors count, from 0 on. At most
 *   FD_SETSIZE.}
 * @endtable
 *
 * @return A bit for each of them.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bits, uint32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SELECT_BITS_OF_01}: If @p set is not NULL, @p bits_of()
 *   shall return a bit for each descriptor in it that is less than @p{nfds}.
 *   @traced_from{SRQ_LIBC_SELECT_007}
 *   @traces_to{LLRQ_LIBC_SELECT_BITS_OF_01, LLRQ_LIBC_SELECT_BITS_OF_02}
 * - @hlrid{HLRQ_LIBC_SELECT_BITS_OF_02}: If @p set is NULL, @p bits_of() shall
 *   return 0.
 *   @traced_from{SRQ_LIBC_SELECT_007}
 *   @traces_to{LLRQ_LIBC_SELECT_BITS_OF_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SELECT_BITS_OF_01}: If @p set is not NULL and @p nfds is
 *   less than @p{FD_SETSIZE}, @p bits_of() shall return the lowest @p nfds bits
 *   of @p{__bits} of the set.
 *   @traced_from{HLRQ_LIBC_SELECT_BITS_OF_01}
 * - @llrid{LLRQ_LIBC_SELECT_BITS_OF_02}: If @p set is not NULL and @p nfds is
 *   not less than @p{FD_SETSIZE}, @p bits_of() shall return @p{__bits} of the
 *   set.
 *   @traced_from{HLRQ_LIBC_SELECT_BITS_OF_01}
 * - @llrid{LLRQ_LIBC_SELECT_BITS_OF_03}: If @p set is NULL, @p bits_of() shall
 *   return 0.
 *   @traced_from{HLRQ_LIBC_SELECT_BITS_OF_02}
 *
 * @design
 * 1. Set @p bits to @p{0U}. @llrref{LLRQ_LIBC_SELECT_BITS_OF_03}
 * 2. If @p set is not NULL: @llrref{LLRQ_LIBC_SELECT_BITS_OF_01},
 *    @llrref{LLRQ_LIBC_SELECT_BITS_OF_02}
 *    1. Set @p bits to @p{set->__bits}.
 *    2. If @p nfds is less than @p{FD_SETSIZE}:
 *       @llrref{LLRQ_LIBC_SELECT_BITS_OF_01}
 *       1. Set @p bits to
 *          @p{bits & (((uint32_t) 1U << (unsigned int) nfds) - 1U)}.
 * 3. Return @p bits. @llrref{LLRQ_LIBC_SELECT_BITS_OF_01},
 *    @llrref{LLRQ_LIBC_SELECT_BITS_OF_02}, @llrref{LLRQ_LIBC_SELECT_BITS_OF_03}
 *
 * @calls
 * None.
 */
static uint32_t bits_of(const fd_set *set, int nfds)
{
    uint32_t bits = 0U;

    if (set != NULL) {
        bits = set->__bits;
        if (nfds < FD_SETSIZE) {
            bits &= ((uint32_t) 1U << (unsigned int) nfds) - 1U;
        }
    }

    return bits;
}

/**
 * @funcname count_bits
 *
 * @description
 * Counts descriptors.
 *
 * @params
 * @table
 * @row{bits, uint32_t, [in] A bit for each of them.}
 * @endtable
 *
 * @return How many they are.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, int, The result}
 * @row{i, uint32_t, The number of a bit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SELECT_COUNT_BITS_01}: @p count_bits() shall return how
 *   many bits are set in @p{bits}.
 *   @traced_from{SRQ_LIBC_SELECT_007}
 *   @traces_to{LLRQ_LIBC_SELECT_COUNT_BITS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SELECT_COUNT_BITS_01}: @p count_bits() shall return the
 *   number of the bits from 0 to @p FD_SETSIZE minus 1 that are set in
 *   @p{bits}.
 *   @traced_from{HLRQ_LIBC_SELECT_COUNT_BITS_01}
 *
 * @design
 * 1. Set @p count to @p{0}. @llrref{LLRQ_LIBC_SELECT_COUNT_BITS_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{(uint32_t) FD_SETSIZE}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SELECT_COUNT_BITS_01}
 *    1. If @p{(bits & ((uint32_t) 1U << i))} is not equal to @p{0U}:
 *       1. Increment @p count.
 * 3. Return @p count. @llrref{LLRQ_LIBC_SELECT_COUNT_BITS_01}
 *
 * @calls
 * None.
 */
static int count_bits(uint32_t bits)
{
    int count = 0;

    for (uint32_t i = 0U; i < (uint32_t) FD_SETSIZE; i++) {
        if ((bits & ((uint32_t) 1U << i)) != 0U) {
            count++;
        }
    }

    return count;
}

/**
 * @funcname find_limit
 *
 * @description
 * Works out when the wait of select() ends. It is a time of the system, which
 * setting the calendar time doesn't change, and it stays the same if the thread
 * waits again after a signal.
 *
 * @params
 * @table
 * @row{timeout, const struct timeval *, [in] How long select() may wait, or
 *   NULL for as long as it has to.}
 * @row{limit, pok_time_t *, [out] The time: also an infinite one, or
 *   SELECT_AT_ONCE.}
 * @endtable
 *
 * @return Whether timeout is NULL or a time.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{end, int64_t, The time at which the wait ends}
 * @row{interval, const struct timespec, How long it may take}
 * @row{result, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SELECT_FIND_LIMIT_01}: If @p timeout is NULL, or so long
 *   that no time of the system has so many nanoseconds, @p find_limit() shall
 *   store an infinite time at @p limit and return true.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_FIND_LIMIT_01, LLRQ_LIBC_SELECT_FIND_LIMIT_05}
 * - @hlrid{HLRQ_LIBC_SELECT_FIND_LIMIT_02}: If the seconds at @p timeout are
 *   not negative, the microseconds are from 0 to 999999, and not both are 0,
 *   @p find_limit() shall store the system time after this interval at @p limit
 *   and return true.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_FIND_LIMIT_04}
 * - @hlrid{HLRQ_LIBC_SELECT_FIND_LIMIT_03}: If the seconds and the microseconds
 *   at @p timeout are 0, @p find_limit() shall store @p{SELECT_AT_ONCE} (0) at
 *   @p limit and return true.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_FIND_LIMIT_03}
 * - @hlrid{HLRQ_LIBC_SELECT_FIND_LIMIT_04}: If the seconds at @p timeout are
 *   negative, or the microseconds are negative or more than 999999,
 *   @p find_limit() shall return false.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_FIND_LIMIT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SELECT_FIND_LIMIT_01}: If @p timeout is NULL,
 *   @p find_limit() shall store @p{POK_TIME_INFINITY} at @p limit and return
 *   true.
 *   @traced_from{HLRQ_LIBC_SELECT_FIND_LIMIT_01}
 * - @llrid{LLRQ_LIBC_SELECT_FIND_LIMIT_02}: If @p timeout is not NULL, and its
 *   @p tv_sec or its @p tv_usec is less than 0 or its @p tv_usec is not less
 *   than @p{TIME_USECS_PER_SEC}, @p find_limit() shall return false without
 *   writing.
 *   @traced_from{HLRQ_LIBC_SELECT_FIND_LIMIT_04}
 * - @llrid{LLRQ_LIBC_SELECT_FIND_LIMIT_03}: If @p tv_sec and @p tv_usec are 0,
 *   @p find_limit() shall store @p{SELECT_AT_ONCE} at @p limit and return true.
 *   @traced_from{HLRQ_LIBC_SELECT_FIND_LIMIT_03}
 * - @llrid{LLRQ_LIBC_SELECT_FIND_LIMIT_04}: If neither of this is the case, and
 *   the sum that @p{__libc_time_add()} gives for the results of
 *   @p{__libc_time_now()} and of @p{__libc_time_nsecs()} for the interval is
 *   not @p{TIME_NEVER}, @p find_limit() shall store it at @p limit and return
 *   true.
 *   @traced_from{HLRQ_LIBC_SELECT_FIND_LIMIT_02}
 * - @llrid{LLRQ_LIBC_SELECT_FIND_LIMIT_05}: If this sum is @p{TIME_NEVER},
 *   @p find_limit() shall store @p{POK_TIME_INFINITY} at @p limit and return
 *   true.
 *   @traced_from{HLRQ_LIBC_SELECT_FIND_LIMIT_01}
 *
 * @design
 * 1. Set @p result to @p{true}. @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_01},
 *    @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_03},
 *    @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_04},
 *    @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_05}
 * 2. If @p timeout is NULL: @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_01}
 *    1. Set @p{*limit} to @p{POK_TIME_INFINITY}.
 * 3. Otherwise, if @p{timeout->tv_sec} is less than @p{0}, or
 *    @p{timeout->tv_usec} is less than @p{0} or not less than
 *    @p{TIME_USECS_PER_SEC}: @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_02}
 *    1. Set @p result to @p{false}.
 * 4. Otherwise, if @p{timeout->tv_sec} and @p{timeout->tv_usec} are equal to
 *    @p{0}: @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_03}
 *    1. Set @p{*limit} to @p{SELECT_AT_ONCE}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_04},
 *    @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_05}
 *    1. Set @p{interval.tv_sec} to @p{timeout->tv_sec} and
 *       @p{interval.tv_nsec} to @p{timeout->tv_usec * TIME_NSECS_PER_USEC}.
 *    2. Set @p end to @p{__libc_time_add()} of @p{__libc_time_now()} and
 *       @p{__libc_time_nsecs(&interval)}.
 *    3. If @p end is equal to @p{TIME_NEVER}:
 *       @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_05}
 *       1. Set @p{*limit} to @p{POK_TIME_INFINITY}.
 *    4. Otherwise: @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_04}
 *       1. Set @p{*limit} to @p end.
 * 6. Return @p result. @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_01},
 *    @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_02},
 *    @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_03},
 *    @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_04},
 *    @llrref{LLRQ_LIBC_SELECT_FIND_LIMIT_05}
 *
 * @calls
 * - `__libc_time_now()`
 * - `__libc_time_nsecs()`
 * - `__libc_time_add()`
 */
static bool find_limit(const struct timeval *timeout, pok_time_t *limit)
{
    bool result = true;

    if (timeout == NULL) {
        *limit = POK_TIME_INFINITY;
    } else if ((timeout->tv_sec < 0) || (timeout->tv_usec < 0) ||
               (timeout->tv_usec >= TIME_USECS_PER_SEC)) {
        result = false;
    } else if ((timeout->tv_sec == 0) && (timeout->tv_usec == 0)) {
        *limit = SELECT_AT_ONCE;
    } else {
        const struct timespec interval = {
            .tv_sec = timeout->tv_sec,
            .tv_nsec = timeout->tv_usec * TIME_NSECS_PER_USEC
        };
        const int64_t end = __libc_time_add(__libc_time_now(),
                                            __libc_time_nsecs(&interval));

        if (end == TIME_NEVER) {
            *limit = POK_TIME_INFINITY;
        } else {
            *limit = end;
        }
    }

    return result;
}

/**
 * @funcname look_at_socket
 *
 * @description
 * Finds out whether a socket is ready. If not, it notes for the wait what will
 * make it so. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{sock, const __libc_socket_t *, [in] The socket.}
 * @row{bit, uint32_t, [in] The bit of its descriptor.}
 * @row{wanted, const __libc_ready_t *, [in] For what select() is to look.}
 * @row{ready, __libc_ready_t *, [in,out] What is ready.}
 * @row{what, __libc_select_wait_t *, [in,out] What ends the wait.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message, jet_socket_message_t, The next message for the socket}
 * @row{room, const jet_socket_room_t, Room for a message of one byte to the
 *   peer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_01}: If @p wanted asks whether the
 *   socket is ready for reading, and a message for it is there or it has no
 *   port, @p look_at_socket() shall add it to those that are, at @p{ready}.
 *   @traced_from{SRQ_LIBC_SELECT_009}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_01}
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_02}: If @p wanted asks this, the
 *   socket has a port and no message for it is there, @p look_at_socket() shall
 *   have the wait end with the next message in this port.
 *   @traced_from{SRQ_LIBC_SELECT_008, SRQ_LIBC_SELECT_009}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_02}
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_03}: If @p wanted asks whether the
 *   socket is ready for writing, and it has no peer or a message of one byte to
 *   its peer would not have to wait, @p look_at_socket() shall add it to those
 *   that are, at @p{ready}.
 *   @traced_from{SRQ_LIBC_SELECT_010}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_03}
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_04}: If @p wanted asks this, and a
 *   message of one byte to the peer of the socket would have to wait,
 *   @p look_at_socket() shall have the wait end when there may be room for it.
 *   @traced_from{SRQ_LIBC_SELECT_008, SRQ_LIBC_SELECT_010}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_04}
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_05}: @p look_at_socket() shall look
 *   only for what @p wanted asks.
 *   @traced_from{SRQ_LIBC_SELECT_007}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_05,
 *     LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_01}: If @p reading of @p wanted has
 *   @p{bit}, and @p has_port of the socket is false or @p{__libc_socket_look()}
 *   returns another number than @p{EAGAIN} for it, @p look_at_socket() shall
 *   set @p bit in @p reading of @p{ready}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_01}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_02}: If @p reading of @p wanted has
 *   @p{bit}, @p has_port is true and @p{__libc_socket_look()} returns
 *   @p{EAGAIN}, @p look_at_socket() shall set the bit with the number @p id of
 *   the socket in @p ports of @p{what}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_02}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_03}: If @p writing of @p wanted has
 *   @p{bit}, and @p is_connected of the socket is false or @p jet_socket_send()
 *   returns another number than @p{ENOBUFS} for one byte, @p peer_address and
 *   @p peer_port of the socket and the flag @p{JET_SOCKET_PROBE},
 *   @p look_at_socket() shall set @p bit in @p writing of @p{ready}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_03}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_04}: If @p writing of @p wanted has
 *   @p{bit}, @p is_connected is true and @p jet_socket_send() returns
 *   @p{ENOBUFS}, @p look_at_socket() shall store this route with the size 1 in
 *   the element @p nrooms of @p rooms of @p what and increment @p{nrooms}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_04}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_05}: If @p reading of @p wanted has
 *   not @p{bit}, @p look_at_socket() shall leave @p reading of @p ready and
 *   @p ports of @p what as they are, without calling
 *   @p{__libc_socket_look()}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_05}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_06}: If @p writing of @p wanted has
 *   not @p{bit}, @p look_at_socket() shall leave @p writing of @p ready and
 *   @p rooms of @p what as they are, without calling @p{jet_socket_send()}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_AT_SOCKET_05}
 *
 * @design
 * 1. Set @p{room.route.address} to @p{sock->peer_address},
 *    @p{room.route.port} to @p{sock->peer_port}, @p{room.route.own_port} to
 *    @p{0U}, @p{room.route.flags} to @p{JET_SOCKET_PROBE} and @p{room.size} to
 *    @p{1U}. @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_03},
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_04}
 * 2. If @p{(wanted->reading & bit)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_01},
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_02},
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_05}
 *    1. If @p{sock->has_port} is false or
 *       @p{__libc_socket_look(sock, &message)} is not equal to @p{EAGAIN}:
 *       @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_01}
 *       1. Set @p{ready->reading} to @p{ready->reading | bit}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_02}
 *       1. Set @p{what->ports} to
 *          @p{what->ports | ((uint32_t) 1U << sock->id)}.
 * 3. If @p{(wanted->writing & bit)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_03},
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_04},
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_06}
 *    1. If @p{sock->is_connected} is false or
 *       @p{jet_socket_send("", room.size, &room.route)} is not equal to
 *       @p{ENOBUFS}: @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_03}
 *       1. Set @p{ready->writing} to @p{ready->writing | bit}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SELECT_LOOK_AT_SOCKET_04}
 *       1. Set @p{what->rooms[what->nrooms]} to @p room.
 *       2. Increment @p{what->nrooms}.
 *
 * @calls
 * - `__libc_socket_look()`
 * - lja_do_syscall()
 */
static void look_at_socket(const __libc_socket_t *sock, uint32_t bit,
                           const __libc_ready_t *wanted, __libc_ready_t *ready,
                           __libc_select_wait_t *what)
{
    jet_socket_message_t message;
    const jet_socket_room_t room = {
        .route = {
            .address = sock->peer_address,
            .port = sock->peer_port,
            .own_port = 0U,
            .flags = JET_SOCKET_PROBE
        },
        .size = 1U
    };

    if ((wanted->reading & bit) != 0U) {
        // Without a port, recv() fails at once.
        if (!sock->has_port || (__libc_socket_look(sock, &message) != EAGAIN)) {
            ready->reading |= bit;
        } else {
            what->ports |= (uint32_t) 1U << sock->id;
        }
    }
    if ((wanted->writing & bit) != 0U) {
        // Without a peer, send() fails at once.
        if (!sock->is_connected ||
            (jet_socket_send("", room.size, &room.route) != ENOBUFS)) {
            ready->writing |= bit;
        } else {
            what->rooms[what->nrooms] = room;
            what->nrooms++;
        }
    }
}

/**
 * @funcname look
 *
 * @description
 * Looks at all descriptors of select() once, and finds out which are ready, or
 * what will make one so. Called in the critical section of the threads.
 *
 * No function of the library waits for a file, a stream or a shared memory
 * object, so these are always ready. For a file, the standard counts an
 * exceptional condition, too. A message queue isn't a file: its descriptor is
 * wrong, as one that isn't open.
 *
 * @params
 * @table
 * @row{wanted, const __libc_ready_t *, [in] For what it looks.}
 * @row{ready, __libc_ready_t *, [out] What is ready.}
 * @row{what, __libc_select_wait_t *, [out] What ends a wait.}
 * @endtable
 *
 * @return 0, or EBADF if one of the descriptors is not open, or is that of a
 *         message queue.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bit, const uint32_t, The bit of this descriptor}
 * @row{descriptor, const __libc_descriptor_t, What this descriptor refers to}
 * @row{error, int, The result}
 * @row{i, int, A descriptor}
 * @row{kind, int, Why it is no socket}
 * @row{nothing, const __libc_ready_t, No descriptors}
 * @row{sock, const __libc_socket_t *, Its socket, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_01}: If all descriptors in @p wanted are open
 *   and none is that of a message queue, @p look() shall store at @p ready
 *   which of the sockets are ready for what @p wanted asks, and return 0.
 *   @traced_from{SRQ_LIBC_SELECT_007, SRQ_LIBC_SELECT_009, SRQ_LIBC_SELECT_010}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_01, LLRQ_LIBC_SELECT_LOOK_02,
 *     LLRQ_LIBC_SELECT_LOOK_05}
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_02}: @p look() shall store at @p what which
 *   messages or room will make the other sockets ready.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_01, LLRQ_LIBC_SELECT_LOOK_02}
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_03}: @p look() shall count a descriptor of a
 *   stream or of a shared memory object as ready for all that @p wanted asks of
 *   it.
 *   @traced_from{SRQ_LIBC_SELECT_012}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_03}
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_04}: If a descriptor in @p wanted is not open
 *   or is that of a message queue, @p look() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_SELECT_013}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_04}
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_05}: @p look() shall report no exceptional
 *   condition for a socket, a stream or a shared memory object.
 *   @traced_from{SRQ_LIBC_SELECT_011}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_01}
 * - @hlrid{HLRQ_LIBC_SELECT_LOOK_06}: @p look() shall count a descriptor of a
 *   file or a directory as ready for all that @p wanted asks of it, and report
 *   an exceptional condition for it if @p wanted asks for one.
 *   @traced_from{SRQ_LIBC_SELECT_015}
 *   @traces_to{LLRQ_LIBC_SELECT_LOOK_03, LLRQ_LIBC_SELECT_LOOK_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_01}: Before it looks at a descriptor,
 *   @p look() shall set @p{reading}, @p writing and @p error of @p{ready}, and
 *   @p ports and @p nrooms of @p{what}, to 0.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_01, HLRQ_LIBC_SELECT_LOOK_02,
 *     HLRQ_LIBC_SELECT_LOOK_05}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_02}: For each descriptor from 0 to
 *   @p FD_SETSIZE minus 1 whose bit is set in @p{reading}, @p writing or
 *   @p error of @p{wanted}, and for which @p{__libc_socket_find()} returns a
 *   socket, @p look() shall call @p look_at_socket() once with the socket, the
 *   bit, @p{wanted}, @p ready and @p{what}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_01, HLRQ_LIBC_SELECT_LOOK_02}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_03}: If @p{__libc_socket_find()} returns NULL
 *   and another error than @p{EBADF} for such a descriptor, and
 *   @p{__libc_descriptor_look()} gives another type than @p{DESCRIPTOR_QUEUE},
 *   @p look() shall set the bit in @p reading and @p writing of @p ready if it
 *   is set there in @p{wanted}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_03, HLRQ_LIBC_SELECT_LOOK_06}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_04}: If @p{__libc_socket_find()} returns NULL
 *   and the error @p{EBADF} for such a descriptor, or
 *   @p{__libc_descriptor_look()} gives the type @p{DESCRIPTOR_QUEUE}, @p look()
 *   shall return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_04}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_05}: If @p{__libc_socket_find()} returns a
 *   socket, or another error than @p{EBADF} and @p{__libc_descriptor_look()}
 *   another type than @p{DESCRIPTOR_QUEUE}, for each such descriptor,
 *   @p look() shall return 0.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_01}
 * - @llrid{LLRQ_LIBC_SELECT_LOOK_06}: If and only if
 *   @p{__libc_descriptor_look()} gives the type @p{DESCRIPTOR_FILE} or
 *   @p{DESCRIPTOR_ROOT} for such a descriptor, @p look() shall set the bit in
 *   @p error of @p ready if it is set there in @p{wanted}.
 *   @traced_from{HLRQ_LIBC_SELECT_LOOK_06}
 *
 * @design
 * 1. Set @p nothing to @p{{ .reading = 0U, .writing = 0U, .error = 0U }}.
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_01}
 * 2. Set @p error to @p{0}. @llrref{LLRQ_LIBC_SELECT_LOOK_05}
 * 3. Set @p{*ready} to @p nothing. @llrref{LLRQ_LIBC_SELECT_LOOK_01}
 * 4. Set @p{what->ports} to @p{0U}. @llrref{LLRQ_LIBC_SELECT_LOOK_01}
 * 5. Set @p{what->nrooms} to @p{0U}. @llrref{LLRQ_LIBC_SELECT_LOOK_01}
 * 6. Set @p i to @p{0}; then while @p i is less than @p{FD_SETSIZE}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_LIBC_SELECT_LOOK_02},
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_03}, @llrref{LLRQ_LIBC_SELECT_LOOK_04},
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_06}
 *    1. Set @p bit to @p{(uint32_t) 1U << (unsigned int) i}.
 *    2. If @p{((wanted->reading | wanted->writing | wanted->error) & bit)} is
 *       not equal to @p{0U}:
 *       1. Set @p descriptor to @p{__libc_descriptor_look(i)}.
 *          @llrref{LLRQ_LIBC_SELECT_LOOK_03},
 *          @llrref{LLRQ_LIBC_SELECT_LOOK_04}, @llrref{LLRQ_LIBC_SELECT_LOOK_06}
 *       2. Set @p sock to @p{__libc_socket_find(i, &kind)}.
 *       3. If @p sock is not NULL: @llrref{LLRQ_LIBC_SELECT_LOOK_02}
 *          1. Call @p look_at_socket() with the arguments @p{sock}, @p{bit},
 *             @p{wanted}, @p ready and @p what.
 *       4. Otherwise, if @p kind is equal to @p{EBADF} or
 *          @p{descriptor.type} is equal to @p{DESCRIPTOR_QUEUE}:
 *          @llrref{LLRQ_LIBC_SELECT_LOOK_04}
 *          1. Set @p error to @p{EBADF}.
 *       5. Otherwise: @llrref{LLRQ_LIBC_SELECT_LOOK_03},
 *          @llrref{LLRQ_LIBC_SELECT_LOOK_06}
 *          1. Set @p{ready->reading} to
 *             @p{ready->reading | (wanted->reading & bit)}.
 *             @llrref{LLRQ_LIBC_SELECT_LOOK_03}
 *          2. Set @p{ready->writing} to
 *             @p{ready->writing | (wanted->writing & bit)}.
 *             @llrref{LLRQ_LIBC_SELECT_LOOK_03}
 *          3. If @p{descriptor.type} is equal to @p{DESCRIPTOR_FILE} or equal
 *             to @p{DESCRIPTOR_ROOT}: @llrref{LLRQ_LIBC_SELECT_LOOK_06}
 *             1. Set @p{ready->error} to
 *                @p{ready->error | (wanted->error & bit)}.
 * 7. Return @p error. @llrref{LLRQ_LIBC_SELECT_LOOK_04},
 *    @llrref{LLRQ_LIBC_SELECT_LOOK_05}
 *
 * @calls
 * - `__libc_descriptor_look()`
 * - `__libc_socket_find()`
 * - look_at_socket()
 */
static int look(const __libc_ready_t *wanted, __libc_ready_t *ready,
                __libc_select_wait_t *what)
{
    const __libc_ready_t nothing = {
        .reading = 0U, .writing = 0U, .error = 0U
    };
    int error = 0;

    *ready = nothing;
    what->ports = 0U;
    what->nrooms = 0U;
    for (int i = 0; i < FD_SETSIZE; i++) {
        const uint32_t bit = (uint32_t) 1U << (unsigned int) i;

        if (((wanted->reading | wanted->writing | wanted->error) & bit) != 0U) {
            const __libc_descriptor_t descriptor = __libc_descriptor_look(i);
            int kind;
            const __libc_socket_t *sock = __libc_socket_find(i, &kind);

            if (sock != NULL) {
                look_at_socket(sock, bit, wanted, ready, what);
            } else if ((kind == EBADF) ||
                       (descriptor.type == DESCRIPTOR_QUEUE)) {
                error = EBADF;
            } else {
                // No function waits for it.
                ready->reading |= wanted->reading & bit;
                ready->writing |= wanted->writing & bit;
                if ((descriptor.type == DESCRIPTOR_FILE) ||
                    (descriptor.type == DESCRIPTOR_ROOT)) {
                    // The standard wants this for a file.
                    ready->error |= wanted->error & bit;
                }
            }
        }
    }

    return error;
}

/**
 * @funcname wait_for
 *
 * @description
 * Lets the calling thread wait until a socket may be ready, a time has come, a
 * signal interrupts it, or a socket was closed or got another peer. Called in
 * the critical section of the threads, which the thread leaves while it waits.
 *
 * @params
 * @table
 * @row{what, const __libc_select_wait_t *, [in] The messages and the room that
 *   end the wait.}
 * @row{limit, pok_time_t, [in] The system time at which it ends, or an infinite
 *   one.}
 * @row{place, uint64_t *, [in,out] The place of the thread among those that
 *   wait, as for __libc_wait().}
 * @endtable
 *
 * @return 0 if it was woken; ETIMEDOUT if the time has come; EINTR if a signal
 *         has come before; EDEADLK if the thread may not wait.
 *
 * @globals
 * @table
 * @row{__libc_selecting, unsigned int, How many threads wait in select()}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SELECT_WAIT_FOR_01}: @p wait_for() shall let the thread
 *   wait until a message comes to one of the ports of @p{what}, there may be
 *   room for one of its messages, or a socket was closed or got another peer,
 *   and return 0.
 *   @traced_from{SRQ_LIBC_SELECT_008, SRQ_LIBC_SELECT_014}
 *   @traces_to{LLRQ_LIBC_SELECT_WAIT_FOR_01}
 * - @hlrid{HLRQ_LIBC_SELECT_WAIT_FOR_02}: If the system time reaches @p limit
 *   before that, @p wait_for() shall return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_WAIT_FOR_01}
 * - @hlrid{HLRQ_LIBC_SELECT_WAIT_FOR_03}: If a signal comes for the thread
 *   before that, or has come before the call, @p wait_for() shall return
 *   @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_SELECT_WAIT_FOR_01, LLRQ_LIBC_SELECT_WAIT_FOR_02}
 * - @hlrid{HLRQ_LIBC_SELECT_WAIT_FOR_04}: If the thread may not wait,
 *   @p wait_for() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_WAIT_FOR_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SELECT_WAIT_FOR_01}: If @p{__libc_wait_begin()} returns
 *   true for @p{__libc_selecting} and @p{place}, @p wait_for() shall call
 *   @p jet_socket_wait() once with the section @p{__libc_thread_section},
 *   @p{ports}, @p rooms and @p nrooms of @p what and @p{limit}, and return what
 *   @p{__libc_wait_end()} gives for its result.
 *   @traced_from{HLRQ_LIBC_SELECT_WAIT_FOR_01, HLRQ_LIBC_SELECT_WAIT_FOR_02,
 *     HLRQ_LIBC_SELECT_WAIT_FOR_03, HLRQ_LIBC_SELECT_WAIT_FOR_04}
 * - @llrid{LLRQ_LIBC_SELECT_WAIT_FOR_02}: If @p{__libc_wait_begin()} returns
 *   false, @p wait_for() shall return @p{EINTR} without waiting.
 *   @traced_from{HLRQ_LIBC_SELECT_WAIT_FOR_03}
 *
 * @design
 * 1. Set @p error to @p{EINTR}. @llrref{LLRQ_LIBC_SELECT_WAIT_FOR_02}
 * 2. If @p{__libc_wait_begin(&__libc_selecting, place)} is true:
 *    @llrref{LLRQ_LIBC_SELECT_WAIT_FOR_01},
 *    @llrref{LLRQ_LIBC_SELECT_WAIT_FOR_02}
 *    1. Call @p jet_socket_wait() with the arguments the address of
 *       @p{__libc_thread_section}, @p{what->ports}, @p{what->rooms},
 *       @p{what->nrooms} and the address of @p{limit}, and store the result in
 *       @p error.
 *    2. Set @p error to @p{__libc_wait_end(&__libc_selecting, error)}.
 * 3. Return @p error. @llrref{LLRQ_LIBC_SELECT_WAIT_FOR_01},
 *    @llrref{LLRQ_LIBC_SELECT_WAIT_FOR_02}
 *
 * @calls
 * - `__libc_wait_begin()`
 * - lja_do_syscall()
 * - `__libc_wait_end()`
 */
static int wait_for(const __libc_select_wait_t *what, pok_time_t limit,
                    uint64_t *place)
{
    int32_t error = EINTR;

    if (__libc_wait_begin(&__libc_selecting, place)) {
        error = jet_socket_wait(&__libc_thread_section, what->ports,
                                what->rooms, what->nrooms, &limit);
        error = __libc_wait_end(&__libc_selecting, error);
    }

    return error;
}

/**
 * @funcname try_select
 *
 * @description
 * Finds out which descriptors are ready, and waits until one is. A function has
 * handled a signal that ends the wait when try_select() returns.
 *
 * @params
 * @table
 * @row{wanted, const __libc_ready_t *, [in] For what it looks.}
 * @row{ready, __libc_ready_t *, [out] What is ready. Nothing, if the time has
 *   come.}
 * @row{limit, pok_time_t, [in] The system time at which the wait ends, an
 *   infinite one, or SELECT_AT_ONCE: it doesn't wait.}
 * @row{place, uint64_t *, [in,out] The place of the thread among those that
 *   wait.}
 * @row{before, uint32_t, [in] How many signals had ended a wait of the thread
 *   when select() was called.}
 * @endtable
 *
 * @return 0; EBADF if a descriptor is wrong; EINTR if a signal has ended the
 *         wait; EDEADLK if the thread would have to wait and may not.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{may_wait, bool, Whether the thread waits if nothing is ready}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @row{what, __libc_select_wait_t, What ends the wait}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SELECT_TRY_SELECT_01}: If one of the descriptors is ready
 *   for what @p wanted asks, @p try_select() shall store at @p ready which ones
 *   are, and return 0 without waiting.
 *   @traced_from{SRQ_LIBC_SELECT_007}
 *   @traces_to{LLRQ_LIBC_SELECT_TRY_SELECT_01}
 * - @hlrid{HLRQ_LIBC_SELECT_TRY_SELECT_02}: If none is ready, @p try_select()
 *   shall wait until one is, store at @p ready which ones are, and return 0.
 *   @traced_from{SRQ_LIBC_SELECT_008, SRQ_LIBC_SELECT_014}
 *   @traces_to{LLRQ_LIBC_SELECT_TRY_SELECT_02}
 * - @hlrid{HLRQ_LIBC_SELECT_TRY_SELECT_03}: If none is ready when the system
 *   time reaches @p{limit}, or if @p limit is @p{SELECT_AT_ONCE} (0),
 *   @p try_select() shall store at @p ready that none is, and return 0.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_TRY_SELECT_03, LLRQ_LIBC_SELECT_TRY_SELECT_04}
 * - @hlrid{HLRQ_LIBC_SELECT_TRY_SELECT_04}: If a descriptor in @p wanted is not
 *   open or is that of a message queue, also after a wait, @p try_select()
 *   shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_SELECT_013, SRQ_LIBC_SELECT_014}
 *   @traces_to{LLRQ_LIBC_SELECT_TRY_SELECT_01, LLRQ_LIBC_SELECT_TRY_SELECT_02}
 * - @hlrid{HLRQ_LIBC_SELECT_TRY_SELECT_05}: If a signal comes for the thread
 *   while it waits, or a function has handled one just before so that
 *   @p before is no longer the number of interruptions, @p try_select() shall
 *   return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_SELECT_TRY_SELECT_02, LLRQ_LIBC_SELECT_TRY_SELECT_05}
 * - @hlrid{HLRQ_LIBC_SELECT_TRY_SELECT_06}: If the thread would have to wait
 *   and may not, @p try_select() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_TRY_SELECT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SELECT_TRY_SELECT_01}: @p try_select() shall call
 *   @p look() first, and if this returns another number than 0, or 0 and one of
 *   @p{reading}, @p writing and @p error of @p ready is not 0, return the
 *   result of @p{look()}.
 *   @traced_from{HLRQ_LIBC_SELECT_TRY_SELECT_01,
 *     HLRQ_LIBC_SELECT_TRY_SELECT_04}
 * - @llrid{LLRQ_LIBC_SELECT_TRY_SELECT_02}: While @p look() returns 0,
 *   @p{reading}, @p writing and @p error of @p ready are 0, @p limit is not
 *   @p{SELECT_AT_ONCE} and @p interruptions of the thread is equal to
 *   @p{before}, @p try_select() shall call @p wait_for() once with what
 *   @p look() has given, @p limit and @p{place}, call @p look() again if this
 *   returns 0, and return the result if it is neither 0 nor @p{ETIMEDOUT}.
 *   @traced_from{HLRQ_LIBC_SELECT_TRY_SELECT_02,
 *     HLRQ_LIBC_SELECT_TRY_SELECT_04, HLRQ_LIBC_SELECT_TRY_SELECT_05,
 *     HLRQ_LIBC_SELECT_TRY_SELECT_06}
 * - @llrid{LLRQ_LIBC_SELECT_TRY_SELECT_03}: If @p wait_for() returns
 *   @p{ETIMEDOUT}, @p try_select() shall call @p look() once more and return
 *   its result without waiting again.
 *   @traced_from{HLRQ_LIBC_SELECT_TRY_SELECT_03}
 * - @llrid{LLRQ_LIBC_SELECT_TRY_SELECT_04}: If @p limit is
 *   @p{SELECT_AT_ONCE}, @p try_select() shall return the result of the first
 *   call of @p look() without calling @p{wait_for()}.
 *   @traced_from{HLRQ_LIBC_SELECT_TRY_SELECT_03}
 * - @llrid{LLRQ_LIBC_SELECT_TRY_SELECT_05}: If the thread would wait and its
 *   @p interruptions is not equal to @p{before}, @p try_select() shall return
 *   @p{EINTR} without calling @p{wait_for()}.
 *   @traced_from{HLRQ_LIBC_SELECT_TRY_SELECT_05}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_02},
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_05}
 * 2. Set @p may_wait to whether @p limit is not equal to @p{SELECT_AT_ONCE}.
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_04}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_01}
 * 4. Set @p error to @p{look(wanted, ready, &what)}.
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_01}
 * 5. While @p error is equal to @p{0}, @p may_wait is true and
 *    @p{(ready->reading | ready->writing | ready->error)} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_01},
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_02},
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_03},
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_04},
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_05}
 *    1. If @p{self->interruptions} is not equal to @p{before}:
 *       @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_05}
 *       1. Set @p error to @p{EINTR}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_02}
 *       1. Set @p error to @p{wait_for(&what, limit, place)}.
 *    3. If @p error is equal to @p{ETIMEDOUT}:
 *       @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_03}
 *       1. Set @p may_wait to @p{false}.
 *       2. Set @p error to @p{0}.
 *    4. If @p error is equal to @p{0}:
 *       @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_02},
 *       @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_03}
 *       1. Set @p error to @p{look(wanted, ready, &what)}.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_01}
 * 7. Return @p error. @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_01},
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_02},
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_03},
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_04},
 *    @llrref{LLRQ_LIBC_SELECT_TRY_SELECT_05}
 *
 * @calls
 * - msection_enter()
 * - look()
 * - wait_for()
 * - msection_leave()
 */
static int try_select(const __libc_ready_t *wanted, __libc_ready_t *ready,
                      pok_time_t limit, uint64_t *place, uint32_t before)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    __libc_select_wait_t what;
    bool may_wait = limit != SELECT_AT_ONCE;
    int error;

    msection_enter(&__libc_thread_section);
    error = look(wanted, ready, &what);
    while ((error == 0) && may_wait &&
           ((ready->reading | ready->writing | ready->error) == 0U)) {
        if (self->interruptions != before) {
            error = EINTR;
        } else {
            error = wait_for(&what, limit, place);
        }
        if (error == ETIMEDOUT) {
            // A socket may have become ready at the same time: one more look.
            may_wait = false;
            error = 0;
        }
        if (error == 0) {
            error = look(wanted, ready, &what);
        }
    }
    msection_leave(&__libc_thread_section);

    return error;
}

/**
 * @funcname store_set
 *
 * @description
 * Gives the application a set of descriptors.
 *
 * @params
 * @table
 * @row{set, fd_set *, [out] Where the set is stored, or NULL.}
 * @row{bits, uint32_t, [in] A bit for each descriptor in it.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SELECT_STORE_SET_01}: If @p set is not NULL,
 *   @p store_set() shall store there the set of the descriptors with a bit in
 *   @p{bits}.
 *   @traced_from{SRQ_LIBC_SELECT_007}
 *   @traces_to{LLRQ_LIBC_SELECT_STORE_SET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SELECT_STORE_SET_01}: If and only if @p set is not NULL,
 *   @p store_set() shall set its @p{__bits} to @p{bits}.
 *   @traced_from{HLRQ_LIBC_SELECT_STORE_SET_01}
 *
 * @design
 * 1. If @p set is not NULL: @llrref{LLRQ_LIBC_SELECT_STORE_SET_01}
 *    1. Set @p{set->__bits} to @p bits.
 *
 * @calls
 * None.
 */
static void store_set(fd_set *set, uint32_t bits)
{
    if (set != NULL) {
        set->__bits = bits;
    }
}

/**
 * @funcname select
 *
 * @description
 * Waits until one of several descriptors is ready, and tells which ones are
 * (POSIX.1-2024). It is for sockets; files, streams and shared memory objects
 * are always ready, and message queues have no place here.
 *
 * A socket is ready for reading if recv() would not wait for it, and ready for
 * writing if send() would not wait with a message of one byte. So a socket
 * without a peer always is, whatever sendto() does. None has an exceptional
 * condition: there are no errors that come later, and no urgent data. Only a
 * file has one, always, because the standard says so. All this
 * is as it was when select() looked: another thread, or another partition, can
 * change it at once.
 *
 * If a signal interrupts the thread, it waits again after a function has
 * handled the signal if the action of the signal has the flag SA_RESTART, until
 * the same time as before.
 *
 * @params
 * @table
 * @row{nfds, int, [in] How many descriptors it looks at, from 0 on: one more
 *   than the largest one in the sets.}
 * @row{readfds, fd_set *, [in,out] The descriptors that are to be ready for
 *   reading, and then those that are. Or NULL.}
 * @row{writefds, fd_set *, [in,out] The same for writing.}
 * @row{errorfds, fd_set *, [in,out] The same for an exceptional condition.}
 * @row{timeout, struct timeval *, [in] How long it waits at most, or NULL: as
 *   long as it has to. Not at all if the time is 0.}
 * @endtable
 *
 * @return How many descriptors are in all sets then; 0 if the time has come; -1
 *         if there is an error, with its number in errno: EINVAL if nfds is
 *         less than 0 or more than FD_SETSIZE, or if the time is wrong; EBADF
 *         if a descriptor in a set isn't open, is closed while the thread
 *         waits, or is that of a message queue; EINTR if a function has handled
 *         a signal without the flag SA_RESTART; EDEADLK if the thread may not
 *         wait.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{before, const uint32_t, How many such signals have interrupted the
 *   thread before}
 * @row{error, int, The number of the error, or 0}
 * @row{limit, pok_time_t, The time at which the wait ends}
 * @row{place, uint64_t, The place among the waiting threads}
 * @row{ready, __libc_ready_t, What is ready}
 * @row{result, int, The number to return}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @row{wanted, const __libc_ready_t, For what it looks}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_01}: If @p nfds is from 0 to 32, @p timeout
 *   is NULL or right, and one or more of the descriptors less than @p nfds in
 *   the sets are ready, @p select() shall leave only these ones in the sets and
 *   return how many they are in all sets together.
 *   @traced_from{SRQ_LIBC_SELECT_007, SRQ_LIBC_SELECT_009,
 *     SRQ_LIBC_SELECT_010, SRQ_LIBC_SELECT_012, SRQ_LIBC_SELECT_015}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_01, LLRQ_LIBC_SELECT_SELECT_02}
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_02}: If none of them is ready, @p select()
 *   shall wait until one is, at most as long as @p timeout says, or without a
 *   limit if it is NULL.
 *   @traced_from{SRQ_LIBC_SELECT_008, SRQ_LIBC_SELECT_014}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_01}
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_03}: If none is ready until then,
 *   @p select() shall make all sets empty and return 0.
 *   @traced_from{SRQ_LIBC_SELECT_008}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_01, LLRQ_LIBC_SELECT_SELECT_02}
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_04}: @p select() shall leave only the
 *   descriptors of files and directories in the set at @p errorfds if it
 *   returns 0 or more.
 *   @traced_from{SRQ_LIBC_SELECT_011}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_02}
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_05}: If @p nfds is less than 0 or greater
 *   than 32, @p select() shall return -1, store @p{EINVAL} in @p errno and
 *   leave the sets as they are.
 *   @traced_from{SRQ_LIBC_SELECT_007, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_03}
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_06}: If the seconds at @p timeout are
 *   negative, or the microseconds are negative or more than 999999,
 *   @p select() shall return -1, store @p{EINVAL} in @p errno and leave the
 *   sets as they are.
 *   @traced_from{SRQ_LIBC_SELECT_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_03}
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_07}: If one of the descriptors less than
 *   @p nfds in the sets is not open, is closed during the wait, or is that of a
 *   message queue, @p select() shall return -1, store @p{EBADF} in @p errno and
 *   leave the sets as they are.
 *   @traced_from{SRQ_LIBC_SELECT_013, SRQ_LIBC_SELECT_014,
 *     SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_04}
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_08}: If a function handles a signal in the
 *   calling thread while it waits, and the action of the signal has not the
 *   flag @p{SA_RESTART}, @p select() shall return -1, store @p{EINTR} in
 *   @p errno and leave the sets as they are.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_04}
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_09}: If only signals whose actions have the
 *   flag @p{SA_RESTART} interrupt the calling thread, @p select() shall let it
 *   wait again after they were handled, until the same time.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_05}
 * - @hlrid{HLRQ_LIBC_SELECT_SELECT_10}: If the calling thread would have to
 *   wait and may not, @p select() shall return -1, store @p{EDEADLK} in
 *   @p errno and leave the sets as they are.
 *   @traced_from{SRQ_LIBC_SELECT_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SELECT_SELECT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SELECT_SELECT_01}: If @p nfds is not less than 0 and not
 *   greater than @p{FD_SETSIZE}, and @p find_limit() returns true for
 *   @p{timeout}, @p select() shall call @p try_select() with the results of
 *   @p bits_of() for the three sets and @p{nfds}, the limit that
 *   @p find_limit() has stored, the address of a number that is 0 at first, and
 *   @p interruptions of the calling thread at the start.
 *   @traced_from{HLRQ_LIBC_SELECT_SELECT_01, HLRQ_LIBC_SELECT_SELECT_02,
 *     HLRQ_LIBC_SELECT_SELECT_03}
 * - @llrid{LLRQ_LIBC_SELECT_SELECT_02}: If @p try_select() returns 0,
 *   @p select() shall call @p store_set() once for each of the three sets with
 *   @p{reading}, @p writing and @p error of what is ready, and return the sum
 *   of the results of @p count_bits() for these three.
 *   @traced_from{HLRQ_LIBC_SELECT_SELECT_01, HLRQ_LIBC_SELECT_SELECT_03,
 *     HLRQ_LIBC_SELECT_SELECT_04}
 * - @llrid{LLRQ_LIBC_SELECT_SELECT_03}: If @p nfds is less than 0 or greater
 *   than @p{FD_SETSIZE}, or @p find_limit() returns false, @p select() shall
 *   store @p{EINVAL} in @p errno and return -1 without calling
 *   @p try_select() or @p{store_set()}.
 *   @traced_from{HLRQ_LIBC_SELECT_SELECT_05, HLRQ_LIBC_SELECT_SELECT_06}
 * - @llrid{LLRQ_LIBC_SELECT_SELECT_04}: If @p try_select() returns a number
 *   that is neither 0 nor @p{EINTR}, or @p{EINTR} and @p interruptions of the
 *   calling thread is another number than at the start, @p select() shall store
 *   this number in @p errno and return -1 without calling @p{store_set()}.
 *   @traced_from{HLRQ_LIBC_SELECT_SELECT_07, HLRQ_LIBC_SELECT_SELECT_08,
 *     HLRQ_LIBC_SELECT_SELECT_10}
 * - @llrid{LLRQ_LIBC_SELECT_SELECT_05}: If @p try_select() returns @p{EINTR},
 *   and @p interruptions of the calling thread is the same as at the start,
 *   @p select() shall call it again with the same arguments.
 *   @traced_from{HLRQ_LIBC_SELECT_SELECT_09}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SELECT_SELECT_01}, @llrref{LLRQ_LIBC_SELECT_SELECT_04},
 *    @llrref{LLRQ_LIBC_SELECT_SELECT_05}
 * 2. Set @p before to @p{self->interruptions}.
 *    @llrref{LLRQ_LIBC_SELECT_SELECT_01}, @llrref{LLRQ_LIBC_SELECT_SELECT_04},
 *    @llrref{LLRQ_LIBC_SELECT_SELECT_05}
 * 3. Set @p limit to @p{POK_TIME_INFINITY}.
 *    @llrref{LLRQ_LIBC_SELECT_SELECT_01}
 * 4. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_SELECT_SELECT_01}
 * 5. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_SELECT_SELECT_03}
 * 6. Set @p result to @p{-1}. @llrref{LLRQ_LIBC_SELECT_SELECT_03},
 *    @llrref{LLRQ_LIBC_SELECT_SELECT_04}
 * 7. If @p nfds is not less than @p{0} and not greater than @p{FD_SETSIZE}, and
 *    @p{find_limit(timeout, &limit)} is true:
 *    @llrref{LLRQ_LIBC_SELECT_SELECT_01}, @llrref{LLRQ_LIBC_SELECT_SELECT_03}
 *    1. Set @p{wanted.reading} to @p{bits_of(readfds, nfds)},
 *       @p{wanted.writing} to @p{bits_of(writefds, nfds)} and @p{wanted.error}
 *       to @p{bits_of(errorfds, nfds)}. @llrref{LLRQ_LIBC_SELECT_SELECT_01}
 *    2. Repeat the following while @p error is equal to @p{EINTR} and
 *       @p{self->interruptions} is equal to @p before (at least once):
 *       @llrref{LLRQ_LIBC_SELECT_SELECT_01},
 *       @llrref{LLRQ_LIBC_SELECT_SELECT_04},
 *       @llrref{LLRQ_LIBC_SELECT_SELECT_05}
 *       1. Call @p try_select() with the arguments the address of @p{wanted},
 *          the address of @p{ready}, @p{limit}, the address of @p place and
 *          @p{before}, and store the result in @p error.
 * 8. If @p error is not equal to @p{0}: @llrref{LLRQ_LIBC_SELECT_SELECT_03},
 *    @llrref{LLRQ_LIBC_SELECT_SELECT_04}
 *    1. Set @p errno to @p error.
 * 9. Otherwise: @llrref{LLRQ_LIBC_SELECT_SELECT_02}
 *    1. Call @p store_set() with the arguments @p readfds and
 *       @p{ready.reading}.
 *    2. Call @p store_set() with the arguments @p writefds and
 *       @p{ready.writing}.
 *    3. Call @p store_set() with the arguments @p errorfds and
 *       @p{ready.error}.
 *    4. Set @p result to @p{count_bits(ready.reading) +}
 *       @p{count_bits(ready.writing) + count_bits(ready.error)}.
 * 10. Return @p result. @llrref{LLRQ_LIBC_SELECT_SELECT_02},
 *     @llrref{LLRQ_LIBC_SELECT_SELECT_03}, @llrref{LLRQ_LIBC_SELECT_SELECT_04}
 *
 * @calls
 * - find_limit()
 * - bits_of()
 * - try_select()
 * - `__libc_get_errno_addr()`
 * - store_set()
 * - count_bits()
 */
/*
	MISRA C:2025 Rule 8.13 deviation: the types of the arguments are those
	of the standard, also that of timeout.
*/
int select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *errorfds,
           struct timeval *timeout)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    const uint32_t before = self->interruptions;
    __libc_ready_t ready;
    pok_time_t limit = POK_TIME_INFINITY;
    uint64_t place = 0U;
    int error = EINVAL;
    int result = -1;

    if ((nfds >= 0) && (nfds <= FD_SETSIZE) && find_limit(timeout, &limit)) {
        const __libc_ready_t wanted = {
            .reading = bits_of(readfds, nfds),
            .writing = bits_of(writefds, nfds),
            .error = bits_of(errorfds, nfds)
        };

        // A function that handles a signal has run when try_select() returns.
        do {
            error = try_select(&wanted, &ready, limit, &place, before);
        } while ((error == EINTR) && (self->interruptions == before));
    }
    if (error != 0) {
        errno = error;
    } else {
        store_set(readfds, ready.reading);
        store_set(writefds, ready.writing);
        store_set(errorfds, ready.error);
        result = count_bits(ready.reading) + count_bits(ready.writing) +
                 count_bits(ready.error);
    }

    return result;
}
