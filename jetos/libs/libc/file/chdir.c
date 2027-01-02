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

// The working directory: chdir() and getcwd() of libc.

/**
 * @file
 * The working directory: chdir() and getcwd().
 */

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/*
	Its path, as in __libc_path_t: at first, the root directory. Who changes
	it is in both critical sections, so who reads it needs only one of them.
*/
static char directory[PATH_MAX];

/**
 * @funcname __libc_directory_copy
 *
 * @description
 * Stores the path of the working directory, from which a relative path begins.
 *
 * @params
 * @table
 * @row{path, char[], [out] An array of PATH_MAX characters for the path. That
 *   of the root directory is empty.}
 * @endtable
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @row{directory, char[], The path of the working directory}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CHDIR___LIBC_DIRECTORY_COPY_01}:
 *   @p{__libc_directory_copy()} shall store the path of the working directory
 *   at @p{path}: an empty string for the root directory.
 *   @traced_from{SRQ_LIBC_FILE_023, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_COPY_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_COPY_01}:
 *   @p{__libc_directory_copy()} shall copy the string @p directory to @p path
 *   in the critical section @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_CHDIR___LIBC_DIRECTORY_COPY_01}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_COPY_01}
 * 2. Call @p strcpy() with the arguments @p path and @p{directory}, and discard
 *    the result. @llrref{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_COPY_01}
 * 3. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_COPY_01}
 *
 * @calls
 * - msection_enter()
 * - strcpy()
 * - msection_leave()
 */
void __libc_directory_copy(char path[PATH_MAX])
{
    msection_enter(&__libc_thread_section);
    (void) strcpy(path, directory);
    msection_leave(&__libc_thread_section);
}

/**
 * @funcname __libc_directory_is_in
 *
 * @description
 * Tells whether a directory is the working directory, or one of those in which
 * it is. Such a directory is in use. Called in the critical section
 * __libc_change_section, in which chdir() sets the working directory.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The absolute path of the directory, as in
 *   __libc_path_t.}
 * @endtable
 *
 * @return Whether the working directory is in it.
 *
 * @globals
 * @table
 * @row{directory, char[], The path of the working directory}
 * @endtable
 *
 * @locals
 * @table
 * @row{length, const size_t, The length of the path}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_01}: If @p path is that of
 *   the working directory, or of a directory in which it is,
 *   @p{__libc_directory_is_in()} shall return true.
 *   @traced_from{SRQ_LIBC_FILE_018, SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_01}
 * - @hlrid{HLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_02}: For any other path,
 *   @p{__libc_directory_is_in()} shall return false.
 *   @traced_from{SRQ_LIBC_FILE_018, SRQ_LIBC_FILE_022}
 *   @traces_to{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_02,
 *     LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_01}: If @p directory begins
 *   with @p{path}, and the next character of @p directory is a NUL or a slash,
 *   @p{__libc_directory_is_in()} shall return true.
 *   @traced_from{HLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_01}
 * - @llrid{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_02}: If @p directory does not
 *   begin with @p{path}, @p{__libc_directory_is_in()} shall return false.
 *   @traced_from{HLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_02}
 * - @llrid{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_03}: If @p directory begins
 *   with @p{path}, and the next character of @p directory is neither a NUL nor
 *   a slash, @p{__libc_directory_is_in()} shall return false.
 *   @traced_from{HLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_02}
 *
 * @design
 * 1. Set @p length to @p{strlen(path)}.
 *    @llrref{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_01},
 *    @llrref{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_02},
 *    @llrref{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_03}
 * 2. Return whether @p{strncmp(directory, path, length)} is equal to @p{0}, and
 *    @p{directory[length]} is equal to @p{'\0'} or equal to @p{'/'}.
 *    @llrref{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_01},
 *    @llrref{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_02},
 *    @llrref{LLRQ_LIBC_CHDIR___LIBC_DIRECTORY_IS_IN_03}
 *
 * @calls
 * - strlen()
 * - strncmp()
 */
bool __libc_directory_is_in(const char *path)
{
    const size_t length = strlen(path);

    return (strncmp(directory, path, length) == 0) &&
           ((directory[length] == '\0') || (directory[length] == '/'));
}

