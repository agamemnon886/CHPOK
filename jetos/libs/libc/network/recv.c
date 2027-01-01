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
 * Modified by Kirill Brazhnikov, 2027-01-01: __libc_socket_look(), which
 * select() uses, too.
 */

// recv() and recvfrom() of libc.

/**
 * @file
 * recv() and recvfrom().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "network_internal.h"

/**
 * @funcname is_for_socket
 *
 * @description
 * Whether a message in the port of a socket is for this socket. The kernel
 * keeps the messages to 127.0.0.1 and to the address of the partition in the
 * same port, and doesn't know the peer.
 *
 * @params
 * @table
 * @row{sock, const __libc_socket_t *, [in] The socket.}
 * @row{message, const jet_socket_message_t *, [in] What the kernel says of the
 *   message.}
 * @endtable
 *
 * @return Whether the socket gets the message.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{is_local, const bool, Whether the partition has sent it to 127.0.0.1}
 * @row{result, bool, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RECV_IS_FOR_SOCKET_01}: If the message was sent to an
 *   address of the socket and, if the socket has a peer, by this peer,
 *   @p is_for_socket() shall return true.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_RECV_IS_FOR_SOCKET_01}
 * - @hlrid{HLRQ_LIBC_RECV_IS_FOR_SOCKET_02}: If the message was sent to an
 *   address that is not that of the socket, @p is_for_socket() shall return
 *   false.
 *   @traced_from{SRQ_LIBC_NET_013}
 *   @traces_to{LLRQ_LIBC_RECV_IS_FOR_SOCKET_02}
 * - @hlrid{HLRQ_LIBC_RECV_IS_FOR_SOCKET_03}: If the socket has a peer and
 *   another address or port has sent the message, @p is_for_socket() shall
 *   return false.
 *   @traced_from{SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_RECV_IS_FOR_SOCKET_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RECV_IS_FOR_SOCKET_01}: If @p address of the socket is
 *   @p{INADDR_ANY}, or @p{ADDRESS_LOOPBACK} and the @p address of the message
 *   is that, too, or neither of both and the @p address of the message is not
 *   @p{ADDRESS_LOOPBACK}, and @p is_connected is false or @p address and
 *   @p port of the message are equal to @p peer_address and @p{peer_port},
 *   @p is_for_socket() shall return true.
 *   @traced_from{HLRQ_LIBC_RECV_IS_FOR_SOCKET_01}
 * - @llrid{LLRQ_LIBC_RECV_IS_FOR_SOCKET_02}: If @p address of the socket is
 *   @p{ADDRESS_LOOPBACK} and that of the message is not, or @p address of the
 *   socket is neither this nor @p{INADDR_ANY} and that of the message is
 *   @p{ADDRESS_LOOPBACK}, @p is_for_socket() shall return false.
 *   @traced_from{HLRQ_LIBC_RECV_IS_FOR_SOCKET_02}
 * - @llrid{LLRQ_LIBC_RECV_IS_FOR_SOCKET_03}: If @p is_connected of the socket
 *   is true, and @p address of the message is not equal to @p peer_address or
 *   its @p port not to @p{peer_port}, @p is_for_socket() shall return false.
 *   @traced_from{HLRQ_LIBC_RECV_IS_FOR_SOCKET_03}
 *
 * @design
 * 1. Set @p is_local to whether @p{message->address} is equal to
 *    @p{ADDRESS_LOOPBACK}. @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_01},
 *    @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_02}
 * 2. Set @p result to @p{true}. @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_01}
 * 3. If @p{sock->address} is equal to @p{ADDRESS_LOOPBACK}:
 *    @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_01},
 *    @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_02}
 *    1. Set @p result to @p is_local.
 * 4. Otherwise, if @p{sock->address} is not equal to @p{INADDR_ANY}:
 *    @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_01},
 *    @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_02}
 *    1. Set @p result to whether @p is_local is false.
 * 5. If @p{sock->is_connected} is true, and @p{message->address} is not equal
 *    to @p{sock->peer_address} or @p{message->port} is not equal to
 *    @p{sock->peer_port}: @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_03}
 *    1. Set @p result to @p{false}.
 * 6. Return @p result. @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_01},
 *    @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_02},
 *    @llrref{LLRQ_LIBC_RECV_IS_FOR_SOCKET_03}
 *
 * @calls
 * None.
 */
