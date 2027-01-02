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
 * Modified by Kirill Brazhnikov, 2027-01-02: jet_shm_look(). The status of an
 * object tells whether the partition may write to it. The member purpose of a
 * jet_shm_part_t was named access.
 */

/*
	The shared memory objects of POSIX. Each one is a memory block of the
	configuration of the type DATA: a POSIX partition that has access to the
	block can open the object with the name of the block.

	The memory is mapped in the partitions when the module starts, and the
	page tables never change after that. So mapping an object only tells the
	partition an address. A partition that may write to the block sees it at
	two places: at one of them, it can only read. With that, a mapping for
	reading can't be written.

	What changes is only the state of the object, which all partitions
	share: whether it exists, its size and its permissions. It isn't removed
	any more once it exists. Each function changes the state with preemption
	disabled, so another partition sees all of the change or nothing.
*/

/**
 * @file
 * The shared memory objects of POSIX.
 */

#include <errno.h>
#include <libc.h>
#include <types.h>
#include <asp/arch.h>
#include <core/memblocks_config.h>
#include <core/partition_arinc.h>
#include <core/sched.h>
#include <core/shm.h>
#include <core/uaccess.h>

/**
 * @funcname partition_bit
 *
 * @description
 * Gives the bit of the current partition in the member mapped_by of a shared
 * memory object.
 *
 * @return The bit: that of the number 0 for the first partition, whose space is
 *         1.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_PARTITION_BIT_01}: @p partition_bit() shall return a number
 *   with one bit, another one for each partition.
 *   @traced_from{SRQ_JET_MEM_029}
 *   @traces_to{LLRQ_SHM_PARTITION_BIT_01}
 *
 * @llr
 * - @llrid{LLRQ_SHM_PARTITION_BIT_01}: @p partition_bit() shall return 1
 *   shifted to the left by the @p space_id of the current partition minus 1.
 *   @traced_from{HLRQ_SHM_PARTITION_BIT_01}
 *
 * @design
 * 1. Return @p{1U << (current_partition->space_id - 1U)}.
 *    @llrref{LLRQ_SHM_PARTITION_BIT_01}
 *
 * @calls
 * None.
 */
/*
	MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
	helpers return the kernel address of user memory as a pointer to void,
	which is converted to the type of the object the user passed.
*/

static uint32_t partition_bit(void)
{
    // The first partition has the space 1.
    return 1U << (current_partition->space_id - 1U);
}

/**
 * @funcname rights_of
 *
 * @description
 * Tells the access of the current partition to a memory block as a shared
 * memory object. An ARINC 653 partition has none, and the memory of a device is
 * no object.
 *
 * @params
 * @table
 * @row{block, const memory_block_t *, [in] The memory block.}
 * @endtable
 *
 * @return The access: MB_CONFIG_NO_ACCESS, MB_CONFIG_READ_ONLY or
 *         MB_CONFIG_READ_WRITE.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{rights, mb_config_rights_e, The access}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_RIGHTS_OF_01}: If the current partition is a POSIX
 *   partition and @p block is RAM, @p rights_of() shall return the access that
 *   the configuration gives the partition.
 *   @traced_from{SRQ_JET_MEM_027, SRQ_JET_MEM_028}
 *   @traces_to{LLRQ_SHM_RIGHTS_OF_01}
 * - @hlrid{HLRQ_SHM_RIGHTS_OF_02}: If the current partition is not a POSIX
 *   partition, or @p block is the memory of a device, @p rights_of() shall
 *   return @p{MB_CONFIG_NO_ACCESS}.
 *   @traced_from{SRQ_JET_MEM_027, SRQ_JET_MEM_028}
 *   @traces_to{LLRQ_SHM_RIGHTS_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_SHM_RIGHTS_OF_01}: If @p is_posix of the current partition is
 *   true and @p is_device of @p block is false, @p rights_of() shall return the
 *   element @p space_id of the current partition of @p pid_to_rights of
 *   @p block.
 *   @traced_from{HLRQ_SHM_RIGHTS_OF_01}
 * - @llrid{LLRQ_SHM_RIGHTS_OF_02}: If @p is_posix of the current partition is
 *   false, or @p is_device of @p block is true, @p rights_of() shall return
 *   @p{MB_CONFIG_NO_ACCESS}.
 *   @traced_from{HLRQ_SHM_RIGHTS_OF_02}
 *
 * @design
 * 1. Set @p rights to @p{MB_CONFIG_NO_ACCESS}. @llrref{LLRQ_SHM_RIGHTS_OF_02}
 * 2. If @p{current_partition_arinc->is_posix} is true and @p{block->is_device}
 *    is false: @llrref{LLRQ_SHM_RIGHTS_OF_01}
 *    1. Set @p rights to @p{block->pid_to_rights[current_partition->space_id]}.
 * 3. Return @p rights. @llrref{LLRQ_SHM_RIGHTS_OF_01},
 *    @llrref{LLRQ_SHM_RIGHTS_OF_02}
 *
 * @calls
 * None.
 */
static mb_config_rights_e rights_of(const memory_block_t* block)
{
    mb_config_rights_e rights = MB_CONFIG_NO_ACCESS;

    if (current_partition_arinc->is_posix && !block->is_device) {
        rights = block->pid_to_rights[current_partition->space_id];
    }

    return rights;
}

/**
 * @funcname find_name
 *
 * @description
 * Finds the memory block with a name among those that can be shared memory
 * objects of the current partition. Capital and small letters are different.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name, with a 0 at its end.}
 * @endtable
 *
 * @return The number of the block, or jet_memory_blocks_n if there is none.
 *
 * @globals
 * @table
 * @row{jet_memory_blocks, memory_block_t[], The memory blocks of the module}
 * @row{jet_memory_blocks_n, size_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, uint32_t, The number of the block}
 * @row{i, uint32_t, The number of a block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_FIND_NAME_01}: If the current partition has access to a
 *   shared memory object on a memory block with the name @p name,
 *   @p find_name() shall return the number of the block.
 *   @traced_from{SRQ_JET_MEM_028, SRQ_JET_MEM_032}
 *   @traces_to{LLRQ_SHM_FIND_NAME_01}
 * - @hlrid{HLRQ_SHM_FIND_NAME_02}: If there is no such block, @p find_name()
 *   shall return the number of all blocks.
 *   @traced_from{SRQ_JET_MEM_028, SRQ_JET_MEM_032}
 *   @traces_to{LLRQ_SHM_FIND_NAME_02}
 *
 * @llr
 * - @llrid{LLRQ_SHM_FIND_NAME_01}: If @p strcmp() returns 0 for @p name and the
 *   @p name of one of the first @p{jet_memory_blocks_n} elements of
 *   @p{jet_memory_blocks}, and @p rights_of() does not return
 *   @p{MB_CONFIG_NO_ACCESS} for this element, @p find_name() shall return its
 *   index.
 *   @traced_from{HLRQ_SHM_FIND_NAME_01}
 * - @llrid{LLRQ_SHM_FIND_NAME_02}: If there is no element for which both is
 *   true, @p find_name() shall return @p{jet_memory_blocks_n}.
 *   @traced_from{HLRQ_SHM_FIND_NAME_02}
 *
 * @design
 * 1. Set @p found to @p{(uint32_t) jet_memory_blocks_n}.
 *    @llrref{LLRQ_SHM_FIND_NAME_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{jet_memory_blocks_n},
 *    repeat (after each pass: increment @p i): @llrref{LLRQ_SHM_FIND_NAME_01},
 *    @llrref{LLRQ_SHM_FIND_NAME_02}
 *    1. If @p{strcmp(jet_memory_blocks[i].name, name)} is equal to @p 0 and
 *       @p{rights_of(&jet_memory_blocks[i])} is not equal to
 *       @p{MB_CONFIG_NO_ACCESS}:
 *       1. Set @p found to @p i. @llrref{LLRQ_SHM_FIND_NAME_01}
 * 3. Return @p found. @llrref{LLRQ_SHM_FIND_NAME_01},
 *    @llrref{LLRQ_SHM_FIND_NAME_02}
 *
 * @calls
 * - strcmp()
 * - rights_of()
 */
static uint32_t find_name(const char* name)
{
    uint32_t found = (uint32_t) jet_memory_blocks_n;

    for (uint32_t i = 0U; i < jet_memory_blocks_n; i++) {
        if ((strcmp(jet_memory_blocks[i].name, name) == 0)
            && (rights_of(&jet_memory_blocks[i]) != MB_CONFIG_NO_ACCESS)) {
            found = i;
        }
    }

    return found;
}

