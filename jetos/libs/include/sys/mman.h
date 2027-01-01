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
	The <sys/mman.h> header of libc: the shared memory objects
	(jetos/libs/libc/docs, chapter "Files").

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <sys/mman.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.
*/

#ifndef _LIBJET_SYS_MMAN_H
#define _LIBJET_SYS_MMAN_H

#include <fcntl.h>
#include <sys/types.h>

/**
 * @name Access to a mapping
 * What the partition wants to do with the memory that mmap() gives it.
 * @{
 */

/**
 * @macroname PROT_NONE
 *
 * @description
 * Nothing.
 */
#define PROT_NONE 0x0

/**
 * @macroname PROT_READ
 *
 * @description
 * Read it.
 */
#define PROT_READ 0x1

/**
 * @macroname PROT_WRITE
 *
 * @description
 * Write to it.
 */
#define PROT_WRITE 0x2

/**
 * @macroname PROT_EXEC
 *
 * @description
 * Execute it: mmap() refuses that.
 */
#define PROT_EXEC 0x4

/** @} */

/**
 * @name Flags of mmap()
 * The kind of a mapping. mmap() supports only @p{MAP_SHARED}.
 * @{
 */

/**
 * @macroname MAP_SHARED
 *
 * @description
 * All partitions see what one of them writes.
 */
#define MAP_SHARED 0x01

/**
 * @macroname MAP_PRIVATE
 *
 * @description
 * Only the partition sees what it writes: not supported.
 */
#define MAP_PRIVATE 0x02

/**
 * @macroname MAP_FIXED
 *
 * @description
 * The caller chooses the address: not supported.
 */
#define MAP_FIXED 0x10

/**
 * @macroname MAP_ANONYMOUS
 *
 * @description
 * Memory without an object: not supported.
 */
#define MAP_ANONYMOUS 0x20

/**
 * @macroname MAP_ANON
 *
 * @description
 * The same as @p{MAP_ANONYMOUS}.
 */
#define MAP_ANON MAP_ANONYMOUS

/** @} */

/*
	MISRA C:2025 Rule 11.6 deviation: the standard wants an address that no
	mapping has.
*/
/**
 * @macroname MAP_FAILED
 *
 * @description
 * What mmap() returns if it fails.
 */
#define MAP_FAILED ((void *) -1)

/** @prototypes */
void *mmap(void *addr, size_t len, int prot, int flags, int fildes, off_t off);
int shm_open(const char *name, int oflag, mode_t mode);
/** @endprototypes */

#endif /* _LIBJET_SYS_MMAN_H */