static bool is_for_socket(const __libc_socket_t *sock,
                          const jet_socket_message_t *message)
{
    // The kernel gives a message to 127.0.0.1 this address as its sender.
    const bool is_local = message->address == ADDRESS_LOOPBACK;
    bool result = true;

    if (sock->address == ADDRESS_LOOPBACK) {
        result = is_local;
    } else if (sock->address != INADDR_ANY) {
        result = !is_local;
    } else {
        // It is for both addresses of the partition.
    }
    if (sock->is_connected
        && ((message->address != sock->peer_address)
            || (message->port != sock->peer_port))) {
        result = false;
    }

    return result;
}

/**
 * @funcname __libc_socket_look
 *
 * @description
 * Looks for the next message for a socket, which has a port, without waiting.
 * It stays in the port. Those before it that are not for the socket are
 * discarded. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{sock, const __libc_socket_t *, [in] The socket.}
 * @row{message, jet_socket_message_t *, [out] Its size and its sender.}
 * @endtable
 *
 * @return 0; EAGAIN if there is no message for the socket.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_01}: If a message for the socket
 *   is in its port, @p{__libc_socket_look()} shall store its size and sender at
 *   @p message and return 0.
 *   @traced_from{SRQ_LIBC_NET_018, SRQ_LIBC_SELECT_009}
 *   @traces_to{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_01}
 * - @hlrid{HLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_02}: @p{__libc_socket_look()}
 *   shall discard all messages before it that are not for the socket.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_02}
 * - @hlrid{HLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_03}: If no message for the socket
 *   is in its port, @p{__libc_socket_look()} shall return @p{EAGAIN}.
 *   @traced_from{SRQ_LIBC_NET_018, SRQ_LIBC_SELECT_009}
 *   @traces_to{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_01}: If @p jet_socket_receive()
 *   returns 0 with @p{JET_SOCKET_PEEK}, no buffer and a message for which
 *   @p is_for_socket() returns true, @p{__libc_socket_look()} shall return 0
 *   and leave this message in the port.
 *   @traced_from{HLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_01}
 * - @llrid{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_02}: While @p is_for_socket()
 *   returns false for the message, @p{__libc_socket_look()} shall call
 *   @p jet_socket_receive() once without a buffer and without flags, and look
 *   for the next message.
 *   @traced_from{HLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_02}
 * - @llrid{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_03}: If @p jet_socket_receive()
 *   returns an error number with @p{JET_SOCKET_PEEK}, @p{__libc_socket_look()}
 *   shall return it.
 *   @traced_from{HLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_03}
 *
 * @design
 * 1. Call @p jet_socket_receive() with the arguments @p{sock->id}, @p NULL,
 *    @p{0U}, @p{JET_SOCKET_PEEK} and @p message, and store the result in
 *    @p error. @llrref{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_01},
 *    @llrref{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_03}
 * 2. While @p error is equal to @p 0 and @p{is_for_socket(sock, message)} is
 *    false: @llrref{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_02}
 *    1. Call @p jet_socket_receive() with the arguments @p{sock->id}, @p NULL,
 *       @p{0U}, @p{0U} and @p message, and discard the result.
 *    2. Call @p jet_socket_receive() with the arguments @p{sock->id}, @p NULL,
 *       @p{0U}, @p{JET_SOCKET_PEEK} and @p message, and store the result in
 *       @p error.
 * 3. Return @p error. @llrref{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_01},
 *    @llrref{LLRQ_LIBC_RECV___LIBC_SOCKET_LOOK_03}
 *
 * @calls
 * - lja_do_syscall()
 * - is_for_socket()
 */