/**
 * @funcname find_id
 *
 * @description
 * Gives the memory block of a shared memory object that exists and to which the
 * current partition has access.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the block, which may be any number.}
 * @endtable
 *
 * @return The block, or NULL if there is no such object.
 *
 * @globals
 * @table
 * @row{jet_memory_blocks, memory_block_t[], The memory blocks of the module}
 * @row{jet_memory_blocks_n, size_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{block, memory_block_t *, The block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_FIND_ID_01}: If @p id is the number of a memory block with
 *   a shared memory object that exists, and the current partition has access to
 *   it, @p find_id() shall return the address of the block.
 *   @traced_from{SRQ_JET_MEM_029, SRQ_JET_MEM_030, SRQ_JET_MEM_032}
 *   @traces_to{LLRQ_SHM_FIND_ID_01}
 * - @hlrid{HLRQ_SHM_FIND_ID_02}: If there is no such block, the object does not
 *   exist, or the current partition has no access to it, @p find_id() shall
 *   return NULL.
 *   @traced_from{SRQ_JET_MEM_029, SRQ_JET_MEM_030, SRQ_JET_MEM_032}
 *   @traces_to{LLRQ_SHM_FIND_ID_02}
 *
 * @llr
 * - @llrid{LLRQ_SHM_FIND_ID_01}: If @p id is less than @p{jet_memory_blocks_n},
 *   @p rights_of() does not return @p{MB_CONFIG_NO_ACCESS} for the element
 *   @p id of @p{jet_memory_blocks}, and @p exists of its @p object is true,
 *   @p find_id() shall return the address of this element.
 *   @traced_from{HLRQ_SHM_FIND_ID_01}
 * - @llrid{LLRQ_SHM_FIND_ID_02}: If @p id is not less than
 *   @p{jet_memory_blocks_n}, or @p rights_of() returns @p{MB_CONFIG_NO_ACCESS}
 *   for the element, or @p exists of its @p object is false, @p find_id() shall
 *   return NULL.
 *   @traced_from{HLRQ_SHM_FIND_ID_02}
 *
 * @design
 * 1. Set @p block to @p NULL. @llrref{LLRQ_SHM_FIND_ID_02}
 * 2. If @p id is less than @p{jet_memory_blocks_n},
 *    @p{rights_of(&jet_memory_blocks[id])} is not equal to
 *    @p{MB_CONFIG_NO_ACCESS} and @p{jet_memory_blocks[id].object.exists} is
 *    true: @llrref{LLRQ_SHM_FIND_ID_01}
 *    1. Set @p block to the address of @p{jet_memory_blocks[id]}.
 * 3. Return @p block. @llrref{LLRQ_SHM_FIND_ID_01},
 *    @llrref{LLRQ_SHM_FIND_ID_02}
 *
 * @calls
 * - rights_of()
 */
static memory_block_t* find_id(uint32_t id)
{
    memory_block_t* block = NULL;

    if ((id < jet_memory_blocks_n)
        && (rights_of(&jet_memory_blocks[id]) != MB_CONFIG_NO_ACCESS)
        && jet_memory_blocks[id].object.exists) {
        block = &jet_memory_blocks[id];
    }

    return block;
}

/**
 * @funcname copy_name
 *
 * @description
 * Copies a name from the memory of the partition, which may change it
 * meanwhile.
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name,
 *   MAX_NAME_LENGTH characters.}
 * @row{copy, char[], [out] The copy, MAX_NAME_LENGTH + 1 characters: with a 0
 *   at its end.}
 * @endtable
 *
 * @return TRUE, or FALSE if name is not a partition address.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_name, const char *, Kernel address of the name, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_COPY_NAME_01}: If the partition may read 30 characters at
 *   @p{name}, @p copy_name() shall store them and a 0 behind them at @p copy
 *   and return @p{TRUE}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_SHM_COPY_NAME_01}
 * - @hlrid{HLRQ_SHM_COPY_NAME_02}: If the partition may not read them,
 *   @p copy_name() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_SHM_COPY_NAME_02}
 *
 * @llr
 * - @llrid{LLRQ_SHM_COPY_NAME_01}: If @p jet_user_to_kernel_ro() returns an
 *   address for @p{MAX_NAME_LENGTH} characters at @p{name}, @p copy_name()
 *   shall copy them to @p{copy}, set the character behind them to 0 and return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_SHM_COPY_NAME_01}
 * - @llrid{LLRQ_SHM_COPY_NAME_02}: If @p jet_user_to_kernel_ro() returns NULL,
 *   @p copy_name() shall return @p{FALSE} without writing.
 *   @traced_from{HLRQ_SHM_COPY_NAME_02}
 *
 * @design
 * 1. Set @p k_name to @p{jet_user_to_kernel_ro(name, MAX_NAME_LENGTH)}.
 *    @llrref{LLRQ_SHM_COPY_NAME_01}, @llrref{LLRQ_SHM_COPY_NAME_02}
 * 2. If @p k_name is not NULL: @llrref{LLRQ_SHM_COPY_NAME_01}
 *    1. Call @p memcpy() with the arguments @p copy, @p k_name and
 *       @p{MAX_NAME_LENGTH}, and discard the result.
 *    2. Set @p{copy[MAX_NAME_LENGTH]} to @p{'\0'}.
 * 3. Return whether @p k_name is not NULL. @llrref{LLRQ_SHM_COPY_NAME_01},
 *    @llrref{LLRQ_SHM_COPY_NAME_02}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - memcpy()
 */
static pok_bool_t copy_name(const char* JET_USER name,
    char copy[MAX_NAME_LENGTH + 1])
{
    const char* JET_KUSER k_name = jet_user_to_kernel_ro(name, MAX_NAME_LENGTH);

    if (k_name != NULL) {
        (void) memcpy(copy, k_name, MAX_NAME_LENGTH);
        copy[MAX_NAME_LENGTH] = '\0';
    }

    return k_name != NULL;
}

/**
 * @funcname set_size
 *
 * @description
 * Sets the size of a shared memory object, unless pages that a partition has
 * mapped would have to go away. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{block, memory_block_t *, [in,out] The memory block of the object.}
 * @row{size, size_t, [in] The new size, in bytes.}
 * @endtable
 *
 * @return EOK; EFBIG if the block is smaller; EBUSY if the object would become
 *         smaller while a partition has it mapped.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_SET_SIZE_01}: If the memory block is not smaller than
 *   @p{size}, and the object is not larger than @p size or no partition has it
 *   mapped, @p set_size() shall set the size of the object to @p size and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_029}
 *   @traces_to{LLRQ_SHM_SET_SIZE_01}
 * - @hlrid{HLRQ_SHM_SET_SIZE_02}: If the memory block is smaller than @p{size},
 *   @p set_size() shall return @p{EFBIG} and leave the size as it is.
 *   @traced_from{SRQ_JET_MEM_029}
 *   @traces_to{LLRQ_SHM_SET_SIZE_02}
 * - @hlrid{HLRQ_SHM_SET_SIZE_03}: If the memory block is not smaller than
 *   @p{size}, the object is larger than @p{size}, and a partition has it
 *   mapped, @p set_size() shall return @p{EBUSY} and leave the size as it is.
 *   @traced_from{SRQ_JET_MEM_033}
 *   @traces_to{LLRQ_SHM_SET_SIZE_03}
 *
 * @llr
 * - @llrid{LLRQ_SHM_SET_SIZE_01}: If @p size is not greater than the @p size of
 *   @p{block}, and @p size is not less than @p object.size of @p block or its
 *   @p object.mapped_by is 0, @p set_size() shall set @p object.size to @p size
 *   and return @p{EOK}.
 *   @traced_from{HLRQ_SHM_SET_SIZE_01}
 * - @llrid{LLRQ_SHM_SET_SIZE_02}: If @p size is greater than the @p size of
 *   @p{block}, @p set_size() shall return @p{EFBIG} without changing the block.
 *   @traced_from{HLRQ_SHM_SET_SIZE_02}
 * - @llrid{LLRQ_SHM_SET_SIZE_03}: If @p size is not greater than the @p size of
 *   @p{block}, is less than its @p object.size and its @p object.mapped_by is
 *   not 0, @p set_size() shall return @p{EBUSY} without changing the block.
 *   @traced_from{HLRQ_SHM_SET_SIZE_03}
 *
 * @design
 * 1. Set @p ret to @p{EOK}. @llrref{LLRQ_SHM_SET_SIZE_01}
 * 2. If @p size is greater than @p{block->size}: @llrref{LLRQ_SHM_SET_SIZE_02}
 *    1. Set @p ret to @p{EFBIG}.
 * 3. Otherwise, if @p size is less than @p{block->object.size} and
 *    @p{block->object.mapped_by} is not equal to @p{0U}:
 *    @llrref{LLRQ_SHM_SET_SIZE_03}
 *    1. Set @p ret to @p{EBUSY}.
 * 4. Otherwise: @llrref{LLRQ_SHM_SET_SIZE_01}
 *    1. Set @p{block->object.size} to @p size.
 * 5. Return @p ret. @llrref{LLRQ_SHM_SET_SIZE_01},
 *    @llrref{LLRQ_SHM_SET_SIZE_02}, @llrref{LLRQ_SHM_SET_SIZE_03}
 *
 * @calls
 * None.
 */
static int32_t set_size(memory_block_t* block, size_t size)
{
    int32_t ret = EOK;

    if (size > block->size) {
        ret = EFBIG;
    } else if ((size < block->object.size)
               && (block->object.mapped_by != 0U)) {
        // The pages behind the new end would have to go away.
        ret = EBUSY;
    } else {
        block->object.size = size;
    }

    return ret;
}

