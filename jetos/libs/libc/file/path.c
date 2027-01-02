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

// How a path leads to a file.

/**
 * @file
 * How a path leads to a file.
 */

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <core/syscall.h>
#include "file_internal.h"

_Static_assert(((unsigned int) NAME_MAX == JET_FILE_NAME_MAX) &&
                   ((unsigned int) PATH_MAX <= (JET_FILE_PATH_MAX + 1U)),
               "the kernel takes the names and the paths of the library");

/**
 * @funcname __libc_path_enter
 *
 * @description
 * Tells whether a path leads to a directory in which the partition may search
 * for names: then it can be the working directory, and a path can go on from
 * it.
 *
 * @params
 * @table
 * @row{place, __libc_path_t *, [in,out] Where the path leads to. The search
 *   notes the volume in it.}
 * @endtable
 *
 * @return 0; ENOTDIR if it is none; EACCES if the partition may not search in
 *         it; an error number of __libc_path_find().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{status, struct stat, What is there}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_ENTER_01}: If the path leads to a
 *   directory in which the partition may search, @p{__libc_path_enter()} shall
 *   return 0.
 *   @traced_from{SRQ_LIBC_FILE_023, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_01}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_ENTER_02}: If it leads to something else,
 *   @p{__libc_path_enter()} shall return @p{ENOTDIR}.
 *   @traced_from{SRQ_LIBC_FILE_023, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_02}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_ENTER_03}: If it leads to a directory in
 *   which the partition may not search, @p{__libc_path_enter()} shall return
 *   @p{EACCES}.
 *   @traced_from{SRQ_LIBC_FILE_023, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_03}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_ENTER_04}: If there is nothing, or
 *   nothing can be found, @p{__libc_path_enter()} shall return the error number
 *   for it.
 *   @traced_from{SRQ_LIBC_FILE_023, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_01}: If @p{__libc_path_find()}
 *   returns 0 for @p{place}, and the mode that it stores is that of a directory
 *   and has @p{S_IXUSR}, @p{__libc_path_enter()} shall return 0.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_ENTER_01}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_02}: If @p{__libc_path_find()}
 *   returns 0, and the mode is not that of a directory, @p{__libc_path_enter()}
 *   shall return @p{ENOTDIR}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_ENTER_02}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_03}: If @p{__libc_path_find()}
 *   returns 0, and the mode is that of a directory and has not @p{S_IXUSR},
 *   @p{__libc_path_enter()} shall return @p{EACCES}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_ENTER_03}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_04}: If @p{__libc_path_find()} does
 *   not return 0, @p{__libc_path_enter()} shall return its result.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_ENTER_04}
 *
 * @design
 * 1. Call @p{__libc_path_find()} with the arguments @p place and the address of
 *    @p status, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_02},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_03},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_04}
 * 2. If @p error is equal to @p 0:
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_02},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_03}
 *    1. If @p{S_ISDIR(status.st_mode)} is false:
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_02}
 *       1. Set @p error to @p{ENOTDIR}.
 *    2. Otherwise, if @p{(status.st_mode & S_IXUSR)} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_03}
 *       1. Set @p error to @p{EACCES}.
 * 3. Return @p error. @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_02},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_03},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ENTER_04}
 *
 * @calls
 * - `__libc_path_find()`
 */
int __libc_path_enter(__libc_path_t *place)
{
    struct stat status;
    int error = __libc_path_find(place, &status);

    if (error != 0) {
        // There is nothing.
    } else if (!S_ISDIR(status.st_mode)) {
        error = ENOTDIR;
    } else if ((status.st_mode & S_IXUSR) == 0U) {
        error = EACCES;
    } else {
        // The path can lead through it.
    }

    return error;
}

