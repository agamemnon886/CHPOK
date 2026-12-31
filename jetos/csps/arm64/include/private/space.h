/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: adapted from
 * kernel/arch/x86/space.h for arm64.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 * Modified by Kirill Brazhnikov, 2026-11-05: struct jet_fp_store is defined
 * here (it was private to space.c), for the GDB server.
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; Doxygen comments for the file and the members of its types; the
 * types and macros defined in the same way for x86_64 are documented with their
 * x86_64 definitions.
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros and the declaration of
 * ja_arm64_user_jump() of kernel/arch/arm64/space.c are moved here; the Doxygen
 * comment of the file is removed (header files are not documented).
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/space.h (the CPU support packages are in kernel/csps); the
 * comments name the new paths; the translation bits that the hypervisor uses
 * too are in include/csps/arm64/cpu/mmu.h.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-13: the layout of struct
 * jet_fp_store is described by macros here, which fp.S includes; the C
 * declarations are left out for assembly (__ASSEMBLER__).
 * Modified by Kirill Brazhnikov, 2026-12-25: the descriptor of the memory of a
 * device (DESC_USER_DEVICE). What x86_64 has too is in <asp/space.h>:
 * ja_space_init(), POK_PARTITION_MEMORY_MAX_SIZE,
 * POK_PARTITION_MEMORY_PHYS_START, PAGE_SIZE, TABLE_ENTRIES and TABLE_INDEX().
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/arm64/space.h; the comments name the files by their new places;
 * the package has documents of its own, so the definitions that x86_64 has
 * under the same names have a header in each package.
 * Modified by Kirill Brazhnikov, 2026-12-27: the size of jet_fp_store_t is
 * compared with that in <arch/space.h>.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: SCTLR_UMA.
 */

#ifndef POK_ARM64_SPACE_H
#define POK_ARM64_SPACE_H

/**
 * @name The floating point registers of a user thread
 * The layout of struct jet_fp_store, which ja_fp_save() fills and
 * ja_fp_restore() loads (fp.S): the registers q0 to q31, register qn at n
 * times @p{JA_FP_Q_SIZE}, then FPCR and FPSR.
 * @{
 */

/**
 * @macroname JA_FP_Q_SIZE
 *
 * @description
 * The size of a 128-bit register q in bytes: 16.
 */
#define JA_FP_Q_SIZE 16

/**
 * @macroname JA_FP_Q_COUNT
 *
 * @description
 * The number of registers q: 32.
 */
#define JA_FP_Q_COUNT 32

/**
 * @macroname JA_FP_STORE_FPCR
 *
 * @description
 * The place of FPCR, followed by FPSR, after the registers q.
 */
#define JA_FP_STORE_FPCR (JA_FP_Q_COUNT * JA_FP_Q_SIZE)

/** @} */

#ifndef __ASSEMBLER__

#include <types.h>
#include <asp/deployment.h>
#include <bsp/bsp.h>
#include <stdint.h>
#include <asp/space.h>
/* The translation bits that the hypervisor uses too. */
#include <cpu/mmu.h>

/**
 * @macroname POK_PARTITION_MEMORY_BASE
 *
 * @description
 * Virtual address where partition's memory starts (in every user space).
 *
 * Should coincide with 'kshd' in the partition's ldscript.
 *
 * Virtual addresses below it (4 GiB) are occupied by the kernel's identity
 * mapping (devices and RAM), which is accessible only from EL1.
 */
#define POK_PARTITION_MEMORY_BASE 0x100000000ULL

/**
 * @typename jet_fp_store_t
 *
 * @description
 * The FP/SIMD registers of a user thread, which ja_fp_save() fills and
 * ja_fp_restore() loads; the GDB server reads and writes them too. It must
 * correspond to fp.S.
 */
struct jet_fp_store
{
  uint64_t q[32][2]; /**< q0 to q31 (two 64-bit halves each). */
  uint64_t fpcr; /**< FPCR. */
  uint64_t fpsr; /**< FPSR. */
};

_Static_assert(sizeof(struct jet_fp_store) == JA_FP_STORE_SIZE,
    "JA_FP_STORE_SIZE is the size of jet_fp_store_t");

/**
 * @name Descriptor bits
 * Descriptor bits: the fields of a translation table descriptor.
 * @{
 */

/**
 * @macroname DESC_AP_EL1_RW
 *
 * @description
 * Access: read-write at EL1, none at EL0.
 */
#define DESC_AP_EL1_RW (0ULL << 6)

/**
 * @macroname DESC_AP_ALL_RW
 *
 * @description
 * Access: read-write at EL1 and EL0.
 */
#define DESC_AP_ALL_RW (1ULL << 6)

/**
 * @macroname DESC_AP_ALL_RO
 *
 * @description
 * Access: read-only at EL1 and EL0.
 */
#define DESC_AP_ALL_RO (3ULL << 6)

/**
 * @macroname DESC_NG
 *
 * @description
 * Not global: the mapping belongs to the ASID (space) of the table.
 */
