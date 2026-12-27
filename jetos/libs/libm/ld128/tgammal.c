/*
 * Implementation of the true gamma function (as opposed to lgamma)
 * for 128-bit long double.
 *
 * Copyright (c) 2006-2024, Arm Limited.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * SPDX-License-Identifier: MIT OR Apache-2.0 WITH LLVM-exception
 *
 * Modified by Kirill Brazhnikov, 2026-12-23: ported from FreeBSD
 * contrib/arm-optimized-routines/math/tgamma128.c and tgamma128.h (main,
 * 2813ca7d2514), which FreeBSD's lib/msun/ld128/b_tgammal.c builds as tgammal()
 * (tgamma128 defined as tgammal), to libpok's mathematical library, as
 * ld128/tgammal.c: the code for the long double of arm64 (binary128, whose
 * leading bit is implicit), built for that architecture only, the code for the
 * other format being in libpok/libm/ld80/tgammal.c; tgamma128() is tgammal();
 * the constants and the tables of tgamma128.h (Copyright (c) 2006-2023, Arm
 * Limited, under the same licence) are written in this file, before the
 * functions, but for max_x, which no function uses (-Wunused-const-variable);
 * the comments that described the functions are in their Doxygen headers;
 * lenof() is that of math_private.h; the check of the long double format (#if
 * LDBL_MANT_DIG == 113), which the build of the file for arm64 only makes, is
 * left out; the alias of the binary128 name (__weak_reference of b_tgammal.c),
 * which libpok doesn't have, is left out; improved, to an error of at most 2
 * ulp for a positive argument and 4 ulp for a negative one (Arm's code: up to
 * 4.9 and 6.8 ulp, measured): tgamma_large() computes x^(x-1/2) * e^-(x-1/2) as
 * e raised to the power (x-1/2) * (log(x) - 1), that power as a sum of two long
 * doubles from the logarithm in extra precision of __k_logl()
 * (libpok/libm/ld128/logl.c) and fmal(), and the exponential of the sum from
 * __k_expl() (libpok/libm/ld128/expl.c), scaled by scalbnl() last, where Arm
 * squared powl() of x to the power (x-1/2)/2, which doubled its error; for x in
 * [2, 8), tgammal() multiplies the factors (x-1) to (x-i+1), which are exact,
 * as a sum of two long doubles with fmal(), where Arm evaluated the product as
 * a rounded polynomial in t (the cases of a switch, with
 * __builtin_unreachable() for the others), and keeps gamma(x) for x in
 * [1/32, 8) as a sum g_hi + g_lo; sin_pi_x_over_pi() computes pi*fracpart as a
 * sum of two long doubles, with fmal() and pi_lo, the rest of pi, and takes its
 * sine or cosine with __kernel_sinl() or __kernel_cosl(), where Arm called
 * sinl() or cosl() of the rounded product; the reciprocals of a product (the
 * reflection formula, and 1/(g*x) of tgamma_tiny()) are computed by the new
 * function recip_prod() with exact products and one rounding; the file and the
 * functions have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; the requirement of poly() that had two "shall"
 * is split.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * This module implements the float128 gamma function under the name
 * tgamma128. It's expected to be suitable for integration into system
 * maths libraries under the standard name tgammal, if long double is
 * 128-bit. Such a library will probably want to check the error
 * handling and optimize the initial process of extracting the
 * exponent, which is done here by simple and portable (but
 * potentially slower) methods.
 */

/**
 * @file
 * tgammal() of libm for the long double of arm64 (FreeBSD's
 * copy of Arm's optimized routines): the gamma function.
 */

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>

#include "math_private.h"

/* Coefficients of the polynomial used in the tgamma_large() subroutine */
static const long double coeffs_large[] = {
     0x1.8535745aa79569579b9eec0f3bbcp+0L,
     0x1.0378f83c6fb8f0e51269f2b4a973p-3L,
     0x1.59f6a05094f69686c3380f4e2783p-8L,
    -0x1.0b291dee952a82764a4859b081a6p-8L,
    -0x1.6dd301b2205bf936b5a3eaad0dbbp-12L,
     0x1.387a8b5f38dd77e7f139b1021e86p-10L,
     0x1.bca46637f65b13750c728cc29e40p-14L,
    -0x1.d80401c00aef998c9e303151a51cp-11L,
    -0x1.49cb6bb09f935a2053ccc2cf3711p-14L,
     0x1.4e950204437dcaf2be77f73a6f45p-10L,
     0x1.cb711a2d65f188bf60110934d6bep-14L,
    -0x1.7d7ff4bc95dc7faefc5e767f70f1p-9L,
    -0x1.0305ab9760cddb0d833e73766836p-12L,
     0x1.3ef6c84bf1cd5c3f65ac2693bb5bp-7L,
     0x1.bb4144740ad9290123fdcea684aap-11L,
    -0x1.72ab4e88272a229bfafd192450f0p-5L,
     0x1.80c70ac6eb3b7a698983d25a62b8p-12L,
     0x1.e222791c6743ce3e3cae220fb236p-3L,
     0x1.1a2dca1c82a9326c52b465f7cb7ap-2L,
    -0x1.9d204fa235a42cd901b123d2ad47p+1L,
     0x1.55b56d1158f77ddb1c95fc44ab02p+0L,
     0x1.37f900a11dbd892abd7dde533e2dp+5L,
    -0x1.2da49f4188dd89cb958369ef2401p+7L,
     0x1.fdae5ec3ec6eb7dffc09edbe6c14p+7L,
    -0x1.61433cebe649098c9611c4c7774ap+7L,
};

/* Coefficients of the polynomial used in the tgamma_tiny() subroutine */
static const long double coeffs_tiny[] = {
     0x1.0000000000000000000000000000p+0L,
     0x1.2788cfc6fb618f49a37c7f0201fep-1L,
    -0x1.4fcf4026afa2dceb8490ade22796p-1L,
    -0x1.5815e8fa27047c8f42b5d9217244p-5L,
     0x1.5512320b43fbe5dfa771333518f7p-3L,
    -0x1.59af103c340927bffdd44f954bfcp-5L,
    -0x1.3b4af28483e210479657e5543366p-7L,
     0x1.d919c527f6070bfce9b29c2ace9cp-8L,
    -0x1.317112ce35337def3556a18aa178p-10L,
    -0x1.c364fe77a6f27677b985b1fa2e1dp-13L,
     0x1.0c8a7a19a3fd40fe1f7e867efe7bp-13L,
    -0x1.51cf9f090b5dc398ba86305e3634p-16L,
    -0x1.4e80f64c04a339740de06ca9fa4ap-20L,
     0x1.241ddc2aef2ec20e58b08f2fda17p-20L,
};

/* The location within the interval [1,2] where gamma has a minimum.
 * Specified as the sum of two 128-bit values, for extra precision. */
static const long double min_x_hi = 0x1.762d86356be3f6e1a9c8865e0a4fp+0L;
static const long double min_x_lo = 0x1.ac54d7d218de21303a7c60f08840p-118L;

/* The actual minimum value that gamma takes at that location.
 * Again specified as the sum of two 128-bit values. */
static const long double min_y_hi = 0x1.c56dc82a74aee8d8851566d40f32p-1L;
static const long double min_y_lo = 0x1.8ed98685742c353ce55e5794686fp-114L;

/* Coefficients of the polynomial used in the tgamma_central() subroutine
 * for computing gamma on the interval [1,min_x] */