/**
 * @funcname add_name
 *
 * @description
 * Adds a name to an absolute path, behind a slash.
 *
 * @params
 * @table
 * @row{path, char[], [in,out] The path, in an array of PATH_MAX characters.}
 * @row{name, const char *, [in] The name, which needs no NUL.}
 * @row{length, size_t, [in] How many bytes the name has.}
 * @endtable
 *
 * @return 0, or ENAMETOOLONG if the name or the path would be too long.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{end, const size_t, The length of the path before}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PATH_ADD_NAME_01}: If @p length is at most 63, and the
 *   path has at most 1023 bytes with the slash and the name, @p add_name()
 *   shall add both to @p path and return 0.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_ADD_NAME_01}
 * - @hlrid{HLRQ_LIBC_PATH_ADD_NAME_02}: If the name or the path is longer,
 *   @p add_name() shall return @p{ENAMETOOLONG} and leave the path as it is.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_ADD_NAME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PATH_ADD_NAME_01}: If @p length is not greater than
 *   @p{NAME_MAX}, and the length of @p path plus @p length plus 1 is less than
 *   @p{PATH_MAX}, @p add_name() shall append a slash, the first @p length bytes
 *   of @p name and a NUL to @p{path}, and return 0.
 *   @traced_from{HLRQ_LIBC_PATH_ADD_NAME_01}
 * - @llrid{LLRQ_LIBC_PATH_ADD_NAME_02}: If @p length is greater than
 *   @p{NAME_MAX}, or the length of @p path plus @p length plus 1 is not less
 *   than @p{PATH_MAX}, @p add_name() shall return @p{ENAMETOOLONG} without
 *   writing.
 *   @traced_from{HLRQ_LIBC_PATH_ADD_NAME_02}
 *
 * @design
 * 1. Set @p end to @p{strlen(path)}. @llrref{LLRQ_LIBC_PATH_ADD_NAME_01},
 *    @llrref{LLRQ_LIBC_PATH_ADD_NAME_02}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_PATH_ADD_NAME_01}
 * 3. If @p length is greater than @p{(size_t) NAME_MAX}, or
 *    @p{(end + length + 1U)} is greater than or equal to @p{(size_t) PATH_MAX}:
 *    @llrref{LLRQ_LIBC_PATH_ADD_NAME_02}
 *    1. Set @p error to @p{ENAMETOOLONG}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_PATH_ADD_NAME_01}
 *    1. Set @p{path[end]} to @p{'/'}.
 *    2. Call @p memcpy() with the arguments the address of @p{path[end + 1U]},
 *       @p name and @p{length}, and discard the result.
 *    3. Set @p{path[end + 1U + length]} to @p{'\0'}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_PATH_ADD_NAME_01},
 *    @llrref{LLRQ_LIBC_PATH_ADD_NAME_02}
 *
 * @calls
 * - strlen()
 * - memcpy()
 */
static int add_name(char path[PATH_MAX], const char *name, size_t length)
{
    const size_t end = strlen(path);
    int error = 0;

    if ((length > (size_t) NAME_MAX) ||
        ((end + length + 1U) >= (size_t) PATH_MAX)) {
        error = ENAMETOOLONG;
    } else {
        path[end] = '/';
        (void) memcpy(&path[end + 1U], name, length);
        path[end + 1U + length] = '\0';
    }

    return error;
}

/**
 * @funcname remove_name
 *
 * @description
 * Takes the last name away from an absolute path. The parent of the root
 * directory is the root directory.
 *
 * @params
 * @table
 * @row{path, char[], [in,out] The path. That of the root directory is empty.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{slash, char *, Where the last name begins, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PATH_REMOVE_NAME_01}: If @p path has names,
 *   @p remove_name() shall remove the last one and the slash before it.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_REMOVE_NAME_01}
 * - @hlrid{HLRQ_LIBC_PATH_REMOVE_NAME_02}: If @p path is that of the root
 *   directory, @p remove_name() shall leave it as it is.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_REMOVE_NAME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PATH_REMOVE_NAME_01}: If @p strrchr() finds a slash in
 *   @p{path}, @p remove_name() shall replace it by a NUL.
 *   @traced_from{HLRQ_LIBC_PATH_REMOVE_NAME_01}
 * - @llrid{LLRQ_LIBC_PATH_REMOVE_NAME_02}: If @p strrchr() finds no slash,
 *   @p remove_name() shall not write.
 *   @traced_from{HLRQ_LIBC_PATH_REMOVE_NAME_02}
 *
 * @design
 * 1. Set @p slash to @p{strrchr(path, '/')}.
 *    @llrref{LLRQ_LIBC_PATH_REMOVE_NAME_01},
 *    @llrref{LLRQ_LIBC_PATH_REMOVE_NAME_02}
 * 2. If @p slash is not NULL: @llrref{LLRQ_LIBC_PATH_REMOVE_NAME_01},
 *    @llrref{LLRQ_LIBC_PATH_REMOVE_NAME_02}
 *    1. Set @p{*slash} to @p{'\0'}. @llrref{LLRQ_LIBC_PATH_REMOVE_NAME_01}
 *
 * @calls
 * - strrchr()
 */
static void remove_name(char path[PATH_MAX])
{
    char *slash = strrchr(path, '/');

    if (slash != NULL) {
        *slash = '\0';
    }
}

