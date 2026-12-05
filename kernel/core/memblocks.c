/*
 * Modified by Kirill Brazhnikov, 2026-10-31: memory block names are
 * compared case-insensitively (ARINC 653 NAME_TYPE); the name and status
 * pointers passed by the partition are checked before they are used.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * discarded results are cast to void; operands of the same essential
 * type.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * Memory blocks: the status of a memory block that a partition asks for by
 * name.
 */
#include <core/memblocks.h>
#include <libc.h>
#include <types.h>
#include <core/partition.h>
#include <core/memblocks_config.h>
#include <core/uaccess.h>

/**
 * @funcname pok_memory_block_get_status
 *
 * @description
 * Gives a partition the status of a memory block by its name: its address, size
 * and the access the partition has to it (the memory block status syscall).
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the block's
 *   name.}
 * @row{status, jet_memory_block_status_t * JET_USER, [out] Partition address of
 *   the result.}
 * @endtable
 *
 * @return POK_ERRNO_OK; POK_ERRNO_EFAULT if name or status isn't a partition
 *         address; POK_ERRNO_EINVAL if there is no such block; POK_ERRNO_EPERM
 *         if the partition has no access to it.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The partition that makes the call}
 * @row{jet_memory_blocks, memory_block_t[], The memory blocks (generated
 *   configuration)}
 * @row{jet_memory_blocks_n, size_t, The number of memory blocks}
 * @endtable
 *
 * @locals
 * @table
 * @row{current_pid, int32_t, The space ID of the calling partition}
 * @row{i, size_t, The index of the block}
 * @row{k_name, const char *, Kernel address of name}
 * @row{k_status, jet_memory_block_status_t *, Kernel address of status}
 * @row{kernel_name, char[30], A copy of the name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_01}:
 *   @p pok_memory_block_get_status() shall give the current partition the
 *   address, the size and the access (read-only or read-write) that it has to
 *   the memory block named in the request, and return @p{POK_ERRNO_OK}.
 *   @traced_from{SRQ_JET_MEM_005}
 *   @traces_to{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_06,
 *     LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_07}
 * - @hlrid{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_02}:
 *   @p pok_memory_block_get_status() shall refuse a name that no memory block
 *   has with @p{POK_ERRNO_EINVAL}, and a block to which the partition has no
 *   access with @p{POK_ERRNO_EPERM}.
 *   @traced_from{SRQ_JET_MEM_005}
 *   @traces_to{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_04,
 *     LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_05}
 * - @hlrid{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_03}:
 *   @p pok_memory_block_get_status() shall refuse a name or a status address
 *   that the partition may not access with @p{POK_ERRNO_EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_01,
 *     LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_02,
 *     LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_03}
 * - @hlrid{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_04}:
 *   @p pok_memory_block_get_status() shall compare the names of the memory
 *   blocks without regard to case.
 *   @traced_from{SRQ_JET_CFG_004}
 *   @traces_to{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_04}
 *
 * @llr
 * - @llrid{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_01}: If
 *   @p jet_user_to_kernel_ro() returns NULL for @p name and
 *   @p{MAX_NAME_LENGTH}, @p pok_memory_block_get_status() shall return
 *   @p{POK_ERRNO_EFAULT} without converting @p status.
 *   @traced_from{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_03}
 * - @llrid{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_02}: If
 *   @p jet_user_to_kernel_ro() returns an address for @p name and
 *   @p jet_user_to_kernel_typed() returns NULL for @p status,
 *   @p pok_memory_block_get_status() shall return @p{POK_ERRNO_EFAULT} and
 *   write no status.
 *   @traced_from{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_03}
 * - @llrid{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_03}: If both conversions
 *   give an address, @p pok_memory_block_get_status() shall copy the
 *   @p{MAX_NAME_LENGTH} bytes of the name to a kernel buffer with @p memcpy()
 *   before it compares them.
 *   @traced_from{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_03}
 * - @llrid{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_04}: If
 *   @p pok_compare_names() returns a value other than 0 for @p name of each of
 *   the @p jet_memory_blocks_n elements of @p jet_memory_blocks and the buffer,
 *   @p pok_memory_block_get_status() shall return @p{POK_ERRNO_EINVAL} and
 *   write no status.
 *   @traced_from{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_02,
 *     HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_04}
 * - @llrid{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_05}: If the right of the
 *   first block for which @p pok_compare_names() returns 0, for the space of
 *   @p current_partition (@p{pid_to_rights[space_id]}), is
 *   @p{MB_CONFIG_NO_ACCESS}, @p pok_memory_block_get_status() shall return
 *   @p{POK_ERRNO_EPERM} and write no status.
 *   @traced_from{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_02}
 * - @llrid{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_06}: If that right is
 *   @p{MB_CONFIG_READ_WRITE}, @p pok_memory_block_get_status() shall set, in
 *   the status, @p addr to @p virt_addr of the block, @p size to its @p size
 *   and @p mode to @p{JET_MEMORY_BLOCK_READ_WRITE}, and return
 *   @p{POK_ERRNO_OK}.
 *   @traced_from{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_01}
 * - @llrid{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_07}: If that right is
 *   neither @p{MB_CONFIG_NO_ACCESS} nor @p{MB_CONFIG_READ_WRITE},
 *   @p pok_memory_block_get_status() shall set, in the status, @p addr to
 *   @p virt_addr of the block, @p size to its @p size and @p mode to
 *   @p{JET_MEMORY_BLOCK_READ}, and return @p{POK_ERRNO_OK}.
 *   @traced_from{HLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_01}
 *
 * @design
 * 1. Set @p current_pid to @p{current_partition->space_id}.
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_05},
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_06},
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_07}
 * 2. Call @p jet_user_to_kernel_ro() with the arguments @p name and
 *    @p{MAX_NAME_LENGTH}, and store the result in @p k_name.
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_01}
 * 3. If @p k_name is NULL:
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_01}
 *    1. Return @p{POK_ERRNO_EFAULT}.
 * 4. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_02}
 * 5. If @p k_status is NULL:
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_02}
 *    1. Return @p{POK_ERRNO_EFAULT}.
 * 6. Call @p memcpy() with the arguments @p kernel_name, @p k_name and
 *    @p{MAX_NAME_LENGTH}.
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_03}
 * 7. Set @p i to @p{0U}; then while @p i is less than @p jet_memory_blocks_n,
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_04},
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_05},
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_06},
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_07}
 *    1. If @p{pok_compare_names(jet_memory_blocks[i].name, kernel_name)} is
 *       equal to @p 0:
 *       1. Leave the loop.
 * 8. If @p i is equal to @p{jet_memory_blocks_n}:
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_04}
 *    1. Return @p{POK_ERRNO_EINVAL}.
 * 9. If @p{jet_memory_blocks[i].pid_to_rights[current_pid]} is equal to
 *    @p{MB_CONFIG_NO_ACCESS}:
 *    @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_05}
 *    1. Return @p{POK_ERRNO_EPERM}.
 * 10. Set @p{k_status->addr} to @p{jet_memory_blocks[i].virt_addr}.
 *     @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_06},
 *     @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_07}
 * 11. Set @p{k_status->size} to @p{jet_memory_blocks[i].size}.
 *     @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_06},
 *     @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_07}
 * 12. If @p{jet_memory_blocks[i].pid_to_rights[current_pid]} is equal to
 *     @p{MB_CONFIG_READ_WRITE}:
 *     @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_06}
 *     1. Set @p{k_status->mode} to @p{JET_MEMORY_BLOCK_READ_WRITE}.
 * 13. Otherwise: @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_07}
 *     1. Set @p{k_status->mode} to @p{JET_MEMORY_BLOCK_READ}.
 * 14. Return @p{POK_ERRNO_OK}.
 *     @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_06},
 *     @llrref{LLRQ_MEMBLOCKS_POK_MEMORY_BLOCK_GET_STATUS_07}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_user_to_kernel()
 * - memcpy()
 * - pok_compare_names()
 */
