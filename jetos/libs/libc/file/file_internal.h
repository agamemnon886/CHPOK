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
 * Modified by Kirill Brazhnikov, 2027-01-01: DESCRIPTOR_QUEUE.
 */

/*
	What the files of libc for descriptors share: the table of descriptors,
	and the names of shared memory objects.

	MISRA C:2025 Rule 20.15 deviation (this header): the names that begin
	with two underscores are reserved for the implementation, which this is.
*/

#ifndef LIBJET_FILE_INTERNAL_H
#define LIBJET_FILE_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>
#include <sys/mman.h>
#include <uapi/types.h>

/**
 * @macroname PROT_SUPPORTED
 *
 * @description
 * The access that mmap() can give: the code in a memory block can't be
 * executed.
 */
#define PROT_SUPPORTED ((unsigned int) PROT_READ | (unsigned int) PROT_WRITE)

/**
 * @typename __libc_descriptor_e
 *
 * @description
 * What a descriptor refers to.
 */
typedef enum {
    DESCRIPTOR_FREE = 0, /**< Nothing: no function has opened it. */
    DESCRIPTOR_STREAM, /**< The console: 0, 1 and 2. */
    DESCRIPTOR_SHM, /**< A shared memory object. */
    DESCRIPTOR_SOCKET, /**< A socket. */
    DESCRIPTOR_QUEUE /**< A message queue. */
} __libc_descriptor_e;

/**
 * @typename __libc_descriptor_t
 *
 * @description
 * A descriptor of the partition.
 */
typedef struct {
    __libc_descriptor_e type; /**< What it refers to. */
    bool may_write; /**< Whether it is open for writing. */
    uint32_t object; /**< The number of the object in the kernel. */
} __libc_descriptor_t;

/** @prototypes */

/*
	Gives the lowest number of a descriptor that is free, or -1 if there is
	none. In __libc_thread_section.
*/
int __libc_descriptor_find(void);

// Sets what a descriptor refers to. In __libc_thread_section.
void __libc_descriptor_set(int fildes, __libc_descriptor_t descriptor);

/*
	Tells what a descriptor refers to: DESCRIPTOR_FREE also for a wrong
	number. In __libc_thread_section.
*/
__libc_descriptor_t __libc_descriptor_look(int fildes);

// The same, for a thread that isn't in this section.
__libc_descriptor_t __libc_descriptor_get(int fildes);

/*
	Makes the name of a memory block of the name of a shared memory object,
	without its slash and as the kernel wants it. A name that no block can
	have becomes an empty one, which none has. Returns 0 or the error
	number.
*/
int __libc_shm_name(const char *name, char block[MAX_NAME_LENGTH]);

/** @endprototypes */

#endif /* LIBJET_FILE_INTERNAL_H */
