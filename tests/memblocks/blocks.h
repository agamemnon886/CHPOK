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
 * characters; the block Flash.
 */

/*
 * The memory blocks of the test (config-<board>.xml), for both partitions, and
 * the registers of its device: the HPET on x86_64, the PL031 on arm64. QEMU has
 * both without an option, and JetOS uses neither. The same is true of the flash
 * memory, a second device.
 */
#ifndef TESTS_MEMBLOCKS_BLOCKS_H
#define TESTS_MEMBLOCKS_BLOCKS_H

#include <stdint.h>

/* The addresses of the blocks in the partitions, and their sizes. The size of
 * the shared RAM is not a multiple of the page size. */
#define RAM_ADDRESS 0xe0000000UL
#define RAM_SIZE 0x1800U
#define DEVICE_ADDRESS 0xe1000000UL
#define DEVICE_SIZE 0x1000U
#define FLASH_ADDRESS 0xe3000000UL
#define FLASH_SIZE 0x1000U
#define P1_RAM_ADDRESS 0xe2000000UL
#define P1_RAM_SIZE 0x1000U
#define P1_RAM_WORDS (P1_RAM_SIZE / sizeof(uint32_t))

/* The name of the block that only P1 has. It is as long as a name can be: a
 * MEMORY_BLOCK_NAME_TYPE has no room for a 0 behind it. */
#define P1_RAM_NAME "RAM_that_only_partition_P1_has"

/* The shared RAM as 32-bit words. P1 writes PATTERN(i) to the word i, and
 * RAM_READY to the last word when all others are written. */
#define RAM_WORDS (RAM_SIZE / sizeof(uint32_t))
#define PATTERN(i) (0xa5000000U + (uint32_t) (i))
#define RAM_READY 0x600df1a6U

/* The index of the 32-bit register at an offset in the block. */
#define REG(offset) ((offset) / sizeof(uint32_t))

#ifdef __x86_64__

/* General Capabilities and ID: the vendor is Intel. */
#define DEVICE_ID REG(0x000U)
#define DEVICE_ID_MASK 0xffff0000U
#define DEVICE_ID_VALUE 0x80860000U

/* General Configuration: the main counter runs while bit 0 is 1. */
#define HPET_CONFIG REG(0x010U)
#define HPET_ENABLE 1U

/* The low half of the main counter, and that of the comparator of the timer 0,
 * whose bits are all 1 after a reset. */
#define HPET_COUNTER REG(0x0f0U)
#define HPET_COMPARATOR REG(0x108U)

#else

/* RTCPeriphID0: the low byte of the part number (0x031). */
#define DEVICE_ID REG(0xfe0U)
#define DEVICE_ID_MASK 0x000000ffU
#define DEVICE_ID_VALUE 0x00000031U

/* The time in seconds, which QEMU sets to that of the host, and the register
 * that sets it. */
#define RTC_DATA REG(0x000U)
#define RTC_LOAD REG(0x008U)

/* A time that every host is past (September 2001), and the one that the test
 * sets, which is before it. */
#define RTC_PAST 1000000000U
#define RTC_TEST 12345678U

#endif

#endif