int __libc_socket_look(const __libc_socket_t *sock,
                       jet_socket_message_t *message)
{
    int error = jet_socket_receive(sock->id, NULL, 0U, JET_SOCKET_PEEK,
                                   message);

    while ((error == 0) && !is_for_socket(sock, message)) {
        (void) jet_socket_receive(sock->id, NULL, 0U, 0U, message);
        error = jet_socket_receive(sock->id, NULL, 0U, JET_SOCKET_PEEK,
                                   message);
    }

    return error;
}

/**
 * @funcname receive_message
 *
 * @description
 * Takes the next message for a socket out of its port, without waiting. Those
 * that are not for the socket are discarded; their bytes don't get into the
 * buffer. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{sock, const __libc_socket_t *, [in] The socket.}
 * @row{buffer, void *, [out] Where its bytes are stored.}
 * @row{length, size_t, [in] How many bytes have room there.}
 * @row{flags, int, [in] The flags of recvfrom().}
 * @row{message, jet_socket_message_t *, [out] Its size and its sender.}
 * @endtable
 *
 * @return 0; EAGAIN if there is no message for the socket; EFAULT if the buffer
 *         is not memory of the partition.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @row{how, uint32_t, Whether the message stays in the port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RECV_RECEIVE_MESSAGE_01}: If a message for the socket is
 *   in its port, @p receive_message() shall store its first @p length bytes, or
 *   all if it has not more, at @p buffer and its size and sender at
 *   @p{message}, and return 0.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_01}
 * - @hlrid{HLRQ_LIBC_RECV_RECEIVE_MESSAGE_02}: @p receive_message() shall leave
 *   this message in the port if @p flags has @p{MSG_PEEK}, and take it out if
 *   not.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_03,
 *     LLRQ_LIBC_RECV_RECEIVE_MESSAGE_04}
 * - @hlrid{HLRQ_LIBC_RECV_RECEIVE_MESSAGE_03}: @p receive_message() shall
 *   discard all messages before it that are not for the socket.
 *   @traced_from{SRQ_LIBC_NET_013, SRQ_LIBC_NET_014}
 *   @traces_to{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_02}
 * - @hlrid{HLRQ_LIBC_RECV_RECEIVE_MESSAGE_04}: If no message for the socket is
 *   in its port, @p receive_message() shall return @p{EAGAIN}.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_01}: If @p{__libc_socket_look()}
 *   returns 0 for the socket, @p receive_message() shall call
 *   @p jet_socket_receive() once with @p buffer and @p length and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_RECV_RECEIVE_MESSAGE_01}
 * - @llrid{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_02}: @p receive_message() shall call
 *   @p{__libc_socket_look()} once with @p sock and @p{message}, and return the
 *   result if it is not 0.
 *   @traced_from{HLRQ_LIBC_RECV_RECEIVE_MESSAGE_03,
 *     HLRQ_LIBC_RECV_RECEIVE_MESSAGE_04}
 * - @llrid{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_03}: If @p flags has the bit
 *   @p{MSG_PEEK}, @p receive_message() shall receive the message with
 *   @p{JET_SOCKET_PEEK}.
 *   @traced_from{HLRQ_LIBC_RECV_RECEIVE_MESSAGE_02}
 * - @llrid{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_04}: If @p flags has not the bit
 *   @p{MSG_PEEK}, @p receive_message() shall receive the message without flags.
 *   @traced_from{HLRQ_LIBC_RECV_RECEIVE_MESSAGE_02}
 *
 * @design
 * 1. Set @p how to @p{0U}. @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_04}
 * 2. Set @p error to @p{__libc_socket_look(sock, message)}.
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_01},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_02}
 * 3. If @p error is equal to @p{0}: @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_01},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_03},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_04}
 *    1. If @p{(flags & MSG_PEEK)} is not equal to @p{0}:
 *       @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_03}
 *       1. Set @p how to @p{JET_SOCKET_PEEK}.
 *    2. Call @p jet_socket_receive() with the arguments @p{sock->id},
 *       @p buffer, @p length, @p how and @p message, and store the result in
 *       @p error. @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_01}
 * 4. Return @p error. @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_01},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_MESSAGE_02}
 *
 * @calls
 * - `__libc_socket_look()`
 * - lja_do_syscall()
 */
