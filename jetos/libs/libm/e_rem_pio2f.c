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
 * Created by julien on Fri Jan 30 14:41:34 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-09: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>; the
 * code is no longer under POK_NEEDS_LIBMATH, which is always defined (the
 * library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-16: ported from FreeBSD's
 * lib/msun/src/e_rem_pio2f.c (main, 2813ca7d2514): __ieee754_rem_pio2f()
 * reduces in double and stores one double, calling __kernel_rem_pio2() for a
 * large argument instead of __kernel_rem_pio2f(); FreeBSD's rnint() is written
 * in place with the constant toint, its irint() as a cast, and the
 * INLINE_REM_PIO2F switch is dropped; its Doxygen header and its high and low
 * level requirements are written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_rem_pio2f.c -- float version of e_rem_pio2.c
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Debugged and optimized by Bruce D. Evans.
 */

/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

/**
 * @file
 * @p{__ieee754_rem_pio2f()} of libm (FreeBSD msun, from fdlibm of Sun
 * Microsystems).
 */
/* __ieee754_rem_pio2f(x,y)
 *
 * return the remainder of x rem pi/2 in *y
 * use double precision for everything except passing x
 * use __kernel_rem_pio2() for large x
 */

#include <math.h>
#include "math_private.h"

/*
 * invpio2:  53 bits of 2/pi
 * pio2_1:   first 25 bits of pi/2
 * pio2_1t:  pi/2 - pio2_1
 * toint:    1.5 * 2^52, which rounds a double of magnitude below 2^51 to
 *           an integer when it is added and subtracted again (FreeBSD's
 *           rnint() of math_private.h, written in place)
 */

static const double
toint = 6.75539944105574400000e+15, /* 0x43380000, 0x00000000 */
invpio2 = 6.36619772367581382433e-01, /* 0x3FE45F30, 0x6DC9C883 */
pio2_1 = 1.57079631090164184570e+00, /* 0x3FF921FB, 0x50000000 */
pio2_1t = 1.58932547735281966916e-08; /* 0x3E5110b4, 0x611A6263 */

/**
 * @funcname __ieee754_rem_pio2f
 *
 * @description
 * Reduces @p x modulo pi/2 for @p sinf(), @p cosf() and @p tanf(): in double
 * with a 25+53-bit pi/2 below 2^28*pi/2, and with @p{__kernel_rem_pio2()} above
 * it.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{y, double *, [out] Where the remainder is stored.}
 * @endtable
 *
 * @return The quotient @p n (its last three bits for a large @p x), or 0 for an
 * infinity or a NaN.
 *
 * @globals
 * @table
 * @row{invpio2, const double, 2/pi, 53 bits}
 * @row{pio2_1, const double, The first 25 bits of pi/2}
 * @row{pio2_1t, const double, pi/2 - pio2_1}
 * @row{toint, const double, 1.5*2^52, which rounds a double to an integer when
 *   it is added and subtracted}
 * @endtable
 *
 * @locals
 * @table
 * @row{e0, int32_t, The exponent of x less 23}
 * @row{fn, double, The quotient, as a double}
 * @row{hx, int32_t, The bits of x}
 * @row{ix, int32_t, The bits of x without the sign bit}
 * @row{n, int32_t, The quotient}
 * @row{r, double, A temporary of the computation}
 * @row{tx, double[1], The argument of __kernel_rem_pio2()}
 * @row{ty, double[1], The result of __kernel_rem_pio2()}
 * @row{w, double, A temporary of the computation}
 * @row{z, float, The magnitude of x, scaled}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_01}: If @p x is finite and
 *   its magnitude is less than 0x1.921fb6p+28 (2^28*pi/2),
 *   @p{__ieee754_rem_pio2f()} shall return an integer @p n nearest to @p x
 *   divided by pi/2 and store at @p y the remainder @p x - @p n*pi/2, rounded
 *   to a double, with an error less than 2^-80 times the magnitude of @p n.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_01}
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_02}: If @p x is finite and
 *   its magnitude is at least 0x1.921fb6p+28, @p{__ieee754_rem_pio2f()} shall
 *   return an integer @p n whose last three bits are those of an integer
 *   nearest to @p x divided by pi/2, and store at @p y the remainder @p x -
 *   @p n*pi/2, accurate to 24 bits, rounded to a double.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}: If @p x is an
 *   infinity or a NaN, @p{__ieee754_rem_pio2f()} shall store a NaN at @p y and
 *   return 0, raising @p{FE_INVALID} if @p x is an infinity.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_01}: If @p ix, the bits of
 *   @p x without its sign bit, is less than @p{0x4dc90fdb},
 *   @p{__ieee754_rem_pio2f()} shall set @p fn to @p{(x * invpio2 + toint) -
 *   toint} (the integer nearest to @p{x * invpio2}), store at @p y @p{r - w}
 *   with @p r @p{x - fn * pio2_1} and @p w @p{fn * pio2_1t}, and return @p fn
 *   converted to an @p{int32_t}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_02}: If @p ix is at least
 *   @p{0x7f800000} (@p x is an infinity or a NaN), @p{__ieee754_rem_pio2f()}
 *   shall store @p{x - x} at @p y and return 0.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}: If @p ix is at least
 *   @p{0x4dc90fdb} and less than @p{0x7f800000}, @p{__ieee754_rem_pio2f()}
 *   shall call @p{__kernel_rem_pio2()} once with the address of @p tx,
 *   @p{tx[0]} the magnitude of @p x with @p{ix >> 23} less 150, @p e0,
 *   subtracted from its exponent, the address of @p ty, @p e0, 1 and 0, and,
 *   with @p n the result, store @p{-ty[0]} at @p y and return @p{-n} if @p hx
 *   is less than 0, and store @p{ty[0]} at @p y and return @p n if it is not.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_02}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 * 3. If @p ix is less than @p{0x4dc90fdb}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_01}
 *    1. Set @p fn to @p{((float_t)x * invpio2 + toint) - toint}.
 *    2. Set @p n to @p{(int32_t)fn}.
 *    3. Set @p r to @p{x - fn * pio2_1}.
 *    4. Set @p w to @p{fn * pio2_1t}.
 *    5. Set @p{*y} to @p{r - w}.
 *    6. Return @p n.
 * 4. If @p ix is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_02}
 *    1. Set @p{*y} to @p{x - x}.
 *    2. Return @p 0.
 * 5. Set @p e0 to @p{(ix >> 23) - 150}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 * 6. Use the macro @p SET_FLOAT_WORD() with the arguments @p z and @p{ix -
 *    ((int32_t)((uint32_t)e0 << 23))}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 * 7. Set @p{tx[0]} to @p z.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 * 8. Call @p{__kernel_rem_pio2()} with the arguments @p tx, @p ty, @p e0, @p 1
 *    and @p 0, and store the result in @p n.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 * 9. If @p hx is less than @p 0:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 *    1. Set @p{*y} to @p{-ty[0]}.
 *    2. Return @p{-n}.
 * 10. Set @p{*y} to @p{ty[0]}.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 * 11. Return @p n. @llrref{LLRQ_LIBM_E_REM_PIO2F___IEEE754_REM_PIO2F_03}
 *
 * @calls
 * - `__kernel_rem_pio2()`
 */
int32_t
__ieee754_rem_pio2f(float x, double *y)
{
	double w,r,fn;
	double tx[1],ty[1];
	float z;
	int32_t e0,n,ix,hx;

	GET_FLOAT_WORD(hx,x);
	ix = hx & 0x7fffffff;
    /* 33+53 bit pi is good enough for medium size */
	if(ix < 0x4dc90fdb) {		/* |x| ~< 2^28*(pi/2), medium size */
	    fn = ((float_t)x * invpio2 + toint) - toint;
	    n = (int32_t)fn;
	    r = x - fn * pio2_1;
	    w = fn * pio2_1t;
	    *y = r - w;
	    return n;
	}
    /*
     * all other (large) arguments
     */
	if(ix >= 0x7f800000) {		/* x is inf or NaN */
	    *y = x - x; return 0;
	}
    /* set z = scalbn(|x|,ilogb(|x|)-23) */
	e0 = (ix >> 23) - 150;		/* e0 = ilogb(|x|)-23; */
	SET_FLOAT_WORD(z, ix - ((int32_t)((uint32_t)e0 << 23)));
	tx[0] = z;
	n = __kernel_rem_pio2(tx,ty,e0,1,0);
	if(hx < 0) {*y = -ty[0]; return -n;}
	*y = ty[0]; return n;
}
