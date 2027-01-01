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
 */

/*
	A file system in RAM. Everything is lost when the module stops.

	The memory of a volume is divided into blocks of 1 KiB. The blocks of a
	file form a chain: fs->next has for each block the one that follows it.
	A directory has no blocks: each name knows the directory that it is in.

	A partition can lose the processor at any time for the rest of its
	window, while others go on. So each change is a short step that leaves
	the volume in order. It runs with preemption disabled, and copies two
	blocks at most, or goes up from a directory to the root: the window of
	the next partition begins hardly later. What takes longer runs before
	the step, with preemption enabled: the search for a name and the way
	along a chain. The step first looks at a number that each change raises.
	If it is another one meanwhile, the search begins again.

	A longer change first fills new blocks that nobody sees: the pending
	ones. Only its last step puts them into the file, with the new size. So
	everybody sees all of a write() or nothing of it. If this step never
	comes, because the partition has started again, the next change takes
	the blocks back. Only one partition may change a volume, and libc lets
	its threads do so one after the other. If two of them do it at the same
	time all the same, the first one gets an error.

	A longer read() notes the version of the file, and begins again if
	another partition has changed the file meanwhile. That can only happen
	at the end of a window.

	The number of a file has its place in the table of the files and its
	generation: how many files had this place before. So the way along a
	path notices if the directory that it has reached is removed meanwhile,
	also if another file has its place by then.
*/

/**
 * @file
 * A file system in RAM.
 */

#include <errno.h>
#include <libc.h>
#include <types.h>
#include <core/sched.h>
#include <core/time.h>
#include <fs/ramfs.h>

/**
 * @funcname smaller_of
 *
 * @description
 * Gives the smaller one of two numbers.
 *
 * @params
 * @table
 * @row{a, uint64_t, [in] A number.}
 * @row{b, uint64_t, [in] Another one.}
 * @endtable
 *
 * @return The smaller one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, uint64_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_SMALLER_OF_01}: If @p b is less than @p{a},
 *   @p smaller_of() shall return @p{b}.
 *   @traced_from{SRQ_JET_FILE_010, SRQ_JET_FILE_011}
 *   @traces_to{LLRQ_RAMFS_SMALLER_OF_01}
 * - @hlrid{HLRQ_RAMFS_SMALLER_OF_02}: If @p b is not less than @p{a},
 *   @p smaller_of() shall return @p{a}.
 *   @traced_from{SRQ_JET_FILE_010, SRQ_JET_FILE_011}
 *   @traces_to{LLRQ_RAMFS_SMALLER_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_SMALLER_OF_01}: If @p b is less than @p{a},
 *   @p smaller_of() shall return @p{b}.
 *   @traced_from{HLRQ_RAMFS_SMALLER_OF_01}
 * - @llrid{LLRQ_RAMFS_SMALLER_OF_02}: If @p b is not less than @p{a},
 *   @p smaller_of() shall return @p{a}.
 *   @traced_from{HLRQ_RAMFS_SMALLER_OF_02}
 *
 * @design
 * 1. Set @p result to @p a. @llrref{LLRQ_RAMFS_SMALLER_OF_02}
 * 2. If @p b is less than @p{a}: @llrref{LLRQ_RAMFS_SMALLER_OF_01}
 *    1. Set @p result to @p b.
 * 3. Return @p result. @llrref{LLRQ_RAMFS_SMALLER_OF_01},
 *    @llrref{LLRQ_RAMFS_SMALLER_OF_02}
 *
 * @calls
 * None.
 */
/*
	MISRA C:2025 Rule 11.5 deviation (this file): the state of a volume is a
	pointer to void, because each file system has a type of its own for it.
	It is converted to that of this file system.
*/

static uint64_t smaller_of(uint64_t a, uint64_t b)
{
    uint64_t result = a;

    if (b < a) {
        result = b;
    }

    return result;
}

/**
 * @funcname block_at
 *
 * @description
 * Gives the address of a block.
 *
 * @params
 * @table
 * @row{volume, const jet_volume_t *, [in] The volume.}
 * @row{block, uint32_t, [in] The number of the block.}
 * @endtable
 *
 * @return The address of its first byte.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_BLOCK_AT_01}: @p block_at() shall return the address of
 *   the block with the number @p block in the memory of the volume, where each
 *   block has 1024 bytes.
 *   @traced_from{SRQ_JET_FILE_005}
 *   @traces_to{LLRQ_RAMFS_BLOCK_AT_01}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_BLOCK_AT_01}: @p block_at() shall return the address of
 *   the element @p block times @p{JET_RAMFS_BLOCK} of @p memory of @p{volume}.
 *   @traced_from{HLRQ_RAMFS_BLOCK_AT_01}
 *
 * @design
 * 1. Return the address of
 *    @p{volume->memory[(size_t) block * JET_RAMFS_BLOCK]}.
 *    @llrref{LLRQ_RAMFS_BLOCK_AT_01}
 *
 * @calls
 * None.
 */
static char* block_at(const jet_volume_t* volume, uint32_t block)
{
    return &volume->memory[(size_t) block * JET_RAMFS_BLOCK];
}

/**
 * @funcname number_of
 *
 * @description
 * Gives the number of the file that has a place in the table of the files.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{place, uint32_t, [in] The place.}
 * @endtable
 *
 * @return The number.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_NUMBER_OF_01}: @p number_of() shall return a number that
 *   only the file which has the place @p place now gets.
 *   @traced_from{SRQ_JET_FILE_017, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_NUMBER_OF_01}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_NUMBER_OF_01}: @p number_of() shall return the number
 *   with @p generation of the element @p place of @p files in its upper 32 bits
 *   and @p place in its lower 32 bits.
 *   @traced_from{HLRQ_RAMFS_NUMBER_OF_01}
 *
 * @design
 * 1. Return @p{((uint64_t) fs->files[place].generation <<
 *    JET_RAMFS_GENERATION_SHIFT) | place}. @llrref{LLRQ_RAMFS_NUMBER_OF_01}
 *
 * @calls
 * None.
 */
static uint64_t number_of(const jet_ramfs_t* fs, uint32_t place)
{
    return ((uint64_t) fs->files[place].generation
            << JET_RAMFS_GENERATION_SHIFT) | place;
}

/**
 * @funcname note_change
 *
 * @description
 * Notes that the contents of a file or the names in a directory have just
 * changed. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{file, jet_ramfs_file_t *, [in,out] The file.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_NOTE_CHANGE_01}: @p note_change() shall set the time of
 *   the last change of the contents of the file, and that of the last change of
 *   its status, to the calendar time of now.
 *   @traced_from{SRQ_JET_FILE_018}
 *   @traces_to{LLRQ_RAMFS_NOTE_CHANGE_01}
 * - @hlrid{HLRQ_RAMFS_NOTE_CHANGE_02}: @p note_change() shall let a read that
 *   has begun before the change notice it.
 *   @traced_from{SRQ_JET_FILE_015}
 *   @traces_to{LLRQ_RAMFS_NOTE_CHANGE_02}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_NOTE_CHANGE_01}: @p note_change() shall set @p modified
 *   and @p changed of @p file to the sum of @p jet_calendar_start() and
 *   @p jet_system_time().
 *   @traced_from{HLRQ_RAMFS_NOTE_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_NOTE_CHANGE_02}: @p note_change() shall add 1 to
 *   @p version of @p{file}.
 *   @traced_from{HLRQ_RAMFS_NOTE_CHANGE_02}
 *
 * @design
 * 1. Increment @p{file->version}. @llrref{LLRQ_RAMFS_NOTE_CHANGE_02}
 * 2. Set @p{file->modified} to @p{jet_calendar_start() + jet_system_time()}.
 *    @llrref{LLRQ_RAMFS_NOTE_CHANGE_01}
 * 3. Set @p{file->changed} to @p{file->modified}.
 *    @llrref{LLRQ_RAMFS_NOTE_CHANGE_01}
 *
 * @calls
 * - jet_calendar_start()
 * - jet_system_time()
 */
static void note_change(jet_ramfs_file_t* file)
{
    file->version++;
    file->modified = jet_calendar_start() + jet_system_time();
    file->changed = file->modified;
}

/**
 * @funcname free_blocks
 *
 * @description
 * Puts blocks that no file needs any more in front of the free ones. Called
 * with preemption disabled.
 *
 * @params
 * @table
 * @row{fs, jet_ramfs_t *, [in,out] The volume.}
 * @row{chain, const jet_ramfs_chain_t *, [in] The blocks.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_FREE_BLOCKS_01}: @p free_blocks() shall make all blocks
 *   of @p chain free ones, if it has some.
 *   @traced_from{SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_FREE_BLOCKS_01, LLRQ_RAMFS_FREE_BLOCKS_02}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_FREE_BLOCKS_01}: If @p count of @p chain is not 0,
 *   @p free_blocks() shall set the element @p last of the chain of @p next to
 *   @p free of the volume, and @p free to @p first of the chain.
 *   @traced_from{HLRQ_RAMFS_FREE_BLOCKS_01}
 * - @llrid{LLRQ_RAMFS_FREE_BLOCKS_02}: If @p count of @p chain is 0,
 *   @p free_blocks() shall leave the volume as it is.
 *   @traced_from{HLRQ_RAMFS_FREE_BLOCKS_01}
 *
 * @design
 * 1. If @p{chain->count} is not equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_FREE_BLOCKS_01}, @llrref{LLRQ_RAMFS_FREE_BLOCKS_02}
 *    1. Set @p{fs->next[chain->last]} to @p{fs->free}.
 *       @llrref{LLRQ_RAMFS_FREE_BLOCKS_01}
 *    2. Set @p{fs->free} to @p{chain->first}.
 *       @llrref{LLRQ_RAMFS_FREE_BLOCKS_01}
 *
 * @calls
 * None.
 */
static void free_blocks(jet_ramfs_t* fs, const jet_ramfs_chain_t* chain)
{
    if (chain->count != 0U) {
        fs->next[chain->last] = fs->free;
        fs->free = chain->first;
    }
}

/**
 * @funcname stop_change
 *
 * @description
 * Ends the change of a file that has not come to its end, if there is one: the
 * partition may have started again meanwhile. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{fs, jet_ramfs_t *, [in,out] The volume.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_STOP_CHANGE_01}: @p stop_change() shall make the blocks
 *   free that were prepared for a change and that nobody has seen.
 *   @traced_from{SRQ_JET_FILE_023, SRQ_JET_FILE_028}
 *   @traces_to{LLRQ_RAMFS_STOP_CHANGE_01}
 * - @hlrid{HLRQ_RAMFS_STOP_CHANGE_02}: @p stop_change() shall let a change that
 *   another thread is just making notice that it can not go on.
 *   @traced_from{SRQ_JET_FILE_029}
 *   @traces_to{LLRQ_RAMFS_STOP_CHANGE_02}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_STOP_CHANGE_01}: @p stop_change() shall call
 *   @p free_blocks() once with the volume and the address of its @p{pending},
 *   and then set @p pending.count to 0.
 *   @traced_from{HLRQ_RAMFS_STOP_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_STOP_CHANGE_02}: @p stop_change() shall add 1 to
 *   @p serial of the volume.
 *   @traced_from{HLRQ_RAMFS_STOP_CHANGE_02}
 *
 * @design
 * 1. Call @p free_blocks() with the arguments @p fs and the address of
 *    @p{fs->pending}. @llrref{LLRQ_RAMFS_STOP_CHANGE_01}
 * 2. Set @p{fs->pending.count} to @p{0U}. @llrref{LLRQ_RAMFS_STOP_CHANGE_01}
 * 3. Increment @p{fs->serial}. @llrref{LLRQ_RAMFS_STOP_CHANGE_02}
 *
 * @calls
 * - free_blocks()
 */
static void stop_change(jet_ramfs_t* fs)
{
    free_blocks(fs, &fs->pending);
    fs->pending.count = 0U;
    fs->serial++;
}

/**
 * @funcname cut_blocks
 *
 * @description
 * Takes all blocks behind a certain one away from a file. Called with
 * preemption disabled.
 *
 * @params
 * @table
 * @row{fs, jet_ramfs_t *, [in,out] The volume.}
 * @row{file, jet_ramfs_file_t *, [in,out] The file.}
 * @row{count, uint32_t, [in] How many blocks it keeps.}
 * @row{last, uint32_t, [in] The last one of them, or JET_RAMFS_NONE if there is
 *   none.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{rest, jet_ramfs_chain_t, The blocks that go}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_CUT_BLOCKS_01}: If the file has more than @p count
 *   blocks, @p cut_blocks() shall let it keep only the first @p count ones and
 *   make the others free.
 *   @traced_from{SRQ_JET_FILE_014, SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_CUT_BLOCKS_01, LLRQ_RAMFS_CUT_BLOCKS_02,
 *     LLRQ_RAMFS_CUT_BLOCKS_03}
 * - @hlrid{HLRQ_RAMFS_CUT_BLOCKS_02}: If it has not more than @p count blocks,
 *   @p cut_blocks() shall leave it as it is.
 *   @traced_from{SRQ_JET_FILE_014}
 *   @traces_to{LLRQ_RAMFS_CUT_BLOCKS_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_CUT_BLOCKS_01}: If @p count is less than @p blocks.count
 *   of the file, @p cut_blocks() shall set @p blocks.last to @p{last},
 *   @p blocks.count to @p{count}, add 1 to @p{chain}, and call @p free_blocks()
 *   once with the chain of the blocks that go.
 *   @traced_from{HLRQ_RAMFS_CUT_BLOCKS_01}
 * - @llrid{LLRQ_RAMFS_CUT_BLOCKS_02}: If @p count is 0 and @p blocks.count is
 *   not, this chain shall be all blocks of the file, and @p cut_blocks() sets
 *   @p blocks.first to @p{JET_RAMFS_NONE}.
 *   @traced_from{HLRQ_RAMFS_CUT_BLOCKS_01}
 * - @llrid{LLRQ_RAMFS_CUT_BLOCKS_03}: If @p count is neither 0 nor
 *   @p blocks.count or more, this chain shall begin with the block behind
 *   @p{last}, and @p cut_blocks() sets the element @p last of @p next to
 *   @p{JET_RAMFS_NONE}.
 *   @traced_from{HLRQ_RAMFS_CUT_BLOCKS_01}
 * - @llrid{LLRQ_RAMFS_CUT_BLOCKS_04}: If @p count is not less than
 *   @p{blocks.count}, @p cut_blocks() shall change nothing.
 *   @traced_from{HLRQ_RAMFS_CUT_BLOCKS_02}
 *
 * @design
 * 1. Set @p rest to @p{file->blocks}. @llrref{LLRQ_RAMFS_CUT_BLOCKS_01}
 * 2. If @p count is less than @p{file->blocks.count}:
 *    @llrref{LLRQ_RAMFS_CUT_BLOCKS_01}, @llrref{LLRQ_RAMFS_CUT_BLOCKS_02},
 *    @llrref{LLRQ_RAMFS_CUT_BLOCKS_03}, @llrref{LLRQ_RAMFS_CUT_BLOCKS_04}
 *    1. Subtract @p count from @p{rest.count}.
 *       @llrref{LLRQ_RAMFS_CUT_BLOCKS_01}
 *    2. If @p count is equal to @p{0U}: @llrref{LLRQ_RAMFS_CUT_BLOCKS_02}
 *       1. Set @p{file->blocks.first} to @p{JET_RAMFS_NONE}.
 *    3. Otherwise: @llrref{LLRQ_RAMFS_CUT_BLOCKS_03}
 *       1. Set @p{rest.first} to @p{fs->next[last]}.
 *       2. Set @p{fs->next[last]} to @p{JET_RAMFS_NONE}.
 *    4. Set @p{file->blocks.last} to @p last. @llrref{LLRQ_RAMFS_CUT_BLOCKS_01}
 *    5. Set @p{file->blocks.count} to @p count.
 *       @llrref{LLRQ_RAMFS_CUT_BLOCKS_01}
 *    6. Increment @p{file->chain}. @llrref{LLRQ_RAMFS_CUT_BLOCKS_01}
 *    7. Call @p free_blocks() with the arguments @p fs and the address of
 *       @p rest. @llrref{LLRQ_RAMFS_CUT_BLOCKS_01}
 *
 * @calls
 * - free_blocks()
 */
static void cut_blocks(jet_ramfs_t* fs, jet_ramfs_file_t* file, uint32_t count,
    uint32_t last)
{
    jet_ramfs_chain_t rest = file->blocks;

    if (count < file->blocks.count) {
        rest.count -= count;
        if (count == 0U) {
            file->blocks.first = JET_RAMFS_NONE;
        } else {
            rest.first = fs->next[last];
            fs->next[last] = JET_RAMFS_NONE;
        }
        file->blocks.last = last;
        file->blocks.count = count;
        file->chain++;
        free_blocks(fs, &rest);
    }
}

/**
 * @funcname drop_file
 *
 * @description
 * Frees the place and the blocks of a file that nobody needs any more. Called
 * with preemption disabled.
 *
 * @params
 * @table
 * @row{fs, jet_ramfs_t *, [in,out] The volume.}
 * @row{place, uint32_t, [in] The place of the file.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, jet_ramfs_file_t *, The file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_DROP_FILE_01}: If a file has no name any more and nobody
 *   has it open, @p drop_file() shall free its place and its blocks.
 *   @traced_from{SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_DROP_FILE_01}
 * - @hlrid{HLRQ_RAMFS_DROP_FILE_02}: If a file has a name or somebody has it
 *   open, @p drop_file() shall leave it as it is.
 *   @traced_from{SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_DROP_FILE_02}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_DROP_FILE_01}: If @p links and @p nopen of the element
 *   @p place of @p files are 0, @p drop_file() shall call @p cut_blocks() once
 *   with it, 0 and @p{JET_RAMFS_NONE}, set its @p kind to @p{JET_FILE_NONE},
 *   add 1 to its @p{generation}, and put it in front of the free places
 *   (@p parent and @p{free_file}).
 *   @traced_from{HLRQ_RAMFS_DROP_FILE_01}
 * - @llrid{LLRQ_RAMFS_DROP_FILE_02}: If @p links or @p nopen of the element is
 *   not 0, @p drop_file() shall change nothing.
 *   @traced_from{HLRQ_RAMFS_DROP_FILE_02}
 *
 * @design
 * 1. Set @p file to the address of @p{fs->files[place]}.
 *    @llrref{LLRQ_RAMFS_DROP_FILE_01}, @llrref{LLRQ_RAMFS_DROP_FILE_02}
 * 2. If @p{file->links} is equal to @p{0U} and @p{file->nopen} is equal to
 *    @p{0U}: @llrref{LLRQ_RAMFS_DROP_FILE_01}, @llrref{LLRQ_RAMFS_DROP_FILE_02}
 *    1. Call @p cut_blocks() with the arguments @p fs, @p file, @p{0U} and
 *       @p{JET_RAMFS_NONE}. @llrref{LLRQ_RAMFS_DROP_FILE_01}
 *    2. Set @p{file->kind} to @p{JET_FILE_NONE}.
 *       @llrref{LLRQ_RAMFS_DROP_FILE_01}
 *    3. Increment @p{file->generation}. @llrref{LLRQ_RAMFS_DROP_FILE_01}
 *    4. Set @p{file->parent} to @p{fs->free_file}.
 *       @llrref{LLRQ_RAMFS_DROP_FILE_01}
 *    5. Set @p{fs->free_file} to @p place. @llrref{LLRQ_RAMFS_DROP_FILE_01}
 *
 * @calls
 * - cut_blocks()
 */
static void drop_file(jet_ramfs_t* fs, uint32_t place)
{
    jet_ramfs_file_t* file = &fs->files[place];

    if ((file->links == 0U) && (file->nopen == 0U)) {
        cut_blocks(fs, file, 0U, JET_RAMFS_NONE);
        file->kind = JET_FILE_NONE;
        file->generation++;
        file->parent = fs->free_file;
        fs->free_file = place;
    }
}

/**
 * @funcname scan_names
 *
 * @description
 * Looks for a name in a directory. This can take some time, so preemption is
 * enabled: another partition may change the names meanwhile, and only look_up()
 * can tell whether the result is right.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{place, const jet_ramfs_place_t *, [in] The directory and the name.}
 * @row{found, jet_ramfs_found_t *, [out] What it has found.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a name}
 * @row{name, const jet_ramfs_name_t *, The name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_SCAN_NAMES_01}: If the directory of @p place has a file
 *   with the name of @p{place}, @p scan_names() shall find this name.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_SCAN_NAMES_01, LLRQ_RAMFS_SCAN_NAMES_03}
 * - @hlrid{HLRQ_RAMFS_SCAN_NAMES_02}: If it has none, @p scan_names() shall
 *   find nothing.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_SCAN_NAMES_02, LLRQ_RAMFS_SCAN_NAMES_03}
 * - @hlrid{HLRQ_RAMFS_SCAN_NAMES_03}: @p scan_names() shall let other
 *   partitions run while it looks for the name.
 *   @traced_from{SRQ_JET_FILE_031}
 *   @traces_to{LLRQ_RAMFS_SCAN_NAMES_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_SCAN_NAMES_01}: If an element of @p names has a @p file
 *   that is not @p{JET_RAMFS_NONE}, the @p directory in the lower 32 bits of
 *   @p directory of @p{place}, and the @p name of @p{place}, @p scan_names()
 *   shall store its index in @p name of @p{found}.
 *   @traced_from{HLRQ_RAMFS_SCAN_NAMES_01}
 * - @llrid{LLRQ_RAMFS_SCAN_NAMES_02}: If there is no such element,
 *   @p scan_names() shall store @p{JET_RAMFS_NONE} in @p name of @p{found}.
 *   @traced_from{HLRQ_RAMFS_SCAN_NAMES_02}
 * - @llrid{LLRQ_RAMFS_SCAN_NAMES_03}: @p scan_names() shall store @p version of
 *   the volume in @p version of @p found before it looks at the first element.
 *   @traced_from{HLRQ_RAMFS_SCAN_NAMES_01, HLRQ_RAMFS_SCAN_NAMES_02}
 * - @llrid{LLRQ_RAMFS_SCAN_NAMES_04}: @p scan_names() shall not call
 *   @p{pok_preemption_disable()}.
 *   @traced_from{HLRQ_RAMFS_SCAN_NAMES_03}
 *
 * @design
 * 1. Set @p{found->version} to @p{ACCESS_ONCE(fs->version)}.
 *    @llrref{LLRQ_RAMFS_SCAN_NAMES_03}
 * 2. Set @p{found->name} to @p{JET_RAMFS_NONE}.
 *    @llrref{LLRQ_RAMFS_SCAN_NAMES_02}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p{fs->nnames}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_RAMFS_SCAN_NAMES_01},
 *    @llrref{LLRQ_RAMFS_SCAN_NAMES_02}, @llrref{LLRQ_RAMFS_SCAN_NAMES_04}
 *    1. Set @p name to the address of @p{fs->names[i]}.
 *    2. If @p{name->file} is not equal to @p{JET_RAMFS_NONE},
 *       @p{name->directory} is equal to @p{(uint32_t) place->directory} and
 *       @p{strcmp(name->name, place->name)} is equal to @p 0:
 *       @llrref{LLRQ_RAMFS_SCAN_NAMES_01}
 *       1. Set @p{found->name} to @p i.
 *
 * @calls
 * - strcmp()
 */
static void scan_names(const jet_ramfs_t* fs, const jet_ramfs_place_t* place,
    jet_ramfs_found_t* found)
{
    found->version = ACCESS_ONCE(fs->version);
    found->name = JET_RAMFS_NONE;
    for (uint32_t i = 0U; i < fs->nnames; i++) {
        const jet_ramfs_name_t* name = &fs->names[i];

        if ((name->file != JET_RAMFS_NONE)
            && (name->directory == (uint32_t) place->directory)
            && (strcmp(name->name, place->name) == 0)) {
            found->name = i;
        }
    }
}

/**
 * @funcname look_up
 *
 * @description
 * Tells which file is at a place, if the names are still those that
 * scan_names() has seen. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{place, const jet_ramfs_place_t *, [in] The directory and the name.}
 * @row{found, jet_ramfs_found_t *, [in,out] What scan_names() has found, and
 *   then the file, too.}
 * @endtable
 *
 * @return EOK; EAGAIN if the names have changed since scan_names() began;
 *         ESTALE if the directory was removed meanwhile; EACCES if the
 *         directory may not be searched; ENOENT if it has no such name.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{directory, const uint32_t, The place of the directory}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_LOOK_UP_01}: If the directory of @p place is there, and
 *   @p place has an empty name or the name of a file in it, @p look_up() shall
 *   give this directory or this file and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_LOOK_UP_03, LLRQ_RAMFS_LOOK_UP_06}
 * - @hlrid{HLRQ_RAMFS_LOOK_UP_02}: If the names of the volume have changed
 *   since the search began, @p look_up() shall return @p{EAGAIN}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_LOOK_UP_01}
 * - @hlrid{HLRQ_RAMFS_LOOK_UP_03}: If the directory was removed since the path
 *   led to it, @p look_up() shall return @p{ESTALE}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_LOOK_UP_02}
 * - @hlrid{HLRQ_RAMFS_LOOK_UP_04}: If the permissions of the directory do not
 *   allow a search, @p look_up() shall return @p{EACCES}.
 *   @traced_from{SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_LOOK_UP_04}
 * - @hlrid{HLRQ_RAMFS_LOOK_UP_05}: If the directory has no file with the name,
 *   @p look_up() shall return @p{ENOENT}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_LOOK_UP_05}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_LOOK_UP_01}: If @p version of @p found is not that of the
 *   volume, @p look_up() shall set @p file of @p found to @p{JET_RAMFS_NONE}
 *   and return @p{EAGAIN}.
 *   @traced_from{HLRQ_RAMFS_LOOK_UP_02}
 * - @llrid{LLRQ_RAMFS_LOOK_UP_02}: If the versions are equal, and
 *   @p number_of() gives another number for the place in the lower 32 bits of
 *   @p directory of @p{place}, or @p links of the file there is 0, @p look_up()
 *   shall return @p{ESTALE}.
 *   @traced_from{HLRQ_RAMFS_LOOK_UP_03}
 * - @llrid{LLRQ_RAMFS_LOOK_UP_03}: If the directory is there, and the first
 *   character of the name of @p place is NUL, @p look_up() shall set @p file of
 *   @p found to the place of the directory and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_LOOK_UP_01}
 * - @llrid{LLRQ_RAMFS_LOOK_UP_04}: If the directory is there, the name is not
 *   empty and @p mode of the directory has not the bit
 *   @p{JET_FILE_MODE_SEARCH}, @p look_up() shall return @p{EACCES}.
 *   @traced_from{HLRQ_RAMFS_LOOK_UP_04}
 * - @llrid{LLRQ_RAMFS_LOOK_UP_05}: If the directory can be searched, the name
 *   is not empty and @p name of @p found is @p{JET_RAMFS_NONE}, @p look_up()
 *   shall return @p{ENOENT}.
 *   @traced_from{HLRQ_RAMFS_LOOK_UP_05}
 * - @llrid{LLRQ_RAMFS_LOOK_UP_06}: If the directory can be searched, the name
 *   is not empty and @p name of @p found is not @p{JET_RAMFS_NONE},
 *   @p look_up() shall set @p file of @p found to @p file of this element of
 *   @p names and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_LOOK_UP_01}
 *
 * @design
 * 1. Set @p directory to @p{(uint32_t) place->directory}.
 *    @llrref{LLRQ_RAMFS_LOOK_UP_02}, @llrref{LLRQ_RAMFS_LOOK_UP_03},
 *    @llrref{LLRQ_RAMFS_LOOK_UP_04}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_LOOK_UP_03},
 *    @llrref{LLRQ_RAMFS_LOOK_UP_06}
 * 3. Set @p{found->file} to @p{JET_RAMFS_NONE}. @llrref{LLRQ_RAMFS_LOOK_UP_01}
 * 4. If @p{found->version} is not equal to @p{fs->version}:
 *    @llrref{LLRQ_RAMFS_LOOK_UP_01}
 *    1. Set @p ret to @p{EAGAIN}.
 * 5. Otherwise, if @p{number_of(fs, directory)} is not equal to
 *    @p{place->directory} or @p{fs->files[directory].links} is equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_LOOK_UP_02}
 *    1. Set @p ret to @p{ESTALE}.
 * 6. Otherwise, if @p{place->name[0]} is equal to @p{'\0'}:
 *    @llrref{LLRQ_RAMFS_LOOK_UP_03}
 *    1. Set @p{found->file} to @p directory.
 * 7. Otherwise, if @p{(fs->files[directory].mode & JET_FILE_MODE_SEARCH)} is
 *    equal to @p{0U}: @llrref{LLRQ_RAMFS_LOOK_UP_04}
 *    1. Set @p ret to @p{EACCES}.
 * 8. Otherwise, if @p{found->name} is equal to @p{JET_RAMFS_NONE}:
 *    @llrref{LLRQ_RAMFS_LOOK_UP_05}
 *    1. Set @p ret to @p{ENOENT}.
 * 9. Otherwise: @llrref{LLRQ_RAMFS_LOOK_UP_06}
 *    1. Set @p{found->file} to @p{fs->names[found->name].file}.
 * 10. Return @p ret. @llrref{LLRQ_RAMFS_LOOK_UP_01},
 *     @llrref{LLRQ_RAMFS_LOOK_UP_02}, @llrref{LLRQ_RAMFS_LOOK_UP_03},
 *     @llrref{LLRQ_RAMFS_LOOK_UP_04}, @llrref{LLRQ_RAMFS_LOOK_UP_05},
 *     @llrref{LLRQ_RAMFS_LOOK_UP_06}
 *
 * @calls
 * - number_of()
 */
static int32_t look_up(const jet_ramfs_t* fs, const jet_ramfs_place_t* place,
    jet_ramfs_found_t* found)
{
    const uint32_t directory = (uint32_t) place->directory;
    int32_t ret = EOK;

    found->file = JET_RAMFS_NONE;
    if (found->version != fs->version) {
        // The names have changed since scan_names() began.
        ret = EAGAIN;
    } else if ((number_of(fs, directory) != place->directory)
               || (fs->files[directory].links == 0U)) {
        // Somebody has removed it since the path led to it.
        ret = ESTALE;
    } else if (place->name[0] == '\0') {
        found->file = directory;
    } else if ((fs->files[directory].mode & JET_FILE_MODE_SEARCH) == 0U) {
        ret = EACCES;
    } else if (found->name == JET_RAMFS_NONE) {
        ret = ENOENT;
    } else {
        found->file = fs->names[found->name].file;
    }

    return ret;
}

