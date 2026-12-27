/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-12-27: the name of P1's block has 30
 * characters; memcpy(), memmove() and memset() with the memory of a device.
 */

/*
 * Test of memory blocks, partition P1: it may write to every block. It checks
 * that a block of RAM is cleared and writes a pattern for P2, and that the
 * memory of a device is the device itself: its identification can be read, the
 * kernel has not cleared its registers, and what the partition writes has an
 * effect in the device. It also copies from and to a flash memory, which is
 * mapped as the memory of a device, too.
 *
 * MISRA C:2025 Rule 11.1, Rule 11.4 and Rule 11.5 deviation (this file): ARINC
 * 653 takes the function of a process as a SYSTEM_ADDRESS_TYPE. The address of
 * a block is compared with that of the configuration as a number, and the
 * block, which is aligned to a page, is read and written as 32-bit words.
 *
 * The last line is "P1 DONE: <n> failure(s)" (see tests/README).
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/memblocks.h>
#include "../../blocks.h"

#define STACK_BYTES 8192

/* memcpy(), memmove() and memset() are called for each place in a word of 8
 * bytes, and with up to MOST bytes: four blocks of 16 bytes. */
#define PLACES 8U
#define MOST 64U

/* The command that lets a flash memory show its contents. It does so already:
 * the command changes nothing. The BIOS of x86_64 can't be written at all. */
#define FLASH_READ 0xff

static int32_t fails;

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST P1 %s: PASS\n", name);
    } else {
        (void) printf("TEST P1 %s: FAIL (got 0x%llx, want 0x%llx)\n", name,
                      (unsigned long long) got, (unsigned long long) want);
        fails++;
    }
}

/* Checks what the kernel says about a block, and returns its address. */
static void *check_status(const MEMORY_BLOCK_NAME_TYPE name, uintptr_t address,
                          uint32_t size, MEMORY_BLOCK_MODE_TYPE mode)
{
    MEMORY_BLOCK_STATUS_TYPE status = { NULL, MB_READ, 0 };
    RETURN_CODE_TYPE ret;

    /* A name of 30 characters has no 0 at its end. */
    (void) printf("P1 block %.*s\n", (int) MAX_NAME_LENGTH, name);
    GET_MEMORY_BLOCK_STATUS(name, &status, &ret);
    check("SRQ_JET_MEM_005: GET_MEMORY_BLOCK_STATUS()", ret, NO_ERROR);
    check("SRQ_JET_MEM_004: the address of the block",
          (int64_t) (uintptr_t) status.MEMORY_BLOCK_ADDR, (int64_t) address);
    check("SRQ_JET_MEM_004: its size", status.MEMORY_BLOCK_SIZE, size);
    check("SRQ_JET_MEM_004: its access", status.MEMORY_BLOCK_MODE, mode);
    return status.MEMORY_BLOCK_ADDR;
}

/* Creates a process; returns its ID. */
static PROCESS_ID_TYPE create_process(const char *name, void (*entry)(void),
                                      PRIORITY_TYPE priority)
{
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = priority,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) entry,
    };

    (void) snprintf(attrs.NAME, sizeof(attrs.NAME), "%s", name);
    CREATE_PROCESS(&attrs, &pid, &ret);
    check("CREATE_PROCESS()", ret, NO_ERROR);
    return pid;
}

/* Checks that a block of RAM has only zeros, as at first. */
static void test_ram(const char *name, volatile uint32_t *ram, uint32_t words)
{
    uint32_t other = 0U;

    for (uint32_t i = 0U; i < words; i++) {
        if (ram[i] != 0U) {
            other++;
        }
    }
    check(name, other, 0);
}

/* Writes the pattern for P2, and tells it at the end. */
static void write_pattern(volatile uint32_t *ram)
{
    for (uint32_t i = 0U; i < (RAM_WORDS - 1U); i++) {
        ram[i] = PATTERN(i);
    }
    ram[RAM_WORDS - 1U] = RAM_READY;
}

#ifdef __x86_64__

#define MS 1000000LL /* SYSTEM_TIME_TYPE is in ns */

/* The HPET: its counter runs only while the partition lets it. */
static void test_device(volatile uint32_t *regs)
{
    RETURN_CODE_TYPE ret;
    uint32_t before;

    check("SRQ_JET_MEM_023: the comparator of the HPET is as after a reset",
          regs[HPET_COMPARATOR], UINT32_MAX);

    regs[HPET_CONFIG] = HPET_ENABLE;
    before = regs[HPET_COUNTER];
    TIMED_WAIT(MS, &ret);
    check("SRQ_JET_MEM_022: the counter of the HPET runs when it is enabled",
          regs[HPET_COUNTER] != before, 1);

    regs[HPET_CONFIG] = 0U;
    before = regs[HPET_COUNTER];
    TIMED_WAIT(MS, &ret);
    check("SRQ_JET_MEM_022: the counter stands still when it is disabled",
          regs[HPET_COUNTER], before);
}

#else

