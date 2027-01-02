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
 * Modified by Kirill Brazhnikov, 2027-01-02: jet_shm_look(). A path for stat()
 * may be relative. The member purpose of a jet_shm_part_t was named access.
 */

/*
	Test of the shared memory objects of POSIX, partition P1, which may
	write to them: it creates them, sets their size, maps them and makes
	mistakes. Then it shares one with P2 and P3. At the end it starts
	again: the objects are still there.

	The last line is "P1 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 11.4, Rule 11.5 and Rule 11.6 deviation (this file):
	the test compares addresses with those of the configuration, and gives
	the kernel wrong ones. mmap() returns a pointer to void.

	MISRA C:2025 Rule 21.4 and Rule 21.5 deviation (this file): the function
	that handles a wrong access to memory goes back with longjmp().
*/

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <arinc653/partition.h>
#include <core/syscall.h>
#include "../../sharedmem.h"

#define NAME "/Shared_RAM"
// Flags that sem_open() and shm_open() don't have.
#define WRONG_ACCESS 0x1
#define BOTH_ACCESSES 0x3
#define ALL_ACCESS (PROT_READ | PROT_WRITE)
// Between one page and two.
#define SOME_BYTES 5000
// No block has it: an element with this index would be far outside of memory.
#define WRONG_ID UINT32_MAX
// The place of the block Foreign in config.xml.
#define FOREIGN_ID 5U
#define NO_DESCRIPTOR 99
// The bits of a mode without the type, and one that is no permission.
#define ALL_BITS 0xfffU
#define OTHER_BIT 0x200U

static jmp_buf before;
static siginfo_t fault;

static void catch_fault(int signo, siginfo_t *info, void *context)
{
    (void) context;
    fault = *info;
    longjmp(before, signo);
}

/*
	Reads or writes at an address. Returns the code of the signal SIGSEGV,
	or 0 if there was none.
*/
static int access_code(volatile uint32_t *address, bool writes)
{
    sigset_t set;
    int code = 0;

    (void) sigemptyset(&set);
    (void) sigaddset(&set, SIGSEGV);
    (void) pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    if (setjmp(before) == 0) {
        if (writes) {
            *address = NEW_NUMBER;
        } else {
            (void) *address;
        }
    } else {
        code = fault.si_code;
        if (fault.si_addr != (const volatile void *) address) {
            code = -1;
        }
    }

    return code;
}

static int open_error(const char *name, int oflag, mode_t mode)
{
    return error_of(shm_open(name, oflag, mode));
}

static int stat_error(const char *name)
{
    struct stat status;

    return error_of(stat(name, &status));
}

static int64_t size_of(const char *name)
{
    struct stat status = { .st_size = -1 };

    (void) stat(name, &status);
    return status.st_size;
}

static int map_error(size_t len, int prot, int flags, int fildes, off_t off)
{
    int result = 0;

    if (mmap(NULL, len, prot, flags, fildes, off) == MAP_FAILED) {
        result = -1;
    }

    return error_of(result);
}

static void test_names(void)
{
    char name[_POSIX_PATH_MAX + 1];

    check("SRQ_LIBC_FILE_001: no partition has created it",
          open_error(NAME, O_RDWR, 0), ENOENT);
    check("SRQ_LIBC_FILE_004: stat()", stat_error(NAME), ENOENT);
    check("SRQ_LIBC_FILE_001: a name without a slash",
          open_error("Shared_RAM", O_RDWR | O_CREAT, S_IRWXU), EINVAL);
    check("  no name", open_error("", O_RDWR, 0), EINVAL);
    check("  no block has the name", open_error("/unknown", O_RDWR, 0),
          ENOENT);
    check("  it can't be created",
          open_error("/unknown", O_RDWR | O_CREAT, S_IRWXU), EACCES);
    check("  only a slash", open_error("/", O_RDWR, 0), ENOENT);
    check("  small letters", open_error("/shared_ram", O_RDWR, 0), ENOENT);
    check("  a block of another partition",
          open_error("/Foreign", O_RDWR | O_CREAT, S_IRWXU), EACCES);
    check("SRQ_JET_MEM_034: the memory of a device",
          open_error("/Device", O_RDWR | O_CREAT, S_IRWXU), EACCES);
    check("  a name that is longer than that of a block",
          open_error("/Shared_RAM_Shared_RAM_Shared_RAM", O_RDWR, 0), ENOENT);

    (void) memset(name, 'a', sizeof(name));
    name[0] = '/';
    name[_POSIX_PATH_MAX] = '\0';
    check("  a name that is too long", open_error(name, O_RDWR, 0),
          ENAMETOOLONG);
    check("  for stat(), too", stat_error(name), ENAMETOOLONG);
    name[_POSIX_PATH_MAX - 1] = '\0';
    check("  the longest name", open_error(name, O_RDWR, 0), ENOENT);
    check("SRQ_LIBC_FILE_001: no access mode",
          open_error(NAME, WRONG_ACCESS, 0), EINVAL);
    check("  two access modes", open_error(NAME, BOTH_ACCESSES, 0), EINVAL);
}

