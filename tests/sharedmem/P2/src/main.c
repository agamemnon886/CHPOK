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
 * Modified by Kirill Brazhnikov, 2027-01-02: the member purpose of a
 * jet_shm_part_t was named access.
 */

/*
	Test of the shared memory objects of POSIX, partition P2, which may only
	read the memory block Shared_RAM.

	The last line is "P2 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 11.4, Rule 11.5 and Rule 11.6 deviation (this file):
	the test compares an address with that of the configuration. mmap()
	returns a pointer to void.
*/

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <core/syscall.h>
#include "../../sharedmem.h"

#define NAME "/Shared_RAM"

static void test_mapping(int fildes)
{
    static const char block[MAX_NAME_LENGTH] = "Shared_RAM";
    jet_shm_part_t part = {
        .offset = 0U,
        .length = 1U,
        .purpose = JET_SHM_MAP_WRITE
    };
    jet_shm_status_t status;
    uintptr_t address;

    check("SRQ_LIBC_FILE_003: P2 can't map it for writing",
          mmap(NULL, 1U, PROT_READ | PROT_WRITE, MAP_SHARED, fildes, 0) ==
          MAP_FAILED, true);
    check("  the error", errno, EACCES);
    check("SRQ_LIBC_FILE_002: nor change its size",
          error_of(ftruncate(fildes, 0)), EINVAL);
    check("SRQ_LIBC_FILE_016: it can be read", error_of(access(NAME, R_OK)),
          0);
    check("  but not written", error_of(access(NAME, W_OK)), EROFS);
    // The library lets neither come to the kernel.
    (void) jet_shm_get_status(block, &status);
    check("SRQ_JET_MEM_032: the kernel tells that P2 can only read it",
          status.may_write, 0);
    check("SRQ_JET_MEM_030: the kernel refuses it, too",
          jet_shm_map(status.id, &part, &address), EACCES);
    check("SRQ_JET_MEM_029: and the size",
          jet_shm_truncate(status.id, SHARED_BYTES), EACCES);
}

int main(void)
{
    const QUEUING_PORT_ID_TYPE to_p1 = create_port("TO_P1", SOURCE);
    const QUEUING_PORT_ID_TYPE from_p1 = create_port("FROM_P1", DESTINATION);
    const volatile uint32_t *numbers;
    struct stat status = { .st_size = -1 };
    int fildes;

    check("SRQ_JET_MEM_034: the object isn't there",
          error_of(shm_open(NAME, O_RDONLY, 0)), ENOENT);
    check("SRQ_JET_MEM_034: P2 can't create it",
          error_of(shm_open(NAME, O_RDONLY | O_CREAT, S_IRWXU)), EACCES);
    check("  it still isn't there", error_of(stat(NAME, &status)), ENOENT);
    send_message(to_p1);

    // P1 has created the object and written into it.
    await_message(from_p1);
    check("SRQ_JET_MEM_034: P2 can't open it for writing",
          error_of(shm_open(NAME, O_RDWR, 0)), EACCES);
    fildes = shm_open(NAME, O_RDONLY, 0);
    check("  but for reading", fildes > 0, true);
    check("SRQ_JET_MEM_032: P2 sees the size that P1 has set",
          error_of(stat(NAME, &status)), 0);
    check("  the size", status.st_size, SHARED_BYTES);
    check("SRQ_JET_MEM_034: an object of P1 only",
          error_of(shm_open("/Read_Only", O_RDONLY, 0)), ENOENT);
    test_mapping(fildes);
    numbers = mmap(NULL, SHARED_BYTES, PROT_READ, MAP_SHARED, fildes, 0);
    check("SRQ_JET_MEM_030: at the address of the block",
          (uintptr_t) numbers == SHARED_ADDRESS, true);
    check("SRQ_LIBC_FILE_003: what P1 has written", numbers[0], FIRST_NUMBER);
    check("  in the second page", numbers[NUMBERS_PER_PAGE], SECOND_NUMBER);
    send_message(to_p1);
    await_message(from_p1);
    check("SRQ_LIBC_FILE_003: what P1 writes later", numbers[0], NEW_NUMBER);
    send_message(to_p1);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
