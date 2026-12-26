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
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file and
 * its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented); the Doxygen headers of the static
 * inline functions are plain comments (they are not documented); the types and
 * macros are documented; the types shared with x86_64 point to their
 * documentation, and their member comments start with arm64:.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/arm64/include/arch/arch.h (the code of the processor
 * architecture is in hypervisor/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: the layout of hv_guest_regs_t
 * and of the frame of hv_guest_enter() are macros here, which vectors.S
 * includes; the C declarations are left out for assembly (__ASSEMBLER__).
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: HV_GUEST_REG_SIZE, the same on
 * x86_64, is in <hv/hv.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the package has documents of its
 * own, so the definitions that x86_64 has under the same names have a header in
 * each package.
 */

#ifndef HV_ARCH_ARCH_H
#define HV_ARCH_ARCH_H

/**
 * @name The layout of hv_guest_regs_t on arm64
 * The offsets in bytes of its members, which vectors.S loads and stores:
 * register xn at n times @p{HV_GUEST_REG_SIZE}, then ELR_EL2, SPSR_EL2 and
 * the stack pointer of the hypervisor.
 * @{
 */

/**
 * @macroname HV_GUEST_X30
 *
 * @description
 * The place of x30: register 30.
 */
#define HV_GUEST_X30        (30 * HV_GUEST_REG_SIZE)

/**
 * @macroname HV_GUEST_ELR
 *
 * @description
 * The place of ELR_EL2, followed by SPSR_EL2: after x30.
 */
#define HV_GUEST_ELR        (HV_GUEST_X30 + HV_GUEST_REG_SIZE)

/**
 * @macroname HV_GUEST_HOST_SP
 *
 * @description
 * The place of the stack pointer of the hypervisor: after ELR_EL2 and
 * SPSR_EL2.
 */
#define HV_GUEST_HOST_SP    (HV_GUEST_ELR + HV_GUEST_REG_SIZE + \
                             HV_GUEST_REG_SIZE)

/** @} */

/**
 * @name The frame of hv_guest_enter()
 * The registers of the hypervisor that a function must preserve, which
 * hv_guest_enter() stores on its stack in pairs while the guest runs:
 * x29 and x30, then x19 to x28.
 * @{
 */

/**
 * @macroname HV_HOST_PAIR_SIZE
 *
 * @description
 * The size of a pair of registers, in bytes: 16; pair n is at n times it.
 */
#define HV_HOST_PAIR_SIZE   16

/**
 * @macroname HV_HOST_FRAME_SIZE
 *
 * @description
 * The size of the frame: 6 pairs, 96 bytes.
 */
#define HV_HOST_FRAME_SIZE  (6 * HV_HOST_PAIR_SIZE)

/** @} */

#ifndef __ASSEMBLER__

#include <stdint.h>
#include <stdbool.h>

#include <arch/arm64.h>

/**
 * @typename hv_guest_regs_t
 *
 * @description
 * The registers of a guest that the hypervisor keeps while it runs: X0-X30,
 * ELR_EL2 and SPSR_EL2 of the guest, and the hypervisor's stack pointer while
 * the guest runs. vectors.S uses the offsets of the members (checked in
 * vcpu.c).
 */
typedef struct {
    uint64_t x[31]; /**< X0-X30. */
    uint64_t elr; /**< ELR_EL2: where the guest goes on. */
    uint64_t spsr; /**< SPSR_EL2: its PSTATE. */
    uint64_t host_sp; /**< SP_EL2 in hv_guest_enter(). */
} hv_guest_regs_t;

/**
 * @typename hv_vgicd_t
 *
 * @description
 * Emulated GICv2 distributor of a VM: interrupts 0-31 (one CPU).
 */
typedef struct {
    bool enabled; /**< GICD_CTLR.EnableGrp0. */
    uint32_t enable; /**< Enabled PPIs (SGIs are always enabled). */
    uint8_t priority[32]; /**< GICD_IPRIORITYRn. */
    uint32_t config_ppi; /**< GICD_ICFGR1. */
} hv_vgicd_t;

/**
 * @typename hv_vuart_t
 *
 * @description
 * Emulated PL011 of a VM (unless passed through).
 */
