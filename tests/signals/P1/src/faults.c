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

// The checks of the mistakes that become signals, and of the registers.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.

	MISRA C:2025 Rule 21.4 deviation (this file): longjmp() is the only way
	out of a function that handles a mistake which can't be corrected.

	MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (this file): only assembly
	code makes some of the mistakes, or sees all registers.

	MISRA C:2025 Rule 11.1, Rule 11.4 and Rule 11.6 deviation (this file):
	an address in a siginfo_t is compared with those of the partition, and
	the test uses wrong ones.

	MISRA C:2025 Rule 21.3 and Rule 21.8 deviation (this file): a signal can
	interrupt malloc() and free(), and the test calls abort().
*/

#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arinc653/error.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include "signals.h"

// Nothing is mapped at this address.
#define NOWHERE 0x10U
// The memory blocks of config.xml: P1 may only read one, and only P2 has one.
#define READ_ONLY_BLOCK 0xe0000000U
#define FOREIGN_BLOCK 0xe0002000U
#define BLOCK_BYTES 0x1000U
// How often a signal comes while a thread computes.
#define ROUNDS 300
// How long the thread computes in between: a little longer each time.
#define ROUND_TIME (MILLISECOND / 50)
#define ROUND_STEP 137

static jmp_buf before;
static siginfo_t fault_info;
static ucontext_t fault_context;
static volatile int32_t handled;
// Whether the function returns, instead of going back to before.
static bool returns;

static void catch_fault(int signo, siginfo_t *info, void *context)
{
    // MISRA C:2025 Rule 11.5 deviation: the standard says so.
    const ucontext_t *interrupted = context;

    fault_info = *info;
    fault_context = *interrupted;
    handled++;
    if (!returns) {
        longjmp(before, signo);
    }
}

static void let_catch(int signo)
{
    const struct sigaction action = {
        .sa_sigaction = catch_fault,
        .sa_flags = SA_SIGINFO
    };

    check("  sigaction()", sigaction(signo, &action, NULL), 0);
}

static void set_default(int signo)
{
    const struct sigaction action = { .sa_handler = SIG_DFL };

    check("  sigaction()", sigaction(signo, &action, NULL), 0);
}

// Checks the signal of a mistake: its number, its code and the address.
static void check_fault(const char *name, int signo, int want, int code)
{
    check(name, signo, want);
    check("  si_signo", fault_info.si_signo, want);
    check("  si_code", fault_info.si_code, code);
}

static void unblock(sigset_t set)
{
    (void) pthread_sigmask(SIG_UNBLOCK, &set, NULL);
}

// Writes to an address, and checks the code of the signal.
static void check_write(const char *name, uintptr_t address, int code)
{
    int signo;

    unblock(set_of(SIGSEGV));
    signo = setjmp(before);
    if (signo == 0) {
        *(volatile uint32_t *) address = 1U;
    }
    check_fault(name, signo, SIGSEGV, code);
    check("  si_addr", (uintptr_t) fault_info.si_addr == address, true);
}

static void test_memory(void)
{
    // No instruction can be executed on a stack.
    uint32_t data[4] = { 0U, 0U, 0U, 0U };
    int signo;

    let_catch(SIGSEGV);
    check_write("SRQ_LIBC_SIGNAL_034: an address without memory", NOWHERE,
                SEGV_MAPERR);
    check_write("SRQ_LIBC_SIGNAL_034: a block that may only be read",
                READ_ONLY_BLOCK, SEGV_ACCERR);
    check_write("  its end", READ_ONLY_BLOCK + BLOCK_BYTES - sizeof(uint32_t),
                SEGV_ACCERR);
    check_write("SRQ_LIBC_SIGNAL_034: the address behind it",
                READ_ONLY_BLOCK + BLOCK_BYTES, SEGV_MAPERR);
    check_write("SRQ_LIBC_SIGNAL_034: a block of another partition",
                FOREIGN_BLOCK, SEGV_MAPERR);

    // The signal is still blocked after longjmp().
    unblock(set_of(SIGSEGV));
    signo = setjmp(before);
    if (signo == 0) {
        ((void (*)(void)) (uintptr_t) data)();
    }
    check_fault("SRQ_LIBC_SIGNAL_034: memory that isn't for instructions",
                signo, SIGSEGV, SEGV_ACCERR);
    check("  si_addr", fault_info.si_addr == (void *) data, true);
}