/* The PL031: it shows the time that the partition has set. */
static void test_device(volatile uint32_t *regs)
{
    check("SRQ_JET_MEM_023: the clock has the time of the host",
          regs[RTC_DATA] > RTC_PAST, 1);

    regs[RTC_LOAD] = RTC_TEST;
    check("SRQ_JET_MEM_022: the clock has the time that was set, or a second"
          " more", (regs[RTC_DATA] - RTC_TEST) <= 1U, 1);
}

#endif

/*
 * Copies from and to the flash memory. On arm64, an unaligned access to the
 * memory of a device faults: memcpy(), memmove() and memset() must not make
 * any, whatever the addresses are. After a fault, P1 doesn't come to its last
 * line.
 */
static void test_flash(uint8_t *flash)
{
    /* Fewer than 4 bytes, a block, one with bytes around it, and more. */
    static const size_t lengths[] = { 1U, 3U, 16U, 21U, 40U, MOST };
    static uint8_t contents[PLACES + MOST];
    static uint8_t command[PLACES + MOST];
    static uint8_t ram[PLACES + MOST];
    uint32_t wrong = 0U;

    for (size_t i = 0U; i < sizeof(contents); i++) {
        contents[i] = flash[i];
        command[i] = FLASH_READ;
    }

    for (size_t l = 0U; l < (sizeof(lengths) / sizeof(lengths[0])); l++) {
        for (size_t i = 0U; i < (PLACES * PLACES); i++) {
            size_t from = i / PLACES;
            size_t to = i % PLACES;

            (void) memcpy(&ram[to], &flash[from], lengths[l]);
            for (size_t k = 0U; k < lengths[l]; k++) {
                if (ram[to + k] != contents[from + k]) {
                    wrong++;
                }
                ram[to + k] = 0U;
            }
            (void) memmove(&ram[to], &flash[from], lengths[l]);
            for (size_t k = 0U; k < lengths[l]; k++) {
                if (ram[to + k] != contents[from + k]) {
                    wrong++;
                }
            }
            (void) memcpy(&flash[to], &command[from], lengths[l]);
            (void) memmove(&flash[to], &command[from], lengths[l]);
        }
        for (size_t to = 0U; to < PLACES; to++) {
            (void) memset(&flash[to], FLASH_READ, lengths[l]);
        }
    }
    check("SRQ_LIBC_STRING_003, SRQ_LIBC_STRING_005: wrong bytes copied from"
          " the memory of a device", wrong, 0);

    wrong = 0U;
    for (size_t i = 0U; i < sizeof(contents); i++) {
        if (flash[i] != contents[i]) {
            wrong++;
        }
    }
    check("SRQ_LIBC_STRING_006: bytes of the flash memory that have changed",
          wrong, 0);
}

static void test_process(void)
{
    static const MEMORY_BLOCK_NAME_TYPE shared_name = "Shared_RAM";
    static const MEMORY_BLOCK_NAME_TYPE device_name = "Device";
    static const MEMORY_BLOCK_NAME_TYPE flash_name = "Flash";
    MEMORY_BLOCK_NAME_TYPE p1_name;

    (void) memcpy(p1_name, P1_RAM_NAME, sizeof(p1_name));
    volatile uint32_t *regs = (volatile uint32_t *) check_status(
        device_name, DEVICE_ADDRESS, DEVICE_SIZE, MB_READ_WRITE);
    volatile uint32_t *p1_ram = (volatile uint32_t *) check_status(
        p1_name, P1_RAM_ADDRESS, P1_RAM_SIZE, MB_READ_WRITE);
    volatile uint32_t *ram = (volatile uint32_t *) check_status(
        shared_name, RAM_ADDRESS, RAM_SIZE, MB_READ_WRITE);
    uint8_t *flash = (uint8_t *) check_status(flash_name, FLASH_ADDRESS,
                                              FLASH_SIZE, MB_READ_WRITE);

    test_ram("HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03: words of P1_RAM that are"
             " not 0", p1_ram, P1_RAM_WORDS);
    test_ram("HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03: words of Shared_RAM that"
             " are not 0", ram, RAM_WORDS);
    write_pattern(ram);
    test_ram("HLRQ_SPACE_JA_MEMORY_BLOCK_PLACE_03: words of P1_RAM that are"
             " not 0 after a write to Shared_RAM", p1_ram, P1_RAM_WORDS);

    check("SRQ_JET_MEM_021: the identification of the device",
          regs[DEVICE_ID] & DEVICE_ID_MASK, DEVICE_ID_VALUE);
    test_device(regs);
    test_flash(flash);

    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

void main(void)
{
    RETURN_CODE_TYPE ret;

    START(create_process("TEST", test_process, 10), &ret);
    check("START()", ret, NO_ERROR);
    SET_PARTITION_MODE(NORMAL, &ret);
    /* Reached only if the partition could not go to NORMAL mode. */
    check("SET_PARTITION_MODE(NORMAL)", ret, NO_ERROR);
    STOP_SELF();
}
