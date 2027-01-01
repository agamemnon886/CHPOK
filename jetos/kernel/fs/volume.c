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
	The files of the partitions: the part of the kernel that is the same for
	all file systems. It has the system calls for files. Each of them checks
	the addresses that it gets, what the configuration allows the partition
	(<Volumes>) and whether the file is open, and then calls the function of
	the file system of the volume (<fs/volume.h>).
*/

/**
 * @file
 * The files of the partitions, for all file systems.
 */

#include <errno.h>
#include <libc.h>
#include <types.h>
#include <core/partition_arinc.h>
#include <core/sched.h>
#include <core/uaccess.h>
#include <fs/volume.h>

/**
 * @funcname find_use
 *
 * @description
 * Gives one of the volumes that the configuration gives the current partition.
 *
 * @params
 * @table
 * @row{volume, uint32_t, [in] Its number in the partition; it may be any
 *   number.}
 * @endtable
 *
 * @return The volume, or NULL if the partition has none with this number.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{use, const jet_volume_use_t *, The volume that is found}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_FIND_USE_01}: If @p volume is the number of a volume
 *   that the configuration gives the current partition, @p find_use() shall
 *   return the address of its entry.
 *   @traced_from{SRQ_JET_FILE_001}
 *   @traces_to{LLRQ_VOLUME_FIND_USE_01}
 * - @hlrid{HLRQ_VOLUME_FIND_USE_02}: If it is not, @p find_use() shall return
 *   NULL.
 *   @traced_from{SRQ_JET_FILE_001}
 *   @traces_to{LLRQ_VOLUME_FIND_USE_02}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_FIND_USE_01}: If @p volume is less than @p nvolumes of
 *   the current partition, @p find_use() shall return the address of the
 *   element @p volume of its @p{volumes}.
 *   @traced_from{HLRQ_VOLUME_FIND_USE_01}
 * - @llrid{LLRQ_VOLUME_FIND_USE_02}: If @p volume is not less than
 *   @p{nvolumes}, @p find_use() shall return NULL.
 *   @traced_from{HLRQ_VOLUME_FIND_USE_02}
 *
 * @design
 * 1. Set @p use to @p NULL. @llrref{LLRQ_VOLUME_FIND_USE_02}
 * 2. If @p volume is less than @p{current_partition_arinc->nvolumes}:
 *    @llrref{LLRQ_VOLUME_FIND_USE_01}
 *    1. Set @p use to the address of
 *       @p{current_partition_arinc->volumes[volume]}.
 * 3. Return @p use. @llrref{LLRQ_VOLUME_FIND_USE_01},
 *    @llrref{LLRQ_VOLUME_FIND_USE_02}
 *
 * @calls
 * None.
 */
/*
	MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
	helpers return the kernel address of user memory as a pointer to void,
	which is converted to the type of the object the user passed.
*/

static const jet_volume_use_t* find_use(uint32_t volume)
{
    const jet_volume_use_t* use = NULL;

    if (volume < current_partition_arinc->nvolumes) {
        use = &current_partition_arinc->volumes[volume];
    }

    return use;
}

/**
 * @funcname take_path
 *
 * @description
 * Takes a path that the current partition gives, and finds its volume.
 *
 * @params
 * @table
 * @row{path, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   path.}
 * @row{k_path, jet_path_t *, [out] The path for a file system.}
 * @row{use, const jet_volume_use_t **, [out] Its volume, or NULL if the
 *   partition has none with this number.}
 * @endtable
 *
 * @return EOK; EFAULT if the partition may not read the path or its bytes;
 *         ENAMETOOLONG if it is too long; ENOENT if the partition has no such
 *         volume.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{copy, jet_file_path_t, A copy of what is at path}
 * @row{k_user, const jet_file_path_t *, Kernel address of path, or NULL}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_TAKE_PATH_01}: If the partition may read the path and
 *   its bytes, they are 1023 at most, and the partition has the volume,
 *   @p take_path() shall store the kernel address and the length of the bytes
 *   at @p{k_path}, the address of the volume at @p use and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_TAKE_PATH_01, LLRQ_VOLUME_TAKE_PATH_02,
 *     LLRQ_VOLUME_TAKE_PATH_07}
 * - @hlrid{HLRQ_VOLUME_TAKE_PATH_02}: If the partition may not read at @p path
 *   or the bytes of the path, @p take_path() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_017}
 *   @traces_to{LLRQ_VOLUME_TAKE_PATH_03, LLRQ_VOLUME_TAKE_PATH_05}
 * - @hlrid{HLRQ_VOLUME_TAKE_PATH_03}: If the path has more than 1023 bytes,
 *   @p take_path() shall return @p{ENAMETOOLONG}.
 *   @traced_from{SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_TAKE_PATH_04}
 * - @hlrid{HLRQ_VOLUME_TAKE_PATH_04}: If the partition has no volume with the
 *   number of the path, @p take_path() shall return @p{ENOENT}.
 *   @traced_from{SRQ_JET_FILE_001}
 *   @traces_to{LLRQ_VOLUME_TAKE_PATH_06}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_01}: If @p length of the path is not 0,
 *   @p take_path() shall set @p bytes at @p k_path to the result of
 *   @p jet_user_to_kernel_ro() for its @p bytes and its @p{length}.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_01}
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_02}: If @p length of the path is 0,
 *   @p take_path() shall set @p bytes at @p k_path to NULL without looking at
 *   its @p{bytes}.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_01}
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_03}: If @p jet_user_to_kernel_typed_ro()
 *   returns NULL for @p{path}, @p take_path() shall return @p{EFAULT} without
 *   writing.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_02}
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_04}: If @p length of the path is greater than
 *   @p{JET_FILE_PATH_MAX}, @p take_path() shall return @p{ENAMETOOLONG}.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_03}
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_05}: If @p length of the path is neither 0 nor
 *   greater than @p{JET_FILE_PATH_MAX}, and @p jet_user_to_kernel_ro() returns
 *   NULL, @p take_path() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_02}
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_06}: If the bytes of the path can be read, and
 *   @p find_use() returns NULL for its @p{volume}, @p take_path() shall return
 *   @p{ENOENT}.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_04}
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_07}: If the bytes of the path can be read, and
 *   @p find_use() returns a volume, @p take_path() shall set @p length at
 *   @p k_path to that of the path, store the volume at @p use and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_01}
 *
 * @design
 * 1. Set @p k_user to @p{jet_user_to_kernel_typed_ro(path)}.
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_03}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_VOLUME_TAKE_PATH_07}
 * 3. If @p k_user is NULL: @llrref{LLRQ_VOLUME_TAKE_PATH_03}
 *    1. Return @p{EFAULT}.
 * 4. Set @p copy to @p{*k_user}. @llrref{LLRQ_VOLUME_TAKE_PATH_01},
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_07}
 * 5. Set @p{k_path->bytes} to @p NULL. @llrref{LLRQ_VOLUME_TAKE_PATH_02}
 * 6. Set @p{k_path->length} to @p{copy.length}.
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_07}
 * 7. If @p{copy.length} is not equal to @p{0U}:
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_01}
 *    1. Set @p{k_path->bytes} to
 *       @p{jet_user_to_kernel_ro(copy.bytes, copy.length)}.
 * 8. Set @p{*use} to @p{find_use(copy.volume)}.
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_06}, @llrref{LLRQ_VOLUME_TAKE_PATH_07}
 * 9. If @p{copy.length} is greater than @p{JET_FILE_PATH_MAX}:
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_04}
 *    1. Set @p ret to @p{ENAMETOOLONG}.
 * 10. Otherwise, if @p{copy.length} is not equal to @p{0U} and
 *     @p{k_path->bytes} is NULL: @llrref{LLRQ_VOLUME_TAKE_PATH_05}
 *     1. Set @p ret to @p{EFAULT}.
 * 11. Otherwise, if @p{*use} is NULL: @llrref{LLRQ_VOLUME_TAKE_PATH_06}
 *     1. Set @p ret to @p{ENOENT}.
 * 12. Return @p ret. @llrref{LLRQ_VOLUME_TAKE_PATH_04},
 *     @llrref{LLRQ_VOLUME_TAKE_PATH_05}, @llrref{LLRQ_VOLUME_TAKE_PATH_06},
 *     @llrref{LLRQ_VOLUME_TAKE_PATH_07}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - find_use()
 */
static int32_t take_path(const jet_file_path_t* JET_USER path,
    jet_path_t* k_path, const jet_volume_use_t** use)
{
    const jet_file_path_t* JET_KUSER k_user = jet_user_to_kernel_typed_ro(path);
    jet_file_path_t copy;
    int32_t ret = EOK;

    if (k_user == NULL) {
        return EFAULT;
    }

    // The partition may change it meanwhile.
    copy = *k_user;
    k_path->bytes = NULL;
    k_path->length = copy.length;
    // The root directory has no bytes: then there is no address to check.
    if (copy.length != 0U) {
        k_path->bytes = jet_user_to_kernel_ro(copy.bytes, copy.length);
    }

    *use = find_use(copy.volume);
    if (copy.length > JET_FILE_PATH_MAX) {
        ret = ENAMETOOLONG;
    } else if ((copy.length != 0U) && (k_path->bytes == NULL)) {
        ret = EFAULT;
    } else if (*use == NULL) {
        ret = ENOENT;
    } else {
        // The file system looks at the path itself.
    }

    return ret;
}

/**
 * @funcname take_path_to_change
 *
 * @description
 * Takes a path as take_path() does, for something that changes the volume.
 *
 * @params
 * @table
 * @row{path, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   path.}
 * @row{k_path, jet_path_t *, [out] The path for a file system.}
 * @row{use, const jet_volume_use_t **, [out] Its volume, or NULL if the
 *   partition has none with this number.}
 * @endtable
 *
 * @return EOK; EROFS if the partition may only read the volume; an error number
 *         of take_path().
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
 * - @hlrid{HLRQ_VOLUME_TAKE_PATH_TO_CHANGE_01}: If @p take_path() takes the
 *   path and the partition may change its volume, @p take_path_to_change()
 *   shall return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_002}
 *   @traces_to{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_01}
 * - @hlrid{HLRQ_VOLUME_TAKE_PATH_TO_CHANGE_02}: If @p take_path() takes the
 *   path and the partition may only read its volume, @p take_path_to_change()
 *   shall return @p{EROFS}.
 *   @traced_from{SRQ_JET_FILE_002}
 *   @traces_to{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_02}
 * - @hlrid{HLRQ_VOLUME_TAKE_PATH_TO_CHANGE_03}: If @p take_path() refuses the
 *   path, @p take_path_to_change() shall return its error number.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_03}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_01}: If @p take_path() returns
 *   @p{EOK} and @p may_write of the volume at @p use is true,
 *   @p take_path_to_change() shall return @p{EOK}.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_TO_CHANGE_01}
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_02}: If @p take_path() returns
 *   @p{EOK} and @p may_write of the volume at @p use is false,
 *   @p take_path_to_change() shall return @p{EROFS}.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_TO_CHANGE_02}
 * - @llrid{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_03}: If @p take_path() does not
 *   return @p{EOK}, @p take_path_to_change() shall return its result.
 *   @traced_from{HLRQ_VOLUME_TAKE_PATH_TO_CHANGE_03}
 *
 * @design
 * 1. Set @p ret to @p{take_path(path, k_path, use)}.
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_01},
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_02},
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_03}
 * 2. If @p ret is equal to @p{EOK} and @p{(*use)->may_write} is false:
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_02}
 *    1. Set @p ret to @p{EROFS}.
 * 3. Return @p ret. @llrref{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_01},
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_02},
 *    @llrref{LLRQ_VOLUME_TAKE_PATH_TO_CHANGE_03}
 *
 * @calls
 * - take_path()
 */
