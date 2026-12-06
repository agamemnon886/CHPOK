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
 * Created by julien on Sat Jan 31 20:12:07 2009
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

/* k_rem_pio2f.c -- float version of k_rem_pio2.c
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
 * @p{__kernel_rem_pio2f()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */

#include <math.h>
#include "math_private.h"

/* In the float version, the input parameter x contains 8 bit
   integers, not 24 bit integers.  113 bit precision is not supported.  */

static const int init_jk[] = {4,7,9}; /* initial value for jk */

static const float PIo2[] = {
  1.5703125000e+00, /* 0x3fc90000 */
  4.5776367188e-04, /* 0x39f00000 */
  2.5987625122e-05, /* 0x37da0000 */
  7.5437128544e-08, /* 0x33a20000 */
  6.0026650317e-11, /* 0x2e840000 */
  7.3896444519e-13, /* 0x2b500000 */
  5.3845816694e-15, /* 0x27c20000 */
  5.6378512969e-18, /* 0x22d00000 */
  8.3009228831e-20, /* 0x1fc40000 */
  3.2756352257e-22, /* 0x1bc60000 */
  6.3331015649e-25, /* 0x17440000 */
};

static const float
zero   = 0.0,
one    = 1.0,
two8   =  2.5600000000e+02, /* 0x43800000 */
twon8  =  3.9062500000e-03; /* 0x3b800000 */

