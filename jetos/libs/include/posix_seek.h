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
	What the offset of lseek() counts from. <fcntl.h>, <stdio.h> and
	<unistd.h> define it.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is a
	part of JetOS's own C library, so it defines the standard names. Its
	include guard is a name reserved for the implementation.
*/

#ifndef _LIBJET_POSIX_SEEK_H
#define _LIBJET_POSIX_SEEK_H

/**
 * @name Where an offset counts from
 * What lseek() adds its offset to.
 * @{
 */

/**
 * @macroname SEEK_SET
 *
 * @description
 * The beginning of the file.
 */
#define SEEK_SET 0

/**
 * @macroname SEEK_CUR
 *
 * @description
 * The present place in the file.
 */
#define SEEK_CUR 1

/**
 * @macroname SEEK_END
 *
 * @description
 * The end of the file.
 */
#define SEEK_END 2

/** @} */

#endif /* _LIBJET_POSIX_SEEK_H */