static int32_t take_path_to_change(const jet_file_path_t* JET_USER path,
    jet_path_t* k_path, const jet_volume_use_t** use)
{
    int32_t ret = take_path(path, k_path, use);

    if ((ret == EOK) && !(*use)->may_write) {
        ret = EROFS;
    }

    return ret;
}

/**
 * @funcname take_two_paths
 *
 * @description
 * Takes the two paths of a change that needs both of them on one volume.
 *
 * @params
 * @table
 * @row{from, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   first path.}
 * @row{to, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   second path.}
 * @row{k_paths, jet_path_t[2], [out] Both paths for a file system.}
 * @row{use, const jet_volume_use_t **, [out] The volume of the first path.}
 * @endtable
 *
 * @return EOK; EXDEV if the paths are on two volumes; an error number of
 *         take_path_to_change() for one of them.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{other, const jet_volume_use_t *, The volume of the second path}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_TAKE_TWO_PATHS_01}: If both paths can be taken for a
 *   change and are on the same volume, @p take_two_paths() shall return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_001}
 *   @traces_to{LLRQ_VOLUME_TAKE_TWO_PATHS_01}
 * - @hlrid{HLRQ_VOLUME_TAKE_TWO_PATHS_02}: If both can be taken for a change,
 *   but are on two volumes, @p take_two_paths() shall return @p{EXDEV}.
 *   @traced_from{SRQ_JET_FILE_024, SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_VOLUME_TAKE_TWO_PATHS_02}
 * - @hlrid{HLRQ_VOLUME_TAKE_TWO_PATHS_03}: If one of them can not be taken for
 *   a change, @p take_two_paths() shall return the error number for it.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_002, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_TAKE_TWO_PATHS_03, LLRQ_VOLUME_TAKE_TWO_PATHS_04}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_TAKE_TWO_PATHS_01}: If @p take_path_to_change() returns
 *   @p{EOK} for @p from and for @p{to}, and the members @p volume of both
 *   volumes are equal, @p take_two_paths() shall return @p{EOK}.
 *   @traced_from{HLRQ_VOLUME_TAKE_TWO_PATHS_01}
 * - @llrid{LLRQ_VOLUME_TAKE_TWO_PATHS_02}: If @p take_path_to_change() returns
 *   @p{EOK} for @p from and for @p{to}, and the members @p volume of both
 *   volumes are different, @p take_two_paths() shall return @p{EXDEV}.
 *   @traced_from{HLRQ_VOLUME_TAKE_TWO_PATHS_02}
 * - @llrid{LLRQ_VOLUME_TAKE_TWO_PATHS_03}: If @p take_path_to_change() does not
 *   return @p{EOK} for @p{from}, @p take_two_paths() shall return its result
 *   without calling it for @p{to}.
 *   @traced_from{HLRQ_VOLUME_TAKE_TWO_PATHS_03}
 * - @llrid{LLRQ_VOLUME_TAKE_TWO_PATHS_04}: If @p take_path_to_change() returns
 *   @p{EOK} for @p from and something else for @p{to}, @p take_two_paths()
 *   shall return the result for @p{to}.
 *   @traced_from{HLRQ_VOLUME_TAKE_TWO_PATHS_03}
 *
 * @design
 * 1. Set @p other to @p NULL. @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_01}
 * 2. Call @p take_path_to_change() with the arguments @p from, the address of
 *    @p{k_paths[0]} and @p{use}, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_01},
 *    @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_02},
 *    @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_03}
 * 3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_01},
 *    @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_02},
 *    @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_04}
 *    1. Call @p take_path_to_change() with the arguments @p to, the address of
 *       @p{k_paths[1]} and the address of @p other, and store the result in
 *       @p ret.
 * 4. If @p ret is equal to @p{EOK} and @p{(*use)->volume} is not equal to
 *    @p{other->volume}: @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_02}
 *    1. Set @p ret to @p{EXDEV}.
 * 5. Return @p ret. @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_01},
 *    @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_02},
 *    @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_03},
 *    @llrref{LLRQ_VOLUME_TAKE_TWO_PATHS_04}
 *
 * @calls
 * - take_path_to_change()
 */
static int32_t take_two_paths(const jet_file_path_t* JET_USER from,
    const jet_file_path_t* JET_USER to, jet_path_t k_paths[2],
    const jet_volume_use_t** use)
{
    const jet_volume_use_t* other = NULL;
    int32_t ret = take_path_to_change(from, &k_paths[0], use);

    if (ret == EOK) {
        ret = take_path_to_change(to, &k_paths[1], &other);
    }
    if ((ret == EOK) && ((*use)->volume != other->volume)) {
        ret = EXDEV;
    }

    return ret;
}

/**
 * @funcname take_free_place
 *
 * @description
 * Takes a place for a file that the current partition opens.
 *
 * @params
 * @table
 * @row{id, uint32_t *, [out] The number of the place. It stays as it is if
 *   there is none.}
 * @endtable
 *
 * @return The place, or NULL if the partition has as many files open as it can.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a place}
 * @row{open, jet_open_file_t *, The place that is taken}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_TAKE_FREE_PLACE_01}: If the partition has a free place
 *   for an open file, @p take_free_place() shall take the first one, so that no
 *   other thread gets it, store its number at @p id and return its address.
 *   @traced_from{SRQ_JET_FILE_008}
 *   @traces_to{LLRQ_VOLUME_TAKE_FREE_PLACE_01, LLRQ_VOLUME_TAKE_FREE_PLACE_03}
 * - @hlrid{HLRQ_VOLUME_TAKE_FREE_PLACE_02}: If all places are in use,
 *   @p take_free_place() shall return NULL.
 *   @traced_from{SRQ_JET_FILE_008}
 *   @traces_to{LLRQ_VOLUME_TAKE_FREE_PLACE_02}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_TAKE_FREE_PLACE_01}: If @p state of an element of
 *   @p open_files of the current partition is @p{JET_OPEN_FREE},
 *   @p take_free_place() shall set that of the first such element to
 *   @p{JET_OPEN_BEGINS}, its @p nusers to 0 and its @p file to
 *   @p{JET_FILE_NUMBER_NONE}, store its index at @p id and return its address.
 *   @traced_from{HLRQ_VOLUME_TAKE_FREE_PLACE_01}
 * - @llrid{LLRQ_VOLUME_TAKE_FREE_PLACE_02}: If @p state of no element is
 *   @p{JET_OPEN_FREE}, @p take_free_place() shall return NULL without writing.
 *   @traced_from{HLRQ_VOLUME_TAKE_FREE_PLACE_02}
 * - @llrid{LLRQ_VOLUME_TAKE_FREE_PLACE_03}: @p take_free_place() shall look at
 *   the elements, and change one, between one call of
 *   @p pok_preemption_disable() and one of @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_VOLUME_TAKE_FREE_PLACE_01}
 *
 * @design
 * 1. Set @p open to @p NULL. @llrref{LLRQ_VOLUME_TAKE_FREE_PLACE_02}
 * 2. Call @p pok_preemption_disable(). @llrref{LLRQ_VOLUME_TAKE_FREE_PLACE_03}
 * 3. Set @p i to @p{0U}; then while @p i is less than
 *    @p{current_partition_arinc->nopen_files} and @p open is NULL, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_VOLUME_TAKE_FREE_PLACE_01},
 *    @llrref{LLRQ_VOLUME_TAKE_FREE_PLACE_02}
 *    1. If @p{current_partition_arinc->open_files[i].state} is equal to
 *       @p{JET_OPEN_FREE}: @llrref{LLRQ_VOLUME_TAKE_FREE_PLACE_01}
 *       1. Set @p open to the address of
 *          @p{current_partition_arinc->open_files[i]}.
 *       2. Set @p{open->state} to @p{JET_OPEN_BEGINS}.
 *       3. Set @p{open->nusers} to @p{0U}.
 *       4. Set @p{open->file} to @p{JET_FILE_NUMBER_NONE}.
 *       5. Set @p{*id} to @p i.
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_VOLUME_TAKE_FREE_PLACE_03}
 * 5. Return @p open. @llrref{LLRQ_VOLUME_TAKE_FREE_PLACE_01},
 *    @llrref{LLRQ_VOLUME_TAKE_FREE_PLACE_02}
 *
 * @calls
 * - pok_preemption_disable()
 * - `__pok_preemption_enable()`
 */
static jet_open_file_t* take_free_place(uint32_t* id)
{
    jet_open_file_t* open = NULL;

    pok_preemption_disable();
    for (uint32_t i = 0U; (i < current_partition_arinc->nopen_files)
         && (open == NULL); i++) {
        if (current_partition_arinc->open_files[i].state == JET_OPEN_FREE) {
            open = &current_partition_arinc->open_files[i];
            open->state = JET_OPEN_BEGINS;
            open->nusers = 0U;
            open->file = JET_FILE_NUMBER_NONE;
            *id = i;
        }
    }
    __pok_preemption_enable();

    return open;
}

