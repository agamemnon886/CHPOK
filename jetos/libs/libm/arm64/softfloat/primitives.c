/*
 * This file is part of the SoftFloat IEEE Floating-Point Arithmetic Package,
 * Release 3e, by John R. Hauser.
 *
 * Copyright 2011, 2012, 2013, 2014, 2015, 2016, 2017 The Regents of the
 * University of California.  All rights reserved.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *  1. Redistributions of source code must retain the above copyright notice,
 *     this list of conditions, and the following disclaimer.
 *
 *  2. Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions, and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 *  3. Neither the name of the University nor the names of its contributors may
 *     be used to endorse or promote products derived from this software without
 *     specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS "AS IS", AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE, ARE
 * DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: ported from Berkeley SoftFloat 3e
 * (source/s_shiftRightJam128.c, s_shiftRightJam128Extra.c,
 * s_shortShiftRightJam128Extra.c, s_add128.c, s_sub128.c, s_lt128.c, s_le128.c,
 * s_eq128.c, s_shortShiftLeft128.c, s_mul64To128.c, s_mul128To256M.c,
 * s_mul128By32.c, s_shiftRightJam32.c, s_shiftRightJam64.c,
 * s_shortShiftRightJam64.c, s_shortShiftRight128.c and, from
 * include/opts-GCC.h, softfloat_countLeadingZeros64() and
 * softfloat_countLeadingZeros32()) to libpok's mathematical library
 * (libpok/libm/arm64/softfloat), in one file: the names of the external
 * functions are reserved ones (__sf_ for softfloat_); the structures and the
 * union are the typedefs of softfloat.h; the switches of the configuration are
 * resolved (SOFTFLOAT_FAST_INT64, little endian); the file and the functions
 * have Doxygen headers, with their requirements. One space on each side of the
 * binary operators, also in the code that the comments quote; if and else
 * instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * The operations on integers of 128, 64 and 32 bits for the arithmetic and the
 * conversions of binary128 numbers (libm, from Berkeley SoftFloat 3e).
 */

#include <stdbool.h>
#include <stdint.h>

#include "softfloat.h"

/**
 * @funcname __sf_shiftRightJam128
 *
 * @description
 * Shifts an integer of 128 bits right and keeps in bit 0 of the result whether
 * a bit that is not 0 was lost (jamming), so that a later rounding is right
 * (softfloat_shiftRightJam128() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{dist, uint_fast32_t, [in] The distance, not 0.}
 * @endtable
 *
 * @return The shifted integer.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u8NegDist, uint_fast8_t, The opposite of @p dist, modulo 256}
 * @row{z, sf_uint128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_01}: If @p dist is not 0,
 *   @p{__sf_shiftRightJam128()} shall return the integer of 128 bits A (@p a64
 *   its upper half, @p a0 its lower half) shifted right by @p dist bits, with
 *   bit 0 set if any bit shifted out is not 0.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_01,
 *     LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_02,
 *     LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_01}: If @p dist is from 1
 *   to 63, @p{__sf_shiftRightJam128()} shall return @p a64 shifted right by
 *   @p dist bits as the upper half, and as the lower half the lowest @p dist
 *   bits of @p a64 followed by the upper bits of @p a0, with bit 0 set if any
 *   of the lowest @p dist bits of @p a0 is not 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_02}: If @p dist is from
 *   64 to 126, @p{__sf_shiftRightJam128()} shall return 0 as the upper half,
 *   and as the lower half @p a64 shifted right by @p{dist - 64} bits, with bit
 *   0 set if @p a0 or any of the lowest @p{dist - 64} bits of @p a64 is not 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_03}: If @p dist is
 *   greater than 126, @p{__sf_shiftRightJam128()} shall return 0 as the upper
 *   half, and as the lower half 1 if @p a64 or @p a0 is not 0, and 0 if both
 *   are 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_01}
 *
 * @design
 * 1. If @p dist is less than @p 64:
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_01}
 *    1. Set @p u8NegDist to @p{-dist}.
 *    2. Set @p z.v64 to @p{a64 >> dist}.
 *    3. Set @p z.v0 to @p{a64 << (u8NegDist & 63) | a0 >> dist | ((uint64_t)
 *       (a0 << (u8NegDist & 63)) != 0)}.
 * 2. Otherwise: @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_02},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_03}
 *    1. Set @p z.v64 to @p 0.
 *    2. If @p dist is less than @p 127:
 *       @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_02}
 *       1. Set @p z.v0 to @p{a64 >> (dist & 63) | (((a64 & (((uint_fast64_t)
 *          1 << (dist & 63)) - 1)) | a0) != 0)}.
 *    3. Otherwise: @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_03}
 *       1. Set @p z.v0 to @p{((a64 | a0) != 0)}.
 * 3. Return @p z. @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_01},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_02},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128_03}
 *
 * @calls
 * None.
 */
sf_uint128_t
 __sf_shiftRightJam128( uint64_t a64, uint64_t a0, uint_fast32_t dist )
{
    uint_fast8_t u8NegDist;
    sf_uint128_t z;

    if ( dist < 64 ) {
        u8NegDist = -dist;
        z.v64 = a64 >> dist;
        z.v0 =
            a64 << (u8NegDist & 63) | a0 >> dist
                | ((uint64_t) (a0 << (u8NegDist & 63)) != 0);
    } else {
        z.v64 = 0;
        if ( dist < 127 ) {
            z.v0 =
                a64 >> (dist & 63)
                    | (((a64 & (((uint_fast64_t) 1 << (dist & 63)) - 1)) | a0)
                           != 0);
        } else {
            z.v0 = ((a64 | a0) != 0);
        }
    }
    return z;

}

