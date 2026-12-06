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

/* s_frexpf.c -- float version of s_frexp.c.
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
 * frexpf() of libpok's math library (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float
two25 =  3.3554432000e+07; /* 0x4c000000 */

/**
 * @funcname frexpf
 *
 * @description
 * Splits x into a mantissa in [0.5, 1) and a power of 2.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{eptr, int *, [out] Where the power of 2 is stored.}
 * @endtable
 *
 * @return The mantissa.
 *
 * @globals
 * @table
 * @row{two25, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{ix, int32_t, The bits of x without the sign bit}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 * 2. Set @p ix to @p{0x7fffffff&hx}.
 * 3. Set @p{*eptr} to @p 0.
 * 4. If @p ix is greater than or equal to @p{0x7f800000} or @p ix is equal to
 *    @p 0:
 *    1. Return @p x.
 * 5. If @p ix is less than @p{0x00800000}:
 *    1. Multiply @p x by @p two25.
 *    2. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    3. Set @p ix to @p{hx&0x7fffffff}.
 *    4. Set @p{*eptr} to @p -25.
 * 6. Add @p{(ix>>23)-126} to @p{*eptr}.
 * 7. Set @p hx to @p{(hx&0x807fffff)|0x3f000000}.
 * 8. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and @p hx.
 * 9. Return @p x.
 *
 * @calls
 * None.
 */
float
frexpf(float x, int *eptr)
{
	int32_t hx,ix;
	GET_FLOAT_WORD(hx,x);
	ix = 0x7fffffff&hx;
	*eptr = 0;
	if(ix>=0x7f800000||(ix==0)) return x;	/* 0,inf,nan */
	if (ix<0x00800000) {		/* subnormal */
	    x *= two25;
	    GET_FLOAT_WORD(hx,x);
	    ix = hx&0x7fffffff;
	    *eptr = -25;
	}
	*eptr += (ix>>23)-126;
	hx = (hx&0x807fffff)|0x3f000000;
	SET_FLOAT_WORD(x,hx);
	return x;
}
