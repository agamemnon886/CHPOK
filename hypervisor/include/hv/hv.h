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
 * Modified by Kirill Brazhnikov, 2026-11-07: hv_crc32() and
 * hv_image_check() (crc.c).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: only the common part is left
 * here (for x86_64 and arm64); the architecture's own state is the arch
 * member of each structure (<arch/arch.h>), and the x86_64 interfaces
 * moved to arch/x86_64/include/arch/internal.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * hv_action_e (was hv_action_t); the macros and types of crc.c, printf.c and
 * vm.c are here, with the declarations of memset() and memcpy(); the types and
 * macros are documented.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/include/hv/hv.h (the common code and its headers are in
 * hypervisor/core); the comments name the new paths; hv_memcpy(), hv_memset(),
 * conversion_t and NUMBER_DIGITS are gone: the hypervisor uses the library
 * shared with the kernel (include/common/string.h and format.h).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: wait_online() and zero_ram()
 * are declared here; hypervisor/csps/common defines them for both
 * architectures (they were static functions of each).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the comments speak of the
 * compiler, which is clang now, instead of GCC; the functions that don't return
 * are declared without a noreturn attribute, a promise that nothing would
 * check; the comment of the attributes names only those that are left.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: what internal.h, svm.h and arch.h
 * of x86_64 and arm64 defined in the same way, some of it under two names, is
 * here: the sizes of a word, of a register of a guest and of the stacks, the
 * entries of a table, the time for the start of a CPU, the registers of a 16550
 * UART and hv_udelay(). The assembly code includes the header for them: the
 * rest is left out there (__ASSEMBLER__). memcpy() and memset() are declared
 * only in <common/string.h>, with the parameter names of their definitions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * hypervisor/core/include/hv/hv.h; the comments name the files by their new
 * places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: a comment names the new links to
 * memcpy() and memset().
 */

/*
 * Hypervisor data structures and the interfaces between its parts.
 *
 * Each physical CPU (hv_cpu_t) runs exactly one virtual CPU (struct
 * hv_vcpu) of one virtual machine (hv_vm_t), so there is no vCPU
 * scheduler. Only vCPU 0 of a VM runs guest code (JetOS is single-core);
 * the other vCPUs of the VM are parked. A VM's devices are therefore only
 * used by one physical CPU and need no locks.
 *
 * The common code (src/) uses the functions declared below as "arch";
 * each architecture (csps/x86_64, csps/arm64) defines them.
 */

#ifndef HV_HV_H
#define HV_HV_H

/**
 * @macroname HV_WORD_SIZE
 *
 * @description
 * The size of a 64-bit word and its alignment, in bytes: 8.
 */
#define HV_WORD_SIZE        8U

/**
 * @macroname HV_GUEST_REG_SIZE
 *
 * @description
 * The size of a register of a guest in hv_guest_regs_t, in bytes: 8.
 */
#define HV_GUEST_REG_SIZE   8

/**
 * @macroname HV_STACK_ALIGN
 *
 * @description
 * The alignment of the stacks, in bytes: 16, as the ABI requires.
 */
#define HV_STACK_ALIGN      16U

/**
 * @macroname HV_CPU_STACK_SIZE
 *
 * @description
 * The size of the stack of each CPU, in bytes: 16 KiB. On x86_64 boot_stack
 * (entry.S) for CPU 0 and ap_stacks of hv_smp_start() for the others, on arm64
 * hv_cpu_stacks (entry.S) for all.
 */
#define HV_CPU_STACK_SIZE   16384U

#ifndef __ASSEMBLER__

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* memcpy() and memset(), shared with the kernel (links in csps/<arch>/src). */
#include <common/string.h>

#include <hv/config.h>
#include <arch/arch.h>

/**
 * @macroname HV_PAGE_SIZE
 *
 * @description
 * The size of a page, in bytes.
 */
#define HV_PAGE_SIZE        0x1000UL

/**
 * @macroname HV_LARGE_PAGE_SIZE
 *
 * @description
 * The size of a large page (2 MiB), in bytes.
 */
#define HV_LARGE_PAGE_SIZE  0x200000UL

/**
 * @macroname HV_TABLE_ENTRIES
 *
 * @description
 * The number of the entries of a translation table, one page of 64-bit words:
 * of a nested page table on x86_64, and on arm64 of a stage 2 table and of the
 * level 1 table of the host.
 */
#define HV_TABLE_ENTRIES    512U

/**
 * @macroname HV_START_TIMEOUT_US
 *
 * @description
 * The time to wait for another CPU to start, in microseconds.
 */
#define HV_START_TIMEOUT_US 1000000U

/**
 * @name 16550 UART
 * The registers of a 16550 UART, as offsets from its first one, and the bits of
 * its line status register that the hypervisor uses. On x86_64, the serial
 * ports of the host are such UARTs, at I/O ports; on arm64 the PCI serial cards
 * are, in the window of the PCI I/O space.
 * @{
 */

/**
 * @macroname UART_RBR
 *
 * @description
 * The offset of the receive buffer register of a 16550 UART (DLAB = 0).
 */