/**
 * @funcname __sf_shiftRightJam128Extra
 *
 * @description
 * Shifts an integer of 128 bits and the 64 bits after it right, and keeps in
 * bit 0 of the result whether a bit that is not 0 was lost
 * (softfloat_shiftRightJam128Extra() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{extra, uint64_t, [in] The 64 bits below A.}
 * @row{dist, uint_fast32_t, [in] The distance, not 0.}
 * @endtable
 *
 * @return The shifted integer and the 64 bits below it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u8NegDist, uint_fast8_t, The opposite of @p dist, modulo 256}
 * @row{z, sf_uint128_extra_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01}: If @p dist is
 *   not 0, @p{__sf_shiftRightJam128Extra()} shall return the integer of 128
 *   bits A (@p a64 its upper half, @p a0 its lower half) shifted right by
 *   @p dist bits and the 64 bits shifted out last, with bit 0 of these set if
 *   any lower bit shifted out, or @p extra, is not 0.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01,
 *     LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_02,
 *     LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_03,
 *     LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_04,
 *     LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01}: If @p dist is
 *   from 1 to 63, @p{__sf_shiftRightJam128Extra()} shall return @p a64 and
 *   @p a0 shifted right by @p dist bits as @p z.v, and as @p z.extra the lowest
 *   @p dist bits of @p a0 as its upper bits, with bit 0 set if @p extra is not
 *   0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_02}: If @p dist is
 *   64, @p{__sf_shiftRightJam128Extra()} shall return 0 as @p z.v.v64, @p a64
 *   as @p z.v.v0 and @p a0 as @p z.extra, with bit 0 of @p z.extra set if
 *   @p extra is not 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_03}: If @p dist is
 *   from 65 to 127, @p{__sf_shiftRightJam128Extra()} shall return 0 as
 *   @p z.v.v64, @p a64 shifted right by @p{dist - 64} bits as @p z.v.v0, and as
 *   @p z.extra the lowest @p{dist - 64} bits of @p a64 as its upper bits, with
 *   bit 0 set if @p extra or @p a0 is not 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_04}: If @p dist is
 *   128, @p{__sf_shiftRightJam128Extra()} shall return 0 as @p z.v and @p a64
 *   as @p z.extra, with bit 0 of @p z.extra set if @p extra or @p a0 is not 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_05}: If @p dist is
 *   greater than 128, @p{__sf_shiftRightJam128Extra()} shall return 0 as
 *   @p z.v, and as @p z.extra 1 if @p a64, @p a0 or @p extra is not 0, and 0 if
 *   they are 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01}
 *
 * @design
 * 1. Set @p u8NegDist to @p{-dist}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_03}
 * 2. If @p dist is less than @p 64:
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01}
 *    1. Set @p z.v.v64 to @p{a64 >> dist}.
 *    2. Set @p z.v.v0 to @p{a64 << (u8NegDist & 63) | a0 >> dist}.
 *    3. Set @p z.extra to @p{a0 << (u8NegDist & 63)}.
 * 3. Otherwise: @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_02},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_03},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_04},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_05}
 *    1. Set @p z.v.v64 to @p 0.
 *    2. If @p dist is equal to @p 64:
 *       @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_02}
 *       1. Set @p z.v.v0 to @p a64.
 *       2. Set @p z.extra to @p a0.
 *    3. Otherwise: @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_03},
 *       @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_04},
 *       @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_05}
 *       1. Set the bits @p a0 in @p extra.
 *       2. If @p dist is less than @p 128:
 *          @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_03}
 *          1. Set @p z.v.v0 to @p{a64 >> (dist & 63)}.
 *          2. Set @p z.extra to @p{a64 << (u8NegDist & 63)}.
 *       3. Otherwise:
 *          @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_04},
 *          @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_05}
 *          1. Set @p z.v.v0 to @p 0.
 *          2. If @p dist is equal to @p 128:
 *             @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_04}
 *             1. Set @p z.extra to @p a64.
 *          3. Otherwise:
 *             @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_05}
 *             1. Set @p z.extra to @p{(a64 != 0)}.
 * 4. Set the bits @p{(extra != 0)} in @p z.extra.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_02},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_03},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_04},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_05}
 * 5. Return @p z. @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_01},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_02},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_03},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_04},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM128EXTRA_05}
 *
 * @calls
 * None.
 */
sf_uint128_extra_t
 __sf_shiftRightJam128Extra(
     uint64_t a64, uint64_t a0, uint64_t extra, uint_fast32_t dist )
{
    uint_fast8_t u8NegDist;
    sf_uint128_extra_t z;

    u8NegDist = -dist;
    if ( dist < 64 ) {
        z.v.v64 = a64 >> dist;
        z.v.v0 = a64 << (u8NegDist & 63) | a0 >> dist;
        z.extra = a0 << (u8NegDist & 63);
    } else {
        z.v.v64 = 0;
        if ( dist == 64 ) {
            z.v.v0 = a64;
            z.extra = a0;
        } else {
            extra |= a0;
            if ( dist < 128 ) {
                z.v.v0 = a64 >> (dist & 63);
                z.extra = a64 << (u8NegDist & 63);
            } else {
                z.v.v0 = 0;
                if ( dist == 128 ) {
                    z.extra = a64;
                } else {
                    z.extra = (a64 != 0);
                }
            }
        }
    }
    z.extra |= (extra != 0);
    return z;

}