static int receive_message(const __libc_socket_t *sock, void *buffer,
                           size_t length, int flags,
                           jet_socket_message_t *message)
{
    uint32_t how = 0U;
    // First only who has sent it: the buffer is for the right message.
    int error = __libc_socket_look(sock, message);

    if (error == 0) {
        if ((flags & MSG_PEEK) != 0) {
            how = JET_SOCKET_PEEK;
        }
        error = jet_socket_receive(sock->id, buffer, length, how, message);
    }

    return error;
}

/**
 * @funcname receive_or_wait
 *
 * @description
 * Receives a message, and waits for one if the socket lets its functions wait.
 * Called in the critical section of the threads, which the thread leaves while
 * it waits.
 *
 * @params
 * @table
 * @row{sock, __libc_socket_t *, [in,out] The socket.}
 * @row{buffer, void *, [out] Where its bytes are stored.}
 * @row{length, size_t, [in] How many bytes have room there.}
 * @row{flags, int, [in] The flags of recvfrom().}
 * @row{message, jet_socket_message_t *, [out] Its size and its sender.}
 * @row{place, uint64_t *, [in,out] The place of the thread among those that
 *   wait.}
 * @row{before, uint32_t, [in] How many signals had ended a wait of the thread
 *   when the function was called.}
 * @endtable
 *
 * @return 0; EAGAIN if there is no message and no function waits for the
 *         socket; EINTR if a signal has ended the wait; EBADF if the socket was
 *         closed meanwhile; EFAULT.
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
 * @row{error, int, The error number, 0 if there is none}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @row{serial, const uint32_t, Which socket it is}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_01}: If a message for the socket is
 *   there, @p receive_or_wait() shall receive it and return 0.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_01}
 * - @hlrid{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02}: If there is none and functions
 *   may wait for the socket, @p receive_or_wait() shall wait for one and
 *   receive it.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02}
 * - @hlrid{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_03}: If there is none and no function
 *   waits for the socket, @p receive_or_wait() shall return @p{EAGAIN}.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_03}
 * - @hlrid{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_04}: If a signal has ended a wait of
 *   the thread, @p receive_or_wait() shall return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02,
 *     LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_04}
 * - @hlrid{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_05}: If the socket is closed during
 *   the wait, @p receive_or_wait() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_NET_018, SRQ_LIBC_NET_019}
 *   @traces_to{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_01}: If @p receive_message() returns
 *   a number that is not @p{EAGAIN}, @p receive_or_wait() shall return it.
 *   @traced_from{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_01}
 * - @llrid{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02}: While @p receive_message()
 *   returns @p{EAGAIN}, @p is_nonblocking of the socket is false and
 *   @p interruptions of the thread is equal to @p{before}, @p receive_or_wait()
 *   shall call @p{__libc_socket_wait()} once with the socket, no route and
 *   @p{place}, return its result if this is not 0, and otherwise call
 *   @p receive_message() again.
 *   @traced_from{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02,
 *     HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_04}
 * - @llrid{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_03}: If @p receive_message() returns
 *   @p{EAGAIN} and @p is_nonblocking of the socket is true,
 *   @p receive_or_wait() shall return @p{EAGAIN}.
 *   @traced_from{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_03}
 * - @llrid{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_04}: If @p receive_message() returns
 *   @p{EAGAIN}, @p is_nonblocking is false and @p interruptions of the thread
 *   is not equal to @p{before}, @p receive_or_wait() shall return @p{EINTR}.
 *   @traced_from{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_04}
 * - @llrid{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_05}: If @p serial of the socket has
 *   changed when @p{__libc_socket_wait()} returns 0, @p receive_or_wait() shall
 *   return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_RECV_RECEIVE_OR_WAIT_05}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_04}
 * 2. Set @p serial to @p{sock->serial}.
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_05}
 * 3. Set @p error to @p{receive_message(sock, buffer, length, flags, message)}.
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_01}
 * 4. While @p error is equal to @p{EAGAIN} and @p{sock->is_nonblocking} is
 *    false: @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_04},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_05}
 *    1. If @p{self->interruptions} is not equal to @p before:
 *       @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_04}
 *       1. Set @p error to @p{EINTR}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02}
 *       1. Set @p error to @p{__libc_socket_wait(sock, NULL, 0U, place)}.
 *    3. If @p error is equal to @p 0 and @p{sock->serial} is not equal to
 *       @p serial: @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_05}
 *       1. Set @p error to @p{EBADF}.
 *    4. Otherwise, if @p error is equal to @p 0:
 *       @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02}
 *       1. Set @p error to
 *          @p{receive_message(sock, buffer, length, flags, message)}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_01},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_02},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_03},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_04},
 *    @llrref{LLRQ_LIBC_RECV_RECEIVE_OR_WAIT_05}
 *
 * @calls
 * - receive_message()
 * - `__libc_socket_wait()`
 */