/**
 * @funcname take_step
 *
 * @description
 * Follows one name of a path: goes on from where the names before it have led
 * to. The names one dot and two dots need a directory that is there. Any other
 * name is only added: whether there is such a file is found out later.
 *
 * @params
 * @table
 * @row{place, __libc_path_t *, [in,out] Where the path leads to up to now.}
 * @row{name, const char *, [in] The name, which needs no NUL.}
 * @row{length, size_t, [in] How many bytes it has: 0 if the path has ended,
 *   perhaps with slashes.}
 * @endtable
 *
 * @return 0, or the error number of __libc_path_enter() or add_name().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PATH_TAKE_STEP_01}: For a name that is one dot, behind a
 *   directory in which the partition may search, @p take_step() shall stay
 *   there, note that the path ends with a dot and return 0.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_TAKE_STEP_01}
 * - @hlrid{HLRQ_LIBC_PATH_TAKE_STEP_02}: For a name that is two dots, behind
 *   such a directory, @p take_step() shall go to the parent of the directory,
 *   note that the path ends with two dots and return 0.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_TAKE_STEP_02}
 * - @hlrid{HLRQ_LIBC_PATH_TAKE_STEP_03}: For one or two dots behind anything
 *   else, @p take_step() shall return the error number for it.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_TAKE_STEP_01, LLRQ_LIBC_PATH_TAKE_STEP_02}
 * - @hlrid{HLRQ_LIBC_PATH_TAKE_STEP_04}: For any other name that is not too
 *   long, @p take_step() shall go on to it, note that the path ends with a name
 *   and return 0.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_TAKE_STEP_03}
 * - @hlrid{HLRQ_LIBC_PATH_TAKE_STEP_05}: For a name that is too long, or that
 *   makes the path too long, @p take_step() shall return @p{ENAMETOOLONG}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_TAKE_STEP_03}
 * - @hlrid{HLRQ_LIBC_PATH_TAKE_STEP_06}: If the path ends with slashes behind a
 *   name, @p take_step() shall note that it has to be a directory, and return
 *   0.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_TAKE_STEP_04}
 * - @hlrid{HLRQ_LIBC_PATH_TAKE_STEP_07}: If the path ends with slashes behind
 *   dots, or is only a slash, @p take_step() shall change nothing and return 0.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH_TAKE_STEP_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PATH_TAKE_STEP_01}: If the first @p length characters of
 *   @p name are one dot, @p take_step() shall set @p end at @p place to
 *   @p{PATH_ENDS_DOT} and return the result of @p{__libc_path_enter()} for
 *   @p{place}.
 *   @traced_from{HLRQ_LIBC_PATH_TAKE_STEP_01, HLRQ_LIBC_PATH_TAKE_STEP_03}
 * - @llrid{LLRQ_LIBC_PATH_TAKE_STEP_02}: If the first @p length characters of
 *   @p name are two dots, @p take_step() shall call @p{__libc_path_enter()}
 *   with @p{place}, then @p remove_name() once with @p path at @p{place}, set
 *   @p end to @p{PATH_ENDS_DOT_DOT} and return the result of the first call.
 *   @traced_from{HLRQ_LIBC_PATH_TAKE_STEP_02, HLRQ_LIBC_PATH_TAKE_STEP_03}
 * - @llrid{LLRQ_LIBC_PATH_TAKE_STEP_03}: If @p length is not 0, and the name is
 *   neither one dot nor two dots, @p take_step() shall set @p end at @p place
 *   to @p{PATH_ENDS_NAME} and return the result of @p add_name() for @p path at
 *   @p{place}, @p name and @p{length}.
 *   @traced_from{HLRQ_LIBC_PATH_TAKE_STEP_04, HLRQ_LIBC_PATH_TAKE_STEP_05}
 * - @llrid{LLRQ_LIBC_PATH_TAKE_STEP_04}: If @p length is 0, @p end at @p place
 *   is @p{PATH_ENDS_NAME} and @p path is not empty, @p take_step() shall set
 *   @p end to @p{PATH_ENDS_SLASH} and return 0.
 *   @traced_from{HLRQ_LIBC_PATH_TAKE_STEP_06}
 * - @llrid{LLRQ_LIBC_PATH_TAKE_STEP_05}: If @p length is 0, and @p end at
 *   @p place is not @p{PATH_ENDS_NAME} or @p path is empty, @p take_step()
 *   shall return 0 without writing.
 *   @traced_from{HLRQ_LIBC_PATH_TAKE_STEP_07}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_PATH_TAKE_STEP_04},
 *    @llrref{LLRQ_LIBC_PATH_TAKE_STEP_05}
 * 2. If @p length is equal to @p{0U}: @llrref{LLRQ_LIBC_PATH_TAKE_STEP_04},
 *    @llrref{LLRQ_LIBC_PATH_TAKE_STEP_05}
 *    1. If @p{place->end} is equal to @p{PATH_ENDS_NAME} and @p{place->path[0]}
 *       is not equal to @p{'\0'}: @llrref{LLRQ_LIBC_PATH_TAKE_STEP_04}
 *       1. Set @p{place->end} to @p{PATH_ENDS_SLASH}.
 * 3. Otherwise, if @p{strncmp(name, ".", length)} is equal to @p{0}:
 *    @llrref{LLRQ_LIBC_PATH_TAKE_STEP_01}
 *    1. Set @p error to @p{__libc_path_enter(place)}.
 *    2. Set @p{place->end} to @p{PATH_ENDS_DOT}.
 * 4. Otherwise, if @p{strncmp(name, "..", length)} is equal to @p{0}:
 *    @llrref{LLRQ_LIBC_PATH_TAKE_STEP_02}
 *    1. Set @p error to @p{__libc_path_enter(place)}.
 *    2. Call @p remove_name() with the argument @p{place->path}.
 *    3. Set @p{place->end} to @p{PATH_ENDS_DOT_DOT}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_PATH_TAKE_STEP_03}
 *    1. Set @p error to @p{add_name(place->path, name, length)}.
 *    2. Set @p{place->end} to @p{PATH_ENDS_NAME}.
 * 6. Return @p error. @llrref{LLRQ_LIBC_PATH_TAKE_STEP_01},
 *    @llrref{LLRQ_LIBC_PATH_TAKE_STEP_02},
 *    @llrref{LLRQ_LIBC_PATH_TAKE_STEP_03},
 *    @llrref{LLRQ_LIBC_PATH_TAKE_STEP_04}, @llrref{LLRQ_LIBC_PATH_TAKE_STEP_05}
 *
 * @calls
 * - strncmp()
 * - `__libc_path_enter()`
 * - remove_name()
 * - add_name()
 */