/**
 * @funcname __sf_shortShiftRightJam128Extra
 *
 * @description
 * Shifts an integer of 128 bits and the 64 bits after it right by less than 64
 * bits, and keeps in bit 0 of the result whether a bit that is not 0 was lost
 * (softfloat_shortShiftRightJam128Extra() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{extra, uint64_t, [in] The 64 bits below A.}
 * @row{dist, uint_fast8_t, [in] The distance, from 1 to 63.}
 * @endtable
 *
 * @return The shifted integer and the 64 bits below it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{uNegDist, uint_fast8_t, The opposite of @p dist, modulo 256}
 * @row{z, sf_uint128_extra_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM128EXTRA_01}: If @p dist
 *   is from 1 to 63, @p{__sf_shortShiftRightJam128Extra()} shall return the
 *   integer of 128 bits A (@p a64 its upper half, @p a0 its lower half) shifted
 *   right by @p dist bits and the 64 bits shifted out last, with bit 0 of these
 *   set if @p extra is not 0.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM128EXTRA_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM128EXTRA_01}:
 *   @p{__sf_shortShiftRightJam128Extra()} shall return @p{a64 >> dist} as
 *   @p z.v.v64, the lowest @p dist bits of @p a64 followed by the upper bits of
 *   @p a0 as @p z.v.v0, and as @p z.extra the lowest @p dist bits of @p a0 as
 *   its upper bits, with bit 0 set if @p extra is not 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM128EXTRA_01}
 *
 * @design
 * 1. Set @p uNegDist to @p{-dist}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM128EXTRA_01}
 * 2. Set @p z.v.v64 to @p{a64 >> dist}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM128EXTRA_01}
 * 3. Set @p z.v.v0 to @p{a64 << (uNegDist & 63) | a0 >> dist}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM128EXTRA_01}
 * 4. Set @p z.extra to @p{a0 << (uNegDist & 63) | (extra != 0)}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM128EXTRA_01}
 * 5. Return @p z.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM128EXTRA_01}
 *
 * @calls
 * None.
 */
sf_uint128_extra_t
 __sf_shortShiftRightJam128Extra(
     uint64_t a64, uint64_t a0, uint64_t extra, uint_fast8_t dist )
{
    uint_fast8_t uNegDist;
    sf_uint128_extra_t z;

    uNegDist = -dist;
    z.v.v64 = a64 >> dist;
    z.v.v0 = a64 << (uNegDist & 63) | a0 >> dist;
    z.extra = a0 << (uNegDist & 63) | (extra != 0);
    return z;

}

/**
 * @funcname __sf_add128
 *
 * @description
 * Adds two integers of 128 bits (softfloat_add128() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{b64, uint64_t, [in] The upper 64 bits of B.}
 * @row{b0, uint64_t, [in] The lower 64 bits of B.}
 * @endtable
 *
 * @return The sum, modulo 2 raised to the power 128.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{z, sf_uint128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_ADD128_01}: @p{__sf_add128()} shall return
 *   the sum of the integers of 128 bits A (@p a64 its upper half, @p a0 its
 *   lower half) and B (@p b64 and @p b0), modulo 2 raised to the power 128.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_ADD128_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_ADD128_01}: @p{__sf_add128()} shall return
 *   @p{a0 + b0} as the lower half, modulo 2 raised to the power 64, and
 *   @p{a64 + b64}, plus 1 if the sum of the lower halves carries (it is less
 *   than @p a0), as the upper half.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_ADD128_01}
 *
 * @design
 * 1. Set @p z.v0 to @p{a0 + b0}. @llrref{LLRQ_LIBM_PRIMITIVES___SF_ADD128_01}
 * 2. Set @p z.v64 to @p{a64 + b64 + (z.v0 < a0)}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_ADD128_01}
 * 3. Return @p z. @llrref{LLRQ_LIBM_PRIMITIVES___SF_ADD128_01}
 *
 * @calls
 * None.
 */
sf_uint128_t
 __sf_add128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 )
{
    sf_uint128_t z;

    z.v0 = a0 + b0;
    z.v64 = a64 + b64 + (z.v0 < a0);
    return z;

}

/**
 * @funcname __sf_sub128
 *
 * @description
 * Subtracts an integer of 128 bits, B, from another, A (softfloat_sub128() of
 * SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{b64, uint64_t, [in] The upper 64 bits of B.}
 * @row{b0, uint64_t, [in] The lower 64 bits of B.}
 * @endtable
 *
 * @return The difference, modulo 2 raised to the power 128.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{z, sf_uint128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_SUB128_01}: @p{__sf_sub128()} shall return
 *   the difference A - B of the integers of 128 bits A (@p a64 its upper half,
 *   @p a0 its lower half) and B (@p b64 and @p b0), modulo 2 raised to the
 *   power 128.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_SUB128_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SUB128_01}: @p{__sf_sub128()} shall return
 *   @p{a0 - b0} as the lower half, modulo 2 raised to the power 64, and
 *   @p{a64 - b64}, less 1 if @p a0 is less than @p b0, as the upper half.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SUB128_01}
 *
 * @design
 * 1. Set @p z.v0 to @p{a0 - b0}. @llrref{LLRQ_LIBM_PRIMITIVES___SF_SUB128_01}
 * 2. Set @p z.v64 to @p{a64 - b64 - (a0 < b0)}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SUB128_01}
 * 3. Return @p z. @llrref{LLRQ_LIBM_PRIMITIVES___SF_SUB128_01}
 *
 * @calls
 * None.
 */
