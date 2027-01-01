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
	The sets of descriptors for select(): FD_CLR(), FD_ISSET(), FD_SET() and
	FD_ZERO(). The standard lets them be macros or functions. Functions can
	check the descriptor: the standard leaves open what happens with a wrong
	one, and here nothing does.
*/

/**
 * @file
 * FD_CLR(), FD_ISSET(), FD_SET() and FD_ZERO().
 */

#include <stdint.h>
#include <sys/select.h>

/**
 * @funcname bit_of
 *
 * @description
 * Gives the bit of a descriptor in a set.
 *
 * @params
 * @table
 * @row{fd, int, [in] The descriptor. It can be any number.}
 * @endtable
 *
 * @return The bit, or 0 if no set can have this descriptor.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bit, uint32_t, The bit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FD_SET_BIT_OF_01}: If @p fd is from 0 to 31, @p bit_of()
 *   shall return its bit in a set.
 *   @traced_from{SRQ_LIBC_SELECT_004, SRQ_LIBC_SELECT_005,
 *     SRQ_LIBC_SELECT_006}
 *   @traces_to{LLRQ_LIBC_FD_SET_BIT_OF_01}
 * - @hlrid{HLRQ_LIBC_FD_SET_BIT_OF_02}: If @p fd is less than 0 or greater than
 *   31, @p bit_of() shall return 0.
 *   @traced_from{SRQ_LIBC_SELECT_004, SRQ_LIBC_SELECT_005,
 *     SRQ_LIBC_SELECT_006}
 *   @traces_to{LLRQ_LIBC_FD_SET_BIT_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FD_SET_BIT_OF_01}: If @p fd is not less than 0 and less
 *   than @p{FD_SETSIZE}, @p bit_of() shall return 1, shifted left by @p fd
 *   bits.
 *   @traced_from{HLRQ_LIBC_FD_SET_BIT_OF_01}
 * - @llrid{LLRQ_LIBC_FD_SET_BIT_OF_02}: If @p fd is less than 0 or not less
 *   than @p{FD_SETSIZE}, @p bit_of() shall return 0.
 *   @traced_from{HLRQ_LIBC_FD_SET_BIT_OF_02}
 *
 * @design
 * 1. Set @p bit to @p{0U}. @llrref{LLRQ_LIBC_FD_SET_BIT_OF_02}
 * 2. If @p fd is greater than or equal to @p{0} and less than @p{FD_SETSIZE}:
 *    @llrref{LLRQ_LIBC_FD_SET_BIT_OF_01}
 *    1. Set @p bit to @p{(uint32_t) 1U << (unsigned int) fd}.
 * 3. Return @p bit. @llrref{LLRQ_LIBC_FD_SET_BIT_OF_01},
 *    @llrref{LLRQ_LIBC_FD_SET_BIT_OF_02}
 *
 * @calls
 * None.
 */
static uint32_t bit_of(int fd)
{
    uint32_t bit = 0U;

    if ((fd >= 0) && (fd < FD_SETSIZE)) {
        bit = (uint32_t) 1U << (unsigned int) fd;
    }

    return bit;
}

/**
 * @funcname FD_CLR
 *
 * @description
 * Takes a descriptor out of a set (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{fd, int, [in] The descriptor.}
 * @row{fdset, fd_set *, [in,out] The set.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FD_SET_FD_CLR_01}: @p FD_CLR() shall take @p fd out of the
 *   set at @p{fdset}, and leave all others in it.
 *   @traced_from{SRQ_LIBC_SELECT_005}
 *   @traces_to{LLRQ_LIBC_FD_SET_FD_CLR_01}
 * - @hlrid{HLRQ_LIBC_FD_SET_FD_CLR_02}: If @p fd is not in the set, or no set
 *   can have it, @p FD_CLR() shall leave the set as it is.
 *   @traced_from{SRQ_LIBC_SELECT_005}
 *   @traces_to{LLRQ_LIBC_FD_SET_FD_CLR_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FD_SET_FD_CLR_01}: @p FD_CLR() shall clear in @p{__bits}
 *   of the set only the bit that @p bit_of() returns for @p{fd}.
 *   @traced_from{HLRQ_LIBC_FD_SET_FD_CLR_01, HLRQ_LIBC_FD_SET_FD_CLR_02}
 *
 * @design
 * 1. Set @p{fdset->__bits} to @p{fdset->__bits & ~bit_of(fd)}.
 *    @llrref{LLRQ_LIBC_FD_SET_FD_CLR_01}
 *
 * @calls
 * - bit_of()
 */
void FD_CLR(int fd, fd_set *fdset)
{
    fdset->__bits &= ~bit_of(fd);
}

