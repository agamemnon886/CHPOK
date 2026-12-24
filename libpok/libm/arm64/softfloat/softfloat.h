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
 * (source/include/internals.h, primitives.h, primitiveTypes.h,
 * softfloat_types.h and softfloat.h, and source/ARM-VFPv2/specialize.h) to
 * libpok's mathematical library (libpok/libm/arm64/softfloat), in one file:
 * what the arithmetic of binary128 numbers needs of them, with float128_t the
 * long double of arm64, the structures and the union typedefs without a tag,
 * reserved names for the external functions, the functions of tf.c, and Doxygen
 * headers.
 */

/*
 * The types, the macros and the functions of the software arithmetic of
 * binary128 numbers, the long double of arm64: for the files of this
 * directory and for tf.c, the comparisons that the compiler calls.
 */
#ifndef _LIBM_ARM64_SOFTFLOAT_H_
#define _LIBM_ARM64_SOFTFLOAT_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * @typename float128_t
 *
 * @description
 * A binary128 number, for the functions of libpok/libm/arm64/softfloat: the
 * long double of arm64. Its arithmetic is these functions, so none of them
 * computes with it; they work on its bits (sf_ui128_f128_t).
 */
typedef long double float128_t;

/**
 * @typename sf_uint128_t
 *
 * @description
 * An unsigned integer of 128 bits: the bits of a binary128 number, or a
 * significand (struct uint128 of SoftFloat).
 */
typedef struct {
    uint64_t v0;	/**< Its lower 64 bits. */
    uint64_t v64;	/**< Its upper 64 bits. */
} sf_uint128_t;

/**
 * @typename sf_uint128_extra_t
 *
 * @description
 * An unsigned integer of 128 bits and the 64 bits after its least significant
 * bit, which the rounding of a significand needs (struct uint128_extra of
 * SoftFloat).
 */
typedef struct {
    /** The 64 bits below v; its bit 0 is also set for any bit lost below. */
    uint64_t extra;
    sf_uint128_t v;	/**< The integer. */
} sf_uint128_extra_t;

/**
 * @typename sf_exp32_sig128_t
 *
 * @description
 * The exponent and the significand of a normalized subnormal number, the
 * result of __sf_normSubnormalF128Sig() (struct exp32_sig128 of SoftFloat).
 */
typedef struct {
    int_fast32_t exp;	/**< The biased exponent, 0 or less. */
    sf_uint128_t sig;	/**< The significand, whose bit 112 is set. */
} sf_exp32_sig128_t;

/**
 * @typename sf_ui128_f128_t
 *
 * @description
 * A binary128 number and its bits (union ui128_f128 of SoftFloat).
 */
typedef union {
    sf_uint128_t ui;	/**< The bits. */
    float128_t f;	/**< The number. */
} sf_ui128_f128_t;

/**
 * @macroname signF128UI64
 *
 * @description
 * The sign of a binary128 number: true if it is negative.
 *
 * @params_macro
 * @row{a64, @d{The upper 64 bits of the number.}}
 * @endtable
 */
#define signF128UI64( a64 ) ((bool) ((uint64_t) (a64)>>63))

/**
 * @macroname expF128UI64
 *
 * @description
 * The biased exponent of a binary128 number, its 15 bits: 0 for a zero or a
 * subnormal number, 0x7FFF for an infinity or a NaN.
 *
 * @params_macro
 * @row{a64, @d{The upper 64 bits of the number.}}
 * @endtable
 */
#define expF128UI64( a64 ) ((int_fast32_t) ((a64)>>48) & 0x7FFF)

/**
 * @macroname fracF128UI64
 *
 * @description
 * The upper 48 bits of the fraction of a binary128 number, without the
 * leading bit of the significand, which is implicit.
 *
 * @params_macro
 * @row{a64, @d{The upper 64 bits of the number.}}
 * @endtable
 */
#define fracF128UI64( a64 ) ((a64) & UINT64_C( 0x0000FFFFFFFFFFFF ))

/**
 * @macroname packToF128UI64
 *
 * @description
 * The upper 64 bits of the binary128 number with a sign, an exponent and a
 * significand, which are added: if the leading bit of the significand is
 * given (bit 48 of @p sig64), it adds 1 to the exponent.
 *
 * @params_macro
 * @row{sign, @d{The sign: true if the number is negative.}}
 * @row{exp, @d{The biased exponent.}}
 * @row{sig64, @d{The upper bits of the significand.}}
 * @endtable
 */
#define packToF128UI64( sign, exp, sig64 ) \
    (((uint_fast64_t) (sign)<<63) + ((uint_fast64_t) (exp)<<48) + (sig64))

/**
 * @macroname isNaNF128UI
 *
 * @description
 * True if a binary128 number is a NaN, quiet or signaling. It evaluates its
 * arguments more than once.
 *
 * @params_macro
 * @row{a64, @d{The upper 64 bits of the number.}}
 * @row{a0, @d{The lower 64 bits of the number.}}
 * @endtable
 */
#define isNaNF128UI( a64, a0 ) \
    (((~(a64) & UINT64_C( 0x7FFF000000000000 )) == 0) \
        && (a0 || ((a64) & UINT64_C( 0x0000FFFFFFFFFFFF ))))