static const long double coeffs_central_neg[] = {
     0x1.b6c53f7377b83839c8a292e43b69p-2L,
     0x1.0bae9f40c7d09ed76e732045850ap-3L,
     0x1.4981175e14d04c3530e51d01c5fep-3L,
     0x1.79f77aaf032c948af3a9edbd2061p-4L,
     0x1.1e97bd10821095a5b79fbfdfa1a3p-4L,
     0x1.8071ce0935e4dcf0b33b0fbec7c1p-5L,
     0x1.0b44c2f92982f887b55ec36dfdb0p-5L,
     0x1.6df1de1e178ef72ca7bd63d40870p-6L,
     0x1.f63f502bde27e81c0f5e13479b43p-7L,
     0x1.57fd67d901f40ea011353ad89a0ap-7L,
     0x1.d7151376eed187eb753e2273cafcp-8L,
     0x1.427162b5c6ff1d904c71ef53e37cp-8L,
     0x1.b954b8c3a56cf93e49ef6538928ap-9L,
     0x1.2dff2ec26a3ae5cd3aaccae7a09ep-9L,
     0x1.9d35250d9b9378d9b59df734537ap-10L,
     0x1.1b2c0c48b9855a28f6dbd6fdff3cp-10L,
     0x1.7e0db39bb99cdb52b028d9359380p-11L,
     0x1.2164b5e1d364a0b5eaf97c436aa7p-11L,
     0x1.27521cf5fd24dcdf43524e6add11p-13L,
     0x1.06461d62243bf9a826b42349672fp-10L,
    -0x1.2b852abead28209b4e0c756dc46ep-9L,
     0x1.be673c11a72c826115ec6d286c14p-8L,
    -0x1.fd9ce330c215c31fcd3cb53c42ebp-7L,
     0x1.fa362bd2dc68f41abef2d8600acdp-6L,
    -0x1.a21585b2f52f8b23855de8e452edp-5L,
     0x1.1f234431ed032052fc92e64e0493p-4L,
    -0x1.40d332476ca0199c60cdae3f9132p-4L,
     0x1.1d45dc665d86012eba2eea199cefp-4L,
    -0x1.8491016cdd08dc9be7ade9b5fef3p-5L,
     0x1.7e7e2fbc6d49ad484300d6add324p-6L,
    -0x1.e63fe3f874a37276a8d7d8b705ecp-8L,
     0x1.30a2a73944f8c84998314d69c23fp-10L,
};

/* Coefficients of the polynomial used in the tgamma_central() subroutine
 * for computing gamma on the interval [min_x,2] */
static const long double coeffs_central_pos[] = {
     0x1.b6c53f7377b83839c8a292e22aa2p-2L,
    -0x1.0bae9f40c7d09ed76e72e1c955dep-3L,
     0x1.4981175e14d04c3530ee5e1ecebcp-3L,
    -0x1.79f77aaf032c948ac983d77f3e07p-4L,
     0x1.1e97bd10821095ab7dc94936cc11p-4L,
    -0x1.8071ce0935e4d7edef8cbf2a1cf1p-5L,
     0x1.0b44c2f929837fafef7b5d9e80f1p-5L,
    -0x1.6df1de1e175fe2a51faa25cddbb4p-6L,
     0x1.f63f502be57d11aed2cfe90843ffp-7L,
    -0x1.57fd67d852f230015b9f64770273p-7L,
     0x1.d715138adc07e5fce81077070357p-8L,
    -0x1.4271618e9fda8992a667adb15f4fp-8L,
     0x1.b954d15d9eb772e80fdd760672d7p-9L,
    -0x1.2dfe391241d3cb79c8c15182843dp-9L,
     0x1.9d44396fcd48451c3ba924cee814p-10L,
    -0x1.1ac195fb99739e341589e39803e6p-10L,
     0x1.82e46127b68f002770826e25f146p-11L,
    -0x1.089dacd90d9f41493119ac178359p-11L,
     0x1.6993c007b20394a057d21f3d37f8p-12L,
    -0x1.ec43a709f4446560c099dec8e31bp-13L,
     0x1.4ba36322f4074e9add9450f003cap-13L,
    -0x1.b3f83a977965ca1b7937bf5b34cap-14L,
     0x1.10af346abc09cb25a6d9fe810b6ep-14L,
    -0x1.38d8ea1188f242f50203edc395bdp-15L,
     0x1.39add987a948ec56f62b721a4475p-16L,
    -0x1.02a4e141f286c8a967e2df9bc9adp-17L,
     0x1.433b50af22425f546e87113062d7p-19L,
    -0x1.0c7b73cb0013f00aafc103e8e382p-21L,
     0x1.b852de313ec38da2297f6deaa6b4p-25L,
};

/* 128-bit float value of pi, used by the sin_pi_x_over_pi subroutine
 */
static const long double pi = 0x1.921fb54442d18469898cc51701b8p+1L;

/* pi - pi rounded, used by the sin_pi_x_over_pi subroutine */
static const long double pi_lo = 0x1.cd129024e088a67cc74020bbea64p-114L;

/**
 * @funcname poly
 *
 * @description
 * Evaluates by Horner's rule the polynomial whose n coefficients coeffs points
 * to, the constant term first, at x (Arm's helper routine): coeffs[0] +
 * x*(coeffs[1] + ... + x*coeffs[n-1]).
 *
 * @params
 * @table
 * @row{coeffs, const long double *, [in] The coefficients, the constant term
 *   first.}
 * @row{n, size_t, [in] Their number, at least 1.}
 * @row{x, long double, [in] The point.}
 * @endtable
 *
 * @return The value of the polynomial at x.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, long double, The value of the part of the polynomial evaluated
 *   so far}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_POLY_01}: If @p n is at least 1, @p poly()
 *   shall return the polynomial whose @p n coefficients @p coeffs points to,
 *   the constant term first, evaluated at @p x by Horner's rule, each product
 *   and each sum rounded to the long double.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_POLY_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_POLY_02, LLRQ_LIBM_TGAMMAL_ARM64_POLY_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_POLY_01}: @p poly() shall decrement @p n and
 *   set @p result to @p{coeffs[n]}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_POLY_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_POLY_02}: While @p n is greater than 0,
 *   @p poly() shall decrement @p n and set @p result to @p{(result * x) +
 *   coeffs[n]}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_POLY_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_POLY_03}: @p poly() shall then return
 *   @p result.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_POLY_01}
 *
 * @design
 * 1. Set @p result to @p{coeffs[--n]}. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_POLY_01}
 * 2. While @p n is greater than @p 0: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_POLY_02}
 *    1. Set @p result to @p{(result * x) + coeffs[--n]}.
 * 3. Return @p result. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_POLY_03}
 *
 * @calls
 * None.
 */
static long double poly(const long double *coeffs, size_t n, long double x)
{
    long double result = coeffs[--n];

    while (n > 0) {
        result = (result * x) + coeffs[--n];
    }

    return result;
}