static int take_step(__libc_path_t *place, const char *name, size_t length)
{
    int error = 0;

    if (length == 0U) {
        // The path ends with slashes, or it is that of the root directory.
        if ((place->end == PATH_ENDS_NAME) && (place->path[0] != '\0')) {
            place->end = PATH_ENDS_SLASH;
        }
    } else if (strncmp(name, ".", length) == 0) {
        error = __libc_path_enter(place);
        place->end = PATH_ENDS_DOT;
    } else if (strncmp(name, "..", length) == 0) {
        error = __libc_path_enter(place);
        remove_name(place->path);
        place->end = PATH_ENDS_DOT_DOT;
    } else {
        error = add_name(place->path, name, length);
        place->end = PATH_ENDS_NAME;
    }

    return error;
}

/**
 * @funcname __libc_path_resolve
 *
 * @description
 * Finds out where a path of an application leads to: to an absolute path
 * without dots and needless slashes. The directories before one dot or two dots
 * have to be there, as if a program went there. So an error in the middle of a
 * path isn't hidden by two dots behind it. What the last name stands for is not
 * looked at.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path.}
 * @row{place, __libc_path_t *, [out] Where it leads to: path, end, and true in
 *   may_write.}
 * @endtable
 *
 * @return 0; ENOENT if the path is empty; ENAMETOOLONG if it is too long; an
 *         error number of take_step().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{rest, const char *, The part of the path that has not been looked at
 *   yet}
 * @row{error, int, The error number, or 0}
 * @row{name, const char *, The next name}
 * @row{length, const size_t, How many bytes it has}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01}: If @p path begins with a
 *   slash, @p{__libc_path_resolve()} shall follow its names from the root
 *   directory, store where they lead to at @p place and return 0.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01,
 *     LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_02,
 *     LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_04}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_02}: If @p path begins with
 *   another character, @p{__libc_path_resolve()} shall follow its names from
 *   the working directory, store where they lead to at @p place and return 0.
 *   @traced_from{SRQ_LIBC_FILE_023, SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01,
 *     LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_03,
 *     LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_04}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_03}: If @p path is empty,
 *   @p{__libc_path_resolve()} shall return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_05}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_04}: If @p path has more than
 *   1023 bytes, @p{__libc_path_resolve()} shall return @p{ENAMETOOLONG}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_06}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_05}: If one of the names cannot
 *   be followed, @p{__libc_path_resolve()} shall return the error number for
 *   the first such name.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01}: @p{__libc_path_resolve()}
 *   shall first set @p path at @p place to an empty string, its @p end to
 *   @p{PATH_ENDS_NAME} and its @p may_write to true.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01,
 *     HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_02}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_02}: If @p path begins with a
 *   slash, @p{__libc_path_resolve()} shall not call
 *   @p{__libc_directory_copy()}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_03}: If @p path is not empty, has
 *   less than @p{PATH_MAX} characters and does not begin with a slash,
 *   @p{__libc_path_resolve()} shall call @p{__libc_directory_copy()} once with
 *   @p path at @p{place}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_02}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_04}: For each name of @p{path},
 *   in their order, and for slashes at its end, @p{__libc_path_resolve()} shall
 *   call @p take_step() once with @p{place}, the address of the name behind all
 *   slashes, and its length up to the next slash or the end, and return 0 if
 *   all results are 0.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01,
 *     HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_02}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_05}: If @p path is empty,
 *   @p{__libc_path_resolve()} shall return @p{ENOENT}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_03}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_06}: If @p path has @p{PATH_MAX}
 *   characters or more, @p{__libc_path_resolve()} shall return
 *   @p{ENAMETOOLONG}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_04}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_07}: If a result of
 *   @p take_step() is not 0, @p{__libc_path_resolve()} shall return it without
 *   another call.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_05}
 *
 * @design
 * 1. Set @p rest to @p path. @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_04}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_04}
 * 3. Set @p{place->path[0]} to @p{'\0'}.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01}
 * 4. Set @p{place->end} to @p{PATH_ENDS_NAME}.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01}
 * 5. Set @p{place->may_write} to @p{true}.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_01}
 * 6. If @p{path[0]} is equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_05}
 *    1. Set @p error to @p{ENOENT}.
 * 7. Otherwise, if @p{strlen(path)} is greater than or equal to
 *    @p{(size_t) PATH_MAX}: @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_06}
 *    1. Set @p error to @p{ENAMETOOLONG}.
 * 8. Otherwise, if @p{path[0]} is not equal to @p{'/'}:
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_02},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_03}
 *    1. Call @p{__libc_directory_copy()} with the argument @p{place->path}.
 * 9. While @p error is equal to @p 0 and @p{rest[0]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_04},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_07}
 *    1. Set @p name to the address of @p{rest[strspn(rest, "/")]}.
 *    2. Set @p length to @p{strcspn(name, "/")}.
 *    3. Set @p error to @p{take_step(place, name, length)}.
 *    4. Set @p rest to the address of @p{name[length]}.
 * 10. Return @p error. @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_04},
 *     @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_05},
 *     @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_06},
 *     @llrref{LLRQ_LIBC_PATH___LIBC_PATH_RESOLVE_07}
 *
 * @calls
 * - strlen()
 * - `__libc_directory_copy()`
 * - strspn()
 * - strcspn()
 * - take_step()
 */
