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
 * Modified by Kirill Brazhnikov, 2027-01-02: jet_shm_look().
 */

/*
	The shared memory objects of POSIX (jetos/kernel/core/shm.c).
*/

#ifndef JET_KERNEL_CORE_SHM_H
#define JET_KERNEL_CORE_SHM_H

#include <types.h>
#include <common.h>
#include <uapi/shm_types.h>

/** @prototypes */

// Opens the object with a name, and creates it if this is wanted.
int32_t jet_shm_open(const char* JET_USER name, uint32_t flags, uint32_t mode,
    jet_shm_status_t* JET_USER status);

// Sets the size of an object.
int32_t jet_shm_truncate(uint32_t id, size_t size);

// Tells at which address the partition sees a part of an object.
int32_t jet_shm_map(uint32_t id, const jet_shm_part_t* JET_USER part,
    uintptr_t* JET_USER address);

// Tells what the object with a name is like.
int32_t jet_shm_get_status(const char* JET_USER name,
    jet_shm_status_t* JET_USER status);

// Tells what an object that the partition has opened is like.
int32_t jet_shm_look(uint32_t id, jet_shm_status_t* JET_USER status);

// Forgets what the current partition has mapped, when it starts.
void jet_shm_partition_start(void);

/** @endprototypes */

#endif /* JET_KERNEL_CORE_SHM_H */