static void check_status(void)
{
    struct stat status;

    (void) memset(&status, 0xa5, sizeof(status));
    check("SRQ_LIBC_FILE_004: stat() of the new object",
          error_of(stat(NAME, &status)), 0);
    check("  its size is 0", status.st_size, 0);
    check("  its permissions", status.st_mode & ALL_BITS, S_IRUSR | S_IWUSR);
    check("  it is a shared memory object", S_TYPEISSHM(&status), 1);
    check("  but no regular file", S_ISREG(status.st_mode), 0);
    check("  its user", status.st_uid, 0);
    check("  its group", status.st_gid, 0);
    check("  it has one name", status.st_nlink, 1);
    check("SRQ_LIBC_FILE_004: a slash behind the name",
          stat_error("/Shared_RAM/"), ENOTDIR);
    check("  a name behind it", stat_error("/Shared_RAM/a"), ENOTDIR);
    check("  a long one",
          stat_error("/Shared_RAM/a/name_that_no_memory_block_can_have"),
          ENOTDIR);
    check("  behind a name that isn't there", stat_error("/unknown/a"),
          ENOENT);
    check("  behind a long one",
          stat_error("/name_that_no_memory_block_can_have/a"), ENOENT);
    check("  no name", stat_error(""), ENOENT);
    check("SRQ_LIBC_FILE_030: a relative path, from the root directory",
          stat_error("Shared_RAM"), 0);
}

static void test_size(int fildes, int reader)
{
    check("SRQ_LIBC_FILE_002: ftruncate()",
          error_of(ftruncate(fildes, SOME_BYTES)), 0);
    check("  the object has this size", size_of(NAME), SOME_BYTES);
    check("  larger", error_of(ftruncate(fildes, SHARED_BYTES)), 0);
    check("  larger than the memory block",
          error_of(ftruncate(fildes, SHARED_BYTES + 1)), EFBIG);
    check("  the largest number", error_of(ftruncate(fildes, INT64_MAX)),
          EFBIG);
    check("  a negative number", error_of(ftruncate(fildes, -1)), EINVAL);
    check("  the size is as before", size_of(NAME), SHARED_BYTES);
    check("SRQ_JET_MEM_029: smaller, as long as nobody has mapped it",
          error_of(ftruncate(fildes, SOME_BYTES)), 0);
    check("  the object has this size", size_of(NAME), SOME_BYTES);
    check("SRQ_LIBC_FILE_002: a descriptor for reading",
          error_of(ftruncate(reader, 1)), EINVAL);
    check("  a stream", error_of(ftruncate(STDOUT_FILENO, 1)), EINVAL);
    check("  no descriptor", error_of(ftruncate(NO_DESCRIPTOR, 1)), EBADF);
    check("  a negative one", error_of(ftruncate(-1, 1)), EBADF);
    check("  the lowest number", error_of(ftruncate(INT_MIN, 1)), EBADF);
    check("  the highest number", error_of(ftruncate(INT_MAX, 1)), EBADF);
    check("  one that isn't open", error_of(ftruncate(OPEN_MAX - 1, 1)),
          EBADF);
}