#define DESC_NG (1ULL << 11)

/**
 * @macroname DESC_PXN
 *
 * @description
 * Not executable at EL1.
 */
#define DESC_PXN (1ULL << 53)

/**
 * @macroname DESC_UXN
 *
 * @description
 * Not executable at EL0.
 */
#define DESC_UXN (1ULL << 54)

/** @} */

/**
 * @name Memory attributes
 * MAIR_EL1 attribute indices, and the value of MAIR_EL1 that defines them.
 * @{
 */

/**
 * @macroname MAIR_IDX_DEVICE
 *
 * @description
 * Device-nGnRnE memory: the devices.
 */
#define MAIR_IDX_DEVICE 0U

/**
 * @macroname MAIR_IDX_NORMAL
 *
 * @description
 * Normal, write-back cacheable memory: the RAM.
 */
#define MAIR_IDX_NORMAL 1U

/**
 * @macroname MAIR_VALUE
 *
 * @description
 * The value of MAIR_EL1: attribute MAIR_IDX_DEVICE is Device-nGnRnE (0x00),
 * MAIR_IDX_NORMAL is normal write-back cacheable (0xff).
 */
#define MAIR_VALUE      ((0x00ULL << (8U * MAIR_IDX_DEVICE)) \
                         | (0xffULL << (8U * MAIR_IDX_NORMAL)))

/** @} */

/**
 * @name Kernel and user descriptors
 * The descriptors of the mappings that the kernel makes.
 * @{
 */

/**
 * @macroname DESC_KERNEL_DEVICE
 *
 * @description
 * A 1 GiB block of the board's devices: EL1 only, never executable.
 */
#define DESC_KERNEL_DEVICE (DESC_BLOCK | DESC_ATTR(MAIR_IDX_DEVICE) \
    | DESC_AP_EL1_RW | DESC_AF | DESC_PXN | DESC_UXN)

/**
 * @macroname DESC_KERNEL_RAM
 *
 * @description
 * A 1 GiB block of RAM, mapped one-to-one for the kernel: EL1 only, not
 * executable at EL0.
 */
#define DESC_KERNEL_RAM    (DESC_BLOCK | DESC_ATTR(MAIR_IDX_NORMAL) \
    | DESC_AP_EL1_RW | DESC_SH_INNER | DESC_AF | DESC_UXN)

/**
 * @macroname DESC_USER_PAGE
 *
 * @description
 * A page of a partition (its access bits are added): non-global. EL0-writable
 * memory is never executable at EL1 (PXN is implied).
 */
#define DESC_USER_PAGE     (DESC_PAGE | DESC_ATTR(MAIR_IDX_NORMAL) \
    | DESC_SH_INNER | DESC_AF | DESC_NG | DESC_PXN)

/**
 * @macroname DESC_USER_DEVICE
 *
 * @description
 * A page of the memory of a device for a partition (its access bits are added):
 * non-global, never executable at EL1. Accesses are neither cached nor joined
 * nor reordered.
 */
#define DESC_USER_DEVICE   (DESC_PAGE | DESC_ATTR(MAIR_IDX_DEVICE) \
    | DESC_AF | DESC_NG | DESC_PXN)

/** @} */

/**
 * @name TCR_EL1 fields
 * TCR_EL1: T0SZ=25 (39-bit VA), WB-WA cacheable inner shareable walks, 4K
 * granule, no TTBR1.
 * @{
 */

/**
 * @macroname TCR_EPD1
 *
 * @description
 * No table walks through TTBR1 (the upper address range isn't used).
 */
#define TCR_EPD1 (1ULL << 23)

/**
 * @macroname TCR_IPS_SHIFT
 *
 * @description
 * The shift of the IPS field (the physical address size, copied from
 * ID_AA64MMFR0_EL1).
 */
#define TCR_IPS_SHIFT 32

/** @} */

/**
 * @name SCTLR_EL1 bits
 * The bits of SCTLR_EL1 that the kernel sets or clears when it enables the MMU.
 * @{
 */

/**
 * @macroname SCTLR_A
 *
 * @description
 * Alignment checks (cleared: unaligned accesses are allowed).
 */
#define SCTLR_A (1ULL << 1)

/**
 * @macroname SCTLR_UMA
 *
 * @description
 * The access of user mode to the interrupt mask, DAIF (cleared: an error).
 */
#define SCTLR_UMA (1ULL << 9)

/** @} */

/**
 * @macroname TTBR_ASID_SHIFT
 *
 * @description
 * The shift of the ASID in TTBR0_EL1: the space's index + 1, so that spaces
 * don't need TLB invalidation when they are switched.
 */
#define TTBR_ASID_SHIFT 48

/** @prototypes */
/* Defined in cswitch.S. */
void ja_arm64_user_jump(jet_stack_t stack_kernel,
    void (JET_USER * entry_user)(void),
    jet_ustack_t stack_user);
/** @endprototypes */

#endif /* !__ASSEMBLER__ */

#endif /* !POK_ARM64_SPACE_H */