/**
 * @funcname begin_use
 *
 * @description
 * Begins a call that uses an open file of the current partition. The file stays
 * open until end_use(), also if another thread closes it meanwhile.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the open file; it may be any number.}
 * @row{flag, uint32_t, [in] JET_FILE_READ or JET_FILE_WRITE if the file has to
 *   be open for that, or 0.}
 * @row{copy, jet_open_file_t *, [out] A copy of the open file, which belongs to
 *   this call alone.}
 * @endtable
 *
 * @return EOK, or EBADF if the partition has no such file open.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{open, jet_open_file_t *, The open file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_BEGIN_USE_01}: If @p id is the number of an open file of
 *   the current partition, and the file is open for @p{flag}, @p begin_use()
 *   shall note one more user of the file, copy it to @p copy and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_009, SRQ_JET_FILE_030}
 *   @traces_to{LLRQ_VOLUME_BEGIN_USE_01, LLRQ_VOLUME_BEGIN_USE_04}
 * - @hlrid{HLRQ_VOLUME_BEGIN_USE_02}: If it is not, @p begin_use() shall return
 *   @p{EBADF} and leave all files as they are.
 *   @traced_from{SRQ_JET_FILE_009}
 *   @traces_to{LLRQ_VOLUME_BEGIN_USE_02, LLRQ_VOLUME_BEGIN_USE_03}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_BEGIN_USE_01}: If @p id is less than @p nopen_files of
 *   the current partition, @p state of the element @p id of its @p open_files
 *   is @p{JET_OPEN_READY}, and its @p flags have the bits of @p{flag},
 *   @p begin_use() shall add 1 to its @p{nusers}, copy the element to @p copy
 *   and return @p{EOK}.
 *   @traced_from{HLRQ_VOLUME_BEGIN_USE_01}
 * - @llrid{LLRQ_VOLUME_BEGIN_USE_02}: If @p id is not less than
 *   @p{nopen_files}, @p begin_use() shall return @p{EBADF}.
 *   @traced_from{HLRQ_VOLUME_BEGIN_USE_02}
 * - @llrid{LLRQ_VOLUME_BEGIN_USE_03}: If @p state of the element is not
 *   @p{JET_OPEN_READY}, or its @p flags do not have the bits of @p{flag},
 *   @p begin_use() shall return @p{EBADF} without writing.
 *   @traced_from{HLRQ_VOLUME_BEGIN_USE_02}
 * - @llrid{LLRQ_VOLUME_BEGIN_USE_04}: @p begin_use() shall look at the element,
 *   and change it, between one call of @p pok_preemption_disable() and one of
 *   @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_VOLUME_BEGIN_USE_01}
 *
 * @design
 * 1. Set @p ret to @p{EBADF}. @llrref{LLRQ_VOLUME_BEGIN_USE_02},
 *    @llrref{LLRQ_VOLUME_BEGIN_USE_03}
 * 2. If @p id is less than @p{current_partition_arinc->nopen_files}:
 *    @llrref{LLRQ_VOLUME_BEGIN_USE_01}, @llrref{LLRQ_VOLUME_BEGIN_USE_03}
 *    1. Set @p open to the address of
 *       @p{current_partition_arinc->open_files[id]}.
 *    2. Call @p pok_preemption_disable(). @llrref{LLRQ_VOLUME_BEGIN_USE_04}
 *    3. If @p{open->state} is equal to @p{JET_OPEN_READY} and
 *       @p{(open->flags & flag)} is equal to @p{flag}:
 *       @llrref{LLRQ_VOLUME_BEGIN_USE_01}
 *       1. Increment @p{open->nusers}.
 *       2. Set @p{*copy} to @p{*open}.
 *       3. Set @p ret to @p{EOK}.
 *    4. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_VOLUME_BEGIN_USE_04}
 * 3. Return @p ret. @llrref{LLRQ_VOLUME_BEGIN_USE_01},
 *    @llrref{LLRQ_VOLUME_BEGIN_USE_02}, @llrref{LLRQ_VOLUME_BEGIN_USE_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - `__pok_preemption_enable()`
 */
static int32_t begin_use(uint32_t id, uint32_t flag, jet_open_file_t* copy)
{
    int32_t ret = EBADF;

    if (id < current_partition_arinc->nopen_files) {
        jet_open_file_t* open = &current_partition_arinc->open_files[id];

        pok_preemption_disable();
        if ((open->state == JET_OPEN_READY) && ((open->flags & flag) == flag)) {
            open->nusers++;
            *copy = *open;
            ret = EOK;
        }
        __pok_preemption_enable();
    }

    return ret;
}

/**
 * @funcname end_use
 *
 * @description
 * Ends what begin_use() has begun. If the file was closed meanwhile, the last
 * user closes it.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the open file, which begin_use() has
 *   accepted.}
 * @row{copy, const jet_open_file_t *, [in] The copy of begin_use(), in which
 *   the file system may have changed mark.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{is_last, pok_bool_t, Whether the file has to be closed now}
 * @row{open, jet_open_file_t *, The open file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_END_USE_01}: @p end_use() shall note that the file has
 *   one user less, and keep the place that the file system has found in it for
 *   the next call.
 *   @traced_from{SRQ_JET_FILE_030}
 *   @traces_to{LLRQ_VOLUME_END_USE_01}
 * - @hlrid{HLRQ_VOLUME_END_USE_02}: If a thread has closed the file and nobody
 *   uses it any more, @p end_use() shall close it and free its number.
 *   @traced_from{SRQ_JET_FILE_008, SRQ_JET_FILE_030}
 *   @traces_to{LLRQ_VOLUME_END_USE_02}
 * - @hlrid{HLRQ_VOLUME_END_USE_03}: If no thread has closed the file, or
 *   somebody still uses it, @p end_use() shall leave it open.
 *   @traced_from{SRQ_JET_FILE_030}
 *   @traces_to{LLRQ_VOLUME_END_USE_03}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_END_USE_01}: Between one call of
 *   @p pok_preemption_disable() and one of @p{__pok_preemption_enable()},
 *   @p end_use() shall set @p mark of the element @p id of @p open_files of the
 *   current partition to that of @p copy and subtract 1 from its @p{nusers}.
 *   @traced_from{HLRQ_VOLUME_END_USE_01}
 * - @llrid{LLRQ_VOLUME_END_USE_02}: If @p state of the element is
 *   @p{JET_OPEN_ENDS} and its @p nusers is 0 then, @p end_use() shall call the
 *   function @p close of the file system of its volume once with the element,
 *   and then set its @p state to @p{JET_OPEN_FREE}.
 *   @traced_from{HLRQ_VOLUME_END_USE_02}
 * - @llrid{LLRQ_VOLUME_END_USE_03}: If @p state of the element is not
 *   @p{JET_OPEN_ENDS} then, or its @p nusers is not 0, @p end_use() shall do
 *   nothing else.
 *   @traced_from{HLRQ_VOLUME_END_USE_03}
 *
 * @design
 * 1. Set @p open to the address of @p{current_partition_arinc->open_files[id]}.
 *    @llrref{LLRQ_VOLUME_END_USE_01}
 * 2. Call @p pok_preemption_disable(). @llrref{LLRQ_VOLUME_END_USE_01}
 * 3. Set @p{open->mark} to @p{copy->mark}. @llrref{LLRQ_VOLUME_END_USE_01}
 * 4. Decrement @p{open->nusers}. @llrref{LLRQ_VOLUME_END_USE_01}
 * 5. Set @p is_last to whether @p{open->state} is equal to @p{JET_OPEN_ENDS}
 *    and @p{open->nusers} is equal to @p{0U}. @llrref{LLRQ_VOLUME_END_USE_02},
 *    @llrref{LLRQ_VOLUME_END_USE_03}
 * 6. Call @p{__pok_preemption_enable()}. @llrref{LLRQ_VOLUME_END_USE_01}
 * 7. If @p is_last is true: @llrref{LLRQ_VOLUME_END_USE_02},
 *    @llrref{LLRQ_VOLUME_END_USE_03}
 *    1. Call @p{open->volume->system->close()} with the argument @p open.
 *       @llrref{LLRQ_VOLUME_END_USE_02}
 *    2. Set @p{open->state} to @p{JET_OPEN_FREE}.
 *       @llrref{LLRQ_VOLUME_END_USE_02}
 *
 * @calls
 * - pok_preemption_disable()
 * - `__pok_preemption_enable()`
 * - `open->volume->system->close()` (indirect)
 */
static void end_use(uint32_t id, const jet_open_file_t* copy)
{
    jet_open_file_t* open = &current_partition_arinc->open_files[id];
    pok_bool_t is_last;

    pok_preemption_disable();
    open->mark = copy->mark;
    open->nusers--;
    is_last = (open->state == JET_OPEN_ENDS) && (open->nusers == 0U);
    __pok_preemption_enable();

    if (is_last) {
        open->volume->system->close(open);
        open->state = JET_OPEN_FREE;
    }
}

/**
 * @funcname jet_volumes_init
 *
 * @description
 * Makes all volumes ready, when the kernel starts. They are empty then.
 *
 * @globals
 * @table
 * @row{jet_volumes, jet_volume_t[], The volumes of the module}
 * @row{jet_volumes_n, const uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a volume}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_VOLUMES_INIT_01}: @p jet_volumes_init() shall make
 *   each volume of the configuration an empty one.
 *   @traced_from{SRQ_JET_FILE_003}
 *   @traces_to{LLRQ_VOLUME_JET_VOLUMES_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_VOLUMES_INIT_01}: @p jet_volumes_init() shall call
 *   the function @p start of the file system of each of the first
 *   @p jet_volumes_n elements of @p{jet_volumes}, in their order, once with the
 *   address of the element.
 *   @traced_from{HLRQ_VOLUME_JET_VOLUMES_INIT_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p{jet_volumes_n}, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_VOLUME_JET_VOLUMES_INIT_01}
 *    1. Call @p{jet_volumes[i].system->start()} with the address of
 *       @p{jet_volumes[i]}.
 *
 * @calls
 * - `jet_volumes[i].system->start()` (indirect)
 */
void jet_volumes_init(void)
{
    for (uint32_t i = 0U; i < jet_volumes_n; i++) {
        jet_volumes[i].system->start(&jet_volumes[i]);
    }
}