/**
 * @funcname find_and_hold
 *
 * @description
 * Finds the file at a place, and returns with preemption disabled: what it has
 * found stays right until the caller enables it again.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{place, const jet_ramfs_place_t *, [in] The directory and the name.}
 * @row{found, jet_ramfs_found_t *, [out] What it has found.}
 * @endtable
 *
 * @return The result of look_up(), but never EAGAIN.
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
 * - @hlrid{HLRQ_RAMFS_FIND_AND_HOLD_01}: @p find_and_hold() shall look for the
 *   file at @p{place}, again and without a wait as long as somebody changes the
 *   names of the volume meanwhile, and return what it has found with preemption
 *   disabled.
 *   @traced_from{SRQ_JET_FILE_016, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_FIND_AND_HOLD_01, LLRQ_RAMFS_FIND_AND_HOLD_02}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_FIND_AND_HOLD_01}: @p find_and_hold() shall call
 *   @p{scan_names()}, @p pok_preemption_disable() and @p{look_up()}, in this
 *   order, and return the result of the last one if it is not @p{EAGAIN}.
 *   @traced_from{HLRQ_RAMFS_FIND_AND_HOLD_01}
 * - @llrid{LLRQ_RAMFS_FIND_AND_HOLD_02}: If @p look_up() returns @p{EAGAIN},
 *   @p find_and_hold() shall call @p{__pok_preemption_enable()} and begin
 *   again.
 *   @traced_from{HLRQ_RAMFS_FIND_AND_HOLD_01}
 *
 * @design
 * 1. Call @p scan_names() with the arguments @p fs, @p place and @p found.
 *    @llrref{LLRQ_RAMFS_FIND_AND_HOLD_01}
 * 2. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_FIND_AND_HOLD_01}
 * 3. Set @p ret to @p{look_up(fs, place, found)}.
 *    @llrref{LLRQ_RAMFS_FIND_AND_HOLD_01}
 * 4. While @p ret is equal to @p{EAGAIN}: @llrref{LLRQ_RAMFS_FIND_AND_HOLD_02}
 *    1. Call @p{__pok_preemption_enable()}.
 *    2. Call @p scan_names() with the arguments @p fs, @p place and @p found.
 *    3. Call @p pok_preemption_disable().
 *    4. Set @p ret to @p{look_up(fs, place, found)}.
 * 5. Return @p ret. @llrref{LLRQ_RAMFS_FIND_AND_HOLD_01}
 *
 * @calls
 * - scan_names()
 * - pok_preemption_disable()
 * - look_up()
 * - `__pok_preemption_enable()`
 */
static int32_t find_and_hold(const jet_ramfs_t* fs,
    const jet_ramfs_place_t* place, jet_ramfs_found_t* found)
{
    int32_t ret;

    scan_names(fs, place, found);
    pok_preemption_disable();
    ret = look_up(fs, place, found);
    while (ret == EAGAIN) {
        __pok_preemption_enable();
        scan_names(fs, place, found);
        pok_preemption_disable();
        ret = look_up(fs, place, found);
    }

    // The caller enables preemption again: until then, nothing changes.
    return ret;
}

/**
 * @funcname find_two_and_hold
 *
 * @description
 * Finds the files at two places at the same time, and returns with preemption
 * disabled, as find_and_hold() does.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{places, const jet_ramfs_place_t[2], [in] The two places.}
 * @row{found, jet_ramfs_found_t[2], [out] What it has found there.}
 * @row{second, int32_t *, [out] The result of look_up() for the second place,
 *   but never EAGAIN.}
 * @endtable
 *
 * @return The result of look_up() for the first place, but never EAGAIN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{first, int32_t, The result for the first place}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_FIND_TWO_AND_HOLD_01}: @p find_two_and_hold() shall look
 *   for the files at both places, again and without a wait as long as somebody
 *   changes the names of the volume meanwhile, and give both results with
 *   preemption disabled.
 *   @traced_from{SRQ_JET_FILE_024, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_FIND_TWO_AND_HOLD_01,
 *     LLRQ_RAMFS_FIND_TWO_AND_HOLD_02}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_FIND_TWO_AND_HOLD_01}: @p find_two_and_hold() shall call
 *   @p scan_names() for the second place, @p find_and_hold() for the first one
 *   and @p look_up() for the second one, in this order, and if the last result
 *   is not @p{EAGAIN}, store it at @p second and return that of
 *   @p{find_and_hold()}.
 *   @traced_from{HLRQ_RAMFS_FIND_TWO_AND_HOLD_01}
 * - @llrid{LLRQ_RAMFS_FIND_TWO_AND_HOLD_02}: If @p look_up() returns @p{EAGAIN}
 *   for the second place, @p find_two_and_hold() shall call
 *   @p{__pok_preemption_enable()} and begin again.
 *   @traced_from{HLRQ_RAMFS_FIND_TWO_AND_HOLD_01}
 *
 * @design
 * 1. Call @p scan_names() with the arguments @p fs and the addresses of
 *    @p{places[1]} and @p{found[1]}. @llrref{LLRQ_RAMFS_FIND_TWO_AND_HOLD_01}
 * 2. Call @p find_and_hold() with the arguments @p fs and the addresses of
 *    @p{places[0]} and @p{found[0]}, and store the result in @p first.
 *    @llrref{LLRQ_RAMFS_FIND_TWO_AND_HOLD_01}
 * 3. Call @p look_up() with the arguments @p fs and the addresses of
 *    @p{places[1]} and @p{found[1]}, and store the result at @p second.
 *    @llrref{LLRQ_RAMFS_FIND_TWO_AND_HOLD_01}
 * 4. While @p{*second} is equal to @p{EAGAIN}:
 *    @llrref{LLRQ_RAMFS_FIND_TWO_AND_HOLD_02}
 *    1. Call @p{__pok_preemption_enable()}.
 *    2. Call @p scan_names() with the arguments @p fs and the addresses of
 *       @p{places[1]} and @p{found[1]}.
 *    3. Call @p find_and_hold() with the arguments @p fs and the addresses of
 *       @p{places[0]} and @p{found[0]}, and store the result in @p first.
 *    4. Call @p look_up() with the arguments @p fs and the addresses of
 *       @p{places[1]} and @p{found[1]}, and store the result at @p second.
 * 5. Return @p first. @llrref{LLRQ_RAMFS_FIND_TWO_AND_HOLD_01}
 *
 * @calls
 * - scan_names()
 * - find_and_hold()
 * - look_up()
 * - `__pok_preemption_enable()`
 */
static int32_t find_two_and_hold(const jet_ramfs_t* fs,
    const jet_ramfs_place_t places[2], jet_ramfs_found_t found[2],
    int32_t* second)
{
    int32_t first;

    scan_names(fs, &places[1], &found[1]);
    first = find_and_hold(fs, &places[0], &found[0]);
    *second = look_up(fs, &places[1], &found[1]);
    while (*second == EAGAIN) {
        __pok_preemption_enable();
        scan_names(fs, &places[1], &found[1]);
        first = find_and_hold(fs, &places[0], &found[0]);
        *second = look_up(fs, &places[1], &found[1]);
    }

    return first;
}

/**
 * @funcname take_name
 *
 * @description
 * Takes the next name out of a path.
 *
 * @params
 * @table
 * @row{path, const jet_path_t *, [in] The path.}
 * @row{next, size_t *, [in,out] Where the name begins in the path, and then
 *   where the next one does.}
 * @row{name, char[JET_FILE_NAME_MAX + 1U], [out] The name, with NUL characters
 *   behind it.}
 * @endtable
 *
 * @return EOK; ENAMETOOLONG if the name has more than 63 bytes; ENOENT if it is
 *         empty or has a NUL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c, char, A byte of the path}
 * @row{length, size_t, How many bytes of the name there are}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_TAKE_NAME_01}: If the next name of the path has 1 to 63
 *   bytes, none of which is a NUL, @p take_name() shall store it at @p name and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_TAKE_NAME_01, LLRQ_RAMFS_TAKE_NAME_02,
 *     LLRQ_RAMFS_TAKE_NAME_06}
 * - @hlrid{HLRQ_RAMFS_TAKE_NAME_02}: If the name has more than 63 bytes,
 *   @p take_name() shall return @p{ENAMETOOLONG}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_TAKE_NAME_04}
 * - @hlrid{HLRQ_RAMFS_TAKE_NAME_03}: If the name is empty or has a NUL,
 *   @p take_name() shall return @p{ENOENT}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_TAKE_NAME_03, LLRQ_RAMFS_TAKE_NAME_05}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_TAKE_NAME_01}: @p take_name() shall set all bytes of
 *   @p name to 0, and then copy the bytes of the path from @p{*next} on, up to
 *   the next @p{'/'} or to the end of the path, each of which it reads once.
 *   @traced_from{HLRQ_RAMFS_TAKE_NAME_01}
 * - @llrid{LLRQ_RAMFS_TAKE_NAME_02}: @p take_name() shall add the number of
 *   these bytes to @p{*next}, and 1 more for the @p{'/'} if there is one.
 *   @traced_from{HLRQ_RAMFS_TAKE_NAME_01}
 * - @llrid{LLRQ_RAMFS_TAKE_NAME_03}: If one of these bytes is a NUL,
 *   @p take_name() shall read no further one and return @p{ENOENT}.
 *   @traced_from{HLRQ_RAMFS_TAKE_NAME_03}
 * - @llrid{LLRQ_RAMFS_TAKE_NAME_04}: If there are more than
 *   @p{JET_FILE_NAME_MAX} of these bytes, and none of the first
 *   @p{JET_FILE_NAME_MAX} + 1 is a NUL, @p take_name() shall read no further
 *   one and return @p{ENAMETOOLONG}.
 *   @traced_from{HLRQ_RAMFS_TAKE_NAME_02}
 * - @llrid{LLRQ_RAMFS_TAKE_NAME_05}: If there are none of these bytes,
 *   @p take_name() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_RAMFS_TAKE_NAME_03}
 * - @llrid{LLRQ_RAMFS_TAKE_NAME_06}: If there are 1 to @p{JET_FILE_NAME_MAX} of
 *   these bytes, and none of them is a NUL, @p take_name() shall return
 *   @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_TAKE_NAME_01}
 *
 * @design
 * 1. Set @p length to @p{0U}. @llrref{LLRQ_RAMFS_TAKE_NAME_01},
 *    @llrref{LLRQ_RAMFS_TAKE_NAME_05}
 * 2. Set @p c to @p{'\0'}. @llrref{LLRQ_RAMFS_TAKE_NAME_01}
 * 3. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_TAKE_NAME_06}
 * 4. Call @p memset() with the arguments @p name, @p 0 and
 *    @p{JET_FILE_NAME_MAX + 1U}. @llrref{LLRQ_RAMFS_TAKE_NAME_01}
 * 5. While @p ret is equal to @p{EOK}, @p c is not equal to @p{'/'} and
 *    @p{*next} is less than @p{path->length}: @llrref{LLRQ_RAMFS_TAKE_NAME_01},
 *    @llrref{LLRQ_RAMFS_TAKE_NAME_02}, @llrref{LLRQ_RAMFS_TAKE_NAME_03},
 *    @llrref{LLRQ_RAMFS_TAKE_NAME_04}
 *    1. Set @p c to @p{ACCESS_ONCE(path->bytes[*next])}.
 *       @llrref{LLRQ_RAMFS_TAKE_NAME_01}
 *    2. Increment @p{*next}. @llrref{LLRQ_RAMFS_TAKE_NAME_02}
 *    3. If @p c is equal to @p{'\0'}: @llrref{LLRQ_RAMFS_TAKE_NAME_03}
 *       1. Set @p ret to @p{ENOENT}.
 *    4. Otherwise, if @p c is not equal to @p{'/'} and @p length is equal to
 *       @p{JET_FILE_NAME_MAX}: @llrref{LLRQ_RAMFS_TAKE_NAME_04}
 *       1. Set @p ret to @p{ENAMETOOLONG}.
 *    5. Otherwise, if @p c is not equal to @p{'/'}:
 *       @llrref{LLRQ_RAMFS_TAKE_NAME_01}
 *       1. Set @p{name[length]} to @p c.
 *       2. Increment @p length.
 * 6. If @p ret is equal to @p{EOK} and @p length is equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_TAKE_NAME_05}
 *    1. Set @p ret to @p{ENOENT}.
 * 7. Return @p ret. @llrref{LLRQ_RAMFS_TAKE_NAME_03},
 *    @llrref{LLRQ_RAMFS_TAKE_NAME_04}, @llrref{LLRQ_RAMFS_TAKE_NAME_05},
 *    @llrref{LLRQ_RAMFS_TAKE_NAME_06}
 *
 * @calls
 * - memset()
 */
static int32_t take_name(const jet_path_t* path, size_t* next,
    char name[JET_FILE_NAME_MAX + 1U])
{
    size_t length = 0U;
    char c = '\0';
    int32_t ret = EOK;

    (void) memset(name, 0, JET_FILE_NAME_MAX + 1U);
    while ((ret == EOK) && (c != '/') && (*next < path->length)) {
        // The partition may change it meanwhile: each byte is read only once.
        c = ACCESS_ONCE(path->bytes[*next]);
        (*next)++;
        if (c == '/') {
            // The next name begins behind it.
        } else if (c == '\0') {
            ret = ENOENT;
        } else if (length == JET_FILE_NAME_MAX) {
            ret = ENAMETOOLONG;
        } else {
            name[length] = c;
            length++;
        }
    }
    if ((ret == EOK) && (length == 0U)) {
        // No file has an empty name.
        ret = ENOENT;
    }

    return ret;
}

/**
 * @funcname enter_directory
 *
 * @description
 * Goes on along a path, into the directory that the path has reached.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{place, jet_ramfs_place_t *, [in,out] The place: its directory becomes
 *   the one with its name.}
 * @endtable
 *
 * @return EOK; ESTALE if the directory was removed meanwhile; EACCES if it may
 *         not be searched; ENOENT if there is no such name; ENOTDIR if it is
 *         that of a file.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, jet_ramfs_found_t, What is at the place}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_ENTER_DIRECTORY_01}: If there is a directory at
 *   @p{place}, @p enter_directory() shall make it the directory of @p place and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_ENTER_DIRECTORY_01, LLRQ_RAMFS_ENTER_DIRECTORY_04}
 * - @hlrid{HLRQ_RAMFS_ENTER_DIRECTORY_02}: If there is a file at @p{place},
 *   @p enter_directory() shall return @p{ENOTDIR}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_ENTER_DIRECTORY_02}
 * - @hlrid{HLRQ_RAMFS_ENTER_DIRECTORY_03}: If nothing can be found at
 *   @p{place}, @p enter_directory() shall return the error number of
 *   @p{look_up()}.
 *   @traced_from{SRQ_JET_FILE_020, SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_ENTER_DIRECTORY_03}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_ENTER_DIRECTORY_01}: If @p find_and_hold() returns
 *   @p{EOK} and @p kind of the file that it has found is
 *   @p{JET_FILE_DIRECTORY}, @p enter_directory() shall set @p directory of
 *   @p place to the result of @p number_of() for it and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_ENTER_DIRECTORY_01}
 * - @llrid{LLRQ_RAMFS_ENTER_DIRECTORY_02}: If @p find_and_hold() returns
 *   @p{EOK} and @p kind of the file is not @p{JET_FILE_DIRECTORY},
 *   @p enter_directory() shall return @p{ENOTDIR}.
 *   @traced_from{HLRQ_RAMFS_ENTER_DIRECTORY_02}
 * - @llrid{LLRQ_RAMFS_ENTER_DIRECTORY_03}: If @p find_and_hold() does not
 *   return @p{EOK}, @p enter_directory() shall return its result.
 *   @traced_from{HLRQ_RAMFS_ENTER_DIRECTORY_03}
 * - @llrid{LLRQ_RAMFS_ENTER_DIRECTORY_04}: @p enter_directory() shall call
 *   @p{__pok_preemption_enable()} once before it returns.
 *   @traced_from{HLRQ_RAMFS_ENTER_DIRECTORY_01}
 *
 * @design
 * 1. Call @p find_and_hold() with the arguments @p fs, @p place and the address
 *    of @p found, and store the result in @p ret.
 *    @llrref{LLRQ_RAMFS_ENTER_DIRECTORY_01},
 *    @llrref{LLRQ_RAMFS_ENTER_DIRECTORY_02},
 *    @llrref{LLRQ_RAMFS_ENTER_DIRECTORY_03}
 * 2. If @p ret is equal to @p{EOK} and @p{fs->files[found.file].kind} is not
 *    equal to @p{JET_FILE_DIRECTORY}: @llrref{LLRQ_RAMFS_ENTER_DIRECTORY_02}
 *    1. Set @p ret to @p{ENOTDIR}.
 * 3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_ENTER_DIRECTORY_01}
 *    1. Set @p{place->directory} to @p{number_of(fs, found.file)}.
 * 4. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_ENTER_DIRECTORY_04}
 * 5. Return @p ret. @llrref{LLRQ_RAMFS_ENTER_DIRECTORY_01},
 *    @llrref{LLRQ_RAMFS_ENTER_DIRECTORY_02},
 *    @llrref{LLRQ_RAMFS_ENTER_DIRECTORY_03}
 *
 * @calls
 * - find_and_hold()
 * - number_of()
 * - `__pok_preemption_enable()`
 */
static int32_t enter_directory(const jet_ramfs_t* fs, jet_ramfs_place_t* place)
{
    jet_ramfs_found_t found;
    int32_t ret = find_and_hold(fs, place, &found);

    if ((ret == EOK) && (fs->files[found.file].kind != JET_FILE_DIRECTORY)) {
        ret = ENOTDIR;
    }
    if (ret == EOK) {
        place->directory = number_of(fs, found.file);
    }
    __pok_preemption_enable();

    return ret;
}

/**
 * @funcname find_place
 *
 * @description
 * Follows a path up to its last name, which need not exist.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{path, const jet_path_t *, [in] The path.}
 * @row{place, jet_ramfs_place_t *, [out] The directory that the path leads to,
 *   and the last name of the path. For an empty path: the root directory and an
 *   empty name.}
 * @endtable
 *
 * @return EOK; ENAMETOOLONG or ENOENT for a wrong name in the path; an error
 *         number of enter_directory().
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{next, size_t, Where the next name begins in the path}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_FIND_PLACE_01}: If each name of the path but the last one
 *   is that of a directory in the one before, the first one in the root
 *   directory, @p find_place() shall store the last of these directories and
 *   the last name at @p place and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_FIND_PLACE_01, LLRQ_RAMFS_FIND_PLACE_02,
 *     LLRQ_RAMFS_FIND_PLACE_03}
 * - @hlrid{HLRQ_RAMFS_FIND_PLACE_02}: If a name of the path is wrong, or it can
 *   not be followed, @p find_place() shall return the error number for the
 *   first such name.
 *   @traced_from{SRQ_JET_FILE_020, SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_FIND_PLACE_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_FIND_PLACE_01}: If @p length of the path is 0,
 *   @p find_place() shall store the number of the root directory (the place
 *   @p{JET_RAMFS_ROOT}) and an empty name at @p place and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_FIND_PLACE_01}
 * - @llrid{LLRQ_RAMFS_FIND_PLACE_02}: If @p length of the path is not 0,
 *   @p find_place() shall store the number of the root directory at @p{place},
 *   and the first name with @p{take_name()}.
 *   @traced_from{HLRQ_RAMFS_FIND_PLACE_01}
 * - @llrid{LLRQ_RAMFS_FIND_PLACE_03}: As long as @p take_name() has not reached
 *   the end of the path, @p find_place() shall call @p enter_directory() and
 *   then @p{take_name()}, and return @p{EOK} after the last name.
 *   @traced_from{HLRQ_RAMFS_FIND_PLACE_01}
 * - @llrid{LLRQ_RAMFS_FIND_PLACE_04}: If @p take_name() or @p enter_directory()
 *   does not return @p{EOK}, @p find_place() shall return its result at once.
 *   @traced_from{HLRQ_RAMFS_FIND_PLACE_02}
 *
 * @design
 * 1. Set @p next to @p{0U}. @llrref{LLRQ_RAMFS_FIND_PLACE_02}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_FIND_PLACE_01}
 * 3. Set @p{place->directory} to @p{number_of(fs, JET_RAMFS_ROOT)}.
 *    @llrref{LLRQ_RAMFS_FIND_PLACE_01}, @llrref{LLRQ_RAMFS_FIND_PLACE_02}
 * 4. Call @p memset() with the arguments @p{place->name}, @p 0 and
 *    @p{sizeof(place->name)}. @llrref{LLRQ_RAMFS_FIND_PLACE_01}
 * 5. If @p{path->length} is not equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_FIND_PLACE_02}
 *    1. Call @p take_name() with the arguments @p path, the address of @p next
 *       and @p{place->name}, and store the result in @p ret.
 * 6. While @p ret is equal to @p{EOK} and @p next is less than
 *    @p{path->length}: @llrref{LLRQ_RAMFS_FIND_PLACE_03},
 *    @llrref{LLRQ_RAMFS_FIND_PLACE_04}
 *    1. Set @p ret to @p{enter_directory(fs, place)}.
 *    2. If @p ret is equal to @p{EOK}:
 *       1. Call @p take_name() with the arguments @p path, the address of
 *          @p next and @p{place->name}, and store the result in @p ret.
 * 7. Return @p ret. @llrref{LLRQ_RAMFS_FIND_PLACE_01},
 *    @llrref{LLRQ_RAMFS_FIND_PLACE_03}, @llrref{LLRQ_RAMFS_FIND_PLACE_04}
 *
 * @calls
 * - number_of()
 * - memset()
 * - take_name()
 * - enter_directory()
 */
static int32_t find_place(const jet_ramfs_t* fs, const jet_path_t* path,
    jet_ramfs_place_t* place)
{
    size_t next = 0U;
    int32_t ret = EOK;

    place->directory = number_of(fs, JET_RAMFS_ROOT);
    (void) memset(place->name, 0, sizeof(place->name));
    if (path->length != 0U) {
        ret = take_name(path, &next, place->name);
    }
    while ((ret == EOK) && (next < path->length)) {
        // The path goes on: what it has reached has to be a directory.
        ret = enter_directory(fs, place);
        if (ret == EOK) {
            ret = take_name(path, &next, place->name);
        }
    }

    return ret;
}

/**
 * @funcname may_change
 *
 * @description
 * Whether the permissions of a file allow a change of its contents, or those of
 * a directory a change of its names.
 *
 * @params
 * @table
 * @row{file, const jet_ramfs_file_t *, [in] The file.}
 * @endtable
 *
 * @return TRUE or FALSE.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_MAY_CHANGE_01}: If the permissions of @p file let its
 *   user write to it, @p may_change() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_MAY_CHANGE_01}
 * - @hlrid{HLRQ_RAMFS_MAY_CHANGE_02}: If they do not, @p may_change() shall
 *   return @p{FALSE}.
 *   @traced_from{SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_MAY_CHANGE_02}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_MAY_CHANGE_01}: If @p mode of @p file has the bit
 *   @p{JET_FILE_MODE_WRITE}, @p may_change() shall return @p{TRUE}.
 *   @traced_from{HLRQ_RAMFS_MAY_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_MAY_CHANGE_02}: If it has not, @p may_change() shall
 *   return @p{FALSE}.
 *   @traced_from{HLRQ_RAMFS_MAY_CHANGE_02}
 *
 * @design
 * 1. Return whether @p{(file->mode & JET_FILE_MODE_WRITE)} is not equal to
 *    @p{0U}. @llrref{LLRQ_RAMFS_MAY_CHANGE_01},
 *    @llrref{LLRQ_RAMFS_MAY_CHANGE_02}
 *
 * @calls
 * None.
 */
static pok_bool_t may_change(const jet_ramfs_file_t* file)
{
    return (file->mode & JET_FILE_MODE_WRITE) != 0U;
}

/**
 * @funcname add_name
 *
 * @description
 * Gives a file a name that is free. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{fs, jet_ramfs_t *, [in,out] The volume.}
 * @row{place, const jet_ramfs_place_t *, [in] The directory, which is there,
 *   and the name.}
 * @row{file, uint32_t, [in] The place of the file.}
 * @endtable
 *
 * @return EOK; EACCES if the permissions of the directory do not allow it;
 *         ENOSPC if the volume has as many names as it can.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{directory, jet_ramfs_file_t *, The directory}
 * @row{name, jet_ramfs_name_t *, The place of the name}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_ADD_NAME_01}: If the directory may be changed and the
 *   volume has room for one more name, @p add_name() shall give the file the
 *   name in the directory, note the change of both and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_007, SRQ_JET_FILE_018, SRQ_JET_FILE_021,
 *     SRQ_JET_FILE_024}
 *   @traces_to{LLRQ_RAMFS_ADD_NAME_01, LLRQ_RAMFS_ADD_NAME_02}
 * - @hlrid{HLRQ_RAMFS_ADD_NAME_02}: If the directory may not be changed,
 *   @p add_name() shall return @p{EACCES}.
 *   @traced_from{SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_ADD_NAME_03}
 * - @hlrid{HLRQ_RAMFS_ADD_NAME_03}: If the directory may be changed, but all
 *   names of the volume are in use, @p add_name() shall return @p{ENOSPC}.
 *   @traced_from{SRQ_JET_FILE_005}
 *   @traces_to{LLRQ_RAMFS_ADD_NAME_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_ADD_NAME_01}: If @p may_change() returns true for the
 *   directory and @p free_name is not @p{JET_RAMFS_NONE}, @p add_name() shall
 *   take the element @p free_name of @p names out of the free ones, set its
 *   @p{directory}, @p file and @p name to the place of the directory, @p file
 *   and the name of @p{place}, and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_ADD_NAME_01}
 * - @llrid{LLRQ_RAMFS_ADD_NAME_02}: In this case, @p add_name() shall also add
 *   1 to @p version of the volume, to @p entries of the directory and to
 *   @p links of the file, call @p note_change() once with the directory, and
 *   set @p changed of the file to that of the directory.
 *   @traced_from{HLRQ_RAMFS_ADD_NAME_01}
 * - @llrid{LLRQ_RAMFS_ADD_NAME_03}: If @p may_change() returns false for the
 *   directory, @p add_name() shall return @p{EACCES} without writing.
 *   @traced_from{HLRQ_RAMFS_ADD_NAME_02}
 * - @llrid{LLRQ_RAMFS_ADD_NAME_04}: If @p may_change() returns true for the
 *   directory and @p free_name is @p{JET_RAMFS_NONE}, @p add_name() shall
 *   return @p{ENOSPC} without writing.
 *   @traced_from{HLRQ_RAMFS_ADD_NAME_03}
 *
 * @design
 * 1. Set @p directory to the address of
 *    @p{fs->files[(uint32_t) place->directory]}.
 *    @llrref{LLRQ_RAMFS_ADD_NAME_01}, @llrref{LLRQ_RAMFS_ADD_NAME_02},
 *    @llrref{LLRQ_RAMFS_ADD_NAME_03}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_ADD_NAME_01}
 * 3. If @p{may_change(directory)} is false: @llrref{LLRQ_RAMFS_ADD_NAME_03}
 *    1. Set @p ret to @p{EACCES}.
 * 4. Otherwise, if @p{fs->free_name} is equal to @p{JET_RAMFS_NONE}:
 *    @llrref{LLRQ_RAMFS_ADD_NAME_04}
 *    1. Set @p ret to @p{ENOSPC}.
 * 5. Otherwise: @llrref{LLRQ_RAMFS_ADD_NAME_01},
 *    @llrref{LLRQ_RAMFS_ADD_NAME_02}
 *    1. Set @p name to the address of @p{fs->names[fs->free_name]}.
 *       @llrref{LLRQ_RAMFS_ADD_NAME_01}
 *    2. Set @p{fs->free_name} to @p{name->directory}.
 *       @llrref{LLRQ_RAMFS_ADD_NAME_01}
 *    3. Set @p{name->directory} to @p{(uint32_t) place->directory}.
 *       @llrref{LLRQ_RAMFS_ADD_NAME_01}
 *    4. Set @p{name->file} to @p file. @llrref{LLRQ_RAMFS_ADD_NAME_01}
 *    5. Call @p memcpy() with the arguments @p{name->name}, @p{place->name} and
 *       @p{sizeof(name->name)}. @llrref{LLRQ_RAMFS_ADD_NAME_01}
 *    6. Increment @p{fs->version}. @llrref{LLRQ_RAMFS_ADD_NAME_02}
 *    7. Increment @p{directory->entries}. @llrref{LLRQ_RAMFS_ADD_NAME_02}
 *    8. Call @p note_change() with the argument @p directory.
 *       @llrref{LLRQ_RAMFS_ADD_NAME_02}
 *    9. Increment @p{fs->files[file].links}. @llrref{LLRQ_RAMFS_ADD_NAME_02}
 *    10. Set @p{fs->files[file].changed} to @p{directory->changed}.
 *        @llrref{LLRQ_RAMFS_ADD_NAME_02}
 * 6. Return @p ret. @llrref{LLRQ_RAMFS_ADD_NAME_01},
 *    @llrref{LLRQ_RAMFS_ADD_NAME_03}, @llrref{LLRQ_RAMFS_ADD_NAME_04}
 *
 * @calls
 * - may_change()
 * - memcpy()
 * - note_change()
 */
static int32_t add_name(jet_ramfs_t* fs, const jet_ramfs_place_t* place,
    uint32_t file)
{
    jet_ramfs_file_t* directory = &fs->files[(uint32_t) place->directory];
    int32_t ret = EOK;

    if (!may_change(directory)) {
        ret = EACCES;
    } else if (fs->free_name == JET_RAMFS_NONE) {
        ret = ENOSPC;
    } else {
        jet_ramfs_name_t* name = &fs->names[fs->free_name];

        fs->free_name = name->directory;
        name->directory = (uint32_t) place->directory;
        name->file = file;
        (void) memcpy(name->name, place->name, sizeof(name->name));
        fs->version++;
        directory->entries++;
        note_change(directory);
        fs->files[file].links++;
        fs->files[file].changed = directory->changed;
    }

    return ret;
}