#if defined(__x86_64__)
static void divide(void)
{
    __asm__ volatile ("xorl %%ecx, %%ecx\n\tdivl %%ecx" : : :
                      "eax", "ecx", "edx", "cc");
}

static void break_off(void)
{
    __asm__ volatile ("int3");
}

static void do_illegal(void)
{
    // The condition is always false: it only lets the function go on.
    __asm__ volatile ("xorl %%eax, %%eax\n\tjnz 1f\n\tud2\n1:" : : :
                      "eax", "cc");
}

static void test_processor(void)
{
    int signo;

    let_catch(SIGFPE);
    unblock(set_of(SIGFPE));
    signo = setjmp(before);
    if (signo == 0) {
        divide();
    }
    check_fault("SRQ_LIBC_SIGNAL_034: a division by zero", signo, SIGFPE,
                FPE_INTDIV);
    check("  si_addr is the instruction",
          (uint64_t) fault_info.si_addr == fault_context.uc_mcontext.__pc,
          true);
    set_default(SIGFPE);

    // The processor doesn't say which address it is.
    unblock(set_of(SIGSEGV));
    signo = setjmp(before);
    if (signo == 0) {
        *(volatile uint32_t *) 0x5a5a5a5a5a5a5a5aU = 1U;
    }
    check_fault("SRQ_LIBC_SIGNAL_034: an address that isn't canonical", signo,
                SIGSEGV, SEGV_MAPERR);
    check("  si_addr", fault_info.si_addr == NULL, true);
}
#else
static void break_off(void)
{
    // The condition is always false, as in do_illegal().
    __asm__ volatile ("cbnz xzr, 1f\n\tbrk #1\n1:");
}

static void do_illegal(void)
{
    // The condition is always false: it only lets the function go on.
    __asm__ volatile ("cbnz xzr, 1f\n\tudf #0\n1:");
}

static void test_processor(void)
{
    uint32_t data[2] = { 0U, 0U };
    int signo;

    let_catch(SIGBUS);
    unblock(set_of(SIGBUS));
    signo = setjmp(before);
    if (signo == 0) {
        // No instruction can have this address.
        ((void (*)(void)) ((uintptr_t) do_illegal + 2U))();
    }
    check_fault("SRQ_LIBC_SIGNAL_034: a wrong address of an instruction",
                signo, SIGBUS, BUS_ADRALN);
    unblock(set_of(SIGBUS));
    signo = setjmp(before);
    if (signo == 0) {
        // This instruction needs an address that is a multiple of 4.
        __asm__ volatile ("ldxr w10, [%0]" : : "r" ((uintptr_t) data + 1U) :
                          "x10");
    }
    check_fault("SRQ_LIBC_SIGNAL_034: a wrong address of a number", signo,
                SIGBUS, BUS_ADRALN);
    check("  si_addr",
          (uintptr_t) fault_info.si_addr == ((uintptr_t) data + 1U), true);
    set_default(SIGBUS);
}
#endif

static void test_instruction(void)
{
    int signo;

    let_catch(SIGILL);
    unblock(set_of(SIGILL));
    signo = setjmp(before);
    if (signo == 0) {
        do_illegal();
    }
    check_fault("SRQ_LIBC_SIGNAL_034: an illegal instruction", signo, SIGILL,
                ILL_ILLOPC);
    check("  si_addr is the instruction",
          (uint64_t) fault_info.si_addr == fault_context.uc_mcontext.__pc,
          true);
    set_default(SIGILL);
}

// Writes to an address without memory, as a thread.
static void write_nowhere(void)
{
    *(volatile uint32_t *) NOWHERE = 1U;
}

// The same, while no signal can interrupt the thread.
static void write_nowhere_alone(void)
{
    kshd.tshd[kshd.current_thread_id].signals_on = 0U;
    write_nowhere();
}