/**
 * @funcname jet_volumes_close_all
 *
 * @description
 * Closes all files that the current partition has open, when it starts or
 * stops. None of its threads runs then, so nobody uses them any more.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of an open file}
 * @row{open, jet_open_file_t *, The open file}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_01}: @p jet_volumes_close_all()
 *   shall close each file that the current partition has open, also one that a
 *   thread was just opening or closing, and free all numbers of open files.
 *   @traced_from{SRQ_JET_FILE_028}
 *   @traces_to{LLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_01,
 *     LLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_02}
 * - @hlrid{HLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_02}: @p jet_volumes_close_all()
 *   shall leave each file that has a name on its volume, with its contents.
 *   @traced_from{SRQ_JET_FILE_004}
 *   @traces_to{LLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_01}: For each element of
 *   @p open_files of the current partition whose @p state is not
 *   @p{JET_OPEN_FREE} and whose @p file is not @p{JET_FILE_NUMBER_NONE},
 *   @p jet_volumes_close_all() shall call the function @p close of the file
 *   system of its volume once with the element, and no other function of a file
 *   system.
 *   @traced_from{HLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_01,
 *     HLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_02}
 * - @llrid{LLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_02}: @p jet_volumes_close_all()
 *   shall set @p state of each element to @p{JET_OPEN_FREE}.
 *   @traced_from{HLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than
 *    @p{current_partition_arinc->nopen_files}, repeat (after each pass:
 *    increment @p i): @llrref{LLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_01},
 *    @llrref{LLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_02}
 *    1. Set @p open to the address of
 *       @p{current_partition_arinc->open_files[i]}.
 *    2. If @p{open->state} is not equal to @p{JET_OPEN_FREE} and @p{open->file}
 *       is not equal to @p{JET_FILE_NUMBER_NONE}:
 *       @llrref{LLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_01}
 *       1. Call @p{open->volume->system->close()} with the argument @p open.
 *    3. Set @p{open->state} to @p{JET_OPEN_FREE}.
 *       @llrref{LLRQ_VOLUME_JET_VOLUMES_CLOSE_ALL_02}
 *
 * @calls
 * - `open->volume->system->close()` (indirect)
 */
void jet_volumes_close_all(void)
{
    for (uint32_t i = 0U; i < current_partition_arinc->nopen_files; i++) {
        jet_open_file_t* open = &current_partition_arinc->open_files[i];

        if ((open->state != JET_OPEN_FREE)
            && (open->file != JET_FILE_NUMBER_NONE)) {
            open->volume->system->close(open);
        }
        open->state = JET_OPEN_FREE;
    }
}

/**
 * @funcname jet_volume_get_status
 *
 * @description
 * Tells what one of the volumes of the current partition is like (a syscall).
 * They have the numbers from 0 on, in the order of its configuration.
 *
 * @params
 * @table
 * @row{volume, uint32_t, [in] The number of the volume.}
 * @row{status, jet_volume_status_t * JET_USER, [out] Partition address at which
 *   the status is stored.}
 * @endtable
 *
 * @return EOK; EFAULT if status is not a partition address; ENOENT if the
 *         partition has no volume with this number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_status, jet_volume_status_t *, Kernel address of status, or NULL}
 * @row{use, const jet_volume_use_t *, The volume with the number, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_VOLUME_GET_STATUS_01}: If the partition has the
 *   volume, @p jet_volume_get_status() shall store its name in the partition,
 *   and 1 or 0 for whether the partition may change it, at @p status and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_002}
 *   @traces_to{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_01,
 *     LLRQ_VOLUME_JET_VOLUME_GET_STATUS_02}
 * - @hlrid{HLRQ_VOLUME_JET_VOLUME_GET_STATUS_02}: If the partition may not
 *   write at @p{status}, @p jet_volume_get_status() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_03}
 * - @hlrid{HLRQ_VOLUME_JET_VOLUME_GET_STATUS_03}: If the partition has no
 *   volume with the number @p{volume}, @p jet_volume_get_status() shall return
 *   @p{ENOENT}.
 *   @traced_from{SRQ_JET_FILE_001}
 *   @traces_to{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_04}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_01}: If
 *   @p jet_user_to_kernel_typed() returns an address for @p{status}, and
 *   @p find_use() a volume for @p{volume}, @p jet_volume_get_status() shall set
 *   the status to 0 with @p{memset()}, copy the characters of @p name of the
 *   volume without the NUL to its @p name and return @p{EOK}.
 *   @traced_from{HLRQ_VOLUME_JET_VOLUME_GET_STATUS_01}
 * - @llrid{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_02}: If and only if @p may_write
 *   of the volume is true, @p jet_volume_get_status() shall set @p may_write of
 *   the status to 1.
 *   @traced_from{HLRQ_VOLUME_JET_VOLUME_GET_STATUS_01}
 * - @llrid{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_03}: If
 *   @p jet_user_to_kernel_typed() returns NULL for @p{status},
 *   @p jet_volume_get_status() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_VOLUME_JET_VOLUME_GET_STATUS_02}
 * - @llrid{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_04}: If @p find_use() returns NULL
 *   for @p{volume}, and @p jet_user_to_kernel_typed() an address,
 *   @p jet_volume_get_status() shall return @p{ENOENT} without writing.
 *   @traced_from{HLRQ_VOLUME_JET_VOLUME_GET_STATUS_03}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_01},
 *    @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_03}
 * 2. Set @p use to @p{find_use(volume)}.
 *    @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_01},
 *    @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_04}
 * 3. If @p k_status is NULL: @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_03}
 *    1. Return @p{EFAULT}.
 * 4. If @p use is NULL: @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_04}
 *    1. Return @p{ENOENT}.
 * 5. Call @p memset() with the arguments @p k_status, @p 0 and
 *    @p{sizeof(*k_status)}. @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_01}
 * 6. Call @p memcpy() with the arguments @p{k_status->name}, @p{use->name} and
 *    @p{strlen(use->name)}. @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_01}
 * 7. If @p{use->may_write} is true:
 *    @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_02}
 *    1. Set @p{k_status->may_write} to @p{1U}.
 * 8. Return @p{EOK}. @llrref{LLRQ_VOLUME_JET_VOLUME_GET_STATUS_01}
 *
 * @calls
 * - jet_user_to_kernel()
 * - find_use()
 * - memset()
 * - strlen()
 * - memcpy()
 */
int32_t jet_volume_get_status(uint32_t volume,
    jet_volume_status_t* JET_USER status)
{
    jet_volume_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);
    const jet_volume_use_t* use = find_use(volume);

    if (k_status == NULL) {
        return EFAULT;
    }
    if (use == NULL) {
        return ENOENT;
    }

    (void) memset(k_status, 0, sizeof(*k_status));
    (void) memcpy(k_status->name, use->name, strlen(use->name));
    if (use->may_write) {
        k_status->may_write = 1U;
    }

    return EOK;
}

/**
 * @funcname jet_file_open
 *
 * @description
 * Opens a file or a directory for the current partition (a syscall). If this is
 * wanted, it creates a file that does not exist.
 *
 * @params
 * @table
 * @row{path, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   path.}
 * @row{flags, uint32_t, [in] How to open it: JET_FILE_READ and the other flags
 *   of this group.}
 * @row{mode, uint32_t, [in] The permission bits of a new file.}
 * @row{status, jet_file_status_t * JET_USER, [out] Partition address at which
 *   the status of the file is stored, with the number of the open file.}
 * @endtable
 *
 * @return EOK; EFAULT if path, its bytes or status is not a partition address;
 *         ENAMETOOLONG or ENOENT for a wrong path; EROFS if the partition may
 *         only read the volume; EMFILE if it has 32 files open; an error number
 *         of the file system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{id, uint32_t, The number of the open file}
 * @row{k_path, jet_path_t, The path for the file system}
 * @row{k_status, jet_file_status_t *, Kernel address of status, or NULL}
 * @row{open, jet_open_file_t *, Its place}
 * @row{ret, int32_t, The result}
 * @row{use, const jet_volume_use_t *, The volume}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_OPEN_01}: If the file system of the volume
 *   opens the file, @p jet_file_open() shall give it a number that no other
 *   open file of the partition has, store this number with the status of the
 *   file at @p status and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_006, SRQ_JET_FILE_007, SRQ_JET_FILE_008}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_OPEN_05, LLRQ_VOLUME_JET_FILE_OPEN_06}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_OPEN_02}: If the partition may not write at
 *   @p{status}, @p jet_file_open() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_OPEN_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_OPEN_03}: If the path can not be taken,
 *   @p jet_file_open() shall return the error number of @p{take_path()}.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_OPEN_02}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_OPEN_04}: If the partition may only read the
 *   volume, and wants to write to the file or to empty it, @p jet_file_open()
 *   shall return @p{EROFS}.
 *   @traced_from{SRQ_JET_FILE_002}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_OPEN_03}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_OPEN_05}: If the partition has 32 files open,
 *   @p jet_file_open() shall return @p{EMFILE}.
 *   @traced_from{SRQ_JET_FILE_008}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_OPEN_04}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_OPEN_06}: If the file system does not open the
 *   file, @p jet_file_open() shall return its error number and open nothing.
 *   @traced_from{SRQ_JET_FILE_006}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_OPEN_05, LLRQ_VOLUME_JET_FILE_OPEN_07}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_OPEN_01}: If @p jet_user_to_kernel_typed()
 *   returns NULL for @p{status}, @p jet_file_open() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_OPEN_02}
 * - @llrid{LLRQ_VOLUME_JET_FILE_OPEN_02}: If @p take_path() does not return
 *   @p{EOK}, @p jet_file_open() shall return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_OPEN_03}
 * - @llrid{LLRQ_VOLUME_JET_FILE_OPEN_03}: If @p take_path() returns @p{EOK},
 *   @p may_write of the volume is false and @p flags has the bit
 *   @p{JET_FILE_WRITE} or the bit @p{JET_FILE_TRUNCATE}, @p jet_file_open()
 *   shall return @p{EROFS}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_OPEN_04}
 * - @llrid{LLRQ_VOLUME_JET_FILE_OPEN_04}: If the path is taken, and
 *   @p may_write of the volume is true or @p flags has neither of these bits,
 *   and @p take_free_place() returns NULL, @p jet_file_open() shall return
 *   @p{EMFILE}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_OPEN_05}
 * - @llrid{LLRQ_VOLUME_JET_FILE_OPEN_05}: If @p take_free_place() returns a
 *   place, @p jet_file_open() shall set its @p volume and @p may_write to those
 *   of the volume and its @p flags to @p{flags}, and then call the function
 *   @p open of the file system of the volume once with the place, the path, the
 *   bits @p{JET_FILE_MODE_ALL} of @p mode and the kernel address of @p{status}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_OPEN_01, HLRQ_VOLUME_JET_FILE_OPEN_06}
 * - @llrid{LLRQ_VOLUME_JET_FILE_OPEN_06}: If that function returns @p{EOK},
 *   @p jet_file_open() shall store the number of the place in @p id of the
 *   status, set @p state of the place to @p{JET_OPEN_READY} and return @p{EOK}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_OPEN_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_OPEN_07}: If that function does not return
 *   @p{EOK}, @p jet_file_open() shall set @p state of the place to
 *   @p{JET_OPEN_FREE} and return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_OPEN_06}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_VOLUME_JET_FILE_OPEN_01}
 * 2. Set @p use to @p NULL. @llrref{LLRQ_VOLUME_JET_FILE_OPEN_02}
 * 3. Set @p id to @p{0U}. @llrref{LLRQ_VOLUME_JET_FILE_OPEN_06}
 * 4. If @p k_status is NULL: @llrref{LLRQ_VOLUME_JET_FILE_OPEN_01}
 *    1. Return @p{EFAULT}.
 * 5. Call @p take_path() with the arguments @p path, the address of @p k_path
 *    and the address of @p use, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_OPEN_02},
 *    @llrref{LLRQ_VOLUME_JET_FILE_OPEN_03}
 * 6. If @p ret is equal to @p{EOK}, @p{use->may_write} is false and
 *    @p{(flags & (JET_FILE_WRITE | JET_FILE_TRUNCATE))} is not equal to @p{0U}:
 *    @llrref{LLRQ_VOLUME_JET_FILE_OPEN_03}
 *    1. Set @p ret to @p{EROFS}.
 * 7. If @p ret is not equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_OPEN_02},
 *    @llrref{LLRQ_VOLUME_JET_FILE_OPEN_03}
 *    1. Return @p ret.
 * 8. Call @p take_free_place() with the address of @p id, and store the result
 *    in @p open. @llrref{LLRQ_VOLUME_JET_FILE_OPEN_04},
 *    @llrref{LLRQ_VOLUME_JET_FILE_OPEN_05}
 * 9. If @p open is NULL: @llrref{LLRQ_VOLUME_JET_FILE_OPEN_04}
 *    1. Return @p{EMFILE}.
 * 10. Set @p{open->volume} to @p{use->volume}.
 *     @llrref{LLRQ_VOLUME_JET_FILE_OPEN_05}
 * 11. Set @p{open->may_write} to @p{use->may_write}.
 *     @llrref{LLRQ_VOLUME_JET_FILE_OPEN_05}
 * 12. Set @p{open->flags} to @p flags. @llrref{LLRQ_VOLUME_JET_FILE_OPEN_05}
 * 13. Call @p{use->volume->system->open()} with the arguments @p open, the
 *     address of @p k_path, @p{mode & JET_FILE_MODE_ALL} and @p{k_status}, and
 *     store the result in @p ret. @llrref{LLRQ_VOLUME_JET_FILE_OPEN_05}
 * 14. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_OPEN_06}
 *     1. Set @p{k_status->id} to @p id.
 *     2. Set @p{open->state} to @p{JET_OPEN_READY}.
 * 15. Otherwise: @llrref{LLRQ_VOLUME_JET_FILE_OPEN_07}
 *     1. Set @p{open->state} to @p{JET_OPEN_FREE}.
 * 16. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_OPEN_06},
 *     @llrref{LLRQ_VOLUME_JET_FILE_OPEN_07}
 *
 * @calls
 * - jet_user_to_kernel()
 * - take_path()
 * - take_free_place()
 * - `use->volume->system->open()` (indirect)
 */