/**
 * @funcname open_object
 *
 * @description
 * Checks whether the current partition may open a shared memory object that
 * exists, and sets its size to 0 if this is wanted. Called with preemption
 * disabled.
 *
 * @params
 * @table
 * @row{block, memory_block_t *, [in,out] The memory block of the object.}
 * @row{flags, uint32_t, [in] The flags of jet_shm_open().}
 * @endtable
 *
 * @return EOK; EEXIST if a new object is wanted; EACCES if the partition may
 *         not open it so; EBUSY if the size can't become 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{may_write, const pok_bool_t, Whether the partition may write to it}
 * @row{mode, const uint32_t, The permission bits of the object}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_OPEN_OBJECT_01}: If @p flags has no wish that the following
 *   requirements refuse, @p open_object() shall return @p{EOK}, with the size 0
 *   for the object if @p flags has @p{JET_SHM_TRUNCATE} (8), and otherwise with
 *   the size that it has.
 *   @traced_from{SRQ_JET_MEM_028}
 *   @traces_to{LLRQ_SHM_OPEN_OBJECT_03, LLRQ_SHM_OPEN_OBJECT_05}
 * - @hlrid{HLRQ_SHM_OPEN_OBJECT_02}: If @p flags has @p{JET_SHM_CREATE} (2) and
 *   @p{JET_SHM_EXCLUSIVE} (4), @p open_object() shall return @p{EEXIST}.
 *   @traced_from{SRQ_JET_MEM_034}
 *   @traces_to{LLRQ_SHM_OPEN_OBJECT_01}
 * - @hlrid{HLRQ_SHM_OPEN_OBJECT_03}: If the object has not the permission for
 *   reading, or @p flags has @p{JET_SHM_WRITE} (1) and the object has not the
 *   permission for writing or the configuration lets the partition only read
 *   the block, or @p flags has @p{JET_SHM_TRUNCATE} without @p{JET_SHM_WRITE},
 *   @p open_object() shall return @p{EACCES}.
 *   @traced_from{SRQ_JET_MEM_034}
 *   @traces_to{LLRQ_SHM_OPEN_OBJECT_02, LLRQ_SHM_OPEN_OBJECT_04}
 * - @hlrid{HLRQ_SHM_OPEN_OBJECT_04}: If the size has to become 0, but a
 *   partition has the object mapped and its size is not 0, @p open_object()
 *   shall return @p{EBUSY}.
 *   @traced_from{SRQ_JET_MEM_033}
 *   @traces_to{LLRQ_SHM_OPEN_OBJECT_05}
 *
 * @llr
 * - @llrid{LLRQ_SHM_OPEN_OBJECT_01}: If @p flags has the bits
 *   @p{JET_SHM_CREATE} and @p{JET_SHM_EXCLUSIVE}, @p open_object() shall return
 *   @p{EEXIST}.
 *   @traced_from{HLRQ_SHM_OPEN_OBJECT_02}
 * - @llrid{LLRQ_SHM_OPEN_OBJECT_02}: If @p flags has not both bits, and
 *   @p object.mode of @p block has not the bit @p{JET_SHM_MODE_READ}, or
 *   @p flags has @p{JET_SHM_WRITE} and @p object.mode has not
 *   @p{JET_SHM_MODE_WRITE} or @p rights_of() does not return
 *   @p{MB_CONFIG_READ_WRITE} for @p{block}, @p open_object() shall return
 *   @p{EACCES}.
 *   @traced_from{HLRQ_SHM_OPEN_OBJECT_03}
 * - @llrid{LLRQ_SHM_OPEN_OBJECT_03}: If these checks pass and @p flags has not
 *   the bit @p{JET_SHM_TRUNCATE}, @p open_object() shall return @p{EOK} without
 *   changing the object.
 *   @traced_from{HLRQ_SHM_OPEN_OBJECT_01}
 * - @llrid{LLRQ_SHM_OPEN_OBJECT_04}: If these checks pass and @p flags has the
 *   bit @p{JET_SHM_TRUNCATE}, but not @p{JET_SHM_WRITE}, @p open_object() shall
 *   return @p{EACCES} without changing the object.
 *   @traced_from{HLRQ_SHM_OPEN_OBJECT_03}
 * - @llrid{LLRQ_SHM_OPEN_OBJECT_05}: If these checks pass and @p flags has the
 *   bits @p{JET_SHM_TRUNCATE} and @p{JET_SHM_WRITE}, @p open_object() shall
 *   call @p set_size() once with @p block and 0, and return its result.
 *   @traced_from{HLRQ_SHM_OPEN_OBJECT_01, HLRQ_SHM_OPEN_OBJECT_04}
 *
 * @design
 * 1. Set @p mode to @p{block->object.mode}. @llrref{LLRQ_SHM_OPEN_OBJECT_02}
 * 2. Set @p may_write to whether @p{(mode & JET_SHM_MODE_WRITE)} is not equal
 *    to @p{0U} and @p{rights_of(block)} is equal to @p{MB_CONFIG_READ_WRITE}.
 *    @llrref{LLRQ_SHM_OPEN_OBJECT_02}
 * 3. Set @p ret to @p{EOK}. @llrref{LLRQ_SHM_OPEN_OBJECT_03}
 * 4. If @p{(flags & JET_SHM_CREATE)} is not equal to @p{0U} and
 *    @p{(flags & JET_SHM_EXCLUSIVE)} is not equal to @p{0U}:
 *    @llrref{LLRQ_SHM_OPEN_OBJECT_01}
 *    1. Set @p ret to @p{EEXIST}.
 * 5. Otherwise, if @p{(mode & JET_SHM_MODE_READ)} is equal to @p{0U}, or
 *    @p{(flags & JET_SHM_WRITE)} is not equal to @p{0U} and @p may_write is
 *    false: @llrref{LLRQ_SHM_OPEN_OBJECT_02}
 *    1. Set @p ret to @p{EACCES}.
 * 6. Otherwise, if @p{(flags & JET_SHM_TRUNCATE)} is not equal to @p{0U}:
 *    @llrref{LLRQ_SHM_OPEN_OBJECT_03}, @llrref{LLRQ_SHM_OPEN_OBJECT_04},
 *    @llrref{LLRQ_SHM_OPEN_OBJECT_05}
 *    1. If @p{(flags & JET_SHM_WRITE)} is equal to @p{0U}:
 *       @llrref{LLRQ_SHM_OPEN_OBJECT_04}
 *       1. Set @p ret to @p{EACCES}.
 *    2. Otherwise: @llrref{LLRQ_SHM_OPEN_OBJECT_05}
 *       1. Set @p ret to @p{set_size(block, 0U)}.
 * 7. Return @p ret. @llrref{LLRQ_SHM_OPEN_OBJECT_01},
 *    @llrref{LLRQ_SHM_OPEN_OBJECT_02}, @llrref{LLRQ_SHM_OPEN_OBJECT_03},
 *    @llrref{LLRQ_SHM_OPEN_OBJECT_04}, @llrref{LLRQ_SHM_OPEN_OBJECT_05}
 *
 * @calls
 * - rights_of()
 * - set_size()
 */
static int32_t open_object(memory_block_t* block, uint32_t flags)
{
    const uint32_t mode = block->object.mode;
    const pok_bool_t may_write = ((mode & JET_SHM_MODE_WRITE) != 0U)
        && (rights_of(block) == MB_CONFIG_READ_WRITE);
    int32_t ret = EOK;

    if (((flags & JET_SHM_CREATE) != 0U)
        && ((flags & JET_SHM_EXCLUSIVE) != 0U)) {
        ret = EEXIST;
    } else if (((mode & JET_SHM_MODE_READ) == 0U)
               || (((flags & JET_SHM_WRITE) != 0U) && !may_write)) {
        ret = EACCES;
    } else if ((flags & JET_SHM_TRUNCATE) == 0U) {
        // The object stays as it is.
    } else if ((flags & JET_SHM_WRITE) == 0U) {
        ret = EACCES;
    } else {
        ret = set_size(block, 0U);
    }

    return ret;
}

/**
 * @funcname tell_status
 *
 * @description
 * Stores the status of a shared memory object. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of its memory block.}
 * @row{status, jet_shm_status_t *, [out] The status.}
 * @endtable
 *
 * @globals
 * @table
 * @row{jet_memory_blocks, memory_block_t[], The memory blocks of the module}
 * @endtable
 *
 * @locals
 * @table
 * @row{block, const memory_block_t *, The memory block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_TELL_STATUS_01}: @p tell_status() shall store at @p status
 *   the number @p{id}, the permission bits and the size of the object on this
 *   memory block, and 1 if the current partition may write to the block, or 0
 *   if it may not.
 *   @traced_from{SRQ_JET_MEM_028, SRQ_JET_MEM_032}
 *   @traces_to{LLRQ_SHM_TELL_STATUS_01, LLRQ_SHM_TELL_STATUS_02}
 *
 * @llr
 * - @llrid{LLRQ_SHM_TELL_STATUS_01}: @p tell_status() shall set @p id of
 *   @p status to @p{id}, and its @p mode and @p size to those of the @p object
 *   of the element @p id of @p{jet_memory_blocks}.
 *   @traced_from{HLRQ_SHM_TELL_STATUS_01}
 * - @llrid{LLRQ_SHM_TELL_STATUS_02}: @p tell_status() shall set @p may_write of
 *   @p status to 1 if @p rights_of() returns @p{MB_CONFIG_READ_WRITE} for this
 *   element, and to 0 if it does not.
 *   @traced_from{HLRQ_SHM_TELL_STATUS_01}
 *
 * @design
 * 1. Set @p block to the address of @p{jet_memory_blocks[id]}.
 *    @llrref{LLRQ_SHM_TELL_STATUS_01}, @llrref{LLRQ_SHM_TELL_STATUS_02}
 * 2. Set @p{status->id} to @p id. @llrref{LLRQ_SHM_TELL_STATUS_01}
 * 3. Set @p{status->mode} to @p{block->object.mode}.
 *    @llrref{LLRQ_SHM_TELL_STATUS_01}
 * 4. Set @p{status->size} to @p{block->object.size}.
 *    @llrref{LLRQ_SHM_TELL_STATUS_01}
 * 5. Set @p{status->may_write} to @p{0U}. @llrref{LLRQ_SHM_TELL_STATUS_02}
 * 6. If @p{rights_of(block)} is equal to @p{MB_CONFIG_READ_WRITE}:
 *    @llrref{LLRQ_SHM_TELL_STATUS_02}
 *    1. Set @p{status->may_write} to @p{1U}.
 *
 * @calls
 * - rights_of()
 */
