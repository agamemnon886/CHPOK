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
 * Modified by Kirill Brazhnikov, 2027-01-02: the member purpose of a
 * jet_shm_part_t was named access.
 */

// mmap() of libc.

/*
	MISRA C:2025 Rule 11.4 and Rule 11.6 deviation (this file): the kernel
	gives the address of a mapping as an integer.
*/

/**
 * @file
 * mmap().
 */

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "file_internal.h"

/**
 * @funcname check_kind
 *
 * @description
 * Checks whether mmap() supports a kind of mapping: only one that the
 * partitions share, at an address that the kernel chooses, for reading and
 * writing.
 *
 * @params
 * @table
 * @row{prot, unsigned int, [in] The access that is wanted.}
 * @row{flags, unsigned int, [in] The flags of the mapping.}
 * @endtable
 *
 * @return 0; EINVAL if the flags name no kind of mapping, or two; ENOTSUP for
 *         one that is not supported.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{sharing, const unsigned int, Whether the mapping is shared or private}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MMAP_CHECK_KIND_01}: If @p flags is @p{MAP_SHARED} and
 *   @p prot has at most the bits @p{PROT_READ} and @p{PROT_WRITE},
 *   @p check_kind() shall return 0.
 *   @traced_from{SRQ_LIBC_FILE_003}
 *   @traces_to{LLRQ_LIBC_MMAP_CHECK_KIND_03}
 * - @hlrid{HLRQ_LIBC_MMAP_CHECK_KIND_02}: If @p flags has neither
 *   @p{MAP_SHARED} nor @p{MAP_PRIVATE}, or both, @p check_kind() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_FILE_003}
 *   @traces_to{LLRQ_LIBC_MMAP_CHECK_KIND_01}
 * - @hlrid{HLRQ_LIBC_MMAP_CHECK_KIND_03}: If @p flags has one of them, but is
 *   not @p{MAP_SHARED} alone, or @p prot has other bits, @p check_kind() shall
 *   return @p{ENOTSUP}.
 *   @traced_from{SRQ_LIBC_FILE_003}
 *   @traces_to{LLRQ_LIBC_MMAP_CHECK_KIND_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MMAP_CHECK_KIND_01}: If @p flags has not exactly one of
 *   the bits @p{MAP_SHARED} and @p{MAP_PRIVATE}, @p check_kind() shall return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_MMAP_CHECK_KIND_02}
 * - @llrid{LLRQ_LIBC_MMAP_CHECK_KIND_02}: If @p flags has exactly one of these
 *   bits, but is not equal to @p{MAP_SHARED}, or @p prot has a bit that is not
 *   in @p{PROT_SUPPORTED}, @p check_kind() shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_LIBC_MMAP_CHECK_KIND_03}
 * - @llrid{LLRQ_LIBC_MMAP_CHECK_KIND_03}: If @p flags is equal to
 *   @p{MAP_SHARED} and @p prot has only bits of @p{PROT_SUPPORTED}, or none,
 *   @p check_kind() shall return 0.
 *   @traced_from{HLRQ_LIBC_MMAP_CHECK_KIND_01}
 *
 * @design
 * 1. Set @p sharing to @p{flags & ((unsigned int) MAP_SHARED | (unsigned int)
 *    MAP_PRIVATE)}. @llrref{LLRQ_LIBC_MMAP_CHECK_KIND_01}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_MMAP_CHECK_KIND_03}
 * 3. If @p sharing is not equal to @p{(unsigned int) MAP_SHARED} and not equal
 *    to @p{(unsigned int) MAP_PRIVATE}: @llrref{LLRQ_LIBC_MMAP_CHECK_KIND_01}
 *    1. Set @p error to @p{EINVAL}.
 * 4. Otherwise, if @p flags is not equal to @p{(unsigned int) MAP_SHARED} or
 *    @p{(prot & ~PROT_SUPPORTED)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_MMAP_CHECK_KIND_02}
 *    1. Set @p error to @p{ENOTSUP}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_MMAP_CHECK_KIND_01},
 *    @llrref{LLRQ_LIBC_MMAP_CHECK_KIND_02},
 *    @llrref{LLRQ_LIBC_MMAP_CHECK_KIND_03}
 *
 * @calls
 * None.
 */