int32_t jet_file_open(const jet_file_path_t* JET_USER path, uint32_t flags,
    uint32_t mode, jet_file_status_t* JET_USER status)
{
    jet_file_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);
    const jet_volume_use_t* use = NULL;
    jet_open_file_t* open;
    jet_path_t k_path;
    uint32_t id = 0U;
    int32_t ret;

    if (k_status == NULL) {
        return EFAULT;
    }

    ret = take_path(path, &k_path, &use);
    if ((ret == EOK) && !use->may_write
        && ((flags & (JET_FILE_WRITE | JET_FILE_TRUNCATE)) != 0U)) {
        ret = EROFS;
    }
    if (ret != EOK) {
        return ret;
    }

    open = take_free_place(&id);
    if (open == NULL) {
        return EMFILE;
    }

    open->volume = use->volume;
    open->may_write = use->may_write;
    open->flags = flags;
    ret = use->volume->system->open(open, &k_path, mode & JET_FILE_MODE_ALL,
        k_status);
    if (ret == EOK) {
        k_status->id = id;
        open->state = JET_OPEN_READY;
    } else {
        open->state = JET_OPEN_FREE;
    }

    return ret;
}

/**
 * @funcname jet_file_close
 *
 * @description
 * Closes an open file of the current partition (a syscall). If other threads
 * are just using it, the last one of them closes it, but nobody can begin to
 * use it any more.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the open file, from jet_file_open().}
 * @endtable
 *
 * @return EOK, or EBADF if the partition has no such file open.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{open, jet_open_file_t, The copy of the open file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_CLOSE_01}: If @p id is the number of an open
 *   file of the partition, @p jet_file_close() shall let no later call use the
 *   file, close it as soon as no call uses it and return @p{EOK}.
 *   @traced_from{SRQ_JET_FILE_008, SRQ_JET_FILE_030}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_CLOSE_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_CLOSE_02}: If it is not, @p jet_file_close()
 *   shall return @p{EBADF}.
 *   @traced_from{SRQ_JET_FILE_009}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_CLOSE_02}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_CLOSE_01}: If @p begin_use() returns @p{EOK}
 *   for @p id and 0, @p jet_file_close() shall set @p state of the element
 *   @p id of @p open_files of the current partition to @p{JET_OPEN_ENDS}, then
 *   call @p end_use() once with @p id and the copy, and return @p{EOK}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_CLOSE_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_CLOSE_02}: If @p begin_use() does not return
 *   @p{EOK}, @p jet_file_close() shall return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_CLOSE_02}
 *
 * @design
 * 1. Call @p begin_use() with the arguments @p id, @p{0U} and the address of
 *    @p open, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_CLOSE_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_CLOSE_02}
 * 2. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_CLOSE_01}
 *    1. Set @p{current_partition_arinc->open_files[id].state} to
 *       @p{JET_OPEN_ENDS}.
 *    2. Call @p end_use() with the arguments @p id and the address of @p open.
 * 3. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_CLOSE_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_CLOSE_02}
 *
 * @calls
 * - begin_use()
 * - end_use()
 */
int32_t jet_file_close(uint32_t id)
{
    jet_open_file_t open;
    int32_t ret = begin_use(id, 0U, &open);

    if (ret == EOK) {
        // Nobody else can begin to use it now. The last user closes it.
        current_partition_arinc->open_files[id].state = JET_OPEN_ENDS;
        end_use(id, &open);
    }

    return ret;
}

/**
 * @funcname jet_file_read
 *
 * @description
 * Reads a part of an open file of the current partition (a syscall).
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the open file, from jet_file_open().}
 * @row{data, void * JET_USER, [out] Partition address of the bytes.}
 * @row{part, jet_file_part_t * JET_USER, [in,out] Partition address of the
 *   part: which one it is, and then how many bytes were read.}
 * @endtable
 *
 * @return EOK; EFAULT if part or data is not a partition address; EBADF if the
 *         partition has no such file open for this; an error number of the file
 *         system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{copy, jet_file_part_t, A copy of the part}
 * @row{k_data, char *, Kernel address of data, or NULL}
 * @row{k_part, jet_file_part_t *, Kernel address of part, or NULL}
 * @row{open, jet_open_file_t, The copy of the open file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_READ_01}: If the partition has the file open
 *   for reading, @p jet_file_read() shall let the file system store the bytes
 *   of the part at @p{data}, store how many these are as the size at @p part
 *   and return its result.
 *   @traced_from{SRQ_JET_FILE_010}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_READ_01, LLRQ_VOLUME_JET_FILE_READ_02}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_READ_02}: If the partition may not write at
 *   @p{part}, or the part has bytes and the partition may not write all of them
 *   at @p{data}, @p jet_file_read() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_READ_03, LLRQ_VOLUME_JET_FILE_READ_04}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_READ_03}: If the partition has no file with the
 *   number @p id open for reading, @p jet_file_read() shall return @p{EBADF}.
 *   @traced_from{SRQ_JET_FILE_009}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_READ_05}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_READ_01}: If @p begin_use() returns @p{EOK} for
 *   @p id and @p{JET_FILE_READ}, @p jet_file_read() shall call the function
 *   @p read of the file system of the volume once with the copy of the open
 *   file, the kernel address of @p data and a copy of the part, then call
 *   @p end_use() once, store @p size of the copy of the part at @p{part} and
 *   return the result of the function.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_READ_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_READ_02}: If @p size of the part is 0,
 *   @p jet_file_read() shall give that function NULL as the address without
 *   looking at @p{data}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_READ_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_READ_03}: If @p jet_user_to_kernel_typed()
 *   returns NULL for @p{part}, @p jet_file_read() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_READ_02}
 * - @llrid{LLRQ_VOLUME_JET_FILE_READ_04}: If @p size of the part is not 0, and
 *   @p jet_user_to_kernel() returns NULL for @p data and this size,
 *   @p jet_file_read() shall return @p{EFAULT} without writing.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_READ_02}
 * - @llrid{LLRQ_VOLUME_JET_FILE_READ_05}: If @p begin_use() does not return
 *   @p{EOK}, @p jet_file_read() shall return its result without writing.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_READ_03}
 *
 * @design
 * 1. Set @p k_part to @p{jet_user_to_kernel_typed(part)}.
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_03}
 * 2. Set @p k_data to @p NULL. @llrref{LLRQ_VOLUME_JET_FILE_READ_02}
 * 3. If @p k_part is NULL: @llrref{LLRQ_VOLUME_JET_FILE_READ_03}
 *    1. Return @p{EFAULT}.
 * 4. Set @p copy to @p{*k_part}. @llrref{LLRQ_VOLUME_JET_FILE_READ_01}
 * 5. If @p{copy.size} is not equal to @p{0U}:
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_04}
 *    1. Set @p k_data to @p{jet_user_to_kernel(data, copy.size)}.
 * 6. If @p k_data is NULL and @p{copy.size} is not equal to @p{0U}:
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_04}
 *    1. Return @p{EFAULT}.
 * 7. Call @p begin_use() with the arguments @p id, @p{JET_FILE_READ} and the
 *    address of @p open, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_05}
 * 8. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_READ_01}
 *    1. Call @p{open.volume->system->read()} with the address of @p open,
 *       @p k_data and the address of @p copy, and store the result in @p ret.
 *    2. Call @p end_use() with the arguments @p id and the address of @p open.
 *    3. Set @p{k_part->size} to @p{copy.size}.
 * 9. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_READ_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_05}
 *
 * @calls
 * - jet_user_to_kernel()
 * - begin_use()
 * - `open.volume->system->read()` (indirect)
 * - end_use()
 */
int32_t jet_file_read(uint32_t id, void* JET_USER data,
    jet_file_part_t* JET_USER part)
{
    jet_file_part_t* JET_KUSER k_part = jet_user_to_kernel_typed(part);
    char* JET_KUSER k_data = NULL;
    jet_open_file_t open;
    jet_file_part_t copy;
    int32_t ret;

    if (k_part == NULL) {
        return EFAULT;
    }

    // The partition may change it meanwhile.
    copy = *k_part;
    if (copy.size != 0U) {
        k_data = jet_user_to_kernel(data, copy.size);
    }
    if ((k_data == NULL) && (copy.size != 0U)) {
        return EFAULT;
    }

    ret = begin_use(id, JET_FILE_READ, &open);
    if (ret == EOK) {
        ret = open.volume->system->read(&open, k_data, &copy);
        end_use(id, &open);
        k_part->size = copy.size;
    }

    return ret;
}