/*
	Lets A do something for which the health monitor calls the error
	handler, which stops A.
*/
static void check_error_of_a(const char *name, void (*function)(void),
                             ERROR_CODE_TYPE code)
{
    worker_t *a = worker_of('A');

    a->function = function;
    seen.errors = 0;
    seen.message[0] = '\0';
    start('A', LOW, "f");
    settle();
    check(name, seen.errors, 1);
    check("  the error", seen.code, (int64_t) code);
    check("  of A", (int64_t) seen.failed, (int64_t) process_of(a));
    start_again('A');
}

static void test_monitor(void)
{
    handled = 0;
    let_catch(SIGSEGV);
    // A blocks all signals.
    check_error_of_a("SRQ_LIBC_SIGNAL_035: the thread blocks the signal",
                     write_nowhere, APPLICATION_ERROR);
    check("  the message", strcmp(seen.message, "Signal 11"), 0);
    worker_of('A')->set = set_of(SIGSEGV);
    start('A', LOW, "u");
    settle();
    check_error_of_a("SRQ_JET_SIG_002: no signal can come",
                     write_nowhere_alone, MEMORY_VIOLATION);
    // A breakpoint, but there is no debugger.
    let_catch(SIGBUS);
    check_error_of_a("SRQ_JET_SIG_008: an exception that is no signal",
                     break_off, ILLEGAL_REQUEST);
    set_default(SIGBUS);
    set_default(SIGSEGV);
    check_error_of_a("SRQ_JET_SIG_008: no function handles it",
                     write_nowhere, MEMORY_VIOLATION);
    check("  no function was called", handled, 0);
    empty_log();
}

/*
	The registers of a thread. store_registers() gives them the numbers of
	an object, waits, and stores them in another one. The function that
	handles a signal calls it, too, with other numbers.

	First come the floating-point registers, two numbers for each, then the
	general ones. The last number is 1 if the carry flag is still set (and
	2 on x86_64 if the bytes below the stack pointer have changed).
*/
#if defined(__x86_64__)
#define NUMBERS ((16U * 2U) + 11U + 1U)
#else
#define NUMBERS ((32U * 2U) + 24U + 1U)
#endif

typedef struct {
    uint64_t numbers[NUMBERS];
} registers_t;