/**
 * @funcname remove_name
 *
 * @description
 * Takes a name away from its file, which goes, too, if nobody needs it any
 * more. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{fs, jet_ramfs_t *, [in,out] The volume.}
 * @row{place, uint32_t, [in] The place of the name.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{directory, jet_ramfs_file_t *, The directory with the name}
 * @row{file, const uint32_t, The place of the file}
 * @row{name, jet_ramfs_name_t *, The name}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_REMOVE_NAME_01}: @p remove_name() shall remove the name
 *   from its directory, and note the change of the directory and of the file.
 *   @traced_from{SRQ_JET_FILE_018, SRQ_JET_FILE_022, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_REMOVE_NAME_01, LLRQ_RAMFS_REMOVE_NAME_02}
 * - @hlrid{HLRQ_RAMFS_REMOVE_NAME_02}: If it was the last name of the file and
 *   nobody has the file open, @p remove_name() shall free the file.
 *   @traced_from{SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_REMOVE_NAME_03}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_REMOVE_NAME_01}: @p remove_name() shall set @p file of
 *   the element @p place of @p names to @p{JET_RAMFS_NONE}, put the element in
 *   front of the free ones (@p directory and @p{free_name}) and add 1 to
 *   @p version of the volume.
 *   @traced_from{HLRQ_RAMFS_REMOVE_NAME_01}
 * - @llrid{LLRQ_RAMFS_REMOVE_NAME_02}: @p remove_name() shall subtract 1 from
 *   @p entries of the directory, call @p note_change() once with it, subtract 1
 *   from @p links of the file and set its @p changed to that of the directory.
 *   @traced_from{HLRQ_RAMFS_REMOVE_NAME_01}
 * - @llrid{LLRQ_RAMFS_REMOVE_NAME_03}: @p remove_name() shall then call
 *   @p drop_file() once with the place of the file.
 *   @traced_from{HLRQ_RAMFS_REMOVE_NAME_02}
 *
 * @design
 * 1. Set @p name to the address of @p{fs->names[place]}.
 *    @llrref{LLRQ_RAMFS_REMOVE_NAME_01}, @llrref{LLRQ_RAMFS_REMOVE_NAME_02}
 * 2. Set @p directory to the address of @p{fs->files[name->directory]}.
 *    @llrref{LLRQ_RAMFS_REMOVE_NAME_02}
 * 3. Set @p file to @p{name->file}. @llrref{LLRQ_RAMFS_REMOVE_NAME_02},
 *    @llrref{LLRQ_RAMFS_REMOVE_NAME_03}
 * 4. Decrement @p{directory->entries}. @llrref{LLRQ_RAMFS_REMOVE_NAME_02}
 * 5. Call @p note_change() with the argument @p directory.
 *    @llrref{LLRQ_RAMFS_REMOVE_NAME_02}
 * 6. Set @p{name->file} to @p{JET_RAMFS_NONE}.
 *    @llrref{LLRQ_RAMFS_REMOVE_NAME_01}
 * 7. Set @p{name->directory} to @p{fs->free_name}.
 *    @llrref{LLRQ_RAMFS_REMOVE_NAME_01}
 * 8. Set @p{fs->free_name} to @p place. @llrref{LLRQ_RAMFS_REMOVE_NAME_01}
 * 9. Increment @p{fs->version}. @llrref{LLRQ_RAMFS_REMOVE_NAME_01}
 * 10. Decrement @p{fs->files[file].links}. @llrref{LLRQ_RAMFS_REMOVE_NAME_02}
 * 11. Set @p{fs->files[file].changed} to @p{directory->changed}.
 *     @llrref{LLRQ_RAMFS_REMOVE_NAME_02}
 * 12. Call @p drop_file() with the arguments @p fs and @p file.
 *     @llrref{LLRQ_RAMFS_REMOVE_NAME_03}
 *
 * @calls
 * - note_change()
 * - drop_file()
 */
static void remove_name(jet_ramfs_t* fs, uint32_t place)
{
    jet_ramfs_name_t* name = &fs->names[place];
    jet_ramfs_file_t* directory = &fs->files[name->directory];
    const uint32_t file = name->file;

    directory->entries--;
    note_change(directory);
    name->file = JET_RAMFS_NONE;
    name->directory = fs->free_name;
    fs->free_name = place;
    fs->version++;
    fs->files[file].links--;
    fs->files[file].changed = directory->changed;
    drop_file(fs, file);
}

/**
 * @funcname create_file
 *
 * @description
 * Creates an empty file or directory with a name that is free. Called with
 * preemption disabled.
 *
 * @params
 * @table
 * @row{fs, jet_ramfs_t *, [in,out] The volume.}
 * @row{place, const jet_ramfs_place_t *, [in] The directory, which is there,
 *   and the name.}
 * @row{kind, jet_file_kind_e, [in] What to create.}
 * @row{mode, uint32_t, [in] Its permission bits.}
 * @row{created, uint32_t *, [out] Its place, if it was created.}
 * @endtable
 *
 * @return EOK; EACCES if the permissions of the directory do not allow it;
 *         ENOSPC if the volume has as many files or names as it can.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, jet_ramfs_file_t *, The new file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_CREATE_FILE_01}: If the volume has a place for a file and
 *   @p add_name() gives it the name, @p create_file() shall create an empty
 *   file of the kind @p kind with the permission bits @p mode there, whose
 *   times are all that of now, and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_007, SRQ_JET_FILE_018, SRQ_JET_FILE_021}
 *   @traces_to{LLRQ_RAMFS_CREATE_FILE_01, LLRQ_RAMFS_CREATE_FILE_02}
 * - @hlrid{HLRQ_RAMFS_CREATE_FILE_02}: If all places for files are in use,
 *   @p create_file() shall return @p{ENOSPC}.
 *   @traced_from{SRQ_JET_FILE_005}
 *   @traces_to{LLRQ_RAMFS_CREATE_FILE_03}
 * - @hlrid{HLRQ_RAMFS_CREATE_FILE_03}: If @p add_name() refuses the name,
 *   @p create_file() shall return its error number and create nothing.
 *   @traced_from{SRQ_JET_FILE_005, SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_CREATE_FILE_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_CREATE_FILE_01}: If @p free_file is not
 *   @p{JET_RAMFS_NONE}, @p create_file() shall store it at @p created and call
 *   @p add_name() once with @p place and this place.
 *   @traced_from{HLRQ_RAMFS_CREATE_FILE_01}
 * - @llrid{LLRQ_RAMFS_CREATE_FILE_02}: If @p add_name() returns @p{EOK},
 *   @p create_file() shall take the place out of the free ones, set @p kind and
 *   @p mode of the file to the arguments, @p parent to the place of the
 *   directory, @p blocks.first to @p{JET_RAMFS_NONE} and @p size to 0, call
 *   @p note_change() once with it, set @p accessed to its @p modified and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_CREATE_FILE_01}
 * - @llrid{LLRQ_RAMFS_CREATE_FILE_03}: If @p free_file is @p{JET_RAMFS_NONE},
 *   @p create_file() shall return @p{ENOSPC}.
 *   @traced_from{HLRQ_RAMFS_CREATE_FILE_02}
 * - @llrid{LLRQ_RAMFS_CREATE_FILE_04}: If @p add_name() does not return
 *   @p{EOK}, @p create_file() shall return its result and leave the place free.
 *   @traced_from{HLRQ_RAMFS_CREATE_FILE_03}
 *
 * @design
 * 1. Set @p ret to @p{ENOSPC}. @llrref{LLRQ_RAMFS_CREATE_FILE_03}
 * 2. Set @p{*created} to @p{fs->free_file}. @llrref{LLRQ_RAMFS_CREATE_FILE_01}
 * 3. If @p{*created} is not equal to @p{JET_RAMFS_NONE}:
 *    @llrref{LLRQ_RAMFS_CREATE_FILE_01}, @llrref{LLRQ_RAMFS_CREATE_FILE_04}
 *    1. Set @p ret to @p{add_name(fs, place, *created)}.
 * 4. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_CREATE_FILE_02}
 *    1. Set @p file to the address of @p{fs->files[*created]}.
 *    2. Set @p{fs->free_file} to @p{file->parent}.
 *    3. Set @p{file->kind} to @p kind.
 *    4. Set @p{file->mode} to @p mode.
 *    5. Set @p{file->parent} to @p{(uint32_t) place->directory}.
 *    6. Set @p{file->blocks.first} to @p{JET_RAMFS_NONE}.
 *    7. Set @p{file->size} to @p{0U}.
 *    8. Call @p note_change() with the argument @p file.
 *    9. Set @p{file->accessed} to @p{file->modified}.
 * 5. Return @p ret. @llrref{LLRQ_RAMFS_CREATE_FILE_02},
 *    @llrref{LLRQ_RAMFS_CREATE_FILE_03}, @llrref{LLRQ_RAMFS_CREATE_FILE_04}
 *
 * @calls
 * - add_name()
 * - note_change()
 */
static int32_t create_file(jet_ramfs_t* fs, const jet_ramfs_place_t* place,
    jet_file_kind_e kind, uint32_t mode, uint32_t* created)
{
    int32_t ret = ENOSPC;

    *created = fs->free_file;
    if (*created != JET_RAMFS_NONE) {
        ret = add_name(fs, place, *created);
    }
    if (ret == EOK) {
        jet_ramfs_file_t* file = &fs->files[*created];

        fs->free_file = file->parent;
        file->kind = kind;
        file->mode = mode;
        file->parent = (uint32_t) place->directory;
        file->blocks.first = JET_RAMFS_NONE;
        file->size = 0U;
        note_change(file);
        file->accessed = file->modified;
    }

    return ret;
}

/**
 * @funcname tell_status
 *
 * @description
 * Stores what a file is like. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{place, uint32_t, [in] The place of the file.}
 * @row{status, jet_file_status_t *, [out] Kernel address at which the status is
 *   stored. Its id stays as it is.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, const jet_ramfs_file_t *, The file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_TELL_STATUS_01}: @p tell_status() shall store the number
 *   of the file, its size, its times, what it is, its permission bits and the
 *   number of its names at @p{status}.
 *   @traced_from{SRQ_JET_FILE_017}
 *   @traces_to{LLRQ_RAMFS_TELL_STATUS_01}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_TELL_STATUS_01}: @p tell_status() shall set @p file of
 *   the status to the result of @p number_of() for @p{place}, and @p{size},
 *   @p{accessed}, @p{modified}, @p{changed}, @p{kind}, @p mode and @p links to
 *   those of the element @p place of @p{files}.
 *   @traced_from{HLRQ_RAMFS_TELL_STATUS_01}
 *
 * @design
 * 1. Set @p file to the address of @p{fs->files[place]}.
 *    @llrref{LLRQ_RAMFS_TELL_STATUS_01}
 * 2. Set @p{status->file} to @p{number_of(fs, place)}.
 *    @llrref{LLRQ_RAMFS_TELL_STATUS_01}
 * 3. Set @p{status->size} to @p{file->size}. @llrref{LLRQ_RAMFS_TELL_STATUS_01}
 * 4. Set @p{status->accessed} to @p{file->accessed}.
 *    @llrref{LLRQ_RAMFS_TELL_STATUS_01}
 * 5. Set @p{status->modified} to @p{file->modified}.
 *    @llrref{LLRQ_RAMFS_TELL_STATUS_01}
 * 6. Set @p{status->changed} to @p{file->changed}.
 *    @llrref{LLRQ_RAMFS_TELL_STATUS_01}
 * 7. Set @p{status->kind} to @p{file->kind}. @llrref{LLRQ_RAMFS_TELL_STATUS_01}
 * 8. Set @p{status->mode} to @p{file->mode}. @llrref{LLRQ_RAMFS_TELL_STATUS_01}
 * 9. Set @p{status->links} to @p{file->links}.
 *    @llrref{LLRQ_RAMFS_TELL_STATUS_01}
 *
 * @calls
 * - number_of()
 */
static void tell_status(const jet_ramfs_t* fs, uint32_t place,
    jet_file_status_t* JET_KUSER status)
{
    const jet_ramfs_file_t* file = &fs->files[place];

    status->file = number_of(fs, place);
    status->size = file->size;
    status->accessed = file->accessed;
    status->modified = file->modified;
    status->changed = file->changed;
    status->kind = file->kind;
    status->mode = file->mode;
    status->links = file->links;
}

/**
 * @funcname ramfs_start
 *
 * @description
 * Makes a volume an empty one, when the module starts (the function start of
 * this file system).
 *
 * @params
 * @table
 * @row{volume, jet_volume_t *, [in,out] The volume.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{i, uint32_t, The index in a table}
 * @row{root, jet_ramfs_file_t *, The root directory}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_START_01}: @p ramfs_start() shall make a volume
 *   that has only its root directory, in which everybody may do everything, and
 *   no names.
 *   @traced_from{SRQ_JET_FILE_003}
 *   @traces_to{LLRQ_RAMFS_RAMFS_START_01, LLRQ_RAMFS_RAMFS_START_04}
 * - @hlrid{HLRQ_RAMFS_RAMFS_START_02}: @p ramfs_start() shall make all other
 *   places for files, all names and all blocks of the volume free ones.
 *   @traced_from{SRQ_JET_FILE_005}
 *   @traces_to{LLRQ_RAMFS_RAMFS_START_01, LLRQ_RAMFS_RAMFS_START_02,
 *     LLRQ_RAMFS_RAMFS_START_03}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_START_01}: @p ramfs_start() shall chain the
 *   elements of @p files with @p{parent}, each with the next one and the last
 *   one with @p{JET_RAMFS_NONE}, and set @p free_file to
 *   @p{JET_RAMFS_ROOT + 1U}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_START_01, HLRQ_RAMFS_RAMFS_START_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_START_02}: @p ramfs_start() shall set @p file of
 *   each element of @p names to @p{JET_RAMFS_NONE}, chain the elements with
 *   @p directory in the same way, and set @p free_name to 0.
 *   @traced_from{HLRQ_RAMFS_RAMFS_START_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_START_03}: @p ramfs_start() shall chain all blocks
 *   with @p next in the same way, and set @p free to 0.
 *   @traced_from{HLRQ_RAMFS_RAMFS_START_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_START_04}: @p ramfs_start() shall set @p kind of
 *   the element @p{JET_RAMFS_ROOT} of @p files to @p{JET_FILE_DIRECTORY}, its
 *   @p mode to @p{JET_RAMFS_ROOT_MODE} and its @p links to 1, call
 *   @p note_change() once with it, and set its @p accessed to its @p{modified}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_START_01}
 *
 * @design
 * 1. Set @p fs to @p{volume->state}. @llrref{LLRQ_RAMFS_RAMFS_START_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_START_02}, @llrref{LLRQ_RAMFS_RAMFS_START_03},
 *    @llrref{LLRQ_RAMFS_RAMFS_START_04}
 * 2. Set @p root to the address of @p{fs->files[JET_RAMFS_ROOT]}.
 *    @llrref{LLRQ_RAMFS_RAMFS_START_04}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p{fs->nfiles}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_RAMFS_RAMFS_START_01}
 *    1. Set @p{fs->files[i].parent} to @p{i + 1U}.
 * 4. Set @p{fs->files[fs->nfiles - 1U].parent} to @p{JET_RAMFS_NONE}.
 *    @llrref{LLRQ_RAMFS_RAMFS_START_01}
 * 5. Set @p{fs->free_file} to @p{JET_RAMFS_ROOT + 1U}.
 *    @llrref{LLRQ_RAMFS_RAMFS_START_01}
 * 6. Set @p i to @p{0U}; then while @p i is less than @p{fs->nnames}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_RAMFS_RAMFS_START_02}
 *    1. Set @p{fs->names[i].file} to @p{JET_RAMFS_NONE}.
 *    2. Set @p{fs->names[i].directory} to @p{i + 1U}.
 * 7. Set @p{fs->names[fs->nnames - 1U].directory} to @p{JET_RAMFS_NONE}.
 *    @llrref{LLRQ_RAMFS_RAMFS_START_02}
 * 8. Set @p{fs->free_name} to @p{0U}. @llrref{LLRQ_RAMFS_RAMFS_START_02}
 * 9. Set @p i to @p{0U}; then while @p i is less than @p{fs->nblocks}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_RAMFS_RAMFS_START_03}
 *    1. Set @p{fs->next[i]} to @p{i + 1U}.
 * 10. Set @p{fs->next[fs->nblocks - 1U]} to @p{JET_RAMFS_NONE}.
 *     @llrref{LLRQ_RAMFS_RAMFS_START_03}
 * 11. Set @p{fs->free} to @p{0U}. @llrref{LLRQ_RAMFS_RAMFS_START_03}
 * 12. Set @p{root->kind} to @p{JET_FILE_DIRECTORY}.
 *     @llrref{LLRQ_RAMFS_RAMFS_START_04}
 * 13. Set @p{root->mode} to @p{JET_RAMFS_ROOT_MODE}.
 *     @llrref{LLRQ_RAMFS_RAMFS_START_04}
 * 14. Set @p{root->links} to @p{1U}. @llrref{LLRQ_RAMFS_RAMFS_START_04}
 * 15. Call @p note_change() with the argument @p root.
 *     @llrref{LLRQ_RAMFS_RAMFS_START_04}
 * 16. Set @p{root->accessed} to @p{root->modified}.
 *     @llrref{LLRQ_RAMFS_RAMFS_START_04}
 *
 * @calls
 * - note_change()
 */
static void ramfs_start(jet_volume_t* volume)
{
    jet_ramfs_t* fs = volume->state;
    jet_ramfs_file_t* root = &fs->files[JET_RAMFS_ROOT];

    // All places are free, and each one knows the next one.
    for (uint32_t i = 0U; i < fs->nfiles; i++) {
        fs->files[i].parent = i + 1U;
    }
    fs->files[fs->nfiles - 1U].parent = JET_RAMFS_NONE;
    fs->free_file = JET_RAMFS_ROOT + 1U;
    for (uint32_t i = 0U; i < fs->nnames; i++) {
        fs->names[i].file = JET_RAMFS_NONE;
        fs->names[i].directory = i + 1U;
    }
    fs->names[fs->nnames - 1U].directory = JET_RAMFS_NONE;
    fs->free_name = 0U;
    for (uint32_t i = 0U; i < fs->nblocks; i++) {
        fs->next[i] = i + 1U;
    }
    fs->next[fs->nblocks - 1U] = JET_RAMFS_NONE;
    fs->free = 0U;

    // Only the root directory is there. It has no name.
    root->kind = JET_FILE_DIRECTORY;
    root->mode = JET_RAMFS_ROOT_MODE;
    root->links = 1U;
    note_change(root);
    root->accessed = root->modified;
}

/**
 * @funcname check_open
 *
 * @description
 * Checks whether a file that exists can be opened as its flags say. Called with
 * preemption disabled.
 *
 * @params
 * @table
 * @row{file, const jet_ramfs_file_t *, [in] The file.}
 * @row{flags, uint32_t, [in] The flags of jet_file_open().}
 * @endtable
 *
 * @return EOK; EEXIST if a new file is wanted; EISDIR if a directory would be
 *         changed or created as a file; EACCES if the permissions do not allow
 *         it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{changes, const uint32_t, The flags that change a file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_CHECK_OPEN_01}: If @p flags want nothing that the file or
 *   its permissions do not allow, @p check_open() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_006}
 *   @traces_to{LLRQ_RAMFS_CHECK_OPEN_01}
 * - @hlrid{HLRQ_RAMFS_CHECK_OPEN_02}: If a new file is wanted, which must not
 *   exist, @p check_open() shall return @p{EEXIST}.
 *   @traced_from{SRQ_JET_FILE_007}
 *   @traces_to{LLRQ_RAMFS_CHECK_OPEN_02}
 * - @hlrid{HLRQ_RAMFS_CHECK_OPEN_03}: If the file is a directory, and @p flags
 *   want to write, to empty it or to create a file, @p check_open() shall
 *   return @p{EISDIR}.
 *   @traced_from{SRQ_JET_FILE_006}
 *   @traces_to{LLRQ_RAMFS_CHECK_OPEN_03}
 * - @hlrid{HLRQ_RAMFS_CHECK_OPEN_04}: If the permissions of the file do not
 *   allow to read or to change it as @p flags want it, @p check_open() shall
 *   return @p{EACCES}.
 *   @traced_from{SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_CHECK_OPEN_04, LLRQ_RAMFS_CHECK_OPEN_05}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_CHECK_OPEN_01}: If none of the conditions of the other
 *   requirements is met, @p check_open() shall return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_CHECK_OPEN_01}
 * - @llrid{LLRQ_RAMFS_CHECK_OPEN_02}: If @p flags have the bits
 *   @p{JET_FILE_CREATE} and @p{JET_FILE_EXCLUSIVE}, @p check_open() shall
 *   return @p{EEXIST}.
 *   @traced_from{HLRQ_RAMFS_CHECK_OPEN_02}
 * - @llrid{LLRQ_RAMFS_CHECK_OPEN_03}: If @p flags have not both of these bits,
 *   @p kind of @p file is @p{JET_FILE_DIRECTORY}, and @p flags have one of the
 *   bits @p{JET_FILE_WRITE}, @p{JET_FILE_TRUNCATE} and @p{JET_FILE_CREATE},
 *   @p check_open() shall return @p{EISDIR}.
 *   @traced_from{HLRQ_RAMFS_CHECK_OPEN_03}
 * - @llrid{LLRQ_RAMFS_CHECK_OPEN_04}: If neither the one nor the other is the
 *   case, @p flags have the bit @p{JET_FILE_READ} and @p mode of @p file has
 *   not the bit @p{JET_FILE_MODE_READ}, @p check_open() shall return
 *   @p{EACCES}.
 *   @traced_from{HLRQ_RAMFS_CHECK_OPEN_04}
 * - @llrid{LLRQ_RAMFS_CHECK_OPEN_05}: If neither the one nor the other is the
 *   case, @p flags have the bit @p{JET_FILE_WRITE} or @p{JET_FILE_TRUNCATE} and
 *   @p may_change() returns false for @p{file}, @p check_open() shall return
 *   @p{EACCES}.
 *   @traced_from{HLRQ_RAMFS_CHECK_OPEN_04}
 *
 * @design
 * 1. Set @p changes to @p{JET_FILE_WRITE | JET_FILE_TRUNCATE}.
 *    @llrref{LLRQ_RAMFS_CHECK_OPEN_03}, @llrref{LLRQ_RAMFS_CHECK_OPEN_05}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_CHECK_OPEN_01}
 * 3. If @p{(flags & JET_FILE_CREATE)} and @p{(flags & JET_FILE_EXCLUSIVE)} are
 *    not equal to @p{0U}: @llrref{LLRQ_RAMFS_CHECK_OPEN_02}
 *    1. Set @p ret to @p{EEXIST}.
 * 4. Otherwise, if @p{file->kind} is equal to @p{JET_FILE_DIRECTORY} and
 *    @p{(flags & (changes | JET_FILE_CREATE))} is not equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_CHECK_OPEN_03}
 *    1. Set @p ret to @p{EISDIR}.
 * 5. Otherwise, if @p{(flags & JET_FILE_READ)} is not equal to @p{0U} and
 *    @p{(file->mode & JET_FILE_MODE_READ)} is equal to @p{0U}, or
 *    @p{(flags & changes)} is not equal to @p{0U} and @p{may_change(file)} is
 *    false: @llrref{LLRQ_RAMFS_CHECK_OPEN_04},
 *    @llrref{LLRQ_RAMFS_CHECK_OPEN_05}
 *    1. Set @p ret to @p{EACCES}.
 * 6. Return @p ret. @llrref{LLRQ_RAMFS_CHECK_OPEN_01},
 *    @llrref{LLRQ_RAMFS_CHECK_OPEN_02}, @llrref{LLRQ_RAMFS_CHECK_OPEN_03},
 *    @llrref{LLRQ_RAMFS_CHECK_OPEN_04}, @llrref{LLRQ_RAMFS_CHECK_OPEN_05}
 *
 * @calls
 * - may_change()
 */
static int32_t check_open(const jet_ramfs_file_t* file, uint32_t flags)
{
    const uint32_t changes = JET_FILE_WRITE | JET_FILE_TRUNCATE;
    int32_t ret = EOK;

    if (((flags & JET_FILE_CREATE) != 0U)
        && ((flags & JET_FILE_EXCLUSIVE) != 0U)) {
        ret = EEXIST;
    } else if ((file->kind == JET_FILE_DIRECTORY)
               && ((flags & (changes | JET_FILE_CREATE)) != 0U)) {
        ret = EISDIR;
    } else if ((((flags & JET_FILE_READ) != 0U)
                && ((file->mode & JET_FILE_MODE_READ) == 0U))
               || (((flags & changes) != 0U) && !may_change(file))) {
        ret = EACCES;
    } else {
        // It can be opened so.
    }

    return ret;
}

/**
 * @funcname ramfs_open
 *
 * @description
 * Opens the file or the directory with a path, and creates a file if this is
 * wanted (the function open of this file system).
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The place for the open file, with its
 *   volume and its flags.}
 * @row{path, const jet_path_t *, [in] The path.}
 * @row{mode, uint32_t, [in] The permission bits of a new file.}
 * @row{status, jet_file_status_t *, [out] Kernel address at which the status is
 *   stored. Its id stays as it is.}
 * @endtable
 *
 * @return EOK; an error number of find_place() for a wrong path; EEXIST, EISDIR
 *         or EACCES if the file can not be opened so; ENOENT if there is none
 *         and none is to be created; EROFS if the partition may not create one;
 *         ENOSPC if the volume has as many files as it can.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, jet_ramfs_file_t *, The file}
 * @row{found, jet_ramfs_found_t, What is at the place}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{place, jet_ramfs_place_t, Where the path leads to}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_OPEN_01}: If the path leads to a file or a
 *   directory that can be opened as @p flags of @p open say, @p ramfs_open()
 *   shall open it, store its status at @p status and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_006, SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_RAMFS_OPEN_02, LLRQ_RAMFS_RAMFS_OPEN_06}
 * - @hlrid{HLRQ_RAMFS_RAMFS_OPEN_02}: If the path leads to no file, one is to
 *   be created, and the partition may change the volume, @p ramfs_open() shall
 *   create a file with the permission bits @p{mode}, open it, store its status
 *   at @p status and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_007}
 *   @traces_to{LLRQ_RAMFS_RAMFS_OPEN_04, LLRQ_RAMFS_RAMFS_OPEN_06}
 * - @hlrid{HLRQ_RAMFS_RAMFS_OPEN_03}: If a file is opened that is to lose its
 *   contents, @p ramfs_open() shall make it an empty one.
 *   @traced_from{SRQ_JET_FILE_006, SRQ_JET_FILE_015, SRQ_JET_FILE_029}
 *   @traces_to{LLRQ_RAMFS_RAMFS_OPEN_07}
 * - @hlrid{HLRQ_RAMFS_RAMFS_OPEN_04}: If the path leads to no file, and none is
 *   to be created, or the path can not be followed, @p ramfs_open() shall
 *   return the error number for that and open nothing.
 *   @traced_from{SRQ_JET_FILE_006, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_RAMFS_OPEN_01, LLRQ_RAMFS_RAMFS_OPEN_03}
 * - @hlrid{HLRQ_RAMFS_RAMFS_OPEN_05}: If a file is to be created, but the
 *   partition may only read the volume, @p ramfs_open() shall return @p{EROFS}
 *   and open nothing.
 *   @traced_from{SRQ_JET_FILE_002}
 *   @traces_to{LLRQ_RAMFS_RAMFS_OPEN_05}
 * - @hlrid{HLRQ_RAMFS_RAMFS_OPEN_06}: If the file exists, but can not be opened
 *   so, or it can not be created, @p ramfs_open() shall return the error number
 *   for that and open nothing.
 *   @traced_from{SRQ_JET_FILE_005, SRQ_JET_FILE_006, SRQ_JET_FILE_007,
 *     SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_RAMFS_OPEN_02, LLRQ_RAMFS_RAMFS_OPEN_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_OPEN_01}: If @p find_place() does not return
 *   @p{EOK} for the path, @p ramfs_open() shall return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_OPEN_04}
 * - @llrid{LLRQ_RAMFS_RAMFS_OPEN_02}: If @p find_and_hold() returns @p{EOK},
 *   @p ramfs_open() shall call @p check_open() once with the file and @p flags
 *   of @p{open}, and return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_OPEN_01, HLRQ_RAMFS_RAMFS_OPEN_06}
 * - @llrid{LLRQ_RAMFS_RAMFS_OPEN_03}: If @p find_and_hold() returns neither
 *   @p{EOK} nor @p{ENOENT}, or @p{ENOENT} and @p flags have not the bit
 *   @p{JET_FILE_CREATE}, @p ramfs_open() shall return this result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_OPEN_04}
 * - @llrid{LLRQ_RAMFS_RAMFS_OPEN_04}: If @p find_and_hold() returns @p{ENOENT},
 *   @p flags have the bit @p{JET_FILE_CREATE} and @p may_write of @p open is
 *   true, @p ramfs_open() shall call @p create_file() once with the place,
 *   @p{JET_FILE_REGULAR} and @p{mode}, and return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_OPEN_02, HLRQ_RAMFS_RAMFS_OPEN_06}
 * - @llrid{LLRQ_RAMFS_RAMFS_OPEN_05}: If @p find_and_hold() returns @p{ENOENT},
 *   @p flags have the bit @p{JET_FILE_CREATE} and @p may_write of @p open is
 *   false, @p ramfs_open() shall return @p{EROFS}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_OPEN_05}
 * - @llrid{LLRQ_RAMFS_RAMFS_OPEN_06}: If the result is @p{EOK}, @p ramfs_open()
 *   shall add 1 to @p nopen of the file, set @p file of @p open to the result
 *   of @p number_of() for it and @p mark.block to @p{JET_RAMFS_NONE}, and call
 *   @p tell_status() once with @p{status}, before it enables preemption again.
 *   @traced_from{HLRQ_RAMFS_RAMFS_OPEN_01, HLRQ_RAMFS_RAMFS_OPEN_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_OPEN_07}: If the result is @p{EOK} and @p flags
 *   have the bit @p{JET_FILE_TRUNCATE}, @p ramfs_open() shall before call
 *   @p{stop_change()}, @p cut_blocks() with the file and 0, set its @p size to
 *   0 and call @p{note_change()}, each once.
 *   @traced_from{HLRQ_RAMFS_RAMFS_OPEN_03}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}. @llrref{LLRQ_RAMFS_RAMFS_OPEN_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_OPEN_02}
 * 2. Call @p find_place() with the arguments @p fs, @p path and the address of
 *    @p place, and store the result in @p ret.
 *    @llrref{LLRQ_RAMFS_RAMFS_OPEN_01}
 * 3. If @p ret is not equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_OPEN_01}
 *    1. Return @p ret.
 * 4. Call @p find_and_hold() with the arguments @p fs and the addresses of
 *    @p place and @p found, and store the result in @p ret.
 *    @llrref{LLRQ_RAMFS_RAMFS_OPEN_02}, @llrref{LLRQ_RAMFS_RAMFS_OPEN_03},
 *    @llrref{LLRQ_RAMFS_RAMFS_OPEN_04}, @llrref{LLRQ_RAMFS_RAMFS_OPEN_05}
 * 5. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_OPEN_02}
 *    1. Call @p check_open() with the address of @p{fs->files[found.file]} and
 *       @p{open->flags}, and store the result in @p ret.
 * 6. Otherwise, if @p ret is equal to @p{ENOENT} and
 *    @p{(open->flags & JET_FILE_CREATE)} is not equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_RAMFS_OPEN_03}, @llrref{LLRQ_RAMFS_RAMFS_OPEN_04},
 *    @llrref{LLRQ_RAMFS_RAMFS_OPEN_05}
 *    1. If @p{open->may_write} is false: @llrref{LLRQ_RAMFS_RAMFS_OPEN_05}
 *       1. Set @p ret to @p{EROFS}.
 *    2. Otherwise: @llrref{LLRQ_RAMFS_RAMFS_OPEN_04}
 *       1. Call @p create_file() with the arguments @p fs, the address of
 *          @p place, @p{JET_FILE_REGULAR}, @p mode and the address of
 *          @p{found.file}, and store the result in @p ret.
 * 7. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_OPEN_06},
 *    @llrref{LLRQ_RAMFS_RAMFS_OPEN_07}
 *    1. Set @p file to the address of @p{fs->files[found.file]}.
 *       @llrref{LLRQ_RAMFS_RAMFS_OPEN_06}, @llrref{LLRQ_RAMFS_RAMFS_OPEN_07}
 *    2. If @p{(open->flags & JET_FILE_TRUNCATE)} is not equal to @p{0U}:
 *       @llrref{LLRQ_RAMFS_RAMFS_OPEN_07}
 *       1. Call @p stop_change() with the argument @p fs.
 *       2. Call @p cut_blocks() with the arguments @p fs, @p file, @p{0U} and
 *          @p{JET_RAMFS_NONE}.
 *       3. Set @p{file->size} to @p{0U}.
 *       4. Call @p note_change() with the argument @p file.
 *    3. Increment @p{file->nopen}. @llrref{LLRQ_RAMFS_RAMFS_OPEN_06}
 *    4. Set @p{open->file} to @p{number_of(fs, found.file)}.
 *       @llrref{LLRQ_RAMFS_RAMFS_OPEN_06}
 *    5. Set @p{open->mark.block} to @p{JET_RAMFS_NONE}.
 *       @llrref{LLRQ_RAMFS_RAMFS_OPEN_06}
 *    6. Call @p tell_status() with the arguments @p fs, @p{found.file} and
 *       @p status. @llrref{LLRQ_RAMFS_RAMFS_OPEN_06}
 * 8. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_RAMFS_OPEN_06}
 * 9. Return @p ret. @llrref{LLRQ_RAMFS_RAMFS_OPEN_02},
 *    @llrref{LLRQ_RAMFS_RAMFS_OPEN_03}, @llrref{LLRQ_RAMFS_RAMFS_OPEN_04},
 *    @llrref{LLRQ_RAMFS_RAMFS_OPEN_05}
 *
 * @calls
 * - find_place()
 * - find_and_hold()
 * - check_open()
 * - create_file()
 * - stop_change()
 * - cut_blocks()
 * - note_change()
 * - number_of()
 * - tell_status()
 * - `__pok_preemption_enable()`
 */