sf_uint128_t
 __sf_sub128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 )
{
    sf_uint128_t z;

    z.v0 = a0 - b0;
    z.v64 = a64 - b64 - (a0 < b0);
    return z;

}

/**
 * @funcname __sf_lt128
 *
 * @description
 * Tells whether an integer of 128 bits, A, is less than another, B
 * (softfloat_lt128() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{b64, uint64_t, [in] The upper 64 bits of B.}
 * @row{b0, uint64_t, [in] The lower 64 bits of B.}
 * @endtable
 *
 * @return True if A is less than B, false if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_LT128_01}: If A is less than B, of the
 *   integers of 128 bits A (@p a64 its upper half, @p a0 its lower half) and B
 *   (@p b64 and @p b0), @p{__sf_lt128()} shall return true.
 *   @traced_from{SRQ_LIBM_BIN128_001, SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_LT128_01}
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_LT128_02}: If A is greater than or equal
 *   to B, of the integers of 128 bits A (@p a64 its upper half, @p a0 its lower
 *   half) and B (@p b64 and @p b0), @p{__sf_lt128()} shall return false.
 *   @traced_from{SRQ_LIBM_BIN128_001, SRQ_LIBM_BIN128_002}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_LT128_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_LT128_01}: If @p a64 is less than @p b64,
 *   or @p a64 is equal to @p b64 and @p a0 is less than @p b0, @p{__sf_lt128()}
 *   shall return true.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_LT128_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_LT128_02}: If @p a64 is greater than
 *   @p b64, or @p a64 is equal to @p b64 and @p a0 is greater than or equal to
 *   @p b0, @p{__sf_lt128()} shall return false.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_LT128_02}
 *
 * @design
 * 1. Return @p{(a64 < b64) || ((a64 == b64) && (a0 < b0))}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_LT128_01},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_LT128_02}
 *
 * @calls
 * None.
 */
bool __sf_lt128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 )
{

    return (a64 < b64) || ((a64 == b64) && (a0 < b0));

}

/**
 * @funcname __sf_le128
 *
 * @description
 * Tells whether an integer of 128 bits, A, is less than or equal to another, B
 * (softfloat_le128() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{b64, uint64_t, [in] The upper 64 bits of B.}
 * @row{b0, uint64_t, [in] The lower 64 bits of B.}
 * @endtable
 *
 * @return True if A is less than or equal to B, false if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_LE128_01}: If A is less than or equal to
 *   B, of the integers of 128 bits A (@p a64 its upper half, @p a0 its lower
 *   half) and B (@p b64 and @p b0), @p{__sf_le128()} shall return true.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_LE128_01}
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_LE128_02}: If A is greater than B, of the
 *   integers of 128 bits A (@p a64 its upper half, @p a0 its lower half) and B
 *   (@p b64 and @p b0), @p{__sf_le128()} shall return false.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_LE128_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_LE128_01}: If @p a64 is less than @p b64,
 *   or @p a64 is equal to @p b64 and @p a0 is less than or equal to @p b0,
 *   @p{__sf_le128()} shall return true.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_LE128_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_LE128_02}: If @p a64 is greater than
 *   @p b64, or @p a64 is equal to @p b64 and @p a0 is greater than @p b0,
 *   @p{__sf_le128()} shall return false.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_LE128_02}
 *
 * @design
 * 1. Return @p{(a64 < b64) || ((a64 == b64) && (a0 <= b0))}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_LE128_01},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_LE128_02}
 *
 * @calls
 * None.
 */
bool __sf_le128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 )
{

    return (a64 < b64) || ((a64 == b64) && (a0 <= b0));

}

/**
 * @funcname __sf_eq128
 *
 * @description
 * Tells whether an integer of 128 bits, A, is equal to another, B
 * (softfloat_eq128() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{b64, uint64_t, [in] The upper 64 bits of B.}
 * @row{b0, uint64_t, [in] The lower 64 bits of B.}
 * @endtable
 *
 * @return True if A is equal to B, false if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_EQ128_01}: If A is equal to B, of the
 *   integers of 128 bits A (@p a64 its upper half, @p a0 its lower half) and B
 *   (@p b64 and @p b0), @p{__sf_eq128()} shall return true.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_EQ128_01}
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_EQ128_02}: If A is not equal to B, of the
 *   integers of 128 bits A (@p a64 its upper half, @p a0 its lower half) and B
 *   (@p b64 and @p b0), @p{__sf_eq128()} shall return false.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_EQ128_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_EQ128_01}: If @p a64 is equal to @p b64
 *   and @p a0 is equal to @p b0, @p{__sf_eq128()} shall return true.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_EQ128_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_EQ128_02}: If @p a64 is not equal to
 *   @p b64, or @p a0 is not equal to @p b0, @p{__sf_eq128()} shall return
 *   false.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_EQ128_02}
 *
 * @design
 * 1. Return @p{(a64 == b64) && (a0 == b0)}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_EQ128_01},
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_EQ128_02}
 *
 * @calls
 * None.
 */