/**
 * @funcname __kernel_rem_pio2f
 *
 * @description
 * Reduces a large argument, given as 8-bit pieces, modulo pi/2 (Payne-Hanek).
 *
 * @params
 * @table
 * @row{x, float *, [in] The pieces of the argument.}
 * @row{y, float *, [out] Where the result is stored (head and tail).}
 * @row{e0, int, [in] The exponent of x[0].}
 * @row{nx, int, [in] The number of pieces.}
 * @row{prec, int, [in] The precision (0: float, 1: double, 2: extended, 3:
 *   quad).}
 * @row{ipio2, const int *, [in] The bits of 2/pi.}
 * @endtable
 *
 * @return The last three bits of the quotient.
 *
 * @globals
 * @table
 * @row{PIo2, const float[11], A constant of the algorithm}
 * @row{init_jk, const int[3], A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @row{two8, const float, A constant of the algorithm}
 * @row{twon8, const float, A constant of the algorithm}
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{carry, int32_t, A temporary of the computation}
 * @row{f, float[20], A temporary of the computation}
 * @row{fq, float[20], A temporary of the computation}
 * @row{fw, float, A temporary of the computation}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ih, int32_t, A temporary of the computation}
 * @row{iq, int32_t[20], A temporary of the computation}
 * @row{j, int32_t, A temporary of the computation}
 * @row{jk, int32_t, A temporary of the computation}
 * @row{jp, int32_t, A temporary of the computation}
 * @row{jv, int32_t, A temporary of the computation}
 * @row{jx, int32_t, A temporary of the computation}
 * @row{jz, int32_t, A temporary of the computation}
 * @row{k, int32_t, A temporary of the computation}
 * @row{m, int32_t, A temporary of the computation}
 * @row{n, int32_t, A temporary of the computation}
 * @row{q, float[20], A temporary of the computation}
 * @row{q0, int32_t, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p jk to @p{init_jk[prec]}.
 * 2. Set @p jp to @p jk.
 * 3. Set @p jx to @p{nx-1}.
 * 4. Set @p jv to @p{(e0-3)/8}.
 * 5. If @p jv is less than @p 0:
 *    1. Set @p jv to @p 0.
 * 6. Set @p q0 to @p{e0-8*(jv+1)}.
 * 7. Set @p j to @p{jv-jx}.
 * 8. Set @p m to @p{jx+jk}.
 * 9. Set @p i to @p 0; then while @p i is less than or equal to @p m, repeat
 *    (after each pass: increment @p i. Increment @p j):
 *    1. Set @p{f[i]} to @p zero if @p j is less than @p 0, otherwise
 *       @p{(float) ipio2[j]}.
 * 10. Set @p i to @p 0; then while @p i is less than or equal to @p jk, repeat
 *     (after each pass: increment @p i):
 *     1. Set @p j to @p 0. Set @p fw to @p{0.0}; then while @p j is less than
 *        or equal to @p jx, repeat (after each pass: increment @p j):
 *        1. Add @p{x[j]*f[jx+i-j]} to @p fw.
 *     2. Set @p{q[i]} to @p fw.
 * 11. Set @p jz to @p jk.
 * 12. Label @p{recompute}:
 * 13. Set @p i to @p 0. Set @p j to @p jz. Set @p z to @p{q[jz]}; then while
 *     @p j is greater than @p 0, repeat (after each pass: increment @p i.
 *     Decrement @p j):
 *     1. Set @p fw to @p{(float)((int32_t)(twon8* z))}.
 *     2. Set @p{iq[i]} to @p{(int32_t)(z-two8*fw)}.
 *     3. Set @p z to @p{q[j-1]+fw}.
 * 14. Call @p scalbnf() with the arguments @p z and @p q0, and store the result
 *     in @p z.
 * 15. Subtract @p{(float)8.0*floorf(z*(float)0.125)} from @p z.
 * 16. Set @p n to @p{(int32_t) z}.
 * 17. Subtract @p{(float)n} from @p z.
 * 18. Set @p ih to @p 0.
 * 19. If @p q0 is greater than @p 0:
 *     1. Set @p i to @p{(iq[jz-1]>>(8-q0))}.
 *     2. Add @p i to @p n.
 *     3. Subtract @p{i<<(8-q0)} from @p{iq[jz-1]}.
 *     4. Set @p ih to @p{iq[jz-1]>>(7-q0)}.
 * 20. Otherwise, if @p q0 is equal to @p 0:
 *     1. Set @p ih to @p{iq[jz-1]>>8}.
 * 21. Otherwise, if @p z is greater than or equal to @p{(float)0.5}:
 *     1. Set @p ih to @p 2.
 * 22. If @p ih is greater than @p 0:
 *     1. Add @p 1 to @p n.
 *     2. Set @p carry to @p 0.
 *     3. Set @p i to @p 0; then while @p i is less than @p jz, repeat (after
 *        each pass: increment @p i):
 *        1. Set @p j to @p{iq[i]}.
 *        2. If @p carry is equal to @p 0:
 *           1. If @p j is not equal to @p 0:
 *              1. Set @p carry to @p 1.
 *              2. Set @p{iq[i]} to @p{0x100- j}.
 *        3. Otherwise:
 *           1. Set @p{iq[i]} to @p{0xff - j}.
 *     4. If @p q0 is greater than @p 0:
 *        1. Depending on @p{q0}:
 *           1. Case @p 1:
 *              1. Keep only the bits @p{0x7f} of @p{iq[jz-1]}.
 *              2. Leave the switch.
 *           2. Case @p 2:
 *              1. Keep only the bits @p{0x3f} of @p{iq[jz-1]}.
 *              2. Leave the switch.
 *     5. If @p ih is equal to @p 2:
 *        1. Set @p z to @p{one - z}.
 *        2. If @p carry is not equal to @p 0:
 *           1. Subtract @p{scalbnf(one,q0)} from @p z.
 * 23. If @p z is equal to @p{zero}:
 *     1. Set @p j to @p 0.
 *     2. Set @p i to @p{jz-1}; then while @p i is greater than or equal to
 *        @p jk, repeat (after each pass: decrement @p i):
 *        1. Set the bits @p{iq[i]} in @p j.
 *     3. If @p j is equal to @p 0:
 *        1. Set @p k to @p 1; then while @p{iq[jk-k]} is equal to @p 0, repeat
 *           (after each pass: increment @p k):
 *           1. Do nothing.
 *        2. Set @p i to @p{jz+1}; then while @p i is less than or equal to
 *           @p{jz+k}, repeat (after each pass: increment @p i):
 *           1. Set @p{f[jx+i]} to @p{(float) ipio2[jv+i]}.
 *           2. Set @p j to @p 0. Set @p fw to @p{0.0}; then while @p j is less
 *              than or equal to @p jx, repeat (after each pass: increment
 *              @p j):
 *              1. Add @p{x[j]*f[jx+i-j]} to @p fw.
 *           3. Set @p{q[i]} to @p fw.
 *        3. Add @p k to @p jz.
 *        4. Go to the label @p recompute.
 * 24. If @p z is equal to @p{(float)0.0}:
 *     1. Subtract @p 1 from @p jz.
 *     2. Subtract @p 8 from @p q0.
 *     3. While @p{iq[jz]} is equal to @p 0:
 *        1. Decrement @p jz.
 *        2. Subtract @p 8 from @p q0.
 * 25. Otherwise:
 *     1. Call @p scalbnf() with the arguments @p z and @p{-q0}, and store the
 *        result in @p z.
 *     2. If @p z is greater than or equal to @p{two8}:
 *        1. Set @p fw to @p{(float)((int32_t)(twon8*z))}.
 *        2. Set @p{iq[jz]} to @p{(int32_t)(z-two8*fw)}.
 *        3. Add @p 1 to @p jz.
 *        4. Add @p 8 to @p q0.
 *        5. Set @p{iq[jz]} to @p{(int32_t) fw}.
 *     3. Otherwise:
 *        1. Set @p{iq[jz]} to @p{(int32_t) z}.
 * 26. Call @p scalbnf() with the arguments @p{one} and @p q0, and store the
 *     result in @p fw.
 * 27. Set @p i to @p jz; then while @p i is greater than or equal to @p 0,
 *     repeat (after each pass: decrement @p i):
 *     1. Set @p{q[i]} to @p{fw*(float)iq[i]}.
 *     2. Multiply @p fw by @p twon8.
 * 28. Set @p i to @p jz; then while @p i is greater than or equal to @p 0,
 *     repeat (after each pass: decrement @p i):
 *     1. Set @p fw to @p{0.0}. Set @p k to @p 0; then while @p k is less than
 *        or equal to @p jp and @p k is less than or equal to @p{jz-i}, repeat
 *        (after each pass: increment @p k):
 *        1. Add @p{PIo2[k]*q[i+k]} to @p fw.
 *     2. Set @p{fq[jz-i]} to @p fw.
 * 29. Depending on @p{prec}:
 *     1. Case @p 0:
 *        1. Set @p fw to @p{0.0}.
 *        2. Set @p i to @p jz; then while @p i is greater than or equal to
 *           @p 0, repeat (after each pass: decrement @p i):
 *           1. Add @p{fq[i]} to @p fw.
 *        3. Set @p{y[0]} to @p fw if @p ih is equal to @p 0, otherwise @p{-fw}.
 *        4. Leave the switch.
 *     2. Case @p 1 or @p 2:
 *        1. Set @p fw to @p{0.0}.
 *        2. Set @p i to @p jz; then while @p i is greater than or equal to
 *           @p 0, repeat (after each pass: decrement @p i):
 *           1. Add @p{fq[i]} to @p fw.
 *        3. Set @p{y[0]} to @p fw if @p ih is equal to @p 0, otherwise @p{-fw}.
 *        4. Set @p fw to @p{fq[0]-fw}.
 *        5. Set @p i to @p 1; then while @p i is less than or equal to @p jz,
 *           repeat (after each pass: increment @p i):
 *           1. Add @p{fq[i]} to @p fw.
 *        6. Set @p{y[1]} to @p fw if @p ih is equal to @p 0, otherwise @p{-fw}.
 *        7. Leave the switch.
 *     3. Case @p 3:
 *        1. Set @p i to @p jz; then while @p i is greater than @p 0, repeat
 *           (after each pass: decrement @p i):
 *           1. Set @p fw to @p{fq[i-1]+fq[i]}.
 *           2. Add @p{fq[i-1]-fw} to @p{fq[i]}.
 *           3. Set @p{fq[i-1]} to @p fw.
 *        2. Set @p i to @p jz; then while @p i is greater than @p 1, repeat
 *           (after each pass: decrement @p i):
 *           1. Set @p fw to @p{fq[i-1]+fq[i]}.
 *           2. Add @p{fq[i-1]-fw} to @p{fq[i]}.
 *           3. Set @p{fq[i-1]} to @p fw.
 *        3. Set @p fw to @p{0.0}. Set @p i to @p jz; then while @p i is greater
 *           than or equal to @p 2, repeat (after each pass: decrement @p i):
 *           1. Add @p{fq[i]} to @p fw.
 *        4. If @p ih is equal to @p 0:
 *           1. Set @p{y[0]} to @p{fq[0]}.
 *           2. Set @p{y[1]} to @p{fq[1]}.
 *           3. Set @p{y[2]} to @p fw.
 *        5. Otherwise:
 *           1. Set @p{y[0]} to @p{-fq[0]}.
 *           2. Set @p{y[1]} to @p{-fq[1]}.
 *           3. Set @p{y[2]} to @p{-fw}.
 * 30. Return @p{n&7}.
 *
 * @calls
 * - scalbnf()
 * - floorf()
 */