/**
 * @funcname chdir
 *
 * @description
 * Sets the working directory of the partition (POSIX), from which each path
 * begins that doesn't begin with a slash. At the start, it is the root
 * directory. All threads have the same one. It is kept as a path: if the
 * partition that may write to a volume gives a directory of the path another
 * name, other partitions don't find it any more. The partition itself can
 * neither rename nor remove it.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path of the directory.}
 * @endtable
 *
 * @return 0, or -1 with the error number in errno.
 *
 * @globals
 * @table
 * @row{__libc_change_section, msection_t, The critical section of what changes
 *   the volumes, and of the working directory}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @row{directory, char[], The path of the working directory}
 * @endtable
 *
 * @locals
 * @table
 * @row{place, __libc_path_t, Where the path leads to}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CHDIR_CHDIR_01}: If @p path leads to a directory in which
 *   the partition may search for names, @p chdir() shall make it the working
 *   directory and return 0.
 *   @traced_from{SRQ_LIBC_FILE_023}
 *   @traces_to{LLRQ_LIBC_CHDIR_CHDIR_01, LLRQ_LIBC_CHDIR_CHDIR_04}
 * - @hlrid{HLRQ_LIBC_CHDIR_CHDIR_02}: If it leads to something else, @p chdir()
 *   shall set @p errno to @p{ENOTDIR}, leave the working directory as it is and
 *   return -1.
 *   @traced_from{SRQ_LIBC_FILE_023, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CHDIR_CHDIR_03}
 * - @hlrid{HLRQ_LIBC_CHDIR_CHDIR_03}: If the partition may not search for names
 *   in the directory, @p chdir() shall set @p errno to @p{EACCES}, leave the
 *   working directory as it is and return -1.
 *   @traced_from{SRQ_LIBC_FILE_023, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CHDIR_CHDIR_03}
 * - @hlrid{HLRQ_LIBC_CHDIR_CHDIR_04}: If the path leads nowhere, @p chdir()
 *   shall set @p errno to the error number for the path, leave the working
 *   directory as it is and return -1.
 *   @traced_from{SRQ_LIBC_FILE_023, SRQ_LIBC_FILE_030, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CHDIR_CHDIR_02, LLRQ_LIBC_CHDIR_CHDIR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CHDIR_CHDIR_01}: If @p{__libc_path_resolve()} and
 *   @p{__libc_path_enter()} return 0 for @p{path}, @p chdir() shall copy the
 *   resolved path to @p directory in the critical section
 *   @p{__libc_thread_section}, and return the result of @p{__libc_result()} for
 *   0.
 *   @traced_from{HLRQ_LIBC_CHDIR_CHDIR_01}
 * - @llrid{LLRQ_LIBC_CHDIR_CHDIR_02}: If @p{__libc_path_resolve()} does not
 *   return 0, @p chdir() shall return the result of @p{__libc_result()} for its
 *   result without writing.
 *   @traced_from{HLRQ_LIBC_CHDIR_CHDIR_04}
 * - @llrid{LLRQ_LIBC_CHDIR_CHDIR_03}: If @p{__libc_path_resolve()} returns 0,
 *   and @p{__libc_path_enter()} does not, @p chdir() shall return the result of
 *   @p{__libc_result()} for its result without writing.
 *   @traced_from{HLRQ_LIBC_CHDIR_CHDIR_02, HLRQ_LIBC_CHDIR_CHDIR_03,
 *     HLRQ_LIBC_CHDIR_CHDIR_04}
 * - @llrid{LLRQ_LIBC_CHDIR_CHDIR_04}: @p chdir() shall resolve the path, and
 *   set the working directory, in the critical section
 *   @p{__libc_change_section}.
 *   @traced_from{HLRQ_LIBC_CHDIR_CHDIR_01}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{__libc_change_section}.
 *    @llrref{LLRQ_LIBC_CHDIR_CHDIR_04}
 * 2. Call @p{__libc_path_resolve()} with the arguments @p path and the address
 *    of @p place, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_CHDIR_CHDIR_01}, @llrref{LLRQ_LIBC_CHDIR_CHDIR_02}
 * 3. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_CHDIR_CHDIR_01},
 *    @llrref{LLRQ_LIBC_CHDIR_CHDIR_03}
 *    1. Set @p error to @p{__libc_path_enter(&place)}.
 * 4. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_CHDIR_CHDIR_01}
 *    1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    2. Call @p strcpy() with the arguments @p directory and @p{place.path},
 *       and discard the result.
 *    3. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 * 5. Call @p msection_leave() with the address of @p{__libc_change_section}.
 *    @llrref{LLRQ_LIBC_CHDIR_CHDIR_04}
 * 6. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_CHDIR_CHDIR_01},
 *    @llrref{LLRQ_LIBC_CHDIR_CHDIR_02}, @llrref{LLRQ_LIBC_CHDIR_CHDIR_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_path_resolve()`
 * - `__libc_path_enter()`
 * - strcpy()
 * - msection_leave()
 * - `__libc_result()`
 */
int chdir(const char *path)
{
    __libc_path_t place;
    int error;

    // Nobody removes the directory or gives it another name meanwhile.
    msection_enter(&__libc_change_section);
    error = __libc_path_resolve(path, &place);
    if (error == 0) {
        error = __libc_path_enter(&place);
    }
    if (error == 0) {
        msection_enter(&__libc_thread_section);
        (void) strcpy(directory, place.path);
        msection_leave(&__libc_thread_section);
    }
    msection_leave(&__libc_change_section);

    return __libc_result(error);
}