/**
 * @funcname sin_pi_x_over_pi
 *
 * @description
 * Computes sin(pi*x)/pi, for the reflection formula that relates gamma(-x) and
 * gamma(x) (Arm's comment): @p remquol() reduces x to fracpart, of magnitude at
 * most 1/4, with the quotient by 1/2, whose bit 1 gives the sign and bit 0 the
 * choice of the sine or the cosine; pi*fracpart is computed as the sum hi + lo,
 * with @p fmal() and pi_lo, the rest of pi, and its sine or cosine taken with
 * @p{__kernel_sinl()} or @p{__kernel_cosl()}; below 2 raised to the power -58,
 * the sine of pi*fracpart divided by pi is fracpart.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, finite (@p tgammal() passes a
 *   negative one).}
 * @endtable
 *
 * @return The sine of pi times x divided by pi.
 *
 * @globals
 * @table
 * @row{pi, const long double, pi, rounded to the long double}
 * @row{pi_lo, const long double, pi minus @p pi, rounded}
 * @endtable
 *
 * @locals
 * @table
 * @row{quo, int, The lower bits of the quotient of @p x by 1/2, then its bit 0}
 * @row{fracpart, long double, The remainder of @p x by 1/2}
 * @row{hi, long double, The high part of pi times @p fracpart}
 * @row{lo, long double, The low part of pi times @p fracpart}
 * @row{s, long double, The sine or the cosine of pi times @p fracpart}
 * @row{sign, long double, The sign of the result, 1 or -1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}: If @p x is finite and
 *   not an integer, @p{sin_pi_x_over_pi()} shall return the sine of pi times
 *   @p x divided by pi within 2 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_02,
 *     LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_03,
 *     LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_04,
 *     LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_05,
 *     LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_06}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_02}: If @p x is an integer,
 *   @p{sin_pi_x_over_pi()} shall return +0 or -0.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}: @p{sin_pi_x_over_pi()}
 *   shall call @p remquol() once with @p x, @p{0.5L} and the address of @p quo,
 *   set @p fracpart to its result, @p sign to @p{-1.0L} if bit 1 of @p quo is
 *   set and to @p{1.0L} if it is not, and @p quo to @p{quo & 1}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_02}: If @p quo is then 0
 *   and the result of @p fabsl() called once with @p fracpart is less than
 *   @p{0x1.p-58L}, @p{sin_pi_x_over_pi()} shall return @p{sign * fracpart}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_03}: If @p quo is then 1,
 *   or the magnitude of @p fracpart is at least @p{0x1.p-58L},
 *   @p{sin_pi_x_over_pi()} shall set @p hi to @p{pi * fracpart} and @p lo to
 *   the result of @p fmal() called once with @p pi, @p fracpart and @p{-hi},
 *   plus @p{pi_lo * fracpart}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_04}: If @p quo is then 0
 *   and the magnitude of @p fracpart is at least @p{0x1.p-58L},
 *   @p{sin_pi_x_over_pi()} shall call @p{__kernel_sinl()} once with @p hi,
 *   @p lo and 1, and set @p s to its result.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_05}: If @p quo is then 1,
 *   @p{sin_pi_x_over_pi()} shall call @p{__kernel_cosl()} once with @p hi and
 *   @p lo, and set @p s to its result.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_06}: If @p quo is then 1,
 *   or the magnitude of @p fracpart is at least @p{0x1.p-58L},
 *   @p{sin_pi_x_over_pi()} shall return @p{sign * s / pi}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}
 *
 * @design
 * 1. Call @p remquol() with the arguments @p x, @p{0.5L} and @p{&quo}, and
 *    store the result in @p fracpart.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}
 * 2. Set @p sign to @p{1.0L}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}
 * 3. If @p{(quo & 2)} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}
 *    1. Set @p sign to @p{-sign}.
 * 4. Keep only the bits @p 1 of @p quo.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_01}
 * 5. If @p quo is equal to @p 0 and @p{fabsl(fracpart)} is less than
 *    @p{0x1.p-58L}: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_02}
 *    1. Return @p{sign * fracpart}.
 * 6. Set @p hi to @p{pi * fracpart}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_03}
 * 7. Call @p fmal() with the arguments @p pi, @p fracpart and @p{-hi}, and set
 *    @p lo to its result plus @p{pi_lo * fracpart}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_03}
 * 8. If @p quo is equal to @p 0:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_04}
 *    1. Call @p{__kernel_sinl()} with the arguments @p hi, @p lo and @p 1, and
 *       store the result in @p s.
 * 9. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_05}
 *    1. Call @p{__kernel_cosl()} with the arguments @p hi and @p lo, and store
 *       the result in @p s.
 * 10. Return @p{sign * s / pi}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_ARM64_SIN_PI_X_OVER_PI_06}
 *
 * @calls
 * - remquol()
 * - fabsl()
 * - fmal()
 * - `__kernel_sinl()`
 * - `__kernel_cosl()`
 */
static long double sin_pi_x_over_pi(long double x)
{
    int quo;
    long double fracpart = remquol(x, 0.5L, &quo);
    long double hi, lo, s;

    long double sign = 1.0L;
    if (quo & 2) {
        sign = -sign;
    }
    quo &= 1;

    if (quo == 0 && fabsl(fracpart) < 0x1.p-58L) {
        /* For numbers this size, sin(pi*x) is so close to pi*x that
         * sin(pi*x)/pi is indistinguishable from x in float128 */
        return sign * fracpart;
    }

    /* pi*fracpart as hi + lo, exactly but for pi_lo*fracpart */
    hi = pi * fracpart;
    lo = fmal(pi, fracpart, -hi) + pi_lo * fracpart;
    if (quo == 0) {
        s = __kernel_sinl(hi, lo, 1);
    } else {
        s = __kernel_cosl(hi, lo);
    }
    return sign * s / pi;
}

/**
 * @funcname recip_prod
 *
 * @description
 * Computes 1/((g_hi + g_lo)*x*y), the reciprocal of a product whose first
 * factor is a number in two parts, so that the division alone rounds: the
 * products are exact but for their low parts (@p fmal() gives the rounding
 * error of each), the product is normalized to a sum e_hi + e_lo, and its
 * reciprocal is q*(1 + rho), q being 1/e_hi and rho the rest, of the order of
 * e_lo/e_hi. @p tgammal(), @p{tgamma_large()} and @p{tgamma_tiny()} call it for
 * the reflection formula and for 1/(g*x).
 *
 * @params
 * @table
 * @row{g_hi, long double, [in] The high part of the first factor.}
 * @row{g_lo, long double, [in] Its low part, of magnitude not greater than an
 *   ulp of @p{g_hi}.}
 * @row{x, long double, [in] The second factor.}
 * @row{y, long double, [in] The third factor.}
 * @endtable
 *
 * @return The reciprocal of the product, rounded once.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d_hi, long double, The product of @p{g_hi} and @p x, rounded}
 * @row{d_lo, long double, The rest of the product of @p{g_hi + g_lo} and @p x}
 * @row{e_hi, long double, The high part of the product of the three factors}
 * @row{e_lo, long double, Its low part}
 * @row{w, long double, The sum of @p{e_hi} and @p{e_lo}, rounded}
 * @row{q, long double, The reciprocal of @p{e_hi}, rounded}
 * @row{rho, long double, The relative correction of @p q}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}: If @p{g_hi}, @p x and @p y
 *   are finite and not zero, the magnitude of @p{g_lo} is not greater than an
 *   ulp of @p{g_hi}, and the product of @p{g_hi + g_lo}, @p x and @p y and its
 *   reciprocal are of magnitudes between the smallest and the largest normal
 *   long double, @p{recip_prod()} shall return the reciprocal of that product
 *   within 1 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}: @p{recip_prod()} shall set
 *   @p{d_hi} to @p{g_hi * x}, @p{d_lo} to @p{fmal(g_hi, x, -d_hi) + g_lo * x},
 *   @p{e_hi} to @p{d_hi * y}, @p{e_lo} to @p{fmal(d_hi, y, -e_hi) + d_lo * y},
 *   @p w to @p{e_hi + e_lo}, then @p{e_lo} to @p{(e_hi - w) + e_lo} and
 *   @p{e_hi} to @p w, @p q to @p{1.0L / e_hi} and @p rho to @p{fmal(-q, e_hi,
 *   1.0L) - q * e_lo}, and return @p{fmal(q, rho, q)}, calling @p fmal() four
 *   times.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 *
 * @design
 * 1. Set @p{d_hi} to @p{g_hi * x}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 * 2. Call @p fmal() with the arguments @p{g_hi}, @p x and @p{-d_hi}, and set
 *    @p{d_lo} to its result plus @p{g_lo * x}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 * 3. Set @p{e_hi} to @p{d_hi * y}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 * 4. Call @p fmal() with the arguments @p{d_hi}, @p y and @p{-e_hi}, and set
 *    @p{e_lo} to its result plus @p{d_lo * y}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 * 5. Set @p w to @p{e_hi + e_lo}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 * 6. Set @p{e_lo} to @p{(e_hi - w) + e_lo}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 * 7. Set @p{e_hi} to @p w. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 * 8. Set @p q to @p{1.0L / e_hi}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 * 9. Call @p fmal() with the arguments @p{-q}, @p{e_hi} and @p{1.0L}, and set
 *    @p rho to its result minus @p{q * e_lo}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 * 10. Call @p fmal() with the arguments @p q, @p rho and @p q, and return its
 *     result. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_RECIP_PROD_01}
 *
 * @calls
 * - fmal()
 */
