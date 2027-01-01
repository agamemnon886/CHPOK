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
	The modes of files: their types and their permissions. Both <fcntl.h>
	and <sys/stat.h> define them.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is a
	part of JetOS's own C library, so it defines the standard names. Its
	include guard is a name reserved for the implementation.
*/

#ifndef _LIBJET_POSIX_MODES_H
#define _LIBJET_POSIX_MODES_H

/**
 * @name Permissions
 * The bits of a mode that tell who may do what. All partitions are the same
 * user, 0, so only the bits of the user count.
 * @{
 */

/**
 * @macroname S_IRWXU
 *
 * @description
 * The user may do everything.
 */
#define S_IRWXU 0x1c0U

/**
 * @macroname S_IRUSR
 *
 * @description
 * The user may read it.
 */
#define S_IRUSR 0x100U

/**
 * @macroname S_IWUSR
 *
 * @description
 * The user may write to it.
 */
#define S_IWUSR 0x80U

/**
 * @macroname S_IXUSR
 *
 * @description
 * The user may execute it, or search in the directory.
 */
#define S_IXUSR 0x40U

/**
 * @macroname S_IRWXG
 *
 * @description
 * The group may do everything.
 */
#define S_IRWXG 0x38U

/**
 * @macroname S_IRGRP
 *
 * @description
 * The group may read it.
 */
#define S_IRGRP 0x20U

/**
 * @macroname S_IWGRP
 *
 * @description
 * The group may write to it.
 */
#define S_IWGRP 0x10U

/**
 * @macroname S_IXGRP
 *
 * @description
 * The group may execute it, or search in the directory.
 */
#define S_IXGRP 0x8U

/**
 * @macroname S_IRWXO
 *
 * @description
 * The others may do everything.
 */
#define S_IRWXO 0x7U

/**
 * @macroname S_IROTH
 *
 * @description
 * The others may read it.
 */
#define S_IROTH 0x4U

/**
 * @macroname S_IWOTH
 *
 * @description
 * The others may write to it.
 */
#define S_IWOTH 0x2U

/**
 * @macroname S_IXOTH
 *
 * @description
 * The others may execute it, or search in the directory.
 */
#define S_IXOTH 0x1U

/**
 * @macroname S_ISUID
 *
 * @description
 * A program runs as the user of its file.
 */
#define S_ISUID 0x800U

/**
 * @macroname S_ISGID
 *
 * @description
 * A program runs as the group of its file.
 */
#define S_ISGID 0x400U

/** @} */

/**
 * @name Types of files
 * The bits of a mode that tell what a file is.
 * @{
 */

/**
 * @macroname S_IFMT
 *
 * @description
 * The bits of a mode that have the type of the file.
 */
#define S_IFMT 0xf000U

/**
 * @macroname S_IFBLK
 *
 * @description
 * A block device.
 */
#define S_IFBLK 0x6000U

/**
 * @macroname S_IFCHR
 *
 * @description
 * A character device.
 */
#define S_IFCHR 0x2000U

/**
 * @macroname S_IFIFO
 *
 * @description
 * A pipe or FIFO.
 */
#define S_IFIFO 0x1000U

/**
 * @macroname S_IFREG
 *
 * @description
 * A regular file.
 */
#define S_IFREG 0x8000U

/**
 * @macroname S_IFDIR
 *
 * @description
 * A directory.
 */
#define S_IFDIR 0x4000U

/**
 * @macroname S_IFLNK
 *
 * @description
 * A symbolic link.
 */
#define S_IFLNK 0xa000U

/**
 * @macroname S_IFSOCK
 *
 * @description
 * A socket.
 */
#define S_IFSOCK 0xc000U

/**
 * @macroname __S_IFSHM
 *
 * @description
 * A shared memory object: S_TYPEISSHM().
 */
#define __S_IFSHM 0xd000U

/** @} */

#endif /* _LIBJET_POSIX_MODES_H */