bool __sf_eq128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 )
{

    return (a64 == b64) && (a0 == b0);

}

/**
 * @funcname __sf_shortShiftLeft128
 *
 * @description
 * Shifts an integer of 128 bits left by less than 64 bits
 * (softfloat_shortShiftLeft128() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{dist, uint_fast8_t, [in] The distance, from 1 to 63.}
 * @endtable
 *
 * @return The shifted integer.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{z, sf_uint128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTLEFT128_01}: If @p dist is from
 *   1 to 63, @p{__sf_shortShiftLeft128()} shall return the integer of 128 bits
 *   A (@p a64 its upper half, @p a0 its lower half) shifted left by @p dist
 *   bits, modulo 2 raised to the power 128.
 *   @traced_from{SRQ_LIBM_BIN128_001, SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTLEFT128_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTLEFT128_01}:
 *   @p{__sf_shortShiftLeft128()} shall return @p a64 shifted left by @p dist
 *   bits, with the upper @p dist bits of @p a0 as its lowest bits, as the upper
 *   half, and @p a0 shifted left by @p dist bits as the lower half.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTLEFT128_01}
 *
 * @design
 * 1. Set @p z.v64 to @p{a64 << dist | a0 >> (-dist & 63)}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTLEFT128_01}
 * 2. Set @p z.v0 to @p{a0 << dist}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTLEFT128_01}
 * 3. Return @p z. @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTLEFT128_01}
 *
 * @calls
 * None.
 */
sf_uint128_t
 __sf_shortShiftLeft128( uint64_t a64, uint64_t a0, uint_fast8_t dist )
{
    sf_uint128_t z;

    z.v64 = a64 << dist | a0 >> (-dist & 63);
    z.v0 = a0 << dist;
    return z;

}

/**
 * @funcname __sf_mul64To128
 *
 * @description
 * Multiplies two integers of 64 bits into one of 128 bits, from the four
 * products of their halves (softfloat_mul64To128() of SoftFloat).
 *
 * @params
 * @table
 * @row{a, uint64_t, [in] The first factor.}
 * @row{b, uint64_t, [in] The second factor.}
 * @endtable
 *
 * @return The product.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{a32, uint32_t, The upper 32 bits of @p{a}}
 * @row{a0, uint32_t, The lower 32 bits of @p{a}}
 * @row{b32, uint32_t, The upper 32 bits of @p{b}}
 * @row{b0, uint32_t, The lower 32 bits of @p{b}}
 * @row{z, sf_uint128_t, The product}
 * @row{mid1, uint64_t, The product of @p a32 and @p{b0}}
 * @row{mid, uint64_t, The sum of the two middle products, modulo 2 raised to
 *   the power 64}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}: @p{__sf_mul64To128()}
 *   shall return the product of @p a and @p b, exact in 128 bits.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}: @p{__sf_mul64To128()}
 *   shall compute the four products of the upper and lower 32 bits of @p a and
 *   @p b, add the two middle ones into @p mid, and return as @p z.v0 the
 *   product of the lower halves plus @p mid shifted left by 32 bits, modulo 2
 *   raised to the power 64, and as @p z.v64 the product of the upper halves
 *   plus @p mid shifted right by 32 bits, plus 2 raised to the power 32 if the
 *   sum @p mid carries, plus 1 if the sum @p z.v0 carries.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 *
 * @design
 * 1. Set @p a32 to @p{a >> 32}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 2. Set @p a0 to @p a. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 3. Set @p b32 to @p{b >> 32}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 4. Set @p b0 to @p b. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 5. Set @p z.v0 to @p{(uint_fast64_t) a0 * b0}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 6. Set @p mid1 to @p{(uint_fast64_t) a32 * b0}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 7. Set @p mid to @p{mid1 + (uint_fast64_t) a0 * b32}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 8. Set @p z.v64 to @p{(uint_fast64_t) a32 * b32}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 9. Add @p{(uint_fast64_t) (mid < mid1) << 32 | mid >> 32} to @p z.v64.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 10. Shift @p mid left by @p 32 bits.
 *     @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 11. Add @p mid to @p z.v0. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 12. Add @p{(z.v0 < mid)} to @p z.v64.
 *     @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 * 13. Return @p z. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL64TO128_01}
 *
 * @calls
 * None.
 */
sf_uint128_t __sf_mul64To128( uint64_t a, uint64_t b )
{
    uint32_t a32, a0, b32, b0;
    sf_uint128_t z;
    uint64_t mid1, mid;

    a32 = a >> 32;
    a0 = a;
    b32 = b >> 32;
    b0 = b;
    z.v0 = (uint_fast64_t) a0 * b0;
    mid1 = (uint_fast64_t) a32 * b0;
    mid = mid1 + (uint_fast64_t) a0 * b32;
    z.v64 = (uint_fast64_t) a32 * b32;
    z.v64 += (uint_fast64_t) (mid < mid1) << 32 | mid >> 32;
    mid <<= 32;
    z.v0 += mid;
    z.v64 += (z.v0 < mid);
    return z;

}

