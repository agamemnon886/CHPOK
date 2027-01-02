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

// How a stream of libc gets its file, and loses it again.

/**
 * @file
 * How a stream gets its file, and loses it again.
 */

#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <msection.h>
#include "../file/file_internal.h"
#include "../pthread/pthread_internal.h"
#include "stream.h"

_Static_assert((FOPEN_MAX == STREAM_MAX) && (FILENAME_MAX == PATH_MAX),
               "<stdio.h> and <limits.h> have the same limits");

/**
 * @funcname __libc_stream_flags
 *
 * @description
 * Makes the flags of open() of the mode of fopen(). The first character of a
 * mode says what it does, and the others can follow in any order.
 *
 * @params
 * @table
 * @row{mode, const char *, [in] The mode.}
 * @endtable
 *
 * @return The flags, or -1 if there is no such mode.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{flags, unsigned int, The flags}
 * @row{result, int, The number to return}
 * @row{ok, bool, Whether the first character is right}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01}: If @p mode is @p r
 *   and behind it only characters of @p{+}, @p{b}, @p e and @p{x},
 *   @p{__libc_stream_flags()} shall return @p{O_RDONLY}, or @p{O_RDWR} if there
 *   is a @p{+}, with @p{O_CLOEXEC} if there is an @p{e}.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_033}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_04,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_05,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_07}
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02}: If @p mode is @p w
 *   and behind it only such characters, @p{__libc_stream_flags()} shall return
 *   @p{O_WRONLY}, or @p{O_RDWR} if there is a @p{+}, with @p{O_CREAT} and
 *   @p{O_TRUNC}, with @p{O_CLOEXEC} if there is an @p{e}, and with @p{O_EXCL}
 *   if there is an @p{x}.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_033}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_04,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_05,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_06,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_07}
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03}: If @p mode is @p a
 *   and behind it only such characters, @p{__libc_stream_flags()} shall return
 *   the same flags as for @p{w}, but with @p{O_APPEND} in place of @p{O_TRUNC}.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_033}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_04,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_05,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_06,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_07}
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_04}: If @p mode is empty,
 *   begins with another character, or has another one behind the first,
 *   @p{__libc_stream_flags()} shall return -1.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_033}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01}: If the first
 *   character of @p mode is @p{'r'}, @p{__libc_stream_flags()} shall take the
 *   flag @p{O_RDONLY}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02}: If the first
 *   character is @p{'w'}, @p{__libc_stream_flags()} shall take the flags
 *   @p{O_WRONLY}, @p{O_CREAT} and @p{O_TRUNC}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03}: If the first
 *   character is @p{'a'}, @p{__libc_stream_flags()} shall take the flags
 *   @p{O_WRONLY}, @p{O_CREAT} and @p{O_APPEND}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_04}: If and only if
 *   @p strchr() finds a @p{'+'} in @p{mode}, @p{__libc_stream_flags()} shall
 *   take @p{O_RDWR} in place of the bits of @p{O_ACCMODE}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01,
 *     HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02,
 *     HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_05}: If and only if
 *   @p strchr() finds an @p{'e'} in @p{mode}, @p{__libc_stream_flags()} shall
 *   take the flag @p{O_CLOEXEC}, too.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01,
 *     HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02,
 *     HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_06}: If and only if
 *   @p strchr() finds an @p{'x'} in @p{mode}, and the first character is not
 *   @p{'r'}, @p{__libc_stream_flags()} shall take the flag @p{O_EXCL}, too.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02,
 *     HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_07}: If the first
 *   character is @p{'r'}, @p{'w'} or @p{'a'}, and behind it @p strspn() finds
 *   only characters of @p{STREAM_MODIFIERS} up to the null byte,
 *   @p{__libc_stream_flags()} shall return the flags.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01,
 *     HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02,
 *     HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_08}: If the first
 *   character is neither @p{'r'} nor @p{'w'} nor @p{'a'}, or there is another
 *   character behind it, @p{__libc_stream_flags()} shall return -1.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_04}
 *
 * @design
 * 1. Set @p flags to @p{0U}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03}
 * 2. Set @p result to @p{-1}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_08}
 * 3. Set @p ok to @p{true}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_07}
 * 4. Depending on @p{mode[0]}:
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_08}
 *    1. Case @p{'r'}: @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_01}
 *       1. Set @p flags to @p{(unsigned int) O_RDONLY}.
 *       2. Leave the switch.
 *    2. Case @p{'w'}: @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_02}
 *       1. Set @p flags to @p{(unsigned int) O_WRONLY | (unsigned int) O_CREAT
 *          | (unsigned int) O_TRUNC}.
 *       2. Leave the switch.
 *    3. Case @p{'a'}: @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_03}
 *       1. Set @p flags to @p{(unsigned int) O_WRONLY | (unsigned int) O_CREAT
 *          | (unsigned int) O_APPEND}.
 *       2. Leave the switch.
 *    4. Otherwise (default):
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_08}
 *       1. Set @p ok to @p{false}.
 *       2. Leave the switch.
 * 5. If the result of @p strchr() with the arguments @p mode and @p{'+'} is not
 *    NULL: @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_04}
 *    1. Clear the bits @p{(unsigned int) O_ACCMODE} in @p flags.
 *    2. Set the bits @p{(unsigned int) O_RDWR} in @p flags.
 * 6. If the result of @p strchr() with the arguments @p mode and @p{'e'} is not
 *    NULL: @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_05}
 *    1. Set the bits @p{(unsigned int) O_CLOEXEC} in @p flags.
 * 7. If the result of @p strchr() with the arguments @p mode and @p{'x'} is not
 *    NULL, and @p{mode[0]} is not equal to @p{'r'}:
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_06}
 *    1. Set the bits @p{(unsigned int) O_EXCL} in @p flags.
 * 8. If @p ok is true, and @p{mode[1U + strspn(&mode[1], STREAM_MODIFIERS)]} is
 *    equal to @p{'\0'}: @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_07},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_08}
 *    1. Set @p result to @p{(int) flags}.
 * 9. Return @p result. @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_07},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_FLAGS_08}
 *
 * @calls
 * - strchr()
 * - strspn()
 */
