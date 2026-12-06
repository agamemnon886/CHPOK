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
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_log10f.c -- float version of e_log10.c.
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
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
 * @p{__ieee754_log10f()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */

#include "math_private.h"

static const float
two25      =  3.3554432000e+07, /* 0x4c000000 */
ivln10     =  4.3429449201e-01, /* 0x3ede5bd9 */
log10_2hi  =  3.0102920532e-01, /* 0x3e9a2080 */
log10_2lo  =  7.9034151668e-07; /* 0x355427db */

static const float zero   =  0.0;

/**
 * @funcname __ieee754_log10f
 *
 * @description
 * Computes the base 10 logarithm of x, in float: the IEEE 754 core of log10f().
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{ivln10, const float, A constant of the algorithm}
 * @row{log10_2hi, const float, A constant of the algorithm}
 * @row{log10_2lo, const float, A constant of the algorithm}
 * @row{two25, const float, A constant of the algorithm}
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{i, int32_t, A temporary of the computation}
 * @row{k, int32_t, A temporary of the computation}
 * @row{y, float, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 2. Set @p k to @p 0.
 * 3. If @p hx is less than @p{0x00800000}:
 *    1. If @p{(hx&0x7fffffff)} is equal to @p 0:
 *       1. Return @p{-two25/zero}.
 *    2. If @p hx is less than @p 0:
 *       1. Return @p{(x-x)/zero}.
 *    3. Subtract @p 25 from @p k.
 *    4. Multiply @p x by @p two25.
 *    5. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 4. If @p hx is greater than or equal to @p{0x7f800000}:
 *    1. Return @p{x+x}.
 * 5. Add @p{(hx>>23)-127} to @p k.
 * 6. Set @p i to @p{((uint32_t)k&0x80000000)>>31}.
 * 7. Set @p hx to @p{(hx&0x007fffff)|((0x7f-i)<<23)}.
 * 8. Set @p y to @p{(float)(k+i)}.
 * 9. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and @p hx.
 * 10. Set @p z to @p{y*log10_2lo + ivln10*__ieee754_logf(x)}.
 * 11. Return @p{z+y*log10_2hi}.
 *
 * @calls
 * - @p{__ieee754_logf()}
 */
float
__ieee754_log10f(float x)
{
	float y,z;
	int32_t i,k,hx;

	GET_FLOAT_WORD(hx,x);

        k=0;
        if (hx < 0x00800000) {                  /* x < 2**-126  */
            if ((hx&0x7fffffff)==0)
                return -two25/zero;             /* log(+-0)=-inf */
            if (hx<0) return (x-x)/zero;        /* log(-#) = NaN */
            k -= 25; x *= two25; /* subnormal number, scale up x */
	    GET_FLOAT_WORD(hx,x);
        }
	if (hx >= 0x7f800000) return x+x;
	k += (hx>>23)-127;
	i  = ((uint32_t)k&0x80000000)>>31;
        hx = (hx&0x007fffff)|((0x7f-i)<<23);
        y  = (float)(k+i);
	SET_FLOAT_WORD(x,hx);
	z  = y*log10_2lo + ivln10*__ieee754_logf(x);
	return  z+y*log10_2hi;
}