static long double recip_prod(long double g_hi, long double g_lo,
                              long double x, long double y)
{
    long double d_hi = g_hi * x;
    long double d_lo = fmal(g_hi, x, -d_hi) + g_lo * x;
    long double e_hi = d_hi * y;
    long double e_lo = fmal(d_hi, y, -e_hi) + d_lo * y;
    long double w = e_hi + e_lo;
    long double q;
    long double rho;

    /* The product as a normalized sum e_hi + e_lo */
    e_lo = (e_hi - w) + e_lo;
    e_hi = w;
    /* 1/(e_hi + e_lo) = q*(1 + rho), rho of the order of e_lo/e_hi */
    q = 1.0L / e_hi;
    rho = fmal(-q, e_hi, 1.0L) - q * e_lo;
    return fmal(q, rho, q);
}

/**
 * @funcname tgamma_large
 *
 * @description
 * Computes the gamma function of x for x at least 8 (Arm: tgamma(x) on the
 * assumption that x >= 8), or, for the magnitude x of a negative argument,
 * 1/(gamma(x)*x*negadjust), the reflection formula: gamma(x) is
 * x^(x-1/2)*e^-(x-1/2)*K, K a polynomial in 1/x (@p{coeffs_large}); the power
 * is e^L, L = (x - 1/2)*(log(x) - 1), whose error is the relative error of the
 * result: L, up to about 13600, is computed as the sum s + b from the logarithm
 * in extra precision lg.hi + lg.lo of @p{__k_logl()} (lg.hi - 1 and x - 1/2 are
 * exact for x at least 8, and @p fmal() gives the rounding error of their
 * product), and e^L as 2^k*(h + l)*(1 + b) from @p{__k_expl()}; (h + l)*K is
 * the sum r + rl, the product h*p exact, and the scaling by 2^k comes last
 * (@p scalbnl()), so that a result that overflows, or for a negative argument
 * underflows, does so only there.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, at least 8, or the magnitude of a
 *   negative argument.}
 * @row{negative, bool, [in] Whether the argument of @p tgammal() was negative:
 *   @p x is then its magnitude.}
 * @row{negadjust, long double, [in] For a negative argument, its sine of pi
 *   times it divided by pi (@p{sin_pi_x_over_pi()}); not used otherwise.}
 * @endtable
 *
 * @return The gamma function of x, or 1/(gamma(x)*x*negadjust) for a negative
 * argument; an infinity or 0 when it overflows or underflows.
 *
 * @globals
 * @table
 * @row{coeffs_large, const long double[], The coefficients of the polynomial K
 *   in 1/x}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, long double, 1/x}
 * @row{p, long double, The polynomial K at @p t}
 * @row{lg, logl_ld_t, The natural logarithm of @p x as the sum @p{lg.hi +
 *   lg.lo}}
 * @row{xh, long double, @p{x - 1 / 2}}
 * @row{a, long double, The product of @p xh and @p{lg.hi - 1}, rounded}
 * @row{b, long double, The rest of L, then the rest of @p{a + b}}
 * @row{s, long double, L rounded}
 * @row{h, long double, The high part of e^s/2^k}
 * @row{l, long double, The low part of e^s/2^k, then of e^L/2^k}
 * @row{r, long double, The high part of e^L*K/2^k}
 * @row{rl, long double, The low part of e^L*K/2^k}
 * @row{k, int, The exponent of 2 of e^s}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}: If @p negative is false,
 *   @p x is finite and at least 8, and the gamma function of @p x is not
 *   greater than the largest finite long double, @p{tgamma_large()} shall
 *   return the gamma function of @p x within 2 ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_02}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_02}: If @p negative is false,
 *   @p x is finite and at least 8, and the gamma function of @p x is greater
 *   than the largest finite long double, @p{tgamma_large()} shall return
 *   @p{HUGE_VALL} and raise @p{FE_OVERFLOW}, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_02}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_03}: If @p negative is true,
 *   @p x is finite and at least 8, and @p negadjust is finite and not zero,
 *   @p{tgamma_large()} shall return the reciprocal of the product of the gamma
 *   function of @p x, @p x and @p negadjust within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}: @p{tgamma_large()} shall
 *   set @p t to @p{1 / x}, @p p to the result of @p poly() called once with
 *   @p{coeffs_large}, @p{lenof(coeffs_large)} and @p t, call @p{__k_logl()}
 *   once with @p x and the address of @p lg, set @p xh to @p{x - 0.5L}, @p a to
 *   @p{xh * (lg.hi - 1)}, @p b to @p{fmal(xh, lg.hi - 1, -a) + xh * lg.lo},
 *   @p s to @p{a + b} and @p b to @p{(a - s) + b}, call @p{__k_expl()} once
 *   with @p s and the addresses of @p h, @p l and @p k, add @p{(h + l) * b} to
 *   @p l, and set @p r to @p{h * p} and @p rl to @p{fmal(h, p, -r) + l * p},
 *   calling @p fmal() twice.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_02,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_03}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_02}: If @p negative is false,
 *   @p{tgamma_large()} shall return the result of @p scalbnl() called once with
 *   @p{r + rl} and @p k.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_03}: If @p negative is true,
 *   @p{tgamma_large()} shall return the result of @p scalbnl() called once with
 *   the result of @p{recip_prod()} called once with @p r, @p rl, @p x and
 *   @p negadjust, and @p{-k}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_03}
 *
 * @design
 * 1. Set @p t to @p{1 / x}. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 2. Call @p poly() with the arguments @p{coeffs_large},
 *    @p{lenof(coeffs_large)} and @p t, and store the result in @p p.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 3. Call @p{__k_logl()} with the arguments @p x and @p{&lg}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 4. Set @p xh to @p{x - 0.5L}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 5. Set @p a to @p{xh * (lg.hi - 1)}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 6. Call @p fmal() with the arguments @p xh, @p{lg.hi - 1} and @p{-a}, and set
 *    @p b to its result plus @p{xh * lg.lo}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 7. Set @p s to @p{a + b}. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 8. Set @p b to @p{(a - s) + b}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 9. Call @p{__k_expl()} with the arguments @p s, @p{&h}, @p{&l} and @p{&k}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 10. Add @p{(h + l) * b} to @p l.
 *     @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 11. Set @p r to @p{h * p}. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 12. Call @p fmal() with the arguments @p h, @p p and @p{-r}, and set @p rl to
 *     its result plus @p{l * p}.
 *     @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_01}
 * 13. If @p negative is false: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_02}
 *     1. Call @p scalbnl() with the arguments @p{r + rl} and @p k, and return
 *        its result.
 * 14. Call @p{recip_prod()} with the arguments @p r, @p rl, @p x and
 *     @p negadjust, call @p scalbnl() with the result and @p{-k}, and return
 *     its result. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_LARGE_03}
 *
 * @calls
 * - poly()
 * - `__k_logl()`
 * - fmal()
 * - `__k_expl()`
 * - scalbnl()
 * - recip_prod()
 */
