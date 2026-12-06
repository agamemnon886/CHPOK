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

/* s_scalbnf.c -- float version of s_scalbn.c.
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
 * scalbnf() of libpok's math library (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float
two25   =  3.355443200e+07,	/* 0x4c000000 */
twom25  =  2.9802322388e-08,	/* 0x33000000 */
huge   = 1.0e+30,
tiny   = 1.0e-30;

/**
 * @funcname scalbnf
 *
 * @description
 * Computes x times 2 raised to the power n, in float (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{n, int, [in] The power of 2.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{huge, const float, A constant of the algorithm}
 * @row{tiny, const float, A constant of the algorithm}
 * @row{two25, const float, A constant of the algorithm}
 * @row{twom25, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The bits of x}
 * @row{k, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 * 2. Set @p k to @p{(ix&0x7f800000)>>23}.
 * 3. If @p k is equal to @p 0:
 *    1. If @p{(ix&0x7fffffff)} is equal to @p 0:
 *       1. Return @p x.
 *    2. Multiply @p x by @p two25.
 *    3. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *    4. Set @p k to @p{((ix&0x7f800000)>>23) - 25}.
 *    5. If @p n is less than @p -50000:
 *       1. Return @p{tiny*x}.
 * 4. If @p k is equal to @p{0xff}:
 *    1. Return @p{x+x}.
 * 5. Set @p k to @p{k+n}.
 * 6. If @p k is greater than @p{0xfe}:
 *    1. Return @p{huge*copysignf(huge,x)}.
 * 7. If @p k is greater than @p 0:
 *    1. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *       @p{(ix&0x807fffff)|(k<<23)}.
 *    2. Return @p x.
 * 8. If @p k is less than or equal to @p -25:
 *    1. If @p n is greater than @p 50000:
 *       1. Return @p{huge*copysignf(huge,x)}.
 *    2. Otherwise:
 *       1. Return @p{tiny*copysignf(tiny,x)}.
 * 9. Add @p 25 to @p k.
 * 10. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *     @p{(ix&0x807fffff)|(k<<23)}.
 * 11. Return @p{x*twom25}.
 *
 * @calls
 * - copysignf()
 */
float
scalbnf(float x, int n)
{
	int32_t k,ix;
	GET_FLOAT_WORD(ix,x);
        k = (ix&0x7f800000)>>23;		/* extract exponent */
        if (k==0) {				/* 0 or subnormal x */
            if ((ix&0x7fffffff)==0) return x; /* +-0 */
	    x *= two25;
	    GET_FLOAT_WORD(ix,x);
	    k = ((ix&0x7f800000)>>23) - 25;
            if (n< -50000) return tiny*x; 	/*underflow*/
	    }
        if (k==0xff) return x+x;		/* NaN or Inf */
        k = k+n;
        if (k >  0xfe) return huge*copysignf(huge,x); /* overflow  */
        if (k > 0) 				/* normal result */
	    {SET_FLOAT_WORD(x,(ix&0x807fffff)|(k<<23)); return x;}
        if (k <= -25) {
            if (n > 50000) 	/* in case integer overflow in n+k */
		return huge*copysignf(huge,x);	/*overflow*/
	    else return tiny*copysignf(tiny,x);	/*underflow*/
	}
        k += 25;				/* subnormal result */
	SET_FLOAT_WORD(x,(ix&0x807fffff)|(k<<23));
        return x*twom25;
}