#if defined(__x86_64__)
static void store_registers(const registers_t *from, registers_t *to,
                            uint64_t rounds)
{
    __asm__ volatile (
        "movdqu 0(%%rdi), %%xmm0\n\tmovdqu 16(%%rdi), %%xmm1\n\t"
        "movdqu 32(%%rdi), %%xmm2\n\tmovdqu 48(%%rdi), %%xmm3\n\t"
        "movdqu 64(%%rdi), %%xmm4\n\tmovdqu 80(%%rdi), %%xmm5\n\t"
        "movdqu 96(%%rdi), %%xmm6\n\tmovdqu 112(%%rdi), %%xmm7\n\t"
        "movdqu 128(%%rdi), %%xmm8\n\tmovdqu 144(%%rdi), %%xmm9\n\t"
        "movdqu 160(%%rdi), %%xmm10\n\tmovdqu 176(%%rdi), %%xmm11\n\t"
        "movdqu 192(%%rdi), %%xmm12\n\tmovdqu 208(%%rdi), %%xmm13\n\t"
        "movdqu 224(%%rdi), %%xmm14\n\tmovdqu 240(%%rdi), %%xmm15\n\t"
        "movq 256(%%rdi), %%rax\n\tmovq 264(%%rdi), %%rbx\n\t"
        "movq 272(%%rdi), %%rdx\n\tmovq 280(%%rdi), %%r8\n\t"
        "movq 288(%%rdi), %%r9\n\tmovq 296(%%rdi), %%r10\n\t"
        "movq 304(%%rdi), %%r11\n\tmovq 312(%%rdi), %%r12\n\t"
        "movq 320(%%rdi), %%r13\n\tmovq 328(%%rdi), %%r14\n\t"
        "movq 336(%%rdi), %%r15\n\t"
        // The bytes below the stack pointer belong to the function, too.
        "movq %%rax, -8(%%rsp)\n\tmovq %%rax, -128(%%rsp)\n\t"
        // The loop doesn't change the carry flag.
        "stc\n1:\n\tdecq %%rcx\n\tjnz 1b\n\t"
        "movq $0, 344(%%rsi)\n\tjnc 2f\n\tmovq $1, 344(%%rsi)\n2:\n\t"
        "cmpq %%rax, -8(%%rsp)\n\tjne 3f\n\t"
        "cmpq %%rax, -128(%%rsp)\n\tje 4f\n"
        "3:\n\tmovq $2, 344(%%rsi)\n4:\n\t"
        "movq %%rax, 256(%%rsi)\n\tmovq %%rbx, 264(%%rsi)\n\t"
        "movq %%rdx, 272(%%rsi)\n\tmovq %%r8, 280(%%rsi)\n\t"
        "movq %%r9, 288(%%rsi)\n\tmovq %%r10, 296(%%rsi)\n\t"
        "movq %%r11, 304(%%rsi)\n\tmovq %%r12, 312(%%rsi)\n\t"
        "movq %%r13, 320(%%rsi)\n\tmovq %%r14, 328(%%rsi)\n\t"
        "movq %%r15, 336(%%rsi)\n\t"
        "movdqu %%xmm0, 0(%%rsi)\n\tmovdqu %%xmm1, 16(%%rsi)\n\t"
        "movdqu %%xmm2, 32(%%rsi)\n\tmovdqu %%xmm3, 48(%%rsi)\n\t"
        "movdqu %%xmm4, 64(%%rsi)\n\tmovdqu %%xmm5, 80(%%rsi)\n\t"
        "movdqu %%xmm6, 96(%%rsi)\n\tmovdqu %%xmm7, 112(%%rsi)\n\t"
        "movdqu %%xmm8, 128(%%rsi)\n\tmovdqu %%xmm9, 144(%%rsi)\n\t"
        "movdqu %%xmm10, 160(%%rsi)\n\tmovdqu %%xmm11, 176(%%rsi)\n\t"
        "movdqu %%xmm12, 192(%%rsi)\n\tmovdqu %%xmm13, 208(%%rsi)\n\t"
        "movdqu %%xmm14, 224(%%rsi)\n\tmovdqu %%xmm15, 240(%%rsi)\n\t"
        : "+c" (rounds) : "D" (from), "S" (to)
        : "rax", "rbx", "rdx", "r8", "r9", "r10", "r11", "r12", "r13", "r14",
          "r15", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6",
          "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14",
          "xmm15", "cc", "memory");
}
#else
static void store_registers(const registers_t *from, registers_t *to,
                            uint64_t rounds)
{
    register uint64_t x0 __asm__("x0") = (uint64_t) from;
    register uint64_t x1 __asm__("x1") = (uint64_t) to;
    register uint64_t x2 __asm__("x2") = rounds;

    // The registers that belong to the caller are saved here, not by clang.
    __asm__ volatile (
        "sub sp, sp, #144\n\tstp x19, x20, [sp]\n\tstp x21, x22, [sp, #16]\n\t"
        "stp x23, x24, [sp, #32]\n\tstp x25, x26, [sp, #48]\n\t"
        "stp x27, x28, [sp, #64]\n\tstp d8, d9, [sp, #80]\n\t"
        "stp d10, d11, [sp, #96]\n\tstp d12, d13, [sp, #112]\n\t"
        "stp d14, d15, [sp, #128]\n\t"
        "ldp q0, q1, [%[from]]\n\tldp q2, q3, [%[from], #32]\n\t"
        "ldp q4, q5, [%[from], #64]\n\tldp q6, q7, [%[from], #96]\n\t"
        "ldp q8, q9, [%[from], #128]\n\tldp q10, q11, [%[from], #160]\n\t"
        "ldp q12, q13, [%[from], #192]\n\tldp q14, q15, [%[from], #224]\n\t"
        "ldp q16, q17, [%[from], #256]\n\tldp q18, q19, [%[from], #288]\n\t"
        "ldp q20, q21, [%[from], #320]\n\tldp q22, q23, [%[from], #352]\n\t"
        "ldp q24, q25, [%[from], #384]\n\tldp q26, q27, [%[from], #416]\n\t"
        "ldp q28, q29, [%[from], #448]\n\tldp q30, q31, [%[from], #480]\n\t"
        "add x3, %[from], #512\n\t"
        "ldp x4, x5, [x3]\n\tldp x6, x7, [x3, #16]\n\t"
        "ldp x8, x9, [x3, #32]\n\tldp x10, x11, [x3, #48]\n\t"
        "ldp x12, x13, [x3, #64]\n\tldp x14, x15, [x3, #80]\n\t"
        "ldp x16, x17, [x3, #96]\n\tldp x19, x20, [x3, #112]\n\t"
        "ldp x21, x22, [x3, #128]\n\tldp x23, x24, [x3, #144]\n\t"
        "ldp x25, x26, [x3, #160]\n\tldp x27, x28, [x3, #176]\n\t"
        // The loop doesn't change the carry flag.
        "cmp x3, x3\n1:\n\tsub %[rounds], %[rounds], #1\n\t"
        "cbnz %[rounds], 1b\n\tadd x3, %[to], #512\n\t"
        "stp x4, x5, [x3]\n\tstp x6, x7, [x3, #16]\n\t"
        "cset x4, cs\n\tstr x4, [x3, #192]\n\t"
        "stp x8, x9, [x3, #32]\n\tstp x10, x11, [x3, #48]\n\t"
        "stp x12, x13, [x3, #64]\n\tstp x14, x15, [x3, #80]\n\t"
        "stp x16, x17, [x3, #96]\n\tstp x19, x20, [x3, #112]\n\t"
        "stp x21, x22, [x3, #128]\n\tstp x23, x24, [x3, #144]\n\t"
        "stp x25, x26, [x3, #160]\n\tstp x27, x28, [x3, #176]\n\t"
        "stp q0, q1, [%[to]]\n\tstp q2, q3, [%[to], #32]\n\t"
        "stp q4, q5, [%[to], #64]\n\tstp q6, q7, [%[to], #96]\n\t"
        "stp q8, q9, [%[to], #128]\n\tstp q10, q11, [%[to], #160]\n\t"
        "stp q12, q13, [%[to], #192]\n\tstp q14, q15, [%[to], #224]\n\t"
        "stp q16, q17, [%[to], #256]\n\tstp q18, q19, [%[to], #288]\n\t"
        "stp q20, q21, [%[to], #320]\n\tstp q22, q23, [%[to], #352]\n\t"
        "stp q24, q25, [%[to], #384]\n\tstp q26, q27, [%[to], #416]\n\t"
        "stp q28, q29, [%[to], #448]\n\tstp q30, q31, [%[to], #480]\n\t"
        "ldp x19, x20, [sp]\n\tldp x21, x22, [sp, #16]\n\t"
        "ldp x23, x24, [sp, #32]\n\tldp x25, x26, [sp, #48]\n\t"
        "ldp x27, x28, [sp, #64]\n\tldp d8, d9, [sp, #80]\n\t"
        "ldp d10, d11, [sp, #96]\n\tldp d12, d13, [sp, #112]\n\t"
        "ldp d14, d15, [sp, #128]\n\tadd sp, sp, #144"
        : [rounds] "+r" (x2) : [from] "r" (x0), [to] "r" (x1)
        : "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10", "x11", "x12", "x13",
          "x14", "x15", "x16", "x17", "v0", "v1", "v2", "v3", "v4", "v5", "v6",
          "v7", "v16", "v17", "v18", "v19", "v20", "v21", "v22", "v23", "v24",
          "v25", "v26", "v27", "v28", "v29", "v30", "v31", "cc", "memory");
}
#endif