/**
 * @macroname softfloat_isSigNaNF128UI
 *
 * @description
 * True if a binary128 number is a signaling NaN: a NaN whose upper bit of the
 * fraction is 0. It evaluates its arguments more than once.
 *
 * @params_macro
 * @row{uiA64, @d{The upper 64 bits of the number.}}
 * @row{uiA0, @d{The lower 64 bits of the number.}}
 * @endtable
 */
#define softfloat_isSigNaNF128UI( uiA64, uiA0 ) \
    ((((uiA64) & UINT64_C( 0x7FFF800000000000 )) \
        == UINT64_C( 0x7FFF000000000000 )) \
        && ((uiA0) || ((uiA64) & UINT64_C( 0x00007FFFFFFFFFFF ))))

/**
 * @macroname defaultNaNF128UI64
 *
 * @description
 * The upper 64 bits of the NaN that an invalid operation returns: the default
 * NaN of arm64, positive and quiet, with no other bit of the fraction set.
 */
#define defaultNaNF128UI64 UINT64_C( 0x7FFF800000000000 )

/**
 * @macroname defaultNaNF128UI0
 *
 * @description
 * The lower 64 bits of the NaN that an invalid operation returns.
 */
#define defaultNaNF128UI0 UINT64_C( 0 )

/**
 * @macroname softfloat_approxRecip32_1
 *
 * @description
 * An approximation of the reciprocal of a number from 1 up to 2, as a
 * fraction of 32 bits, never above the reciprocal: the estimate of the
 * quotient of __divtf3(). SoftFloat computes it by this division where the
 * processor divides 64 bits by 32 (SOFTFLOAT_FAST_DIV64TO32), as arm64 does.
 *
 * @params_macro
 * @row{a, @d{The number, with one integer bit (bit 31, which is set) and 31
 *   bits of fraction.}}
 * @endtable
 */
#define softfloat_approxRecip32_1( a ) \
    ((uint32_t) (UINT64_C( 0x7FFFFFFFFFFFFFFF ) / (uint32_t) (a)))

/** @prototypes */

/* The arithmetic and the comparisons of binary128 numbers: f128.c. */
float128_t __addtf3( float128_t a, float128_t b );
float128_t __subtf3( float128_t a, float128_t b );
float128_t __multf3( float128_t a, float128_t b );
float128_t __divtf3( float128_t a, float128_t b );
bool __sf_f128_eq( float128_t a, float128_t b );
bool __sf_f128_lt( float128_t a, float128_t b );
bool __sf_f128_le( float128_t a, float128_t b );

/* The comparisons that the compiler calls: ../tf.c. */
int32_t __eqtf2(float128_t a, float128_t b);
int32_t __netf2(float128_t a, float128_t b);
int32_t __lttf2(float128_t a, float128_t b);
int32_t __letf2(float128_t a, float128_t b);
int32_t __gttf2(float128_t a, float128_t b);
int32_t __getf2(float128_t a, float128_t b);
int32_t __unordtf2(float128_t a, float128_t b);

/* The steps of the arithmetic: s_f128.c. */
float128_t
 __sf_addMagsF128(
     uint_fast64_t uiA64,
     uint_fast64_t uiA0,
     uint_fast64_t uiB64,
     uint_fast64_t uiB0,
     bool signZ
 );
float128_t
 __sf_subMagsF128(
     uint_fast64_t uiA64,
     uint_fast64_t uiA0,
     uint_fast64_t uiB64,
     uint_fast64_t uiB0,
     bool signZ
 );
float128_t
 __sf_normRoundPackToF128(
     bool sign, int_fast32_t exp, uint_fast64_t sig64, uint_fast64_t sig0 );
float128_t
 __sf_roundPackToF128(
     bool sign,
     int_fast32_t exp,
     uint_fast64_t sig64,
     uint_fast64_t sig0,
     uint_fast64_t sigExtra
 );
sf_exp32_sig128_t
 __sf_normSubnormalF128Sig( uint_fast64_t sig64, uint_fast64_t sig0 );
sf_uint128_t
 __sf_propagateNaNF128UI(
     uint_fast64_t uiA64,
     uint_fast64_t uiA0,
     uint_fast64_t uiB64,
     uint_fast64_t uiB0
 );

/* The operations on integers of 128 bits: primitives.c. */
sf_uint128_t
 __sf_shiftRightJam128( uint64_t a64, uint64_t a0, uint_fast32_t dist );
sf_uint128_extra_t
 __sf_shiftRightJam128Extra(
     uint64_t a64, uint64_t a0, uint64_t extra, uint_fast32_t dist );
sf_uint128_extra_t
 __sf_shortShiftRightJam128Extra(
     uint64_t a64, uint64_t a0, uint64_t extra, uint_fast8_t dist );
sf_uint128_t
 __sf_add128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 );
sf_uint128_t
 __sf_sub128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 );
bool __sf_lt128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 );
bool __sf_le128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 );
bool __sf_eq128( uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0 );
sf_uint128_t
 __sf_shortShiftLeft128( uint64_t a64, uint64_t a0, uint_fast8_t dist );
sf_uint128_t __sf_mul64To128( uint64_t a, uint64_t b );
void
 __sf_mul128To256M(
     uint64_t a64, uint64_t a0, uint64_t b64, uint64_t b0, uint64_t *zPtr );
sf_uint128_t __sf_mul128By32( uint64_t a64, uint64_t a0, uint32_t b );
uint_fast8_t __sf_countLeadingZeros64( uint64_t a );

/** @endprototypes */

#endif /* !_LIBM_ARM64_SOFTFLOAT_H_ */