/**
 * @funcname getcwd
 *
 * @description
 * Gives the absolute path of the working directory (POSIX), without dots and
 * needless slashes.
 *
 * @params
 * @table
 * @row{buf, char *, [out] The array for the path.}
 * @row{size, size_t, [in] How many bytes it has.}
 * @endtable
 *
 * @return buf, or NULL with the error number in errno.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they share}
 * @row{directory, char[], The path of the working directory}
 * @endtable
 *
 * @locals
 * @table
 * @row{path, const char *, The path}
 * @row{result, char *, The address to return}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CHDIR_GETCWD_01}: If the array has room for the path of
 *   the working directory and a NUL, @p getcwd() shall store both at @p buf and
 *   return @p{buf}.
 *   @traced_from{SRQ_LIBC_FILE_024}
 *   @traces_to{LLRQ_LIBC_CHDIR_GETCWD_01, LLRQ_LIBC_CHDIR_GETCWD_02}
 * - @hlrid{HLRQ_LIBC_CHDIR_GETCWD_02}: If @p buf is NULL or @p size is 0,
 *   @p getcwd() shall set @p errno to @p{EINVAL} and return NULL.
 *   @traced_from{SRQ_LIBC_FILE_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CHDIR_GETCWD_03}
 * - @hlrid{HLRQ_LIBC_CHDIR_GETCWD_03}: If the array is too small, @p getcwd()
 *   shall set @p errno to @p{ERANGE} and return NULL.
 *   @traced_from{SRQ_LIBC_FILE_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CHDIR_GETCWD_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CHDIR_GETCWD_01}: If @p buf is not NULL, and the length of
 *   the path is less than @p{size}, @p getcwd() shall copy the path to @p buf
 *   in the critical section @p{__libc_thread_section} and return @p{buf}.
 *   @traced_from{HLRQ_LIBC_CHDIR_GETCWD_01}
 * - @llrid{LLRQ_LIBC_CHDIR_GETCWD_02}: The path shall be @p{directory}, or a
 *   slash if @p directory is empty.
 *   @traced_from{HLRQ_LIBC_CHDIR_GETCWD_01}
 * - @llrid{LLRQ_LIBC_CHDIR_GETCWD_03}: If @p buf is NULL or @p size is 0,
 *   @p getcwd() shall call @p{__libc_result()} with @p EINVAL and return NULL.
 *   @traced_from{HLRQ_LIBC_CHDIR_GETCWD_02}
 * - @llrid{LLRQ_LIBC_CHDIR_GETCWD_04}: If @p buf is not NULL, @p size is not 0,
 *   and the length of the path is not less than @p{size}, @p getcwd() shall
 *   call @p{__libc_result()} with @p ERANGE and return NULL.
 *   @traced_from{HLRQ_LIBC_CHDIR_GETCWD_03}
 *
 * @design
 * 1. Set @p path to @p directory. @llrref{LLRQ_LIBC_CHDIR_GETCWD_02}
 * 2. Set @p result to @p NULL. @llrref{LLRQ_LIBC_CHDIR_GETCWD_03},
 *    @llrref{LLRQ_LIBC_CHDIR_GETCWD_04}
 * 3. Set @p error to @p 0. @llrref{LLRQ_LIBC_CHDIR_GETCWD_01}
 * 4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_CHDIR_GETCWD_01}
 * 5. If @p{path[0]} is equal to @p{'\0'}: @llrref{LLRQ_LIBC_CHDIR_GETCWD_02}
 *    1. Set @p path to @p{"/"}.
 * 6. If @p buf is NULL or @p size is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_CHDIR_GETCWD_03}
 *    1. Set @p error to @p{EINVAL}.
 * 7. Otherwise, if @p{strlen(path)} is greater than or equal to @p{size}:
 *    @llrref{LLRQ_LIBC_CHDIR_GETCWD_04}
 *    1. Set @p error to @p{ERANGE}.
 * 8. Otherwise: @llrref{LLRQ_LIBC_CHDIR_GETCWD_01}
 *    1. Set @p result to @p{strcpy(buf, path)}.
 * 9. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_CHDIR_GETCWD_01}
 * 10. Call @p{__libc_result()} with the argument @p{error}, and discard the
 *     result. @llrref{LLRQ_LIBC_CHDIR_GETCWD_03},
 *     @llrref{LLRQ_LIBC_CHDIR_GETCWD_04}
 * 11. Return @p result. @llrref{LLRQ_LIBC_CHDIR_GETCWD_01},
 *     @llrref{LLRQ_LIBC_CHDIR_GETCWD_03}, @llrref{LLRQ_LIBC_CHDIR_GETCWD_04}
 *
 * @calls
 * - msection_enter()
 * - strlen()
 * - strcpy()
 * - msection_leave()
 * - `__libc_result()`
 */
char *getcwd(char *buf, size_t size)
{
    const char *path = directory;
    char *result = NULL;
    int error = 0;

    msection_enter(&__libc_thread_section);
    if (path[0] == '\0') {
        path = "/";
    }
    if ((buf == NULL) || (size == 0U)) {
        error = EINVAL;
    } else if (strlen(path) >= size) {
        error = ERANGE;
    } else {
        result = strcpy(buf, path);
    }
    msection_leave(&__libc_thread_section);
    (void) __libc_result(error);

    return result;
}