static int check_kind(unsigned int prot, unsigned int flags)
{
    const unsigned int sharing =
        flags & ((unsigned int) MAP_SHARED | (unsigned int) MAP_PRIVATE);
    int error = 0;

    if ((sharing != (unsigned int) MAP_SHARED) &&
        (sharing != (unsigned int) MAP_PRIVATE)) {
        error = EINVAL;
    } else if ((flags != (unsigned int) MAP_SHARED) ||
               ((prot & ~PROT_SUPPORTED) != 0U)) {
        // A private or an anonymous mapping, a fixed address, or code.
        error = ENOTSUP;
    } else {
        // All of it is supported.
    }

    return error;
}

/**
 * @funcname check_descriptor
 *
 * @description
 * Checks whether what a descriptor refers to can be mapped for an access.
 *
 * @params
 * @table
 * @row{descriptor, const __libc_descriptor_t *, [in] What the descriptor refers
 *   to.}
 * @row{prot, unsigned int, [in] The access that is wanted.}
 * @endtable
 *
 * @return 0; EBADF if the descriptor is not open; ENODEV if it is no shared
 *         memory object; EACCES if it is only open for reading.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_01}: If @p descriptor refers to a
 *   shared memory object and is open for writing, or @p prot has not
 *   @p{PROT_WRITE}, @p check_descriptor() shall return 0.
 *   @traced_from{SRQ_LIBC_FILE_003}
 *   @traces_to{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_04}
 * - @hlrid{HLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_02}: If @p descriptor is not open,
 *   @p check_descriptor() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_FILE_003}
 *   @traces_to{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_01}
 * - @hlrid{HLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_03}: If @p descriptor refers to
 *   something else than a shared memory object, @p check_descriptor() shall
 *   return @p{ENODEV}.
 *   @traced_from{SRQ_LIBC_FILE_003}
 *   @traces_to{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_02}
 * - @hlrid{HLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_04}: If @p descriptor refers to a
 *   shared memory object and is only open for reading, and @p prot has
 *   @p{PROT_WRITE}, @p check_descriptor() shall return @p{EACCES}.
 *   @traced_from{SRQ_LIBC_FILE_003}
 *   @traces_to{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_01}: If the @p type of @p descriptor
 *   is @p{DESCRIPTOR_FREE}, @p check_descriptor() shall return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_02}
 * - @llrid{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_02}: If the @p type of @p descriptor
 *   is neither @p{DESCRIPTOR_FREE} nor @p{DESCRIPTOR_SHM},
 *   @p check_descriptor() shall return @p{ENODEV}.
 *   @traced_from{HLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_03}
 * - @llrid{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_03}: If the @p type of @p descriptor
 *   is @p{DESCRIPTOR_SHM}, @p prot has the bit @p{PROT_WRITE} and @p may_write
 *   of @p descriptor is false, @p check_descriptor() shall return @p{EACCES}.
 *   @traced_from{HLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_04}
 * - @llrid{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_04}: If the @p type of @p descriptor
 *   is @p{DESCRIPTOR_SHM}, and @p prot has not the bit @p{PROT_WRITE} or
 *   @p may_write of @p descriptor is true, @p check_descriptor() shall return
 *   0.
 *   @traced_from{HLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_01}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_04}
 * 2. If @p{descriptor->type} is equal to @p{DESCRIPTOR_FREE}:
 *    @llrref{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_01}
 *    1. Set @p error to @p{EBADF}.
 * 3. Otherwise, if @p{descriptor->type} is not equal to @p{DESCRIPTOR_SHM}:
 *    @llrref{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_02}
 *    1. Set @p error to @p{ENODEV}.
 * 4. Otherwise, if @p{(prot & (unsigned int) PROT_WRITE)} is not equal to
 *    @p{0U} and @p{descriptor->may_write} is false:
 *    @llrref{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_03}
 *    1. Set @p error to @p{EACCES}.
 * 5. Return @p error. @llrref{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_01},
 *    @llrref{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_02},
 *    @llrref{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_03},
 *    @llrref{LLRQ_LIBC_MMAP_CHECK_DESCRIPTOR_04}
 *
 * @calls
 * None.
 */