static long double tgamma_large(long double x,
                                bool negative, long double negadjust)
{
    /*
     * In this range we compute gamma(x) as x^(x-1/2) * e^-(x-1/2) * K,
     * where K is a correction factor computed as a polynomial in 1/x.
     *
     * (Vaguely inspired by the form of the Lanczos approximation, but
     * I tried the Lanczos approximation itself and it suffers badly
     * from big cancellation leading to loss of significance.)
     */
    long double t = 1 / x;
    long double p = poly(coeffs_large, lenof(coeffs_large), t);
    logl_ld_t lg;
    long double xh, a, b, s, h, l, r, rl;
    int k;

    /*
     * x^(x-1/2) * e^-(x-1/2) is e^L, L = (x-1/2) * (log(x) - 1), whose
     * error is the relative error of the result: L, up to about 13600,
     * is computed as a sum s + b, from log(x) as the sum lg.hi + lg.lo
     * of __k_logl() (lg.hi - 1 and x - 1/2 are exact for x >= 8, and
     * fmal() gives the rounding error of their product).
     */
    __k_logl(x, &lg);
    xh = x - 0.5L;
    a = xh * (lg.hi - 1);
    b = fmal(xh, lg.hi - 1, -a) + xh * lg.lo;
    s = a + b;
    b = (a - s) + b;

    /* e^L = 2^k * (h + l) * (1 + b): __k_expl() gives e^s */
    __k_expl(s, &h, &l, &k);
    l += (h + l) * b;

    /* (h + l) * K as r + rl, the product h * p exact */
    r = h * p;
    rl = fmal(h, p, -r) + l * p;

    /*
     * The scaling by 2^k comes last, so that a result that overflows
     * (or, for a negative x, underflows) does so only there.
     */
    if (!negative) {
        return scalbnl(r + rl, k);
    }
    /*
     * Apply the reflection formula as commented below: 1 / (gamma(x) *
     * x * negadjust), with gamma(x)/2^k as r + rl.
     */
    return scalbnl(recip_prod(r, rl, x, negadjust), -k);
}

/**
 * @funcname tgamma_tiny
 *
 * @description
 * Computes the gamma function of x for x from 2 raised to the power -113 to
 * 1/32 (Arm: tgamma(x) on the assumption that 0 <= x < 1/32), or, for the
 * magnitude x of a negative argument, 1/(gamma(x)*x*negadjust): g =
 * 1/(x*gamma(x)) is a polynomial in x (@p{coeffs_tiny}), and the result is
 * 1/(g*x), from @p{recip_prod()} with one rounding, or g/negadjust.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, or the magnitude of a negative
 *   argument, at least 2 raised to the power -113 and less than 1/32.}
 * @row{negative, bool, [in] Whether the argument of @p tgammal() was negative:
 *   @p x is then its magnitude.}
 * @row{negadjust, long double, [in] For a negative argument, its sine of pi
 *   times it divided by pi (@p{sin_pi_x_over_pi()}); not used otherwise.}
 * @endtable
 *
 * @return The gamma function of x, or 1/(gamma(x)*x*negadjust) for a negative
 * argument.
 *
 * @globals
 * @table
 * @row{coeffs_tiny, const long double[], The coefficients of the polynomial
 *   1/(x*gamma(x)) in x}
 * @endtable
 *
 * @locals
 * @table
 * @row{g, long double, 1/(x*gamma(x))}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_01}: If @p negative is false and
 *   @p x is at least 2 raised to the power -113 and less than 1/32,
 *   @p{tgamma_tiny()} shall return the gamma function of @p x within 2 ulp of
 *   the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_02}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_02}: If @p negative is true,
 *   @p x is at least 2 raised to the power -113 and less than 1/32, and
 *   @p negadjust is finite and not zero, @p{tgamma_tiny()} shall return the
 *   reciprocal of the product of the gamma function of @p x, @p x and
 *   @p negadjust within 2 ulp of the exact value when the rounding direction is
 *   to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_01}: @p{tgamma_tiny()} shall set
 *   @p g to the result of @p poly() called once with @p{coeffs_tiny},
 *   @p{lenof(coeffs_tiny)} and @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_02}: If @p negative is false,
 *   @p{tgamma_tiny()} shall return the result of @p{recip_prod()} called once
 *   with @p g, 0, @p x and @p{1.0L}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_03}: If @p negative is true,
 *   @p{tgamma_tiny()} shall return @p{g / negadjust}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_02}
 *
 * @design
 * 1. Call @p poly() with the arguments @p{coeffs_tiny}, @p{lenof(coeffs_tiny)}
 *    and @p x, and store the result in @p g.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_01}
 * 2. If @p negative is false: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_02}
 *    1. Call @p{recip_prod()} with the arguments @p g, @p 0, @p x and @p{1.0L},
 *       and return its result.
 * 3. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_TINY_03}
 *    1. Return @p{g / negadjust}.
 *
 * @calls
 * - poly()
 * - recip_prod()
 */
static long double tgamma_tiny(long double x,
                               bool negative, long double negadjust)
{
    /*
     * For x near zero, we use a polynomial approximation to
     * g = 1/(x*gamma(x)), and then return 1/(g*x).
     */
    long double g = poly(coeffs_tiny, lenof(coeffs_tiny), x);
    if (!negative) {
        return recip_prod(g, 0, x, 1.0L);
    } else {
        return g / negadjust;
    }
}

/**
 * @funcname tgamma_ultratiny
 *
 * @description
 * Computes the gamma function of x for x less than 2 raised to the power -113
 * (Arm: tgamma(x) on the assumption that 0 <= x < 2^-113), where it is 1/x
 * rounded, or, for the magnitude x of a negative argument, 1/negadjust
 * (negadjust is then the argument): the polynomial of @p{tgamma_tiny()} is
 * skipped, partly to save time and partly so that the tiny intermediate values
 * don't raise the underflow exception (Arm's comment).
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, or the magnitude of a negative
 *   argument, greater than 0 and less than 2 raised to the power -113.}
 * @row{negative, bool, [in] Whether the argument of @p tgammal() was negative:
 *   @p x is then its magnitude.}
 * @row{negadjust, long double, [in] For a negative argument, its sine of pi
 *   times it divided by pi (@p{sin_pi_x_over_pi()}); not used otherwise.}
 * @endtable
 *
 * @return 1/x or 1/negadjust.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_01}: If @p negative is
 *   false and @p x is not zero, @p{tgamma_ultratiny()} shall return the
 *   reciprocal of @p x rounded to the long double.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_01}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_02}: If @p negative is true
 *   and @p negadjust is not zero, @p{tgamma_ultratiny()} shall return the
 *   reciprocal of @p negadjust rounded to the long double.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_01}: If @p negative is
 *   false, @p{tgamma_ultratiny()} shall return @p{1.0L / x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_02}: If @p negative is
 *   true, @p{tgamma_ultratiny()} shall return @p{1.0L / negadjust}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_02}
 *
 * @design
 * 1. If @p negative is false:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_01}
 *    1. Return @p{1.0L / x}.
 * 2. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_ULTRATINY_02}
 *    1. Return @p{1.0L / negadjust}.
 *
 * @calls
 * None.
 */
