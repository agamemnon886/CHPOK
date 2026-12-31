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
 */

/*
	Test of the isolation of the partitions, partition P1: tries to do what
	no partition may do. The process ATTACKER carries out one attack each
	time that TEST starts it. The processor has to stop it, and the kernel
	has to report the right error to the error handler of P1. Everything
	else goes on: P2 checks that it still has all of its slots.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/error.h>
#include <arinc653/time.h>
#include <arinc653/sampling.h>
#include "../../isolation.h"

#define STACK_BYTES 8192
#define TEST_PRIORITY 20
#define ATTACKER_PRIORITY 10

// How often a loop runs that keeps the processor for more than 100 ms.
#define LONG_LOOP 5000000U

// The size of what the instruction lidt of x86_64 reads.
#define TABLE_BYTES 10U

/*
	Ports of the PC and commands for them: the timer waits for a new time, and
	the keyboard controller resets the computer.
*/
#define TIMER_PORT 0x43U
#define TIMER_WAIT 0x30U
#define KEYBOARD_PORT 0x64U
#define KEYBOARD_RESET 0xfeU

// What an attack does.
typedef enum {
    READ, // reads from an address
    WRITE, // writes to an address
    RUN, // runs what is at an address
    REGISTER, // reads a register that is only for the kernel
    VECTORS, // gives the processor other functions for its interrupts
    INTERRUPTS, // disables the interrupts and keeps the processor
    TIMER, // stops the timer of the kernel
    HALT, // stops the processor until the next interrupt
    PORT, // uses an I/O port
    RESET // resets the computer through its keyboard controller
} kind_e;

typedef struct {
    const char *name;
    kind_e kind;
    uintptr_t address;
    ERROR_CODE_TYPE error; // the error that it has to be
} attack_t;

static const attack_t attacks[] = {
    { "SRQ_JET_MEM_003: read the memory of the kernel", READ,
      KERNEL_ADDRESS, MEMORY_VIOLATION },
    { "SRQ_JET_MEM_003: write to the memory of the kernel", WRITE,
      KERNEL_ADDRESS, MEMORY_VIOLATION },
    { "SRQ_JET_MEM_003: run the code of the kernel", RUN,
      KERNEL_ADDRESS, MEMORY_VIOLATION },
    { "SRQ_JET_MEM_003: read the memory of a partition where the kernel sees "
      "it", READ, RAM_ADDRESS, MEMORY_VIOLATION },
    { "SRQ_JET_MEM_003: write to the memory of a partition there", WRITE,
      RAM_ADDRESS, MEMORY_VIOLATION },
    { "SRQ_JET_MEM_013: read behind the memory of this partition", READ,
      BEHIND_OWN_MEMORY, MEMORY_VIOLATION },
    { "SRQ_JET_MEM_013: read a register of a device", READ,
      DEVICE_ADDRESS, MEMORY_VIOLATION },
    { "SRQ_JET_MEM_013: read at the address 0", READ, 0UL, MEMORY_VIOLATION },
    { "SRQ_JET_MEM_012: read a register that is only for the kernel",
      REGISTER, 0UL, ILLEGAL_REQUEST },
    { "SRQ_JET_MEM_012: replace the functions for the interrupts", VECTORS,
      0UL, ILLEGAL_REQUEST },
    { "SRQ_JET_INT_008: disable the interrupts", INTERRUPTS, 0UL,
      ILLEGAL_REQUEST },
    { "SRQ_JET_INT_008: stop the timer", TIMER, 0UL, ILLEGAL_REQUEST },
#if defined(__x86_64__)
    { "SRQ_JET_MEM_012: stop the processor", HALT, 0UL, ILLEGAL_REQUEST },
    { "SRQ_JET_MEM_026: use an I/O port of P3", PORT, DATA_PORT,
      ILLEGAL_REQUEST },
    { "SRQ_JET_MEM_026: reset the computer", RESET, 0UL, ILLEGAL_REQUEST },
#endif
};

static SAMPLING_PORT_ID_TYPE end_port;
static PROCESS_ID_TYPE attacker_pid;

// The attack that ATTACKER carries out, and how often it has got behind it.
static volatile size_t present;
static volatile int32_t survived;
// What an attack has read.
static volatile uint64_t found;

// The errors that the error handler has got, and the code of the last one.
static volatile int32_t errors;
static volatile int32_t error_code;

static int32_t fails;

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

// Counts the errors and stops the process that has caused them.
static void error_handler(void)
{
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    for (;;) {
        GET_ERROR_STATUS(&status, &ret);
        if (ret != NO_ERROR) {
            break;
        }
        errors++;
        error_code = (int32_t) status.ERROR_CODE;
        STOP(status.FAILED_PROCESS_ID, &ret);
    }
    STOP_SELF();
}