static int32_t ramfs_open(jet_open_file_t* open, const jet_path_t* path,
    uint32_t mode, jet_file_status_t* JET_KUSER status)
{
    jet_ramfs_t* fs = open->volume->state;
    jet_ramfs_place_t place;
    jet_ramfs_found_t found;
    int32_t ret = find_place(fs, path, &place);

    if (ret != EOK) {
        return ret;
    }

    ret = find_and_hold(fs, &place, &found);
    if (ret == EOK) {
        ret = check_open(&fs->files[found.file], open->flags);
    } else if ((ret != ENOENT) || ((open->flags & JET_FILE_CREATE) == 0U)) {
        // It can't be there, or it isn't to be created.
    } else if (!open->may_write) {
        ret = EROFS;
    } else {
        ret = create_file(fs, &place, JET_FILE_REGULAR, mode, &found.file);
    }
    if (ret == EOK) {
        jet_ramfs_file_t* file = &fs->files[found.file];

        if ((open->flags & JET_FILE_TRUNCATE) != 0U) {
            stop_change(fs);
            cut_blocks(fs, file, 0U, JET_RAMFS_NONE);
            file->size = 0U;
            note_change(file);
        }
        file->nopen++;
        open->file = number_of(fs, found.file);
        open->mark.block = JET_RAMFS_NONE;
        tell_status(fs, found.file, status);
    }
    __pok_preemption_enable();

    return ret;
}

/**
 * @funcname ramfs_close
 *
 * @description
 * Closes an open file (the function close of this file system).
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{place, const uint32_t, The place of the file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_CLOSE_01}: @p ramfs_close() shall close the file,
 *   and free it if it has no name any more and nobody else has it open.
 *   @traced_from{SRQ_JET_FILE_008, SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_RAMFS_CLOSE_01}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_CLOSE_01}: Between one call of
 *   @p pok_preemption_disable() and one of @p{__pok_preemption_enable()},
 *   @p ramfs_close() shall subtract 1 from @p nopen of the file whose place is
 *   in the lower 32 bits of @p file of @p{open}, call @p drop_file() once with
 *   it, and set @p file of @p open to @p{JET_FILE_NUMBER_NONE}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_CLOSE_01}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}. @llrref{LLRQ_RAMFS_RAMFS_CLOSE_01}
 * 2. Set @p place to @p{(uint32_t) open->file}.
 *    @llrref{LLRQ_RAMFS_RAMFS_CLOSE_01}
 * 3. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_RAMFS_CLOSE_01}
 * 4. Decrement @p{fs->files[place].nopen}. @llrref{LLRQ_RAMFS_RAMFS_CLOSE_01}
 * 5. Call @p drop_file() with the arguments @p fs and @p place.
 *    @llrref{LLRQ_RAMFS_RAMFS_CLOSE_01}
 * 6. Set @p{open->file} to @p{JET_FILE_NUMBER_NONE}.
 *    @llrref{LLRQ_RAMFS_RAMFS_CLOSE_01}
 * 7. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_RAMFS_CLOSE_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - drop_file()
 * - `__pok_preemption_enable()`
 */
static void ramfs_close(jet_open_file_t* open)
{
    jet_ramfs_t* fs = open->volume->state;
    const uint32_t place = (uint32_t) open->file;

    pok_preemption_disable();
    fs->files[place].nopen--;
    drop_file(fs, place);
    open->file = JET_FILE_NUMBER_NONE;
    __pok_preemption_enable();
}

/**
 * @funcname go_to
 *
 * @description
 * Moves the mark of an open file to one of its blocks. The way there can be
 * long, so preemption is enabled. Who uses the mark checks afterwards that the
 * file has not changed meanwhile.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{index, uint32_t, [in] Which block of the file, from 0 on.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, const jet_ramfs_file_t *, The file}
 * @row{mark, jet_file_mark_t *, The mark}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_GO_TO_01}: If the file has the block @p index and nobody
 *   changes it meanwhile, @p go_to() shall move the mark to this block.
 *   @traced_from{SRQ_JET_FILE_010, SRQ_JET_FILE_011}
 *   @traces_to{LLRQ_RAMFS_GO_TO_01, LLRQ_RAMFS_GO_TO_02, LLRQ_RAMFS_GO_TO_03}
 * - @hlrid{HLRQ_RAMFS_GO_TO_02}: If the file has fewer blocks, @p go_to() shall
 *   move the mark behind the last one.
 *   @traced_from{SRQ_JET_FILE_010, SRQ_JET_FILE_011}
 *   @traces_to{LLRQ_RAMFS_GO_TO_04}
 * - @hlrid{HLRQ_RAMFS_GO_TO_03}: @p go_to() shall let other partitions run
 *   while it goes from one block to the next.
 *   @traced_from{SRQ_JET_FILE_031}
 *   @traces_to{LLRQ_RAMFS_GO_TO_05}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_GO_TO_01}: If @p block of the mark is @p{JET_RAMFS_NONE},
 *   or @p chain of the mark is not that of the file, or @p index of the mark is
 *   greater than @p{index}, @p go_to() shall first set the mark to the first
 *   block of the file: its @p chain to that of the file, its @p index to 0, its
 *   @p before to @p{JET_RAMFS_NONE} and its @p block to @p{blocks.first}, with
 *   preemption disabled.
 *   @traced_from{HLRQ_RAMFS_GO_TO_01}
 * - @llrid{LLRQ_RAMFS_GO_TO_02}: If none of this is the case, @p go_to() shall
 *   go on from where the mark is.
 *   @traced_from{HLRQ_RAMFS_GO_TO_01}
 * - @llrid{LLRQ_RAMFS_GO_TO_03}: As long as @p index of the mark is less than
 *   @p index and its @p block is not @p{JET_RAMFS_NONE}, @p go_to() shall set
 *   @p before of the mark to its @p{block}, @p block to the element of @p next
 *   for it and add 1 to its @p{index}.
 *   @traced_from{HLRQ_RAMFS_GO_TO_01}
 * - @llrid{LLRQ_RAMFS_GO_TO_04}: If @p block of the mark becomes
 *   @p{JET_RAMFS_NONE}, @p go_to() shall not go on.
 *   @traced_from{HLRQ_RAMFS_GO_TO_02}
 * - @llrid{LLRQ_RAMFS_GO_TO_05}: @p go_to() shall call
 *   @p{__pok_preemption_enable()} before it moves the mark from one block to
 *   the next.
 *   @traced_from{HLRQ_RAMFS_GO_TO_03}
 *
 * @design
 * 1. Set @p file to the address of @p{fs->files[(uint32_t) open->file]}.
 *    @llrref{LLRQ_RAMFS_GO_TO_01}
 * 2. Set @p mark to the address of @p{open->mark}.
 *    @llrref{LLRQ_RAMFS_GO_TO_01}, @llrref{LLRQ_RAMFS_GO_TO_02},
 *    @llrref{LLRQ_RAMFS_GO_TO_03}
 * 3. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_GO_TO_01}
 * 4. If @p{mark->block} is equal to @p{JET_RAMFS_NONE}, @p{mark->chain} is not
 *    equal to @p{file->chain} or @p{mark->index} is greater than @p{index}:
 *    @llrref{LLRQ_RAMFS_GO_TO_01}, @llrref{LLRQ_RAMFS_GO_TO_02}
 *    1. Set @p{mark->chain} to @p{file->chain}. @llrref{LLRQ_RAMFS_GO_TO_01}
 *    2. Set @p{mark->index} to @p{0U}. @llrref{LLRQ_RAMFS_GO_TO_01}
 *    3. Set @p{mark->before} to @p{JET_RAMFS_NONE}.
 *       @llrref{LLRQ_RAMFS_GO_TO_01}
 *    4. Set @p{mark->block} to @p{file->blocks.first}.
 *       @llrref{LLRQ_RAMFS_GO_TO_01}
 * 5. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_GO_TO_01},
 *    @llrref{LLRQ_RAMFS_GO_TO_05}
 * 6. While @p{mark->index} is less than @p index and @p{mark->block} is not
 *    equal to @p{JET_RAMFS_NONE}: @llrref{LLRQ_RAMFS_GO_TO_03},
 *    @llrref{LLRQ_RAMFS_GO_TO_04}
 *    1. Set @p{mark->before} to @p{mark->block}.
 *    2. Set @p{mark->block} to @p{ACCESS_ONCE(fs->next[mark->block])}.
 *    3. Increment @p{mark->index}.
 *
 * @calls
 * - pok_preemption_disable()
 * - `__pok_preemption_enable()`
 */
static void go_to(const jet_ramfs_t* fs, jet_open_file_t* open, uint32_t index)
{
    const jet_ramfs_file_t* file = &fs->files[(uint32_t) open->file];
    jet_file_mark_t* mark = &open->mark;

    pok_preemption_disable();
    if ((mark->block == JET_RAMFS_NONE) || (mark->chain != file->chain)
        || (mark->index > index)) {
        mark->chain = file->chain;
        mark->index = 0U;
        mark->before = JET_RAMFS_NONE;
        mark->block = file->blocks.first;
    }
    __pok_preemption_enable();

    /*
	The chain can change meanwhile, and lead to other blocks or end too
	early. Then the version of the file and the number of the change are
	others afterwards, and nobody uses the mark.
    */
    while ((mark->index < index) && (mark->block != JET_RAMFS_NONE)) {
        mark->before = mark->block;
        mark->block = ACCESS_ONCE(fs->next[mark->block]);
        mark->index++;
    }
}

/**
 * @funcname begin_read
 *
 * @description
 * Begins to read a part of a file, or begins again.
 *
 * @params
 * @table
 * @row{open, const jet_open_file_t *, [in] The open file.}
 * @row{part, const jet_file_part_t *, [in] The part of the file.}
 * @row{version, uint32_t *, [out] The version of the contents. As long as it
 *   stays the same, nobody has changed them.}
 * @endtable
 *
 * @return How many bytes of the part the file has.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, jet_ramfs_file_t *, The file}
 * @row{fs, const jet_ramfs_t *, The state of the volume}
 * @row{length, size_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_BEGIN_READ_01}: If the file has bytes of the part,
 *   @p begin_read() shall return how many these are.
 *   @traced_from{SRQ_JET_FILE_010}
 *   @traces_to{LLRQ_RAMFS_BEGIN_READ_01, LLRQ_RAMFS_BEGIN_READ_02}
 * - @hlrid{HLRQ_RAMFS_BEGIN_READ_02}: If the part begins at the end of the file
 *   or behind it, @p begin_read() shall return 0.
 *   @traced_from{SRQ_JET_FILE_010}
 *   @traces_to{LLRQ_RAMFS_BEGIN_READ_03}
 * - @hlrid{HLRQ_RAMFS_BEGIN_READ_03}: If and only if the partition may change
 *   the volume and the part has bytes, @p begin_read() shall set the time of
 *   the last read of the file to the calendar time of now.
 *   @traced_from{SRQ_JET_FILE_002, SRQ_JET_FILE_018}
 *   @traces_to{LLRQ_RAMFS_BEGIN_READ_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_BEGIN_READ_01}: @p begin_read() shall store @p version of
 *   the file at @p{version}.
 *   @traced_from{HLRQ_RAMFS_BEGIN_READ_01}
 * - @llrid{LLRQ_RAMFS_BEGIN_READ_02}: If @p offset of @p part is less than
 *   @p size of the file, @p begin_read() shall return the smaller one of
 *   @p size of @p part and @p size of the file minus @p{offset}.
 *   @traced_from{HLRQ_RAMFS_BEGIN_READ_01}
 * - @llrid{LLRQ_RAMFS_BEGIN_READ_03}: If @p offset of @p part is not less than
 *   @p size of the file, @p begin_read() shall return 0.
 *   @traced_from{HLRQ_RAMFS_BEGIN_READ_02}
 * - @llrid{LLRQ_RAMFS_BEGIN_READ_04}: If and only if @p may_write of @p open is
 *   true and @p size of @p part is not 0, @p begin_read() shall set @p accessed
 *   of the file to the sum of @p jet_calendar_start() and @p jet_system_time().
 *   @traced_from{HLRQ_RAMFS_BEGIN_READ_03}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}. @llrref{LLRQ_RAMFS_BEGIN_READ_01}
 * 2. Set @p file to the address of @p{fs->files[(uint32_t) open->file]}.
 *    @llrref{LLRQ_RAMFS_BEGIN_READ_01}, @llrref{LLRQ_RAMFS_BEGIN_READ_02},
 *    @llrref{LLRQ_RAMFS_BEGIN_READ_04}
 * 3. Set @p length to @p{0U}. @llrref{LLRQ_RAMFS_BEGIN_READ_03}
 * 4. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_BEGIN_READ_01},
 *    @llrref{LLRQ_RAMFS_BEGIN_READ_02}
 * 5. Set @p{*version} to @p{file->version}. @llrref{LLRQ_RAMFS_BEGIN_READ_01}
 * 6. If @p{part->offset} is less than @p{file->size}:
 *    @llrref{LLRQ_RAMFS_BEGIN_READ_02}
 *    1. Set @p length to @p{smaller_of(part->size, file->size - part->offset)}.
 * 7. If @p{open->may_write} is true and @p{part->size} is not equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_BEGIN_READ_04}
 *    1. Set @p{file->accessed} to @p{jet_calendar_start() + jet_system_time()}.
 * 8. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_BEGIN_READ_01},
 *    @llrref{LLRQ_RAMFS_BEGIN_READ_02}
 * 9. Return @p length. @llrref{LLRQ_RAMFS_BEGIN_READ_02},
 *    @llrref{LLRQ_RAMFS_BEGIN_READ_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - smaller_of()
 * - jet_calendar_start()
 * - jet_system_time()
 * - `__pok_preemption_enable()`
 */
static size_t begin_read(const jet_open_file_t* open,
    const jet_file_part_t* part, uint32_t* version)
{
    const jet_ramfs_t* fs = open->volume->state;
    jet_ramfs_file_t* file = &fs->files[(uint32_t) open->file];
    size_t length = 0U;

    pok_preemption_disable();
    *version = file->version;
    if (part->offset < file->size) {
        length = smaller_of(part->size, file->size - part->offset);
    }
    // For a partition that may only read, nothing changes on the volume.
    if (open->may_write && (part->size != 0U)) {
        file->accessed = jet_calendar_start() + jet_system_time();
    }
    __pok_preemption_enable();

    return length;
}

/**
 * @funcname read_block
 *
 * @description
 * Copies bytes of one block of a file, if nobody has changed the file since
 * begin_read().
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{version, uint32_t, [in] The version of the contents, from begin_read().}
 * @row{part, const jet_file_part_t *, [in] The part, which the file has and
 *   which is in one block.}
 * @row{data, char *, [out] Kernel address at which the bytes are stored.}
 * @endtable
 *
 * @return TRUE, or FALSE if the file has changed.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{block, const char *, The address of the block}
 * @row{file, const jet_ramfs_file_t *, The file}
 * @row{fs, const jet_ramfs_t *, The state of the volume}
 * @row{is_same, pok_bool_t, Whether the file has not changed}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_READ_BLOCK_01}: If the contents of the file are still
 *   those of @p{version}, @p read_block() shall copy the part to @p data and
 *   return @p{TRUE}.
 *   @traced_from{SRQ_JET_FILE_010, SRQ_JET_FILE_015}
 *   @traces_to{LLRQ_RAMFS_READ_BLOCK_01, LLRQ_RAMFS_READ_BLOCK_02,
 *     LLRQ_RAMFS_READ_BLOCK_04}
 * - @hlrid{HLRQ_RAMFS_READ_BLOCK_02}: If they have changed, @p read_block()
 *   shall return @p{FALSE} and copy nothing.
 *   @traced_from{SRQ_JET_FILE_015}
 *   @traces_to{LLRQ_RAMFS_READ_BLOCK_01, LLRQ_RAMFS_READ_BLOCK_03}
 * - @hlrid{HLRQ_RAMFS_READ_BLOCK_03}: @p read_block() shall keep other
 *   partitions from running only while it copies bytes of one block.
 *   @traced_from{SRQ_JET_FILE_031}
 *   @traces_to{LLRQ_RAMFS_READ_BLOCK_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_READ_BLOCK_01}: @p read_block() shall first call
 *   @p go_to() once with @p open and @p offset of @p part divided by
 *   @p{JET_RAMFS_BLOCK}.
 *   @traced_from{HLRQ_RAMFS_READ_BLOCK_01, HLRQ_RAMFS_READ_BLOCK_02}
 * - @llrid{LLRQ_RAMFS_READ_BLOCK_02}: If @p version of the file is equal to
 *   @p version then, @p read_block() shall copy @p size bytes of the block of
 *   the mark, from the remainder of this division on, to @p data and return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_RAMFS_READ_BLOCK_01}
 * - @llrid{LLRQ_RAMFS_READ_BLOCK_03}: If @p version of the file is not equal to
 *   @p version then, @p read_block() shall return @p{FALSE} without copying.
 *   @traced_from{HLRQ_RAMFS_READ_BLOCK_02}
 * - @llrid{LLRQ_RAMFS_READ_BLOCK_04}: @p read_block() shall compare the
 *   versions and copy the bytes between one call of @p pok_preemption_disable()
 *   and one of @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_RAMFS_READ_BLOCK_01, HLRQ_RAMFS_READ_BLOCK_03}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}. @llrref{LLRQ_RAMFS_READ_BLOCK_01}
 * 2. Set @p file to the address of @p{fs->files[(uint32_t) open->file]}.
 *    @llrref{LLRQ_RAMFS_READ_BLOCK_02}, @llrref{LLRQ_RAMFS_READ_BLOCK_03}
 * 3. Call @p go_to() with the arguments @p fs, @p open and
 *    @p{(uint32_t) (part->offset / JET_RAMFS_BLOCK)}.
 *    @llrref{LLRQ_RAMFS_READ_BLOCK_01}
 * 4. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_READ_BLOCK_04}
 * 5. Set @p is_same to whether @p{file->version} is equal to @p version.
 *    @llrref{LLRQ_RAMFS_READ_BLOCK_02}, @llrref{LLRQ_RAMFS_READ_BLOCK_03}
 * 6. If @p is_same is true: @llrref{LLRQ_RAMFS_READ_BLOCK_02}
 *    1. Set @p block to @p{block_at(open->volume, open->mark.block)}.
 *    2. Call @p memcpy() with the arguments @p data, the address of
 *       @p{block[part->offset %% JET_RAMFS_BLOCK]} and @p{part->size}.
 * 7. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_READ_BLOCK_04}
 * 8. Return @p is_same. @llrref{LLRQ_RAMFS_READ_BLOCK_02},
 *    @llrref{LLRQ_RAMFS_READ_BLOCK_03}
 *
 * @calls
 * - go_to()
 * - pok_preemption_disable()
 * - block_at()
 * - memcpy()
 * - `__pok_preemption_enable()`
 */
static pok_bool_t read_block(jet_open_file_t* open, uint32_t version,
    const jet_file_part_t* part, char* JET_KUSER data)
{
    const jet_ramfs_t* fs = open->volume->state;
    const jet_ramfs_file_t* file = &fs->files[(uint32_t) open->file];
    pok_bool_t is_same;

    go_to(fs, open, (uint32_t) (part->offset / JET_RAMFS_BLOCK));

    pok_preemption_disable();
    is_same = file->version == version;
    if (is_same) {
        const char* block = block_at(open->volume, open->mark.block);

        (void) memcpy(data, &block[part->offset % JET_RAMFS_BLOCK],
            part->size);
    }
    __pok_preemption_enable();

    return is_same;
}

/**
 * @funcname ramfs_read
 *
 * @description
 * Reads a part of a file (the function read of this file system). If somebody
 * changes the file meanwhile, it reads all of the part again: so it has never
 * bytes of two states of the file.
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{data, char *, [out] Kernel address at which the bytes are stored.}
 * @row{part, jet_file_part_t *, [in,out] The part. Its size becomes the number
 *   of bytes that were read.}
 * @endtable
 *
 * @return EOK, or EISDIR for a directory.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{done, size_t, How many bytes are read already}
 * @row{fs, const jet_ramfs_t *, The state of the volume}
 * @row{length, size_t, How many bytes of the part the file has}
 * @row{next, jet_file_part_t, The part of the next block}
 * @row{version, uint32_t, The version of the contents}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_READ_01}: @p ramfs_read() shall store all bytes of
 *   the part that the file has at @p{data}, store their number as the size at
 *   @p part and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_010}
 *   @traces_to{LLRQ_RAMFS_RAMFS_READ_01, LLRQ_RAMFS_RAMFS_READ_03}
 * - @hlrid{HLRQ_RAMFS_RAMFS_READ_03}: If somebody changes the contents of the
 *   file meanwhile, @p ramfs_read() shall read the whole part again, at once
 *   and without a wait, so that all bytes are from the same state of the file.
 *   @traced_from{SRQ_JET_FILE_015, SRQ_JET_FILE_016}
 *   @traces_to{LLRQ_RAMFS_RAMFS_READ_02}
 * - @hlrid{HLRQ_RAMFS_RAMFS_READ_02}: If the file is a directory,
 *   @p ramfs_read() shall return @p{EISDIR} and store the size 0 at @p{part}.
 *   @traced_from{SRQ_JET_FILE_010}
 *   @traces_to{LLRQ_RAMFS_RAMFS_READ_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_READ_01}: If @p kind of the file is not
 *   @p{JET_FILE_DIRECTORY}, @p ramfs_read() shall call @p{begin_read()}, and
 *   then @p read_block() for each block with bytes of the part that the file
 *   has, in their order, with these bytes and their place in @p{data}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_READ_01}
 * - @llrid{LLRQ_RAMFS_RAMFS_READ_02}: If @p read_block() returns false,
 *   @p ramfs_read() shall call @p begin_read() and begin with the first byte
 *   again.
 *   @traced_from{HLRQ_RAMFS_RAMFS_READ_03}
 * - @llrid{LLRQ_RAMFS_RAMFS_READ_03}: After the last block, @p ramfs_read()
 *   shall set @p size of @p part to the number of bytes and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_READ_01}
 * - @llrid{LLRQ_RAMFS_RAMFS_READ_04}: If @p kind of the file is
 *   @p{JET_FILE_DIRECTORY}, @p ramfs_read() shall set @p size of @p part to 0
 *   and return @p{EISDIR}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_READ_02}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}. @llrref{LLRQ_RAMFS_RAMFS_READ_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_04}
 * 2. Set @p done to @p{0U}. @llrref{LLRQ_RAMFS_RAMFS_READ_01}
 * 3. If @p{fs->files[(uint32_t) open->file].kind} is equal to
 *    @p{JET_FILE_DIRECTORY}: @llrref{LLRQ_RAMFS_RAMFS_READ_04}
 *    1. Set @p{part->size} to @p{0U}.
 *    2. Return @p{EISDIR}.
 * 4. Call @p begin_read() with the arguments @p open, @p part and the address
 *    of @p version, and store the result in @p length.
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_01}
 * 5. While @p done is less than @p length: @llrref{LLRQ_RAMFS_RAMFS_READ_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_02}
 *    1. Set @p next to a structure with @p{.offset = part->offset + done} and
 *       @p{.size = 0U}. @llrref{LLRQ_RAMFS_RAMFS_READ_01}
 *    2. Set @p{next.size} to @p{smaller_of(length - done, JET_RAMFS_BLOCK -
 *       (next.offset %% JET_RAMFS_BLOCK))}. @llrref{LLRQ_RAMFS_RAMFS_READ_01}
 *    3. If @p read_block() with the arguments @p open, @p version, the address
 *       of @p next and the address of @p{data[done]} returns true:
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_01}
 *       1. Add @p{next.size} to @p done.
 *    4. Otherwise: @llrref{LLRQ_RAMFS_RAMFS_READ_02}
 *       1. Set @p done to @p{0U}.
 *       2. Call @p begin_read() with the arguments @p open, @p part and the
 *          address of @p version, and store the result in @p length.
 * 6. Set @p{part->size} to @p done. @llrref{LLRQ_RAMFS_RAMFS_READ_03}
 * 7. Return @p{EOK}. @llrref{LLRQ_RAMFS_RAMFS_READ_03}
 *
 * @calls
 * - begin_read()
 * - smaller_of()
 * - read_block()
 */
static int32_t ramfs_read(jet_open_file_t* open, char* JET_KUSER data,
    jet_file_part_t* part)
{
    const jet_ramfs_t* fs = open->volume->state;
    uint32_t version;
    size_t length;
    size_t done = 0U;

    if (fs->files[(uint32_t) open->file].kind == JET_FILE_DIRECTORY) {
        part->size = 0U;
        return EISDIR;
    }

    length = begin_read(open, part, &version);
    while (done < length) {
        jet_file_part_t next = { .offset = part->offset + done, .size = 0U };

        next.size = smaller_of(length - done,
            JET_RAMFS_BLOCK - (next.offset % JET_RAMFS_BLOCK));
        if (read_block(open, version, &next, &data[done])) {
            done += next.size;
        } else {
            // The file has changed meanwhile: all of it is read again.
            done = 0U;
            length = begin_read(open, part, &version);
        }
    }
    part->size = done;

    return EOK;
}

/**
 * @funcname begin_change
 *
 * @description
 * Begins a change of the contents of a file: notes what the file is like, and
 * works out which blocks have to be new. Blocks that somebody can read and that
 * lie behind each other are replaced, so that everybody sees all new bytes at
 * the same time. Other blocks are put behind the last one.
 *
 * @params
 * @table
 * @row{open, const jet_open_file_t *, [in] The open file.}
 * @row{size, size_t, [in] How many bytes are written. 0 if the file only gets
 *   longer.}
 * @row{change, jet_ramfs_change_t *, [in,out] The change, with the place of its
 *   first byte or is_at_end, and then with all but its blocks.}
 * @endtable
 *
 * @return EOK, or EFBIG if the place is behind the last one that a file on the
 *         volume can have.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, const jet_ramfs_file_t *, The file}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{seen, uint64_t, The end of the new bytes that take the place of others}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_BEGIN_CHANGE_01}: If the change begins not later than the
 *   size of the volume, @p begin_change() shall note the change as the only one
 *   of the volume and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_011, SRQ_JET_FILE_029}
 *   @traces_to{LLRQ_RAMFS_BEGIN_CHANGE_01, LLRQ_RAMFS_BEGIN_CHANGE_03,
 *     LLRQ_RAMFS_BEGIN_CHANGE_04, LLRQ_RAMFS_BEGIN_CHANGE_05}
 * - @hlrid{HLRQ_RAMFS_BEGIN_CHANGE_02}: If the change is to begin at the end of
 *   the file, @p begin_change() shall note this place.
 *   @traced_from{SRQ_JET_FILE_013}
 *   @traces_to{LLRQ_RAMFS_BEGIN_CHANGE_02}
 * - @hlrid{HLRQ_RAMFS_BEGIN_CHANGE_03}: If the change begins behind the last
 *   byte that the volume has room for, @p begin_change() shall return
 *   @p{EFBIG}.
 *   @traced_from{SRQ_JET_FILE_005}
 *   @traces_to{LLRQ_RAMFS_BEGIN_CHANGE_06}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_BEGIN_CHANGE_01}: Between one call of
 *   @p pok_preemption_disable() and one of @p{__pok_preemption_enable()},
 *   @p begin_change() shall store @p size and @p blocks.count of the file in
 *   @p size and @p nblocks of the change, call @p stop_change() once, and store
 *   @p serial of the volume then in @p serial of the change.
 *   @traced_from{HLRQ_RAMFS_BEGIN_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_BEGIN_CHANGE_02}: If and only if @p is_at_end of the
 *   change is true, @p begin_change() shall set its @p offset to @p size of the
 *   file.
 *   @traced_from{HLRQ_RAMFS_BEGIN_CHANGE_02}
 * - @llrid{LLRQ_RAMFS_BEGIN_CHANGE_03}: If @p offset of the change is not
 *   greater than @p size of the volume, @p begin_change() shall set its @p end
 *   to @p offset plus @p size and its @p count to 0, and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_BEGIN_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_BEGIN_CHANGE_04}: If bytes in more than one block of the
 *   file, up to its old @p{size}, are among those from @p offset to @p{end},
 *   @p begin_change() shall set @p from of the change to @p offset divided by
 *   @p{JET_RAMFS_BLOCK}.
 *   @traced_from{HLRQ_RAMFS_BEGIN_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_BEGIN_CHANGE_05}: If no byte of the file or only bytes in
 *   one block are among them, @p begin_change() shall set @p from of the change
 *   to its @p{nblocks}.
 *   @traced_from{HLRQ_RAMFS_BEGIN_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_BEGIN_CHANGE_06}: If @p offset of the change is greater
 *   than @p size of the volume, @p begin_change() shall return @p{EFBIG}.
 *   @traced_from{HLRQ_RAMFS_BEGIN_CHANGE_03}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}. @llrref{LLRQ_RAMFS_BEGIN_CHANGE_01}
 * 2. Set @p file to the address of @p{fs->files[(uint32_t) open->file]}.
 *    @llrref{LLRQ_RAMFS_BEGIN_CHANGE_01}, @llrref{LLRQ_RAMFS_BEGIN_CHANGE_02}
 * 3. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_BEGIN_CHANGE_01}
 * 4. If @p{change->is_at_end} is true: @llrref{LLRQ_RAMFS_BEGIN_CHANGE_02}
 *    1. Set @p{change->offset} to @p{file->size}.
 * 5. Set @p{change->size} to @p{file->size}.
 *    @llrref{LLRQ_RAMFS_BEGIN_CHANGE_01}
 * 6. Set @p{change->nblocks} to @p{file->blocks.count}.
 *    @llrref{LLRQ_RAMFS_BEGIN_CHANGE_01}
 * 7. Call @p stop_change() with the argument @p fs.
 *    @llrref{LLRQ_RAMFS_BEGIN_CHANGE_01}
 * 8. Set @p{change->serial} to @p{fs->serial}.
 *    @llrref{LLRQ_RAMFS_BEGIN_CHANGE_01}
 * 9. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_BEGIN_CHANGE_01}
 * 10. If @p{change->offset} is greater than @p{open->volume->size}:
 *     @llrref{LLRQ_RAMFS_BEGIN_CHANGE_06}
 *     1. Return @p{EFBIG}.
 * 11. Set @p{change->end} to @p{change->offset + size}.
 *     @llrref{LLRQ_RAMFS_BEGIN_CHANGE_03}
 * 12. Set @p{change->from} to @p{change->nblocks}.
 *     @llrref{LLRQ_RAMFS_BEGIN_CHANGE_05}
 * 13. Set @p{change->count} to @p{0U}. @llrref{LLRQ_RAMFS_BEGIN_CHANGE_03}
 * 14. Set @p seen to @p{smaller_of(change->end, change->size)}.
 *     @llrref{LLRQ_RAMFS_BEGIN_CHANGE_04}, @llrref{LLRQ_RAMFS_BEGIN_CHANGE_05}
 * 15. If @p{change->offset} is less than @p seen and
 *     @p{(change->offset / JET_RAMFS_BLOCK)} is not equal to
 *     @p{((seen - 1U) / JET_RAMFS_BLOCK)}: @llrref{LLRQ_RAMFS_BEGIN_CHANGE_04}
 *     1. Set @p{change->from} to
 *        @p{(uint32_t) (change->offset / JET_RAMFS_BLOCK)}.
 * 16. Return @p{EOK}. @llrref{LLRQ_RAMFS_BEGIN_CHANGE_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - stop_change()
 * - `__pok_preemption_enable()`
 * - smaller_of()
 */
