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
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_hypotf() shifts the
 * exponent k as an unsigned number, (int32_t)((uint32_t)k<<23): it may be
 * negative, and a left shift of a negative number is undefined behaviour (the
 * sanitizer stopped there).
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_hypotf.c -- float version of e_hypot.c.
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
 * @p{__ieee754_hypotf()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */

#include "math_private.h"

/**
 * @funcname __ieee754_hypotf
 *
 * @description
 * Computes sqrt(x*x + y*y), without undue overflow or underflow, in float: the
 * IEEE 754 core of hypotf().
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{y, float, [in] The second argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{a, float, A temporary of the computation}
 * @row{b, float, A temporary of the computation}
 * @row{ha, int32_t, The bits of x}
 * @row{hb, int32_t, The bits of y}
 * @row{j, int32_t, A temporary of the computation}
 * @row{k, int32_t, A temporary of the computation}
 * @row{t1, float, A temporary of the computation}
 * @row{t2, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @row{y2, float, A temporary of the computation}
 * @row{yy1, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p a to @p x.
 * 2. Set @p b to @p y.
 * 3. Use the macro @p GET_FLOAT_WORD() with the arguments @p ha and @p x.
 * 4. Keep only the bits @p{0x7fffffff} of @p ha.
 * 5. Use the macro @p GET_FLOAT_WORD() with the arguments @p hb and @p y.
 * 6. Keep only the bits @p{0x7fffffff} of @p hb.
 * 7. If @p hb is greater than @p{ha}:
 *    1. Set @p a to @p y.
 *    2. Set @p b to @p x.
 *    3. Set @p j to @p ha.
 *    4. Set @p ha to @p hb.
 *    5. Set @p hb to @p j.
 * 8. Otherwise:
 *    1. Set @p a to @p x.
 *    2. Set @p b to @p y.
 * 9. Use the macro @p SET_FLOAT_WORD() with the arguments @p a and @p ha.
 * 10. Use the macro @p SET_FLOAT_WORD() with the arguments @p b and @p hb.
 * 11. If @p{(ha-hb)} is greater than @p{0xf000000}:
 *     1. Return @p{a+b}.
 * 12. Set @p k to @p 0.
 * 13. If @p ha is greater than @p{0x58800000}:
 *     1. If @p ha is greater than or equal to @p{0x7f800000}:
 *        1. Set @p w to @p{a+b}.
 *        2. If @p ha is equal to @p{0x7f800000}:
 *           1. Set @p w to @p a.
 *        3. If @p hb is equal to @p{0x7f800000}:
 *           1. Set @p w to @p b.
 *        4. Return @p w.
 *     2. Subtract @p{0x5d800000} from @p ha.
 *     3. Subtract @p{0x5d800000} from @p hb.
 *     4. Add @p 60 to @p k.
 *     5. Use the macro @p SET_FLOAT_WORD() with the arguments @p a and @p ha.
 *     6. Use the macro @p SET_FLOAT_WORD() with the arguments @p b and @p hb.
 * 14. If @p hb is less than @p{0x26800000}:
 *     1. If @p hb is less than or equal to @p{0x007fffff}:
 *        1. If @p hb is equal to @p 0:
 *           1. Return @p a.
 *        2. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *           @p{0x3f000000}.
 *        3. Multiply @p b by @p t1.
 *        4. Multiply @p a by @p t1.
 *        5. Subtract @p 126 from @p k.
 *     2. Otherwise:
 *        1. Add @p{0x5d800000} to @p ha.
 *        2. Add @p{0x5d800000} to @p hb.
 *        3. Subtract @p 60 from @p k.
 *        4. Use the macro @p SET_FLOAT_WORD() with the arguments @p a and
 *           @p ha.
 *        5. Use the macro @p SET_FLOAT_WORD() with the arguments @p b and
 *           @p hb.
 * 15. Set @p w to @p{a-b}.
 * 16. If @p w is greater than @p{b}:
 *     1. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *        @p{ha&0xfffff000}.
 *     2. Set @p t2 to @p{a-t1}.
 *     3. Call @p{__ieee754_sqrtf()} with the argument
 *        @p{t1*t1-(b*(-b)-t2*(a+t1))}, and store the result in @p w.
 * 17. Otherwise:
 *     1. Set @p a to @p{a+a}.
 *     2. Use the macro @p SET_FLOAT_WORD() with the arguments @p yy1 and
 *        @p{hb&0xfffff000}.
 *     3. Set @p y2 to @p{b - yy1}.
 *     4. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *        @p{ha+0x00800000}.
 *     5. Set @p t2 to @p{a - t1}.
 *     6. Call @p{__ieee754_sqrtf()} with the argument
 *        @p{t1*yy1-(w*(-w)-(t1*y2+t2*b))}, and store the result in @p w.
 * 18. If @p k is not equal to @p 0:
 *     1. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *        @p{0x3f800000+((int32_t)((uint32_t)k<<23))}.
 *     2. Return @p{t1*w}.
 * 19. Otherwise:
 *     1. Return @p w.
 *
 * @calls
 * - @p{__ieee754_sqrtf()}
 */
float
__ieee754_hypotf(float x, float y)
{
	float a=x,b=y,t1,t2,yy1,y2,w;
	int32_t j,k,ha,hb;

	GET_FLOAT_WORD(ha,x);
	ha &= 0x7fffffff;
	GET_FLOAT_WORD(hb,y);
	hb &= 0x7fffffff;
	if(hb > ha) {a=y;b=x;j=ha; ha=hb;hb=j;} else {a=x;b=y;}
	SET_FLOAT_WORD(a,ha);	/* a <- |a| */
	SET_FLOAT_WORD(b,hb);	/* b <- |b| */
	if((ha-hb)>0xf000000) {return a+b;} /* x/y > 2**30 */
	k=0;
	if(ha > 0x58800000) {	/* a>2**50 */
	   if(ha >= 0x7f800000) {	/* Inf or NaN */
	       w = a+b;			/* for sNaN */
	       if(ha == 0x7f800000) w = a;
	       if(hb == 0x7f800000) w = b;
	       return w;
	   }
	   /* scale a and b by 2**-60 */
	   ha -= 0x5d800000; hb -= 0x5d800000;	k += 60;
	   SET_FLOAT_WORD(a,ha);
	   SET_FLOAT_WORD(b,hb);
	}
	if(hb < 0x26800000) {	/* b < 2**-50 */
	    if(hb <= 0x007fffff) {	/* subnormal b or 0 */
	        if(hb==0) return a;
		SET_FLOAT_WORD(t1,0x3f000000);	/* t1=2^126 */
		b *= t1;
		a *= t1;
		k -= 126;
	    } else {		/* scale a and b by 2^60 */
	        ha += 0x5d800000; 	/* a *= 2^60 */
		hb += 0x5d800000;	/* b *= 2^60 */
		k -= 60;
		SET_FLOAT_WORD(a,ha);
		SET_FLOAT_WORD(b,hb);
	    }
	}
    /* medium size a and b */
	w = a-b;
	if (w>b) {
	    SET_FLOAT_WORD(t1,ha&0xfffff000);
	    t2 = a-t1;
	    w  = __ieee754_sqrtf(t1*t1-(b*(-b)-t2*(a+t1)));
	} else {
	    a  = a+a;
	    SET_FLOAT_WORD(yy1,hb&0xfffff000);
	    y2 = b - yy1;
	    SET_FLOAT_WORD(t1,ha+0x00800000);
	    t2 = a - t1;
	    w  = __ieee754_sqrtf(t1*yy1-(w*(-w)-(t1*y2+t2*b)));
	}
	if(k!=0) {
	    SET_FLOAT_WORD(t1,0x3f800000+((int32_t)((uint32_t)k<<23)));
	    return t1*w;
	} else return w;
}