int
__kernel_rem_pio2f(float *x, float *y, int e0, int nx, int prec, const int *ipio2)
{
	int32_t jz,jx,jv,jp,jk,carry,n,iq[20],i,j,k,m,q0,ih;
	float z,fw,f[20],fq[20],q[20];

    /* initialize jk*/
	jk = init_jk[prec];
	jp = jk;

    /* determine jx,jv,q0, note that 3>q0 */
	jx =  nx-1;
	jv = (e0-3)/8; if(jv<0) jv=0;
	q0 =  e0-8*(jv+1);

    /* set up f[0] to f[jx+jk] where f[jx+jk] = ipio2[jv+jk] */
	j = jv-jx; m = jx+jk;
	for(i=0;i<=m;i++,j++) f[i] = (j<0)? zero : (float) ipio2[j];

    /* compute q[0],q[1],...q[jk] */
	for (i=0;i<=jk;i++) {
	    for(j=0,fw=0.0;j<=jx;j++)
            fw += x[j]*f[jx+i-j];
        q[i] = fw;
	}

	jz = jk;
recompute:
    /* distill q[] into iq[] reversingly */
	for(i=0,j=jz,z=q[jz];j>0;i++,j--) {
	    fw    =  (float)((int32_t)(twon8* z));
	    iq[i] =  (int32_t)(z-two8*fw);
	    z     =  q[j-1]+fw;
	}

    /* compute n */
	z  = scalbnf(z,q0);		/* actual value of z */
	z -= (float)8.0*floorf(z*(float)0.125);	/* trim off integer >= 8 */
	n  = (int32_t) z;
	z -= (float)n;
	ih = 0;
	if(q0>0) {	/* need iq[jz-1] to determine n */
	    i  = (iq[jz-1]>>(8-q0)); n += i;
	    iq[jz-1] -= i<<(8-q0);
	    ih = iq[jz-1]>>(7-q0);
	}
	else if(q0==0) ih = iq[jz-1]>>8;
	else if(z>=(float)0.5) ih=2;

	if(ih>0) {	/* q > 0.5 */
	    n += 1; carry = 0;
	    for(i=0;i<jz ;i++) {	/* compute 1-q */
		j = iq[i];
		if(carry==0) {
		    if(j!=0) {
			carry = 1; iq[i] = 0x100- j;
		    }
		} else  iq[i] = 0xff - j;
	    }
	    if(q0>0) {		/* rare case: chance is 1 in 12 */
	        switch(q0) {
	        case 1:
	    	   iq[jz-1] &= 0x7f; break;
	    	case 2:
	    	   iq[jz-1] &= 0x3f; break;
	        }
	    }
	    if(ih==2) {
		z = one - z;
		if(carry!=0) z -= scalbnf(one,q0);
	    }
	}

    /* check if recomputation is needed */
	if(z==zero) {
	    j = 0;
	    for (i=jz-1;i>=jk;i--) j |= iq[i];
	    if(j==0) { /* need recomputation */
		for(k=1;iq[jk-k]==0;k++);   /* k = no. of terms needed */

		for(i=jz+1;i<=jz+k;i++) {   /* add q[jz+1] to q[jz+k] */
		    f[jx+i] = (float) ipio2[jv+i];
		    for(j=0,fw=0.0;j<=jx;j++) fw += x[j]*f[jx+i-j];
		    q[i] = fw;
		}
		jz += k;
		goto recompute;
	    }
	}

    /* chop off zero terms */
	if(z==(float)0.0) {
	    jz -= 1; q0 -= 8;
	    while(iq[jz]==0) { jz--; q0-=8;}
	} else { /* break z into 8-bit if necessary */
	    z = scalbnf(z,-q0);
	    if(z>=two8) {
		fw = (float)((int32_t)(twon8*z));
		iq[jz] = (int32_t)(z-two8*fw);
		jz += 1; q0 += 8;
		iq[jz] = (int32_t) fw;
	    } else iq[jz] = (int32_t) z ;
	}

    /* convert integer "bit" chunk to floating-point value */
	fw = scalbnf(one,q0);
	for(i=jz;i>=0;i--) {
	    q[i] = fw*(float)iq[i]; fw*=twon8;
	}

    /* compute PIo2[0,...,jp]*q[jz,...,0] */
	for(i=jz;i>=0;i--) {
	    for(fw=0.0,k=0;k<=jp&&k<=jz-i;k++) fw += PIo2[k]*q[i+k];
	    fq[jz-i] = fw;
	}

    /* compress fq[] into y[] */
	switch(prec) {
	    case 0:
		fw = 0.0;
		for (i=jz;i>=0;i--) fw += fq[i];
		y[0] = (ih==0)? fw: -fw;
		break;
	    case 1:
	    case 2:
		fw = 0.0;
		for (i=jz;i>=0;i--) fw += fq[i];
		y[0] = (ih==0)? fw: -fw;
		fw = fq[0]-fw;
		for (i=1;i<=jz;i++) fw += fq[i];
		y[1] = (ih==0)? fw: -fw;
		break;
	    case 3:	/* painful */
		for (i=jz;i>0;i--) {
		    fw      = fq[i-1]+fq[i];
		    fq[i]  += fq[i-1]-fw;
		    fq[i-1] = fw;
		}
		for (i=jz;i>1;i--) {
		    fw      = fq[i-1]+fq[i];
		    fq[i]  += fq[i-1]-fw;
		    fq[i-1] = fw;
		}
		for (fw=0.0,i=jz;i>=2;i--) fw += fq[i];
		if(ih==0) {
		    y[0] =  fq[0]; y[1] =  fq[1]; y[2] =  fw;
		} else {
		    y[0] = -fq[0]; y[1] = -fq[1]; y[2] = -fw;
		}
	}
	return n&7;
}