static int receive_or_wait(__libc_socket_t *sock, void *buffer, size_t length,
                           int flags, jet_socket_message_t *message,
                           uint64_t *place, uint32_t before)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    const uint32_t serial = sock->serial;
    int error = receive_message(sock, buffer, length, flags, message);

    while ((error == EAGAIN) && !sock->is_nonblocking) {
        if (self->interruptions != before) {
            error = EINTR;
        } else {
            error = __libc_socket_wait(sock, NULL, 0U, place);
        }
        if (error != 0) {
            // A signal has come, or the thread may not wait.
        } else if (sock->serial != serial) {
            error = EBADF;
        } else {
            error = receive_message(sock, buffer, length, flags, message);
        }
    }

    return error;
}

/**
 * @funcname try_receive
 *
 * @description
 * Receives a message once. When it returns, the function of the application
 * that handles a signal has run.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{buffer, void *, [out] Where its bytes are stored.}
 * @row{length, size_t, [in] How many bytes have room there.}
 * @row{flags, int, [in] The flags of recvfrom().}
 * @row{message, jet_socket_message_t *, [out] Its size and its sender.}
 * @row{place, uint64_t *, [in,out] The place of the thread among those that
 *   wait.}
 * @row{before, uint32_t, [in] How many signals had ended a wait of the thread
 *   when the function was called.}
 * @endtable
 *
 * @return 0 or the error number; EINTR also if the function that handles the
 *         signal lets the call go on.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, 0 if there is none}
 * @row{sock, __libc_socket_t *, The socket}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RECV_TRY_RECEIVE_01}: If @p fildes is the descriptor of a
 *   socket with a port, and @p flags has only @p{MSG_PEEK} and @p{MSG_WAITALL},
 *   @p try_receive() shall receive a message and return the result.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_TRY_RECEIVE_01}
 * - @hlrid{HLRQ_LIBC_RECV_TRY_RECEIVE_02}: If @p fildes is not the descriptor
 *   of a socket, @p try_receive() shall return @p{EBADF} or @p{ENOTSOCK}.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_TRY_RECEIVE_02}
 * - @hlrid{HLRQ_LIBC_RECV_TRY_RECEIVE_03}: If @p flags has another flag,
 *   @p try_receive() shall return @p{EOPNOTSUPP}.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_TRY_RECEIVE_03}
 * - @hlrid{HLRQ_LIBC_RECV_TRY_RECEIVE_04}: If the socket has no port, so that
 *   no message can come, @p try_receive() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_TRY_RECEIVE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RECV_TRY_RECEIVE_01}: If @p{__libc_socket_find()} returns
 *   a socket, @p flags has no bit but those of @p{MSG_PEEK} and
 *   @p{MSG_WAITALL}, and @p has_port of the socket is true, @p try_receive()
 *   shall return the result of one call of @p{receive_or_wait()}.
 *   @traced_from{HLRQ_LIBC_RECV_TRY_RECEIVE_01}
 * - @llrid{LLRQ_LIBC_RECV_TRY_RECEIVE_02}: If @p{__libc_socket_find()} returns
 *   NULL, @p try_receive() shall return the error that it gives.
 *   @traced_from{HLRQ_LIBC_RECV_TRY_RECEIVE_02}
 * - @llrid{LLRQ_LIBC_RECV_TRY_RECEIVE_03}: If @p{__libc_socket_find()} returns
 *   a socket and @p flags has another bit, @p try_receive() shall return
 *   @p{EOPNOTSUPP}.
 *   @traced_from{HLRQ_LIBC_RECV_TRY_RECEIVE_03}
 * - @llrid{LLRQ_LIBC_RECV_TRY_RECEIVE_04}: If @p flags is right and @p has_port
 *   of the socket is false, @p try_receive() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_RECV_TRY_RECEIVE_04}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_01},
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_02},
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_03},
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_04}
 * 3. Set @p sock to @p{__libc_socket_find(fildes, &error)}.
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_02}
 * 4. If @p sock is not NULL and @p{(flags & ~(MSG_PEEK | MSG_WAITALL))} is not
 *    equal to @p 0: @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_03}
 *    1. Set @p error to @p{EOPNOTSUPP}.
 * 5. Otherwise, if @p sock is not NULL and @p{sock->has_port} is false:
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_04}
 *    1. Set @p error to @p{EINVAL}.
 * 6. Otherwise, if @p sock is not NULL: @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_01}
 *    1. Set @p error to @p{receive_or_wait(sock, buffer, length, flags,
 *       message, place, before)}.
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_01},
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_02},
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_03},
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_04}
 * 8. Return @p error. @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_01},
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_02},
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_03},
 *    @llrref{LLRQ_LIBC_RECV_TRY_RECEIVE_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_socket_find()`
 * - receive_or_wait()
 * - msection_leave()
 */