#define UART_RBR            0U

/**
 * @macroname UART_THR
 *
 * @description
 * The offset of the transmit holding register of a 16550 UART (DLAB = 0).
 */
#define UART_THR            0U

/**
 * @macroname UART_IER
 *
 * @description
 * The offset of the interrupt enable register of a 16550 UART (DLAB = 0).
 */
#define UART_IER            1U

/**
 * @macroname UART_DLL
 *
 * @description
 * The offset of the low byte of the divisor latch of a 16550 UART (DLAB = 1).
 */
#define UART_DLL            0U

/**
 * @macroname UART_DLM
 *
 * @description
 * The offset of the high byte of the divisor latch of a 16550 UART (DLAB = 1).
 */
#define UART_DLM            1U

/**
 * @macroname UART_FCR
 *
 * @description
 * The offset of the FIFO control register of a 16550 UART.
 */
#define UART_FCR            2U

/**
 * @macroname UART_LCR
 *
 * @description
 * The offset of the line control register of a 16550 UART.
 */
#define UART_LCR            3U

/**
 * @macroname UART_MCR
 *
 * @description
 * The offset of the modem control register of a 16550 UART.
 */
#define UART_MCR            4U

/**
 * @macroname UART_LSR
 *
 * @description
 * The offset of the line status register of a 16550 UART.
 */
#define UART_LSR            5U

/**
 * @macroname UART_PORTS
 *
 * @description
 * The number of the registers of a 16550 UART.
 */
#define UART_PORTS          8U

/**
 * @macroname UART_LSR_DR
 *
 * @description
 * The bit of the line status register of a 16550 UART: data is ready.
 */
#define UART_LSR_DR         0x01U

/**
 * @macroname UART_LSR_THRE
 *
 * @description
 * The bit of the line status register of a 16550 UART: the transmit holding
 * register is empty.
 */
#define UART_LSR_THRE       0x20U

/**
 * @macroname UART_LSR_TEMT
 *
 * @description
 * The bit of the line status register of a 16550 UART: the transmitter is
 * empty.
 */
#define UART_LSR_TEMT       0x40U

/** @} */

/**
 * @macroname HV_VM_MAX_MEMORY
 *
 * @description
 * The limit of the guest RAM size, in bytes (one page directory of 2 MiB
 * pages).
 */
#define HV_VM_MAX_MEMORY    0x40000000UL

/**
 * @macroname HV_ALIGNED
 *
 * @description
 * Aligns the object that follows it (GNU attribute).
 *
 * @params_macro
 * @row{n, @d{The alignment, in bytes.}}
 * @endtable
 */
/*
 * GNU attributes.
 * MISRA C:2025 Dir 1.2 deviation: the attributes aligned and format are
 * GNU extensions.
 */
#define HV_ALIGNED(n)       __attribute__((aligned(n)))

/**
 * @macroname HV_PRINTF
 *
 * @description
 * Makes the compiler check the arguments of a printf()-like function against
 * its format (GNU attribute).
 *
 * @params_macro
 * @row{f, @d{The number of the format parameter.}}
 * @row{a, @d{The number of the first argument checked against the format.}}
 * @endtable
 */
#define HV_PRINTF(f, a)     __attribute__((format(printf, f, a)))

/**
 * @typename hv_vm_t
 *
 * @description
 * A virtual machine: its configuration, its place in the tables, its guest RAM
 * and the state of its architecture.
 */
typedef struct {
    const hv_vm_config_t *config; /**< The configuration of the VM. */
    uint32_t index; /**< The number of the VM in hv_vms. */
    uint32_t first_cpu; /**< Physical CPU running vCPU 0. */
    uint64_t ram_base; /**< Host-physical base of the guest RAM. */
    uint32_t resets; /**< The number of times the VM was restarted. */
    /**
     * The state of the VM that depends on the architecture.
     */
    hv_arch_vm_t arch;
} hv_vm_t;

/**
 * @typename hv_vcpu_t
 *
 * @description
 * A virtual CPU of a virtual machine, run by one physical CPU.
 */
typedef struct {
    hv_vm_t *vm; /**< The VM the vCPU belongs to. */
    uint32_t index; /**< VCPU number within its VM. */
    /**
     * The state of the vCPU that depends on the architecture.
     */
    hv_arch_vcpu_t arch;
} hv_vcpu_t;

/**
 * @typename hv_cpu_t
 *
 * @description
 * A physical CPU: its number, its hardware identifier, its state and the vCPU
 * it runs.
 */
typedef struct {
    uint32_t index; /**< The number of the CPU in hv_cpus. */
    uint32_t hw_id; /**< Local APIC ID (x86_64) or MPIDR (arm64). */
    volatile uint32_t online; /**< Non-zero once the CPU runs. */
    /**
     * The state of the CPU that depends on the architecture.
     */
    hv_arch_cpu_t arch;
    hv_vcpu_t vcpu; /**< The vCPU the CPU runs. */
} hv_cpu_t;

// What the run loop does after an exit was handled.

/**
 * @typename hv_action_e
 *
 * @description
 * What the run loop of a vCPU does after it handled an exit.
 */