// Fills an object with numbers of a thread or of the function.
static void fill(registers_t *registers, uint64_t first)
{
    for (uint32_t i = 0U; i < NUMBERS; i++) {
        registers->numbers[i] = first + i;
    }
    registers->numbers[NUMBERS - 1U] = 1U;
}

static bool is_same(const registers_t *a, const registers_t *b)
{
    bool result = true;

    for (uint32_t i = 0U; i < NUMBERS; i++) {
        if (a->numbers[i] != b->numbers[i]) {
            result = false;
        }
    }

    return result;
}

static volatile bool stop;
static volatile int32_t changed;
static volatile int32_t computed;
static volatile int32_t round_mode = FE_TONEAREST;

static void use_registers(int signo)
{
    registers_t own;
    registers_t found;

    fill(&own, 0xf000000000000000U);
    store_registers(&own, &found, 1U);
    // The thread rounds upward, but a function begins as a thread does.
    if (fegetround() != FE_TONEAREST) {
        round_mode = fegetround();
    }
    (void) fesetround(FE_DOWNWARD);
    handled++;
    (void) signo;
}

// What A does: it uses its registers, the heap and the console.
static void compute(void)
{
    registers_t own;
    registers_t found;

    fill(&own, 0x1000U);
    (void) fesetround(FE_UPWARD);
    while (!stop) {
        char text[16];
        char *memory;

        store_registers(&own, &found, 2000U);
        if (!is_same(&own, &found) || (fegetround() != FE_UPWARD)) {
            changed++;
        }
        memory = malloc(sizeof(text));
        if (memory != NULL) {
            (void) snprintf(memory, sizeof(text), "%d", (int) computed);
            free(memory);
        }
        computed++;
    }
    (void) fesetround(FE_TONEAREST);
}