/**
 * @funcname jet_file_write
 *
 * @description
 * Writes a part of an open file of the current partition (a syscall).
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the open file, from jet_file_open().}
 * @row{data, const void * JET_USER, [in] Partition address of the bytes.}
 * @row{part, jet_file_part_t * JET_USER, [in,out] Partition address of the
 *   part: which one it is, and then what was written.}
 * @endtable
 *
 * @return EOK; EFAULT if part or data is not a partition address; EBADF if the
 *         partition has no such file open for this; an error number of the file
 *         system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{copy, jet_file_part_t, A copy of the part}
 * @row{k_data, const char *, Kernel address of data, or NULL}
 * @row{k_part, jet_file_part_t *, Kernel address of part, or NULL}
 * @row{open, jet_open_file_t, The copy of the open file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_WRITE_01}: If the partition has the file open
 *   for writing, @p jet_file_write() shall let the file system write the bytes
 *   at @p data to the part of the file, store which part that was at @p part
 *   and return its result.
 *   @traced_from{SRQ_JET_FILE_011, SRQ_JET_FILE_013}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_WRITE_01, LLRQ_VOLUME_JET_FILE_WRITE_02}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_WRITE_02}: If the partition may not write at
 *   @p{part}, or the part has bytes and the partition may not read all of them
 *   at @p{data}, @p jet_file_write() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016, SRQ_JET_MEM_017}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_WRITE_03, LLRQ_VOLUME_JET_FILE_WRITE_04}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_WRITE_03}: If the partition has no file with
 *   the number @p id open for writing, @p jet_file_write() shall return
 *   @p{EBADF}.
 *   @traced_from{SRQ_JET_FILE_009}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_WRITE_05}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_WRITE_01}: If @p begin_use() returns @p{EOK}
 *   for @p id and @p{JET_FILE_WRITE}, @p jet_file_write() shall call the
 *   function @p write of the file system of the volume once with the copy of
 *   the open file, the kernel address of @p data and a copy of the part, then
 *   call @p end_use() once, store the copy of the part at @p{part} and return
 *   the result of the function.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_WRITE_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_WRITE_02}: If @p size of the part is 0,
 *   @p jet_file_write() shall give that function NULL as the address without
 *   looking at @p{data}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_WRITE_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_WRITE_03}: If @p jet_user_to_kernel_typed()
 *   returns NULL for @p{part}, @p jet_file_write() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_WRITE_02}
 * - @llrid{LLRQ_VOLUME_JET_FILE_WRITE_04}: If @p size of the part is not 0, and
 *   @p jet_user_to_kernel_ro() returns NULL for @p data and this size,
 *   @p jet_file_write() shall return @p{EFAULT} without writing.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_WRITE_02}
 * - @llrid{LLRQ_VOLUME_JET_FILE_WRITE_05}: If @p begin_use() does not return
 *   @p{EOK}, @p jet_file_write() shall return its result without writing.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_WRITE_03}
 *
 * @design
 * 1. Set @p k_part to @p{jet_user_to_kernel_typed(part)}.
 *    @llrref{LLRQ_VOLUME_JET_FILE_WRITE_03}
 * 2. Set @p k_data to @p NULL. @llrref{LLRQ_VOLUME_JET_FILE_WRITE_02}
 * 3. If @p k_part is NULL: @llrref{LLRQ_VOLUME_JET_FILE_WRITE_03}
 *    1. Return @p{EFAULT}.
 * 4. Set @p copy to @p{*k_part}. @llrref{LLRQ_VOLUME_JET_FILE_WRITE_01}
 * 5. If @p{copy.size} is not equal to @p{0U}:
 *    @llrref{LLRQ_VOLUME_JET_FILE_WRITE_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_WRITE_04}
 *    1. Set @p k_data to @p{jet_user_to_kernel_ro(data, copy.size)}.
 * 6. If @p k_data is NULL and @p{copy.size} is not equal to @p{0U}:
 *    @llrref{LLRQ_VOLUME_JET_FILE_WRITE_04}
 *    1. Return @p{EFAULT}.
 * 7. Call @p begin_use() with the arguments @p id, @p{JET_FILE_WRITE} and the
 *    address of @p open, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_WRITE_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_WRITE_05}
 * 8. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_WRITE_01}
 *    1. Call @p{open.volume->system->write()} with the address of @p open,
 *       @p k_data and the address of @p copy, and store the result in @p ret.
 *    2. Call @p end_use() with the arguments @p id and the address of @p open.
 *    3. Set @p{*k_part} to @p copy.
 * 9. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_WRITE_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_WRITE_05}
 *
 * @calls
 * - jet_user_to_kernel()
 * - jet_user_to_kernel_ro()
 * - begin_use()
 * - `open.volume->system->write()` (indirect)
 * - end_use()
 */
int32_t jet_file_write(uint32_t id, const void* JET_USER data,
    jet_file_part_t* JET_USER part)
{
    jet_file_part_t* JET_KUSER k_part = jet_user_to_kernel_typed(part);
    const char* JET_KUSER k_data = NULL;
    jet_open_file_t open;
    jet_file_part_t copy;
    int32_t ret;

    if (k_part == NULL) {
        return EFAULT;
    }

    // As in jet_file_read().
    copy = *k_part;
    if (copy.size != 0U) {
        k_data = jet_user_to_kernel_ro(data, copy.size);
    }
    if ((k_data == NULL) && (copy.size != 0U)) {
        return EFAULT;
    }

    ret = begin_use(id, JET_FILE_WRITE, &open);
    if (ret == EOK) {
        ret = open.volume->system->write(&open, k_data, &copy);
        end_use(id, &open);
        *k_part = copy;
    }

    return ret;
}

/**
 * @funcname jet_file_resize
 *
 * @description
 * Gives an open file of the current partition another size (a syscall).
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the open file, from jet_file_open().}
 * @row{size, uint64_t, [in] The new size, in bytes.}
 * @endtable
 *
 * @return EOK; EBADF if the partition has no such file open for writing; an
 *         error number of the file system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{open, jet_open_file_t, The copy of the open file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_RESIZE_01}: If the partition has the file open
 *   for writing, @p jet_file_resize() shall let the file system give it the
 *   size @p size and return its result.
 *   @traced_from{SRQ_JET_FILE_014}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_RESIZE_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_RESIZE_02}: If the partition has no file with
 *   the number @p id open for writing, @p jet_file_resize() shall return
 *   @p{EBADF}.
 *   @traced_from{SRQ_JET_FILE_009}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_RESIZE_02}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_RESIZE_01}: If @p begin_use() returns @p{EOK}
 *   for @p id and @p{JET_FILE_WRITE}, @p jet_file_resize() shall call the
 *   function @p resize of the file system of the volume once with the copy of
 *   the open file and @p size, then call @p end_use() once, and return the
 *   result of the function.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_RESIZE_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_RESIZE_02}: If @p begin_use() does not return
 *   @p{EOK}, @p jet_file_resize() shall return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_RESIZE_02}
 *
 * @design
 * 1. Call @p begin_use() with the arguments @p id, @p{JET_FILE_WRITE} and the
 *    address of @p open, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_RESIZE_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_RESIZE_02}
 * 2. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_RESIZE_01}
 *    1. Call @p{open.volume->system->resize()} with the address of @p open and
 *       @p size, and store the result in @p ret.
 *    2. Call @p end_use() with the arguments @p id and the address of @p open.
 * 3. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_RESIZE_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_RESIZE_02}
 *
 * @calls
 * - begin_use()
 * - `open.volume->system->resize()` (indirect)
 * - end_use()
 */
int32_t jet_file_resize(uint32_t id, uint64_t size)
{
    jet_open_file_t open;
    int32_t ret = begin_use(id, JET_FILE_WRITE, &open);

    if (ret == EOK) {
        ret = open.volume->system->resize(&open, size);
        end_use(id, &open);
    }

    return ret;
}

/**
 * @funcname jet_file_sync
 *
 * @description
 * Waits until everything that was written to an open file of the current
 * partition is where it stays (a syscall).
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the open file, from jet_file_open().}
 * @endtable
 *
 * @return EOK; EBADF if the partition has no such file open; an error number of
 *         the file system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{open, jet_open_file_t, The copy of the open file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_SYNC_01}: If the partition has the file open,
 *   @p jet_file_sync() shall return as soon as the file system has stored its
 *   contents, with the result of the file system.
 *   @traced_from{SRQ_JET_FILE_019}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_SYNC_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_SYNC_02}: If the partition has no file with the
 *   number @p id open, @p jet_file_sync() shall return @p{EBADF}.
 *   @traced_from{SRQ_JET_FILE_009}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_SYNC_02}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_SYNC_01}: If @p begin_use() returns @p{EOK} for
 *   @p id and 0, @p jet_file_sync() shall call the function @p sync of the file
 *   system of the volume once with the copy of the open file, then call
 *   @p end_use() once, and return the result of the function.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_SYNC_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_SYNC_02}: If @p begin_use() does not return
 *   @p{EOK}, @p jet_file_sync() shall return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_SYNC_02}
 *
 * @design
 * 1. Call @p begin_use() with the arguments @p id, @p{0U} and the address of
 *    @p open, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_SYNC_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_SYNC_02}
 * 2. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_SYNC_01}
 *    1. Call @p{open.volume->system->sync()} with the address of @p open, and
 *       store the result in @p ret.
 *    2. Call @p end_use() with the arguments @p id and the address of @p open.
 * 3. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_SYNC_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_SYNC_02}
 *
 * @calls
 * - begin_use()
 * - `open.volume->system->sync()` (indirect)
 * - end_use()
 */
int32_t jet_file_sync(uint32_t id)
{
    jet_open_file_t open;
    int32_t ret = begin_use(id, 0U, &open);

    if (ret == EOK) {
        ret = open.volume->system->sync(&open);
        end_use(id, &open);
    }

    return ret;
}