int __libc_stream_flags(const char *mode)
{
    unsigned int flags = 0U;
    int result = -1;
    bool ok = true;

    switch (mode[0]) {
    case 'r':
        flags = (unsigned int) O_RDONLY;
        break;
    case 'w':
        flags = (unsigned int) O_WRONLY | (unsigned int) O_CREAT |
                (unsigned int) O_TRUNC;
        break;
    case 'a':
        flags = (unsigned int) O_WRONLY | (unsigned int) O_CREAT |
                (unsigned int) O_APPEND;
        break;
    default:
        ok = false;
        break;
    }
    if (strchr(mode, '+') != NULL) {
        flags &= ~(unsigned int) O_ACCMODE;
        flags |= (unsigned int) O_RDWR;
    }
    if (strchr(mode, 'e') != NULL) {
        flags |= (unsigned int) O_CLOEXEC;
    }
    if ((strchr(mode, 'x') != NULL) && (mode[0] != 'r')) {
        flags |= (unsigned int) O_EXCL;
    }
    // The characters behind the first one can be in any order.
    if (ok && (mode[1U + strspn(&mode[1], STREAM_MODIFIERS)] == '\0')) {
        result = (int) flags;
    }

    return result;
}

/**
 * @funcname __libc_stream_open
 *
 * @description
 * Opens a file for a stream that is closed.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @row{pathname, const char *, [in] The path of the file.}
 * @row{flags, int, [in] The flags of open(), from __libc_stream_flags().}
 * @endtable
 *
 * @return Whether the file is open.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{direction, const unsigned int, Whether the stream reads, writes or does
 *   both, as a flag of open()}
 * @row{fildes, const int, The descriptor, or -1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_01}: If the file can be
 *   opened, @p{__libc_stream_open()} shall open it as @p open() does with
 *   @p{flags}, a new one with the permission to read and write for everybody,
 *   and return true: then @p stream uses the new descriptor, for reading and
 *   writing as @p flags say, and is fully buffered with a buffer of its own.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_033, SRQ_LIBC_STDIO_041,
 *     SRQ_LIBC_STDIO_042}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_01,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}: If @p flags say that
 *   the stream appends and does not read, @p{__libc_stream_open()} shall let it
 *   begin at the end of the file.
 *   @traced_from{SRQ_LIBC_STDIO_044}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_03}
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_03}: If @p flags say that
 *   it does not append, or that it also reads, @p{__libc_stream_open()} shall
 *   let it begin at the start of the file.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_044}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_04}
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_04}: If the file cannot be
 *   opened, @p{__libc_stream_open()} shall leave @p stream closed and the error
 *   number of @p open() in @p{errno}, and return false.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_033, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_01,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_01}:
 *   @p{__libc_stream_open()} shall call @p open() once with @p{pathname},
 *   @p flags and @p{STREAM_PERMISSIONS}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_01,
 *     HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_04}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}: If @p open() returns
 *   no negative number, @p{__libc_stream_open()} shall set @p operations of
 *   @p stream to @p{__libc_file_operations}, @p fildes to the result, @p mode
 *   to @p{_IOFBF}, @p buffer to its @p{own}, @p size to @p{BUFSIZ}, @p readable
 *   to whether the access mode in @p flags is not @p{O_WRONLY}, @p writable to
 *   whether it is not @p{O_RDONLY}, and @p appends to whether @p flags have
 *   @p{O_APPEND}, and return true.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_01}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_03}: If @p appends is then
 *   true and @p readable false, @p{__libc_stream_open()} shall call @p lseek()
 *   once with the descriptor, 0 and @p{SEEK_END}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_04}: If @p appends is false
 *   or @p readable true, @p{__libc_stream_open()} shall not call @p{lseek()}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_03}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_05}: If @p open() returns a
 *   negative number, @p{__libc_stream_open()} shall return false without
 *   writing to @p stream.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_04}
 *
 * @design
 * 1. Set @p direction to @p{(unsigned int) flags & (unsigned int) O_ACCMODE}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 * 2. Call @p open() with the arguments @p{pathname}, @p flags and
 *    @p{STREAM_PERMISSIONS}, and store the result in @p fildes.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_01}
 * 3. If @p fildes is greater than or equal to @p{0}:
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_03},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_04},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_05}
 *    1. Set @p{stream->operations} to the address of
 *       @p{__libc_file_operations}.
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 *    2. Set @p{stream->fildes} to @p fildes.
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 *    3. Set @p{stream->mode} to @p{_IOFBF}.
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 *    4. Set @p{stream->buffer} to @p{stream->own}.
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 *    5. Set @p{stream->size} to @p{BUFSIZ}.
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 *    6. Set @p{stream->readable} to @p{direction != (unsigned int) O_WRONLY}.
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 *    7. Set @p{stream->writable} to @p{direction != (unsigned int) O_RDONLY}.
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 *    8. Set @p{stream->appends} to
 *       @p{((unsigned int) flags & (unsigned int) O_APPEND) != 0U}.
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02}
 *    9. If @p{stream->appends} is true and @p{stream->readable} is false:
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_03},
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_04}
 *       1. Call @p lseek() with the arguments @p{fildes}, @p 0 and
 *          @p{SEEK_END}, and discard the result.
 * 4. Return whether @p fildes is greater than or equal to @p{0}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_02},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_OPEN_05}
 *
 * @calls
 * - open()
 * - lseek()
 */