static void tell_status(uint32_t id, jet_shm_status_t* status)
{
    const memory_block_t* block = &jet_memory_blocks[id];

    status->id = id;
    status->mode = block->object.mode;
    status->size = block->object.size;
    status->may_write = 0U;
    if (rights_of(block) == MB_CONFIG_READ_WRITE) {
        status->may_write = 1U;
    }
}

/**
 * @funcname jet_shm_open
 *
 * @description
 * Opens the shared memory object with a name for the current partition (a
 * syscall), and creates it if this is wanted and it does not exist. The object
 * is the memory block of the configuration with this name. It has the size 0 at
 * first, and its memory only zeros, since the kernel clears the blocks when the
 * module starts.
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name,
 *   MAX_NAME_LENGTH characters.}
 * @row{flags, uint32_t, [in] How to open it: JET_SHM_WRITE, JET_SHM_CREATE,
 *   JET_SHM_EXCLUSIVE and JET_SHM_TRUNCATE.}
 * @row{mode, uint32_t, [in] The permission bits of a new object.}
 * @row{status, jet_shm_status_t * JET_USER, [out] Partition address of the
 *   status of the object.}
 * @endtable
 *
 * @return EOK; EFAULT if name or status is not a partition address; ENOENT if
 *         there is no such object; EACCES if the partition may not create it or
 *         not open it so; EEXIST if a new one is wanted, but it exists; EBUSY
 *         if its size can't become 0.
 *
 * @globals
 * @table
 * @row{jet_memory_blocks, memory_block_t[], The memory blocks of the module}
 * @row{jet_memory_blocks_n, size_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{block, memory_block_t *, The memory block of the object}
 * @row{id, uint32_t, Its number}
 * @row{k_name, char[], A copy of the name}
 * @row{k_status, jet_shm_status_t *, Kernel address of the status, or NULL}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_JET_SHM_OPEN_01}: If the object @p name does not exist,
 *   @p flags has @p{JET_SHM_CREATE} (2), and the partition may write to the
 *   memory block with this name, @p jet_shm_open() shall create the object with
 *   the size 0 and the permission bits of @p{mode}, store its status at
 *   @p status and return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_027}
 *   @traces_to{LLRQ_SHM_JET_SHM_OPEN_06, LLRQ_SHM_JET_SHM_OPEN_07,
 *     LLRQ_SHM_JET_SHM_OPEN_08}
 * - @hlrid{HLRQ_SHM_JET_SHM_OPEN_02}: If the object @p name exists and the
 *   partition may open it as @p flags says, @p jet_shm_open() shall store its
 *   status at @p status and return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_028}
 *   @traces_to{LLRQ_SHM_JET_SHM_OPEN_03, LLRQ_SHM_JET_SHM_OPEN_07,
 *     LLRQ_SHM_JET_SHM_OPEN_08}
 * - @hlrid{HLRQ_SHM_JET_SHM_OPEN_03}: If the partition may not read 30
 *   characters at @p{name}, or may not write at @p{status}, @p jet_shm_open()
 *   shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_MEM_017}
 *   @traces_to{LLRQ_SHM_JET_SHM_OPEN_01}
 * - @hlrid{HLRQ_SHM_JET_SHM_OPEN_04}: If the configuration gives the partition
 *   no memory block with the name @p{name}, or the object does not exist, and
 *   @p flags has not @p{JET_SHM_CREATE}, @p jet_shm_open() shall return
 *   @p{ENOENT}.
 *   @traced_from{SRQ_JET_MEM_034}
 *   @traces_to{LLRQ_SHM_JET_SHM_OPEN_02, LLRQ_SHM_JET_SHM_OPEN_04}
 * - @hlrid{HLRQ_SHM_JET_SHM_OPEN_05}: If @p flags has @p{JET_SHM_CREATE}, and
 *   the configuration gives the partition no memory block with the name
 *   @p{name}, or the object does not exist and the partition may only read the
 *   block, @p jet_shm_open() shall return @p{EACCES} without creating an
 *   object.
 *   @traced_from{SRQ_JET_MEM_034}
 *   @traces_to{LLRQ_SHM_JET_SHM_OPEN_02, LLRQ_SHM_JET_SHM_OPEN_05}
 * - @hlrid{HLRQ_SHM_JET_SHM_OPEN_06}: If the object exists and the partition
 *   may not open it as @p flags says, @p jet_shm_open() shall return the error
 *   of @p open_object() (@p{EEXIST}, @p{EACCES} or @p{EBUSY}).
 *   @traced_from{SRQ_JET_MEM_033, SRQ_JET_MEM_034}
 *   @traces_to{LLRQ_SHM_JET_SHM_OPEN_03}
 *
 * @llr
 * - @llrid{LLRQ_SHM_JET_SHM_OPEN_01}: If @p jet_user_to_kernel_typed() returns
 *   NULL for @p{status}, or @p copy_name() returns false for @p{name},
 *   @p jet_shm_open() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_SHM_JET_SHM_OPEN_03}
 * - @llrid{LLRQ_SHM_JET_SHM_OPEN_02}: If @p find_name() returns
 *   @p{jet_memory_blocks_n} for the copy of the name, @p jet_shm_open() shall
 *   return @p{EACCES} if @p flags has the bit @p{JET_SHM_CREATE}, and
 *   @p{ENOENT} if it has not.
 *   @traced_from{HLRQ_SHM_JET_SHM_OPEN_04, HLRQ_SHM_JET_SHM_OPEN_05}
 * - @llrid{LLRQ_SHM_JET_SHM_OPEN_03}: If @p find_name() returns the index of a
 *   block whose @p object.exists is true, @p jet_shm_open() shall call
 *   @p open_object() once with the block and @p{flags}, and return its result.
 *   @traced_from{HLRQ_SHM_JET_SHM_OPEN_02, HLRQ_SHM_JET_SHM_OPEN_06}
 * - @llrid{LLRQ_SHM_JET_SHM_OPEN_04}: If @p object.exists of the block is false
 *   and @p flags has not the bit @p{JET_SHM_CREATE}, @p jet_shm_open() shall
 *   return @p{ENOENT}.
 *   @traced_from{HLRQ_SHM_JET_SHM_OPEN_04}
 * - @llrid{LLRQ_SHM_JET_SHM_OPEN_05}: If @p object.exists of the block is
 *   false, @p flags has the bit @p{JET_SHM_CREATE} and @p rights_of() does not
 *   return @p{MB_CONFIG_READ_WRITE} for the block, @p jet_shm_open() shall
 *   return @p{EACCES}.
 *   @traced_from{HLRQ_SHM_JET_SHM_OPEN_05}
 * - @llrid{LLRQ_SHM_JET_SHM_OPEN_06}: If @p object.exists of the block is
 *   false, @p flags has the bit @p{JET_SHM_CREATE} and @p rights_of() returns
 *   @p{MB_CONFIG_READ_WRITE} for the block, @p jet_shm_open() shall set
 *   @p object.exists to @p{TRUE}, @p object.mode to the bits
 *   @p{JET_SHM_MODE_ALL} of @p mode and @p object.size to 0, and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_SHM_JET_SHM_OPEN_01}
 * - @llrid{LLRQ_SHM_JET_SHM_OPEN_07}: If it returns @p{EOK}, @p jet_shm_open()
 *   shall call @p tell_status() once with the index of the block and the kernel
 *   address of @p{status}.
 *   @traced_from{HLRQ_SHM_JET_SHM_OPEN_01, HLRQ_SHM_JET_SHM_OPEN_02}
 * - @llrid{LLRQ_SHM_JET_SHM_OPEN_08}: @p jet_shm_open() shall look at
 *   @p object.exists, and do what follows from it, between one call of
 *   @p pok_preemption_disable() and one of @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_SHM_JET_SHM_OPEN_01, HLRQ_SHM_JET_SHM_OPEN_02}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_SHM_JET_SHM_OPEN_01}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_SHM_JET_SHM_OPEN_06}
 * 3. If @p k_status is NULL or @p{copy_name(name, k_name)} is false:
 *    @llrref{LLRQ_SHM_JET_SHM_OPEN_01}
 *    1. Return @p{EFAULT}.
 * 4. Set @p id to @p{find_name(k_name)}. @llrref{LLRQ_SHM_JET_SHM_OPEN_02},
 *    @llrref{LLRQ_SHM_JET_SHM_OPEN_03}
 * 5. If @p id is equal to @p{jet_memory_blocks_n}:
 *    @llrref{LLRQ_SHM_JET_SHM_OPEN_02}
 *    1. If @p{(flags & JET_SHM_CREATE)} is not equal to @p{0U}:
 *       1. Set @p ret to @p{EACCES}.
 *    2. Otherwise:
 *       1. Set @p ret to @p{ENOENT}.
 * 6. Otherwise: @llrref{LLRQ_SHM_JET_SHM_OPEN_03},
 *    @llrref{LLRQ_SHM_JET_SHM_OPEN_04}, @llrref{LLRQ_SHM_JET_SHM_OPEN_05},
 *    @llrref{LLRQ_SHM_JET_SHM_OPEN_06}, @llrref{LLRQ_SHM_JET_SHM_OPEN_07},
 *    @llrref{LLRQ_SHM_JET_SHM_OPEN_08}
 *    1. Set @p block to the address of @p{jet_memory_blocks[id]}.
 *       @llrref{LLRQ_SHM_JET_SHM_OPEN_03}
 *    2. Call @p pok_preemption_disable(). @llrref{LLRQ_SHM_JET_SHM_OPEN_08}
 *    3. If @p{block->object.exists} is true: @llrref{LLRQ_SHM_JET_SHM_OPEN_03}
 *       1. Set @p ret to @p{open_object(block, flags)}.
 *    4. Otherwise, if @p{(flags & JET_SHM_CREATE)} is equal to @p{0U}:
 *       @llrref{LLRQ_SHM_JET_SHM_OPEN_04}
 *       1. Set @p ret to @p{ENOENT}.
 *    5. Otherwise, if @p{rights_of(block)} is not equal to
 *       @p{MB_CONFIG_READ_WRITE}: @llrref{LLRQ_SHM_JET_SHM_OPEN_05}
 *       1. Set @p ret to @p{EACCES}.
 *    6. Otherwise: @llrref{LLRQ_SHM_JET_SHM_OPEN_06}
 *       1. Set @p{block->object.exists} to @p{TRUE}.
 *       2. Set @p{block->object.mode} to @p{mode & JET_SHM_MODE_ALL}.
 *       3. Set @p{block->object.size} to @p{0U}.
 *    7. If @p ret is equal to @p{EOK}: @llrref{LLRQ_SHM_JET_SHM_OPEN_07}
 *       1. Call @p tell_status() with the arguments @p id and @p k_status.
 *    8. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_SHM_JET_SHM_OPEN_08}
 * 7. Return @p ret. @llrref{LLRQ_SHM_JET_SHM_OPEN_02},
 *    @llrref{LLRQ_SHM_JET_SHM_OPEN_03}, @llrref{LLRQ_SHM_JET_SHM_OPEN_04},
 *    @llrref{LLRQ_SHM_JET_SHM_OPEN_05}, @llrref{LLRQ_SHM_JET_SHM_OPEN_06}
 *
 * @calls
 * - jet_user_to_kernel()
 * - copy_name()
 * - find_name()
 * - pok_preemption_disable()
 * - open_object()
 * - rights_of()
 * - tell_status()
 * - `__pok_preemption_enable()`
 */