static int32_t begin_change(const jet_open_file_t* open, size_t size,
    jet_ramfs_change_t* change)
{
    jet_ramfs_t* fs = open->volume->state;
    const jet_ramfs_file_t* file = &fs->files[(uint32_t) open->file];
    uint64_t seen;

    pok_preemption_disable();
    if (change->is_at_end) {
        change->offset = file->size;
    }
    change->size = file->size;
    change->nblocks = file->blocks.count;
    stop_change(fs);
    change->serial = fs->serial;
    __pok_preemption_enable();

    if (change->offset > open->volume->size) {
        return EFBIG;
    }

    change->end = change->offset + size;
    change->from = change->nblocks;
    change->count = 0U;
    // Does it change more than one block that somebody can read?
    seen = smaller_of(change->end, change->size);
    if ((change->offset < seen)
        && ((change->offset / JET_RAMFS_BLOCK)
            != ((seen - 1U) / JET_RAMFS_BLOCK))) {
        change->from = (uint32_t) (change->offset / JET_RAMFS_BLOCK);
    }

    return EOK;
}

/**
 * @funcname note_old_block
 *
 * @description
 * Moves the mark of an open file to the block whose place a new one takes, and
 * notes where the first such block is.
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{change, jet_ramfs_change_t *, [in,out] The change.}
 * @row{index, uint32_t, [in] Which block of the file it is.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_NOTE_OLD_BLOCK_01}: @p note_old_block() shall move the
 *   mark of the file to the block @p{index}.
 *   @traced_from{SRQ_JET_FILE_011}
 *   @traces_to{LLRQ_RAMFS_NOTE_OLD_BLOCK_01}
 * - @hlrid{HLRQ_RAMFS_NOTE_OLD_BLOCK_02}: If it is the first block whose place
 *   a new one takes, @p note_old_block() shall note it and the block in front
 *   of it.
 *   @traced_from{SRQ_JET_FILE_011}
 *   @traces_to{LLRQ_RAMFS_NOTE_OLD_BLOCK_02, LLRQ_RAMFS_NOTE_OLD_BLOCK_03}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_NOTE_OLD_BLOCK_01}: @p note_old_block() shall call
 *   @p go_to() once with the state of the volume, @p open and @p{index}.
 *   @traced_from{HLRQ_RAMFS_NOTE_OLD_BLOCK_01}
 * - @llrid{LLRQ_RAMFS_NOTE_OLD_BLOCK_02}: If @p count of the change is 0,
 *   @p note_old_block() shall then set its @p old_before and its @p new_before
 *   to @p before of the mark, and its @p old_first to @p block of the mark.
 *   @traced_from{HLRQ_RAMFS_NOTE_OLD_BLOCK_02}
 * - @llrid{LLRQ_RAMFS_NOTE_OLD_BLOCK_03}: If @p count of the change is not 0,
 *   @p note_old_block() shall leave the change as it is.
 *   @traced_from{HLRQ_RAMFS_NOTE_OLD_BLOCK_02}
 *
 * @design
 * 1. Call @p go_to() with the arguments @p{open->volume->state}, @p open and
 *    @p index. @llrref{LLRQ_RAMFS_NOTE_OLD_BLOCK_01}
 * 2. If @p{change->count} is equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_NOTE_OLD_BLOCK_02},
 *    @llrref{LLRQ_RAMFS_NOTE_OLD_BLOCK_03}
 *    1. Set @p{change->old_before} to @p{open->mark.before}.
 *       @llrref{LLRQ_RAMFS_NOTE_OLD_BLOCK_02}
 *    2. Set @p{change->old_first} to @p{open->mark.block}.
 *       @llrref{LLRQ_RAMFS_NOTE_OLD_BLOCK_02}
 *    3. Set @p{change->new_before} to @p{open->mark.before}.
 *       @llrref{LLRQ_RAMFS_NOTE_OLD_BLOCK_02}
 *
 * @calls
 * - go_to()
 */
static void note_old_block(jet_open_file_t* open, jet_ramfs_change_t* change,
    uint32_t index)
{
    go_to(open->volume->state, open, index);
    if (change->count == 0U) {
        change->old_before = open->mark.before;
        change->old_first = open->mark.block;
        change->new_before = open->mark.before;
    }
}

/**
 * @funcname prepare_block
 *
 * @description
 * Fills one more new block for a change. Nobody sees it yet.
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{change, jet_ramfs_change_t *, [in,out] The change.}
 * @row{data, const char *, [in] Kernel address of the new bytes.}
 * @endtable
 *
 * @return EOK; EBUSY if another change of the volume has begun meanwhile;
 *         ENOSPC if no block is free.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{block, uint32_t, The new block}
 * @row{end, const uint64_t, Where the new bytes in the block end in the file}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{index, const uint32_t, Which block of the file it becomes}
 * @row{ret, int32_t, The result}
 * @row{start, const uint64_t, Where the block begins in the file}
 * @row{to, char *, The address of the block}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_PREPARE_BLOCK_01}: If a block is free and no other change
 *   has begun, @p prepare_block() shall fill it with the contents that the next
 *   block of the change gets, note it and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_011, SRQ_JET_FILE_015}
 *   @traces_to{LLRQ_RAMFS_PREPARE_BLOCK_01, LLRQ_RAMFS_PREPARE_BLOCK_02,
 *     LLRQ_RAMFS_PREPARE_BLOCK_03, LLRQ_RAMFS_PREPARE_BLOCK_04,
 *     LLRQ_RAMFS_PREPARE_BLOCK_05, LLRQ_RAMFS_PREPARE_BLOCK_06,
 *     LLRQ_RAMFS_PREPARE_BLOCK_07}
 * - @hlrid{HLRQ_RAMFS_PREPARE_BLOCK_02}: Bytes of the block that are neither
 *   new nor in the file yet shall become 0 by @p{prepare_block()}.
 *   @traced_from{SRQ_JET_FILE_012}
 *   @traces_to{LLRQ_RAMFS_PREPARE_BLOCK_04}
 * - @hlrid{HLRQ_RAMFS_PREPARE_BLOCK_03}: If another change of the volume has
 *   begun, @p prepare_block() shall return @p{EBUSY}.
 *   @traced_from{SRQ_JET_FILE_029}
 *   @traces_to{LLRQ_RAMFS_PREPARE_BLOCK_08}
 * - @hlrid{HLRQ_RAMFS_PREPARE_BLOCK_04}: If no block is free,
 *   @p prepare_block() shall return @p{ENOSPC}.
 *   @traced_from{SRQ_JET_FILE_005}
 *   @traces_to{LLRQ_RAMFS_PREPARE_BLOCK_09}
 * - @hlrid{HLRQ_RAMFS_PREPARE_BLOCK_05}: @p prepare_block() shall keep other
 *   partitions from running only while it fills one block.
 *   @traced_from{SRQ_JET_FILE_031}
 *   @traces_to{LLRQ_RAMFS_PREPARE_BLOCK_10}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_01}: If @p from plus @p count of the
 *   change, the index of the block, is less than its @p{nblocks},
 *   @p prepare_block() shall first call @p note_old_block() once with the
 *   index.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_01}
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_02}: If @p serial of the change is that of
 *   the volume and @p free is not @p{JET_RAMFS_NONE}, @p prepare_block() shall
 *   take the block @p free out of the free ones, put it behind the last one of
 *   @p{pending}, add 1 to @p count of @p pending and of the change, and return
 *   @p{EOK}. If it is not the first one, it also sets @p new_before of the
 *   change to the block in front of it.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_01}
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_03}: In this case, if the index is less
 *   than @p nblocks of the change, @p prepare_block() shall copy the block of
 *   the mark to the new one and store it in @p old_last of the change.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_01}
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_04}: In this case, if the index is not less
 *   than @p{nblocks}, @p prepare_block() shall set all bytes of the new block
 *   to 0.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_01, HLRQ_RAMFS_PREPARE_BLOCK_02}
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_05}: If then @p offset of the change is in
 *   the block and not its first byte, @p prepare_block() shall copy the first
 *   bytes of @p data to this place, up to the end of the block or to @p end of
 *   the change.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_01}
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_06}: If then @p offset of the change is not
 *   behind the start of the block, @p prepare_block() shall copy the bytes of
 *   @p data that belong to the block to its start, up to its end or to @p end
 *   of the change.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_01}
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_07}: If then @p offset of the change is not
 *   less than the end of the block or @p end of the change, @p prepare_block()
 *   shall copy nothing of @p{data}.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_01}
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_08}: If @p serial of the change is not that
 *   of the volume, @p prepare_block() shall return @p{EBUSY} without writing to
 *   the volume.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_03}
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_09}: If @p serial of the change is that of
 *   the volume and @p free is @p{JET_RAMFS_NONE}, @p prepare_block() shall
 *   return @p{ENOSPC} without writing to the volume.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_04}
 * - @llrid{LLRQ_RAMFS_PREPARE_BLOCK_10}: @p prepare_block() shall compare the
 *   numbers, take the block and fill it between one call of
 *   @p pok_preemption_disable() and one of @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_RAMFS_PREPARE_BLOCK_05}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}. @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02}
 * 2. Set @p index to @p{change->from + change->count}.
 *    @llrref{LLRQ_RAMFS_PREPARE_BLOCK_01}
 * 3. Set @p start to @p{(uint64_t) index * JET_RAMFS_BLOCK}.
 *    @llrref{LLRQ_RAMFS_PREPARE_BLOCK_05}, @llrref{LLRQ_RAMFS_PREPARE_BLOCK_06}
 * 4. Set @p end to @p{smaller_of(start + JET_RAMFS_BLOCK, change->end)}.
 *    @llrref{LLRQ_RAMFS_PREPARE_BLOCK_05},
 *    @llrref{LLRQ_RAMFS_PREPARE_BLOCK_06}, @llrref{LLRQ_RAMFS_PREPARE_BLOCK_07}
 * 5. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02}
 * 6. If @p index is less than @p{change->nblocks}:
 *    @llrref{LLRQ_RAMFS_PREPARE_BLOCK_01}
 *    1. Call @p note_old_block() with the arguments @p open, @p change and
 *       @p index.
 * 7. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_PREPARE_BLOCK_10}
 * 8. Set @p block to @p{fs->free}. @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02},
 *    @llrref{LLRQ_RAMFS_PREPARE_BLOCK_09}
 * 9. If @p{fs->serial} is not equal to @p{change->serial}:
 *    @llrref{LLRQ_RAMFS_PREPARE_BLOCK_08}
 *    1. Set @p ret to @p{EBUSY}.
 * 10. Otherwise, if @p block is equal to @p{JET_RAMFS_NONE}:
 *     @llrref{LLRQ_RAMFS_PREPARE_BLOCK_09}
 *     1. Set @p ret to @p{ENOSPC}.
 * 11. Otherwise: @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02},
 *     @llrref{LLRQ_RAMFS_PREPARE_BLOCK_03},
 *     @llrref{LLRQ_RAMFS_PREPARE_BLOCK_04},
 *     @llrref{LLRQ_RAMFS_PREPARE_BLOCK_05},
 *     @llrref{LLRQ_RAMFS_PREPARE_BLOCK_06},
 *     @llrref{LLRQ_RAMFS_PREPARE_BLOCK_07}
 *     1. Set @p to to @p{block_at(open->volume, block)}.
 *        @llrref{LLRQ_RAMFS_PREPARE_BLOCK_03},
 *        @llrref{LLRQ_RAMFS_PREPARE_BLOCK_04}
 *     2. Set @p{fs->free} to @p{fs->next[block]}.
 *        @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02}
 *     3. Set @p{fs->next[block]} to @p{JET_RAMFS_NONE}.
 *        @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02}
 *     4. If @p{fs->pending.count} is equal to @p{0U}:
 *        @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02}
 *        1. Set @p{fs->pending.first} to @p block.
 *     5. Otherwise: @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02}
 *        1. Set @p{fs->next[fs->pending.last]} to @p block.
 *        2. Set @p{change->new_before} to @p{fs->pending.last}.
 *     6. Set @p{fs->pending.last} to @p block.
 *        @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02}
 *     7. Increment @p{fs->pending.count}. @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02}
 *     8. Increment @p{change->count}. @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02}
 *     9. If @p index is less than @p{change->nblocks}:
 *        @llrref{LLRQ_RAMFS_PREPARE_BLOCK_03}
 *        1. Set @p{change->old_last} to @p{open->mark.block}.
 *        2. Call @p memcpy() with the arguments @p to,
 *           @p{block_at(open->volume, open->mark.block)} and
 *           @p{JET_RAMFS_BLOCK}.
 *     10. Otherwise: @llrref{LLRQ_RAMFS_PREPARE_BLOCK_04}
 *         1. Call @p memset() with the arguments @p to, @p 0 and
 *            @p{JET_RAMFS_BLOCK}.
 *     11. If @p{change->offset} is greater than @p start and less than @p{end}:
 *         @llrref{LLRQ_RAMFS_PREPARE_BLOCK_05},
 *         @llrref{LLRQ_RAMFS_PREPARE_BLOCK_07}
 *         1. Call @p memcpy() with the address of
 *            @p{to[change->offset - start]}, @p data and
 *            @p{end - change->offset}.
 *     12. Otherwise, if @p{change->offset} is less than or equal to @p{start}:
 *         @llrref{LLRQ_RAMFS_PREPARE_BLOCK_06},
 *         @llrref{LLRQ_RAMFS_PREPARE_BLOCK_07}
 *         1. Call @p memcpy() with the arguments @p to, the address of
 *            @p{data[start - change->offset]} and @p{end - start}.
 * 12. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_PREPARE_BLOCK_10}
 * 13. Return @p ret. @llrref{LLRQ_RAMFS_PREPARE_BLOCK_02},
 *     @llrref{LLRQ_RAMFS_PREPARE_BLOCK_08},
 *     @llrref{LLRQ_RAMFS_PREPARE_BLOCK_09}
 *
 * @calls
 * - smaller_of()
 * - note_old_block()
 * - pok_preemption_disable()
 * - block_at()
 * - memcpy()
 * - memset()
 * - `__pok_preemption_enable()`
 */
static int32_t prepare_block(jet_open_file_t* open, jet_ramfs_change_t* change,
    const char* JET_KUSER data)
{
    jet_ramfs_t* fs = open->volume->state;
    const uint32_t index = change->from + change->count;
    const uint64_t start = (uint64_t) index * JET_RAMFS_BLOCK;
    const uint64_t end = smaller_of(start + JET_RAMFS_BLOCK, change->end);
    uint32_t block;
    int32_t ret = EOK;

    if (index < change->nblocks) {
        note_old_block(open, change, index);
    }

    pok_preemption_disable();
    block = fs->free;
    if (fs->serial != change->serial) {
        ret = EBUSY;
    } else if (block == JET_RAMFS_NONE) {
        ret = ENOSPC;
    } else {
        char* to = block_at(open->volume, block);

        fs->free = fs->next[block];
        fs->next[block] = JET_RAMFS_NONE;
        if (fs->pending.count == 0U) {
            fs->pending.first = block;
        } else {
            fs->next[fs->pending.last] = block;
            change->new_before = fs->pending.last;
        }
        fs->pending.last = block;
        fs->pending.count++;
        change->count++;

        if (index < change->nblocks) {
            change->old_last = open->mark.block;
            (void) memcpy(to, block_at(open->volume, open->mark.block),
                JET_RAMFS_BLOCK);
        } else {
            (void) memset(to, 0, JET_RAMFS_BLOCK);
        }
        if ((change->offset > start) && (change->offset < end)) {
            (void) memcpy(&to[change->offset - start], data,
                end - change->offset);
        } else if (change->offset <= start) {
            (void) memcpy(to, &data[start - change->offset], end - start);
        } else {
            // It lies between the old end of the file and the new data.
        }
    }
    __pok_preemption_enable();

    return ret;
}

/**
 * @funcname append_blocks
 *
 * @description
 * Makes a change of a file that replaces no block: writes the bytes that belong
 * to one of its blocks there, and puts the new blocks behind its last one.
 * Called with preemption disabled.
 *
 * @params
 * @table
 * @row{open, const jet_open_file_t *, [in] The open file.}
 * @row{file, jet_ramfs_file_t *, [in,out] The file.}
 * @row{change, const jet_ramfs_change_t *, [in] The change.}
 * @row{data, const char *, [in] Kernel address of the new bytes.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{block, uint32_t, The block for the first bytes}
 * @row{data_end, const uint64_t, Where the bytes for the old blocks end in the
 *   file}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{gap_end, const uint64_t, Where the bytes that nobody has written end}
 * @row{room, const uint64_t, Where the last old block ends in the file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_APPEND_BLOCKS_01}: @p append_blocks() shall write the new
 *   bytes that have room in the blocks of the file there.
 *   @traced_from{SRQ_JET_FILE_011}
 *   @traces_to{LLRQ_RAMFS_APPEND_BLOCKS_01, LLRQ_RAMFS_APPEND_BLOCKS_02}
 * - @hlrid{HLRQ_RAMFS_APPEND_BLOCKS_02}: @p append_blocks() shall set the bytes
 *   between the old end of the file and the first new byte to 0, as far as they
 *   are in its last block.
 *   @traced_from{SRQ_JET_FILE_012}
 *   @traces_to{LLRQ_RAMFS_APPEND_BLOCKS_03}
 * - @hlrid{HLRQ_RAMFS_APPEND_BLOCKS_03}: @p append_blocks() shall put the new
 *   blocks, if there are some, behind the last block of the file.
 *   @traced_from{SRQ_JET_FILE_011, SRQ_JET_FILE_014}
 *   @traces_to{LLRQ_RAMFS_APPEND_BLOCKS_04, LLRQ_RAMFS_APPEND_BLOCKS_05}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_APPEND_BLOCKS_01}: If @p offset of the change is less
 *   than its @p end and than @p nblocks blocks, @p append_blocks() shall copy
 *   the first bytes of @p{data}, up to the nearer one of these ends, to their
 *   place in the block with @p{offset}.
 *   @traced_from{HLRQ_RAMFS_APPEND_BLOCKS_01}
 * - @llrid{LLRQ_RAMFS_APPEND_BLOCKS_02}: This block is @p blocks.last of the
 *   file if @p offset is in the last one of its @p nblocks blocks, and
 *   @p append_blocks() shall take the block of the mark if it is not.
 *   @traced_from{HLRQ_RAMFS_APPEND_BLOCKS_01}
 * - @llrid{LLRQ_RAMFS_APPEND_BLOCKS_03}: If and only if @p size of the file is
 *   less than @p offset of the change and than @p nblocks blocks,
 *   @p append_blocks() shall set the bytes of @p blocks.last from @p size up to
 *   the nearer one of these ends to 0.
 *   @traced_from{HLRQ_RAMFS_APPEND_BLOCKS_02}
 * - @llrid{LLRQ_RAMFS_APPEND_BLOCKS_04}: If @p count of the change is not 0,
 *   @p append_blocks() shall store @p pending.first in @p blocks.first of the
 *   file if its @p nblocks is 0, and in the element of @p next for
 *   @p blocks.last if it is not, then set @p blocks.last to @p pending.last and
 *   add @p count to @p{blocks.count}.
 *   @traced_from{HLRQ_RAMFS_APPEND_BLOCKS_03}
 * - @llrid{LLRQ_RAMFS_APPEND_BLOCKS_05}: If @p count of the change is 0,
 *   @p append_blocks() shall leave the blocks of the file as they are.
 *   @traced_from{HLRQ_RAMFS_APPEND_BLOCKS_03}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}. @llrref{LLRQ_RAMFS_APPEND_BLOCKS_04}
 * 2. Set @p room to @p{(uint64_t) change->nblocks * JET_RAMFS_BLOCK}.
 *    @llrref{LLRQ_RAMFS_APPEND_BLOCKS_01}, @llrref{LLRQ_RAMFS_APPEND_BLOCKS_03}
 * 3. Set @p gap_end to @p{smaller_of(change->offset, room)}.
 *    @llrref{LLRQ_RAMFS_APPEND_BLOCKS_03}
 * 4. Set @p data_end to @p{smaller_of(change->end, room)}.
 *    @llrref{LLRQ_RAMFS_APPEND_BLOCKS_01}
 * 5. If @p{file->size} is less than @p{gap_end}:
 *    @llrref{LLRQ_RAMFS_APPEND_BLOCKS_03}
 *    1. Call @p memset() with the address of @p{block_at(open->volume,
 *       file->blocks.last)[file->size %% JET_RAMFS_BLOCK]}, @p 0 and
 *       @p{gap_end - file->size}.
 * 6. If @p{change->offset} is less than @p{data_end}:
 *    @llrref{LLRQ_RAMFS_APPEND_BLOCKS_01}, @llrref{LLRQ_RAMFS_APPEND_BLOCKS_02}
 *    1. Set @p block to @p{open->mark.block}.
 *       @llrref{LLRQ_RAMFS_APPEND_BLOCKS_02}
 *    2. If @p{((change->offset / JET_RAMFS_BLOCK) + 1U)} is equal to
 *       @p{change->nblocks}: @llrref{LLRQ_RAMFS_APPEND_BLOCKS_02}
 *       1. Set @p block to @p{file->blocks.last}.
 *    3. Call @p memcpy() with the address of @p{block_at(open->volume,
 *       block)[change->offset %% JET_RAMFS_BLOCK]}, @p data and
 *       @p{data_end - change->offset}. @llrref{LLRQ_RAMFS_APPEND_BLOCKS_01}
 * 7. If @p{change->count} is not equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_APPEND_BLOCKS_04}, @llrref{LLRQ_RAMFS_APPEND_BLOCKS_05}
 *    1. If @p{change->nblocks} is equal to @p{0U}:
 *       @llrref{LLRQ_RAMFS_APPEND_BLOCKS_04}
 *       1. Set @p{file->blocks.first} to @p{fs->pending.first}.
 *    2. Otherwise: @llrref{LLRQ_RAMFS_APPEND_BLOCKS_04}
 *       1. Set @p{fs->next[file->blocks.last]} to @p{fs->pending.first}.
 *    3. Set @p{file->blocks.last} to @p{fs->pending.last}.
 *       @llrref{LLRQ_RAMFS_APPEND_BLOCKS_04}
 *    4. Add @p{change->count} to @p{file->blocks.count}.
 *       @llrref{LLRQ_RAMFS_APPEND_BLOCKS_04}
 *
 * @calls
 * - smaller_of()
 * - block_at()
 * - memset()
 * - memcpy()
 */
static void append_blocks(const jet_open_file_t* open, jet_ramfs_file_t* file,
    const jet_ramfs_change_t* change, const char* JET_KUSER data)
{
    jet_ramfs_t* fs = open->volume->state;
    const uint64_t room = (uint64_t) change->nblocks * JET_RAMFS_BLOCK;
    const uint64_t gap_end = smaller_of(change->offset, room);
    const uint64_t data_end = smaller_of(change->end, room);

    if (file->size < gap_end) {
        // Nobody could read what was behind the end of the file up to now.
        (void) memset(&block_at(open->volume, file->blocks.last)
                [file->size % JET_RAMFS_BLOCK], 0, gap_end - file->size);
    }
    if (change->offset < data_end) {
        uint32_t block = open->mark.block;

        if (((change->offset / JET_RAMFS_BLOCK) + 1U) == change->nblocks) {
            block = file->blocks.last;
        }
        (void) memcpy(&block_at(open->volume, block)
                [change->offset % JET_RAMFS_BLOCK], data,
            data_end - change->offset);
    }
    if (change->count != 0U) {
        if (change->nblocks == 0U) {
            file->blocks.first = fs->pending.first;
        } else {
            fs->next[file->blocks.last] = fs->pending.first;
        }
        file->blocks.last = fs->pending.last;
        file->blocks.count += change->count;
    }
}

/**
 * @funcname replace_blocks
 *
 * @description
 * Makes a change of a file by letting the new blocks take the places of old
 * ones, which become free. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{file, jet_ramfs_file_t *, [in,out] The file.}
 * @row{change, const jet_ramfs_change_t *, [in] The change.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{behind, const uint32_t, Which block of the file comes behind the new
 *   ones}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{old, jet_ramfs_chain_t, The old blocks}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_REPLACE_BLOCKS_01}: @p replace_blocks() shall put the new
 *   blocks into the file, in the places of as many old ones, and behind the
 *   last one if there are more.
 *   @traced_from{SRQ_JET_FILE_011, SRQ_JET_FILE_015}
 *   @traces_to{LLRQ_RAMFS_REPLACE_BLOCKS_01, LLRQ_RAMFS_REPLACE_BLOCKS_02,
 *     LLRQ_RAMFS_REPLACE_BLOCKS_03}
 * - @hlrid{HLRQ_RAMFS_REPLACE_BLOCKS_02}: @p replace_blocks() shall make the
 *   old blocks free ones.
 *   @traced_from{SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_REPLACE_BLOCKS_01, LLRQ_RAMFS_REPLACE_BLOCKS_02}
 * - @hlrid{HLRQ_RAMFS_REPLACE_BLOCKS_03}: @p replace_blocks() shall leave the
 *   mark of the open file at the last new block, so that the next change goes
 *   on from there.
 *   @traced_from{SRQ_JET_FILE_011}
 *   @traces_to{LLRQ_RAMFS_REPLACE_BLOCKS_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_REPLACE_BLOCKS_01}: If @p from plus @p count of the
 *   change is less than its @p{nblocks}, @p replace_blocks() shall let
 *   @p pending.last be followed by the block behind @p{old_last}, and call
 *   @p free_blocks() once with the blocks from @p old_first to @p{old_last}.
 *   @traced_from{HLRQ_RAMFS_REPLACE_BLOCKS_01, HLRQ_RAMFS_REPLACE_BLOCKS_02}
 * - @llrid{LLRQ_RAMFS_REPLACE_BLOCKS_02}: If it is not less,
 *   @p replace_blocks() shall set @p blocks.last of the file to @p pending.last
 *   and @p blocks.count to this sum, and call @p free_blocks() once with the
 *   blocks from @p old_first to the last old one, @p{old_last}.
 *   @traced_from{HLRQ_RAMFS_REPLACE_BLOCKS_01, HLRQ_RAMFS_REPLACE_BLOCKS_02}
 * - @llrid{LLRQ_RAMFS_REPLACE_BLOCKS_03}: @p replace_blocks() shall store
 *   @p pending.first in @p blocks.first of the file if @p from of the change is
 *   0, and in the element of @p next for @p old_before if it is not.
 *   @traced_from{HLRQ_RAMFS_REPLACE_BLOCKS_01}
 * - @llrid{LLRQ_RAMFS_REPLACE_BLOCKS_04}: @p replace_blocks() shall add 1 to
 *   @p chain of the file, and set @p chain of the mark to it, its @p index to
 *   the index of the last new block, its @p before to @p new_before of the
 *   change and its @p block to @p{pending.last}.
 *   @traced_from{HLRQ_RAMFS_REPLACE_BLOCKS_03}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}.
 *    @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_01}
 * 2. Set @p behind to @p{change->from + change->count}.
 *    @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_01},
 *    @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_02}
 * 3. Set @p old to a structure with @p{.first = change->old_first},
 *    @p{.last = change->old_last} and @p{.count = change->count}.
 *    @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_01},
 *    @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_02}
 * 4. If @p behind is less than @p{change->nblocks}:
 *    @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_01}
 *    1. Set @p{fs->next[fs->pending.last]} to @p{fs->next[change->old_last]}.
 * 5. Otherwise: @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_02}
 *    1. Set @p{old.count} to @p{change->nblocks - change->from}.
 *    2. Set @p{file->blocks.last} to @p{fs->pending.last}.
 *    3. Set @p{file->blocks.count} to @p behind.
 * 6. If @p{change->from} is equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_03}
 *    1. Set @p{file->blocks.first} to @p{fs->pending.first}.
 * 7. Otherwise: @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_03}
 *    1. Set @p{fs->next[change->old_before]} to @p{fs->pending.first}.
 * 8. Call @p free_blocks() with the arguments @p fs and the address of @p old.
 *    @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_01},
 *    @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_02}
 * 9. Increment @p{file->chain}. @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_04}
 * 10. Set @p{open->mark.chain} to @p{file->chain}.
 *     @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_04}
 * 11. Set @p{open->mark.index} to @p{behind - 1U}.
 *     @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_04}
 * 12. Set @p{open->mark.before} to @p{change->new_before}.
 *     @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_04}
 * 13. Set @p{open->mark.block} to @p{fs->pending.last}.
 *     @llrref{LLRQ_RAMFS_REPLACE_BLOCKS_04}
 *
 * @calls
 * - free_blocks()
 */