typedef enum {
    HV_CONTINUE, /**< Run the vCPU again. */
    HV_RESET, /**< Restart the VM. */
    HV_STOP /**< Stop the VM. */
} hv_action_e;

extern hv_cpu_t hv_cpus[HV_MAX_CPUS];
extern uint32_t hv_nb_cpus;
extern hv_vm_t hv_vms[HV_MAX_VMS];

/**
 * @macroname CRC32_POLYNOMIAL
 *
 * @description
 * The polynomial of the CRC-32: 0x04C11DB7 with its bits reversed.
 */
#define CRC32_POLYNOMIAL    0xEDB88320U

/**
 * @macroname CRC32_INITIAL
 *
 * @description
 * The initial value of the CRC-32.
 */
#define CRC32_INITIAL       0xFFFFFFFFU

/**
 * @macroname CRC32_FINAL_XOR
 *
 * @description
 * The value the CRC-32 is combined with at the end.
 */
#define CRC32_FINAL_XOR     0xFFFFFFFFU

/**
 * @macroname CRC32_TABLE_SIZE
 *
 * @description
 * The number of entries of the CRC table (one per byte value).
 */
#define CRC32_TABLE_SIZE    256U

/**
 * @macroname BITS_PER_BYTE
 *
 * @description
 * The number of bits of a byte.
 */
#define BITS_PER_BYTE       8U

/**
 * @macroname BYTE_MASK
 *
 * @description
 * The mask of the bits of a byte.
 */
#define BYTE_MASK           0xFFU

/*
 * Linker addresses (hv.lds): the start of the loaded image, and the word
 * after .rodata that holds the CRC-32 of the bytes before it.
 */
extern const uint8_t hv_image_begin[];
extern const uint32_t hv_image_crc;

/**
 * @macroname OUT_BUFFER_SIZE
 *
 * @description
 * The size of the buffer of the console output, in characters.
 */
#define OUT_BUFFER_SIZE     128U

// Characters not yet written to the console.

/**
 * @typename output_t
 *
 * @description
 * The characters of the console output that are not written yet.
 */
typedef struct {
    char buffer[OUT_BUFFER_SIZE]; /**< The characters. */
    size_t length; /**< Their number. */
} output_t;

// vm.c: the end of the hypervisor image (hv.lds).
extern uint8_t __hv_end[];

// cpus.c
/** @prototypes */
uint32_t hv_cpus_needed(void);
void hv_assign_cpus(const uint32_t hw_ids[HV_MAX_CPUS]);
void hv_cpu_main(hv_cpu_t *cpu); // never returns
/** @endprototypes */

// console.c, printf.c
/** @prototypes */
void hv_console_init(uint16_t port);
void hv_console_lock(void);
void hv_console_unlock(void);
void hv_console_write(const char *s, size_t length);
void hv_printf(const char *format, ...) HV_PRINTF(1, 2);
void hv_fatal(const char *message); // never returns
/** @endprototypes */

// crc.c
/** @prototypes */
uint32_t hv_crc32(const uint8_t *data, size_t length);
void hv_image_check(void);

// vm.c
void hv_vms_init(uint64_t ram_start, uint64_t ram_end);
void vm_print(const hv_vm_t *vm, const char *message);

/*
 * arch: CPUs. hv_this_cpu() is the calling CPU's structure (CPU 0 before
 * the CPUs are known), hv_arch_cpu_id() its hardware number for messages
 * and the console lock.
 */
hv_cpu_t *hv_this_cpu(void);
uint32_t hv_arch_cpu_id(void);
void hv_halt_forever(void); // never returns

// arch: waits for a number of microseconds.
void hv_udelay(uint64_t microseconds);
/** @endprototypes */

// arch: the host serial port of a COM port name (HV_PORT_COMn).
/** @prototypes */
void uart_init(uint16_t port);
void uart_putc(uint16_t port, char c);
const char *hv_port_name(uint16_t port);

/*
 * arch: virtual machines. hv_arch_vm_init() sets up what a VM needs once
 * (guest-physical memory, devices), vm_load() (re)loads its image and
 * resets its devices, hv_arch_cpu_enable() prepares a CPU to run guests,
 * hv_arch_vcpu_init() gives a vCPU its state at power-on and
 * hv_arch_vcpu_run() runs it.
 */
void hv_arch_vm_init(hv_vm_t *vm);
void vm_load(hv_vm_t *vm);
void hv_arch_cpu_enable(hv_cpu_t *cpu);
void hv_arch_vcpu_init(hv_vcpu_t *vcpu);
void hv_arch_vcpu_run(hv_cpu_t *cpu); // never returns

/*
 * csps/common: helpers of the architectures that are the same on x86_64 and
 * arm64. wait_online() waits up to a time for a CPU that was started to
 * come online, zero_ram() clears guest RAM at a host-physical address.
 */
bool wait_online(const hv_cpu_t *cpu, uint64_t microseconds);
void zero_ram(uint64_t pa, uint64_t size);
/** @endprototypes */

#endif // !__ASSEMBLER__

#endif // HV_HV_H