bool __libc_stream_open(FILE *stream, const char *pathname, int flags)
{
    const unsigned int direction = (unsigned int) flags &
                                   (unsigned int) O_ACCMODE;
    const int fildes = open(pathname, flags, STREAM_PERMISSIONS);

    if (fildes >= 0) {
        stream->operations = &__libc_file_operations;
        stream->fildes = fildes;
        stream->mode = _IOFBF;
        stream->buffer = stream->own;
        stream->size = BUFSIZ;
        stream->readable = direction != (unsigned int) O_WRONLY;
        stream->writable = direction != (unsigned int) O_RDONLY;
        stream->appends = ((unsigned int) flags & (unsigned int) O_APPEND) !=
                          0U;
        if (stream->appends && !stream->readable) {
            // It begins where its first byte goes to.
            (void) lseek(fildes, 0, SEEK_END);
        }
    }

    return fildes >= 0;
}

/**
 * @funcname __libc_stream_close
 *
 * @description
 * Closes a stream: writes what its buffer holds, closes the descriptor, and
 * leaves the stream as if it had never been open. What it has read ahead is
 * dropped: the offset is gone with the descriptor, so nobody can miss it. An
 * array of the application as the buffer is not used any more.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream; the caller is in its critical
 *   section.}
 * @endtable
 *
 * @return Whether all bytes are written and the descriptor is closed. The
 *         stream is closed in any case.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{lost, const size_t, How many bytes could not be written}
 * @row{closed, const int, Whether the descriptor could be closed: 0 or -1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_01}: If the file or the
 *   console takes the bytes in the buffer of @p{stream}, and its descriptor is
 *   open, @p{__libc_stream_close()} shall write them, close the descriptor and
 *   return true.
 *   @traced_from{SRQ_LIBC_STDIO_033, SRQ_LIBC_STDIO_034}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_01,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_02}
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_02}: If the bytes cannot
 *   all be written, or the descriptor is not open, @p{__libc_stream_close()}
 *   shall return false with the error number in @p errno.
 *   @traced_from{SRQ_LIBC_STDIO_034, SRQ_LIBC_STDIO_045, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_01,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_03}
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_03}: In both cases,
 *   @p{__libc_stream_close()} shall leave @p stream without a descriptor, open
 *   neither for reading nor for writing, with an empty buffer and clear
 *   indicators.
 *   @traced_from{SRQ_LIBC_STDIO_033, SRQ_LIBC_STDIO_034}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_01}:
 *   @p{__libc_stream_close()} shall call @p{__libc_stream_flush()} once with
 *   @p{stream}, then @p{__libc_file_close()} once with its @p{fildes}, and
 *   @p{__libc_result()} once with the result of this.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_01,
 *     HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_02}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_02}: If
 *   @p{__libc_stream_flush()} and @p{__libc_result()} return 0,
 *   @p{__libc_stream_close()} shall return true.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_01}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_03}: If
 *   @p{__libc_stream_flush()} returns more than 0, or @p{__libc_result()}
 *   another number than 0, @p{__libc_stream_close()} shall return false.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_02}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_04}: After these calls,
 *   @p{__libc_stream_close()} shall set @p fildes of @p stream to -1, @p unread
 *   to 0, and @p{readable}, @p{writable}, @p{appends}, @p error and @p at_end
 *   to false.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_03}
 *
 * @design
 * 1. Call @p{__libc_stream_flush()} with the argument @p{stream}, and store the
 *    result in @p lost. @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_01}
 * 2. Set @p closed to @p{__libc_result(__libc_file_close(stream->fildes))}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_01}
 * 3. Set @p{stream->fildes} to @p{-1}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_04}
 * 4. Set @p{stream->unread} to @p{0U}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_04}
 * 5. Set @p{stream->readable} to @p{false}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_04}
 * 6. Set @p{stream->writable} to @p{false}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_04}
 * 7. Set @p{stream->appends} to @p{false}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_04}
 * 8. Set @p{stream->error} to @p{false}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_04}
 * 9. Set @p{stream->at_end} to @p{false}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_04}
 * 10. Return whether @p lost is equal to @p{0U} and @p closed is equal to
 *     @p{0}. @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_02},
 *     @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_CLOSE_03}
 *
 * @calls
 * - `__libc_stream_flush()`
 * - `__libc_result()`
 * - `__libc_file_close()`
 */
