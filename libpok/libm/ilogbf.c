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

/* s_ilogbf.c -- float version of s_ilogb.c.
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
 * ilogbf() of libpok's math library (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname ilogbf
 *
 * @description
 * Returns the binary exponent of x, as an int.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The exponent (FP_ILOGB0 for 0, INT_MAX for an infinity or NaN).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{ix, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 2. Keep only the bits @p{0x7fffffff} of @p hx.
 * 3. If @p hx is less than @p{0x00800000}:
 *    1. If @p hx is equal to @p 0:
 *       1. Return @p{0x80000001}.
 *    2. Otherwise:
 *       1. Set @p ix to @p -126. Shift @p hx left by @p 8 bits; then while
 *          @p hx is greater than @p 0, repeat (after each pass: shift @p hx
 *          left by @p 1 bits):
 *          1. Subtract @p 1 from @p ix.
 *    3. Return @p ix.
 * 4. Otherwise, if @p hx is less than @p{0x7f800000}:
 *    1. Return @p{(hx>>23)-127}.
 * 5. Otherwise:
 *    1. Return @p{0x7fffffff}.
 *
 * @calls
 * None.
 */
int
ilogbf(float x)
{
	int32_t hx,ix;

	GET_FLOAT_WORD(hx,x);
	hx &= 0x7fffffff;
	if(hx<0x00800000) {
	    if(hx==0)
		return 0x80000001;	/* ilogb(0) = 0x80000001 */
	    else			/* subnormal x */
	        for (ix = -126,hx<<=8; hx>0; hx<<=1) ix -=1;
	    return ix;
	}
	else if (hx<0x7f800000) return (hx>>23)-127;
	else return 0x7fffffff;
}