static long double tgamma_ultratiny(long double x, bool negative,
                                    long double negadjust)
{
    /* On this interval, gamma can't even be distinguished from 1/x,
     * so we skip the polynomial evaluation in tgamma_tiny, partly to
     * save time and partly to avoid the tiny intermediate values
     * setting the underflow exception flag. */
    if (!negative) {
        return 1.0L / x;
    } else {
        return 1.0L / negadjust;
    }
}

/**
 * @funcname tgamma_central
 *
 * @description
 * Computes the gamma function of x for x from 1 to 2 (Arm: tgamma(x) on the
 * assumption that 1 <= x <= 2): t is the difference between x and the point
 * where the gamma function has its minimum, min_x_hi + min_x_lo (the first
 * subtraction is exact, x and min_x_hi having the same exponent, or x being 2),
 * and the result is min_y + p*t^2, min_y the minimum as min_y_hi + min_y_lo and
 * p a polynomial in -t on [1, m] and in t on [m, 2].
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, from 1 to 2.}
 * @endtable
 *
 * @return The gamma function of x.
 *
 * @globals
 * @table
 * @row{min_x_hi, const long double, The point of the minimum of the gamma
 *   function, rounded}
 * @row{min_x_lo, const long double, The rest of that point}
 * @row{coeffs_central_neg, const long double[], The coefficients of the
 *   polynomial in -t on [1, m]}
 * @row{coeffs_central_pos, const long double[], The coefficients of the
 *   polynomial in t on [m, 2]}
 * @row{min_y_lo, const long double, The rest of the minimum of the gamma
 *   function}
 * @row{min_y_hi, const long double, The minimum of the gamma function, rounded}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, long double, The difference between @p x and the point of the
 *   minimum}
 * @row{p, long double, The polynomial at @p{-t} or @p t}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_01}: If @p x is at least 1
 *   and not greater than 2, @p{tgamma_central()} shall return the gamma
 *   function of @p x within 2 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_02,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_03,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_01}: @p{tgamma_central()}
 *   shall set @p t to @p{(x - min_x_hi) - min_x_lo}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_02}: If @p t is less than 0,
 *   @p{tgamma_central()} shall set @p p to the result of @p poly() called once
 *   with @p{coeffs_central_neg}, @p{lenof(coeffs_central_neg)} and @p{-t}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_03}: If @p t is not less than
 *   0, @p{tgamma_central()} shall set @p p to the result of @p poly() called
 *   once with @p{coeffs_central_pos}, @p{lenof(coeffs_central_pos)} and @p t.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_04}: @p{tgamma_central()}
 *   shall return @p{(min_y_lo + p * (t * t)) + min_y_hi}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_01}
 *
 * @design
 * 1. Set @p t to @p{(x - min_x_hi) - min_x_lo}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_01}
 * 2. If @p t is less than @p 0:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_02}
 *    1. Call @p poly() with the arguments @p{coeffs_central_neg},
 *       @p{lenof(coeffs_central_neg)} and @p{-t}, and store the result in @p p.
 * 3. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_03}
 *    1. Call @p poly() with the arguments @p{coeffs_central_pos},
 *       @p{lenof(coeffs_central_pos)} and @p t, and store the result in @p p.
 * 4. Return @p{(min_y_lo + p * (t * t)) + min_y_hi}.
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMA_CENTRAL_04}
 *
 * @calls
 * - poly()
 */
static long double tgamma_central(long double x)
{
    /*
     * In this central interval, our strategy is to finding the
     * difference between x and the point where gamma has a minimum,
     * and approximate based on that.
     */

    /* The difference between the input x and the minimum x. The first
     * subtraction is expected to be exact, since x and min_hi have
     * the same exponent (unless x=2, in which case it will still be
     * exact). */
    long double t = (x - min_x_hi) - min_x_lo;

    /*
     * Now use two different polynomials for the intervals [1,m] and
     * [m,2].
     */
    long double p;
    if (t < 0) {
        p = poly(coeffs_central_neg, lenof(coeffs_central_neg), -t);
    } else {
        p = poly(coeffs_central_pos, lenof(coeffs_central_pos), t);
    }

    return (min_y_lo + p * (t * t)) + min_y_hi;
}

