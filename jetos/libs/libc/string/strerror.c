/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-12-10: the steps of the design use
 * the phrases of README.md ("is greater than or equal to", "is less than
 * or equal to", "and return its result").
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * strerror() and strerror_r() of libc: the messages of the error numbers
 * (jetos/libs/libc/docs, chapter "Strings and memory").
 */

#include <errno.h>
#include <string.h>

/**
 * @funcname unknown_message
 *
 * @description
 * Writes the message of a number that has none in the table: "Unknown
 * error", a space and the number in decimal, with a minus sign if it is
 * negative.
 *
 * @params
 * @table
 * @row{errnum, int, [in] The number.}
 * @row{text, char *, [out] The array that receives the message and a null
 *   byte (26 bytes at least).}
 * @endtable
 *
 * @return The number of bytes of the message, without the null byte.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{prefix, static const char[], The text before the number}
 * @row{digits, char[10], The decimal digits of the magnitude, the last one
 *   first}
 * @row{magnitude, unsigned int, The magnitude of the number}
 * @row{length, size_t, The number of bytes stored in text}
 * @row{count, size_t, The number of digits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01}: @p unknown_message() shall
 *   store at @p text the message @p{"Unknown error "} followed by the value of
 *   @p errnum in decimal, with a minus sign if it is negative, and a null
 *   byte, and return the number of bytes before the null byte.
 *   @traced_from{SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01,
 *     LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_02,
 *     LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_03,
 *     LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_04,
 *     LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01}: @p unknown_message() shall
 *   copy the 14 bytes of @p{"Unknown error "}, without its null byte, to the
 *   start of @p text.
 *   @traced_from{HLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01}
 * - @llrid{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_02}: If @p errnum is negative,
 *   @p unknown_message() shall store @p{'-'} after the copied bytes and take
 *   @p{0U - (unsigned int) errnum} as the magnitude.
 *   @traced_from{HLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01}
 * - @llrid{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_03}: If @p errnum is not
 *   negative, @p unknown_message() shall take @p{(unsigned int) errnum} as the
 *   magnitude.
 *   @traced_from{HLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01}
 * - @llrid{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_04}: @p unknown_message() shall
 *   store in @p digits the decimal digits of the magnitude, the least
 *   significant first, one digit at least.
 *   @traced_from{HLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01}
 * - @llrid{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_05}: @p unknown_message() shall
 *   store the digits of @p digits in the reverse order after the bytes stored
 *   at @p text, then a null byte, and return the number of bytes stored before
 *   the null byte.
 *   @traced_from{HLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01}
 *
 * @design
 * 1. Set @p length to @p{0U}. @llrref{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01}
 * 2. While @p{prefix[length]} is not @p{'\0'}:
 *    @llrref{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_01}
 *    1. Set @p{text[length]} to @p{prefix[length]}.
 *    2. Increment @p length.
 * 3. If @p errnum is less than 0:
 *    @llrref{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_02}
 *    1. Set @p{text[length]} to @p{'-'}.
 *    2. Increment @p length.
 *    3. Set @p magnitude to @p{0U - (unsigned int) errnum}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_03}
 *    1. Set @p magnitude to @p{(unsigned int) errnum}.
 * 5. Set @p count to @p{0U}. @llrref{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_04}
 * 6. Repeat the following while @p magnitude is not @p{0U} (at least
 *    once): @llrref{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_04}
 *    1. Set @p{digits[count]} to @p{'0' + (magnitude % 10U)}, as @p char.
 *    2. Set @p magnitude to @p{magnitude / 10U}.
 *    3. Increment @p count.
 * 7. While @p count is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_05}
 *    1. Decrement @p count.
 *    2. Set @p{text[length]} to @p{digits[count]}.
 *    3. Increment @p length.
 * 8. Set @p{text[length]} to @p{'\0'}.
 *    @llrref{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_05}
 * 9. Return @p length. @llrref{LLRQ_LIBC_STRERROR_UNKNOWN_MESSAGE_05}
 *
 * @calls
 * None.
 */
static size_t unknown_message(int errnum, char *text)
{
    static const char prefix[] = "Unknown error ";
    char digits[10];
    unsigned int magnitude;
    size_t length = 0U;
    size_t count;

    while (prefix[length] != '\0')
    {
        text[length] = prefix[length];
        length++;
    }
    if (errnum < 0)
    {
        text[length] = '-';
        length++;
        magnitude = 0U - (unsigned int) errnum;
    }
    else
    {
        magnitude = (unsigned int) errnum;
    }
    count = 0U;
    do
    {
        digits[count] = (char) ('0' + (magnitude % 10U));
        magnitude = magnitude / 10U;
        count++;
    } while (magnitude != 0U);
    while (count > 0U)
    {
        count--;
        text[length] = digits[count];
        length++;
    }
    text[length] = '\0';
    return length;
}

/**
 * @funcname message_of
 *
 * @description
 * Gives the message of an error number from its table of messages.
 *
 * @params
 * @table
 * @row{errnum, int, [in] The number.}
 * @endtable
 *
 * @return The message of errnum, or NULL if it has none in the table.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error_messages, static const char *const[132], The message of each
 *   error number and of 0, indexed by the number}
 * @row{message, const char *, The message}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRERROR_MESSAGE_OF_01}: If @p errnum is 0 or an error
 *   number of @p{<errno.h>}, @p message_of() shall return a pointer to its
 *   message: @p{"No error"} for 0, else the description of the number in
 *   @p{<errno.h>}, capitalised.
 *   @traced_from{SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_MESSAGE_OF_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_MESSAGE_OF_02}: If @p errnum is neither 0 nor an
 *   error number of @p{<errno.h>}, @p message_of() shall return @p NULL.
 *   @traced_from{SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_MESSAGE_OF_01,
 *     LLRQ_LIBC_STRERROR_MESSAGE_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRERROR_MESSAGE_OF_01}: If @p errnum is not negative and
 *   is less than 132, the number of elements of @p error_messages,
 *   @p message_of() shall return @p{error_messages[errnum]}, which is @p NULL
 *   for a number without a message.
 *   @traced_from{HLRQ_LIBC_STRERROR_MESSAGE_OF_01,
 *     HLRQ_LIBC_STRERROR_MESSAGE_OF_02}
 * - @llrid{LLRQ_LIBC_STRERROR_MESSAGE_OF_02}: If @p errnum is negative or is
 *   not less than 132, @p message_of() shall return @p NULL.
 *   @traced_from{HLRQ_LIBC_STRERROR_MESSAGE_OF_02}
 *
 * @design
 * 1. Set @p message to @p NULL. @llrref{LLRQ_LIBC_STRERROR_MESSAGE_OF_02}
 * 2. If @p errnum is greater than or equal to 0 and @p{(size_t) errnum} is less
 *    than the number of elements of @p{error_messages}:
 *    @llrref{LLRQ_LIBC_STRERROR_MESSAGE_OF_01}
 *    1. Set @p message to @p{error_messages[errnum]}.
 * 3. Return @p message. @llrref{LLRQ_LIBC_STRERROR_MESSAGE_OF_01},
 *    @llrref{LLRQ_LIBC_STRERROR_MESSAGE_OF_02}
 *
 * @calls
 * None.
 */
static const char *message_of(int errnum)
{
    /*
     * The message of each error number of <errno.h>, and of 0, indexed by the
     * number (NULL for a number without a message): the descriptions of the
     * error numbers in <errno.h>, capitalised.
     */
    static const char *const error_messages[132] = {
        [0] = "No error",
        [EPERM] = "Operation not allowed for the caller",
        [ENOENT] = "File or directory not found",
        [ESRCH] = "Process not found",
        [EINTR] = "Call interrupted",
        [EIO] = "Input or output failed",
        [ENXIO] = "Device or address not found",
        [E2BIG] = "Arguments too long",
        [ENOEXEC] = "File is not an executable",
        [EBADF] = "File descriptor not valid",
        [ECHILD] = "No child process to wait for",
        [EAGAIN] = "Resource busy, try again later",
        [ENOMEM] = "Out of memory",
        [EACCES] = "Access denied",
        [EFAULT] = "Address not accessible",
        [EBUSY] = "Resource in use",
        [EEXIST] = "File already exists",
        [EXDEV] = "Link across file systems",
        [ENODEV] = "Device not found",
        [ENOTDIR] = "Path component is not a directory",
        [EISDIR] = "File is a directory",
        [EINVAL] = "Argument not valid",
        [ENFILE] = "System limit of open files reached",
        [EMFILE] = "Process limit of open files reached",
        [ENOTTY] = "Control operation not suited to the device",
        [ETXTBSY] = "Executable file in use",
        [EFBIG] = "File size limit exceeded",
        [ENOSPC] = "Device full",
        [ESPIPE] = "Seek not possible on this file",
        [EROFS] = "File system mounted read-only",
        [EMLINK] = "Link count limit reached",
        [EPIPE] = "Pipe or socket closed by its reader",
        [EDOM] = "Argument outside the domain of the function",
        [ERANGE] = "Result out of range",
        [EDEADLK] = "Deadlock avoided",
        [ENAMETOOLONG] = "Path name too long",
        [ENOLCK] = "Lock table full",
        [ENOSYS] = "Function not available",
        [ENOTEMPTY] = "Directory has entries",
        [ELOOP] = "Symbolic links nested too deeply",
        [ENOMSG] = "No message of the requested type",
        [EIDRM] = "Object identifier removed",
        [ENOLINK] = "Link to a remote machine lost",
        [EPROTO] = "Protocol failure",
        [EMULTIHOP] = "Multihop attempt",
        [EBADMSG] = "Message not valid",
        [EOVERFLOW] = "Value does not fit its type",
        [EILSEQ] = "Invalid sequence of bytes for a character",
        [ENOTSOCK] = "File descriptor is not a socket",
        [EDESTADDRREQ] = "Destination address missing",
        [EMSGSIZE] = "Message too big",
        [EPROTOTYPE] = "Protocol not suited to the socket",
        [ENOPROTOOPT] = "Protocol option not available",
        [EPROTONOSUPPORT] = "Protocol unknown to the system",
        [ESOCKTNOSUPPORT] = "Socket type unknown",
        [ENOTSUP] = "Operation unsupported",
        [EAFNOSUPPORT] = "Address family unknown",
        [EADDRINUSE] = "Address already used",
        [EADDRNOTAVAIL] = "Address cannot be assigned",
        [ENETDOWN] = "Network down",
        [ENETUNREACH] = "Network not reachable",
        [ENETRESET] = "Connection dropped by the network",
        [ECONNABORTED] = "Connection abandoned",
        [ECONNRESET] = "Connection closed by the peer",
        [ENOBUFS] = "Out of buffer space",
        [EISCONN] = "Socket already connected",
        [ENOTCONN] = "Socket not connected",
        [ETIMEDOUT] = "Time limit reached",
        [ECONNREFUSED] = "Connection rejected",
        [EHOSTUNREACH] = "Host not reachable",
        [EALREADY] = "Request already pending",
        [EINPROGRESS] = "Operation still in progress",
        [ESTALE] = "File handle no longer valid",
        [EDQUOT] = "Storage quota exceeded",
        [ECANCELED] = "Operation cancelled",
        [EOWNERDEAD] = "Owner of the lock died",
        [ENOTRECOVERABLE] = "State cannot be recovered",
    };
    const char *message = NULL;

    if ((errnum >= 0) &&
        ((size_t) errnum <
         (sizeof(error_messages) / sizeof(error_messages[0]))))
    {
        message = error_messages[errnum];
    }
    return message;
}

/**
 * @funcname copy_message
 *
 * @description
 * Stores the message of an error number in an array, cut to the size of the
 * array, with a null byte: the work of strerror() and strerror_r().
 *
 * @params
 * @table
 * @row{errnum, int, [in] The error number.}
 * @row{buffer, char *, [out] The array.}
 * @row{size, size_t, [in] The size of the array in bytes.}
 * @endtable
 *
 * @return 0 if the whole message and its null byte are stored, ERANGE if the
 * array is too small.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{unknown, char[26], The message of a number without one in the
 *   table}
 * @row{message, const char *, The message}
 * @row{i, size_t, The number of bytes copied}
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRERROR_COPY_MESSAGE_01}: If @p size is greater than the
 *   length of the message of @p errnum, @p copy_message() shall store the
 *   message and a null byte at @p buffer and return 0.
 *   @traced_from{SRQ_LIBC_STRING_015, SRQ_LIBC_STRING_016}
 *   @traces_to{LLRQ_LIBC_STRERROR_COPY_MESSAGE_01,
 *     LLRQ_LIBC_STRERROR_COPY_MESSAGE_02,
 *     LLRQ_LIBC_STRERROR_COPY_MESSAGE_04,
 *     LLRQ_LIBC_STRERROR_COPY_MESSAGE_06}
 * - @hlrid{HLRQ_LIBC_STRERROR_COPY_MESSAGE_02}: If @p size is not 0 and is not
 *   greater than the length of the message of @p errnum, @p copy_message()
 *   shall store the first @p size - 1 bytes of the message and a null byte at
 *   @p buffer and return @p{ERANGE}.
 *   @traced_from{SRQ_LIBC_STRING_016}
 *   @traces_to{LLRQ_LIBC_STRERROR_COPY_MESSAGE_01,
 *     LLRQ_LIBC_STRERROR_COPY_MESSAGE_02,
 *     LLRQ_LIBC_STRERROR_COPY_MESSAGE_04,
 *     LLRQ_LIBC_STRERROR_COPY_MESSAGE_05}
 * - @hlrid{HLRQ_LIBC_STRERROR_COPY_MESSAGE_03}: If @p size is 0,
 *   @p copy_message() shall store nothing and return @p{ERANGE}.
 *   @traced_from{SRQ_LIBC_STRING_016}
 *   @traces_to{LLRQ_LIBC_STRERROR_COPY_MESSAGE_03}
 * - @hlrid{HLRQ_LIBC_STRERROR_COPY_MESSAGE_04}: If @p errnum is an error
 *   number of @p{<errno.h>}, the message that @p copy_message() stores shall
 *   be the description of the number in @p{<errno.h>}, capitalised.
 *   @traced_from{SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_COPY_MESSAGE_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_COPY_MESSAGE_05}: If @p errnum is 0, the message
 *   that @p copy_message() stores shall be @p{"No error"}.
 *   @traced_from{SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_COPY_MESSAGE_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_COPY_MESSAGE_06}: If @p errnum is neither 0 nor
 *   an error number of @p{<errno.h>}, the message that @p copy_message()
 *   stores shall be @p{"Unknown error "} followed by the value of @p errnum in
 *   decimal.
 *   @traced_from{SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_COPY_MESSAGE_01,
 *     LLRQ_LIBC_STRERROR_COPY_MESSAGE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRERROR_COPY_MESSAGE_01}: @p copy_message() shall call
 *   @p message_of() once with @p errnum and take its result as the message.
 *   @traced_from{HLRQ_LIBC_STRERROR_COPY_MESSAGE_01,
 *     HLRQ_LIBC_STRERROR_COPY_MESSAGE_02,
 *     HLRQ_LIBC_STRERROR_COPY_MESSAGE_04,
 *     HLRQ_LIBC_STRERROR_COPY_MESSAGE_05,
 *     HLRQ_LIBC_STRERROR_COPY_MESSAGE_06}
 * - @llrid{LLRQ_LIBC_STRERROR_COPY_MESSAGE_02}: If and only if
 *   @p message_of() returns @p NULL, @p copy_message() shall call
 *   @p unknown_message() once with @p errnum and @p unknown and take
 *   @p unknown as the message.
 *   @traced_from{HLRQ_LIBC_STRERROR_COPY_MESSAGE_01,
 *     HLRQ_LIBC_STRERROR_COPY_MESSAGE_02,
 *     HLRQ_LIBC_STRERROR_COPY_MESSAGE_06}
 * - @llrid{LLRQ_LIBC_STRERROR_COPY_MESSAGE_03}: If @p size is 0,
 *   @p copy_message() shall store nothing at @p buffer and return
 *   @p{ERANGE}.
 *   @traced_from{HLRQ_LIBC_STRERROR_COPY_MESSAGE_03}
 * - @llrid{LLRQ_LIBC_STRERROR_COPY_MESSAGE_04}: If @p size is not 0,
 *   @p copy_message() shall copy the bytes of the message to @p buffer, from
 *   the first, until the null byte of the message or until @p size - 1 bytes
 *   are copied, and store a null byte after them.
 *   @traced_from{HLRQ_LIBC_STRERROR_COPY_MESSAGE_01,
 *     HLRQ_LIBC_STRERROR_COPY_MESSAGE_02}
 * - @llrid{LLRQ_LIBC_STRERROR_COPY_MESSAGE_05}: If @p size is not 0 and the
 *   byte of the message after the copied ones is not the null byte,
 *   @p copy_message() shall return @p{ERANGE}.
 *   @traced_from{HLRQ_LIBC_STRERROR_COPY_MESSAGE_02}
 * - @llrid{LLRQ_LIBC_STRERROR_COPY_MESSAGE_06}: If @p size is not 0 and the
 *   byte of the message after the copied ones is the null byte,
 *   @p copy_message() shall return 0.
 *   @traced_from{HLRQ_LIBC_STRERROR_COPY_MESSAGE_01}
 *
 * @design
 * 1. Call @p message_of() with the argument @p errnum, and store the result
 *    in @p message. @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_01}
 * 2. Set @p i to @p{0U}. @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_04}
 * 3. Set @p result to @p 0. @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_06}
 * 4. If @p message is @p NULL: @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_02}
 *    1. Call @p unknown_message() with the arguments @p errnum and
 *       @p unknown.
 *    2. Set @p message to @p unknown.
 * 5. If @p size is @p{0U}: @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_03}
 *    1. Set @p result to @p{ERANGE}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_04}
 *    1. While @p{message[i]} is not @p{'\0'} and @p i is less than
 *       @p{size - 1U}:
 *       1. Set @p{buffer[i]} to @p{message[i]}.
 *       2. Increment @p i.
 *    2. Set @p{buffer[i]} to @p{'\0'}.
 *    3. If @p{message[i]} is not @p{'\0'}:
 *       @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_05}
 *       1. Set @p result to @p{ERANGE}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_03},
 *    @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_05},
 *    @llrref{LLRQ_LIBC_STRERROR_COPY_MESSAGE_06}
 *
 * @calls
 * - message_of()
 * - unknown_message()
 */
static int copy_message(int errnum, char *buffer, size_t size)
{
    char unknown[26];
    const char *message = message_of(errnum);
    size_t i = 0U;
    int result = 0;

    if (message == NULL)
    {
        (void) unknown_message(errnum, unknown);
        message = unknown;
    }
    if (size == 0U)
    {
        result = ERANGE;
    }
    else
    {
        while ((message[i] != '\0') && (i < (size - 1U)))
        {
            buffer[i] = message[i];
            i++;
        }
        buffer[i] = '\0';
        if (message[i] != '\0')
        {
            result = ERANGE;
        }
    }
    return result;
}

/**
 * @funcname strerror
 *
 * @description
 * Gives the message of an error number (C standard, POSIX.1-2024), in an
 * array of the library that the next call of strerror() overwrites; so
 * strerror() is not safe to call from several processes at the same time
 * (strerror_r() is). It leaves errno unchanged.
 *
 * @params
 * @table
 * @row{errnum, int, [in] The error number.}
 * @endtable
 *
 * @return The address of the message.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{buffer, static char[64], The array of the message (64 bytes hold the
 *   longest message and its null byte)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRERROR_STRERROR_01}: If @p errnum is an error number of
 *   @p{<errno.h>}, @p strerror() shall return a pointer to its description in
 *   @p{<errno.h>}, capitalised, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STRING_015, SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_STRERROR_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_STRERROR_02}: If @p errnum is 0, @p strerror()
 *   shall return a pointer to @p{"No error"}, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STRING_015, SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_STRERROR_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_STRERROR_03}: If @p errnum is neither 0 nor an
 *   error number of @p{<errno.h>}, @p strerror() shall return a pointer to
 *   @p{"Unknown error "} followed by the value of @p errnum in decimal,
 *   without changing @p errno.
 *   @traced_from{SRQ_LIBC_STRING_015, SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_STRERROR_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRERROR_STRERROR_01}: @p strerror() shall call
 *   @p copy_message() once with @p errnum, @p buffer and 64, and return
 *   @p buffer.
 *   @traced_from{HLRQ_LIBC_STRERROR_STRERROR_01,
 *     HLRQ_LIBC_STRERROR_STRERROR_02, HLRQ_LIBC_STRERROR_STRERROR_03}
 *
 * @design
 * 1. Call @p copy_message() with the arguments @p errnum, @p buffer and
 *    @p{sizeof(buffer)}. @llrref{LLRQ_LIBC_STRERROR_STRERROR_01}
 * 2. Return @p buffer. @llrref{LLRQ_LIBC_STRERROR_STRERROR_01}
 *
 * @calls
 * - copy_message()
 */
char *strerror(int errnum)
{
    static char buffer[64];

    (void) copy_message(errnum, buffer, sizeof(buffer));
    return buffer;
}

/**
 * @funcname strerror_r
 *
 * @description
 * Stores the message of an error number in an array of the caller, cut to
 * its size if needed (POSIX.1-2024): the thread-safe form of strerror(). It
 * leaves errno unchanged.
 *
 * @params
 * @table
 * @row{errnum, int, [in] The error number.}
 * @row{strerrbuf, char *, [out] The array.}
 * @row{buflen, size_t, [in] The size of the array in bytes.}
 * @endtable
 *
 * @return 0 if the whole message is stored, ERANGE if the array is too
 * small.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STRERROR_STRERROR_R_01}: If @p buflen is greater than the
 *   length of the message of @p errnum, @p strerror_r() shall store the
 *   message and a null byte at @p strerrbuf and return 0, without changing
 *   @p errno.
 *   @traced_from{SRQ_LIBC_STRING_016}
 *   @traces_to{LLRQ_LIBC_STRERROR_STRERROR_R_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_STRERROR_R_02}: If @p buflen is not 0 and is not
 *   greater than the length of the message of @p errnum, @p strerror_r() shall
 *   store the first @p buflen - 1 bytes of the message and a null byte at
 *   @p strerrbuf and return @p{ERANGE}, without changing @p errno.
 *   @traced_from{SRQ_LIBC_STRING_016}
 *   @traces_to{LLRQ_LIBC_STRERROR_STRERROR_R_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_STRERROR_R_03}: If @p buflen is 0,
 *   @p strerror_r() shall store nothing and return @p{ERANGE}, without
 *   changing @p errno.
 *   @traced_from{SRQ_LIBC_STRING_016}
 *   @traces_to{LLRQ_LIBC_STRERROR_STRERROR_R_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_STRERROR_R_04}: If @p errnum is an error number
 *   of @p{<errno.h>}, the message that @p strerror_r() stores shall be its
 *   description in @p{<errno.h>}, capitalised.
 *   @traced_from{SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_STRERROR_R_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_STRERROR_R_05}: If @p errnum is 0, the message
 *   that @p strerror_r() stores shall be @p{"No error"}.
 *   @traced_from{SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_STRERROR_R_01}
 * - @hlrid{HLRQ_LIBC_STRERROR_STRERROR_R_06}: If @p errnum is neither 0 nor an
 *   error number of @p{<errno.h>}, the message that @p strerror_r() stores
 *   shall be @p{"Unknown error "} followed by the value of @p errnum in
 *   decimal.
 *   @traced_from{SRQ_LIBC_STRING_017}
 *   @traces_to{LLRQ_LIBC_STRERROR_STRERROR_R_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STRERROR_STRERROR_R_01}: @p strerror_r() shall return the
 *   result of one call of @p copy_message() with @p errnum, @p strerrbuf and
 *   @p buflen.
 *   @traced_from{HLRQ_LIBC_STRERROR_STRERROR_R_01,
 *     HLRQ_LIBC_STRERROR_STRERROR_R_02, HLRQ_LIBC_STRERROR_STRERROR_R_03,
 *     HLRQ_LIBC_STRERROR_STRERROR_R_04, HLRQ_LIBC_STRERROR_STRERROR_R_05,
 *     HLRQ_LIBC_STRERROR_STRERROR_R_06}
 *
 * @design
 * 1. Call @p copy_message() with the arguments @p errnum, @p strerrbuf and
 *    @p buflen, and return its result.
 *    @llrref{LLRQ_LIBC_STRERROR_STRERROR_R_01}
 *
 * @calls
 * - copy_message()
 */
int strerror_r(int errnum, char *strerrbuf, size_t buflen)
{
    return copy_message(errnum, strerrbuf, buflen);
}