int __libc_path_resolve(const char *path, __libc_path_t *place)
{
    const char *rest = path;
    int error = 0;

    place->path[0] = '\0';
    place->end = PATH_ENDS_NAME;
    place->may_write = true;
    if (path[0] == '\0') {
        error = ENOENT;
    } else if (strlen(path) >= (size_t) PATH_MAX) {
        error = ENAMETOOLONG;
    } else if (path[0] != '/') {
        __libc_directory_copy(place->path);
    } else {
        // It begins at the root directory.
    }
    while ((error == 0) && (rest[0] != '\0')) {
        const char *name = &rest[strspn(rest, "/")];
        const size_t length = strcspn(name, "/");

        error = take_step(place, name, length);
        rest = &name[length];
    }

    return error;
}

/**
 * @funcname __libc_path_refuse
 *
 * @description
 * Gives the error number of a function that takes no directory, for a path that
 * only a directory can have: one with a slash or dots at its end.
 *
 * @params
 * @table
 * @row{place, __libc_path_t *, [in,out] Where the path leads to. The search
 *   notes the volume in it.}
 * @row{is_one, int, [in] The error number if it leads to a directory.}
 * @endtable
 *
 * @return is_one; ENOTDIR if there is something else; an error number of
 *         __libc_path_find().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{status, struct stat, What is there}
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_REFUSE_01}: If the path leads to a
 *   directory, @p{__libc_path_refuse()} shall return @p{is_one}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_01}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_REFUSE_02}: If it leads to something
 *   else, @p{__libc_path_refuse()} shall return @p{ENOTDIR}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_02}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_REFUSE_03}: If there is nothing, or
 *   nothing can be found, @p{__libc_path_refuse()} shall return the error
 *   number for it.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_01}: If @p{__libc_path_find()}
 *   returns 0 for @p{place}, and the mode that it stores is that of a
 *   directory, @p{__libc_path_refuse()} shall return @p{is_one}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_REFUSE_01}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_02}: If @p{__libc_path_find()}
 *   returns 0, and the mode is not that of a directory,
 *   @p{__libc_path_refuse()} shall return @p{ENOTDIR}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_REFUSE_02}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_03}: If @p{__libc_path_find()}
 *   does not return 0, @p{__libc_path_refuse()} shall return its result.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_REFUSE_03}
 *
 * @design
 * 1. Call @p{__libc_path_find()} with the arguments @p place and the address of
 *    @p status, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_02},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_03}
 * 2. If @p error is equal to @p 0:
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_02}
 *    1. Set @p error to @p{ENOTDIR}.
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_02}
 *    2. If @p{S_ISDIR(status.st_mode)} is true:
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_01}
 *       1. Set @p error to @p is_one.
 * 3. Return @p error. @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_02},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_REFUSE_03}
 *
 * @calls
 * - `__libc_path_find()`
 */
