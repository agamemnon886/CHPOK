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

/*
	The <dirent.h> header of libc: the functions that read the names in a
	directory (jetos/libs/libc/docs, chapter "Files").

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <dirent.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.
*/

#ifndef _LIBJET_DIRENT_H
#define _LIBJET_DIRENT_H

#include <sys/types.h>

/**
 * @macroname __LIBC_NAME_SIZE
 *
 * @description
 * The size of a name with the 0 at its end. It is NAME_MAX of <limits.h> plus
 * 1: this header may not define NAME_MAX.
 */
#define __LIBC_NAME_SIZE 64

/*
	A directory that opendir() has opened. The library defines what it has
	(jetos/libs/libc/file/file_internal.h).
*/
typedef struct __libc_directory DIR;

/**
 * @typename struct dirent
 *
 * @description
 * A name in a directory.
 */
struct dirent {
    ino_t d_ino; /**< The number of the file with this name. */
    char d_name[__LIBC_NAME_SIZE]; /**< The name, which ends with a 0. */
};

/** @prototypes */
int closedir(DIR *dirp);
DIR *opendir(const char *dirname);
struct dirent *readdir(DIR *dirp);
int readdir_r(DIR *dirp, struct dirent *entry, struct dirent **result);
void rewinddir(DIR *dirp);
/** @endprototypes */

#endif /* _LIBJET_DIRENT_H */