static int try_receive(int fildes, void *buffer, size_t length, int flags,
                       jet_socket_message_t *message, uint64_t *place,
                       uint32_t before)
{
    int error = 0;
    __libc_socket_t *sock;

    msection_enter(&__libc_thread_section);
    sock = __libc_socket_find(fildes, &error);
    if (sock == NULL) {
        // No socket.
    } else if ((flags & ~(MSG_PEEK | MSG_WAITALL)) != 0) {
        error = EOPNOTSUPP;
    } else if (!sock->has_port) {
        // No message can ever come.
        error = EINVAL;
    } else {
        error = receive_or_wait(sock, buffer, length, flags, message, place,
                                before);
    }
    msection_leave(&__libc_thread_section);

    return error;
}

/**
 * @funcname recvfrom
 *
 * @description
 * Receives a message (POSIX). If there is none, the thread waits, unless
 * FIONBIO or SOCK_NONBLOCK is set. The bytes of a longer message that have no
 * room in the buffer are lost.
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{buffer, void *, [out] Where its bytes are stored.}
 * @row{length, size_t, [in] How many bytes have room there.}
 * @row{flags, int, [in] MSG_PEEK leaves the message in the port. MSG_WAITALL
 *   has no effect, as a message always comes as a whole.}
 * @row{address, struct sockaddr *, [out] Where the address of the sender is
 *   stored, or NULL.}
 * @row{address_len, socklen_t *, [in,out] How many bytes have room there, and
 *   then the length of the address. NULL if address is NULL.}
 * @endtable
 *
 * @return How many bytes are stored, or -1 with the error number in errno.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{errno, int, The error number of the thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{before, const uint32_t, How many signals had ended a wait of the thread
 *   at first}
 * @row{error, int, The error number, 0 if there is none}
 * @row{message, jet_socket_message_t, The size of the message and its sender}
 * @row{place, uint64_t, The place of the thread among those that wait}
 * @row{result, ssize_t, The number to return}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RECV_RECVFROM_01}: When a message for the socket is there,
 *   @p recvfrom() shall store its first @p length bytes, or all if it has not
 *   more, at @p{buffer}, and return how many they are.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECVFROM_01, LLRQ_LIBC_RECV_RECVFROM_02}
 * - @hlrid{HLRQ_LIBC_RECV_RECVFROM_02}: If @p address is not NULL,
 *   @p recvfrom() shall store the address of the sender there, as much as has
 *   room, and its length at @p{address_len}.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECVFROM_03, LLRQ_LIBC_RECV_RECVFROM_04}
 * - @hlrid{HLRQ_LIBC_RECV_RECVFROM_03}: If no message can be received,
 *   @p recvfrom() shall set @p errno to the reason and return -1: @p{EBADF},
 *   @p{ENOTSOCK}, @p{EOPNOTSUPP} for a flag, @p{EINVAL} if the socket has no
 *   port, or @p{EAGAIN} if there is none and the function may not wait.
 *   @traced_from{SRQ_LIBC_NET_018, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_RECV_RECVFROM_05}
 * - @hlrid{HLRQ_LIBC_RECV_RECVFROM_04}: If a function without @p{SA_RESTART}
 *   handles a signal during the wait, @p recvfrom() shall set @p errno to
 *   @p{EINTR} and return -1.
 *   @traced_from{SRQ_LIBC_NET_018, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_RECV_RECVFROM_05}
 * - @hlrid{HLRQ_LIBC_RECV_RECVFROM_05}: If a function with @p{SA_RESTART}
 *   handles a signal during the wait, @p recvfrom() shall wait on.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECVFROM_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RECV_RECVFROM_01}: If @p try_receive() returns 0 and the
 *   size of the message is less than @p{length}, @p recvfrom() shall return
 *   this size.
 *   @traced_from{HLRQ_LIBC_RECV_RECVFROM_01}
 * - @llrid{LLRQ_LIBC_RECV_RECVFROM_02}: If @p try_receive() returns 0 and the
 *   size of the message is not less than @p{length}, @p recvfrom() shall return
 *   @p{length}.
 *   @traced_from{HLRQ_LIBC_RECV_RECVFROM_01}
 * - @llrid{LLRQ_LIBC_RECV_RECVFROM_03}: If @p try_receive() returns 0 and
 *   @p address is not NULL, @p recvfrom() shall call @p{__libc_write_address()}
 *   once with the address and the port of the sender, @p address and
 *   @p{address_len}.
 *   @traced_from{HLRQ_LIBC_RECV_RECVFROM_02}
 * - @llrid{LLRQ_LIBC_RECV_RECVFROM_04}: If @p address is NULL, @p recvfrom()
 *   shall not call @p{__libc_write_address()}.
 *   @traced_from{HLRQ_LIBC_RECV_RECVFROM_02}
 * - @llrid{LLRQ_LIBC_RECV_RECVFROM_05}: If @p try_receive() returns an error
 *   number that is not @p{EINTR}, or @p{EINTR} while @p interruptions of the
 *   thread is not as at first, @p recvfrom() shall set @p errno to it and
 *   return -1.
 *   @traced_from{HLRQ_LIBC_RECV_RECVFROM_03, HLRQ_LIBC_RECV_RECVFROM_04}
 * - @llrid{LLRQ_LIBC_RECV_RECVFROM_06}: While @p try_receive() returns
 *   @p{EINTR} and @p interruptions of the thread is as at first, @p recvfrom()
 *   shall call it again with the same arguments.
 *   @traced_from{HLRQ_LIBC_RECV_RECVFROM_05}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_RECV_RECVFROM_05}, @llrref{LLRQ_LIBC_RECV_RECVFROM_06}
 * 2. Set @p before to @p{self->interruptions}.
 *    @llrref{LLRQ_LIBC_RECV_RECVFROM_05}, @llrref{LLRQ_LIBC_RECV_RECVFROM_06}
 * 3. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_RECV_RECVFROM_01}
 * 4. Set @p message to @p{{ .size = 0U, .address = 0U, .port = 0U }}.
 *    @llrref{LLRQ_LIBC_RECV_RECVFROM_01}
 * 5. Set @p result to @p{-1}. @llrref{LLRQ_LIBC_RECV_RECVFROM_05}
 * 6. Repeat the next step, and then again while @p error is equal to @p{EINTR}
 *    and @p{self->interruptions} is equal to @p before:
 *    @llrref{LLRQ_LIBC_RECV_RECVFROM_01}, @llrref{LLRQ_LIBC_RECV_RECVFROM_05},
 *    @llrref{LLRQ_LIBC_RECV_RECVFROM_06}
 *    1. Set @p error to @p{try_receive(fildes, buffer, length, flags, &message,
 *       &place, before)}.
 * 7. If @p error is not equal to @p 0: @llrref{LLRQ_LIBC_RECV_RECVFROM_05}
 *    1. Set @p errno to @p error.
 * 8. Otherwise: @llrref{LLRQ_LIBC_RECV_RECVFROM_01},
 *    @llrref{LLRQ_LIBC_RECV_RECVFROM_02}, @llrref{LLRQ_LIBC_RECV_RECVFROM_03},
 *    @llrref{LLRQ_LIBC_RECV_RECVFROM_04}
 *    1. If @p address is not NULL: @llrref{LLRQ_LIBC_RECV_RECVFROM_03},
 *       @llrref{LLRQ_LIBC_RECV_RECVFROM_04}
 *       1. Call @p{__libc_write_address()} with the arguments
 *          @p{message.address}, @p{(uint16_t) message.port}, @p address and
 *          @p address_len.
 *    2. If @p{message.size} is less than @p length:
 *       @llrref{LLRQ_LIBC_RECV_RECVFROM_01}
 *       1. Set @p result to @p{(ssize_t) message.size}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_RECV_RECVFROM_02}
 *       1. Set @p result to @p{(ssize_t) length}.
 * 9. Return @p result. @llrref{LLRQ_LIBC_RECV_RECVFROM_01},
 *    @llrref{LLRQ_LIBC_RECV_RECVFROM_02}, @llrref{LLRQ_LIBC_RECV_RECVFROM_05}
 *
 * @calls
 * - try_receive()
 * - `__libc_errno_location()`
 * - `__libc_write_address()`
 */