bool __libc_stream_close(FILE *stream)
{
    const size_t lost = __libc_stream_flush(stream);
    const int closed = __libc_result(__libc_file_close(stream->fildes));

    stream->fildes = -1;
    stream->unread = 0U;
    stream->readable = false;
    stream->writable = false;
    stream->appends = false;
    stream->error = false;
    stream->at_end = false;

    return (lost == 0U) && (closed == 0);
}

/**
 * @funcname __libc_stream_take
 *
 * @description
 * Takes a stream that is not used for fopen(). The first call prepares the
 * critical sections of all streams: fflush() can look at them from then on.
 *
 * @return The stream, which is closed, or NULL if all are used.
 *
 * @globals
 * @table
 * @row{__libc_streams_section, msection_t, The critical section of the streams
 *   of fopen()}
 * @row{__libc_streams, FILE *, The streams of fopen(), or NULL before its first
 *   call}
 * @endtable
 *
 * @locals
 * @table
 * @row{streams, static FILE[], The streams}
 * @row{found, FILE *, The one that is taken, or NULL}
 * @row{i, int, The number of a stream}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_01}: If fewer than 13
 *   streams are taken, @p{__libc_stream_take()} shall return one that is not,
 *   which no other call gets before it is given back.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_043}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_01,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_02,
 *     LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_04}
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_02}: If 13 streams are
 *   taken, @p{__libc_stream_take()} shall return NULL.
 *   @traced_from{SRQ_LIBC_STDIO_032, SRQ_LIBC_STDIO_043}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_01}: If @p{__libc_streams}
 *   is NULL, @p{__libc_stream_take()} shall call @p msection_init() once with
 *   the @p lock of each of the @p{STREAMS_OPENED} elements of @p{streams}, set
 *   their @p fildes to -1, and then set @p{__libc_streams} to @p{streams}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_01}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_02}: If @p is_used of an
 *   element of @p streams is false, @p{__libc_stream_take()} shall set that of
 *   the first such element to true and return the address of the element.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_01}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_03}: If @p is_used of all
 *   elements is true, @p{__libc_stream_take()} shall return NULL.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_02}
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_04}:
 *   @p{__libc_stream_take()} shall do all this in the critical section
 *   @p{__libc_streams_section}.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_01}
 *
 * @design
 * 1. Set @p found to @p NULL.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_03}
 * 2. Call @p msection_enter() with the argument @p{&__libc_streams_section}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_04}
 * 3. If @p{__libc_streams} is NULL:
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_01}
 *    1. Set @p i to @p 0; then while @p i is less than @p{STREAMS_OPENED},
 *       repeat (after each pass: increment @p i):
 *       1. Call @p msection_init() with the argument @p{&streams[i].lock}.
 *       2. Set @p{streams[i].fildes} to @p{-1}.
 *    2. Set @p{__libc_streams} to @p streams.
 * 4. Set @p i to @p 0; then while @p i is less than @p{STREAMS_OPENED} and
 *    @p found is NULL, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_02},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_03}
 *    1. If @p{streams[i].is_used} is false:
 *       @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_02}
 *       1. Set @p{streams[i].is_used} to @p{true}.
 *       2. Set @p found to the address of @p{streams[i]}.
 * 5. Call @p msection_leave() with the argument @p{&__libc_streams_section}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_04}
 * 6. Return @p found. @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_02},
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_TAKE_03}
 *
 * @calls
 * - msection_enter()
 * - msection_init()
 * - msection_leave()
 */