/**
 * @funcname __sf_mul128To256M
 *
 * @description
 * Multiplies two integers of 128 bits into one of 256 bits, from the four
 * products of their halves (softfloat_mul128To256M() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{b64, uint64_t, [in] The upper 64 bits of B.}
 * @row{b0, uint64_t, [in] The lower 64 bits of B.}
 * @row{zPtr, uint64_t *, [out] Where the product goes: four words of 64 bits,
 *   the lowest first.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p0, sf_uint128_t, The product of the lower halves}
 * @row{p64, sf_uint128_t, A product of an upper half and a lower half}
 * @row{p128, sf_uint128_t, The product of the upper halves}
 * @row{z64, uint_fast64_t, The second word of the product}
 * @row{z128, uint_fast64_t, The third word of the product}
 * @row{z192, uint_fast64_t, The fourth word of the product, without its last
 *   carry}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}: @p{__sf_mul128To256M()}
 *   shall store at @p zPtr the product of the integers of 128 bits A (@p a64
 *   its upper half, @p a0 its lower half) and B (@p b64 and @p b0), exact in
 *   256 bits, as four words of 64 bits, the lowest first.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}: @p{__sf_mul128To256M()}
 *   shall compute the products of @p a0 and @p b0, of @p a64 and @p b0, of
 *   @p a64 and @p b64 and of @p a0 and @p b64 with @p{__sf_mul64To128()},
 *   called once for each, and store at @p zPtr the sum of the first, of the
 *   second and the fourth shifted left by 64 bits, and of the third shifted
 *   left by 128 bits, with the carries between the words.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 *
 * @design
 * 1. Call @p{__sf_mul64To128()} with the arguments @p a0 and @p b0, and store
 *    the result in @p p0. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 2. Set @p{zPtr[0]} to @p p0.v0.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 3. Call @p{__sf_mul64To128()} with the arguments @p a64 and @p b0, and store
 *    the result in @p p64. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 4. Set @p z64 to @p{p64.v0 + p0.v64}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 5. Set @p z128 to @p{p64.v64 + (z64 < p64.v0)}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 6. Call @p{__sf_mul64To128()} with the arguments @p a64 and @p b64, and store
 *    the result in @p p128. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 7. Add @p p128.v0 to @p z128.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 8. Set @p z192 to @p{p128.v64 + (z128 < p128.v0)}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 9. Call @p{__sf_mul64To128()} with the arguments @p a0 and @p b64, and store
 *    the result in @p p64. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 10. Add @p p64.v0 to @p z64.
 *     @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 11. Set @p{zPtr[1]} to @p z64.
 *     @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 12. Add @p{(z64 < p64.v0)} to @p p64.v64.
 *     @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 13. Add @p p64.v64 to @p z128.
 *     @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 14. Set @p{zPtr[2]} to @p z128.
 *     @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 * 15. Set @p{zPtr[3]} to @p{z192 + (z128 < p64.v64)}.
 *     @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128TO256M_01}
 *
 * @calls
 * - `__sf_mul64To128()`
 */
void
 __sf_mul128To256M(
     uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0, uint64_t *zPtr )
{
    sf_uint128_t p0, p64, p128;
    uint_fast64_t z64, z128, z192;

    p0 = __sf_mul64To128( a0, b0 );
    zPtr[0] = p0.v0;
    p64 = __sf_mul64To128( a64, b0 );
    z64 = p64.v0 + p0.v64;
    z128 = p64.v64 + (z64 < p64.v0);
    p128 = __sf_mul64To128( a64, b64 );
    z128 += p128.v0;
    z192 = p128.v64 + (z128 < p128.v0);
    p64 = __sf_mul64To128( a0, b64 );
    z64 += p64.v0;
    zPtr[1] = z64;
    p64.v64 += (z64 < p64.v0);
    z128 += p64.v64;
    zPtr[2] = z128;
    zPtr[3] = z192 + (z128 < p64.v64);

}

/**
 * @funcname __sf_mul128By32
 *
 * @description
 * Multiplies an integer of 128 bits by one of 32 bits (softfloat_mul128By32()
 * of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{b, uint32_t, [in] The factor of 32 bits.}
 * @endtable
 *
 * @return The product, modulo 2 raised to the power 128.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{z, sf_uint128_t, The product}
 * @row{mid, uint_fast64_t, The product of the upper 32 bits of @p a0 and @p{b}}
 * @row{carry, uint_fast32_t, What the product of the lower 32 bits of @p a0 and
 *   @p b carries into @p{mid}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_MUL128BY32_01}: @p{__sf_mul128By32()}
 *   shall return the product of the integer of 128 bits A (@p a64 its upper
 *   half, @p a0 its lower half) and @p b, modulo 2 raised to the power 128.
 *   @traced_from{SRQ_LIBM_BIN128_001}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_MUL128BY32_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_MUL128BY32_01}: @p{__sf_mul128By32()}
 *   shall return @p{a0 * b}, modulo 2 raised to the power 64, as the lower
 *   half, and as the upper half @p{a64 * b} plus the upper 64 bits of the
 *   product of @p a0 and @p b, which it computes from @p mid, the product of
 *   the upper 32 bits of @p a0 and @p b, and @p carry, the upper 32 bits of the
 *   lower half less @p mid, modulo 2 raised to the power 32.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_MUL128BY32_01}
 *
 * @design
 * 1. Set @p z.v0 to @p{a0 * b}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128BY32_01}
 * 2. Set @p mid to @p{(uint_fast64_t) (uint32_t) (a0 >> 32) * b}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128BY32_01}
 * 3. Set @p carry to @p{(uint32_t) ((uint_fast32_t) (z.v0 >> 32) -
 *    (uint_fast32_t) mid)}. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128BY32_01}
 * 4. Set @p z.v64 to @p{a64 * b + (uint_fast32_t) ((mid + carry) >> 32)}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128BY32_01}
 * 5. Return @p z. @llrref{LLRQ_LIBM_PRIMITIVES___SF_MUL128BY32_01}
 *
 * @calls
 * None.
 */