int32_t jet_shm_open(const char* JET_USER name, uint32_t flags, uint32_t mode,
    jet_shm_status_t* JET_USER status)
{
    char k_name[MAX_NAME_LENGTH + 1];
    jet_shm_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);
    int32_t ret = EOK;
    uint32_t id;

    if ((k_status == NULL) || !copy_name(name, k_name)) {
        return EFAULT;
    }

    id = find_name(k_name);
    if (id == jet_memory_blocks_n) {
        // The configuration doesn't give the partition such an object.
        if ((flags & JET_SHM_CREATE) != 0U) {
            ret = EACCES;
        } else {
            ret = ENOENT;
        }
    } else {
        memory_block_t* block = &jet_memory_blocks[id];

        pok_preemption_disable();
        if (block->object.exists) {
            ret = open_object(block, flags);
        } else if ((flags & JET_SHM_CREATE) == 0U) {
            ret = ENOENT;
        } else if (rights_of(block) != MB_CONFIG_READ_WRITE) {
            // It would change something for the other partitions.
            ret = EACCES;
        } else {
            block->object.exists = TRUE;
            block->object.mode = mode & JET_SHM_MODE_ALL;
            block->object.size = 0U;
        }
        if (ret == EOK) {
            tell_status(id, k_status);
        }
        __pok_preemption_enable();
    }

    return ret;
}

/**
 * @funcname jet_shm_truncate
 *
 * @description
 * Sets the size of a shared memory object (a syscall), if the current partition
 * may write to it.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number that jet_shm_open() has given.}
 * @row{size, size_t, [in] The new size, in bytes.}
 * @endtable
 *
 * @return EOK; ENOENT if there is no such object; EACCES if the partition may
 *         only read it; EFBIG if its memory block is smaller; EBUSY if it would
 *         become smaller while a partition has it mapped.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{block, memory_block_t *, The memory block of the object, or NULL}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_JET_SHM_TRUNCATE_01}: If @p id is that of an object to
 *   which the partition may write, @p jet_shm_truncate() shall set its size to
 *   @p size and return @p{EOK}, or return the error of @p set_size() (@p{EFBIG}
 *   or @p{EBUSY}) and leave the size as it is.
 *   @traced_from{SRQ_JET_MEM_029, SRQ_JET_MEM_033}
 *   @traces_to{LLRQ_SHM_JET_SHM_TRUNCATE_03}
 * - @hlrid{HLRQ_SHM_JET_SHM_TRUNCATE_02}: If the partition has no such object,
 *   @p jet_shm_truncate() shall return @p{ENOENT}.
 *   @traced_from{SRQ_JET_MEM_029}
 *   @traces_to{LLRQ_SHM_JET_SHM_TRUNCATE_01}
 * - @hlrid{HLRQ_SHM_JET_SHM_TRUNCATE_03}: If the configuration lets the
 *   partition only read the object, @p jet_shm_truncate() shall return
 *   @p{EACCES} and leave the size as it is.
 *   @traced_from{SRQ_JET_MEM_029}
 *   @traces_to{LLRQ_SHM_JET_SHM_TRUNCATE_02}
 *
 * @llr
 * - @llrid{LLRQ_SHM_JET_SHM_TRUNCATE_01}: If @p find_id() returns NULL for
 *   @p{id}, @p jet_shm_truncate() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_SHM_JET_SHM_TRUNCATE_02}
 * - @llrid{LLRQ_SHM_JET_SHM_TRUNCATE_02}: If @p find_id() returns a block for
 *   which @p rights_of() does not return @p{MB_CONFIG_READ_WRITE},
 *   @p jet_shm_truncate() shall return @p{EACCES}.
 *   @traced_from{HLRQ_SHM_JET_SHM_TRUNCATE_03}
 * - @llrid{LLRQ_SHM_JET_SHM_TRUNCATE_03}: If @p find_id() returns a block for
 *   which @p rights_of() returns @p{MB_CONFIG_READ_WRITE},
 *   @p jet_shm_truncate() shall call @p set_size() once with the block and
 *   @p{size}, between @p pok_preemption_disable() and
 *   @p{__pok_preemption_enable()}, and return its result.
 *   @traced_from{HLRQ_SHM_JET_SHM_TRUNCATE_01}
 *
 * @design
 * 1. Set @p block to @p{find_id(id)}. @llrref{LLRQ_SHM_JET_SHM_TRUNCATE_01},
 *    @llrref{LLRQ_SHM_JET_SHM_TRUNCATE_02},
 *    @llrref{LLRQ_SHM_JET_SHM_TRUNCATE_03}
 * 2. If @p block is NULL: @llrref{LLRQ_SHM_JET_SHM_TRUNCATE_01}
 *    1. Set @p ret to @p{ENOENT}.
 * 3. Otherwise, if @p{rights_of(block)} is not equal to
 *    @p{MB_CONFIG_READ_WRITE}: @llrref{LLRQ_SHM_JET_SHM_TRUNCATE_02}
 *    1. Set @p ret to @p{EACCES}.
 * 4. Otherwise: @llrref{LLRQ_SHM_JET_SHM_TRUNCATE_03}
 *    1. Call @p pok_preemption_disable().
 *    2. Set @p ret to @p{set_size(block, size)}.
 *    3. Call @p{__pok_preemption_enable()}.
 * 5. Return @p ret. @llrref{LLRQ_SHM_JET_SHM_TRUNCATE_01},
 *    @llrref{LLRQ_SHM_JET_SHM_TRUNCATE_02},
 *    @llrref{LLRQ_SHM_JET_SHM_TRUNCATE_03}
 *
 * @calls
 * - find_id()
 * - rights_of()
 * - pok_preemption_disable()
 * - set_size()
 * - `__pok_preemption_enable()`
 */
int32_t jet_shm_truncate(uint32_t id, size_t size)
{
    memory_block_t* block = find_id(id);
    int32_t ret;

    if (block == NULL) {
        ret = ENOENT;
    } else if (rights_of(block) != MB_CONFIG_READ_WRITE) {
        ret = EACCES;
    } else {
        pok_preemption_disable();
        ret = set_size(block, size);
        __pok_preemption_enable();
    }

    return ret;
}