static void test_map_mistakes(int fildes, int reader)
{
    check("SRQ_LIBC_FILE_003: no byte",
          map_error(0U, PROT_READ, MAP_SHARED, fildes, 0), EINVAL);
    check("  no kind", map_error(1U, PROT_READ, 0, fildes, 0), EINVAL);
    check("  two kinds",
          map_error(1U, PROT_READ, MAP_SHARED | MAP_PRIVATE, fildes, 0),
          EINVAL);
    check("  a private mapping",
          map_error(1U, PROT_READ, MAP_PRIVATE, fildes, 0), ENOTSUP);
    check("  a fixed address",
          map_error(1U, PROT_READ, MAP_SHARED | MAP_FIXED, fildes, 0),
          ENOTSUP);
    check("  memory without an object",
          map_error(1U, PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0),
          ENOTSUP);
    check("  code", map_error(1U, PROT_READ | PROT_EXEC, MAP_SHARED, fildes, 0),
          ENOTSUP);
    check("  an offset within a page",
          map_error(1U, PROT_READ, MAP_SHARED, fildes, 100), EINVAL);
    check("  a negative one",
          map_error(1U, PROT_READ, MAP_SHARED, fildes, -PAGE_BYTES), EINVAL);
    check("  an offset behind the object",
          map_error(1U, PROT_READ, MAP_SHARED, fildes, 2 * PAGE_BYTES), ENXIO);
    check("  far behind it",
          map_error(1U, PROT_READ, MAP_SHARED, fildes, INT64_MAX - 4095),
          ENXIO);
    check("  a length behind it",
          map_error((2U * PAGE_LENGTH) + 1U, PROT_READ, MAP_SHARED, fildes, 0),
          ENXIO);
    check("  the largest length",
          map_error(SIZE_MAX, PROT_READ, MAP_SHARED, fildes, PAGE_BYTES),
          ENXIO);
    check("  writing, with a descriptor for reading",
          map_error(1U, ALL_ACCESS, MAP_SHARED, reader, 0), EACCES);
    check("  a stream", map_error(1U, PROT_READ, MAP_SHARED, STDOUT_FILENO, 0),
          ENODEV);
    check("  no descriptor",
          map_error(1U, PROT_READ, MAP_SHARED, NO_DESCRIPTOR, 0), EBADF);
}

static bool is_zero(const volatile uint32_t *numbers, size_t count)
{
    bool result = true;

    for (size_t i = 0U; i < count; i++) {
        if (numbers[i] != 0U) {
            result = false;
        }
    }

    return result;
}

static volatile uint32_t *map(size_t len, int prot, int fildes, off_t off)
{
    volatile uint32_t *numbers =
        mmap(NULL, len, prot, MAP_SHARED, fildes, off);

    check("  mmap()", numbers != MAP_FAILED, true);
    return numbers;
}

static void test_access(int fildes, int reader)
{
    volatile uint32_t *all = map(SOME_BYTES, ALL_ACCESS, fildes, 0);
    volatile uint32_t *only = map(2U * PAGE_LENGTH, PROT_READ, fildes, 0);
    volatile uint32_t *second = map(1U, PROT_WRITE, fildes, PAGE_BYTES);
    volatile uint32_t *other = map(1U, PROT_READ, reader, PAGE_BYTES);
    volatile uint32_t *none = map(1U, PROT_NONE, fildes, 0);

    check("SRQ_JET_MEM_030: at the address of the block",
          (uintptr_t) all == SHARED_ADDRESS, true);
    check("SRQ_JET_MEM_027: a new object has zeros",
          is_zero(all, (2U * PAGE_LENGTH) / sizeof(uint32_t)), true);
    all[0] = FIRST_NUMBER;
    check("SRQ_LIBC_FILE_003: the first mapping writes, the second one reads",
          only[0], FIRST_NUMBER);
    second[0] = SECOND_NUMBER;
    check("  a mapping of the second page", all[NUMBERS_PER_PAGE],
          SECOND_NUMBER);
    check("  with a descriptor for reading", other[0], SECOND_NUMBER);

    check("SRQ_JET_MEM_031: a mapping for reading can't be written",
          access_code(only, true), SEGV_ACCERR);
    check("  nor its last number",
          access_code(&only[(2 * NUMBERS_PER_PAGE) - 1], true), SEGV_ACCERR);
    check("  nor with a descriptor for reading", access_code(other, true),
          SEGV_ACCERR);
    check("  the number is as before", all[0], FIRST_NUMBER);
    check("SRQ_JET_MEM_030: PROT_NONE can't be written",
          access_code(none, true), SEGV_MAPERR);
    check("  nor read", access_code(none, false), SEGV_MAPERR);
    check("  behind the view of the block",
          access_code(&only[3 * NUMBERS_PER_PAGE], false), SEGV_MAPERR);
}

static void test_mapped(int fildes)
{
    check("SRQ_JET_MEM_033: no smaller size as long as it is mapped",
          error_of(ftruncate(fildes, SOME_BYTES - 1)), EBUSY);
    check("  nor with O_TRUNC", open_error(NAME, O_RDWR | O_TRUNC, 0), EBUSY);
    check("  the size is as before", size_of(NAME), SOME_BYTES);
    check("  the same size", error_of(ftruncate(fildes, SOME_BYTES)), 0);
    check("  a larger one", error_of(ftruncate(fildes, SHARED_BYTES)), 0);
    check("  its last page",
          map_error(SHARED_BYTES - (2 * PAGE_BYTES), ALL_ACCESS, MAP_SHARED,
                    fildes, 2 * PAGE_BYTES), 0);
}