sf_uint128_t __sf_mul128By32( uint64_t a64, uint64_t a0, uint32_t b )
{
    sf_uint128_t z;
    uint_fast64_t mid;
    uint_fast32_t carry;

    z.v0 = a0 * b;
    mid = (uint_fast64_t) (uint32_t) (a0 >> 32) * b;
    carry = (uint32_t) ((uint_fast32_t) (z.v0 >> 32) - (uint_fast32_t) mid);
    z.v64 = a64 * b + (uint_fast32_t) ((mid + carry) >> 32);
    return z;

}

/**
 * @funcname __sf_countLeadingZeros64
 *
 * @description
 * Counts the bits 0 above the leading bit 1 of an integer of 64 bits
 * (softfloat_countLeadingZeros64() of SoftFloat, the version for GCC's built-in
 * functions).
 *
 * @params
 * @table
 * @row{a, uint64_t, [in] The integer.}
 * @endtable
 *
 * @return The number of bits, 64 if @p a is 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_01}: If @p a is not 0,
 *   @p{__sf_countLeadingZeros64()} shall return the number of bits 0 above its
 *   leading bit 1, from 0 to 63.
 *   @traced_from{SRQ_LIBM_BIN128_001, SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_01}
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_02}: If @p a is 0,
 *   @p{__sf_countLeadingZeros64()} shall return 64.
 *   @traced_from{SRQ_LIBM_BIN128_001, SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_01}: If @p a is not 0,
 *   @p{__sf_countLeadingZeros64()} shall return the number of its leading bits
 *   that are 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_02}: If @p a is 0,
 *   @p{__sf_countLeadingZeros64()} shall return 64.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_02}
 *
 * @design
 * 1. If @p a is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_01}
 *    1. Return @p{__builtin_clzll( a )}.
 * 2. Otherwise: @llrref{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS64_02}
 *    1. Return @p 64.
 *
 * @calls
 * None.
 */
uint_fast8_t __sf_countLeadingZeros64( uint64_t a )
{

    if ( a ) {
        return __builtin_clzll( a );
    } else {
        return 64;
    }

}

/**
 * @funcname __sf_shiftRightJam32
 *
 * @description
 * Shifts an integer of 32 bits right and keeps in bit 0 of the result whether a
 * bit that is not 0 was lost (jamming), so that a later rounding is right
 * (softfloat_shiftRightJam32() of SoftFloat).
 *
 * @params
 * @table
 * @row{a, uint32_t, [in] The integer.}
 * @row{dist, uint_fast16_t, [in] The distance, not 0.}
 * @endtable
 *
 * @return The shifted integer.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM32_01}: If @p dist is not 0,
 *   @p{__sf_shiftRightJam32()} shall return @p a shifted right by @p dist bits,
 *   with bit 0 set if any bit shifted out is not 0.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM32_01,
 *     LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM32_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM32_01}: If @p dist is from 1
 *   to 30, @p{__sf_shiftRightJam32()} shall return @p a shifted right by
 *   @p dist bits, with bit 0 set if any of the lowest @p dist bits of @p a is
 *   not 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM32_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM32_02}: If @p dist is 31 or
 *   more, @p{__sf_shiftRightJam32()} shall return 1 if @p a is not 0, and 0 if
 *   it is.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM32_01}
 *
 * @design
 * 1. If @p dist is less than @p 31:
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM32_01}
 *    1. Return @p{a >> dist | ((uint32_t) (a << (-dist & 31)) != 0)}.
 * 2. Otherwise: @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM32_02}
 *    1. Return @p{(a != 0)}.
 *
 * @calls
 * None.
 */
uint32_t __sf_shiftRightJam32( uint32_t a, uint_fast16_t dist )
{

    if ( dist < 31 ) {
        return a >> dist | ((uint32_t) (a << (-dist & 31)) != 0);
    } else {
        return (a != 0);
    }

}

/**
 * @funcname __sf_shiftRightJam64
 *
 * @description
 * Shifts an integer of 64 bits right and keeps in bit 0 of the result whether a
 * bit that is not 0 was lost (jamming), so that a later rounding is right
 * (softfloat_shiftRightJam64() of SoftFloat).
 *
 * @params
 * @table
 * @row{a, uint64_t, [in] The integer.}
 * @row{dist, uint_fast32_t, [in] The distance, not 0.}
 * @endtable
 *
 * @return The shifted integer.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM64_01}: If @p dist is not 0,
 *   @p{__sf_shiftRightJam64()} shall return @p a shifted right by @p dist bits,
 *   with bit 0 set if any bit shifted out is not 0.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM64_01,
 *     LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM64_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM64_01}: If @p dist is from 1
 *   to 62, @p{__sf_shiftRightJam64()} shall return @p a shifted right by
 *   @p dist bits, with bit 0 set if any of the lowest @p dist bits of @p a is
 *   not 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM64_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM64_02}: If @p dist is 63 or
 *   more, @p{__sf_shiftRightJam64()} shall return 1 if @p a is not 0, and 0 if
 *   it is.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM64_01}
 *
 * @design
 * 1. If @p dist is less than @p 63:
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM64_01}
 *    1. Return @p{a >> dist | ((uint64_t) (a << (-dist & 63)) != 0)}.
 * 2. Otherwise: @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHIFTRIGHTJAM64_02}
 *    1. Return @p{(a != 0)}.
 *
 * @calls
 * None.
 */