/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
 * helpers return the kernel address of user memory as a pointer to void,
 * which is converted to the type of the object the user passed.
 */
pok_ret_e pok_memory_block_get_status(
        const char* JET_USER name,
        jet_memory_block_status_t* JET_USER status)
{
    size_t i;
    int32_t current_pid = current_partition->space_id;
    char kernel_name[MAX_NAME_LENGTH];

    const char* JET_KUSER k_name = jet_user_to_kernel_ro(name, MAX_NAME_LENGTH);
    if (k_name == NULL) {
        return POK_ERRNO_EFAULT;
    }

    jet_memory_block_status_t* JET_KUSER k_status =
        jet_user_to_kernel_typed(status);
    if (k_status == NULL) {
        return POK_ERRNO_EFAULT;
    }

    // Compare a private copy: the partition may change its buffer meanwhile.
    (void) memcpy(kernel_name, k_name, MAX_NAME_LENGTH);

    for (i = 0U; i < jet_memory_blocks_n; i++) {
        if (pok_compare_names(jet_memory_blocks[i].name, kernel_name) == 0) {
            break;
        }
    }
    if (i == jet_memory_blocks_n) {
        return POK_ERRNO_EINVAL;
    }

    if (jet_memory_blocks[i].pid_to_rights[current_pid]
        == MB_CONFIG_NO_ACCESS) {
        return POK_ERRNO_EPERM;
    }

    k_status->addr = jet_memory_blocks[i].virt_addr;
    k_status->size = jet_memory_blocks[i].size;
    if (jet_memory_blocks[i].pid_to_rights[current_pid]
        == MB_CONFIG_READ_WRITE) {
        k_status->mode = JET_MEMORY_BLOCK_READ_WRITE;
    } else {
        k_status->mode = JET_MEMORY_BLOCK_READ;
    }
    return POK_ERRNO_OK;
}