/**
 * @funcname jet_file_get_status
 *
 * @description
 * Tells what an open file of the current partition is like (a syscall).
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the open file, from jet_file_open().}
 * @row{status, jet_file_status_t * JET_USER, [out] Partition address at which
 *   the status is stored.}
 * @endtable
 *
 * @return EOK; EFAULT if status is not a partition address; EBADF if the
 *         partition has no such file open; an error number of the file system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_status, jet_file_status_t *, Kernel address of status, or NULL}
 * @row{open, jet_open_file_t, The copy of the open file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_GET_STATUS_01}: If the partition has the file
 *   open, @p jet_file_get_status() shall let the file system store its status
 *   at @p{status}, store @p id as the number of the open file there and return
 *   the result of the file system.
 *   @traced_from{SRQ_JET_FILE_017}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_GET_STATUS_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_GET_STATUS_02}: If the partition may not write
 *   at @p{status}, @p jet_file_get_status() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_GET_STATUS_02}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_GET_STATUS_03}: If the partition has no file
 *   with the number @p id open, @p jet_file_get_status() shall return
 *   @p{EBADF}.
 *   @traced_from{SRQ_JET_FILE_009}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_GET_STATUS_03}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_GET_STATUS_01}: If @p begin_use() returns
 *   @p{EOK} for @p id and 0, @p jet_file_get_status() shall call the function
 *   @p get_status of the file system of the volume once with the copy of the
 *   open file and the kernel address of @p{status}, then call @p end_use()
 *   once, set @p id of the status to @p id and return the result of the
 *   function.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_GET_STATUS_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_GET_STATUS_02}: If
 *   @p jet_user_to_kernel_typed() returns NULL for @p{status},
 *   @p jet_file_get_status() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_GET_STATUS_02}
 * - @llrid{LLRQ_VOLUME_JET_FILE_GET_STATUS_03}: If @p begin_use() does not
 *   return @p{EOK}, @p jet_file_get_status() shall return its result without
 *   writing.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_GET_STATUS_03}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_VOLUME_JET_FILE_GET_STATUS_02}
 * 2. If @p k_status is NULL: @llrref{LLRQ_VOLUME_JET_FILE_GET_STATUS_02}
 *    1. Return @p{EFAULT}.
 * 3. Call @p begin_use() with the arguments @p id, @p{0U} and the address of
 *    @p open, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_GET_STATUS_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_GET_STATUS_03}
 * 4. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_GET_STATUS_01}
 *    1. Call @p{open.volume->system->get_status()} with the address of @p open
 *       and @p{k_status}, and store the result in @p ret.
 *    2. Call @p end_use() with the arguments @p id and the address of @p open.
 *    3. Set @p{k_status->id} to @p id.
 * 5. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_GET_STATUS_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_GET_STATUS_03}
 *
 * @calls
 * - jet_user_to_kernel()
 * - begin_use()
 * - `open.volume->system->get_status()` (indirect)
 * - end_use()
 */
int32_t jet_file_get_status(uint32_t id, jet_file_status_t* JET_USER status)
{
    jet_file_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);
    jet_open_file_t open;
    int32_t ret;

    if (k_status == NULL) {
        return EFAULT;
    }

    ret = begin_use(id, 0U, &open);
    if (ret == EOK) {
        ret = open.volume->system->get_status(&open, k_status);
        end_use(id, &open);
        k_status->id = id;
    }

    return ret;
}

/**
 * @funcname jet_file_read_directory
 *
 * @description
 * Gives a name in an open directory of the current partition (a syscall).
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The number of the open file, from jet_file_open().}
 * @row{entry, jet_file_entry_t * JET_USER, [in,out] Partition address of the
 *   entry: where to look for the next name, and then the name and the number of
 *   its file.}
 * @endtable
 *
 * @return EOK; EFAULT if entry is not a partition address; EBADF if the
 *         partition has no such directory open for reading; an error number of
 *         the file system: ENOENT after the last name.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{copy, jet_file_entry_t, A copy of the entry}
 * @row{k_entry, jet_file_entry_t *, Kernel address of entry, or NULL}
 * @row{open, jet_open_file_t, The copy of the open file}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_READ_DIRECTORY_01}: If the partition has the
 *   directory open for reading, @p jet_file_read_directory() shall let the file
 *   system look for the next name, store what it has found at @p entry and
 *   return its result.
 *   @traced_from{SRQ_JET_FILE_026}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_READ_DIRECTORY_02}: If the partition may not
 *   write at @p{entry}, @p jet_file_read_directory() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_02}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_READ_DIRECTORY_03}: If the partition has
 *   nothing with the number @p id open for reading,
 *   @p jet_file_read_directory() shall return @p{EBADF}.
 *   @traced_from{SRQ_JET_FILE_009}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_03}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_01}: If @p begin_use() returns
 *   @p{EOK} for @p id and @p{JET_FILE_READ}, @p jet_file_read_directory() shall
 *   call the function @p read_directory of the file system of the volume once
 *   with the copy of the open file and a copy of the entry, then call
 *   @p end_use() once, store the copy of the entry at @p entry and return the
 *   result of the function.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_READ_DIRECTORY_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_02}: If
 *   @p jet_user_to_kernel_typed() returns NULL for @p{entry},
 *   @p jet_file_read_directory() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_READ_DIRECTORY_02}
 * - @llrid{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_03}: If @p begin_use() does not
 *   return @p{EOK}, @p jet_file_read_directory() shall return its result
 *   without writing.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_READ_DIRECTORY_03}
 *
 * @design
 * 1. Set @p k_entry to @p{jet_user_to_kernel_typed(entry)}.
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_02}
 * 2. If @p k_entry is NULL: @llrref{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_02}
 *    1. Return @p{EFAULT}.
 * 3. Set @p copy to @p{*k_entry}.
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_01}
 * 4. Call @p begin_use() with the arguments @p id, @p{JET_FILE_READ} and the
 *    address of @p open, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_03}
 * 5. If @p ret is equal to @p{EOK}:
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_01}
 *    1. Call @p{open.volume->system->read_directory()} with the addresses of
 *       @p open and @p{copy}, and store the result in @p ret.
 *    2. Call @p end_use() with the arguments @p id and the address of @p open.
 *    3. Set @p{*k_entry} to @p copy.
 * 6. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_READ_DIRECTORY_03}
 *
 * @calls
 * - jet_user_to_kernel()
 * - begin_use()
 * - `open.volume->system->read_directory()` (indirect)
 * - end_use()
 */
int32_t jet_file_read_directory(uint32_t id, jet_file_entry_t* JET_USER entry)
{
    jet_file_entry_t* JET_KUSER k_entry = jet_user_to_kernel_typed(entry);
    jet_open_file_t open;
    jet_file_entry_t copy;
    int32_t ret;

    if (k_entry == NULL) {
        return EFAULT;
    }

    // The partition may change it meanwhile.
    copy = *k_entry;
    ret = begin_use(id, JET_FILE_READ, &open);
    if (ret == EOK) {
        ret = open.volume->system->read_directory(&open, &copy);
        end_use(id, &open);
        *k_entry = copy;
    }

    return ret;
}

/**
 * @funcname jet_file_find
 *
 * @description
 * Tells what the file or the directory with a path is like (a syscall), without
 * opening it.
 *
 * @params
 * @table
 * @row{path, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   path.}
 * @row{status, jet_file_status_t * JET_USER, [out] Partition address at which
 *   the status is stored.}
 * @endtable
 *
 * @return EOK; EFAULT if path, its bytes or status is not a partition address;
 *         ENAMETOOLONG or ENOENT for a wrong path; an error number of the file
 *         system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_path, jet_path_t, The path for the file system}
 * @row{k_status, jet_file_status_t *, Kernel address of status, or NULL}
 * @row{ret, int32_t, The result}
 * @row{use, const jet_volume_use_t *, The volume}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_FIND_01}: If the path can be taken,
 *   @p jet_file_find() shall let the file system store the status of the file
 *   with this path at @p status and return its result.
 *   @traced_from{SRQ_JET_FILE_017, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_FIND_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_FIND_02}: If the partition may not write at
 *   @p{status}, @p jet_file_find() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_FIND_02}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_FIND_03}: If the path can not be taken,
 *   @p jet_file_find() shall return the error number of @p{take_path()}.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_FIND_03}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_FIND_01}: If @p take_path() returns @p{EOK},
 *   @p jet_file_find() shall call the function @p find of the file system of
 *   the volume once with the volume, the path and the kernel address of
 *   @p{status}, and return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_FIND_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_FIND_02}: If @p jet_user_to_kernel_typed()
 *   returns NULL for @p{status}, @p jet_file_find() shall return @p{EFAULT}
 *   without calling @p{take_path()}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_FIND_02}
 * - @llrid{LLRQ_VOLUME_JET_FILE_FIND_03}: If @p jet_user_to_kernel_typed()
 *   returns an address, and @p take_path() not @p{EOK}, @p jet_file_find()
 *   shall return the result of @p{take_path()}.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_FIND_03}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_VOLUME_JET_FILE_FIND_02}
 * 2. Set @p use to @p NULL. @llrref{LLRQ_VOLUME_JET_FILE_FIND_03}
 * 3. Set @p ret to @p{EFAULT}. @llrref{LLRQ_VOLUME_JET_FILE_FIND_02}
 * 4. If @p k_status is not NULL: @llrref{LLRQ_VOLUME_JET_FILE_FIND_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_FIND_03}
 *    1. Call @p take_path() with the arguments @p path, the address of
 *       @p k_path and the address of @p use, and store the result in @p ret.
 * 5. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_FIND_01}
 *    1. Call @p{use->volume->system->find()} with the arguments
 *       @p{use->volume}, the address of @p k_path and @p{k_status}, and store
 *       the result in @p ret.
 * 6. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_FIND_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_FIND_02},
 *    @llrref{LLRQ_VOLUME_JET_FILE_FIND_03}
 *
 * @calls
 * - jet_user_to_kernel()
 * - take_path()
 * - `use->volume->system->find()` (indirect)
 */
int32_t jet_file_find(const jet_file_path_t* JET_USER path,
    jet_file_status_t* JET_USER status)
{
    jet_file_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);
    const jet_volume_use_t* use = NULL;
    jet_path_t k_path;
    int32_t ret = EFAULT;

    if (k_status != NULL) {
        ret = take_path(path, &k_path, &use);
    }
    if (ret == EOK) {
        ret = use->volume->system->find(use->volume, &k_path, k_status);
    }

    return ret;
}