/**
 * @funcname FD_ISSET
 *
 * @description
 * Tells whether a descriptor is in a set (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{fd, int, [in] The descriptor.}
 * @row{fdset, const fd_set *, [in] The set.}
 * @endtable
 *
 * @return 1 if it is, 0 if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FD_SET_FD_ISSET_01}: If @p fd is in the set at @p{fdset},
 *   @p FD_ISSET() shall return 1.
 *   @traced_from{SRQ_LIBC_SELECT_006}
 *   @traces_to{LLRQ_LIBC_FD_SET_FD_ISSET_01}
 * - @hlrid{HLRQ_LIBC_FD_SET_FD_ISSET_02}: If @p fd is not in the set, or no set
 *   can have it, @p FD_ISSET() shall return 0.
 *   @traced_from{SRQ_LIBC_SELECT_006}
 *   @traces_to{LLRQ_LIBC_FD_SET_FD_ISSET_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FD_SET_FD_ISSET_01}: If the bit that @p bit_of() returns
 *   for @p fd is set in @p{__bits} of the set, @p FD_ISSET() shall return 1.
 *   @traced_from{HLRQ_LIBC_FD_SET_FD_ISSET_01}
 * - @llrid{LLRQ_LIBC_FD_SET_FD_ISSET_02}: If it is not set, or @p bit_of()
 *   returns 0, @p FD_ISSET() shall return 0.
 *   @traced_from{HLRQ_LIBC_FD_SET_FD_ISSET_02}
 *
 * @design
 * 1. Set @p result to @p{0}. @llrref{LLRQ_LIBC_FD_SET_FD_ISSET_02}
 * 2. If @p{(fdset->__bits & bit_of(fd))} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_FD_SET_FD_ISSET_01}
 *    1. Set @p result to @p{1}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_FD_SET_FD_ISSET_01},
 *    @llrref{LLRQ_LIBC_FD_SET_FD_ISSET_02}
 *
 * @calls
 * - bit_of()
 */
int FD_ISSET(int fd, const fd_set *fdset)
{
    int result = 0;

    if ((fdset->__bits & bit_of(fd)) != 0U) {
        result = 1;
    }

    return result;
}

/**
 * @funcname FD_SET
 *
 * @description
 * Puts a descriptor into a set (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{fd, int, [in] The descriptor.}
 * @row{fdset, fd_set *, [in,out] The set.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FD_SET_FD_SET_01}: @p FD_SET() shall put @p fd into the
 *   set at @p{fdset}, and leave all others as they are.
 *   @traced_from{SRQ_LIBC_SELECT_004}
 *   @traces_to{LLRQ_LIBC_FD_SET_FD_SET_01}
 * - @hlrid{HLRQ_LIBC_FD_SET_FD_SET_02}: If @p fd is in the set already, or no
 *   set can have it, @p FD_SET() shall leave the set as it is.
 *   @traced_from{SRQ_LIBC_SELECT_004}
 *   @traces_to{LLRQ_LIBC_FD_SET_FD_SET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FD_SET_FD_SET_01}: @p FD_SET() shall set in @p{__bits} of
 *   the set only the bit that @p bit_of() returns for @p{fd}.
 *   @traced_from{HLRQ_LIBC_FD_SET_FD_SET_01, HLRQ_LIBC_FD_SET_FD_SET_02}
 *
 * @design
 * 1. Set @p{fdset->__bits} to @p{fdset->__bits | bit_of(fd)}.
 *    @llrref{LLRQ_LIBC_FD_SET_FD_SET_01}
 *
 * @calls
 * - bit_of()
 */
void FD_SET(int fd, fd_set *fdset)
{
    fdset->__bits |= bit_of(fd);
}

/**
 * @funcname FD_ZERO
 *
 * @description
 * Makes a set empty (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{fdset, fd_set *, [out] The set.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_FD_SET_FD_ZERO_01}: @p FD_ZERO() shall make the set at
 *   @p fdset empty, whatever it was before.
 *   @traced_from{SRQ_LIBC_SELECT_003}
 *   @traces_to{LLRQ_LIBC_FD_SET_FD_ZERO_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_FD_SET_FD_ZERO_01}: @p FD_ZERO() shall set @p{__bits} of
 *   the set to 0.
 *   @traced_from{HLRQ_LIBC_FD_SET_FD_ZERO_01}
 *
 * @design
 * 1. Set @p{fdset->__bits} to @p{0U}. @llrref{LLRQ_LIBC_FD_SET_FD_ZERO_01}
 *
 * @calls
 * None.
 */
void FD_ZERO(fd_set *fdset)
{
    fdset->__bits = 0U;
}