/**
 * @funcname tgammal
 *
 * @description
 * Computes the gamma function of x (C standard), for the long double of arm64
 * (binary128, whose leading bit is implicit): Arm's tgamma128, improved. The
 * special values come first: a NaN gives x+x, the zeros 1/x (dividing by zero),
 * -infinity a NaN (x-x) and +infinity itself. For a negative x, the reflection
 * formula gamma(x) = 1/(gamma(-x)*(-x)*negadjust), negadjust being sin(pi*x)/pi
 * (@p{sin_pi_x_over_pi()}; a negative integer gives a NaN, 0/0), is applied to
 * gamma(-x) by the ranges of -x, by its exponent: from 2048 on, an overflow (or
 * an underflow for a negative x); from 8, @p{tgamma_large()}; below 2 raised to
 * the power -113, @p{tgamma_ultratiny()}; below 1/32, @p{tgamma_tiny()}; in [1,
 * 2), @p{tgamma_central()}; in [1/32, 1), gamma(x + 1)/x as a sum g_hi + g_lo;
 * in [2, 8), the product (x-1)...(x-i+1), exact as a sum of two long doubles,
 * times @p{tgamma_central()} of x - (i - 1); the reciprocal of the reflection
 * formula is computed with one rounding (@p{recip_prod()}).
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The gamma function of x, an infinity or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{sign, int, Not 0 if the sign bit of @p x is set}
 * @row{exponent, int, The exponent of the magnitude of @p x}
 * @row{negative, bool, Whether @p x was negative}
 * @row{negadjust, long double, The sine of pi times @p x divided by pi, for a
 *   negative @p x}
 * @row{g_hi, long double, The high part of the gamma function of the magnitude
 *   of @p x}
 * @row{g_lo, long double, Its low part}
 * @row{huge, long double, 2 raised to the power 12288, whose square overflows}
 * @row{tiny, long double, 2 raised to the power -12288, whose square
 *   underflows}
 * @row{c, long double, The gamma function of the argument reduced to [1, 2]}
 * @row{f, long double, A factor @p{x - j} of the product}
 * @row{w, long double, The product of @p{m_hi} and @p f, rounded}
 * @row{m_hi, long double, The high part of the product (x-1)...(x-j)}
 * @row{m_lo, long double, Its low part}
 * @row{i, int, The integer part of @p x, in [2, 8)}
 * @row{j, int, The index of the factor}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01}: If @p x is finite and greater
 *   than 0, and the gamma function of @p x is not greater than the largest
 *   finite long double, @p tgammal() shall return the gamma function of @p x
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_06, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_08, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_13,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_14, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_15,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_16, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_17,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_18, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_19}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}: If @p x is finite, less than 0
 *   and not an integer, and the magnitude of the gamma function of @p x is not
 *   greater than the largest finite long double, @p tgammal() shall return the
 *   gamma function of @p x within 4 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_06, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_08, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_09,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_12, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_13,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_14, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_15,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_16, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_17,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_18, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_20}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_03}: If @p x is +0 or -0,
 *   @p tgammal() shall return @p{HUGE_VALL} with the sign of @p x and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_03}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04}: If @p x is a negative integer
 *   or -infinity, @p tgammal() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_08,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_09, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_10}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_05}: If @p x is +infinity,
 *   @p tgammal() shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_05}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_06}: If @p x is a NaN, @p tgammal()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}
 * - @hlrid{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}: If @p x is finite, not zero and
 *   not a negative integer, and the magnitude of the gamma function of @p x is
 *   greater than the largest finite long double, @p tgammal() shall return
 *   @p{HUGE_VALL} with the sign of the gamma function of @p x and raise
 *   @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_06, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_08, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_09,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_11, LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_13,
 *     LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_14}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01}: @p tgammal() shall set @p sign
 *   to the result of @p{signbit()} with @p x, not 0 if the sign bit of @p x is
 *   set and 0 if it is not.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02, HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_03,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04, HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_05,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_06, HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}: If @p x is a NaN
 *   (@p{fpclassify()} gives @p{FP_NAN}), @p tgammal() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_06}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_03}: If @p x is +0 or -0
 *   (@p{FP_ZERO}), @p tgammal() shall return @p{1 / x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_03}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04}: If @p x is an infinity
 *   (@p{FP_INFINITE}) and @p sign is not 0, @p tgammal() shall return @p{x -
 *   x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_05}: If @p x is an infinity and
 *   @p sign is 0, @p tgammal() shall return @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_05}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_06}: If @p x is subnormal
 *   (@p{FP_SUBNORMAL}), @p tgammal() shall set @p exponent to -16384.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02, HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}: If @p x is normal, @p tgammal()
 *   shall call @p frexpl() once with @p x and the address of @p exponent, and
 *   then subtract 1 from @p exponent.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02, HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_08}: If @p x is finite and not zero,
 *   @p tgammal() shall set @p negative to false and @p negadjust to @p{0.0L}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02, HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_09}: If @p x is finite and not zero
 *   and @p sign is not 0, @p tgammal() shall set @p negadjust to the result of
 *   @p{sin_pi_x_over_pi()} called once with @p x, @p negative to true and @p x
 *   to @p{-x}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04, HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_10}: If @p x is finite and not zero,
 *   @p sign is not 0 and @p negadjust is 0, @p tgammal() shall return
 *   @p{negadjust / negadjust}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_11}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is at least 11 and @p negative
 *   is false, @p tgammal() shall set @p huge to @p{0x1p+12288L} and return
 *   @p{huge * huge}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_12}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is at least 11 and @p negative
 *   is true, @p tgammal() shall set @p tiny to @p{0x1p-12288L} and return
 *   @p{tiny * tiny * negadjust}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_13}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is at least 3 and less than 11,
 *   @p tgammal() shall return the result of @p{tgamma_large()} called once with
 *   @p x, @p negative and @p negadjust.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02, HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_14}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is less than -113, @p tgammal()
 *   shall return the result of @p{tgamma_ultratiny()} called once with @p x,
 *   @p negative and @p negadjust.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02, HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_15}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is at least -113 and less than
 *   -5, @p tgammal() shall return the result of @p{tgamma_tiny()} called once
 *   with @p x, @p negative and @p negadjust.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_16}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is 0, @p tgammal() shall set
 *   @p{g_hi} to the result of @p{tgamma_central()} called once with @p x and
 *   @p{g_lo} to 0.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_17}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is at least -5 and less than 0,
 *   @p tgammal() shall set @p c to the result of @p{tgamma_central()} called
 *   once with @p{1 + x}, @p{g_hi} to @p{c / x} and @p{g_lo} to the result of
 *   @p fmal() called once with @p{-g_hi}, @p x and @p c, divided by @p x.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_18}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is 1 or 2, @p tgammal() shall
 *   set @p i to @p x converted to an @p{int}, @p{m_hi} to @p{x - 1} and
 *   @p{m_lo} to 0, then for each @p j from 2 to @p{i - 1} set @p f to @p{x -
 *   j}, @p w to @p{m_hi * f}, @p{m_lo} to @p{fmal(m_hi, f, -w) + m_lo * f} and
 *   @p{m_hi} to @p w, calling @p fmal() once, and then set @p c to the result
 *   of @p{tgamma_central()} called once with @p{x - (i - 1)}, @p{g_hi} to
 *   @p{c * m_hi} and @p{g_lo} to @p{fmal(c, m_hi, -g_hi) + c * m_lo}, calling
 *   @p fmal() once.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01,
 *     HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_19}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is at least -5 and less than 3,
 *   and @p negative is false, @p tgammal() shall return @p{g_hi + g_lo}.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01}
 * - @llrid{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_20}: If @p x is finite and not zero,
 *   @p x is not a negative integer and @p exponent, the exponent of the
 *   magnitude of @p x (-16384 for a subnormal), is at least -5 and less than 3,
 *   and @p negative is true, @p tgammal() shall return the result of
 *   @p{recip_prod()} called once with @p{g_hi}, @p{g_lo}, @p x and
 *   @p negadjust.
 *   @traced_from{HLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}
 *
 * @design
 * 1. Set @p sign to @p{signbit(x)}. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_01}
 * 2. Depending on @p{fpclassify(x)}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02},
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_03},
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04},
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_05},
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_06},
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 *    1. Case @p{FP_NAN}: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_02}
 *       1. Return @p{x + x}.
 *    2. Case @p{FP_ZERO}: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_03}
 *       1. Return @p{1 / x}.
 *    3. Case @p{FP_INFINITE}: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04},
 *       @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_05}
 *       1. If @p sign is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_04}
 *          1. Return @p{x - x}.
 *       2. Return @p x. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_05}
 *    4. Case @p{FP_SUBNORMAL}: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_06}
 *       1. Set @p exponent to @p{-16384}.
 *       2. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_07}
 *       1. Call @p frexpl() with the arguments @p x and @p{&exponent}.
 *       2. Decrement @p exponent.
 *       3. Leave the switch.
 * 3. Set @p negative to @p false. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_08}
 * 4. Set @p negadjust to @p{0.0L}. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_08}
 * 5. If @p sign is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_09},
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_10}
 *    1. Call @p{sin_pi_x_over_pi()} with the argument @p x, and store the
 *       result in @p negadjust. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_09}
 *    2. Set @p negative to @p true. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_09}
 *    3. Set @p x to @p{-x}. @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_09}
 *    4. If @p negadjust is equal to @p 0:
 *       @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_10}
 *       1. Return @p{negadjust / negadjust}.
 * 6. If @p exponent is greater than or equal to @p 11:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_11},
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_12}
 *    1. If @p negative is false: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_11}
 *       1. Set @p huge to @p{0x1p+12288L}.
 *       2. Return @p{huge * huge}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_12}
 *       1. Set @p tiny to @p{0x1p-12288L}.
 *       2. Return @p{tiny * tiny * negadjust}.
 * 7. Otherwise, if @p exponent is greater than or equal to @p 3:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_13}
 *    1. Call @p{tgamma_large()} with the arguments @p x, @p negative and
 *       @p negadjust, and return its result.
 * 8. Otherwise, if @p exponent is less than @p{-113}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_14}
 *    1. Call @p{tgamma_ultratiny()} with the arguments @p x, @p negative and
 *       @p negadjust, and return its result.
 * 9. Otherwise, if @p exponent is less than @p{-5}:
 *    @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_15}
 *    1. Call @p{tgamma_tiny()} with the arguments @p x, @p negative and
 *       @p negadjust, and return its result.
 * 10. Otherwise, if @p exponent is equal to @p 0:
 *     @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_16}
 *     1. Call @p{tgamma_central()} with the argument @p x, and store the result
 *        in @p{g_hi}.
 *     2. Set @p{g_lo} to @p 0.
 * 11. Otherwise, if @p exponent is less than @p 0:
 *     @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_17}
 *     1. Call @p{tgamma_central()} with the argument @p{1 + x}, and store the
 *        result in @p c.
 *     2. Set @p{g_hi} to @p{c / x}.
 *     3. Call @p fmal() with the arguments @p{-g_hi}, @p x and @p c, and set
 *        @p{g_lo} to its result divided by @p x.
 * 12. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_18}
 *     1. Set @p{m_lo} to @p 0.
 *     2. Set @p i to @p x converted to an @p{int}.
 *     3. Set @p{m_hi} to @p{x - 1}.
 *     4. Set @p j to @p 2; then while @p j is less than @p i, repeat (after
 *        each pass: increment @p j):
 *        1. Set @p f to @p{x - j}.
 *        2. Set @p w to @p{m_hi * f}.
 *        3. Call @p fmal() with the arguments @p{m_hi}, @p f and @p{-w}, and
 *           set @p{m_lo} to its result plus @p{m_lo * f}.
 *        4. Set @p{m_hi} to @p w.
 *     5. Call @p{tgamma_central()} with the argument @p{x - (i - 1)}, and store
 *        the result in @p c.
 *     6. Set @p{g_hi} to @p{c * m_hi}.
 *     7. Call @p fmal() with the arguments @p c, @p{m_hi} and @p{-g_hi}, and
 *        set @p{g_lo} to its result plus @p{c * m_lo}.
 * 13. If @p negative is false: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_19}
 *     1. Return @p{g_hi + g_lo}.
 * 14. Otherwise: @llrref{LLRQ_LIBM_TGAMMAL_ARM64_TGAMMAL_20}
 *     1. Call @p{recip_prod()} with the arguments @p{g_hi}, @p{g_lo}, @p x and
 *        @p negadjust, and return its result.
 *
 * @calls
 * - `__signbitl()`
 * - `__fpclassifyl()`
 * - frexpl()
 * - sin_pi_x_over_pi()
 * - tgamma_large()
 * - tgamma_ultratiny()
 * - tgamma_tiny()
 * - tgamma_central()
 * - fmal()
 * - recip_prod()
 */