/**
 * @funcname jet_file_make_directory
 *
 * @description
 * Creates a directory (a syscall).
 *
 * @params
 * @table
 * @row{path, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   path.}
 * @row{mode, uint32_t, [in] Its permission bits.}
 * @endtable
 *
 * @return EOK; EFAULT if path or its bytes are no partition addresses;
 *         ENAMETOOLONG or ENOENT for a wrong path; EROFS if the partition may
 *         only read the volume; an error number of the file system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_path, jet_path_t, The path for the file system}
 * @row{ret, int32_t, The result}
 * @row{use, const jet_volume_use_t *, The volume}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_01}: If the partition may change
 *   the volume of the path, @p jet_file_make_directory() shall let the file
 *   system create a directory there with the permission bits @p mode and return
 *   its result.
 *   @traced_from{SRQ_JET_FILE_021}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_02}: If the path can not be
 *   taken for a change, @p jet_file_make_directory() shall return the error
 *   number of @p{take_path_to_change()} and change nothing.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_002, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_02}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_01}: If @p take_path_to_change()
 *   returns @p{EOK}, @p jet_file_make_directory() shall call the function
 *   @p make_directory of the file system of the volume once with the volume,
 *   the path and the bits @p{JET_FILE_MODE_ALL} of @p{mode}, and return its
 *   result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_02}: If @p take_path_to_change()
 *   does not return @p{EOK}, @p jet_file_make_directory() shall return its
 *   result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_02}
 *
 * @design
 * 1. Set @p use to @p NULL. @llrref{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_02}
 * 2. Call @p take_path_to_change() with the arguments @p path, the address of
 *    @p k_path and the address of @p use, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_02}
 * 3. If @p ret is equal to @p{EOK}:
 *    @llrref{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_01}
 *    1. Call @p{use->volume->system->make_directory()} with the arguments
 *       @p{use->volume}, the address of @p k_path and
 *       @p{mode & JET_FILE_MODE_ALL}, and store the result in @p ret.
 * 4. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_MAKE_DIRECTORY_02}
 *
 * @calls
 * - take_path_to_change()
 * - `use->volume->system->make_directory()` (indirect)
 */
int32_t jet_file_make_directory(const jet_file_path_t* JET_USER path,
    uint32_t mode)
{
    const jet_volume_use_t* use = NULL;
    jet_path_t k_path;
    int32_t ret = take_path_to_change(path, &k_path, &use);

    if (ret == EOK) {
        ret = use->volume->system->make_directory(use->volume, &k_path,
            mode & JET_FILE_MODE_ALL);
    }

    return ret;
}

/**
 * @funcname jet_file_link
 *
 * @description
 * Gives a file one more name (a syscall).
 *
 * @params
 * @table
 * @row{from, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   path of the file.}
 * @row{to, const jet_file_path_t * JET_USER, [in] Partition address of the new
 *   path.}
 * @endtable
 *
 * @return EOK; EFAULT if the paths or their bytes are no partition addresses;
 *         ENAMETOOLONG or ENOENT for a wrong path; EROFS if the partition may
 *         only read one of the volumes; EXDEV if there are two; an error number
 *         of the file system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_paths, jet_path_t[2], The paths for the file system}
 * @row{ret, int32_t, The result}
 * @row{use, const jet_volume_use_t *, The volume}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_LINK_01}: If both paths are on one volume that
 *   the partition may change, @p jet_file_link() shall let the file system give
 *   the file with the path @p from also the path @p to and return its result.
 *   @traced_from{SRQ_JET_FILE_024}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_LINK_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_LINK_02}: If the paths can not be taken for a
 *   change, @p jet_file_link() shall return the error number of
 *   @p{take_two_paths()} and change nothing.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_002, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_LINK_02}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_LINK_01}: If @p take_two_paths() returns
 *   @p{EOK}, @p jet_file_link() shall call the function @p link of the file
 *   system of the volume once with the volume and both paths, and return its
 *   result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_LINK_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_LINK_02}: If @p take_two_paths() does not
 *   return @p{EOK}, @p jet_file_link() shall return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_LINK_02}
 *
 * @design
 * 1. Set @p use to @p NULL. @llrref{LLRQ_VOLUME_JET_FILE_LINK_02}
 * 2. Call @p take_two_paths() with the arguments @p from, @p to, @p k_paths and
 *    the address of @p use, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_LINK_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_LINK_02}
 * 3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_LINK_01}
 *    1. Call @p{use->volume->system->link()} with the arguments
 *       @p{use->volume}, the address of @p{k_paths[0]} and the address of
 *       @p{k_paths[1]}, and store the result in @p ret.
 * 4. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_LINK_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_LINK_02}
 *
 * @calls
 * - take_two_paths()
 * - `use->volume->system->link()` (indirect)
 */
int32_t jet_file_link(const jet_file_path_t* JET_USER from,
    const jet_file_path_t* JET_USER to)
{
    const jet_volume_use_t* use = NULL;
    jet_path_t k_paths[2];
    int32_t ret = take_two_paths(from, to, k_paths, &use);

    if (ret == EOK) {
        ret = use->volume->system->link(use->volume, &k_paths[0], &k_paths[1]);
    }

    return ret;
}

/**
 * @funcname jet_file_remove
 *
 * @description
 * Removes a name of a file, or an empty directory (a syscall).
 *
 * @params
 * @table
 * @row{path, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   path.}
 * @row{is_directory, pok_bool_t, [in] TRUE for a directory, FALSE for a file.}
 * @endtable
 *
 * @return EOK; EFAULT if path or its bytes are no partition addresses;
 *         ENAMETOOLONG or ENOENT for a wrong path; EROFS if the partition may
 *         only read the volume; an error number of the file system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_path, jet_path_t, The path for the file system}
 * @row{ret, int32_t, The result}
 * @row{use, const jet_volume_use_t *, The volume}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_REMOVE_01}: If the partition may change the
 *   volume of the path, @p jet_file_remove() shall let the file system remove
 *   the directory with this path if @p is_directory is true, or else the name
 *   of a file, and return its result.
 *   @traced_from{SRQ_JET_FILE_022}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_REMOVE_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_REMOVE_02}: If the path can not be taken for a
 *   change, @p jet_file_remove() shall return the error number of
 *   @p{take_path_to_change()} and change nothing.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_002, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_REMOVE_02}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_REMOVE_01}: If @p take_path_to_change() returns
 *   @p{EOK}, @p jet_file_remove() shall call the function @p remove of the file
 *   system of the volume once with the volume, the path and @p{is_directory},
 *   and return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_REMOVE_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_REMOVE_02}: If @p take_path_to_change() does
 *   not return @p{EOK}, @p jet_file_remove() shall return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_REMOVE_02}
 *
 * @design
 * 1. Set @p use to @p NULL. @llrref{LLRQ_VOLUME_JET_FILE_REMOVE_02}
 * 2. Call @p take_path_to_change() with the arguments @p path, the address of
 *    @p k_path and the address of @p use, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_REMOVE_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_REMOVE_02}
 * 3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_REMOVE_01}
 *    1. Call @p{use->volume->system->remove()} with the arguments
 *       @p{use->volume}, the address of @p k_path and @p is_directory, and
 *       store the result in @p ret.
 * 4. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_REMOVE_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_REMOVE_02}
 *
 * @calls
 * - take_path_to_change()
 * - `use->volume->system->remove()` (indirect)
 */
int32_t jet_file_remove(const jet_file_path_t* JET_USER path,
    pok_bool_t is_directory)
{
    const jet_volume_use_t* use = NULL;
    jet_path_t k_path;
    int32_t ret = take_path_to_change(path, &k_path, &use);

    if (ret == EOK) {
        ret = use->volume->system->remove(use->volume, &k_path,
            is_directory);
    }

    return ret;
}

/**
 * @funcname jet_file_rename
 *
 * @description
 * Gives a file or a directory another path (a syscall).
 *
 * @params
 * @table
 * @row{from, const jet_file_path_t * JET_USER, [in] Partition address of the
 *   path of the file.}
 * @row{to, const jet_file_path_t * JET_USER, [in] Partition address of the new
 *   path.}
 * @endtable
 *
 * @return EOK; EFAULT if the paths or their bytes are no partition addresses;
 *         ENAMETOOLONG or ENOENT for a wrong path; EROFS if the partition may
 *         only read one of the volumes; EXDEV if there are two; an error number
 *         of the file system.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_paths, jet_path_t[2], The paths for the file system}
 * @row{ret, int32_t, The result}
 * @row{use, const jet_volume_use_t *, The volume}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VOLUME_JET_FILE_RENAME_01}: If both paths are on one volume
 *   that the partition may change, @p jet_file_rename() shall let the file
 *   system give the file or the directory with the path @p from the path @p to
 *   instead and return its result.
 *   @traced_from{SRQ_JET_FILE_025}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_RENAME_01}
 * - @hlrid{HLRQ_VOLUME_JET_FILE_RENAME_02}: If the paths can not be taken for a
 *   change, @p jet_file_rename() shall return the error number of
 *   @p{take_two_paths()} and change nothing.
 *   @traced_from{SRQ_JET_FILE_001, SRQ_JET_FILE_002, SRQ_JET_FILE_020}
 *   @traces_to{LLRQ_VOLUME_JET_FILE_RENAME_02}
 *
 * @llr
 * - @llrid{LLRQ_VOLUME_JET_FILE_RENAME_01}: If @p take_two_paths() returns
 *   @p{EOK}, @p jet_file_rename() shall call the function @p rename of the file
 *   system of the volume once with the volume and both paths, and return its
 *   result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_RENAME_01}
 * - @llrid{LLRQ_VOLUME_JET_FILE_RENAME_02}: If @p take_two_paths() does not
 *   return @p{EOK}, @p jet_file_rename() shall return its result.
 *   @traced_from{HLRQ_VOLUME_JET_FILE_RENAME_02}
 *
 * @design
 * 1. Set @p use to @p NULL. @llrref{LLRQ_VOLUME_JET_FILE_RENAME_02}
 * 2. Call @p take_two_paths() with the arguments @p from, @p to, @p k_paths and
 *    the address of @p use, and store the result in @p ret.
 *    @llrref{LLRQ_VOLUME_JET_FILE_RENAME_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_RENAME_02}
 * 3. If @p ret is equal to @p{EOK}: @llrref{LLRQ_VOLUME_JET_FILE_RENAME_01}
 *    1. Call @p{use->volume->system->rename()} with the arguments
 *       @p{use->volume}, the address of @p{k_paths[0]} and the address of
 *       @p{k_paths[1]}, and store the result in @p ret.
 * 4. Return @p ret. @llrref{LLRQ_VOLUME_JET_FILE_RENAME_01},
 *    @llrref{LLRQ_VOLUME_JET_FILE_RENAME_02}
 *
 * @calls
 * - take_two_paths()
 * - `use->volume->system->rename()` (indirect)
 */
int32_t jet_file_rename(const jet_file_path_t* JET_USER from,
    const jet_file_path_t* JET_USER to)
{
    const jet_volume_use_t* use = NULL;
    jet_path_t k_paths[2];
    int32_t ret = take_two_paths(from, to, k_paths, &use);

    if (ret == EOK) {
        ret = use->volume->system->rename(use->volume, &k_paths[0],
            &k_paths[1]);
    }

    return ret;
}
