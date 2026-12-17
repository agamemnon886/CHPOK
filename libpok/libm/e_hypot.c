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
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_hypot() shifts the
 * exponent k as an unsigned number, (int32_t)((uint32_t)k<<20): it may be
 * negative, and a left shift of a negative number is undefined behaviour (the
 * sanitizer stopped there).
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_hypot.c 5.1 93/09/24 */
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
 * @p{__ieee754_hypot()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */
/* __ieee754_hypot(x,y)
 *
 * Method :
 *	If (assume round-to-nearest) z=x*x+y*y
 *	has error less than sqrt(2)/2 ulp, than
 *	sqrt(z) has error less than 1 ulp (exercise).
 *
 *	So, compute sqrt(x*x+y*y) with some care as
 *	follows to get the error below 1 ulp:
 *
 *	Assume x>y>0;
 *	(if possible, set rounding to round-to-nearest)
 *	1. if x > 2y  use
 *		x1*x1+(y*y+(x2*(x+x1))) for x*x+y*y
 *	where x1 = x with lower 32 bits cleared, x2 = x-x1; else
 *	2. if x <= 2y use
 *		t1*yy1+((x-y)*(x-y)+(t1*y2+t2*y))
 *	where t1 = 2x with lower 32 bits cleared, t2 = 2x-t1,
 *	yy1= y with lower 32 bits chopped, y2 = y-yy1.
 *
 *	NOTE: scaling may be necessary if some argument is too
 *	      large or too tiny
 *
 * Special cases:
 *	hypot(x,y) is INF if x or y is +INF or -INF; else
 *	hypot(x,y) is NAN if x or y is NAN.
 *
 * Accuracy:
 * 	hypot(x,y) returns sqrt(x^2+y^2) with error less
 * 	than 1 ulps (units in the last place)
 */

#include "math_private.h"

/**
 * @funcname __ieee754_hypot
 *
 * @description
 * Computes sqrt(x*x + y*y), without undue overflow or underflow: the IEEE 754
 * core of hypot().
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, double, [in] The second argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{a, double, A temporary of the computation}
 * @row{b, double, A temporary of the computation}
 * @row{ha, int32_t, The high word of x}
 * @row{hb, int32_t, The high word of y}
 * @row{high, uint32_t, The high word of t1}
 * @row{j, int32_t, A temporary of the computation}
 * @row{k, int32_t, A temporary of the computation}
 * @row{low, uint32_t, The low word of a}
 * @row{t1, double, A temporary of the computation}
 * @row{t2, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{y2, double, A temporary of the computation}
 * @row{yy1, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p a to @p x.
 * 2. Set @p b to @p y.
 * 3. Use the macro @p GET_HIGH_WORD() with the arguments @p ha and @p x.
 * 4. Keep only the bits @p{0x7fffffff} of @p ha.
 * 5. Use the macro @p GET_HIGH_WORD() with the arguments @p hb and @p y.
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
 * 9. Use the macro @p SET_HIGH_WORD() with the arguments @p a and @p ha.
 * 10. Use the macro @p SET_HIGH_WORD() with the arguments @p b and @p hb.
 * 11. If @p{(ha-hb)} is greater than @p{0x3c00000}:
 *     1. Return @p{a+b}.
 * 12. Set @p k to @p 0.
 * 13. If @p ha is greater than @p{0x5f300000}:
 *     1. If @p ha is greater than or equal to @p{0x7ff00000}:
 *        1. Set @p w to @p{a+b}.
 *        2. Use the macro @p GET_LOW_WORD() with the arguments @p low and @p a.
 *        3. If @p{((ha&0xfffff)|low)} is equal to @p 0:
 *           1. Set @p w to @p a.
 *        4. Use the macro @p GET_LOW_WORD() with the arguments @p low and @p b.
 *        5. If @p{((hb^0x7ff00000)|low)} is equal to @p 0:
 *           1. Set @p w to @p b.
 *        6. Return @p w.
 *     2. Subtract @p{0x25800000} from @p ha.
 *     3. Subtract @p{0x25800000} from @p hb.
 *     4. Add @p 600 to @p k.
 *     5. Use the macro @p SET_HIGH_WORD() with the arguments @p a and @p ha.
 *     6. Use the macro @p SET_HIGH_WORD() with the arguments @p b and @p hb.
 * 14. If @p hb is less than @p{0x20b00000}:
 *     1. If @p hb is less than or equal to @p{0x000fffff}:
 *        1. Use the macro @p GET_LOW_WORD() with the arguments @p low and @p b.
 *        2. If @p{(hb|low)} is equal to @p 0:
 *           1. Return @p a.
 *        3. Set @p t1 to @p 0.
 *        4. Use the macro @p SET_HIGH_WORD() with the arguments @p t1 and
 *           @p{0x7fd00000}.
 *        5. Multiply @p b by @p t1.
 *        6. Multiply @p a by @p t1.
 *        7. Subtract @p 1022 from @p k.
 *     2. Otherwise:
 *        1. Add @p{0x25800000} to @p ha.
 *        2. Add @p{0x25800000} to @p hb.
 *        3. Subtract @p 600 from @p k.
 *        4. Use the macro @p SET_HIGH_WORD() with the arguments @p a and @p ha.
 *        5. Use the macro @p SET_HIGH_WORD() with the arguments @p b and @p hb.
 * 15. Set @p w to @p{a-b}.
 * 16. If @p w is greater than @p{b}:
 *     1. Set @p t1 to @p 0.
 *     2. Use the macro @p SET_HIGH_WORD() with the arguments @p t1 and @p ha.
 *     3. Set @p t2 to @p{a-t1}.
 *     4. Call @p{__ieee754_sqrt()} with the argument
 *        @p{t1*t1-(b*(-b)-t2*(a+t1))}, and store the result in @p w.
 * 17. Otherwise:
 *     1. Set @p a to @p{a+a}.
 *     2. Set @p yy1 to @p 0.
 *     3. Use the macro @p SET_HIGH_WORD() with the arguments @p yy1 and @p hb.
 *     4. Set @p y2 to @p{b - yy1}.
 *     5. Set @p t1 to @p 0.
 *     6. Use the macro @p SET_HIGH_WORD() with the arguments @p t1 and
 *        @p{ha+0x00100000}.
 *     7. Set @p t2 to @p{a - t1}.
 *     8. Call @p{__ieee754_sqrt()} with the argument
 *        @p{t1*yy1-(w*(-w)-(t1*y2+t2*b))}, and store the result in @p w.
 * 18. If @p k is not equal to @p 0:
 *     1. Set @p t1 to @p{1.0}.
 *     2. Use the macro @p GET_HIGH_WORD() with the arguments @p high and @p t1.
 *     3. Use the macro @p SET_HIGH_WORD() with the arguments @p t1 and
 *        @p{high+((int32_t)((uint32_t)k<<20))}.
 *     4. Return @p{t1*w}.
 * 19. Otherwise:
 *     1. Return @p w.
 *
 * @calls
 * - @p{__ieee754_sqrt()}
 */
double
__ieee754_hypot(double x, double y)
{
	double a=x,b=y,t1,t2,yy1,y2,w;
	int32_t j,k,ha,hb;

	GET_HIGH_WORD(ha,x);
	ha &= 0x7fffffff;
	GET_HIGH_WORD(hb,y);
	hb &= 0x7fffffff;
	if(hb > ha) {a=y;b=x;j=ha; ha=hb;hb=j;} else {a=x;b=y;}
	SET_HIGH_WORD(a,ha);	/* a <- |a| */
	SET_HIGH_WORD(b,hb);	/* b <- |b| */
	if((ha-hb)>0x3c00000) {return a+b;} /* x/y > 2**60 */
	k=0;
	if(ha > 0x5f300000) {	/* a>2**500 */
	   if(ha >= 0x7ff00000) {	/* Inf or NaN */
	       uint32_t low;
	       w = a+b;			/* for sNaN */
	       GET_LOW_WORD(low,a);
	       if(((ha&0xfffff)|low)==0) w = a;
	       GET_LOW_WORD(low,b);
	       if(((hb^0x7ff00000)|low)==0) w = b;
	       return w;
	   }
	   /* scale a and b by 2**-600 */
	   ha -= 0x25800000; hb -= 0x25800000;	k += 600;
	   SET_HIGH_WORD(a,ha);
	   SET_HIGH_WORD(b,hb);
	}
	if(hb < 0x20b00000) {	/* b < 2**-500 */
	    if(hb <= 0x000fffff) {	/* subnormal b or 0 */
	        uint32_t low;
		GET_LOW_WORD(low,b);
		if((hb|low)==0) return a;
		t1=0;
		SET_HIGH_WORD(t1,0x7fd00000);	/* t1=2^1022 */
		b *= t1;
		a *= t1;
		k -= 1022;
	    } else {		/* scale a and b by 2^600 */
	        ha += 0x25800000; 	/* a *= 2^600 */
		hb += 0x25800000;	/* b *= 2^600 */
		k -= 600;
		SET_HIGH_WORD(a,ha);
		SET_HIGH_WORD(b,hb);
	    }
	}
    /* medium size a and b */
	w = a-b;
	if (w>b) {
	    t1 = 0;
	    SET_HIGH_WORD(t1,ha);
	    t2 = a-t1;
	    w  = __ieee754_sqrt(t1*t1-(b*(-b)-t2*(a+t1)));
	} else {
	    a  = a+a;
	    yy1 = 0;
	    SET_HIGH_WORD(yy1,hb);
	    y2 = b - yy1;
	    t1 = 0;
	    SET_HIGH_WORD(t1,ha+0x00100000);
	    t2 = a - t1;
	    w  = __ieee754_sqrt(t1*yy1-(w*(-w)-(t1*y2+t2*b)));
	}
	if(k!=0) {
	    uint32_t high;
	    t1 = 1.0;
	    GET_HIGH_WORD(high,t1);
	    SET_HIGH_WORD(t1,high+((int32_t)((uint32_t)k<<20)));
	    return t1*w;
	} else return w;
}