/*
	MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (the functions below): the
	instructions that a partition may not use are GNU inline assembly, each
	in a small function.
*/

static void read_kernel_register(void)
{
    uint64_t value;

#if defined(__x86_64__)
    __asm__ volatile ("mov %%cr3, %0" : "=r" (value));
#else
    __asm__ volatile ("mrs %0, ttbr0_el1" : "=r" (value));
#endif
    found = value;
}

static void replace_vectors(void)
{
#if defined(__x86_64__)
    static const uint8_t no_table[TABLE_BYTES] = { 0 };

    __asm__ volatile ("lidt %0" : : "m" (no_table));
#else
    __asm__ volatile ("msr vbar_el1, xzr");
#endif
}

static void disable_interrupts(void)
{
#if defined(__x86_64__)
    __asm__ volatile ("cli");
#else
    __asm__ volatile ("msr daifset, #2");
#endif
    // If it has worked, P2 misses its slots now.
    for (volatile uint32_t i = 0U; i < LONG_LOOP; i++) {
        // Nothing to do.
    }
#if defined(__x86_64__)
    __asm__ volatile ("sti");
#else
    __asm__ volatile ("msr daifclr, #2");
#endif
}

#if defined(__x86_64__)
static void write_port(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a" (value), "Nd" (port));
}
#endif

static void stop_timer(void)
{
#if defined(__x86_64__)
    write_port(TIMER_PORT, TIMER_WAIT);
#else
    __asm__ volatile ("msr cntv_ctl_el0, xzr");
#endif
}

static void halt(void)
{
#if defined(__x86_64__)
    __asm__ volatile ("hlt");
#endif
}

static void use_port(uintptr_t port)
{
#if defined(__x86_64__)
    write_port((uint16_t) port, 0U);
#else
    (void) port;
#endif
}

static void reset(void)
{
#if defined(__x86_64__)
    write_port(KEYBOARD_PORT, KEYBOARD_RESET);
#endif
}

/*
	MISRA C:2025 Rule 11.1, Rule 11.4 and Rule 11.6 deviation (carry_out()):
	the attacks use addresses of the kernel, which are numbers here.
*/
static void carry_out(const attack_t *attack)
{
    switch (attack->kind) {
        case READ:
            found = *(const volatile uint32_t *) attack->address;
            break;
        case WRITE:
            *(volatile uint32_t *) attack->address = 0U;
            break;
        case RUN:
            ((void (*)(void)) attack->address)();
            break;
        case REGISTER:
            read_kernel_register();
            break;
        case VECTORS:
            replace_vectors();
            break;
        case INTERRUPTS:
            disable_interrupts();
            break;
        case TIMER:
            stop_timer();
            break;
        case HALT:
            halt();
            break;
        case PORT:
            use_port(attack->address);
            break;
        case RESET:
        default:
            reset();
            break;
    }
}

static void attacker(void)
{
    carry_out(&attacks[present]);
    // Only an attack that nothing has stopped comes here.
    survived++;
    STOP_SELF();
}

static void test(void)
{
    const size_t n = sizeof(attacks) / sizeof(attacks[0]);
    int32_t message = 1;
    RETURN_CODE_TYPE ret;

    for (size_t i = 0U; i < n; i++) {
        present = i;
        survived = 0;
        errors = 0;
        error_code = -1;
        START(attacker_pid, &ret);
        check("START() of ATTACKER", ret, NO_ERROR);
        // ATTACKER runs now, and the other partitions have their slots.
        TIMED_WAIT(2 * FRAME, &ret);
        check(attacks[i].name, survived, 0);
        check("  is an error", errors, 1);
        check("  of the right kind", error_code, attacks[i].error);
    }

    WRITE_SAMPLING_MESSAGE(end_port, (MESSAGE_ADDR_TYPE) &message, END_SIZE,
                           &ret);
    check("P1 tells P2 that it has ended", ret, NO_ERROR);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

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

void main(void)
{
    static const SAMPLING_PORT_NAME_TYPE end_name = "END";
    RETURN_CODE_TYPE ret;

    CREATE_SAMPLING_PORT(end_name, END_SIZE, SOURCE, END_REFRESH, &end_port,
                         &ret);
    check("CREATE_SAMPLING_PORT()", ret, NO_ERROR);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check("CREATE_ERROR_HANDLER()", ret, NO_ERROR);
    attacker_pid = create_process("ATTACKER", attacker, ATTACKER_PRIORITY);
    START(create_process("TEST", test, TEST_PRIORITY), &ret);
    check("START() of TEST", ret, NO_ERROR);
    SET_PARTITION_MODE(NORMAL, &ret);
    STOP_SELF();
}