static void test_permissions(void)
{
    struct stat status;

    check("SRQ_JET_MEM_028: a new object that nobody may write to",
          shm_open("/Read_Only", O_RDWR | O_CREAT, OTHER_BIT | S_IRUSR) > 0,
          true);
    (void) stat("/Read_Only", &status);
    check("  only the permission bits count", status.st_mode & ALL_BITS,
          S_IRUSR);
    check("  it can be opened for reading",
          shm_open("/Read_Only", O_RDONLY, 0) > 0, true);
    check("  but not for writing", open_error("/Read_Only", O_RDWR, 0),
          EACCES);
    check("  nor with O_CREAT",
          open_error("/Read_Only", O_RDWR | O_CREAT, S_IRWXU), EACCES);
    check("SRQ_JET_MEM_028: one that nobody may open",
          shm_open("/Locked", O_RDWR | O_CREAT, S_IWUSR | S_IRWXO) > 0, true);
    check("  not for reading", open_error("/Locked", O_RDONLY, 0), EACCES);
    check("  nor for writing", open_error("/Locked", O_RDWR, 0), EACCES);
    check("  but stat() tells its size", size_of("/Locked"), 0);
    check("SRQ_LIBC_FILE_001: O_TRUNC without O_RDWR",
          open_error(NAME, O_RDONLY | O_TRUNC, 0), EACCES);
}

static void test_kernel(void)
{
    static const char block[MAX_NAME_LENGTH] = "Shared_RAM";
    const char *no_name = (const char *) NOWHERE;
    jet_shm_part_t part = { .offset = 0U, .length = 1U };
    jet_shm_status_t status;
    jet_shm_status_t same;
    uintptr_t address;

    check("SRQ_JET_MEM_006: no memory at the address of the name",
          jet_shm_open(no_name, 0U, 0U, &status), EFAULT);
    check("  of the status",
          jet_shm_open(block, 0U, 0U, (jet_shm_status_t *) NOWHERE), EFAULT);
    check("  of the name", jet_shm_get_status(no_name, &status), EFAULT);
    check("  of the status",
          jet_shm_get_status(block, (jet_shm_status_t *) NOWHERE), EFAULT);
    (void) jet_shm_get_status(block, &status);
    check("  the same, for its number",
          jet_shm_look(status.id, (jet_shm_status_t *) NOWHERE), EFAULT);
    check("  of the part",
          jet_shm_map(status.id, (const jet_shm_part_t *) NOWHERE, &address),
          EFAULT);
    check("  of the address",
          jet_shm_map(status.id, &part, (uintptr_t *) NOWHERE), EFAULT);
    check("SRQ_JET_MEM_032: the status by the number of the object",
          jet_shm_look(status.id, &same), 0);
    check("  the number", same.id, status.id);
    check("  the size", (int64_t) same.size, (int64_t) status.size);
    check("  the permissions", same.mode, status.mode);
    check("  that P1 may write to it", same.may_write, 1);
    check("  no object", jet_shm_look(WRONG_ID, &same), ENOENT);
    check("  a block of another partition", jet_shm_look(FOREIGN_ID, &same),
          ENOENT);
    check("SRQ_JET_MEM_030: no object",
          jet_shm_map(WRONG_ID, &part, &address), ENOENT);
    check("SRQ_JET_MEM_029: no object", jet_shm_truncate(WRONG_ID, 0U),
          ENOENT);
    check("  a block of another partition", jet_shm_truncate(FOREIGN_ID, 0U),
          ENOENT);
    part.offset = 1U;
    check("SRQ_JET_MEM_030: an offset within a page",
          jet_shm_map(status.id, &part, &address), EINVAL);
    part.offset = 0U;
    part.length = 0U;
    check("  no byte", jet_shm_map(status.id, &part, &address), EINVAL);
    part.length = 1U;
    part.purpose = JET_SHM_MAP_WRITE + 1U;
    check("  no access", jet_shm_map(status.id, &part, &address), EINVAL);
}

static void test_descriptors(void)
{
    int last = 0;
    int next = shm_open(NAME, O_RDONLY, 0);

    check("SRQ_LIBC_FILE_005: there are free descriptors", next > 0, true);
    while (next >= 0) {
        last = next;
        next = shm_open(NAME, O_RDONLY, 0);
        if ((next >= 0) && (next != (last + 1))) {
            check("  the lowest one that is free", next, last + 1);
        }
    }
    check("SRQ_LIBC_FILE_005: until there are OPEN_MAX", last, OPEN_MAX - 1);
    check("  the error", error_of(next), EMFILE);
    check("  no object is created",
          open_error("/Unused", O_RDWR | O_CREAT, S_IRWXU), EMFILE);
    check("  it isn't there", stat_error("/Unused"), ENOENT);
}