uint64_t __sf_shiftRightJam64( uint64_t a, uint_fast32_t dist )
{

    if ( dist < 63 ) {
        return a >> dist | ((uint64_t) (a << (-dist & 63)) != 0);
    } else {
        return (a != 0);
    }

}

/**
 * @funcname __sf_shortShiftRightJam64
 *
 * @description
 * Shifts an integer of 64 bits right by less than 64 bits and keeps in bit 0 of
 * the result whether a bit that is not 0 was lost
 * (softfloat_shortShiftRightJam64() of SoftFloat).
 *
 * @params
 * @table
 * @row{a, uint64_t, [in] The integer.}
 * @row{dist, uint_fast8_t, [in] The distance, from 1 to 63.}
 * @endtable
 *
 * @return The shifted integer.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM64_01}: If @p dist is
 *   from 1 to 63, @p{__sf_shortShiftRightJam64()} shall return @p a shifted
 *   right by @p dist bits, with bit 0 set if any bit shifted out is not 0.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM64_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM64_01}:
 *   @p{__sf_shortShiftRightJam64()} shall return @p a shifted right by @p dist
 *   bits, with bit 0 set if any of the lowest @p dist bits of @p a is not 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM64_01}
 *
 * @design
 * 1. Return @p{a >> dist | ((a & (((uint_fast64_t) 1 << dist) - 1)) != 0)}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHTJAM64_01}
 *
 * @calls
 * None.
 */
uint64_t __sf_shortShiftRightJam64( uint64_t a, uint_fast8_t dist )
{

    return a >> dist | ((a & (((uint_fast64_t) 1 << dist) - 1)) != 0);

}

/**
 * @funcname __sf_shortShiftRight128
 *
 * @description
 * Shifts an integer of 128 bits right by less than 64 bits
 * (softfloat_shortShiftRight128() of SoftFloat).
 *
 * @params
 * @table
 * @row{a64, uint64_t, [in] The upper 64 bits of A.}
 * @row{a0, uint64_t, [in] The lower 64 bits of A.}
 * @row{dist, uint_fast8_t, [in] The distance, from 1 to 63.}
 * @endtable
 *
 * @return The shifted integer.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{z, sf_uint128_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHT128_01}: If @p dist is from
 *   1 to 63, @p{__sf_shortShiftRight128()} shall return the integer of 128 bits
 *   A (@p a64 its upper half, @p a0 its lower half) shifted right by @p dist
 *   bits.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHT128_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHT128_01}:
 *   @p{__sf_shortShiftRight128()} shall return @p a64 shifted right by @p dist
 *   bits as the upper half, and as the lower half the lowest @p dist bits of
 *   @p a64 followed by the upper bits of @p a0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHT128_01}
 *
 * @design
 * 1. Set @p z.v64 to @p{a64 >> dist}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHT128_01}
 * 2. Set @p z.v0 to @p{a64 << (-dist & 63) | a0 >> dist}.
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHT128_01}
 * 3. Return @p z. @llrref{LLRQ_LIBM_PRIMITIVES___SF_SHORTSHIFTRIGHT128_01}
 *
 * @calls
 * None.
 */
sf_uint128_t
 __sf_shortShiftRight128( uint64_t a64, uint64_t a0, uint_fast8_t dist )
{
    sf_uint128_t z;

    z.v64 = a64 >> dist;
    z.v0 = a64 << (-dist & 63) | a0 >> dist;
    return z;

}

/**
 * @funcname __sf_countLeadingZeros32
 *
 * @description
 * Counts the bits 0 above the leading bit 1 of an integer of 32 bits
 * (softfloat_countLeadingZeros32() of SoftFloat, the version for GCC's built-in
 * functions).
 *
 * @params
 * @table
 * @row{a, uint32_t, [in] The integer.}
 * @endtable
 *
 * @return The number of bits, 32 if @p a is 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_01}: If @p a is not 0,
 *   @p{__sf_countLeadingZeros32()} shall return the number of bits 0 above its
 *   leading bit 1, from 0 to 31.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_01}
 * - @hlrid{HLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_02}: If @p a is 0,
 *   @p{__sf_countLeadingZeros32()} shall return 32.
 *   @traced_from{SRQ_LIBM_BIN128_003}
 *   @traces_to{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_01}: If @p a is not 0,
 *   @p{__sf_countLeadingZeros32()} shall return the number of its leading bits
 *   that are 0.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_01}
 * - @llrid{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_02}: If @p a is 0,
 *   @p{__sf_countLeadingZeros32()} shall return 32.
 *   @traced_from{HLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_02}
 *
 * @design
 * 1. If @p a is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_01}
 *    1. Return @p{__builtin_clz( a )}.
 * 2. Otherwise: @llrref{LLRQ_LIBM_PRIMITIVES___SF_COUNTLEADINGZEROS32_02}
 *    1. Return @p 32.
 *
 * @calls
 * None.
 */
uint_fast8_t __sf_countLeadingZeros32( uint32_t a )
{

    if ( a ) {
        return __builtin_clz( a );
    } else {
        return 32;
    }

}