ssize_t recvfrom(int fildes, void *buffer, size_t length, int flags,
                 struct sockaddr *address, socklen_t *address_len)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    const uint32_t before = self->interruptions;
    uint64_t place = 0U;
    jet_socket_message_t message = { .size = 0U, .address = 0U, .port = 0U };
    ssize_t result = -1;
    int error;

    // The function that handles a signal has run when try_receive() returns.
    do {
        error = try_receive(fildes, buffer, length, flags, &message, &place,
                            before);
    } while ((error == EINTR) && (self->interruptions == before));
    if (error != 0) {
        errno = error;
    } else {
        if (address != NULL) {
            __libc_write_address(message.address, (uint16_t) message.port,
                                 address, address_len);
        }
        if (message.size < length) {
            result = (ssize_t) message.size;
        } else {
            result = (ssize_t) length;
        }
    }

    return result;
}

/**
 * @funcname recv
 *
 * @description
 * Receives a message without telling its sender (POSIX).
 *
 * @params
 * @table
 * @row{fildes, int, [in] The descriptor of the socket.}
 * @row{buffer, void *, [out] Where its bytes are stored.}
 * @row{length, size_t, [in] How many bytes have room there.}
 * @row{flags, int, [in] As for recvfrom().}
 * @endtable
 *
 * @return As recvfrom().
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RECV_RECV_01}: @p recv() shall receive a message as
 *   @p recvfrom() does without an address, and return its result.
 *   @traced_from{SRQ_LIBC_NET_018}
 *   @traces_to{LLRQ_LIBC_RECV_RECV_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RECV_RECV_01}: @p recv() shall call @p recvfrom() once
 *   with @p{fildes}, @p{buffer}, @p{length}, @p flags and NULL for the address
 *   and for its length, and return its result.
 *   @traced_from{HLRQ_LIBC_RECV_RECV_01}
 *
 * @design
 * 1. Call @p recvfrom() with the arguments @p fildes, @p buffer, @p length,
 *    @p flags, @p NULL and @p NULL, and return its result.
 *    @llrref{LLRQ_LIBC_RECV_RECV_01}
 *
 * @calls
 * - recvfrom()
 */
ssize_t recv(int fildes, void *buffer, size_t length, int flags)
{
    return recvfrom(fildes, buffer, length, flags, NULL, NULL);
}