static void replace_blocks(jet_open_file_t* open, jet_ramfs_file_t* file,
    const jet_ramfs_change_t* change)
{
    jet_ramfs_t* fs = open->volume->state;
    const uint32_t behind = change->from + change->count;
    jet_ramfs_chain_t old = {
        .first = change->old_first,
        .last = change->old_last,
        .count = change->count
    };

    if (behind < change->nblocks) {
        fs->next[fs->pending.last] = fs->next[change->old_last];
    } else {
        // The file ends with the new blocks, and can have more than before.
        old.count = change->nblocks - change->from;
        file->blocks.last = fs->pending.last;
        file->blocks.count = behind;
    }
    if (change->from == 0U) {
        file->blocks.first = fs->pending.first;
    } else {
        fs->next[change->old_before] = fs->pending.first;
    }
    free_blocks(fs, &old);

    file->chain++;
    open->mark.chain = file->chain;
    open->mark.index = behind - 1U;
    open->mark.before = change->new_before;
    open->mark.block = fs->pending.last;
}

/**
 * @funcname finish_change
 *
 * @description
 * Makes a change that is prepared: from now on, everybody sees all of it.
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{change, const jet_ramfs_change_t *, [in] The change.}
 * @row{data, const char *, [in] Kernel address of the new bytes.}
 * @endtable
 *
 * @return EOK, or EBUSY if another change of the volume has begun meanwhile.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, jet_ramfs_file_t *, The file}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_FINISH_CHANGE_01}: If no other change of the volume has
 *   begun, @p finish_change() shall put the new bytes and blocks into the file
 *   in one step, with its new size, note the change and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_011, SRQ_JET_FILE_014, SRQ_JET_FILE_015,
 *     SRQ_JET_FILE_018}
 *   @traces_to{LLRQ_RAMFS_FINISH_CHANGE_01, LLRQ_RAMFS_FINISH_CHANGE_02,
 *     LLRQ_RAMFS_FINISH_CHANGE_03, LLRQ_RAMFS_FINISH_CHANGE_04}
 * - @hlrid{HLRQ_RAMFS_FINISH_CHANGE_02}: If another change has begun,
 *   @p finish_change() shall return @p{EBUSY} and leave the file as it is.
 *   @traced_from{SRQ_JET_FILE_029}
 *   @traces_to{LLRQ_RAMFS_FINISH_CHANGE_05}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_FINISH_CHANGE_01}: If @p serial of the change is that of
 *   the volume, and @p from of the change is equal to its @p{nblocks},
 *   @p finish_change() shall call @p append_blocks() once.
 *   @traced_from{HLRQ_RAMFS_FINISH_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_FINISH_CHANGE_02}: If @p serial of the change is that of
 *   the volume, and @p from of the change is not equal to its @p{nblocks},
 *   @p finish_change() shall call @p replace_blocks() once.
 *   @traced_from{HLRQ_RAMFS_FINISH_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_FINISH_CHANGE_03}: After that, @p finish_change() shall
 *   set @p pending.count of the volume to 0, call @p note_change() once with
 *   the file and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_FINISH_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_FINISH_CHANGE_04}: If and only if @p size of the file is
 *   less than @p end of the change then, @p finish_change() shall set it to
 *   @p{end}.
 *   @traced_from{HLRQ_RAMFS_FINISH_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_FINISH_CHANGE_05}: If @p serial of the change is not that
 *   of the volume, @p finish_change() shall return @p{EBUSY} without writing.
 *   @traced_from{HLRQ_RAMFS_FINISH_CHANGE_02}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}.
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_01},
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_02}, @llrref{LLRQ_RAMFS_FINISH_CHANGE_05}
 * 2. Set @p file to the address of @p{fs->files[(uint32_t) open->file]}.
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_01}, @llrref{LLRQ_RAMFS_FINISH_CHANGE_02}
 * 3. Set @p ret to @p{EBUSY}. @llrref{LLRQ_RAMFS_FINISH_CHANGE_05}
 * 4. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_FINISH_CHANGE_01},
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_02}
 * 5. If @p{fs->serial} is equal to @p{change->serial}:
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_01},
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_02},
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_03},
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_04}, @llrref{LLRQ_RAMFS_FINISH_CHANGE_05}
 *    1. If @p{change->from} is equal to @p{change->nblocks}:
 *       @llrref{LLRQ_RAMFS_FINISH_CHANGE_01}
 *       1. Call @p append_blocks() with the arguments @p open, @p file,
 *          @p change and @p data.
 *    2. Otherwise: @llrref{LLRQ_RAMFS_FINISH_CHANGE_02}
 *       1. Call @p replace_blocks() with the arguments @p open, @p file and
 *          @p change.
 *    3. Set @p{fs->pending.count} to @p{0U}.
 *       @llrref{LLRQ_RAMFS_FINISH_CHANGE_03}
 *    4. If @p{file->size} is less than @p{change->end}:
 *       @llrref{LLRQ_RAMFS_FINISH_CHANGE_04}
 *       1. Set @p{file->size} to @p{change->end}.
 *    5. Call @p note_change() with the argument @p file.
 *       @llrref{LLRQ_RAMFS_FINISH_CHANGE_03}
 *    6. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_FINISH_CHANGE_03}
 * 6. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_FINISH_CHANGE_01},
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_02}
 * 7. Return @p ret. @llrref{LLRQ_RAMFS_FINISH_CHANGE_03},
 *    @llrref{LLRQ_RAMFS_FINISH_CHANGE_05}
 *
 * @calls
 * - pok_preemption_disable()
 * - append_blocks()
 * - replace_blocks()
 * - note_change()
 * - `__pok_preemption_enable()`
 */
static int32_t finish_change(jet_open_file_t* open,
    const jet_ramfs_change_t* change, const char* JET_KUSER data)
{
    jet_ramfs_t* fs = open->volume->state;
    jet_ramfs_file_t* file = &fs->files[(uint32_t) open->file];
    int32_t ret = EBUSY;

    pok_preemption_disable();
    if (fs->serial == change->serial) {
        if (change->from == change->nblocks) {
            append_blocks(open, file, change, data);
        } else {
            replace_blocks(open, file, change);
        }
        // The blocks belong to the file now.
        fs->pending.count = 0U;
        if (file->size < change->end) {
            file->size = change->end;
        }
        note_change(file);
        ret = EOK;
    }
    __pok_preemption_enable();

    return ret;
}

/**
 * @funcname make_change
 *
 * @description
 * Prepares all blocks of a change that has begun, and then makes the change.
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{change, jet_ramfs_change_t *, [in,out] The change. Its end becomes the
 *   end of what was written.}
 * @row{data, const char *, [in] Kernel address of the new bytes.}
 * @endtable
 *
 * @return EOK; EBUSY if another change of the volume has begun meanwhile;
 *         ENOSPC if there is no room for the first byte, or for a longer file.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{blocks, uint64_t, How many blocks of the file the change can reach}
 * @row{index, const uint32_t, Which block of the file has the first byte}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_MAKE_CHANGE_01}: If the volume has room for all of the
 *   change, and no other change begins, @p make_change() shall make it and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_011, SRQ_JET_FILE_014}
 *   @traces_to{LLRQ_RAMFS_MAKE_CHANGE_01, LLRQ_RAMFS_MAKE_CHANGE_02,
 *     LLRQ_RAMFS_MAKE_CHANGE_03}
 * - @hlrid{HLRQ_RAMFS_MAKE_CHANGE_02}: If it has only room for some of the new
 *   bytes, @p make_change() shall write as many as have room, the first ones,
 *   and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_005, SRQ_JET_FILE_011}
 *   @traces_to{LLRQ_RAMFS_MAKE_CHANGE_04, LLRQ_RAMFS_MAKE_CHANGE_05}
 * - @hlrid{HLRQ_RAMFS_MAKE_CHANGE_03}: If it has no room for a new byte, or not
 *   for all of a longer file, @p make_change() shall return @p{ENOSPC} and
 *   leave the file as it is.
 *   @traced_from{SRQ_JET_FILE_005}
 *   @traces_to{LLRQ_RAMFS_MAKE_CHANGE_06}
 * - @hlrid{HLRQ_RAMFS_MAKE_CHANGE_04}: If another change of the volume begins,
 *   @p make_change() shall return @p{EBUSY} and leave the file as it is.
 *   @traced_from{SRQ_JET_FILE_029}
 *   @traces_to{LLRQ_RAMFS_MAKE_CHANGE_07}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_MAKE_CHANGE_01}: If @p offset of the change is not in the
 *   last one of its @p nblocks blocks nor behind it, @p make_change() shall
 *   first call @p go_to() once with the index of the block with @p{offset}.
 *   @traced_from{HLRQ_RAMFS_MAKE_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_MAKE_CHANGE_02}: As long as @p prepare_block() returns
 *   @p{EOK}, and @p from plus @p count blocks of the change end in front of its
 *   @p{end}, @p make_change() shall call @p prepare_block() once more.
 *   @traced_from{HLRQ_RAMFS_MAKE_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_MAKE_CHANGE_03}: If all blocks are prepared,
 *   @p make_change() shall call @p finish_change() once and return its result.
 *   @traced_from{HLRQ_RAMFS_MAKE_CHANGE_01}
 * - @llrid{LLRQ_RAMFS_MAKE_CHANGE_04}: If @p prepare_block() returns @p{ENOSPC}
 *   and @p count of the change is not 0, @p make_change() shall set @p end of
 *   the change to the end of the last block that is prepared, call
 *   @p finish_change() once and return its result.
 *   @traced_from{HLRQ_RAMFS_MAKE_CHANGE_02}
 * - @llrid{LLRQ_RAMFS_MAKE_CHANGE_05}: If @p prepare_block() returns
 *   @p{ENOSPC}, @p count is 0 and the file has the block with @p{offset},
 *   @p make_change() shall set @p from of the change to its @p nblocks and
 *   @p end to the end of this block, call @p finish_change() once and return
 *   its result.
 *   @traced_from{HLRQ_RAMFS_MAKE_CHANGE_02}
 * - @llrid{LLRQ_RAMFS_MAKE_CHANGE_06}: If @p prepare_block() returns
 *   @p{ENOSPC}, and @p offset is not less than the @p end that is set so,
 *   @p make_change() shall return @p{ENOSPC} without calling
 *   @p{finish_change()}.
 *   @traced_from{HLRQ_RAMFS_MAKE_CHANGE_03}
 * - @llrid{LLRQ_RAMFS_MAKE_CHANGE_07}: If @p prepare_block() returns @p{EBUSY},
 *   @p make_change() shall return it without calling @p{finish_change()}.
 *   @traced_from{HLRQ_RAMFS_MAKE_CHANGE_04}
 *
 * @design
 * 1. Set @p index to @p{(uint32_t) (change->offset / JET_RAMFS_BLOCK)}.
 *    @llrref{LLRQ_RAMFS_MAKE_CHANGE_01}, @llrref{LLRQ_RAMFS_MAKE_CHANGE_05}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_MAKE_CHANGE_02}
 * 3. If @p{(index + 1U)} is less than @p{change->nblocks}:
 *    @llrref{LLRQ_RAMFS_MAKE_CHANGE_01}
 *    1. Call @p go_to() with the arguments @p{open->volume->state}, @p open and
 *       @p index.
 * 4. While @p ret is equal to @p{EOK} and
 *    @p{((uint64_t) (change->from + change->count) * JET_RAMFS_BLOCK)} is less
 *    than @p{change->end}: @llrref{LLRQ_RAMFS_MAKE_CHANGE_02},
 *    @llrref{LLRQ_RAMFS_MAKE_CHANGE_07}
 *    1. Set @p ret to @p{prepare_block(open, change, data)}.
 * 5. If @p ret is equal to @p{ENOSPC}: @llrref{LLRQ_RAMFS_MAKE_CHANGE_04},
 *    @llrref{LLRQ_RAMFS_MAKE_CHANGE_05}, @llrref{LLRQ_RAMFS_MAKE_CHANGE_06}
 *    1. Set @p blocks to @p{(uint64_t) change->from + change->count}.
 *       @llrref{LLRQ_RAMFS_MAKE_CHANGE_04}
 *    2. If @p{change->count} is equal to @p{0U}:
 *       @llrref{LLRQ_RAMFS_MAKE_CHANGE_05}, @llrref{LLRQ_RAMFS_MAKE_CHANGE_06}
 *       1. Set @p blocks to
 *          @p{smaller_of((uint64_t) index + 1U, change->nblocks)}.
 *       2. Set @p{change->from} to @p{change->nblocks}.
 *    3. Set @p{change->end} to @p{blocks * JET_RAMFS_BLOCK}.
 *       @llrref{LLRQ_RAMFS_MAKE_CHANGE_04}, @llrref{LLRQ_RAMFS_MAKE_CHANGE_05}
 *    4. If @p{change->offset} is less than @p{change->end}:
 *       @llrref{LLRQ_RAMFS_MAKE_CHANGE_04}, @llrref{LLRQ_RAMFS_MAKE_CHANGE_05},
 *       @llrref{LLRQ_RAMFS_MAKE_CHANGE_06}
 *       1. Set @p ret to @p{EOK}.
 * 6. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_MAKE_CHANGE_03},
 *    @llrref{LLRQ_RAMFS_MAKE_CHANGE_04}, @llrref{LLRQ_RAMFS_MAKE_CHANGE_05}
 *    1. Set @p ret to @p{finish_change(open, change, data)}.
 * 7. Return @p ret. @llrref{LLRQ_RAMFS_MAKE_CHANGE_03},
 *    @llrref{LLRQ_RAMFS_MAKE_CHANGE_06}, @llrref{LLRQ_RAMFS_MAKE_CHANGE_07}
 *
 * @calls
 * - go_to()
 * - prepare_block()
 * - smaller_of()
 * - finish_change()
 */
static int32_t make_change(jet_open_file_t* open, jet_ramfs_change_t* change,
    const char* JET_KUSER data)
{
    const uint32_t index = (uint32_t) (change->offset / JET_RAMFS_BLOCK);
    int32_t ret = EOK;

    if ((index + 1U) < change->nblocks) {
        // append_blocks() knows the last block of the file, but no other one.
        go_to(open->volume->state, open, index);
    }
    while ((ret == EOK)
           && (((uint64_t) (change->from + change->count) * JET_RAMFS_BLOCK)
               < change->end)) {
        ret = prepare_block(open, change, data);
    }
    if (ret == ENOSPC) {
        // Only as much is written as there is room for.
        uint64_t blocks = (uint64_t) change->from + change->count;

        if (change->count == 0U) {
            // That is the rest of the block with the offset, if there is one.
            blocks = smaller_of((uint64_t) index + 1U, change->nblocks);
            change->from = change->nblocks;
        }
        change->end = blocks * JET_RAMFS_BLOCK;
        if (change->offset < change->end) {
            ret = EOK;
        }
    }
    if (ret == EOK) {
        ret = finish_change(open, change, data);
    }

    return ret;
}

/**
 * @funcname ramfs_write
 *
 * @description
 * Writes bytes to a part of a file (the function write of this file system).
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{data, const char *, [in] Kernel address of the new bytes.}
 * @row{part, jet_file_part_t *, [in,out] The part, and then the one that was
 *   written.}
 * @endtable
 *
 * @return EOK; EFBIG if the part begins behind the last place that a file on
 *         the volume can have; ENOSPC if the volume has no room for a byte;
 *         EBUSY if another change of the volume has begun meanwhile.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{change, jet_ramfs_change_t, The change}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_WRITE_01}: If the part has bytes and the volume has
 *   room for some of them, @p ramfs_write() shall write these to the file, from
 *   the start of the part on, or from the end of the file on if it is open so,
 *   store where they begin and how many they are at @p part and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_011, SRQ_JET_FILE_013}
 *   @traces_to{LLRQ_RAMFS_RAMFS_WRITE_01, LLRQ_RAMFS_RAMFS_WRITE_02}
 * - @hlrid{HLRQ_RAMFS_RAMFS_WRITE_02}: If the part has no bytes,
 *   @p ramfs_write() shall return @p{EOK} and leave the file as it is.
 *   @traced_from{SRQ_JET_FILE_011, SRQ_JET_FILE_018}
 *   @traces_to{LLRQ_RAMFS_RAMFS_WRITE_03}
 * - @hlrid{HLRQ_RAMFS_RAMFS_WRITE_03}: If the bytes can not be written,
 *   @p ramfs_write() shall return the error number for that and leave the file
 *   as it is.
 *   @traced_from{SRQ_JET_FILE_005, SRQ_JET_FILE_029}
 *   @traces_to{LLRQ_RAMFS_RAMFS_WRITE_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_WRITE_01}: If @p size of @p part is not 0,
 *   @p ramfs_write() shall call @p begin_change() once with a change that has
 *   its @p offset and @p is_at_end if @p flags of @p open have the bit
 *   @p{JET_FILE_APPEND}, and if this returns @p{EOK}, @p make_change() once.
 *   @traced_from{HLRQ_RAMFS_RAMFS_WRITE_01}
 * - @llrid{LLRQ_RAMFS_RAMFS_WRITE_02}: If the last result is @p{EOK},
 *   @p ramfs_write() shall set @p offset of @p part to that of the change and
 *   @p size to @p end minus @p offset of the change, and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_WRITE_01}
 * - @llrid{LLRQ_RAMFS_RAMFS_WRITE_03}: If @p size of @p part is 0,
 *   @p ramfs_write() shall return @p{EOK} without calling @p begin_change() and
 *   without changing @p{part}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_WRITE_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_WRITE_04}: If @p begin_change() or @p make_change()
 *   does not return @p{EOK}, @p ramfs_write() shall return this result without
 *   changing @p{part}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_WRITE_03}
 *
 * @design
 * 1. Set @p change to a structure with @p{.offset = part->offset},
 *    @p{.end = part->offset} and
 *    @p{.is_at_end = (open->flags & JET_FILE_APPEND) != 0U}.
 *    @llrref{LLRQ_RAMFS_RAMFS_WRITE_01}, @llrref{LLRQ_RAMFS_RAMFS_WRITE_03}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_RAMFS_WRITE_03}
 * 3. If @p{part->size} is not equal to @p{0U}:
 *    @llrref{LLRQ_RAMFS_RAMFS_WRITE_01}, @llrref{LLRQ_RAMFS_RAMFS_WRITE_03}
 *    1. Call @p begin_change() with the arguments @p open, @p{part->size} and
 *       the address of @p change, and store the result in @p ret.
 *    2. If @p ret is equal to @p{EOK}:
 *       1. Call @p make_change() with the arguments @p open, the address of
 *          @p change and @p data, and store the result in @p ret.
 * 4. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_WRITE_02},
 *    @llrref{LLRQ_RAMFS_RAMFS_WRITE_04}
 *    1. Set @p{part->offset} to @p{change.offset}.
 *       @llrref{LLRQ_RAMFS_RAMFS_WRITE_02}
 *    2. Set @p{part->size} to @p{change.end - change.offset}.
 *       @llrref{LLRQ_RAMFS_RAMFS_WRITE_02}
 * 5. Return @p ret. @llrref{LLRQ_RAMFS_RAMFS_WRITE_02},
 *    @llrref{LLRQ_RAMFS_RAMFS_WRITE_03}, @llrref{LLRQ_RAMFS_RAMFS_WRITE_04}
 *
 * @calls
 * - begin_change()
 * - make_change()
 */
static int32_t ramfs_write(jet_open_file_t* open, const char* JET_KUSER data,
    jet_file_part_t* part)
{
    jet_ramfs_change_t change = {
        .offset = part->offset,
        .end = part->offset,
        .is_at_end = (open->flags & JET_FILE_APPEND) != 0U
    };
    int32_t ret = EOK;

    if (part->size != 0U) {
        ret = begin_change(open, part->size, &change);
        if (ret == EOK) {
            ret = make_change(open, &change, data);
        }
    }
    if (ret == EOK) {
        part->offset = change.offset;
        part->size = change.end - change.offset;
    }

    return ret;
}

/**
 * @funcname shorten
 *
 * @description
 * Makes a file shorter.
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{change, const jet_ramfs_change_t *, [in] The change, whose offset is the
 *   new size.}
 * @endtable
 *
 * @return EOK, or EBUSY if another change of the volume has begun meanwhile.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, const uint32_t, How many blocks it keeps}
 * @row{file, jet_ramfs_file_t *, The file}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{last, uint32_t, The last one of them}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_SHORTEN_01}: If no other change of the volume has begun,
 *   @p shorten() shall give the file its new size in one step, free the blocks
 *   that it does not need any more, note the change and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_014, SRQ_JET_FILE_015, SRQ_JET_FILE_018,
 *     SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_SHORTEN_01, LLRQ_RAMFS_SHORTEN_02,
 *     LLRQ_RAMFS_SHORTEN_03}
 * - @hlrid{HLRQ_RAMFS_SHORTEN_02}: If another change has begun, @p shorten()
 *   shall return @p{EBUSY} and leave the file as it is.
 *   @traced_from{SRQ_JET_FILE_029}
 *   @traces_to{LLRQ_RAMFS_SHORTEN_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_SHORTEN_01}: If the number of blocks for the new size is
 *   not 0, @p shorten() shall first move the mark to the last one of them with
 *   @p{go_to()}.
 *   @traced_from{HLRQ_RAMFS_SHORTEN_01}
 * - @llrid{LLRQ_RAMFS_SHORTEN_02}: If the number is 0, @p shorten() shall take
 *   @p{JET_RAMFS_NONE} as the last block.
 *   @traced_from{HLRQ_RAMFS_SHORTEN_01}
 * - @llrid{LLRQ_RAMFS_SHORTEN_03}: If @p serial of the change is that of the
 *   volume then, @p shorten() shall call @p cut_blocks() once with the file,
 *   the number of blocks and the last one, set @p size of the file to @p offset
 *   of the change, call @p note_change() once with it and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_SHORTEN_01}
 * - @llrid{LLRQ_RAMFS_SHORTEN_04}: If @p serial of the change is not that of
 *   the volume, @p shorten() shall return @p{EBUSY} without writing.
 *   @traced_from{HLRQ_RAMFS_SHORTEN_02}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}. @llrref{LLRQ_RAMFS_SHORTEN_01},
 *    @llrref{LLRQ_RAMFS_SHORTEN_03}
 * 2. Set @p count to @p{(uint32_t) ((change->offset + JET_RAMFS_BLOCK - 1U) /
 *    JET_RAMFS_BLOCK)}. @llrref{LLRQ_RAMFS_SHORTEN_01},
 *    @llrref{LLRQ_RAMFS_SHORTEN_02}, @llrref{LLRQ_RAMFS_SHORTEN_03}
 * 3. Set @p file to the address of @p{fs->files[(uint32_t) open->file]}.
 *    @llrref{LLRQ_RAMFS_SHORTEN_03}
 * 4. Set @p last to @p{JET_RAMFS_NONE}. @llrref{LLRQ_RAMFS_SHORTEN_02}
 * 5. Set @p ret to @p{EBUSY}. @llrref{LLRQ_RAMFS_SHORTEN_04}
 * 6. If @p count is not equal to @p{0U}: @llrref{LLRQ_RAMFS_SHORTEN_01}
 *    1. Call @p go_to() with the arguments @p fs, @p open and @p{count - 1U}.
 *    2. Set @p last to @p{open->mark.block}.
 * 7. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_SHORTEN_03}
 * 8. If @p{fs->serial} is equal to @p{change->serial}:
 *    @llrref{LLRQ_RAMFS_SHORTEN_03}, @llrref{LLRQ_RAMFS_SHORTEN_04}
 *    1. Call @p cut_blocks() with the arguments @p fs, @p file, @p count and
 *       @p last. @llrref{LLRQ_RAMFS_SHORTEN_03}
 *    2. Set @p{file->size} to @p{change->offset}.
 *       @llrref{LLRQ_RAMFS_SHORTEN_03}
 *    3. Call @p note_change() with the argument @p file.
 *       @llrref{LLRQ_RAMFS_SHORTEN_03}
 *    4. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_SHORTEN_03}
 * 9. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_SHORTEN_03}
 * 10. Return @p ret. @llrref{LLRQ_RAMFS_SHORTEN_03},
 *     @llrref{LLRQ_RAMFS_SHORTEN_04}
 *
 * @calls
 * - go_to()
 * - pok_preemption_disable()
 * - cut_blocks()
 * - note_change()
 * - `__pok_preemption_enable()`
 */
static int32_t shorten(jet_open_file_t* open, const jet_ramfs_change_t* change)
{
    jet_ramfs_t* fs = open->volume->state;
    const uint32_t count = (uint32_t)
        ((change->offset + JET_RAMFS_BLOCK - 1U) / JET_RAMFS_BLOCK);
    jet_ramfs_file_t* file = &fs->files[(uint32_t) open->file];
    uint32_t last = JET_RAMFS_NONE;
    int32_t ret = EBUSY;

    if (count != 0U) {
        go_to(fs, open, count - 1U);
        last = open->mark.block;
    }

    pok_preemption_disable();
    if (fs->serial == change->serial) {
        cut_blocks(fs, file, count, last);
        file->size = change->offset;
        note_change(file);
        ret = EOK;
    }
    __pok_preemption_enable();

    return ret;
}

/**
 * @funcname ramfs_resize
 *
 * @description
 * Gives a file another size (the function resize of this file system). If it
 * gets longer, the new bytes are 0.
 *
 * @params
 * @table
 * @row{open, jet_open_file_t *, [in,out] The open file.}
 * @row{size, uint64_t, [in] The size, in bytes.}
 * @endtable
 *
 * @return EOK; EFBIG if the size is larger than the volume; ENOSPC if the
 *         volume has no room for it; EBUSY if another change of the volume has
 *         begun meanwhile.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{change, jet_ramfs_change_t, The change}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_RESIZE_01}: If the volume has room for it,
 *   @p ramfs_resize() shall give the file the size @p size and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_012, SRQ_JET_FILE_014}
 *   @traces_to{LLRQ_RAMFS_RAMFS_RESIZE_01, LLRQ_RAMFS_RAMFS_RESIZE_02}
 * - @hlrid{HLRQ_RAMFS_RAMFS_RESIZE_02}: If the file can not have this size,
 *   @p ramfs_resize() shall return the error number for that and leave the file
 *   as it is.
 *   @traced_from{SRQ_JET_FILE_005, SRQ_JET_FILE_029}
 *   @traces_to{LLRQ_RAMFS_RAMFS_RESIZE_01, LLRQ_RAMFS_RAMFS_RESIZE_02,
 *     LLRQ_RAMFS_RAMFS_RESIZE_03}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_RESIZE_01}: If @p begin_change() returns @p{EOK}
 *   for a change with the @p offset @p size and 0 bytes, and @p size is less
 *   than the old size of the file, @p ramfs_resize() shall call @p shorten()
 *   once and return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_RESIZE_01, HLRQ_RAMFS_RAMFS_RESIZE_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_RESIZE_02}: If @p begin_change() returns @p{EOK},
 *   and @p size is not less than the old size of the file, @p ramfs_resize()
 *   shall call @p make_change() once with NULL as the address of the bytes and
 *   return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_RESIZE_01, HLRQ_RAMFS_RAMFS_RESIZE_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_RESIZE_03}: If @p begin_change() does not return
 *   @p{EOK}, @p ramfs_resize() shall return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_RESIZE_02}
 *
 * @design
 * 1. Set @p change to a structure with @p{.offset = size} and
 *    @p{.is_at_end = FALSE}. @llrref{LLRQ_RAMFS_RAMFS_RESIZE_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_RESIZE_02}
 * 2. Call @p begin_change() with the arguments @p open, @p{0U} and the address
 *    of @p change, and store the result in @p ret.
 *    @llrref{LLRQ_RAMFS_RAMFS_RESIZE_01}, @llrref{LLRQ_RAMFS_RAMFS_RESIZE_02},
 *    @llrref{LLRQ_RAMFS_RAMFS_RESIZE_03}
 * 3. If @p ret is equal to @p{EOK} and @p size is less than @p{change.size}:
 *    @llrref{LLRQ_RAMFS_RAMFS_RESIZE_01}
 *    1. Call @p shorten() with the arguments @p open and the address of
 *       @p change, and store the result in @p ret.
 * 4. Otherwise, if @p ret is equal to @p{EOK}:
 *    @llrref{LLRQ_RAMFS_RAMFS_RESIZE_02}
 *    1. Call @p make_change() with the arguments @p open, the address of
 *       @p change and @p NULL, and store the result in @p ret.
 * 5. Return @p ret. @llrref{LLRQ_RAMFS_RAMFS_RESIZE_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_RESIZE_02}, @llrref{LLRQ_RAMFS_RAMFS_RESIZE_03}
 *
 * @calls
 * - begin_change()
 * - shorten()
 * - make_change()
 */
static int32_t ramfs_resize(jet_open_file_t* open, uint64_t size)
{
    jet_ramfs_change_t change = { .offset = size, .is_at_end = FALSE };
    int32_t ret = begin_change(open, 0U, &change);

    if (ret != EOK) {
        // It stays as it is.
    } else if (size < change.size) {
        ret = shorten(open, &change);
    } else {
        ret = make_change(open, &change, NULL);
    }

    return ret;
}

/**
 * @funcname ramfs_sync
 *
 * @description
 * Waits until everything that was written to a file is where it stays (the
 * function sync of this file system). In RAM, it is always there already.
 *
 * @params
 * @table
 * @row{open, const jet_open_file_t *, [in] The open file. Not used.}
 * @endtable
 *
 * @return EOK.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_SYNC_01}: @p ramfs_sync() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_019}
 *   @traces_to{LLRQ_RAMFS_RAMFS_SYNC_01}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_SYNC_01}: @p ramfs_sync() shall return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_SYNC_01}
 *
 * @design
 * 1. Return @p{EOK}. @llrref{LLRQ_RAMFS_RAMFS_SYNC_01}
 *
 * @calls
 * None.
 */
static int32_t ramfs_sync(const jet_open_file_t* open)
{
    // All data are where they stay.
    (void) open;

    return EOK;
}

/**
 * @funcname ramfs_get_status
 *
 * @description
 * Tells what an open file is like (the function get_status of this file
 * system).
 *
 * @params
 * @table
 * @row{open, const jet_open_file_t *, [in] The open file.}
 * @row{status, jet_file_status_t *, [out] Kernel address at which the status is
 *   stored. Its id stays as it is.}
 * @endtable
 *
 * @return EOK.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fs, const jet_ramfs_t *, The state of the volume}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_GET_STATUS_01}: @p ramfs_get_status() shall store
 *   the status of the file at @p status and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_017}
 *   @traces_to{LLRQ_RAMFS_RAMFS_GET_STATUS_01}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_GET_STATUS_01}: @p ramfs_get_status() shall call
 *   @p tell_status() once with the place in the lower 32 bits of @p file of
 *   @p open and @p{status}, between one call of @p pok_preemption_disable() and
 *   one of @p{__pok_preemption_enable()}, and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_GET_STATUS_01}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}.
 *    @llrref{LLRQ_RAMFS_RAMFS_GET_STATUS_01}
 * 2. Call @p pok_preemption_disable(). @llrref{LLRQ_RAMFS_RAMFS_GET_STATUS_01}
 * 3. Call @p tell_status() with the arguments @p fs, @p{(uint32_t) open->file}
 *    and @p status. @llrref{LLRQ_RAMFS_RAMFS_GET_STATUS_01}
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_RAMFS_RAMFS_GET_STATUS_01}
 * 5. Return @p{EOK}. @llrref{LLRQ_RAMFS_RAMFS_GET_STATUS_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - tell_status()
 * - `__pok_preemption_enable()`
 */