typedef struct {
    uint16_t host_port; /**< Host COM port, or HV_PORT_NONE. */
    bool passthrough; /**< Mapped to a host PL011 (no exits). */
    uint32_t cr; /**< UARTCR. */
    uint32_t lcr_h; /**< UARTLCR_H. */
    uint32_t ibrd; /**< UARTIBRD. */
    uint32_t fbrd; /**< UARTFBRD. */
    uint32_t ifls; /**< UARTIFLS. */
    uint32_t imsc; /**< UARTIMSC. */
} hv_vuart_t;

/**
 * @macroname HV_MMIO_GICD
 *
 * @description
 * The index of the page of the GIC distributor of the guest (the emulated
 * device pages are the GIC distributor, the two PL011s and the RTC).
 */
#define HV_MMIO_GICD        0U

/**
 * @macroname HV_MMIO_UART0
 *
 * @description
 * The index of the page of the first PL011 of the guest.
 */
#define HV_MMIO_UART0       1U

/**
 * @macroname HV_MMIO_UART1
 *
 * @description
 * The index of the page of the second PL011 of the guest.
 */
#define HV_MMIO_UART1       2U

/**
 * @macroname HV_MMIO_RTC
 *
 * @description
 * The index of the page of the PL031 of the guest.
 */
#define HV_MMIO_RTC         3U

/**
 * @macroname HV_MMIO_DEVICES
 *
 * @description
 * The number of the emulated device pages.
 */
#define HV_MMIO_DEVICES     4U

/**
 * @macroname HV_MMIO_LOG_SIZE
 *
 * @description
 * The number of bytes of the log of a device page: one bit per 32-bit register
 * of a 4 KiB page.
 */
#define HV_MMIO_LOG_SIZE    (0x1000U / 4U / 8U)

/**
 * @typename hv_arch_vm_t
 *
 * @description
 * The state of a virtual machine that depends on the architecture: the stage 2
 * translation, the virtual GIC distributor and UARTs, and the timer.
 */
typedef struct {
    uint64_t vttbr; /**< VTTBR_EL2: VMID and stage-2 tables. */
    hv_vgicd_t gicd; /**< The emulated GIC distributor. */
    hv_vuart_t uart[2]; /**< UART0 (console) and UART1 (GDB port). */
    bool timer_pending; /**< A timer tick the guest hasn't been given. */
    uint32_t timer_irqs; /**< Timer interrupts given to the guest. */
    /**
     * The accesses to unhandled registers that were reported, one bit
     * per register of each device page.
     */
    uint8_t mmio_logged[HV_MMIO_DEVICES][HV_MMIO_LOG_SIZE];
} hv_arch_vm_t;

/**
 * @typename hv_arch_vcpu_t
 *
 * @description
 * The state of a virtual CPU that depends on the architecture: its registers.
 */
typedef struct {
    hv_guest_regs_t regs; /**< First: TPIDR_EL2 points to it. */
} hv_arch_vcpu_t;

/**
 * @typename hv_arch_cpu_t
 *
 * @description
 * The state of a physical CPU that depends on the architecture: what was
 * logged.
 */
typedef struct {
    uint32_t irqs_logged; /**< Unexpected SGIs and PPIs reported. */
    bool fiq_logged; /**< An unexpected FIQ reported. */
} hv_arch_cpu_t;

/*
 * Atomically exchanges a 32-bit word (for the spin locks of the common code).
 */
static inline uint32_t hv_arch_xchg32(volatile uint32_t *word,
                                      uint32_t value)
{
    return arm64_xchg32(word, value);
}

/*
 * The spin-wait hint of the common code's spin locks.
 */
static inline void hv_arch_relax(void)
{
    arm64_yield();
}

/*
 * A memory barrier for the common code: the accesses before it are seen by the
 * other CPUs before those after it.
 */
static inline void hv_arch_barrier(void)
{
    arm64_dmb_ish();
}

/*
 * Masks the interrupts and the other exceptions on this CPU (before a fatal
 * error is reported).
 */
static inline void hv_arch_irq_disable(void)
{
    arm64_mask_all();
}

#endif /* !__ASSEMBLER__ */

#endif // HV_ARCH_ARCH_H
