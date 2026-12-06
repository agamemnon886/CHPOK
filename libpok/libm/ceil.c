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

/* @(#)s_ceil.c 5.1 93/09/24 */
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
 * ceil() of libpok's math library (fdlibm, from Sun Microsystems).
 */

/*
 * ceil(x)
 * Return x rounded toward -inf to integral value
 * Method:
 *	Bit twiddling.
 * Exception:
 *	Inexact flag raised if x not equal to ceil(x).
 */

#include <math.h>
#include "math_private.h"

static const double huge = 1.0e300;

/**
 * @funcname ceil
 *
 * @description
 * Computes x rounded up to an integer (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{huge, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, A temporary of the computation}
 * @row{i0, int32_t, The high word of x}
 * @row{i1, int32_t, The low word of x}
 * @row{j, uint32_t, A temporary of the computation}
 * @row{jj0, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p i0, @p i1 and @p x.
 * 2. Set @p jj0 to @p{((i0>>20)&0x7ff)-0x3ff}.
 * 3. If @p jj0 is less than @p 20:
 *    1. If @p jj0 is less than @p 0:
 *       1. If @p{huge+x} is greater than @p{0.0}:
 *          1. If @p i0 is less than @p 0:
 *             1. Set @p i0 to @p{0x80000000}.
 *             2. Set @p i1 to @p 0.
 *          2. Otherwise, if @p{(i0|i1)} is not equal to @p 0:
 *             1. Set @p i0 to @p{0x3ff00000}.
 *             2. Set @p i1 to @p 0.
 *    2. Otherwise:
 *       1. Set @p i to @p{(0x000fffff)>>jj0}.
 *       2. If @p{((i0&i)|i1)} is equal to @p 0:
 *          1. Return @p x.
 *       3. If @p{huge+x} is greater than @p{0.0}:
 *          1. If @p i0 is greater than @p 0:
 *             1. Add @p{(0x00100000)>>jj0} to @p i0.
 *          2. Keep only the bits @p{~i} of @p i0.
 *          3. Set @p i1 to @p 0.
 * 4. Otherwise, if @p jj0 is greater than @p 51:
 *    1. If @p jj0 is equal to @p{0x400}:
 *       1. Return @p{x+x}.
 *    2. Otherwise:
 *       1. Return @p x.
 * 5. Otherwise:
 *    1. Set @p i to @p{((uint32_t)(0xffffffff))>>(jj0-20)}.
 *    2. If @p{(i1&i)} is equal to @p 0:
 *       1. Return @p x.
 *    3. If @p{huge+x} is greater than @p{0.0}:
 *       1. If @p i0 is greater than @p 0:
 *          1. If @p jj0 is equal to @p 20:
 *             1. Add @p 1 to @p i0.
 *          2. Otherwise:
 *             1. Set @p j to @p{i1 + (1<<(52-jj0))}.
 *             2. If @p j is less than @p{(uint32_t)i1}:
 *                1. Add @p 1 to @p i0.
 *             3. Set @p i1 to @p j.
 *       2. Keep only the bits @p{~i} of @p i1.
 * 6. Use the macro @p INSERT_WORDS() with the arguments @p x, @p i0 and @p i1.
 * 7. Return @p x.
 *
 * @calls
 * None.
 */
double
ceil(double x)
{
	int32_t i0,i1,jj0;
	uint32_t i,j;
	EXTRACT_WORDS(i0,i1,x);
	jj0 = ((i0>>20)&0x7ff)-0x3ff;
	if(jj0<20) {
	    if(jj0<0) { 	/* raise inexact if x != 0 */
		if(huge+x>0.0) {/* return 0*sign(x) if |x|<1 */
		    if(i0<0) {i0=0x80000000;i1=0;}
		    else if((i0|i1)!=0) { i0=0x3ff00000;i1=0;}
		}
	    } else {
		i = (0x000fffff)>>jj0;
		if(((i0&i)|i1)==0) return x; /* x is integral */
		if(huge+x>0.0) {	/* raise inexact flag */
		    if(i0>0) i0 += (0x00100000)>>jj0;
		    i0 &= (~i); i1=0;
		}
	    }
	} else if (jj0>51) {
	    if(jj0==0x400) return x+x;	/* inf or NaN */
	    else return x;		/* x is integral */
	} else {
	    i = ((uint32_t)(0xffffffff))>>(jj0-20);
	    if((i1&i)==0) return x;	/* x is integral */
	    if(huge+x>0.0) { 		/* raise inexact flag */
		if(i0>0) {
		    if(jj0==20) i0+=1;
		    else {
			j = i1 + (1<<(52-jj0));
			if(j<(uint32_t)i1) i0+=1;	/* got a carry */
			i1 = j;
		    }
		}
		i1 &= (~i);
	    }
	}
	INSERT_WORDS(x,i0,i1);
	return x;
}
