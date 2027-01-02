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
 * Modified by Kirill Brazhnikov, 2027-01-02: the member may_write of
 * jet_shm_status_t. The member purpose of jet_shm_part_t was named access, as a
 * function of libc is now.
 */

/*
	What the kernel and libc tell each other about the shared memory objects
	of POSIX (jetos/kernel/core/shm.c). jetos/libs/include/uapi has a link
	to this header.
*/

#ifndef JET_UAPI_SHM_TYPES_H
#define JET_UAPI_SHM_TYPES_H

#include <uapi/types.h>

/**
 * @name Flags of jet_shm_open()
 * How a partition opens a shared memory object.
 * @{
 */

/**
 * @macroname JET_SHM_WRITE
 *
 * @description
 * For reading and writing, not only for reading.
 */
#define JET_SHM_WRITE 0x1U

/**
 * @macroname JET_SHM_CREATE
 *
 * @description
 * If the object doesn't exist, it is created.
 */
#define JET_SHM_CREATE 0x2U

/**
 * @macroname JET_SHM_EXCLUSIVE
 *
 * @description
 * With JET_SHM_CREATE: an object that exists is an error.
 */
#define JET_SHM_EXCLUSIVE 0x4U

/**
 * @macroname JET_SHM_TRUNCATE
 *
 * @description
 * With JET_SHM_WRITE: an object that exists gets the size 0.
 */
#define JET_SHM_TRUNCATE 0x8U

/** @} */

/**
 * @name Permissions of a shared memory object
 * The bits of its mode that the kernel looks at: S_IRUSR and S_IWUSR of
 * <sys/stat.h>. All partitions are the same user.
 * @{
 */

/**
 * @macroname JET_SHM_MODE_READ
 *
 * @description
 * A partition may open it.
 */
#define JET_SHM_MODE_READ 0x100U

/**
 * @macroname JET_SHM_MODE_WRITE
 *
 * @description
 * A partition may open it for writing, if it may also open it.
 */
#define JET_SHM_MODE_WRITE 0x80U

/**
 * @macroname JET_SHM_MODE_ALL
 *
 * @description
 * All permission bits of a mode, those of the user, of the group and of the
 * others: 777 as an octal number.
 */
#define JET_SHM_MODE_ALL 0x1ffU

/** @} */

/**
 * @name Access to a mapping
 * What a partition wants to do with the memory that jet_shm_map() gives it.
 * @{
 */

/**
 * @macroname JET_SHM_MAP_NONE
 *
 * @description
 * Nothing: each access is an error.
 */
#define JET_SHM_MAP_NONE 0U

/**
 * @macroname JET_SHM_MAP_READ
 *
 * @description
 * Only read it.
 */
#define JET_SHM_MAP_READ 1U

/**
 * @macroname JET_SHM_MAP_WRITE
 *
 * @description
 * Read and write it.
 */
#define JET_SHM_MAP_WRITE 2U

/** @} */

/**
 * @typename jet_shm_status_t
 *
 * @description
 * A shared memory object, as a partition sees it.
 */
typedef struct {
    uint32_t id; /**< Its number, for the other system calls. */
    uint32_t mode; /**< Its permission bits. */
    size_t size; /**< Its size, in bytes. */
    uint32_t may_write; /**< 1 if the partition may write to it, 0 if not. */
} jet_shm_status_t;

/**
 * @typename jet_shm_part_t
 *
 * @description
 * The part of a shared memory object that jet_shm_map() maps.
 */
typedef struct {
    size_t offset; /**< Where it begins: a multiple of the page size. */
    size_t length; /**< Its length, in bytes. */
    uint32_t purpose; /**< What for: JET_SHM_MAP_READ, for example. */
} jet_shm_part_t;

#endif /* JET_UAPI_SHM_TYPES_H */