/**
 * @funcname find_view
 *
 * @description
 * Tells where the current partition sees a memory block with an access. If it
 * may write to the block, it sees it at two places, and can only read at one of
 * them.
 *
 * @params
 * @table
 * @row{block, const memory_block_t *, [in] The memory block.}
 * @row{access, uint32_t, [in] The access: JET_SHM_MAP_NONE, JET_SHM_MAP_READ or
 *   JET_SHM_MAP_WRITE.}
 * @row{view, uint64_t *, [out] How far behind the address of the block.}
 * @endtable
 *
 * @return EOK; EINVAL if access is none of these; EACCES if the partition may
 *         only read the block.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{may_write, const pok_bool_t, Whether the partition may write to the
 *   block}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_FIND_VIEW_01}: For @p{JET_SHM_MAP_NONE} (0), @p find_view()
 *   shall store at @p view the distance of a place where nothing is mapped, 16
 *   GiB, and return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_030}
 *   @traces_to{LLRQ_SHM_FIND_VIEW_01}
 * - @hlrid{HLRQ_SHM_FIND_VIEW_02}: For @p{JET_SHM_MAP_READ} (1), @p find_view()
 *   shall store at @p view the distance of a place where the partition can only
 *   read the block (8 GiB if it may write to the block, and 0 if it may not),
 *   and return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_031}
 *   @traces_to{LLRQ_SHM_FIND_VIEW_02}
 * - @hlrid{HLRQ_SHM_FIND_VIEW_03}: For @p{JET_SHM_MAP_WRITE} (2), and if the
 *   partition may write to the block, @p find_view() shall store 0 at @p view
 *   and return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_030}
 *   @traces_to{LLRQ_SHM_FIND_VIEW_03}
 * - @hlrid{HLRQ_SHM_FIND_VIEW_04}: For @p{JET_SHM_MAP_WRITE}, and if the
 *   partition may only read the block, @p find_view() shall return @p{EACCES}.
 *   @traced_from{SRQ_JET_MEM_030}
 *   @traces_to{LLRQ_SHM_FIND_VIEW_04}
 * - @hlrid{HLRQ_SHM_FIND_VIEW_05}: For any other @p{access}, @p find_view()
 *   shall return @p{EINVAL}.
 *   @traced_from{SRQ_JET_MEM_030}
 *   @traces_to{LLRQ_SHM_FIND_VIEW_05}
 *
 * @llr
 * - @llrid{LLRQ_SHM_FIND_VIEW_01}: If @p access is @p{JET_SHM_MAP_NONE},
 *   @p find_view() shall store @p{JET_MEMORY_BLOCK_NO_ACCESS} at @p view and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_SHM_FIND_VIEW_01}
 * - @llrid{LLRQ_SHM_FIND_VIEW_02}: If @p access is @p{JET_SHM_MAP_READ},
 *   @p find_view() shall store at @p view @p{JET_MEMORY_BLOCK_READ_VIEW} if
 *   @p rights_of() returns @p{MB_CONFIG_READ_WRITE} for @p{block}, and 0 if it
 *   does not, and return @p{EOK}.
 *   @traced_from{HLRQ_SHM_FIND_VIEW_02}
 * - @llrid{LLRQ_SHM_FIND_VIEW_03}: If @p access is @p{JET_SHM_MAP_WRITE} and
 *   @p rights_of() returns @p{MB_CONFIG_READ_WRITE} for @p{block},
 *   @p find_view() shall store 0 at @p view and return @p{EOK}.
 *   @traced_from{HLRQ_SHM_FIND_VIEW_03}
 * - @llrid{LLRQ_SHM_FIND_VIEW_04}: If @p access is @p{JET_SHM_MAP_WRITE} and
 *   @p rights_of() does not return @p{MB_CONFIG_READ_WRITE} for @p{block},
 *   @p find_view() shall return @p{EACCES}.
 *   @traced_from{HLRQ_SHM_FIND_VIEW_04}
 * - @llrid{LLRQ_SHM_FIND_VIEW_05}: If @p access is none of
 *   @p{JET_SHM_MAP_NONE}, @p{JET_SHM_MAP_READ} and @p{JET_SHM_MAP_WRITE},
 *   @p find_view() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_SHM_FIND_VIEW_05}
 *
 * @design
 * 1. Set @p may_write to whether @p{rights_of(block)} is equal to
 *    @p{MB_CONFIG_READ_WRITE}. @llrref{LLRQ_SHM_FIND_VIEW_02},
 *    @llrref{LLRQ_SHM_FIND_VIEW_03}, @llrref{LLRQ_SHM_FIND_VIEW_04}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_SHM_FIND_VIEW_01},
 *    @llrref{LLRQ_SHM_FIND_VIEW_02}, @llrref{LLRQ_SHM_FIND_VIEW_03}
 * 3. Set @p{*view} to @p{0U}. @llrref{LLRQ_SHM_FIND_VIEW_02},
 *    @llrref{LLRQ_SHM_FIND_VIEW_03}
 * 4. If @p access is equal to @p{JET_SHM_MAP_NONE}:
 *    @llrref{LLRQ_SHM_FIND_VIEW_01}
 *    1. Set @p{*view} to @p{JET_MEMORY_BLOCK_NO_ACCESS}.
 * 5. Otherwise, if @p access is equal to @p{JET_SHM_MAP_READ}:
 *    @llrref{LLRQ_SHM_FIND_VIEW_02}
 *    1. If @p may_write is true:
 *       1. Set @p{*view} to @p{JET_MEMORY_BLOCK_READ_VIEW}.
 * 6. Otherwise, if @p access is not equal to @p{JET_SHM_MAP_WRITE}:
 *    @llrref{LLRQ_SHM_FIND_VIEW_05}
 *    1. Set @p ret to @p{EINVAL}.
 * 7. Otherwise, if @p may_write is false: @llrref{LLRQ_SHM_FIND_VIEW_04}
 *    1. Set @p ret to @p{EACCES}.
 * 8. Return @p ret. @llrref{LLRQ_SHM_FIND_VIEW_01},
 *    @llrref{LLRQ_SHM_FIND_VIEW_02}, @llrref{LLRQ_SHM_FIND_VIEW_03},
 *    @llrref{LLRQ_SHM_FIND_VIEW_04}, @llrref{LLRQ_SHM_FIND_VIEW_05}
 *
 * @calls
 * - rights_of()
 */
static int32_t find_view(const memory_block_t* block, uint32_t access,
    uint64_t* view)
{
    const pok_bool_t may_write = rights_of(block) == MB_CONFIG_READ_WRITE;
    int32_t ret = EOK;

    *view = 0U;
    if (access == JET_SHM_MAP_NONE) {
        *view = JET_MEMORY_BLOCK_NO_ACCESS;
    } else if (access == JET_SHM_MAP_READ) {
        // One that can't write to it only reads it at its address.
        if (may_write) {
            *view = JET_MEMORY_BLOCK_READ_VIEW;
        }
    } else if (access != JET_SHM_MAP_WRITE) {
        ret = EINVAL;
    } else if (!may_write) {
        ret = EACCES;
    } else {
        // It is at the address of the block.
    }

    return ret;
}

/**
 * @funcname map_part
 *
 * @description
 * Checks the part of a shared memory object that the current partition wants to
 * map, and notes that it has it mapped. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{object, jet_shm_object_t *, [in,out] The object.}
 * @row{part, const jet_shm_part_t *, [in] The part.}
 * @endtable
 *
 * @return EOK; EINVAL if the offset is not a multiple of the page size or the
 *         length is 0; ENXIO if the part is not in the object.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{end, const size_t, The end of the last page of the object}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_MAP_PART_01}: If the offset of @p part is a multiple of
 *   4096, its length is not 0, and it ends before the end of the last page of
 *   the object, or there, @p map_part() shall note that the partition has the
 *   object mapped and return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_030, SRQ_JET_MEM_033}
 *   @traces_to{LLRQ_SHM_MAP_PART_01}
 * - @hlrid{HLRQ_SHM_MAP_PART_02}: If the offset of @p part is no multiple of
 *   4096, or its length is 0, @p map_part() shall return @p{EINVAL}.
 *   @traced_from{SRQ_JET_MEM_030}
 *   @traces_to{LLRQ_SHM_MAP_PART_02}
 * - @hlrid{HLRQ_SHM_MAP_PART_03}: If @p part begins or ends behind the last
 *   page of the object, @p map_part() shall return @p{ENXIO}.
 *   @traced_from{SRQ_JET_MEM_030}
 *   @traces_to{LLRQ_SHM_MAP_PART_03}
 *
 * @llr
 * - @llrid{LLRQ_SHM_MAP_PART_01}: If the @p offset of @p part is a multiple of
 *   @p{PAGE_SIZE}, its @p length is not 0, and both together are not greater
 *   than the @p size of @p object rounded up to @p{PAGE_SIZE}, @p map_part()
 *   shall set the bit that @p partition_bit() returns in @p mapped_by of
 *   @p object and return @p{EOK}.
 *   @traced_from{HLRQ_SHM_MAP_PART_01}
 * - @llrid{LLRQ_SHM_MAP_PART_02}: If the @p offset of @p part is not a multiple
 *   of @p{PAGE_SIZE}, or its @p length is 0, @p map_part() shall return
 *   @p{EINVAL} without changing the object.
 *   @traced_from{HLRQ_SHM_MAP_PART_02}
 * - @llrid{LLRQ_SHM_MAP_PART_03}: If the @p offset of @p part is a multiple of
 *   @p{PAGE_SIZE} and its @p length is not 0, but the @p offset is greater than
 *   the @p size of @p object rounded up to @p{PAGE_SIZE}, or the @p length is
 *   greater than what is left behind the @p offset, @p map_part() shall return
 *   @p{ENXIO} without changing the object.
 *   @traced_from{HLRQ_SHM_MAP_PART_03}
 *
 * @design
 * 1. Set @p end to @p{ALIGN_VAL(object->size, PAGE_SIZE)}.
 *    @llrref{LLRQ_SHM_MAP_PART_01}, @llrref{LLRQ_SHM_MAP_PART_03}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_SHM_MAP_PART_01}
 * 3. If @p{(part->offset % PAGE_SIZE)} is not equal to @p{0U} or
 *    @p{part->length} is equal to @p{0U}: @llrref{LLRQ_SHM_MAP_PART_02}
 *    1. Set @p ret to @p{EINVAL}.
 * 4. Otherwise, if @p{part->offset} is greater than @p end or @p{part->length}
 *    is greater than @p{(end - part->offset)}: @llrref{LLRQ_SHM_MAP_PART_03}
 *    1. Set @p ret to @p{ENXIO}.
 * 5. Otherwise: @llrref{LLRQ_SHM_MAP_PART_01}
 *    1. Set the bits @p partition_bit() in @p{object->mapped_by}.
 * 6. Return @p ret. @llrref{LLRQ_SHM_MAP_PART_01},
 *    @llrref{LLRQ_SHM_MAP_PART_02}, @llrref{LLRQ_SHM_MAP_PART_03}
 *
 * @calls
 * - ALIGN_VAL()
 * - partition_bit()
 */