int __libc_path_refuse(__libc_path_t *place, int is_one)
{
    struct stat status;
    int error = __libc_path_find(place, &status);

    if (error == 0) {
        error = ENOTDIR;
        if (S_ISDIR(status.st_mode)) {
            error = is_one;
        }
    }

    return error;
}

/**
 * @funcname __libc_path_error
 *
 * @description
 * Makes the error number of a function of that of a system call that changes
 * something. A volume that the partition may only read refuses a change before
 * it looks for the file, and so does the library for a file that would go to
 * another volume. But that is only the error if the path is right in itself: if
 * the file isn't there, or the directory for a new name, the application gets
 * to know this.
 *
 * @params
 * @table
 * @row{place, __libc_path_t *, [in,out] The path of the change. It can be that
 *   of its directory afterwards.}
 * @row{is_new, bool, [in] Whether the change gives the file this name: then the
 *   name need not be there.}
 * @row{error, int32_t, [in] The result of the system call.}
 * @endtable
 *
 * @return The error number, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{status, struct stat, What is there}
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_ERROR_01}: If @p error is @p{EROFS} or
 *   @p{EXDEV}, and the file is there, or for a new name its directory,
 *   @p{__libc_path_error()} shall return @p{error}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_01,
 *     LLRQ_LIBC_PATH___LIBC_PATH_ERROR_02, LLRQ_LIBC_PATH___LIBC_PATH_ERROR_03}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_ERROR_02}: If @p error is @p{EROFS} or
 *   @p{EXDEV}, and the file is not there, or for a new name its directory,
 *   @p{__libc_path_error()} shall return the error number for what is wrong
 *   with the path.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_01,
 *     LLRQ_LIBC_PATH___LIBC_PATH_ERROR_02, LLRQ_LIBC_PATH___LIBC_PATH_ERROR_04}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_ERROR_03}: For any other @p{error},
 *   @p{__libc_path_error()} shall return the result of @p{__libc_file_error()}
 *   for it.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_01}: If @p error is @p{EROFS} or
 *   @p{EXDEV}, and @p is_new is true, @p{__libc_path_error()} shall call
 *   @p remove_name() once with @p path at @p{place}, set its @p end to
 *   @p{PATH_ENDS_SLASH}, and then call @p{__libc_path_find()} once with
 *   @p{place}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_ERROR_01,
 *     HLRQ_LIBC_PATH___LIBC_PATH_ERROR_02}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_02}: If @p error is @p{EROFS} or
 *   @p{EXDEV}, and @p is_new is false, @p{__libc_path_error()} shall call
 *   @p{__libc_path_find()} once with @p place as it is.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_ERROR_01,
 *     HLRQ_LIBC_PATH___LIBC_PATH_ERROR_02}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_03}: If @p{__libc_path_find()}
 *   returns 0, @p{__libc_path_error()} shall return @p{error}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_ERROR_01}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_04}: If @p{__libc_path_find()} does
 *   not return 0, @p{__libc_path_error()} shall return its result.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_ERROR_02}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_05}: If @p error is neither
 *   @p{EROFS} nor @p{EXDEV}, @p{__libc_path_error()} shall return the result of
 *   @p{__libc_file_error()} for it, and leave @p place as it is.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_ERROR_03}
 *
 * @design
 * 1. Set @p result to @p{__libc_file_error(error)}.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_05}
 * 2. If @p result is equal to @p{EROFS} or equal to @p{EXDEV}:
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_02},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_03},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_04}
 *    1. If @p is_new is true: @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_01}
 *       1. Call @p remove_name() with the argument @p{place->path}.
 *       2. Set @p{place->end} to @p{PATH_ENDS_SLASH}.
 *    2. Call @p{__libc_path_find()} with the arguments @p place and the address
 *       of @p status, and store the result in @p result.
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_01},
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_02},
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_04}
 *    3. If @p result is equal to @p 0:
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_03}
 *       1. Set @p result to @p error.
 * 3. Return @p result. @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_03},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_04},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_ERROR_05}
 *
 * @calls
 * - `__libc_file_error()`
 * - remove_name()
 * - `__libc_path_find()`
 */