static void test_registers(void)
{
    const struct sigaction action = { .sa_handler = use_registers };
    worker_t *a = worker_of('A');
    int32_t sent = 0;
    RETURN_CODE_TYPE ret;

    check("  sigaction()", sigaction(SIGUSR1, &action, NULL), 0);
    handled = 0;
    a->set = set_of(SIGUSR1);
    a->function = compute;
    start('A', LOW, "uf");
    for (int32_t i = 0; i < ROUNDS; i++) {
        TIMED_WAIT(ROUND_TIME + (i * ROUND_STEP), &ret);
        // If A is slow, too many signals may be pending.
        if (send(SIGUSR1, 0) == 0) {
            sent++;
        }
    }
    settle();
    stop = true;
    settle();
    (void) printf("     A has computed %d times, %d signals\n", (int) computed,
                  (int) sent);
    check("  most of the signals were sent", sent > (ROUNDS / 2), true);
    check("SRQ_LIBC_SIGNAL_024: each one interrupts A", handled, sent);
    check("SRQ_LIBC_SIGNAL_036: A has its registers again", changed, 0);
    check("SRQ_LIBC_SIGNAL_038: the function rounds to the nearest number",
          round_mode, FE_TONEAREST);
    set_default(SIGUSR1);
    empty_log();
}

static void note_signal(int signo)
{
    handled = signo;
}

static void leave_function(int signo)
{
    handled = signo;
    longjmp(before, signo);
}

static void abort_and_go_on(void)
{
    if (setjmp(before) == 0) {
        abort();
    }
    note_here('g', "");
}

static void test_abort(void)
{
    struct sigaction action = { .sa_handler = note_signal };
    worker_t *a = worker_of('A');

    // A blocks SIGABRT, but this doesn't matter.
    a->set = all_signals();
    start('A', LOW, "b");
    settle();
    empty_log();
    handled = 0;
    (void) sigaction(SIGABRT, &action, NULL);
    check_error_of_a("SRQ_LIBC_SIGNAL_037: abort(), the function returns",
                     abort, APPLICATION_ERROR);
    check("  it was called", handled, SIGABRT);
    check("  the message", strcmp(seen.message, "Aborted"), 0);
    handled = 0;
    action.sa_handler = SIG_IGN;
    (void) sigaction(SIGABRT, &action, NULL);
    check_error_of_a("SRQ_LIBC_SIGNAL_037: abort(), SIGABRT is ignored",
                     abort, APPLICATION_ERROR);
    check("  no function was called", handled, 0);
    check("  the message", strcmp(seen.message, "Aborted"), 0);
    action.sa_handler = leave_function;
    (void) sigaction(SIGABRT, &action, NULL);
    a->function = abort_and_go_on;
    seen.errors = 0;
    start('A', LOW, "f");
    settle();
    check_log("SRQ_LIBC_SIGNAL_037: abort(), the function calls longjmp()",
              "Ag");
    check("  no error", seen.errors, 0);
    set_default(SIGABRT);
}

void test_faults(void)
{
    test_memory();
    test_processor();
    test_instruction();
    set_default(SIGSEGV);
    test_monitor();
    test_registers();
    test_abort();
}
