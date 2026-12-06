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

/* @(#)s_scalbn.c 5.1 93/09/24 */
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
 * scalbn() of libpok's math library (fdlibm, from Sun Microsystems).
 */

/*
 * scalbn (double x, int n)
 * scalbn(x,n) returns x* 2**n  computed by  exponent
 * manipulation rather than by actually performing an
 * exponentiation or a multiplication.
 */

#include <math.h>
#include "math_private.h"

static const double
two54   =  1.80143985094819840000e+16, /* 0x43500000, 0x00000000 */
twom54  =  5.55111512312578270212e-17, /* 0x3C900000, 0x00000000 */
huge   = 1.0e+300,
tiny   = 1.0e-300;

/**
 * @funcname scalbn
 *
 * @description
 * Computes x times 2 raised to the power n (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{n, int, [in] The power of 2.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{huge, const double, A constant of the algorithm}
 * @row{tiny, const double, A constant of the algorithm}
 * @row{two54, const double, A constant of the algorithm}
 * @row{twom54, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{k, int32_t, A temporary of the computation}
 * @row{lx, int32_t, The low word of x}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 * 2. Set @p k to @p{((uint32_t)hx&0x7ff00000)>>20}.
 * 3. If @p k is equal to @p 0:
 *    1. If @p{(lx|(hx&0x7fffffff))} is equal to @p 0:
 *       1. Return @p x.
 *    2. Multiply @p x by @p two54.
 *    3. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    4. Set @p k to @p{(((uint32_t)hx&0x7ff00000)>>20) - 54}.
 *    5. If @p n is less than @p -50000:
 *       1. Return @p{tiny*x}.
 * 4. If @p k is equal to @p{0x7ff}:
 *    1. Return @p{x+x}.
 * 5. Set @p k to @p{k+n}.
 * 6. If @p k is greater than @p{0x7fe}:
 *    1. Return @p{huge*copysign(huge,x)}.
 * 7. If @p k is greater than @p 0:
 *    1. Use the macro @p SET_HIGH_WORD() with the arguments @p x and
 *       @p{(hx&0x800fffff)|(k<<20)}.
 *    2. Return @p x.
 * 8. If @p k is less than or equal to @p -54:
 *    1. If @p n is greater than @p 50000:
 *       1. Return @p{huge*copysign(huge,x)}.
 *    2. Otherwise:
 *       1. Return @p{tiny*copysign(tiny,x)}.
 * 9. Add @p 54 to @p k.
 * 10. Use the macro @p SET_HIGH_WORD() with the arguments @p x and
 *     @p{(hx&0x800fffff)|(k<<20)}.
 * 11. Return @p{x*twom54}.
 *
 * @calls
 * - copysign()
 */
double
scalbn(double x, int n)
{
	int32_t k,hx,lx;
	EXTRACT_WORDS(hx,lx,x);
        k = ((uint32_t)hx&0x7ff00000)>>20;		/* extract exponent */
        if (k==0) {				/* 0 or subnormal x */
            if ((lx|(hx&0x7fffffff))==0) return x; /* +-0 */
	    x *= two54;
	    GET_HIGH_WORD(hx,x);
	    k = (((uint32_t)hx&0x7ff00000)>>20) - 54;
            if (n< -50000) return tiny*x; 	/*underflow*/
	    }
        if (k==0x7ff) return x+x;		/* NaN or Inf */
        k = k+n;
        if (k >  0x7fe) return huge*copysign(huge,x); /* overflow  */
        if (k > 0) 				/* normal result */
	    {SET_HIGH_WORD(x,(hx&0x800fffff)|(k<<20)); return x;}
        if (k <= -54) {
            if (n > 50000) 	/* in case integer overflow in n+k */
		return huge*copysign(huge,x);	/*overflow*/
	    else return tiny*copysign(tiny,x); 	/*underflow*/
	}
        k += 54;				/* subnormal result */
	SET_HIGH_WORD(x,(hx&0x800fffff)|(k<<20));
        return x*twom54;
}