int __libc_path_error(__libc_path_t *place, bool is_new, int32_t error)
{
    struct stat status;
    int result = __libc_file_error(error);

    if ((result == EROFS) || (result == EXDEV)) {
        if (is_new) {
            // Only the directory that would get the name has to be there.
            remove_name(place->path);
            place->end = PATH_ENDS_SLASH;
        }
        result = __libc_path_find(place, &status);
        if (result == 0) {
            result = error;
        }
    }

    return result;
}

/**
 * @funcname __libc_path_locate
 *
 * @description
 * Finds the volume of a path. The root directory has a name for each volume of
 * the partition, that of the configuration. Capital and small letters are not
 * the same in it.
 *
 * @params
 * @table
 * @row{place, __libc_path_t *, [in,out] Where the path leads to: not to the
 *   root directory itself. It gets file and may_write.}
 * @endtable
 *
 * @return Whether the partition has such a volume.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{name, const char *, The first name of the path}
 * @row{length, const size_t, How many bytes it has}
 * @row{volume, jet_volume_status_t, A volume of the partition}
 * @row{is_found, bool, Whether it is the one}
 * @row{i, uint32_t, The number of a volume}
 * @row{rest, const char *, The path behind the name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_LOCATE_01}: If the first name of the path
 *   is that of a volume of the partition, @p{__libc_path_locate()} shall store
 *   at @p place the number of the volume, the names behind it and whether the
 *   partition may change the volume, and return true.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_01}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_LOCATE_02}: If no volume of the partition
 *   has this name, @p{__libc_path_locate()} shall return false.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_01}: For the first number from 0
 *   on for which @p jet_volume_get_status() gives a volume whose name is the
 *   first name of @p path at @p{place}, @p{__libc_path_locate()} shall set
 *   @p volume of @p file at @p place to the number, its @p bytes to the address
 *   behind the name and the slash, its @p length to the length of the string
 *   there, and @p may_write at @p place to whether that of the volume is not 0,
 *   and return true.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_LOCATE_01}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_02}: If @p jet_volume_get_status()
 *   gives no such volume before it returns an error number,
 *   @p{__libc_path_locate()} shall return false without writing.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_LOCATE_02}
 *
 * @design
 * 1. Set @p name to the address of @p{place->path[1]}.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_01}
 * 2. Set @p length to @p{strcspn(name, "/")}.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_01}
 * 3. Set @p is_found to @p{false}.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_02}
 * 4. Set @p i to @p{0U}; then while @p is_found is false and
 *    @p{jet_volume_get_status(i, &volume)} is equal to @p{0}, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_02}
 *    1. If @p{strlen(volume.name)} is equal to @p length and
 *       @p{strncmp(volume.name, name, length)} is equal to @p{0}:
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_01}
 *       1. Set @p rest to the address of @p{name[length]}.
 *       2. Set @p rest to the address of @p{rest[strspn(rest, "/")]}.
 *       3. Set @p{place->file.bytes} to @p rest.
 *       4. Set @p{place->file.length} to @p{strlen(rest)}.
 *       5. Set @p{place->file.volume} to @p i.
 *       6. Set @p{place->may_write} to whether @p{volume.may_write} is not
 *          equal to @p{0U}.
 *       7. Set @p is_found to @p{true}.
 * 5. Return @p is_found. @llrref{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_LOCATE_02}
 *
 * @calls
 * - strcspn()
 * - jet_volume_get_status()
 * - strlen()
 * - strncmp()
 * - strspn()
 */