static int32_t map_part(jet_shm_object_t* object, const jet_shm_part_t* part)
{
    // The whole last page of the object can be mapped.
    const size_t end = ALIGN_VAL(object->size, PAGE_SIZE);
    int32_t ret = EOK;

    if (((part->offset % PAGE_SIZE) != 0U) || (part->length == 0U)) {
        ret = EINVAL;
    } else if ((part->offset > end)
               || (part->length > (end - part->offset))) {
        ret = ENXIO;
    } else {
        object->mapped_by |= partition_bit();
    }

    return ret;
}

/**
 * @funcname jet_shm_map
 *
 * @description
 * Tells the current partition at which address it sees a part of a shared
 * memory object (a syscall). The memory is mapped there since the module has
 * started: the page tables don't change. As long as the partition runs, no
 * partition can make the object smaller after that.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number that jet_shm_open() has given.}
 * @row{part, const jet_shm_part_t * JET_USER, [in] Partition address of the
 *   part, with the access that the partition wants.}
 * @row{address, uintptr_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return EOK; EFAULT if part or address is not a partition address; ENOENT if
 *         there is no such object; EINVAL if the part or the access is none;
 *         EACCES if the partition may only read the object; ENXIO if the part
 *         is not in the object.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{block, memory_block_t *, The memory block of the object, or NULL}
 * @row{copy, jet_shm_part_t, A copy of the part}
 * @row{k_address, uintptr_t *, Kernel address of the result, or NULL}
 * @row{k_part, const jet_shm_part_t *, Kernel address of the part, or NULL}
 * @row{ret, int32_t, The result}
 * @row{view, uint64_t, How far behind the address of the block the partition
 *   sees it with this access}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_JET_SHM_MAP_01}: If the partition may access the object
 *   @p id as the part says, and the part is in the object, @p jet_shm_map()
 *   shall store at @p address the address at which the partition sees the part
 *   with this access, and return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_030, SRQ_JET_MEM_031}
 *   @traces_to{LLRQ_SHM_JET_SHM_MAP_03, LLRQ_SHM_JET_SHM_MAP_04}
 * - @hlrid{HLRQ_SHM_JET_SHM_MAP_02}: If the partition may not read the part at
 *   @p{part}, or may not write at @p{address}, @p jet_shm_map() shall return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_MEM_017}
 *   @traces_to{LLRQ_SHM_JET_SHM_MAP_01}
 * - @hlrid{HLRQ_SHM_JET_SHM_MAP_03}: If both are accessible and the partition
 *   has no object @p{id}, @p jet_shm_map() shall return @p{ENOENT}.
 *   @traced_from{SRQ_JET_MEM_030}
 *   @traces_to{LLRQ_SHM_JET_SHM_MAP_02}
 * - @hlrid{HLRQ_SHM_JET_SHM_MAP_04}: If the access is none, or the partition
 *   may not have it, or the part is not in the object, @p jet_shm_map() shall
 *   return the error (@p{EINVAL}, @p{EACCES} or @p{ENXIO}) without storing an
 *   address.
 *   @traced_from{SRQ_JET_MEM_030}
 *   @traces_to{LLRQ_SHM_JET_SHM_MAP_03, LLRQ_SHM_JET_SHM_MAP_04}
 *
 * @llr
 * - @llrid{LLRQ_SHM_JET_SHM_MAP_01}: If @p jet_user_to_kernel_typed_ro()
 *   returns NULL for @p{part}, or @p jet_user_to_kernel_typed() returns NULL
 *   for @p{address}, @p jet_shm_map() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_SHM_JET_SHM_MAP_02}
 * - @llrid{LLRQ_SHM_JET_SHM_MAP_02}: If neither returns NULL, but @p find_id()
 *   returns NULL for @p{id}, @p jet_shm_map() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_SHM_JET_SHM_MAP_03}
 * - @llrid{LLRQ_SHM_JET_SHM_MAP_03}: If these checks pass, @p jet_shm_map()
 *   shall copy the part, call @p find_view() once with the block and the
 *   @p purpose of the copy, and return its result without storing an address if
 *   this is not @p{EOK}.
 *   @traced_from{HLRQ_SHM_JET_SHM_MAP_01, HLRQ_SHM_JET_SHM_MAP_04}
 * - @llrid{LLRQ_SHM_JET_SHM_MAP_04}: If @p find_view() returns @p{EOK},
 *   @p jet_shm_map() shall call @p map_part() once with the @p object of the
 *   block and the copy, between @p pok_preemption_disable() and
 *   @p{__pok_preemption_enable()}, return its result, and, if this is @p{EOK},
 *   store at @p address the sum of @p virt_addr of the block, the number that
 *   @p find_view() has stored and the @p offset of the copy.
 *   @traced_from{HLRQ_SHM_JET_SHM_MAP_01, HLRQ_SHM_JET_SHM_MAP_04}
 *
 * @design
 * 1. Set @p k_part to @p{jet_user_to_kernel_typed_ro(part)}.
 *    @llrref{LLRQ_SHM_JET_SHM_MAP_01}
 * 2. Set @p k_address to @p{jet_user_to_kernel_typed(address)}.
 *    @llrref{LLRQ_SHM_JET_SHM_MAP_01}
 * 3. Set @p block to @p{find_id(id)}. @llrref{LLRQ_SHM_JET_SHM_MAP_02}
 * 4. If @p k_part is NULL or @p k_address is NULL:
 *    @llrref{LLRQ_SHM_JET_SHM_MAP_01}
 *    1. Return @p{EFAULT}.
 * 5. If @p block is NULL: @llrref{LLRQ_SHM_JET_SHM_MAP_02}
 *    1. Return @p{ENOENT}.
 * 6. Set @p copy to @p{*k_part}. @llrref{LLRQ_SHM_JET_SHM_MAP_03}
 * 7. Call @p find_view() with the arguments @p block, @p copy.purpose and the
 *    address of @p view, and store the result in @p ret.
 *    @llrref{LLRQ_SHM_JET_SHM_MAP_03}
 * 8. If @p ret is equal to @p{EOK}: @llrref{LLRQ_SHM_JET_SHM_MAP_04}
 *    1. Call @p pok_preemption_disable().
 *    2. Call @p map_part() with the arguments the address of @p{block->object}
 *       and the address of @p copy, and store the result in @p ret.
 *    3. Call @p{__pok_preemption_enable()}.
 * 9. If @p ret is equal to @p{EOK}: @llrref{LLRQ_SHM_JET_SHM_MAP_04}
 *    1. Set @p{*k_address} to @p{block->virt_addr + view + copy.offset}.
 * 10. Return @p ret. @llrref{LLRQ_SHM_JET_SHM_MAP_03},
 *     @llrref{LLRQ_SHM_JET_SHM_MAP_04}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_user_to_kernel()
 * - find_id()
 * - find_view()
 * - pok_preemption_disable()
 * - map_part()
 * - `__pok_preemption_enable()`
 */
int32_t jet_shm_map(uint32_t id, const jet_shm_part_t* JET_USER part,
    uintptr_t* JET_USER address)
{
    const jet_shm_part_t* JET_KUSER k_part = jet_user_to_kernel_typed_ro(part);
    uintptr_t* JET_KUSER k_address = jet_user_to_kernel_typed(address);
    memory_block_t* block = find_id(id);
    jet_shm_part_t copy;
    uint64_t view;
    int32_t ret;

    if ((k_part == NULL) || (k_address == NULL)) {
        return EFAULT;
    }
    if (block == NULL) {
        return ENOENT;
    }

    // The partition may change it meanwhile.
    copy = *k_part;
    ret = find_view(block, copy.purpose, &view);
    if (ret == EOK) {
        pok_preemption_disable();
        ret = map_part(&block->object, &copy);
        __pok_preemption_enable();
    }
    if (ret == EOK) {
        *k_address = block->virt_addr + view + copy.offset;
    }

    return ret;
}

