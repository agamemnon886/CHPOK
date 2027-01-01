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
 * Created by julien on Wed Jan 21 23:07:15 2009
 *
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; U suffixes for unsigned constants.
 * Modified by Kirill Brazhnikov, 2026-11-13: struct memory_block is the typedef
 * memory_block_t, enum mb_config_rights is the typedef mb_config_rights_t;
 * Doxygen comments for the file, its types (with their members) and its macros.
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * mb_config_rights_e (was mb_config_rights_t); the Doxygen comment of the file
 * is removed (header files are not documented).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-25: a memory block may be the memory
 * of a device (is_device, phys_addr).
 * Modified by Kirill Brazhnikov, 2026-12-27: MAX_PID is 33 instead of 32: also
 * the 32nd partition can have access to a memory block. The name of a memory
 * block can have all 30 characters: there is room for the 0 behind them.
 * Modified by Kirill Brazhnikov, 2027-01-01: a block of RAM can be a shared
 * memory object of POSIX: jet_shm_object_t, pid_to_view, and the addresses of
 * the views (JET_MEMORY_BLOCK_READ_VIEW, JET_MEMORY_BLOCK_NO_ACCESS).
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */


#ifndef POK_MEMORY_BLOCKS_H
#define POK_MEMORY_BLOCKS_H

#include <uapi/types.h>
#include <system_limits.h>

/**
 * @macroname MAX_PID
 *
 * @description
 * The number of spaces whose access to a memory block the configuration can
 * give: that of the kernel, and one for each partition.
 */
#define MAX_PID (SYSTEM_LIMIT_NUMBER_OF_PARTITIONS + 1U)

/**
 * @typename mb_config_rights_e
 *
 * @description
 * The access of a partition to a memory block.
 */
typedef enum {
    MB_CONFIG_NO_ACCESS, /**< No access. */
    MB_CONFIG_READ_ONLY, /**< Read-only. */
    MB_CONFIG_READ_WRITE, /**< Read-write. */
} mb_config_rights_e;

/**
 * @name Views of a memory block
 * How far behind the address of a block a POSIX partition sees it once more.
 * The blocks end at 4 GiB; the memory of a partition, which begins at 4 GiB on
 * arm64, ends at 5 GiB. So the views are at 8 GiB and 16 GiB.
 * @{
 */

/**
 * @macroname JET_MEMORY_BLOCK_READ_VIEW
 *
 * @description
 * There, the partition can only read the block. Only one that can also write to
 * the block has this view (@p pid_to_view of memory_block_t).
 */
#define JET_MEMORY_BLOCK_READ_VIEW 0x200000000ULL

/**
 * @macroname JET_MEMORY_BLOCK_NO_ACCESS
 *
 * @description
 * There, nothing is mapped: each access is an error.
 */
#define JET_MEMORY_BLOCK_NO_ACCESS 0x400000000ULL

/** @} */

/**
 * @typename jet_shm_object_t
 *
 * @description
 * The shared memory object of POSIX on a memory block
 * (jetos/kernel/core/shm.c).
 */
typedef struct {
    pok_bool_t exists; /**< Whether a partition has created it. */
    uint32_t mode; /**< Its permission bits. */
    size_t size; /**< Its size, in bytes: at most that of the block. */
    uint32_t mapped_by; /**< The partitions that have mapped it, a bit each. */
} jet_shm_object_t;

/**
 * @typename memory_block_t
 *
 * @description
 * A memory block of the configuration (jet_memory_blocks, in deployment.c): a
 * block of RAM, which the kernel takes from the RAM after the partitions, or
 * the memory of a device, which has a fixed place.
 */
typedef struct {
    char name[MAX_NAME_LENGTH + 1]; /**< Its name, with a 0 at the end. */
    uint32_t virt_addr; /**< Its address in the partitions. */
    uint32_t size; /**< Its size, in bytes. */
    pok_bool_t is_device; /**< Whether it is the memory of a device. */
    /**
     * The physical address of the memory of a device; not used for RAM.
     */
    uint32_t phys_addr;
    /**
     * The access of each space: 0 is the kernel, 1 the first partition.
     */
    mb_config_rights_e pid_to_rights[MAX_PID];
    /**
     * Whether each space also has a view of the block that it can only read.
     */
    pok_bool_t pid_to_view[MAX_PID];
    jet_shm_object_t object; /**< The shared memory object on it. */
} memory_block_t;

_Static_assert(SYSTEM_LIMIT_NUMBER_OF_PARTITIONS <= 32U,
    "mapped_by of jet_shm_object_t has a bit for each partition");

extern memory_block_t jet_memory_blocks[];
extern size_t jet_memory_blocks_n;
#endif