long double tgammal(long double x)
{
    /*
     * Start by extracting the number's sign and exponent, and ruling
     * out cases of non-normalized numbers.
     *
     * For an implementation integrated into a system libm, it would
     * almost certainly be quicker to do this by direct bitwise access
     * to the input float128 value, using whatever is the local idiom
     * for knowing its endianness.
     *
     * Integration into a system libc may also need to worry about
     * setting errno, if that's the locally preferred way to report
     * math.h errors.
     */
    int sign = signbit(x);
    int exponent;
    switch (fpclassify(x)) {
      case FP_NAN:
        return x + x; /* propagate QNaN, make SNaN throw an exception */
      case FP_ZERO:
        return 1 / x; /* divide by zero on purpose to indicate a pole */
      case FP_INFINITE:
        if (sign) {
            return x - x; /* gamma(-inf) has indeterminate sign, so provoke an
                         * IEEE invalid operation exception to indicate that */
        }
        return x;     /* but gamma(+inf) is just +inf with no error */
      case FP_SUBNORMAL:
        exponent = -16384;
        break;
      default:
        frexpl(x, &exponent);
        exponent--;
        break;
    }

    bool negative = false;
    long double negadjust = 0.0L;

    if (sign) {
        /*
         * Euler's reflection formula is
         *
         *    gamma(1-x) gamma(x) = pi/sin(pi*x)
         *
         *                        pi
         * => gamma(x) = --------------------
         *               gamma(1-x) sin(pi*x)
         *
         * But computing 1-x is going to lose a lot of accuracy when x
         * is very small, so instead we transform using the recurrence
         * gamma(t+1)=t gamma(t). Setting t=-x, this gives us
         * gamma(1-x) = -x gamma(-x), so we now have
         *
         *                         pi
         *    gamma(x) = ----------------------
         *               -x gamma(-x) sin(pi*x)
         *
         * which relates gamma(x) to gamma(-x), which is much nicer,
         * since x can be turned into -x without rounding.
         */
        negadjust = sin_pi_x_over_pi(x);
        negative = true;
        x = -x;

        /*
         * Now the ultimate answer we want is
         *
         *    1 / (gamma(x) * x * negadjust)
         *
         * where x is the positive value we've just turned it into.
         *
         * For some of the cases below, we'll compute gamma(x)
         * normally and then compute this adjusted value afterwards.
         * But for others, we can implement the reciprocal operation
         * in this formula by _avoiding_ an inversion that the
         * sub-case was going to do anyway.
         */

        if (negadjust == 0) {
            /*
             * Special case for negative integers. Applying the
             * reflection formula would cause division by zero, but
             * standards would prefer we treat this error case as an
             * invalid operation and return NaN instead. (Possibly
             * because otherwise you'd have to decide which sign of
             * infinity to return, and unlike the x=0 case, there's no
             * sign of zero available to disambiguate.)
             */
            return negadjust / negadjust;
        }
    }

    /*
     * Split the positive domain into various cases. For cases where
     * we do the negative-number adjustment the usual way, we'll leave
     * the answer in g_hi + g_lo and drop out of the if statement.
     */
    long double g_hi, g_lo;

    if (exponent >= 11) {
        /*
         * gamma of any positive value this large overflows, and gamma
         * of any negative value underflows.
         */
        if (!negative) {
            long double huge = 0x1p+12288L;
            return huge * huge; /* provoke an overflow */
        } else {
            long double tiny = 0x1p-12288L;
            return tiny * tiny * negadjust; /* underflow, of the right sign */
        }
    } else if (exponent >= 3) {
        /* Negative-number adjustment happens inside here */
        return tgamma_large(x, negative, negadjust);
    } else if (exponent < -113) {
        /* Negative-number adjustment happens inside here */
        return tgamma_ultratiny(x, negative, negadjust);
    } else if (exponent < -5) {
        /* Negative-number adjustment happens inside here */
        return tgamma_tiny(x, negative, negadjust);
    } else if (exponent == 0) {
        g_hi = tgamma_central(x);
        g_lo = 0;
    } else if (exponent < 0) {
        /*
         * For x in [1/32,1) we range-reduce upwards to the interval
         * [1,2), using the inverse of the normal recurrence formula:
         * gamma(x) = gamma(x+1)/x, as the sum g_hi + g_lo.
         */
        long double c = tgamma_central(1 + x);
        g_hi = c / x;
        g_lo = fmal(-g_hi, x, c) / x;
    } else {
        /*
         * For x in [2,8) we range-reduce downwards to the interval
         * [1,2) by repeated application of the recurrence formula,
         * multiplying (x-1) by (x-2) and so on up to (x-i+1) as the
         * sum m_hi + m_lo (each factor is exact), so that the product
         * adds no rounding error.
         */
        long double c, f, w;
        long double m_hi, m_lo = 0;
        int i = x;
        int j;

        m_hi = x - 1;
        for (j = 2; j < i; j++) {
            f = x - j;
            w = m_hi * f;
            m_lo = fmal(m_hi, f, -w) + m_lo * f;
            m_hi = w;
        }
        c = tgamma_central(x - (i - 1));
        g_hi = c * m_hi;
        g_lo = fmal(c, m_hi, -g_hi) + c * m_lo;
    }

    if (!negative) {
        /* Positive domain: return g unmodified */
        return g_hi + g_lo;
    } else {
        /* Negative domain: apply the reflection formula as commented above */
        return recip_prod(g_hi, g_lo, x, negadjust);
    }
}