static int32_t ramfs_get_status(const jet_open_file_t* open,
    jet_file_status_t* JET_KUSER status)
{
    const jet_ramfs_t* fs = open->volume->state;

    pok_preemption_disable();
    tell_status(fs, (uint32_t) open->file, status);
    __pok_preemption_enable();

    return EOK;
}

/**
 * @funcname next_name
 *
 * @description
 * Looks for a name in a directory, from a place in the table of the names on.
 * As in scan_names(), the names may change meanwhile.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{directory, uint32_t, [in] The place of the directory.}
 * @row{start, uint32_t, [in] The first place to look at; it may be any number.}
 * @endtable
 *
 * @return The place of the name, or a number that is not less than that of the
 *         places if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, A place}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_NEXT_NAME_01}: If a name of the directory is in a place
 *   from @p start on, @p next_name() shall return the first such place.
 *   @traced_from{SRQ_JET_FILE_026}
 *   @traces_to{LLRQ_RAMFS_NEXT_NAME_01}
 * - @hlrid{HLRQ_RAMFS_NEXT_NAME_02}: If there is none, @p next_name() shall
 *   return a number that no place has.
 *   @traced_from{SRQ_JET_FILE_026}
 *   @traces_to{LLRQ_RAMFS_NEXT_NAME_02}
 * - @hlrid{HLRQ_RAMFS_NEXT_NAME_03}: @p next_name() shall let other partitions
 *   run while it looks for the name.
 *   @traced_from{SRQ_JET_FILE_031}
 *   @traces_to{LLRQ_RAMFS_NEXT_NAME_03}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_NEXT_NAME_01}: If an element of @p names from @p start on
 *   has a @p file that is not @p{JET_RAMFS_NONE} and the @p directory
 *   @p{directory}, @p next_name() shall return the index of the first such
 *   element.
 *   @traced_from{HLRQ_RAMFS_NEXT_NAME_01}
 * - @llrid{LLRQ_RAMFS_NEXT_NAME_02}: If there is no such element,
 *   @p next_name() shall return the larger one of @p start and @p{nnames}.
 *   @traced_from{HLRQ_RAMFS_NEXT_NAME_02}
 * - @llrid{LLRQ_RAMFS_NEXT_NAME_03}: @p next_name() shall not call
 *   @p{pok_preemption_disable()}.
 *   @traced_from{HLRQ_RAMFS_NEXT_NAME_03}
 *
 * @design
 * 1. Set @p i to @p start. @llrref{LLRQ_RAMFS_NEXT_NAME_01},
 *    @llrref{LLRQ_RAMFS_NEXT_NAME_02}
 * 2. While @p i is less than @p{fs->nnames}, and @p{fs->names[i].file} is equal
 *    to @p{JET_RAMFS_NONE} or @p{fs->names[i].directory} is not equal to
 *    @p{directory}: @llrref{LLRQ_RAMFS_NEXT_NAME_01},
 *    @llrref{LLRQ_RAMFS_NEXT_NAME_02}, @llrref{LLRQ_RAMFS_NEXT_NAME_03}
 *    1. Increment @p i.
 * 3. Return @p i. @llrref{LLRQ_RAMFS_NEXT_NAME_01},
 *    @llrref{LLRQ_RAMFS_NEXT_NAME_02}
 *
 * @calls
 * None.
 */
static uint32_t next_name(const jet_ramfs_t* fs, uint32_t directory,
    uint32_t start)
{
    uint32_t i = start;

    while ((i < fs->nnames)
           && ((fs->names[i].file == JET_RAMFS_NONE)
               || (fs->names[i].directory != directory))) {
        i++;
    }

    return i;
}

/**
 * @funcname ramfs_read_directory
 *
 * @description
 * Gives the next name of an open directory (the function read_directory of this
 * file system).
 *
 * @params
 * @table
 * @row{open, const jet_open_file_t *, [in] The open file.}
 * @row{entry, jet_file_entry_t *, [in,out] The entry. Its next tells where to
 *   go on.}
 * @endtable
 *
 * @return EOK; ENOENT after the last name; ENOTDIR if it is a file.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fs, const jet_ramfs_t *, The state of the volume}
 * @row{next, const uint32_t, The place of the name}
 * @row{place, const uint32_t, The place of the directory}
 * @row{ret, int32_t, The result}
 * @row{version, const uint32_t, The state of the names}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_READ_DIRECTORY_01}: If the directory has a name
 *   that was not given since @p next of @p entry was 0,
 *   @p ramfs_read_directory() shall store it and the number of its file at
 *   @p{entry}, store there where to go on, and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_016, SRQ_JET_FILE_026}
 *   @traces_to{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01,
 *     LLRQ_RAMFS_RAMFS_READ_DIRECTORY_02}
 * - @hlrid{HLRQ_RAMFS_RAMFS_READ_DIRECTORY_02}: If all names were given,
 *   @p ramfs_read_directory() shall return @p{ENOENT}.
 *   @traced_from{SRQ_JET_FILE_026}
 *   @traces_to{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_03}
 * - @hlrid{HLRQ_RAMFS_RAMFS_READ_DIRECTORY_03}: If the open file is no
 *   directory, @p ramfs_read_directory() shall return @p{ENOTDIR}.
 *   @traced_from{SRQ_JET_FILE_026}
 *   @traces_to{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_04}
 * - @hlrid{HLRQ_RAMFS_RAMFS_READ_DIRECTORY_04}: If and only if the partition
 *   may change the volume, @p ramfs_read_directory() shall set the time of the
 *   last read of the directory to the calendar time of now.
 *   @traced_from{SRQ_JET_FILE_002, SRQ_JET_FILE_018}
 *   @traces_to{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_05}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01}: If @p next_name() returns a
 *   place less than @p nnames for the directory and @p next of @p{entry}, and
 *   @p version of the volume is the same as before this call,
 *   @p ramfs_read_directory() shall store the result of @p number_of() for
 *   @p file of the name, the name and the place plus 1 at @p{entry}, and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_READ_DIRECTORY_01}
 * - @llrid{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_02}: If @p version of the volume is
 *   not the same as before the call of @p{next_name()},
 *   @p ramfs_read_directory() shall call it again.
 *   @traced_from{HLRQ_RAMFS_RAMFS_READ_DIRECTORY_01}
 * - @llrid{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_03}: If @p version is the same and
 *   @p next_name() returns no place less than @p{nnames},
 *   @p ramfs_read_directory() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_READ_DIRECTORY_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_04}: If @p kind of the file is not
 *   @p{JET_FILE_DIRECTORY}, @p ramfs_read_directory() shall return @p{ENOTDIR}
 *   without calling @p{next_name()}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_READ_DIRECTORY_03}
 * - @llrid{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_05}: If and only if @p may_write of
 *   @p open is true, @p ramfs_read_directory() shall set @p accessed of the
 *   directory to the sum of @p jet_calendar_start() and @p jet_system_time().
 *   @traced_from{HLRQ_RAMFS_RAMFS_READ_DIRECTORY_04}
 *
 * @design
 * 1. Set @p fs to @p{open->volume->state}.
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01}
 * 2. Set @p place to @p{(uint32_t) open->file}.
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_04}
 * 3. Set @p ret to @p{EAGAIN}. @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01}
 * 4. If @p{fs->files[place].kind} is not equal to @p{JET_FILE_DIRECTORY}:
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_04}
 *    1. Return @p{ENOTDIR}.
 * 5. While @p ret is equal to @p{EAGAIN}:
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_02},
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_03},
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_05}
 *    1. Set @p version to @p{ACCESS_ONCE(fs->version)}.
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01},
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_02}
 *    2. Set @p next to @p{next_name(fs, place, entry->next)}.
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01},
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_02}
 *    3. Call @p pok_preemption_disable().
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01}
 *    4. If @p version is equal to @p{fs->version} and @p next is not less than
 *       @p{fs->nnames}: @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_02},
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_03}
 *       1. Set @p ret to @p{ENOENT}.
 *    5. Otherwise, if @p version is equal to @p{fs->version}:
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01},
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_02}
 *       1. Set @p{entry->file} to @p{number_of(fs, fs->names[next].file)}.
 *       2. Call @p memcpy() with the arguments @p{entry->name},
 *          @p{fs->names[next].name} and @p{sizeof(entry->name)}.
 *       3. Set @p{entry->next} to @p{next + 1U}.
 *       4. Set @p ret to @p{EOK}.
 *    6. If @p{open->may_write} is true:
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_05}
 *       1. Set @p{fs->files[place].accessed} to
 *          @p{jet_calendar_start() + jet_system_time()}.
 *    7. Call @p{__pok_preemption_enable()}.
 *       @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01}
 * 6. Return @p ret. @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_READ_DIRECTORY_03}
 *
 * @calls
 * - next_name()
 * - pok_preemption_disable()
 * - number_of()
 * - memcpy()
 * - jet_calendar_start()
 * - jet_system_time()
 * - `__pok_preemption_enable()`
 */
static int32_t ramfs_read_directory(const jet_open_file_t* open,
    jet_file_entry_t* entry)
{
    const jet_ramfs_t* fs = open->volume->state;
    const uint32_t place = (uint32_t) open->file;
    int32_t ret = EAGAIN;

    if (fs->files[place].kind != JET_FILE_DIRECTORY) {
        return ENOTDIR;
    }

    while (ret == EAGAIN) {
        const uint32_t version = ACCESS_ONCE(fs->version);
        const uint32_t next = next_name(fs, place, entry->next);

        pok_preemption_disable();
        if (version != fs->version) {
            // The names have changed meanwhile: it looks again.
        } else if (next >= fs->nnames) {
            ret = ENOENT;
        } else {
            entry->file = number_of(fs, fs->names[next].file);
            (void) memcpy(entry->name, fs->names[next].name,
                sizeof(entry->name));
            entry->next = next + 1U;
            ret = EOK;
        }
        // As in begin_read().
        if (open->may_write) {
            fs->files[place].accessed =
                jet_calendar_start() + jet_system_time();
        }
        __pok_preemption_enable();
    }

    return ret;
}

/**
 * @funcname ramfs_find
 *
 * @description
 * Tells what the file with a path is like (the function find of this file
 * system).
 *
 * @params
 * @table
 * @row{volume, const jet_volume_t *, [in] The volume.}
 * @row{path, const jet_path_t *, [in] The path.}
 * @row{status, jet_file_status_t *, [out] Kernel address at which the status is
 *   stored. Its id stays as it is.}
 * @endtable
 *
 * @return EOK; ENOENT if there is none; an error number of find_place() for a
 *         wrong path.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, jet_ramfs_found_t, What is there}
 * @row{fs, const jet_ramfs_t *, The state of the volume}
 * @row{place, jet_ramfs_place_t, Where the path leads to}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_FIND_01}: If the path leads to a file or a
 *   directory, @p ramfs_find() shall store its status at @p status and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_017, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_RAMFS_FIND_01}
 * - @hlrid{HLRQ_RAMFS_RAMFS_FIND_02}: If it does not, @p ramfs_find() shall
 *   return the error number for that.
 *   @traced_from{SRQ_JET_FILE_020, SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_RAMFS_FIND_02, LLRQ_RAMFS_RAMFS_FIND_03}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_FIND_01}: If @p find_place() and @p find_and_hold()
 *   return @p{EOK}, @p ramfs_find() shall call @p tell_status() once with the
 *   file, before it enables preemption again, and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_FIND_01}
 * - @llrid{LLRQ_RAMFS_RAMFS_FIND_02}: If @p find_place() does not return
 *   @p{EOK}, @p ramfs_find() shall return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_FIND_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_FIND_03}: If @p find_place() returns @p{EOK} and
 *   @p find_and_hold() does not, @p ramfs_find() shall enable preemption again
 *   and return the result of @p{find_and_hold()}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_FIND_02}
 *
 * @design
 * 1. Set @p fs to @p{volume->state}. @llrref{LLRQ_RAMFS_RAMFS_FIND_01}
 * 2. Call @p find_place() with the arguments @p fs, @p path and the address of
 *    @p place, and store the result in @p ret.
 *    @llrref{LLRQ_RAMFS_RAMFS_FIND_01}, @llrref{LLRQ_RAMFS_RAMFS_FIND_02}
 * 3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_FIND_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_FIND_03}
 *    1. Call @p find_and_hold() with the arguments @p fs and the addresses of
 *       @p place and @p found, and store the result in @p ret.
 *    2. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_FIND_01}
 *       1. Call @p tell_status() with the arguments @p fs, @p{found.file} and
 *          @p status.
 *    3. Call @p{__pok_preemption_enable()}.
 * 4. Return @p ret. @llrref{LLRQ_RAMFS_RAMFS_FIND_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_FIND_02}, @llrref{LLRQ_RAMFS_RAMFS_FIND_03}
 *
 * @calls
 * - find_place()
 * - find_and_hold()
 * - tell_status()
 * - `__pok_preemption_enable()`
 */
static int32_t ramfs_find(const jet_volume_t* volume, const jet_path_t* path,
    jet_file_status_t* JET_KUSER status)
{
    const jet_ramfs_t* fs = volume->state;
    jet_ramfs_place_t place;
    jet_ramfs_found_t found;
    int32_t ret = find_place(fs, path, &place);

    if (ret == EOK) {
        ret = find_and_hold(fs, &place, &found);
        if (ret == EOK) {
            tell_status(fs, found.file, status);
        }
        __pok_preemption_enable();
    }

    return ret;
}

/**
 * @funcname ramfs_make_directory
 *
 * @description
 * Creates a directory (the function make_directory of this file system).
 *
 * @params
 * @table
 * @row{volume, const jet_volume_t *, [in] The volume.}
 * @row{path, const jet_path_t *, [in] The path.}
 * @row{mode, uint32_t, [in] Its permission bits.}
 * @endtable
 *
 * @return EOK; EEXIST if the path is in use; EACCES or ENOSPC if it can not be
 *         created; an error number of find_place() for a wrong path.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, jet_ramfs_found_t, What is there}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{place, jet_ramfs_place_t, Where the path leads to}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01}: If the path leads to a free
 *   name in a directory, @p ramfs_make_directory() shall create an empty
 *   directory there, with the permission bits @p{mode}, and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_021}
 *   @traces_to{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01}
 * - @hlrid{HLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_02}: If there is something with this
 *   path, @p ramfs_make_directory() shall return @p{EEXIST}.
 *   @traced_from{SRQ_JET_FILE_021}
 *   @traces_to{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_02}
 * - @hlrid{HLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_03}: If the path can not be
 *   followed, or the directory can not be created, @p ramfs_make_directory()
 *   shall return the error number for that and create nothing.
 *   @traced_from{SRQ_JET_FILE_005, SRQ_JET_FILE_020, SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01,
 *     LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_03, LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01}: If @p find_place() returns
 *   @p{EOK} and @p find_and_hold() @p{ENOENT}, @p ramfs_make_directory() shall
 *   call @p create_file() once with the place, @p{JET_FILE_DIRECTORY} and
 *   @p{mode}, before it enables preemption again, and return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01,
 *     HLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_03}
 * - @llrid{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_02}: If @p find_place() and
 *   @p find_and_hold() return @p{EOK}, @p ramfs_make_directory() shall return
 *   @p{EEXIST}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_03}: If @p find_place() does not
 *   return @p{EOK}, @p ramfs_make_directory() shall return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_03}
 * - @llrid{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_04}: If @p find_and_hold() returns
 *   neither @p{EOK} nor @p{ENOENT}, @p ramfs_make_directory() shall return its
 *   result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_03}
 *
 * @design
 * 1. Set @p fs to @p{volume->state}.
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01}
 * 2. Call @p find_place() with the arguments @p fs, @p path and the address of
 *    @p place, and store the result in @p ret.
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_02},
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_03}
 * 3. If @p ret is equal to @p{EOK}:
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_02},
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_04}
 *    1. Call @p find_and_hold() with the arguments @p fs and the addresses of
 *       @p place and @p found, and store the result in @p ret.
 *    2. If @p ret is equal to @p{EOK}:
 *       @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_02}
 *       1. Set @p ret to @p{EEXIST}.
 *    3. Otherwise, if @p ret is equal to @p{ENOENT}:
 *       @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01}
 *       1. Call @p create_file() with the arguments @p fs, the address of
 *          @p place, @p{JET_FILE_DIRECTORY}, @p mode and the address of
 *          @p{found.file}, and store the result in @p ret.
 *    4. Call @p{__pok_preemption_enable()}.
 * 4. Return @p ret. @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_02},
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_03},
 *    @llrref{LLRQ_RAMFS_RAMFS_MAKE_DIRECTORY_04}
 *
 * @calls
 * - find_place()
 * - find_and_hold()
 * - create_file()
 * - `__pok_preemption_enable()`
 */
static int32_t ramfs_make_directory(const jet_volume_t* volume,
    const jet_path_t* path, uint32_t mode)
{
    jet_ramfs_t* fs = volume->state;
    jet_ramfs_place_t place;
    jet_ramfs_found_t found;
    int32_t ret = find_place(fs, path, &place);

    if (ret == EOK) {
        ret = find_and_hold(fs, &place, &found);
        if (ret == EOK) {
            ret = EEXIST;
        } else if (ret == ENOENT) {
            ret = create_file(fs, &place, JET_FILE_DIRECTORY, mode,
                &found.file);
        } else {
            // It can't be there.
        }
        __pok_preemption_enable();
    }

    return ret;
}

/**
 * @funcname find_two_places
 *
 * @description
 * Follows two paths up to their last names.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{from, const jet_path_t *, [in] The path of the file.}
 * @row{to, const jet_path_t *, [in] The new path.}
 * @row{places, jet_ramfs_place_t[2], [out] Where they lead to.}
 * @endtable
 *
 * @return EOK, or an error number of find_place() for one of them.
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
 * - @hlrid{HLRQ_RAMFS_FIND_TWO_PLACES_01}: If both paths can be followed,
 *   @p find_two_places() shall store where they lead to at @p places and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_024, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_FIND_TWO_PLACES_01}
 * - @hlrid{HLRQ_RAMFS_FIND_TWO_PLACES_02}: If one of them can not be followed,
 *   @p find_two_places() shall return the error number for it.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_RAMFS_FIND_TWO_PLACES_02, LLRQ_RAMFS_FIND_TWO_PLACES_03}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_FIND_TWO_PLACES_01}: If @p find_place() returns @p{EOK}
 *   for @p from and for @p{to}, @p find_two_places() shall return @p{EOK}, with
 *   the first place in @p{places[0]} and the second one in @p{places[1]}.
 *   @traced_from{HLRQ_RAMFS_FIND_TWO_PLACES_01}
 * - @llrid{LLRQ_RAMFS_FIND_TWO_PLACES_02}: If @p find_place() does not return
 *   @p{EOK} for @p{from}, @p find_two_places() shall return its result without
 *   calling it for @p{to}.
 *   @traced_from{HLRQ_RAMFS_FIND_TWO_PLACES_02}
 * - @llrid{LLRQ_RAMFS_FIND_TWO_PLACES_03}: If @p find_place() returns @p{EOK}
 *   for @p from and something else for @p{to}, @p find_two_places() shall
 *   return the result for @p{to}.
 *   @traced_from{HLRQ_RAMFS_FIND_TWO_PLACES_02}
 *
 * @design
 * 1. Call @p find_place() with the arguments @p fs, @p from and the address of
 *    @p{places[0]}, and store the result in @p ret.
 *    @llrref{LLRQ_RAMFS_FIND_TWO_PLACES_01},
 *    @llrref{LLRQ_RAMFS_FIND_TWO_PLACES_02}
 * 2. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_FIND_TWO_PLACES_01},
 *    @llrref{LLRQ_RAMFS_FIND_TWO_PLACES_03}
 *    1. Call @p find_place() with the arguments @p fs, @p to and the address of
 *       @p{places[1]}, and store the result in @p ret.
 * 3. Return @p ret. @llrref{LLRQ_RAMFS_FIND_TWO_PLACES_01},
 *    @llrref{LLRQ_RAMFS_FIND_TWO_PLACES_02},
 *    @llrref{LLRQ_RAMFS_FIND_TWO_PLACES_03}
 *
 * @calls
 * - find_place()
 */
static int32_t find_two_places(const jet_ramfs_t* fs, const jet_path_t* from,
    const jet_path_t* to, jet_ramfs_place_t places[2])
{
    int32_t ret = find_place(fs, from, &places[0]);

    if (ret == EOK) {
        ret = find_place(fs, to, &places[1]);
    }

    return ret;
}

/**
 * @funcname ramfs_link
 *
 * @description
 * Gives a file one more name (the function link of this file system).
 *
 * @params
 * @table
 * @row{volume, const jet_volume_t *, [in] The volume.}
 * @row{from, const jet_path_t *, [in] The path of the file.}
 * @row{to, const jet_path_t *, [in] The new path.}
 * @endtable
 *
 * @return EOK; ENOENT if there is no such file; EPERM for a directory; EEXIST
 *         if the new path is in use; EACCES or ENOSPC if the name can not be
 *         added; an error number of find_place() for a wrong path.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, jet_ramfs_found_t[2], What is there}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{places, jet_ramfs_place_t[2], Where the paths lead to}
 * @row{ret, int32_t, The result}
 * @row{second, int32_t, The result for the second path}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_LINK_01}: If @p from is the path of a file and
 *   @p to leads to a free name in a directory, @p ramfs_link() shall give the
 *   file this name, too, and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_024}
 *   @traces_to{LLRQ_RAMFS_RAMFS_LINK_01}
 * - @hlrid{HLRQ_RAMFS_RAMFS_LINK_02}: If @p from is the path of a directory,
 *   @p ramfs_link() shall return @p{EPERM}.
 *   @traced_from{SRQ_JET_FILE_024}
 *   @traces_to{LLRQ_RAMFS_RAMFS_LINK_02}
 * - @hlrid{HLRQ_RAMFS_RAMFS_LINK_03}: If there is something with the path
 *   @p{to}, @p ramfs_link() shall return @p{EEXIST}.
 *   @traced_from{SRQ_JET_FILE_024}
 *   @traces_to{LLRQ_RAMFS_RAMFS_LINK_03}
 * - @hlrid{HLRQ_RAMFS_RAMFS_LINK_04}: If one of the paths can not be followed,
 *   there is no file with the path @p{from}, or the name can not be added,
 *   @p ramfs_link() shall return the error number for that and change nothing.
 *   @traced_from{SRQ_JET_FILE_005, SRQ_JET_FILE_020, SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_RAMFS_LINK_01, LLRQ_RAMFS_RAMFS_LINK_04,
 *     LLRQ_RAMFS_RAMFS_LINK_05, LLRQ_RAMFS_RAMFS_LINK_06}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_LINK_01}: If @p find_two_places() returns @p{EOK},
 *   and @p find_two_and_hold() @p{EOK} for a file that is no directory and
 *   @p{ENOENT} for the second place, @p ramfs_link() shall call @p add_name()
 *   once with the second place and the file, before it enables preemption
 *   again, and return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_LINK_01, HLRQ_RAMFS_RAMFS_LINK_04}
 * - @llrid{LLRQ_RAMFS_RAMFS_LINK_02}: If @p find_two_and_hold() returns @p{EOK}
 *   for a file whose @p kind is @p{JET_FILE_DIRECTORY}, @p ramfs_link() shall
 *   return @p{EPERM}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_LINK_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_LINK_03}: If @p find_two_and_hold() returns @p{EOK}
 *   for a file that is no directory and for the second place, @p ramfs_link()
 *   shall return @p{EEXIST}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_LINK_03}
 * - @llrid{LLRQ_RAMFS_RAMFS_LINK_04}: If @p find_two_places() does not return
 *   @p{EOK}, @p ramfs_link() shall return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_LINK_04}
 * - @llrid{LLRQ_RAMFS_RAMFS_LINK_05}: If @p find_two_and_hold() does not return
 *   @p{EOK} for the first place, @p ramfs_link() shall return this result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_LINK_04}
 * - @llrid{LLRQ_RAMFS_RAMFS_LINK_06}: If @p find_two_and_hold() returns @p{EOK}
 *   for a file that is no directory, and neither @p{EOK} nor @p{ENOENT} for the
 *   second place, @p ramfs_link() shall return the result for the second place.
 *   @traced_from{HLRQ_RAMFS_RAMFS_LINK_04}
 *
 * @design
 * 1. Set @p fs to @p{volume->state}. @llrref{LLRQ_RAMFS_RAMFS_LINK_01}
 * 2. Set @p ret to @p{find_two_places(fs, from, to, places)}.
 *    @llrref{LLRQ_RAMFS_RAMFS_LINK_01}, @llrref{LLRQ_RAMFS_RAMFS_LINK_04}
 * 3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_LINK_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_LINK_02}, @llrref{LLRQ_RAMFS_RAMFS_LINK_03},
 *    @llrref{LLRQ_RAMFS_RAMFS_LINK_05}, @llrref{LLRQ_RAMFS_RAMFS_LINK_06}
 *    1. Call @p find_two_and_hold() with the arguments @p fs, @p places,
 *       @p found and the address of @p second, and store the result in @p ret.
 *    2. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_LINK_01},
 *       @llrref{LLRQ_RAMFS_RAMFS_LINK_02}, @llrref{LLRQ_RAMFS_RAMFS_LINK_03},
 *       @llrref{LLRQ_RAMFS_RAMFS_LINK_05}, @llrref{LLRQ_RAMFS_RAMFS_LINK_06}
 *       1. If @p{fs->files[found[0].file].kind} is equal to
 *          @p{JET_FILE_DIRECTORY}: @llrref{LLRQ_RAMFS_RAMFS_LINK_02}
 *          1. Set @p ret to @p{EPERM}.
 *       2. Otherwise, if @p second is equal to @p{EOK}:
 *          @llrref{LLRQ_RAMFS_RAMFS_LINK_03}
 *          1. Set @p ret to @p{EEXIST}.
 *       3. Otherwise, if @p second is equal to @p{ENOENT}:
 *          @llrref{LLRQ_RAMFS_RAMFS_LINK_01}
 *          1. Call @p add_name() with the arguments @p fs, the address of
 *             @p{places[1]} and @p{found[0].file}, and store the result in
 *             @p ret.
 *       4. Otherwise: @llrref{LLRQ_RAMFS_RAMFS_LINK_06}
 *          1. Set @p ret to @p second.
 *    3. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_RAMFS_LINK_01}
 * 4. Return @p ret. @llrref{LLRQ_RAMFS_RAMFS_LINK_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_LINK_02}, @llrref{LLRQ_RAMFS_RAMFS_LINK_03},
 *    @llrref{LLRQ_RAMFS_RAMFS_LINK_04}, @llrref{LLRQ_RAMFS_RAMFS_LINK_05},
 *    @llrref{LLRQ_RAMFS_RAMFS_LINK_06}
 *
 * @calls
 * - find_two_places()
 * - find_two_and_hold()
 * - add_name()
 * - `__pok_preemption_enable()`
 */
static int32_t ramfs_link(const jet_volume_t* volume, const jet_path_t* from,
    const jet_path_t* to)
{
    jet_ramfs_t* fs = volume->state;
    jet_ramfs_place_t places[2];
    jet_ramfs_found_t found[2];
    int32_t second;
    int32_t ret = find_two_places(fs, from, to, places);

    if (ret == EOK) {
        ret = find_two_and_hold(fs, places, found, &second);
        if (ret != EOK) {
            // There is no such file.
        } else if (fs->files[found[0].file].kind == JET_FILE_DIRECTORY) {
            ret = EPERM;
        } else if (second == EOK) {
            ret = EEXIST;
        } else if (second == ENOENT) {
            ret = add_name(fs, &places[1], found[0].file);
        } else {
            // It can't be there.
            ret = second;
        }
        __pok_preemption_enable();
    }

    return ret;
}

/*
	A directory that may not be changed has never a name in it: nothing
	changes the permissions of a file after its creation. So nobody has to
	look at those of the directory from which a name goes.
*/
/**
 * @funcname check_remove
 *
 * @description
 * Checks whether a name can be removed, alone or for another file that gets it.
 * Called with preemption disabled.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{found, const jet_ramfs_found_t *, [in] The name and its file, which is
 *   there.}
 * @row{is_directory, pok_bool_t, [in] Whether it has to be a directory.}
 * @endtable
 *
 * @return EOK; EBUSY for the root directory; ENOTDIR or EISDIR if it is not
 *         what it has to be; ENOTEMPTY for a directory with names in it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, const jet_ramfs_file_t *, The file}
 * @row{is_one, const pok_bool_t, Whether it is a directory}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_CHECK_REMOVE_01}: If the name is that of a file and
 *   @p is_directory is false, or that of an empty directory and @p is_directory
 *   is true, @p check_remove() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_022, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_CHECK_REMOVE_01}
 * - @hlrid{HLRQ_RAMFS_CHECK_REMOVE_02}: If it is the root directory,
 *   @p check_remove() shall return @p{EBUSY}.
 *   @traced_from{SRQ_JET_FILE_022, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_CHECK_REMOVE_02}
 * - @hlrid{HLRQ_RAMFS_CHECK_REMOVE_03}: If @p is_directory is true and it is a
 *   file, @p check_remove() shall return @p{ENOTDIR}.
 *   @traced_from{SRQ_JET_FILE_022, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_CHECK_REMOVE_03}
 * - @hlrid{HLRQ_RAMFS_CHECK_REMOVE_04}: If @p is_directory is false and it is a
 *   directory, @p check_remove() shall return @p{EISDIR}.
 *   @traced_from{SRQ_JET_FILE_022, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_CHECK_REMOVE_04}
 * - @hlrid{HLRQ_RAMFS_CHECK_REMOVE_05}: If it is a directory with names in it,
 *   @p check_remove() shall return @p{ENOTEMPTY}.
 *   @traced_from{SRQ_JET_FILE_022, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_CHECK_REMOVE_05}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_CHECK_REMOVE_01}: If @p name of @p found is not
 *   @p{JET_RAMFS_NONE}, and @p kind of the file is @p{JET_FILE_DIRECTORY}, its
 *   @p entries 0 and @p is_directory true, or @p kind is another one and
 *   @p is_directory false, @p check_remove() shall return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_CHECK_REMOVE_01}
 * - @llrid{LLRQ_RAMFS_CHECK_REMOVE_02}: If @p name of @p found is
 *   @p{JET_RAMFS_NONE}, @p check_remove() shall return @p{EBUSY}.
 *   @traced_from{HLRQ_RAMFS_CHECK_REMOVE_02}
 * - @llrid{LLRQ_RAMFS_CHECK_REMOVE_03}: If there is a name, @p is_directory is
 *   true and @p kind of the file is not @p{JET_FILE_DIRECTORY},
 *   @p check_remove() shall return @p{ENOTDIR}.
 *   @traced_from{HLRQ_RAMFS_CHECK_REMOVE_03}
 * - @llrid{LLRQ_RAMFS_CHECK_REMOVE_04}: If there is a name, @p is_directory is
 *   false and @p kind of the file is @p{JET_FILE_DIRECTORY}, @p check_remove()
 *   shall return @p{EISDIR}.
 *   @traced_from{HLRQ_RAMFS_CHECK_REMOVE_04}
 * - @llrid{LLRQ_RAMFS_CHECK_REMOVE_05}: If there is a name, @p is_directory is
 *   true, @p kind of the file is @p{JET_FILE_DIRECTORY} and its @p entries is
 *   not 0, @p check_remove() shall return @p{ENOTEMPTY}.
 *   @traced_from{HLRQ_RAMFS_CHECK_REMOVE_05}
 *
 * @design
 * 1. Set @p file to the address of @p{fs->files[found->file]}.
 *    @llrref{LLRQ_RAMFS_CHECK_REMOVE_01}, @llrref{LLRQ_RAMFS_CHECK_REMOVE_03},
 *    @llrref{LLRQ_RAMFS_CHECK_REMOVE_04}, @llrref{LLRQ_RAMFS_CHECK_REMOVE_05}
 * 2. Set @p is_one to whether @p{file->kind} is equal to
 *    @p{JET_FILE_DIRECTORY}. @llrref{LLRQ_RAMFS_CHECK_REMOVE_01},
 *    @llrref{LLRQ_RAMFS_CHECK_REMOVE_03}, @llrref{LLRQ_RAMFS_CHECK_REMOVE_04},
 *    @llrref{LLRQ_RAMFS_CHECK_REMOVE_05}
 * 3. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_CHECK_REMOVE_01}
 * 4. If @p{found->name} is equal to @p{JET_RAMFS_NONE}:
 *    @llrref{LLRQ_RAMFS_CHECK_REMOVE_02}
 *    1. Set @p ret to @p{EBUSY}.
 * 5. Otherwise, if @p is_directory is true and @p is_one is false:
 *    @llrref{LLRQ_RAMFS_CHECK_REMOVE_03}
 *    1. Set @p ret to @p{ENOTDIR}.
 * 6. Otherwise, if @p is_directory is false and @p is_one is true:
 *    @llrref{LLRQ_RAMFS_CHECK_REMOVE_04}
 *    1. Set @p ret to @p{EISDIR}.
 * 7. Otherwise, if @p is_directory is true and @p{file->entries} is not equal
 *    to @p{0U}: @llrref{LLRQ_RAMFS_CHECK_REMOVE_05}
 *    1. Set @p ret to @p{ENOTEMPTY}.
 * 8. Return @p ret. @llrref{LLRQ_RAMFS_CHECK_REMOVE_01},
 *    @llrref{LLRQ_RAMFS_CHECK_REMOVE_02}, @llrref{LLRQ_RAMFS_CHECK_REMOVE_03},
 *    @llrref{LLRQ_RAMFS_CHECK_REMOVE_04}, @llrref{LLRQ_RAMFS_CHECK_REMOVE_05}
 *
 * @calls
 * None.
 */