// Starts P1 again. The object Restart tells that it has happened.
static void test_start(int fildes)
{
    RETURN_CODE_TYPE ret;
    volatile uint32_t *numbers;

    (void) ftruncate(fildes, PAGE_BYTES);
    numbers = map(PAGE_LENGTH, ALL_ACCESS, fildes, 0);
    numbers[0] = FIRST_NUMBER;
    check("  it is mapped", error_of(ftruncate(fildes, 1)), EBUSY);
    SET_PARTITION_MODE(COLD_START, &ret);
    check("SET_PARTITION_MODE()", (int64_t) ret, (int64_t) NO_ERROR);
}

static void test_after_start(void)
{
    const int fildes = shm_open("/Restart", O_RDWR | O_CREAT, 0);
    const volatile uint32_t *numbers;

    check("SRQ_LIBC_FILE_005: P1 has started again, with new descriptors",
          fildes, STDERR_FILENO + 1);
    check("SRQ_JET_MEM_034: the objects are still there",
          open_error("/Restart", O_RDWR | O_CREAT | O_EXCL, S_IRWXU), EEXIST);
    check("  with their size", size_of("/Restart"), PAGE_BYTES);
    check("SRQ_JET_MEM_033: nobody has it mapped any more",
          error_of(ftruncate(fildes, PAGE_BYTES - 1)), 0);
    numbers = map(1U, PROT_READ, fildes, 0);
    check("SRQ_JET_MEM_027: and what was in them", numbers[0], FIRST_NUMBER);
    check("SRQ_JET_MEM_033: but P2 still has the other one",
          open_error(NAME, O_RDWR | O_TRUNC, 0), EBUSY);
    check("  it has its size", size_of(NAME), SHARED_BYTES);
}

static void test_first(void)
{
    const QUEUING_PORT_ID_TYPE to_p2 = create_port("TO_P2", SOURCE);
    const QUEUING_PORT_ID_TYPE to_p3 = create_port("TO_P3", SOURCE);
    const QUEUING_PORT_ID_TYPE from_p2 = create_port("FROM_P2", DESTINATION);
    const QUEUING_PORT_ID_TYPE from_p3 = create_port("FROM_P3", DESTINATION);
    volatile uint32_t *numbers;
    int fildes;
    int reader;
    int restart;

    // P2 has tried to open the object before it exists.
    await_message(from_p2);
    test_names();
    fildes = shm_open(NAME, O_RDWR | O_CREAT | O_EXCL, S_IRUSR | S_IWUSR);
    check("SRQ_LIBC_FILE_001: a new object, the first free descriptor",
          fildes, STDERR_FILENO + 1);
    check("SRQ_JET_MEM_034: it can't be created again",
          open_error(NAME, O_RDWR | O_CREAT | O_EXCL, S_IRWXU), EEXIST);
    check_status();
    check("SRQ_LIBC_FILE_003: nothing of it can be mapped",
          map_error(1U, PROT_READ, MAP_SHARED, fildes, 0), ENXIO);
    reader = shm_open(NAME, O_RDONLY | O_CREAT, 0);
    check("SRQ_LIBC_FILE_001: O_CREAT with an object that exists", reader,
          fildes + 1);
    check("  its permissions are as before",
          open_error(NAME, O_RDWR | O_TRUNC, 0), 0);
    test_size(fildes, reader);
    test_map_mistakes(fildes, reader);
    test_access(fildes, reader);
    test_mapped(fildes);
    test_permissions();
    test_kernel();

    // P2 reads what this partition has written.
    numbers = map(SHARED_BYTES, ALL_ACCESS, fildes, 0);
    send_message(to_p2);
    await_message(from_p2);
    numbers[0] = NEW_NUMBER;
    send_message(to_p2);
    await_message(from_p2);
    send_message(to_p3);
    await_message(from_p3);
    check("SRQ_JET_MEM_007: P3 has written into the block",
          numbers[2 * NUMBERS_PER_PAGE], NUMBER_OF_P3);

    restart = shm_open("/Restart", O_RDWR | O_CREAT, S_IRWXU);
    if (restart > 0) {
        test_start(restart);
    }
}

int main(void)
{
    const struct sigaction action = {
        .sa_sigaction = catch_fault,
        .sa_flags = SA_SIGINFO
    };

    check("sigaction()", sigaction(SIGSEGV, &action, NULL), 0);
    if (size_of("/Restart") < 0) {
        test_first();
    }
    test_after_start();
    test_descriptors();
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
