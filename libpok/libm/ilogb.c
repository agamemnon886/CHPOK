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

/* @(#)s_ilogb.c 5.1 93/09/24 */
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
 * ilogb() of libpok's math library (fdlibm, from Sun Microsystems).
 */
/* ilogb(double x)
 * return the binary exponent of non-zero x
 * ilogb(0) = 0x80000001
 * ilogb(inf/NaN) = 0x7fffffff (no signal is raised)
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname ilogb
 *
 * @description
 * Returns the binary exponent of x, as an int.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The exponent (FP_ILOGB0 for 0, INT_MAX for an infinity or NaN).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{ix, int32_t, A temporary of the computation}
 * @row{lx, int32_t, The low word of x}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 * 2. Keep only the bits @p{0x7fffffff} of @p hx.
 * 3. If @p hx is less than @p{0x00100000}:
 *    1. Use the macro @p GET_LOW_WORD() with the arguments @p lx and @p x.
 *    2. If @p{(hx|lx)} is equal to @p 0:
 *       1. Return @p{0x80000001}.
 *    3. Otherwise, if @p hx is equal to @p 0:
 *       1. Set @p ix to @p -1043; then while @p lx is greater than @p 0, repeat
 *          (after each pass: shift @p lx left by @p 1 bits):
 *          1. Subtract @p 1 from @p ix.
 *    4. Otherwise:
 *       1. Set @p ix to @p -1022. Shift @p hx left by @p 11 bits; then while
 *          @p hx is greater than @p 0, repeat (after each pass: shift @p hx
 *          left by @p 1 bits):
 *          1. Subtract @p 1 from @p ix.
 *    5. Return @p ix.
 * 4. Otherwise, if @p hx is less than @p{0x7ff00000}:
 *    1. Return @p{(hx>>20)-1023}.
 * 5. Otherwise:
 *    1. Return @p{0x7fffffff}.
 *
 * @calls
 * None.
 */
int
ilogb(double x)
{
	int32_t hx,lx,ix;

	GET_HIGH_WORD(hx,x);
	hx &= 0x7fffffff;
	if(hx<0x00100000) {
	    GET_LOW_WORD(lx,x);
	    if((hx|lx)==0)
		return 0x80000001;	/* ilogb(0) = 0x80000001 */
	    else			/* subnormal x */
		if(hx==0) {
		    for (ix = -1043; lx>0; lx<<=1) ix -=1;
		} else {
		    for (ix = -1022,hx<<=11; hx>0; hx<<=1) ix -=1;
		}
	    return ix;
	}
	else if (hx<0x7ff00000) return (hx>>20)-1023;
	else return 0x7fffffff;
}