bool __libc_path_locate(__libc_path_t *place)
{
    const char *name = &place->path[1];
    const size_t length = strcspn(name, "/");
    jet_volume_status_t volume;
    bool is_found = false;

    for (uint32_t i = 0U;
         !is_found && (jet_volume_get_status(i, &volume) == 0); i++) {
        if ((strlen(volume.name) == length) &&
            (strncmp(volume.name, name, length) == 0)) {
            const char *rest = &name[length];

            rest = &rest[strspn(rest, "/")];
            place->file.bytes = rest;
            place->file.length = strlen(rest);
            place->file.volume = i;
            place->may_write = volume.may_write != 0U;
            is_found = true;
        }
    }

    return is_found;
}

/**
 * @funcname __libc_path_take
 *
 * @description
 * Takes a path for a function that changes something, or opens a file: resolves
 * it, and finds its volume. The root directory is none, and nothing can be
 * changed in it. So each function says which error it has for it.
 *
 * @params
 * @table
 * @row{path, const char *, [in] The path.}
 * @row{errors, const __libc_path_errors_t *, [in] The error numbers for the
 *   root directory, and for a name in it that no volume has.}
 * @row{place, __libc_path_t *, [out] Where the path leads to.}
 * @endtable
 *
 * @return 0, one of errors, ENOENT, or an error number of
 *         __libc_path_resolve().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_01}: If @p path leads into a volume
 *   of the partition, or to its root directory, @p{__libc_path_take()} shall
 *   store the volume and the path in it at @p place and return 0.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_01}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_02}: If it leads to the root
 *   directory of the partition, @p{__libc_path_take()} shall return @p root of
 *   @p{errors}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_02}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_03}: If it leads to a name in this
 *   directory that no volume has, @p{__libc_path_take()} shall return
 *   @p missing of @p{errors}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_03}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_04}: If it leads through such a
 *   name, @p{__libc_path_take()} shall return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_04}
 * - @hlrid{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_05}: If the path cannot be
 *   followed, @p{__libc_path_take()} shall return the error number for it.
 *   @traced_from{SRQ_LIBC_FILE_030}
 *   @traces_to{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_01}: If @p{__libc_path_resolve()}
 *   returns 0 for @p path and @p{place}, @p path at @p place is not empty, and
 *   @p{__libc_path_locate()} returns true, @p{__libc_path_take()} shall return
 *   0.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_01}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_02}: If @p{__libc_path_resolve()}
 *   returns 0, and @p path at @p place is empty, @p{__libc_path_take()} shall
 *   return @p root of @p errors without calling @p{__libc_path_locate()}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_02}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_03}: If @p{__libc_path_locate()}
 *   returns false, and @p path at @p place has no slash but the first one,
 *   @p{__libc_path_take()} shall return @p missing of @p{errors}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_03}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_04}: If @p{__libc_path_locate()}
 *   returns false, and @p path at @p place has another slash,
 *   @p{__libc_path_take()} shall return @p{ENOENT}.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_04}
 * - @llrid{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_05}: If @p{__libc_path_resolve()}
 *   does not return 0, @p{__libc_path_take()} shall return its result.
 *   @traced_from{HLRQ_LIBC_PATH___LIBC_PATH_TAKE_05}
 *
 * @design
 * 1. Set @p error to @p{__libc_path_resolve(path, place)}.
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_05}
 * 2. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_02},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_03},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_04}
 *    1. If @p{place->path[0]} is equal to @p{'\0'}:
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_02}
 *       1. Set @p error to @p{errors->root}.
 *    2. Otherwise, if @p{__libc_path_locate(place)} is false:
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_01},
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_03},
 *       @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_04}
 *       1. If @p{strchr(&place->path[1], '/')} is NULL:
 *          @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_03}
 *          1. Set @p error to @p{errors->missing}.
 *       2. Otherwise: @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_04}
 *          1. Set @p error to @p{ENOENT}.
 * 3. Return @p error. @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_01},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_02},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_03},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_04},
 *    @llrref{LLRQ_LIBC_PATH___LIBC_PATH_TAKE_05}
 *
 * @calls
 * - `__libc_path_resolve()`
 * - `__libc_path_locate()`
 * - strchr()
 */
int __libc_path_take(const char *path, const __libc_path_errors_t *errors,
                     __libc_path_t *place)
{
    int error = __libc_path_resolve(path, place);

    if (error != 0) {
        // The path leads nowhere.
    } else if (place->path[0] == '\0') {
        error = errors->root;
    } else if (__libc_path_locate(place)) {
        // It is in a volume.
    } else if (strchr(&place->path[1], '/') == NULL) {
        error = errors->missing;
    } else {
        error = ENOENT;
    }

    return error;
}