static int check_descriptor(const __libc_descriptor_t *descriptor,
                            unsigned int prot)
{
    int error = 0;

    if (descriptor->type == DESCRIPTOR_FREE) {
        error = EBADF;
    } else if (descriptor->type != DESCRIPTOR_SHM) {
        error = ENODEV;
    } else if (((prot & (unsigned int) PROT_WRITE) != 0U) &&
               !descriptor->may_write) {
        error = EACCES;
    } else {
        // A shared memory object that is open for this access.
    }

    return error;
}

/**
 * @funcname mmap
 *
 * @description
 * Maps a part of a shared memory object (POSIX). A partition sees the memory
 * from its start: mmap() only tells it the address, which depends on the
 * access. So two mappings of the same part with the same access have the same
 * address.
 *
 * The profile has no function that ends a mapping. It lasts until the partition
 * stops, and as long as there is one, the object can't become smaller.
 *
 * @params
 * @table
 * @row{addr, void *, [in] A wish for the address, not used.}
 * @row{len, size_t, [in] The length of the part, in bytes.}
 * @row{prot, int, [in] The access: PROT_NONE, or PROT_READ, PROT_WRITE or
 *   both.}
 * @row{flags, int, [in] The kind of the mapping: MAP_SHARED.}
 * @row{fildes, int, [in] The descriptor of the object.}
 * @row{off, off_t, [in] Where the part begins: a multiple of PAGESIZE.}
 * @endtable
 *
 * @return The address, or MAP_FAILED with the error number in errno: EINVAL,
 *         ENOTSUP, EBADF, ENODEV, EACCES or ENXIO.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, uintptr_t, The address that the kernel gives}
 * @row{descriptor, const __libc_descriptor_t, What the descriptor refers to}
 * @row{error, int, The error number, or 0}
 * @row{part, jet_shm_part_t, The part of the object, for the kernel}
 * @row{result, void *, The result}
 * @row{wanted, const unsigned int, The access}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MMAP_MMAP_01}: If @p fildes is the descriptor of a shared
 *   memory object that is open for the access @p prot, @p flags is
 *   @p{MAP_SHARED}, and the object has @p len bytes from @p off on, or its last
 *   page has them, @p mmap() shall return an address at which the partition can
 *   access them as @p prot says: read and write them with @p{PROT_WRITE}, only
 *   read them with @p{PROT_READ}, and neither with @p{PROT_NONE}.
 *   @traced_from{SRQ_LIBC_FILE_003}
 *   @traces_to{LLRQ_LIBC_MMAP_MMAP_04, LLRQ_LIBC_MMAP_MMAP_05}
 * - @hlrid{HLRQ_LIBC_MMAP_MMAP_02}: If @p len is 0, @p off is negative or no
 *   multiple of 4096, or @p flags names no kind of mapping, or two, @p mmap()
 *   shall set @p errno to @p{EINVAL} and return @p{MAP_FAILED}.
 *   @traced_from{SRQ_LIBC_FILE_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MMAP_MMAP_01, LLRQ_LIBC_MMAP_MMAP_02}
 * - @hlrid{HLRQ_LIBC_MMAP_MMAP_03}: If @p flags has @p{MAP_PRIVATE},
 *   @p{MAP_FIXED} or @p{MAP_ANONYMOUS}, or @p prot has @p{PROT_EXEC}, @p mmap()
 *   shall set @p errno to @p{ENOTSUP} and return @p{MAP_FAILED}.
 *   @traced_from{SRQ_LIBC_FILE_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MMAP_MMAP_02}
 * - @hlrid{HLRQ_LIBC_MMAP_MMAP_04}: If @p fildes is not an open descriptor,
 *   @p mmap() shall set @p errno to @p{EBADF} and return @p{MAP_FAILED}.
 *   @traced_from{SRQ_LIBC_FILE_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MMAP_MMAP_03}
 * - @hlrid{HLRQ_LIBC_MMAP_MMAP_05}: If @p fildes refers to no shared memory
 *   object, @p mmap() shall set @p errno to @p{ENODEV} and return
 *   @p{MAP_FAILED}.
 *   @traced_from{SRQ_LIBC_FILE_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MMAP_MMAP_03}
 * - @hlrid{HLRQ_LIBC_MMAP_MMAP_06}: If @p prot has @p{PROT_WRITE}, but
 *   @p fildes is only open for reading, @p mmap() shall set @p errno to
 *   @p{EACCES} and return @p{MAP_FAILED}.
 *   @traced_from{SRQ_LIBC_FILE_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MMAP_MMAP_03}
 * - @hlrid{HLRQ_LIBC_MMAP_MMAP_07}: If the part is not in the object, @p mmap()
 *   shall set @p errno to @p{ENXIO} and return @p{MAP_FAILED}.
 *   @traced_from{SRQ_LIBC_FILE_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MMAP_MMAP_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MMAP_MMAP_01}: If @p len is 0, or @p off is negative or
 *   not a multiple of @p{PAGESIZE}, @p mmap() shall call @p{__libc_result()}
 *   with @p{EINVAL} and return @p{MAP_FAILED}.
 *   @traced_from{HLRQ_LIBC_MMAP_MMAP_02}
 * - @llrid{LLRQ_LIBC_MMAP_MMAP_02}: If @p len is not 0, @p off is a multiple of
 *   @p{PAGESIZE} that is not negative, and @p check_kind() does not return 0
 *   for @p prot and @p{flags}, @p mmap() shall call @p{__libc_result()} with
 *   its result and return @p{MAP_FAILED}.
 *   @traced_from{HLRQ_LIBC_MMAP_MMAP_02, HLRQ_LIBC_MMAP_MMAP_03}
 * - @llrid{LLRQ_LIBC_MMAP_MMAP_03}: If these checks pass and
 *   @p check_descriptor() does not return 0 for the result of
 *   @p{__libc_descriptor_get()} for @p{fildes}, and @p{prot}, @p mmap() shall
 *   call @p{__libc_result()} with its result and return @p{MAP_FAILED}.
 *   @traced_from{HLRQ_LIBC_MMAP_MMAP_04, HLRQ_LIBC_MMAP_MMAP_05,
 *     HLRQ_LIBC_MMAP_MMAP_06}
 * - @llrid{LLRQ_LIBC_MMAP_MMAP_04}: If these checks pass, @p mmap() shall call
 *   @p jet_shm_map() once with the @p object of the descriptor, a part with the
 *   @p offset @p{off}, the @p length @p len and, as its @p{purpose},
 *   @p{JET_SHM_MAP_WRITE} if @p prot has @p{PROT_WRITE}, @p{JET_SHM_MAP_READ}
 *   if @p prot is @p{PROT_READ} and @p{JET_SHM_MAP_NONE} if @p prot is
 *   @p{PROT_NONE}, and the address of a variable.
 *   @traced_from{HLRQ_LIBC_MMAP_MMAP_01}
 * - @llrid{LLRQ_LIBC_MMAP_MMAP_05}: If @p jet_shm_map() returns 0, @p mmap()
 *   shall return the address that it has stored in this variable.
 *   @traced_from{HLRQ_LIBC_MMAP_MMAP_01}
 * - @llrid{LLRQ_LIBC_MMAP_MMAP_06}: If @p jet_shm_map() does not return 0,
 *   @p mmap() shall call @p{__libc_result()} with its result and return
 *   @p{MAP_FAILED}.
 *   @traced_from{HLRQ_LIBC_MMAP_MMAP_07}
 *
 * @design
 * 1. Set @p descriptor to @p{__libc_descriptor_get(fildes)}.
 *    @llrref{LLRQ_LIBC_MMAP_MMAP_03}, @llrref{LLRQ_LIBC_MMAP_MMAP_04}
 * 2. Set @p wanted to @p{(unsigned int) prot}. @llrref{LLRQ_LIBC_MMAP_MMAP_02},
 *    @llrref{LLRQ_LIBC_MMAP_MMAP_03}, @llrref{LLRQ_LIBC_MMAP_MMAP_04}
 * 3. Set @p result to @p{MAP_FAILED}. @llrref{LLRQ_LIBC_MMAP_MMAP_01},
 *    @llrref{LLRQ_LIBC_MMAP_MMAP_02}, @llrref{LLRQ_LIBC_MMAP_MMAP_03},
 *    @llrref{LLRQ_LIBC_MMAP_MMAP_06}
 * 4. Set @p address to @p{0U}. @llrref{LLRQ_LIBC_MMAP_MMAP_04}
 * 5. Set @p error to @p{check_kind(wanted, (unsigned int) flags)}.
 *    @llrref{LLRQ_LIBC_MMAP_MMAP_02}
 * 6. If @p len is equal to @p{0U}, @p off is less than @p{0} or
 *    @p{(off % PAGESIZE)} is not equal to @p{0}:
 *    @llrref{LLRQ_LIBC_MMAP_MMAP_01}
 *    1. Set @p error to @p{EINVAL}.
 * 7. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_MMAP_MMAP_03}
 *    1. Set @p error to @p{check_descriptor(&descriptor, wanted)}.
 * 8. If @p error is equal to @p 0: @llrref{LLRQ_LIBC_MMAP_MMAP_04}
 *    1. Set @p part to a part with the @p offset @p{(size_t) off}, the
 *       @p length @p len and the @p purpose @p{JET_SHM_MAP_NONE}.
 *    2. If @p{(wanted & (unsigned int) PROT_WRITE)} is not equal to @p{0U}:
 *       1. Set @p part.purpose to @p{JET_SHM_MAP_WRITE}.
 *    3. Otherwise, if @p wanted is equal to @p{(unsigned int) PROT_READ}:
 *       1. Set @p part.purpose to @p{JET_SHM_MAP_READ}.
 *    4. Call @p jet_shm_map() with the arguments @p descriptor.object, the
 *       address of @p part and the address of @p address, and store the result
 *       in @p error.
 * 9. If @p{__libc_result(error)} is equal to @p{0}:
 *    @llrref{LLRQ_LIBC_MMAP_MMAP_05}
 *    1. Set @p result to @p{(void *) address}.
 * 10. Return @p result. @llrref{LLRQ_LIBC_MMAP_MMAP_01},
 *     @llrref{LLRQ_LIBC_MMAP_MMAP_02}, @llrref{LLRQ_LIBC_MMAP_MMAP_03},
 *     @llrref{LLRQ_LIBC_MMAP_MMAP_05}, @llrref{LLRQ_LIBC_MMAP_MMAP_06}
 *
 * @calls
 * - `__libc_descriptor_get()`
 * - check_kind()
 * - check_descriptor()
 * - jet_shm_map()
 * - `__libc_result()`
 */
void *mmap(void *addr, size_t len, int prot, int flags, int fildes, off_t off)
{
    const __libc_descriptor_t descriptor = __libc_descriptor_get(fildes);
    const unsigned int wanted = (unsigned int) prot;
    void *result = MAP_FAILED;
    uintptr_t address = 0U;
    int error = check_kind(wanted, (unsigned int) flags);

    // The kernel chooses the address.
    (void) addr;
    if ((len == 0U) || (off < 0) || ((off % PAGESIZE) != 0)) {
        error = EINVAL;
    }
    if (error == 0) {
        error = check_descriptor(&descriptor, wanted);
    }
    if (error == 0) {
        jet_shm_part_t part = {
            .offset = (size_t) off,
            .length = len,
            .purpose = JET_SHM_MAP_NONE
        };

        if ((wanted & (unsigned int) PROT_WRITE) != 0U) {
            part.purpose = JET_SHM_MAP_WRITE;
        } else if (wanted == (unsigned int) PROT_READ) {
            part.purpose = JET_SHM_MAP_READ;
        } else {
            // PROT_NONE.
        }
        error = jet_shm_map(descriptor.object, &part, &address);
    }
    if (__libc_result(error) == 0) {
        result = (void *) address;
    }

    return result;
}