/**
 * @funcname jet_shm_get_status
 *
 * @description
 * Tells the current partition what the shared memory object with a name is like
 * (a syscall). For that, it needs no permission of the object, only access to
 * its memory block.
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name,
 *   MAX_NAME_LENGTH characters.}
 * @row{status, jet_shm_status_t * JET_USER, [out] Partition address of the
 *   result.}
 * @endtable
 *
 * @return EOK; EFAULT if name or status is not a partition address; ENOENT if
 *         there is no such object.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{id, uint32_t, The number of the memory block of the object}
 * @row{k_name, char[], A copy of the name}
 * @row{k_status, jet_shm_status_t *, Kernel address of the result, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_JET_SHM_GET_STATUS_01}: If the object @p name exists and
 *   the partition has access to its memory block, @p jet_shm_get_status() shall
 *   store its number, its permission bits, its size and whether the partition
 *   may write to it at @p status and return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_032}
 *   @traces_to{LLRQ_SHM_JET_SHM_GET_STATUS_03}
 * - @hlrid{HLRQ_SHM_JET_SHM_GET_STATUS_02}: If the partition may not read 30
 *   characters at @p{name}, or may not write at @p{status},
 *   @p jet_shm_get_status() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_MEM_017}
 *   @traces_to{LLRQ_SHM_JET_SHM_GET_STATUS_01}
 * - @hlrid{HLRQ_SHM_JET_SHM_GET_STATUS_03}: If the object does not exist, or
 *   the partition has no access to its memory block, @p jet_shm_get_status()
 *   shall return @p{ENOENT}.
 *   @traced_from{SRQ_JET_MEM_032}
 *   @traces_to{LLRQ_SHM_JET_SHM_GET_STATUS_02}
 *
 * @llr
 * - @llrid{LLRQ_SHM_JET_SHM_GET_STATUS_01}: If @p jet_user_to_kernel_typed()
 *   returns NULL for @p{status}, or @p copy_name() returns false for @p{name},
 *   @p jet_shm_get_status() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_SHM_JET_SHM_GET_STATUS_02}
 * - @llrid{LLRQ_SHM_JET_SHM_GET_STATUS_02}: If @p find_id() returns NULL for
 *   the result of @p find_name() for the copy of the name,
 *   @p jet_shm_get_status() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_SHM_JET_SHM_GET_STATUS_03}
 * - @llrid{LLRQ_SHM_JET_SHM_GET_STATUS_03}: If @p find_id() returns a block,
 *   @p jet_shm_get_status() shall call @p tell_status() once with the result of
 *   @p find_name() and the kernel address of @p{status}, between
 *   @p pok_preemption_disable() and @p{__pok_preemption_enable()}, and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_SHM_JET_SHM_GET_STATUS_01}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_SHM_JET_SHM_GET_STATUS_01}
 * 2. If @p k_status is NULL or @p{copy_name(name, k_name)} is false:
 *    @llrref{LLRQ_SHM_JET_SHM_GET_STATUS_01}
 *    1. Return @p{EFAULT}.
 * 3. Set @p id to @p{find_name(k_name)}.
 *    @llrref{LLRQ_SHM_JET_SHM_GET_STATUS_02},
 *    @llrref{LLRQ_SHM_JET_SHM_GET_STATUS_03}
 * 4. If @p{find_id(id)} is NULL: @llrref{LLRQ_SHM_JET_SHM_GET_STATUS_02}
 *    1. Return @p{ENOENT}.
 * 5. Call @p pok_preemption_disable(). @llrref{LLRQ_SHM_JET_SHM_GET_STATUS_03}
 * 6. Call @p tell_status() with the arguments @p id and @p k_status.
 *    @llrref{LLRQ_SHM_JET_SHM_GET_STATUS_03}
 * 7. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_SHM_JET_SHM_GET_STATUS_03}
 * 8. Return @p{EOK}. @llrref{LLRQ_SHM_JET_SHM_GET_STATUS_03}
 *
 * @calls
 * - jet_user_to_kernel()
 * - copy_name()
 * - find_name()
 * - find_id()
 * - pok_preemption_disable()
 * - tell_status()
 * - `__pok_preemption_enable()`
 */
int32_t jet_shm_get_status(const char* JET_USER name,
    jet_shm_status_t* JET_USER status)
{
    char k_name[MAX_NAME_LENGTH + 1];
    jet_shm_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);
    uint32_t id;

    if ((k_status == NULL) || !copy_name(name, k_name)) {
        return EFAULT;
    }

    id = find_name(k_name);
    if (find_id(id) == NULL) {
        return ENOENT;
    }

    pok_preemption_disable();
    tell_status(id, k_status);
    __pok_preemption_enable();

    return EOK;
}

/**
 * @funcname jet_shm_look
 *
 * @description
 * Tells the current partition what a shared memory object that it has opened is
 * like (a syscall). For fstat() of libc, which knows only its number.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the object, from jet_shm_open(); it may
 *   be any number.}
 * @row{status, jet_shm_status_t * JET_USER, [out] Partition address of the
 *   result.}
 * @endtable
 *
 * @return EOK; EFAULT if status is not a partition address; ENOENT if there is
 *         no such object.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_status, jet_shm_status_t *, Kernel address of the result, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_JET_SHM_LOOK_01}: If @p id is the number of an object that
 *   exists, and the partition has access to its memory block, @p jet_shm_look()
 *   shall store its number, its permission bits, its size and whether the
 *   partition may write to it at @p status and return @p{EOK}.
 *   @traced_from{SRQ_JET_MEM_032}
 *   @traces_to{LLRQ_SHM_JET_SHM_LOOK_03}
 * - @hlrid{HLRQ_SHM_JET_SHM_LOOK_02}: If the partition may not write at
 *   @p{status}, @p jet_shm_look() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_SHM_JET_SHM_LOOK_01}
 * - @hlrid{HLRQ_SHM_JET_SHM_LOOK_03}: If there is no such object, or the
 *   partition has no access to its memory block, @p jet_shm_look() shall return
 *   @p{ENOENT}.
 *   @traced_from{SRQ_JET_MEM_032}
 *   @traces_to{LLRQ_SHM_JET_SHM_LOOK_02}
 *
 * @llr
 * - @llrid{LLRQ_SHM_JET_SHM_LOOK_01}: If @p jet_user_to_kernel_typed() returns
 *   NULL for @p{status}, @p jet_shm_look() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_SHM_JET_SHM_LOOK_02}
 * - @llrid{LLRQ_SHM_JET_SHM_LOOK_02}: If @p find_id() returns NULL for @p{id},
 *   @p jet_shm_look() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_SHM_JET_SHM_LOOK_03}
 * - @llrid{LLRQ_SHM_JET_SHM_LOOK_03}: If @p find_id() returns a block,
 *   @p jet_shm_look() shall call @p tell_status() once with @p id and the
 *   kernel address of @p{status}, between @p pok_preemption_disable() and
 *   @p{__pok_preemption_enable()}, and return @p{EOK}.
 *   @traced_from{HLRQ_SHM_JET_SHM_LOOK_01}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_SHM_JET_SHM_LOOK_01}
 * 2. If @p k_status is NULL: @llrref{LLRQ_SHM_JET_SHM_LOOK_01}
 *    1. Return @p{EFAULT}.
 * 3. If @p{find_id(id)} is NULL: @llrref{LLRQ_SHM_JET_SHM_LOOK_02}
 *    1. Return @p{ENOENT}.
 * 4. Call @p pok_preemption_disable(). @llrref{LLRQ_SHM_JET_SHM_LOOK_03}
 * 5. Call @p tell_status() with the arguments @p id and @p k_status.
 *    @llrref{LLRQ_SHM_JET_SHM_LOOK_03}
 * 6. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_SHM_JET_SHM_LOOK_03}
 * 7. Return @p{EOK}. @llrref{LLRQ_SHM_JET_SHM_LOOK_03}
 *
 * @calls
 * - jet_user_to_kernel()
 * - find_id()
 * - pok_preemption_disable()
 * - tell_status()
 * - `__pok_preemption_enable()`
 */
int32_t jet_shm_look(uint32_t id, jet_shm_status_t* JET_USER status)
{
    jet_shm_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);

    if (k_status == NULL) {
        return EFAULT;
    }
    if (find_id(id) == NULL) {
        return ENOENT;
    }

    pok_preemption_disable();
    tell_status(id, k_status);
    __pok_preemption_enable();

    return EOK;
}

/**
 * @funcname jet_shm_partition_start
 *
 * @description
 * Forgets what the current partition has mapped, when it starts: its
 * descriptors and its mappings are gone, but the objects stay.
 *
 * @globals
 * @table
 * @row{jet_memory_blocks, memory_block_t[], The memory blocks of the module}
 * @row{jet_memory_blocks_n, size_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The number of a memory block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SHM_JET_SHM_PARTITION_START_01}: @p jet_shm_partition_start()
 *   shall note that the current partition has no shared memory object mapped.
 *   @traced_from{SRQ_JET_MEM_033}
 *   @traces_to{LLRQ_SHM_JET_SHM_PARTITION_START_01}
 *
 * @llr
 * - @llrid{LLRQ_SHM_JET_SHM_PARTITION_START_01}: @p jet_shm_partition_start()
 *   shall clear the bit that @p partition_bit() returns in @p object.mapped_by
 *   of each of the first @p{jet_memory_blocks_n} elements of
 *   @p{jet_memory_blocks}, between @p pok_preemption_disable() and
 *   @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_SHM_JET_SHM_PARTITION_START_01}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_SHM_JET_SHM_PARTITION_START_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{jet_memory_blocks_n},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SHM_JET_SHM_PARTITION_START_01}
 *    1. Clear the bits @p partition_bit() in
 *       @p{jet_memory_blocks[i].object.mapped_by}.
 * 3. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_SHM_JET_SHM_PARTITION_START_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - partition_bit()
 * - `__pok_preemption_enable()`
 */
void jet_shm_partition_start(void)
{
    pok_preemption_disable();
    for (uint32_t i = 0U; i < jet_memory_blocks_n; i++) {
        jet_memory_blocks[i].object.mapped_by &= ~partition_bit();
    }
    __pok_preemption_enable();
}