static int32_t check_remove(const jet_ramfs_t* fs,
    const jet_ramfs_found_t* found, pok_bool_t is_directory)
{
    const jet_ramfs_file_t* file = &fs->files[found->file];
    const pok_bool_t is_one = file->kind == JET_FILE_DIRECTORY;
    int32_t ret = EOK;

    if (found->name == JET_RAMFS_NONE) {
        // The root directory.
        ret = EBUSY;
    } else if (is_directory && !is_one) {
        ret = ENOTDIR;
    } else if (!is_directory && is_one) {
        ret = EISDIR;
    } else if (is_directory && (file->entries != 0U)) {
        ret = ENOTEMPTY;
    } else {
        // It can go.
    }

    return ret;
}

/**
 * @funcname ramfs_remove
 *
 * @description
 * Removes a name of a file, or an empty directory (the function remove of this
 * file system).
 *
 * @params
 * @table
 * @row{volume, const jet_volume_t *, [in] The volume.}
 * @row{path, const jet_path_t *, [in] The path.}
 * @row{is_directory, pok_bool_t, [in] Whether it has to be a directory.}
 * @endtable
 *
 * @return EOK; ENOENT if there is no such name; EBUSY, ENOTDIR, EISDIR or
 *         ENOTEMPTY if it can not be removed; an error number of find_place()
 *         for a wrong path.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, jet_ramfs_found_t, What is there}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{place, jet_ramfs_place_t, Where the path leads to}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_REMOVE_01}: If the path leads to a file and
 *   @p is_directory is false, or to an empty directory and @p is_directory is
 *   true, @p ramfs_remove() shall remove its name and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_022, SRQ_JET_FILE_023}
 *   @traces_to{LLRQ_RAMFS_RAMFS_REMOVE_01}
 * - @hlrid{HLRQ_RAMFS_RAMFS_REMOVE_02}: If the path can not be followed, or
 *   what is there can not be removed, @p ramfs_remove() shall return the error
 *   number for that and remove nothing.
 *   @traced_from{SRQ_JET_FILE_020, SRQ_JET_FILE_022, SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_RAMFS_REMOVE_02, LLRQ_RAMFS_RAMFS_REMOVE_03,
 *     LLRQ_RAMFS_RAMFS_REMOVE_04}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_REMOVE_01}: If @p{find_place()}, @p find_and_hold()
 *   and @p check_remove() return @p{EOK}, @p ramfs_remove() shall call
 *   @p remove_name() once with the name, before it enables preemption again,
 *   and return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_REMOVE_01}
 * - @llrid{LLRQ_RAMFS_RAMFS_REMOVE_02}: If @p find_place() does not return
 *   @p{EOK}, @p ramfs_remove() shall return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_REMOVE_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_REMOVE_03}: If @p find_and_hold() does not return
 *   @p{EOK}, @p ramfs_remove() shall return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_REMOVE_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_REMOVE_04}: If @p check_remove() does not return
 *   @p{EOK}, @p ramfs_remove() shall return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_REMOVE_02}
 *
 * @design
 * 1. Set @p fs to @p{volume->state}. @llrref{LLRQ_RAMFS_RAMFS_REMOVE_01}
 * 2. Call @p find_place() with the arguments @p fs, @p path and the address of
 *    @p place, and store the result in @p ret.
 *    @llrref{LLRQ_RAMFS_RAMFS_REMOVE_01}, @llrref{LLRQ_RAMFS_RAMFS_REMOVE_02}
 * 3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_REMOVE_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_REMOVE_03}, @llrref{LLRQ_RAMFS_RAMFS_REMOVE_04}
 *    1. Call @p find_and_hold() with the arguments @p fs and the addresses of
 *       @p place and @p found, and store the result in @p ret.
 *       @llrref{LLRQ_RAMFS_RAMFS_REMOVE_01},
 *       @llrref{LLRQ_RAMFS_RAMFS_REMOVE_03}
 *    2. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_REMOVE_01},
 *       @llrref{LLRQ_RAMFS_RAMFS_REMOVE_04}
 *       1. Call @p check_remove() with the arguments @p fs, the address of
 *          @p found and @p is_directory, and store the result in @p ret.
 *    3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_REMOVE_01}
 *       1. Call @p remove_name() with the arguments @p fs and @p{found.name}.
 *    4. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_RAMFS_REMOVE_01}
 * 4. Return @p ret. @llrref{LLRQ_RAMFS_RAMFS_REMOVE_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_REMOVE_02}, @llrref{LLRQ_RAMFS_RAMFS_REMOVE_03},
 *    @llrref{LLRQ_RAMFS_RAMFS_REMOVE_04}
 *
 * @calls
 * - find_place()
 * - find_and_hold()
 * - check_remove()
 * - remove_name()
 * - `__pok_preemption_enable()`
 */
static int32_t ramfs_remove(const jet_volume_t* volume, const jet_path_t* path,
    pok_bool_t is_directory)
{
    jet_ramfs_t* fs = volume->state;
    jet_ramfs_place_t place;
    jet_ramfs_found_t found;
    int32_t ret = find_place(fs, path, &place);

    if (ret == EOK) {
        ret = find_and_hold(fs, &place, &found);
        if (ret == EOK) {
            ret = check_remove(fs, &found, is_directory);
        }
        if (ret == EOK) {
            remove_name(fs, found.name);
        }
        __pok_preemption_enable();
    }

    return ret;
}

/**
 * @funcname is_inside
 *
 * @description
 * Whether a directory is another one, or lies in it. Called with preemption
 * disabled.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{directory, uint32_t, [in] The place of the directory.}
 * @row{other, uint32_t, [in] The place of the other one, which is not the root
 *   directory.}
 * @endtable
 *
 * @return TRUE or FALSE.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{place, uint32_t, The place of a directory on the way to the root
 *   directory}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_IS_INSIDE_01}: If @p directory is @p{other}, or the way
 *   from it to the root directory leads through @p{other}, @p is_inside() shall
 *   return @p{TRUE}.
 *   @traced_from{SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_IS_INSIDE_01}
 * - @hlrid{HLRQ_RAMFS_IS_INSIDE_02}: If it does not, @p is_inside() shall
 *   return @p{FALSE}.
 *   @traced_from{SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_IS_INSIDE_02}
 * - @hlrid{HLRQ_RAMFS_IS_INSIDE_03}: @p is_inside() shall look at each
 *   directory on this way once, and at no other one.
 *   @traced_from{SRQ_JET_FILE_031}
 *   @traces_to{LLRQ_RAMFS_IS_INSIDE_01, LLRQ_RAMFS_IS_INSIDE_02}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_IS_INSIDE_01}: If @p directory or one of the directories
 *   that follow each other by @p parent of @p{files} from there on, up to
 *   @p{JET_RAMFS_ROOT}, is @p{other}, @p is_inside() shall return @p{TRUE} as
 *   soon as it finds this one.
 *   @traced_from{HLRQ_RAMFS_IS_INSIDE_01, HLRQ_RAMFS_IS_INSIDE_03}
 * - @llrid{LLRQ_RAMFS_IS_INSIDE_02}: If none of them is @p{other},
 *   @p is_inside() shall return @p{FALSE} after the last one.
 *   @traced_from{HLRQ_RAMFS_IS_INSIDE_02, HLRQ_RAMFS_IS_INSIDE_03}
 *
 * @design
 * 1. Set @p place to @p directory. @llrref{LLRQ_RAMFS_IS_INSIDE_01},
 *    @llrref{LLRQ_RAMFS_IS_INSIDE_02}
 * 2. While @p place is not equal to @p other and not equal to
 *    @p{JET_RAMFS_ROOT}: @llrref{LLRQ_RAMFS_IS_INSIDE_01},
 *    @llrref{LLRQ_RAMFS_IS_INSIDE_02}
 *    1. Set @p place to @p{fs->files[place].parent}.
 * 3. Return whether @p place is equal to @p other.
 *    @llrref{LLRQ_RAMFS_IS_INSIDE_01}, @llrref{LLRQ_RAMFS_IS_INSIDE_02}
 *
 * @calls
 * None.
 */
static pok_bool_t is_inside(const jet_ramfs_t* fs, uint32_t directory,
    uint32_t other)
{
    uint32_t place = directory;

    while ((place != other) && (place != JET_RAMFS_ROOT)) {
        place = fs->files[place].parent;
    }

    return place == other;
}

/**
 * @funcname check_rename
 *
 * @description
 * Checks whether a file or a directory can get another path. Called with
 * preemption disabled.
 *
 * @params
 * @table
 * @row{fs, const jet_ramfs_t *, [in] The volume.}
 * @row{found, const jet_ramfs_found_t[2], [in] What is at the old path and at
 *   the new one.}
 * @row{directory, uint32_t, [in] The place of the directory of the new path.}
 * @endtable
 *
 * @return EOK; EBUSY for the root directory; EACCES if the permissions of the
 *         new directory do not allow it; EINVAL if a directory would get into
 *         itself; ENOTDIR, EISDIR or ENOTEMPTY if what is at the new path can
 *         not go.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{is_directory, const pok_bool_t, Whether a directory gets another path}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_CHECK_RENAME_01}: If the file or the directory can get
 *   the new path, which is free or can become free, @p check_rename() shall
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_CHECK_RENAME_01, LLRQ_RAMFS_CHECK_RENAME_05}
 * - @hlrid{HLRQ_RAMFS_CHECK_RENAME_02}: If the root directory is to get another
 *   path, @p check_rename() shall return @p{EBUSY}.
 *   @traced_from{SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_CHECK_RENAME_02}
 * - @hlrid{HLRQ_RAMFS_CHECK_RENAME_03}: If the directory of the new path may
 *   not be changed, @p check_rename() shall return @p{EACCES}.
 *   @traced_from{SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_CHECK_RENAME_03}
 * - @hlrid{HLRQ_RAMFS_CHECK_RENAME_04}: If a directory is to get a path in
 *   itself, @p check_rename() shall return @p{EINVAL}.
 *   @traced_from{SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_CHECK_RENAME_04}
 * - @hlrid{HLRQ_RAMFS_CHECK_RENAME_05}: If what has the new path can not go,
 *   @p check_rename() shall return the error number of @p{check_remove()}.
 *   @traced_from{SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_CHECK_RENAME_05}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_CHECK_RENAME_01}: If @p file of @p{found[1]} is
 *   @p{JET_RAMFS_NONE}, and no condition of the next three requirements is met,
 *   @p check_rename() shall return @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_CHECK_RENAME_01}
 * - @llrid{LLRQ_RAMFS_CHECK_RENAME_02}: If @p name of @p{found[0]} is
 *   @p{JET_RAMFS_NONE}, @p check_rename() shall return @p{EBUSY}.
 *   @traced_from{HLRQ_RAMFS_CHECK_RENAME_02}
 * - @llrid{LLRQ_RAMFS_CHECK_RENAME_03}: If there is an old name and
 *   @p may_change() returns false for the directory, @p check_rename() shall
 *   return @p{EACCES}.
 *   @traced_from{HLRQ_RAMFS_CHECK_RENAME_03}
 * - @llrid{LLRQ_RAMFS_CHECK_RENAME_04}: If there is an old name, the directory
 *   may be changed, @p kind of the file with the old path is
 *   @p{JET_FILE_DIRECTORY} and @p is_inside() returns true for @p directory and
 *   this file, @p check_rename() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_RAMFS_CHECK_RENAME_04}
 * - @llrid{LLRQ_RAMFS_CHECK_RENAME_05}: If @p file of @p{found[1]} is not
 *   @p{JET_RAMFS_NONE}, and no condition of these three requirements is met,
 *   @p check_rename() shall return the result of @p check_remove() for
 *   @p{found[1]} and whether the file with the old path is a directory.
 *   @traced_from{HLRQ_RAMFS_CHECK_RENAME_01, HLRQ_RAMFS_CHECK_RENAME_05}
 *
 * @design
 * 1. Set @p is_directory to whether @p{fs->files[found[0].file].kind} is equal
 *    to @p{JET_FILE_DIRECTORY}. @llrref{LLRQ_RAMFS_CHECK_RENAME_04},
 *    @llrref{LLRQ_RAMFS_CHECK_RENAME_05}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_RAMFS_CHECK_RENAME_01}
 * 3. If @p{found[0].name} is equal to @p{JET_RAMFS_NONE}:
 *    @llrref{LLRQ_RAMFS_CHECK_RENAME_02}
 *    1. Set @p ret to @p{EBUSY}.
 * 4. Otherwise, if @p{may_change(&fs->files[directory])} is false:
 *    @llrref{LLRQ_RAMFS_CHECK_RENAME_03}
 *    1. Set @p ret to @p{EACCES}.
 * 5. Otherwise, if @p is_directory is true and
 *    @p{is_inside(fs, directory, found[0].file)} is true:
 *    @llrref{LLRQ_RAMFS_CHECK_RENAME_04}
 *    1. Set @p ret to @p{EINVAL}.
 * 6. Otherwise, if @p{found[1].file} is not equal to @p{JET_RAMFS_NONE}:
 *    @llrref{LLRQ_RAMFS_CHECK_RENAME_05}
 *    1. Call @p check_remove() with the arguments @p fs, the address of
 *       @p{found[1]} and @p is_directory, and store the result in @p ret.
 * 7. Return @p ret. @llrref{LLRQ_RAMFS_CHECK_RENAME_01},
 *    @llrref{LLRQ_RAMFS_CHECK_RENAME_02}, @llrref{LLRQ_RAMFS_CHECK_RENAME_03},
 *    @llrref{LLRQ_RAMFS_CHECK_RENAME_04}, @llrref{LLRQ_RAMFS_CHECK_RENAME_05}
 *
 * @calls
 * - may_change()
 * - is_inside()
 * - check_remove()
 */
static int32_t check_rename(const jet_ramfs_t* fs,
    const jet_ramfs_found_t found[2], uint32_t directory)
{
    const pok_bool_t is_directory =
        fs->files[found[0].file].kind == JET_FILE_DIRECTORY;
    int32_t ret = EOK;

    if (found[0].name == JET_RAMFS_NONE) {
        // The root directory.
        ret = EBUSY;
    } else if (!may_change(&fs->files[directory])) {
        ret = EACCES;
    } else if (is_directory && is_inside(fs, directory, found[0].file)) {
        ret = EINVAL;
    } else if (found[1].file != JET_RAMFS_NONE) {
        ret = check_remove(fs, &found[1], is_directory);
    } else {
        // The name is free.
    }

    return ret;
}

/**
 * @funcname move_name
 *
 * @description
 * Gives a file or a directory another path, after check_rename(). Called with
 * preemption disabled.
 *
 * @params
 * @table
 * @row{fs, jet_ramfs_t *, [in,out] The volume.}
 * @row{found, const jet_ramfs_found_t[2], [in] What is at the old path and at
 *   the new one.}
 * @row{place, const jet_ramfs_place_t *, [in] The new path.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{file, jet_ramfs_file_t *, The file or the directory}
 * @row{name, jet_ramfs_name_t *, Its name}
 * @row{to, const uint32_t, The place of the directory of the new path}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_MOVE_NAME_01}: @p move_name() shall give the file the new
 *   path instead of the old one, in one step, and note the change of both
 *   directories and of the file.
 *   @traced_from{SRQ_JET_FILE_018, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_MOVE_NAME_01, LLRQ_RAMFS_MOVE_NAME_02}
 * - @hlrid{HLRQ_RAMFS_MOVE_NAME_02}: If something has the new path,
 *   @p move_name() shall remove its name in the same step.
 *   @traced_from{SRQ_JET_FILE_023, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_MOVE_NAME_03}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_MOVE_NAME_01}: @p move_name() shall set @p directory and
 *   @p name of the element @p name of @p{found[0]} of @p names to those of
 *   @p{place}, @p parent of the file to this directory, and add 1 to @p version
 *   of the volume.
 *   @traced_from{HLRQ_RAMFS_MOVE_NAME_01}
 * - @llrid{LLRQ_RAMFS_MOVE_NAME_02}: @p move_name() shall subtract 1 from
 *   @p entries of the old directory, add 1 to that of the new one, call
 *   @p note_change() once with each of them, and set @p changed of the file to
 *   that of the new directory.
 *   @traced_from{HLRQ_RAMFS_MOVE_NAME_01}
 * - @llrid{LLRQ_RAMFS_MOVE_NAME_03}: If and only if @p name of @p{found[1]} is
 *   not @p{JET_RAMFS_NONE}, @p move_name() shall first call @p remove_name()
 *   once with it.
 *   @traced_from{HLRQ_RAMFS_MOVE_NAME_02}
 *
 * @design
 * 1. Set @p to to @p{(uint32_t) place->directory}.
 *    @llrref{LLRQ_RAMFS_MOVE_NAME_01}, @llrref{LLRQ_RAMFS_MOVE_NAME_02}
 * 2. Set @p name to the address of @p{fs->names[found[0].name]}.
 *    @llrref{LLRQ_RAMFS_MOVE_NAME_01}
 * 3. Set @p file to the address of @p{fs->files[found[0].file]}.
 *    @llrref{LLRQ_RAMFS_MOVE_NAME_01}, @llrref{LLRQ_RAMFS_MOVE_NAME_02}
 * 4. If @p{found[1].name} is not equal to @p{JET_RAMFS_NONE}:
 *    @llrref{LLRQ_RAMFS_MOVE_NAME_03}
 *    1. Call @p remove_name() with the arguments @p fs and @p{found[1].name}.
 * 5. Decrement @p{fs->files[name->directory].entries}.
 *    @llrref{LLRQ_RAMFS_MOVE_NAME_02}
 * 6. Call @p note_change() with the address of @p{fs->files[name->directory]}.
 *    @llrref{LLRQ_RAMFS_MOVE_NAME_02}
 * 7. Increment @p{fs->files[to].entries}. @llrref{LLRQ_RAMFS_MOVE_NAME_02}
 * 8. Call @p note_change() with the address of @p{fs->files[to]}.
 *    @llrref{LLRQ_RAMFS_MOVE_NAME_02}
 * 9. Set @p{name->directory} to @p to. @llrref{LLRQ_RAMFS_MOVE_NAME_01}
 * 10. Call @p memcpy() with the arguments @p{name->name}, @p{place->name} and
 *     @p{sizeof(name->name)}. @llrref{LLRQ_RAMFS_MOVE_NAME_01}
 * 11. Increment @p{fs->version}. @llrref{LLRQ_RAMFS_MOVE_NAME_01}
 * 12. Set @p{file->parent} to @p to. @llrref{LLRQ_RAMFS_MOVE_NAME_01}
 * 13. Set @p{file->changed} to @p{fs->files[to].changed}.
 *     @llrref{LLRQ_RAMFS_MOVE_NAME_02}
 *
 * @calls
 * - remove_name()
 * - note_change()
 * - memcpy()
 */
static void move_name(jet_ramfs_t* fs, const jet_ramfs_found_t found[2],
    const jet_ramfs_place_t* place)
{
    const uint32_t to = (uint32_t) place->directory;
    jet_ramfs_name_t* name = &fs->names[found[0].name];
    jet_ramfs_file_t* file = &fs->files[found[0].file];

    if (found[1].name != JET_RAMFS_NONE) {
        remove_name(fs, found[1].name);
    }
    fs->files[name->directory].entries--;
    note_change(&fs->files[name->directory]);
    fs->files[to].entries++;
    note_change(&fs->files[to]);
    name->directory = to;
    (void) memcpy(name->name, place->name, sizeof(name->name));
    fs->version++;
    file->parent = to;
    file->changed = fs->files[to].changed;
}

/**
 * @funcname ramfs_rename
 *
 * @description
 * Gives a file or a directory another path (the function rename of this file
 * system). What has this path already goes in the same step, so that there is
 * always something with the path.
 *
 * @params
 * @table
 * @row{volume, const jet_volume_t *, [in] The volume.}
 * @row{from, const jet_path_t *, [in] The path of the file.}
 * @row{to, const jet_path_t *, [in] The new path.}
 * @endtable
 *
 * @return EOK; ENOENT if there is nothing with the old path; an error number of
 *         check_rename() if it can not get the new one; an error number of
 *         find_place() for a wrong path.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, jet_ramfs_found_t[2], What is there}
 * @row{fs, jet_ramfs_t *, The state of the volume}
 * @row{places, jet_ramfs_place_t[2], Where the paths lead to}
 * @row{ret, int32_t, The result}
 * @row{second, int32_t, The result for the second path}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_RAMFS_RAMFS_RENAME_01}: If there is a file or a directory with
 *   the path @p{from}, and it can get the path @p{to}, @p ramfs_rename() shall
 *   give it this path instead and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_RAMFS_RENAME_01}
 * - @hlrid{HLRQ_RAMFS_RAMFS_RENAME_02}: If both paths are names of the same
 *   file, @p ramfs_rename() shall return @p{EOK} and change nothing.
 *   @traced_from{SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_RAMFS_RAMFS_RENAME_02}
 * - @hlrid{HLRQ_RAMFS_RAMFS_RENAME_03}: If one of the paths can not be
 *   followed, there is nothing with the path @p{from}, or it can not get the
 *   path @p{to}, @p ramfs_rename() shall return the error number for that and
 *   change nothing.
 *   @traced_from{SRQ_JET_FILE_020, SRQ_JET_FILE_025, SRQ_JET_FILE_027}
 *   @traces_to{LLRQ_RAMFS_RAMFS_RENAME_03, LLRQ_RAMFS_RAMFS_RENAME_04,
 *     LLRQ_RAMFS_RAMFS_RENAME_05, LLRQ_RAMFS_RAMFS_RENAME_06}
 *
 * @llr
 * - @llrid{LLRQ_RAMFS_RAMFS_RENAME_01}: If @p find_two_places() returns
 *   @p{EOK}, @p find_two_and_hold() returns @p{EOK} for the first place and
 *   @p{EOK} or @p{ENOENT} for the second one, it finds different files there,
 *   and @p check_rename() returns @p{EOK}, @p ramfs_rename() shall call
 *   @p move_name() once, before it enables preemption again, and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_RENAME_01}
 * - @llrid{LLRQ_RAMFS_RAMFS_RENAME_02}: If @p find_two_and_hold() finds the
 *   same file at both places, @p ramfs_rename() shall return @p{EOK} without
 *   calling @p{check_rename()}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_RENAME_02}
 * - @llrid{LLRQ_RAMFS_RAMFS_RENAME_03}: If @p find_two_places() does not return
 *   @p{EOK}, @p ramfs_rename() shall return its result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_RENAME_03}
 * - @llrid{LLRQ_RAMFS_RAMFS_RENAME_04}: If @p find_two_and_hold() does not
 *   return @p{EOK} for the first place, @p ramfs_rename() shall return this
 *   result.
 *   @traced_from{HLRQ_RAMFS_RAMFS_RENAME_03}
 * - @llrid{LLRQ_RAMFS_RAMFS_RENAME_05}: If @p find_two_and_hold() returns
 *   @p{EOK} for the first place and neither @p{EOK} nor @p{ENOENT} for the
 *   second one, @p ramfs_rename() shall return the result for the second one.
 *   @traced_from{HLRQ_RAMFS_RAMFS_RENAME_03}
 * - @llrid{LLRQ_RAMFS_RAMFS_RENAME_06}: If @p check_rename() does not return
 *   @p{EOK}, @p ramfs_rename() shall return its result without calling
 *   @p{move_name()}.
 *   @traced_from{HLRQ_RAMFS_RAMFS_RENAME_03}
 *
 * @design
 * 1. Set @p fs to @p{volume->state}. @llrref{LLRQ_RAMFS_RAMFS_RENAME_01}
 * 2. Set @p ret to @p{find_two_places(fs, from, to, places)}.
 *    @llrref{LLRQ_RAMFS_RAMFS_RENAME_01}, @llrref{LLRQ_RAMFS_RAMFS_RENAME_03}
 * 3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_RENAME_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_RENAME_02}, @llrref{LLRQ_RAMFS_RAMFS_RENAME_04},
 *    @llrref{LLRQ_RAMFS_RAMFS_RENAME_05}, @llrref{LLRQ_RAMFS_RAMFS_RENAME_06}
 *    1. Call @p find_two_and_hold() with the arguments @p fs, @p places,
 *       @p found and the address of @p second, and store the result in @p ret.
 *       @llrref{LLRQ_RAMFS_RAMFS_RENAME_01},
 *       @llrref{LLRQ_RAMFS_RAMFS_RENAME_04}
 *    2. If @p ret is equal to @p{EOK}: @llrref{LLRQ_RAMFS_RAMFS_RENAME_01},
 *       @llrref{LLRQ_RAMFS_RAMFS_RENAME_02},
 *       @llrref{LLRQ_RAMFS_RAMFS_RENAME_04},
 *       @llrref{LLRQ_RAMFS_RAMFS_RENAME_05},
 *       @llrref{LLRQ_RAMFS_RAMFS_RENAME_06}
 *       1. If @p second is neither equal to @p{EOK} nor to @p{ENOENT}:
 *          @llrref{LLRQ_RAMFS_RAMFS_RENAME_05}
 *          1. Set @p ret to @p second.
 *       2. Otherwise, if @p{found[0].file} is not equal to @p{found[1].file}:
 *          @llrref{LLRQ_RAMFS_RAMFS_RENAME_01},
 *          @llrref{LLRQ_RAMFS_RAMFS_RENAME_02},
 *          @llrref{LLRQ_RAMFS_RAMFS_RENAME_06}
 *          1. Set @p ret to
 *             @p{check_rename(fs, found, (uint32_t) places[1].directory)}.
 *             @llrref{LLRQ_RAMFS_RAMFS_RENAME_01},
 *             @llrref{LLRQ_RAMFS_RAMFS_RENAME_06}
 *          2. If @p ret is equal to @p{EOK}:
 *             @llrref{LLRQ_RAMFS_RAMFS_RENAME_01},
 *             @llrref{LLRQ_RAMFS_RAMFS_RENAME_06}
 *             1. Call @p move_name() with the arguments @p fs, @p found and the
 *                address of @p{places[1]}.
 *    3. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_RAMFS_RAMFS_RENAME_01}
 * 4. Return @p ret. @llrref{LLRQ_RAMFS_RAMFS_RENAME_01},
 *    @llrref{LLRQ_RAMFS_RAMFS_RENAME_02}, @llrref{LLRQ_RAMFS_RAMFS_RENAME_03},
 *    @llrref{LLRQ_RAMFS_RAMFS_RENAME_04}, @llrref{LLRQ_RAMFS_RAMFS_RENAME_05},
 *    @llrref{LLRQ_RAMFS_RAMFS_RENAME_06}
 *
 * @calls
 * - find_two_places()
 * - find_two_and_hold()
 * - check_rename()
 * - move_name()
 * - `__pok_preemption_enable()`
 */
static int32_t ramfs_rename(const jet_volume_t* volume, const jet_path_t* from,
    const jet_path_t* to)
{
    jet_ramfs_t* fs = volume->state;
    jet_ramfs_place_t places[2];
    jet_ramfs_found_t found[2];
    int32_t second;
    int32_t ret = find_two_places(fs, from, to, places);

    if (ret == EOK) {
        ret = find_two_and_hold(fs, places, found, &second);
        if (ret != EOK) {
            // There is no such file.
        } else if ((second != EOK) && (second != ENOENT)) {
            // It can't be there.
            ret = second;
        } else if (found[0].file == found[1].file) {
            // Two names of the same file stay as they are.
        } else {
            ret = check_rename(fs, found, (uint32_t) places[1].directory);
            if (ret == EOK) {
                move_name(fs, found, &places[1]);
            }
        }
        __pok_preemption_enable();
    }

    return ret;
}

// The functions of this file system.
const jet_file_system_t jet_ramfs = {
    .start = &ramfs_start,
    .open = &ramfs_open,
    .close = &ramfs_close,
    .read = &ramfs_read,
    .write = &ramfs_write,
    .resize = &ramfs_resize,
    .sync = &ramfs_sync,
    .get_status = &ramfs_get_status,
    .read_directory = &ramfs_read_directory,
    .find = &ramfs_find,
    .make_directory = &ramfs_make_directory,
    .link = &ramfs_link,
    .remove = &ramfs_remove,
    .rename = &ramfs_rename
};