FILE *__libc_stream_take(void)
{
    static FILE streams[STREAMS_OPENED];
    FILE *found = NULL;

    msection_enter(&__libc_streams_section);
    if (__libc_streams == NULL) {
        for (int i = 0; i < STREAMS_OPENED; i++) {
            msection_init(&streams[i].lock);
            streams[i].fildes = -1;
        }
        __libc_streams = streams;
    }
    for (int i = 0; (i < STREAMS_OPENED) && (found == NULL); i++) {
        if (!streams[i].is_used) {
            streams[i].is_used = true;
            found = &streams[i];
        }
    }
    msection_leave(&__libc_streams_section);

    return found;
}

/**
 * @funcname __libc_stream_give_back
 *
 * @description
 * Gives a closed stream back, so that fopen() can use it again. For a standard
 * stream, this has no effect.
 *
 * @params
 * @table
 * @row{stream, FILE *, [in,out] The stream, which is closed.}
 * @endtable
 *
 * @globals
 * @table
 * @row{__libc_streams_section, msection_t, The critical section of the streams
 *   of fopen()}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_GIVE_BACK_01}:
 *   @p{__libc_stream_give_back()} shall let @p{__libc_stream_take()} give
 *   @p stream again.
 *   @traced_from{SRQ_LIBC_STDIO_034, SRQ_LIBC_STDIO_043}
 *   @traces_to{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_GIVE_BACK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_GIVE_BACK_01}: In the critical
 *   section @p{__libc_streams_section}, @p{__libc_stream_give_back()} shall set
 *   @p is_used of @p stream to false.
 *   @traced_from{HLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_GIVE_BACK_01}
 *
 * @design
 * 1. Call @p msection_enter() with the argument @p{&__libc_streams_section}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_GIVE_BACK_01}
 * 2. Set @p{stream->is_used} to @p{false}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_GIVE_BACK_01}
 * 3. Call @p msection_leave() with the argument @p{&__libc_streams_section}.
 *    @llrref{LLRQ_LIBC_STREAM_OPEN___LIBC_STREAM_GIVE_BACK_01}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
void __libc_stream_give_back(FILE *stream)
{
    msection_enter(&__libc_streams_section);
    stream->is_used = false;
    msection_leave(&__libc_streams_section);
}
