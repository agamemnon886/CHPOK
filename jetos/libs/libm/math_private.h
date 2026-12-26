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
 * Created by julien on Fri Jan 30 13:44:27 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros of
 * libpok/libm/k_standard.c are moved here.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-06: the declarations are no longer
 * under POK_NEEDS_LIBMATH, which is always defined (the library is always
 * built). __kernel_standard() and POK_ERRNO_HUGE_VAL are removed with
 * k_standard.c, which nothing called (the library follows IEEE 754 only,
 * _IEEE_LIBM).
 * Modified by Kirill Brazhnikov, 2026-12-13: the declarations of the
 * functions that POSIX doesn't have, which are removed (the gamma
 * functions, scalb() and the float Bessel functions), are removed.
 * Modified by Kirill Brazhnikov, 2026-12-16: the float kernels are declared as
 * __kernel_sindf(), __kernel_cosdf() and __kernel_tandf() of FreeBSD, which
 * take a double, __ieee754_rem_pio2f() stores one double, __kernel_rem_pio2()
 * takes no table, and __kernel_rem_pio2f() is removed.
 * Modified by Kirill Brazhnikov, 2026-12-17: __kernel_log1p() and
 * __kernel_log1pf(), the kernels of FreeBSD's log10 and log2, are declared.
 * Modified by Kirill Brazhnikov, 2026-12-18: LIBM_INT64_LIMIT, the range of
 * the conversions of lrint(), llrint(), lround() and llround().
 * Modified by Kirill Brazhnikov, 2026-12-19: the 64-bit word of a double
 * (xparts in ieee_double_shape_type, EXTRACT_WORD64() and INSERT_WORD64(), from
 * FreeBSD's math_private.h) and the double-double numbers libm_dd_t and
 * libm_ddf_t (FreeBSD's struct dd of s_fma.c and s_fmaf.c), for fma() and
 * fmaf(). The sizes of the tables of exp2() and exp2f() (EXP2_TBLBITS ...) and
 * of the logarithm of tgamma() (LOG_D_N), and the declarations of
 * __kernel_sinpi() and __kernel_cospi(), for tgamma(). GET_LDBL_EXPSIGN(), from
 * FreeBSD's math_private.h, for roundl(); LDBL_EXP_BIAS (BIAS of FreeBSD's
 * s_rintl.c), and MODFL_GETFRAC() and MODFL_HIBITS (GETFRAC and HIBITS of
 * s_modfl.c).
 * LDBL_MANL_SHIFT (MANL_SHIFT of FreeBSD's e_fmodl.c and s_remquol.c),
 * GET_LDBL_MAN(), HYPOTL_DESW() and HYPOTL_ESW() (DESW and ESW of e_hypotl.c),
 * SET_LDBL_EXPSIGN() from FreeBSD's math_private.h, and the long
 * double-double numbers libm_ddl_t (struct dd of s_fmal.c), for fmodl(),
 * remquol(), hypotl() and fmal().
 * The declarations of __kernel_sinl(), __kernel_cosl(), __kernel_tanl() and
 * __ieee754_rem_pio2l(), defined for each long double format in
 * libpok/libm/ld80 and libpok/libm/ld128, for sinl(), cosl() and tanl().
 * INVTRIGL_THRESH, INVTRIGL_PIO2_HI, INVTRIGL_PIO2_LO and INVTRIGL_PIO4_HI
 * (THRESH, pio2_hi, pio2_lo and pio4_hi of FreeBSD's ld80/invtrig.h and
 * ld128/invtrig.h), and the declarations of the tables and polynomials of
 * libpok/libm/ld80/invtrig.c and ld128/invtrig.c, for asinl(), acosl(),
 * atanl() and atan2l(). KEXPL_INTERVALS and KEXPL_LOG2_INTERVALS (INTERVALS
 * and LOG2_INTERVALS of FreeBSD's ld80/k_expl.h and ld128/k_expl.h),
 * DBL_RNINT_SHIFT (the constant of FreeBSD's rnint()), and the declarations
 * of __k_expl(), defined for each format in libpok/libm/ld80 and ld128, and
 * of __k_hexpl() and __hexpl() of libpok/libm/k_hexpl.c, for sinhl(), coshl()
 * and tanhl(). EXP2L_TBLBITS and EXP2L_TBLSIZE (TBLBITS and TBLSIZE of
 * FreeBSD's ld80/s_exp2l.c and ld128/s_exp2l.c), for exp2l().
 * EXTRACT_LDBL80_WORDS() and EXTRACT_LDBL128_WORDS(), from FreeBSD's
 * math_private.h, LOGL_INTERVALS, LOGL_LOG2_INTERVALS and LOGL_TSIZE
 * (INTERVALS, LOG2_INTERVALS and TSIZE of FreeBSD's ld80/s_logl.c and
 * ld128/s_logl.c), and the types logl_utbl_t and logl_ld_t (the type of the
 * table U and struct ld of those files), for logl(), log10l(), log2l() and
 * log1pl(). The types of CORE-MATH's binary80 powl() (b80u80_t, b64u64_t,
 * u128, uint128_t, qint64_t, f64_u, lut_t and corr_t of its powl.c, qint.h
 * and powl_tables.h), for powl() of libpok/libm/ld80/powl.c.
 * Modified by Kirill Brazhnikov, 2026-12-23: GET_LDBL_MANL(), the lower bits of
 * the significand of a long double, for sin_pil() of
 * libpok/libm/ld80/lgammal_r.c and ld128/lgammal_r.c, and the declaration of
 * __ieee754_lgammal_r(), defined for each long double format there, for
 * lgammal(). INSERT_LDBL80_WORDS(), from FreeBSD's math_private.h, and the
 * declarations of __kernel_sinpil() and __kernel_cospil() of
 * libpok/libm/ld80/k_sinpil.c and k_cospil.c, for tgammal() of
 * libpok/libm/ld80/tgammal.c. lenof() (that of Arm's tgamma128.c), and the
 * declaration of __k_logl() of libpok/libm/ld128/logl.c (k_logl(), which was
 * static there), for tgammal() of libpok/libm/ld128/tgammal.c; logl_ld_t names
 * that function.
 * Modified by Kirill Brazhnikov, 2026-12-24: the description of u128 speaks of
 * the compiler, which is clang now, instead of GCC. One space on each side of
 * the binary operators.
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/libm/math_private.h; the comments name the files by their new places.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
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

/*
 * from: @(#)fdlibm.h 5.1 93/09/24
 * $NetBSD: math_private.h,v 1.13 2008/04/26 23:49:50 christos Exp $
 */

#ifndef _MATH_PRIVATE_H_
#define _MATH_PRIVATE_H_

#include <types.h>

/**
 * @macroname _IEEE_LIBM
 *
 * @description
 * The library follows IEEE 754 only (no SVID or POSIX error handling).
 */
#define _IEEE_LIBM 1

/**
 * @macroname _LIB_VERSION
 *
 * @description
 * The error handling of the library: _POSIX_.
 */
#define _LIB_VERSION   1

/**
 * @macroname _POSIX_
 *
 * @description
 * The POSIX error handling (_LIB_VERSION).
 */
#define _POSIX_        1

/**
 * @macroname _SVID_
 *
 * @description
 * The SVID error handling (_LIB_VERSION).
 */
#define _SVID_         2

/**
 * @macroname LIBM_INT64_LIMIT
 *
 * @description
 * 2 raised to the power 63, the magnitude of @p{LONG_MIN} and
 * @p{LLONG_MIN} (@p long and @p{long long} have 64 bits on x86_64 and
 * arm64): lrint(), llrint(), lround(), llround() and their float versions
 * convert a rounded value if and only if it is at least minus this value and
 * less than it, the range of a 64-bit signed integer.
 */
#define LIBM_INT64_LIMIT 0x1p63

/**
 * @macroname _IEEE_
 *
 * @description
 * The IEEE 754 error handling (_LIB_VERSION).
 */
#define _IEEE_         3

extern int signgam;

/**
 * @macroname __P
 *
 * @description
 * The prototype @p protos as it is (a full-blown ANSI C compiler).
 *
 * @params_macro
 * @row{protos, @d{The parameter list of a prototype.}}
 * @endtable
 */
#define __P(protos)     protos


/* The original fdlibm code used statements like:
	n0 = ((*(int*)&one)>>29)^1;		* index of high word *
	ix0 = *(n0+(int*)&x);			* high word of x *
	ix1 = *((1-n0)+(int*)&x);		* low word of x *
   to dig two 32 bit words out of the 64 bit IEEE floating point
   value.  That is non-ANSI, and, moreover, the gcc instruction
   scheduler gets it wrong.  We instead use the following macros.
   Unlike the original code, we determine the endianness at compile
   time, not at run time; I don't see much benefit to selecting
   endianness at run time.  */

/* A union which permits us to convert between a double and two 32 bit
   ints.  */

/*
 * The ARM ports are little endian except for the FPA word order which is
 * big endian.
 */
/*
#if (BYTE_ORDER == BIG_ENDIAN) || (defined(__arm__) && !defined(__VFP_FP__))

typedef union
{
  double value;
  struct
  {
    uint32_t msw;
    uint32_t lsw;
  } parts;
} ieee_double_shape_type;

#endif
*/
#if (BYTE_ORDER == LITTLE_ENDIAN) && \
    !(defined(__arm__) && !defined(__VFP_FP__))

/**
 * @typename ieee_double_shape_type
 *
 * @description
 * A double and its two 32-bit words (on a little endian machine), to get or set
 * its bits without non-ANSI pointer casts.
 */
typedef union
{
  double value; /**< The double. */
  struct
  {
    uint32_t lsw;
    uint32_t msw;
  } parts;
  /**<
   * Its words: lsw, the less significant, and msw, the more significant.
   */
  struct
  {
    uint64_t w;
  } xparts; /**< Its bits as one 64-bit word, w. */
} ieee_double_shape_type;
#endif

/**
 * @macroname EXTRACT_WORDS
 *
 * @description
 * Gets the two 32-bit words of a double.
 *
 * @params_macro
 * @row{ix0, @d{Receives the more significant word.}}
 * @row{ix1, @d{Receives the less significant word.}}
 * @row{d, @d{The double.}}
 * @endtable
 */
#define EXTRACT_WORDS(ix0,ix1,d)				\
do {								\
  ieee_double_shape_type ew_u;					\
  ew_u.value = (d);						\
  (ix0) = ew_u.parts.msw;					\
  (ix1) = ew_u.parts.lsw;					\
} while (/*CONSTCOND*/0)

/**
 * @macroname EXTRACT_WORD64
 *
 * @description
 * Gets the bits of a double as one 64-bit word.
 *
 * @params_macro
 * @row{ix, @d{Receives the word.}}
 * @row{d, @d{The double.}}
 * @endtable
 */
#define EXTRACT_WORD64(ix,d)					\
do {								\
  ieee_double_shape_type ew_u;					\
  ew_u.value = (d);						\
  (ix) = ew_u.xparts.w;						\
} while (/*CONSTCOND*/0)

/**
 * @macroname GET_HIGH_WORD
 *
 * @description
 * Gets the more significant 32-bit word of a double.
 *
 * @params_macro
 * @row{i, @d{Receives the word.}}
 * @row{d, @d{The double.}}
 * @endtable
 */
#define GET_HIGH_WORD(i,d)					\
do {								\
  ieee_double_shape_type gh_u;					\
  gh_u.value = (d);						\
  (i) = gh_u.parts.msw;						\
} while (/*CONSTCOND*/0)

/**
 * @macroname GET_LOW_WORD
 *
 * @description
 * Gets the less significant 32-bit word of a double.
 *
 * @params_macro
 * @row{i, @d{Receives the word.}}
 * @row{d, @d{The double.}}
 * @endtable
 */
#define GET_LOW_WORD(i,d)					\
do {								\
  ieee_double_shape_type gl_u;					\
  gl_u.value = (d);						\
  (i) = gl_u.parts.lsw;						\
} while (/*CONSTCOND*/0)

/**
 * @macroname INSERT_WORDS
 *
 * @description
 * Sets a double from two 32-bit words.
 *
 * @params_macro
 * @row{d, @d{Receives the double.}}
 * @row{ix0, @d{The more significant word.}}
 * @row{ix1, @d{The less significant word.}}
 * @endtable
 */
#define INSERT_WORDS(d,ix0,ix1)					\
do {								\
  ieee_double_shape_type iw_u;					\
  iw_u.parts.msw = (ix0);					\
  iw_u.parts.lsw = (ix1);					\
  (d) = iw_u.value;						\
} while (/*CONSTCOND*/0)

/**
 * @macroname INSERT_WORD64
 *
 * @description
 * Sets a double from its bits as one 64-bit word.
 *
 * @params_macro
 * @row{d, @d{Receives the double.}}
 * @row{ix, @d{The word.}}
 * @endtable
 */
#define INSERT_WORD64(d,ix)					\
do {								\
  ieee_double_shape_type iw_u;					\
  iw_u.xparts.w = (ix);						\
  (d) = iw_u.value;						\
} while (/*CONSTCOND*/0)

/**
 * @macroname SET_HIGH_WORD
 *
 * @description
 * Sets the more significant 32-bit word of a double.
 *
 * @params_macro
 * @row{d, @d{The double changed.}}
 * @row{v, @d{The word.}}
 * @endtable
 */
#define SET_HIGH_WORD(d,v)					\
do {								\
  ieee_double_shape_type sh_u;					\
  sh_u.value = (d);						\
  sh_u.parts.msw = (v);						\
  (d) = sh_u.value;						\
} while (/*CONSTCOND*/0)

/**
 * @macroname SET_LOW_WORD
 *
 * @description
 * Sets the less significant 32-bit word of a double.
 *
 * @params_macro
 * @row{d, @d{The double changed.}}
 * @row{v, @d{The word.}}
 * @endtable
 */
#define SET_LOW_WORD(d,v)					\
do {								\
  ieee_double_shape_type sl_u;					\
  sl_u.value = (d);						\
  sl_u.parts.lsw = (v);						\
  (d) = sl_u.value;						\
} while (/*CONSTCOND*/0)

/**
 * @typename ieee_float_shape_type
 *
 * @description
 * A float and its 32-bit word, to get or set its bits.
 */
typedef union
{
  float value; /**< The float. */
  uint32_t word; /**< Its bits. */
} ieee_float_shape_type;

/**
 * @macroname GET_FLOAT_WORD
 *
 * @description
 * Gets the 32-bit word of a float.
 *
 * @params_macro
 * @row{i, @d{Receives the word.}}
 * @row{d, @d{The float.}}
 * @endtable
 */
#define GET_FLOAT_WORD(i,d)					\
do {								\
  ieee_float_shape_type gf_u;					\
  gf_u.value = (d);						\
  (i) = gf_u.word;						\
} while (/*CONSTCOND*/0)

/**
 * @macroname SET_FLOAT_WORD
 *
 * @description
 * Sets a float from a 32-bit word.
 *
 * @params_macro
 * @row{d, @d{Receives the float.}}
 * @row{i, @d{The word.}}
 * @endtable
 */
#define SET_FLOAT_WORD(d,i)					\
do {								\
  ieee_float_shape_type sf_u;					\
  sf_u.word = (i);						\
  (d) = sf_u.value;						\
} while (/*CONSTCOND*/0)

/**
 * @macroname EXTRACT_LDBL80_WORDS
 *
 * @description
 * Stores the bits of the sign and the exponent of the 80-bit long double d
 * (x86_64) in ix0 and its significand, with the leading bit, in ix1, through
 * the union ieee_l2bits_t.
 *
 * @params_macro
 * @row{ix0, @d{The integer that receives the bits of the sign and the
 *   exponent.}}
 * @row{ix1, @d{The 64-bit integer that receives the significand.}}
 * @row{d, @d{The long double.}}
 * @endtable
 */
#define	EXTRACT_LDBL80_WORDS(ix0,ix1,d)				\
do {								\
  ieee_l2bits_t ew_u;						\
  ew_u.e = (d);							\
  (ix0) = ew_u.xbits.expsign;					\
  (ix1) = ew_u.xbits.man;					\
} while (0)

/**
 * @macroname INSERT_LDBL80_WORDS
 *
 * @description
 * Sets the 80-bit long double d (x86_64) from the bits of its sign and
 * exponent ix0 and its significand, with the leading bit, ix1, through the
 * union ieee_l2bits_t.
 *
 * @params_macro
 * @row{d, @d{The long double that receives the value.}}
 * @row{ix0, @d{The bits of the sign and the exponent.}}
 * @row{ix1, @d{The 64-bit significand.}}
 * @endtable
 */
#define	INSERT_LDBL80_WORDS(d,ix0,ix1)				\
do {								\
  ieee_l2bits_t iw_u;						\
  iw_u.xbits.expsign = (ix0);					\
  iw_u.xbits.man = (ix1);					\
  (d) = iw_u.e;							\
} while (0)

/**
 * @macroname EXTRACT_LDBL128_WORDS
 *
 * @description
 * Stores the bits of the sign and the exponent of the binary128 long double
 * d (arm64) in ix0, the upper 48 bits of its fraction in ix1 and the lower 64
 * bits in ix2, through the union ieee_l2bits_t.
 *
 * @params_macro
 * @row{ix0, @d{The integer that receives the bits of the sign and the
 *   exponent.}}
 * @row{ix1, @d{The 64-bit integer that receives the upper bits of the
 *   fraction.}}
 * @row{ix2, @d{The 64-bit integer that receives the lower bits of the
 *   fraction.}}
 * @row{d, @d{The long double.}}
 * @endtable
 */
#define	EXTRACT_LDBL128_WORDS(ix0,ix1,ix2,d)			\
do {								\
  ieee_l2bits_t ew_u;						\
  ew_u.e = (d);							\
  (ix0) = ew_u.xbits.expsign;					\
  (ix1) = ew_u.xbits.manh;					\
  (ix2) = ew_u.xbits.manl;					\
} while (0)

/**
 * @macroname GET_LDBL_EXPSIGN
 *
 * @description
 * Gets the 16 bits of the sign and the biased exponent of a long double (the
 * field expsign of ieee_l2bits_t, jetos/libs/libm/fpmath.h): the sign is bit
 * 15.
 *
 * @params_macro
 * @row{i, @d{Receives the bits.}}
 * @row{d, @d{The long double.}}
 * @endtable
 */
#define	GET_LDBL_EXPSIGN(i,d)					\
do {								\
  ieee_l2bits_t ge_u;						\
  ge_u.e = (d);							\
  (i) = ge_u.xbits.expsign;					\
} while (0)

/**
 * @macroname LDBL_EXP_BIAS
 *
 * @description
 * The bias of the exponent of a long double: @p{LDBL_MAX_EXP - 1}, 16383 on
 * x86_64 and arm64. The biased exponent of 1.0 is that value.
 */
#define	LDBL_EXP_BIAS	(LDBL_MAX_EXP - 1)

/**
 * @macroname MODFL_GETFRAC
 *
 * @description
 * The last @p n bits of a field of the significand of a long double, those
 * that stand for the fractional part: @p bits with the other bits of
 * @p{MODFL_MASK} cleared.
 *
 * @params_macro
 * @row{bits, @d{The field, manh or manl of ieee_l2bits_t.}}
 * @row{n, @d{The number of bits to keep.}}
 * @endtable
 */
#define	MODFL_GETFRAC(bits, n)	((bits) & ~(MODFL_MASK << (n)))

/**
 * @macroname MODFL_HIBITS
 *
 * @description
 * The number of bits of the significand of a long double that the field manh
 * of ieee_l2bits_t stands for, with the leading bit: @p{LDBL_MANT_DIG -
 * LDBL_MANL_SIZE}, 32 on x86_64 and 49 on arm64.
 */
#define	MODFL_HIBITS	(LDBL_MANT_DIG - LDBL_MANL_SIZE)

/**
 * @macroname LDBL_MANL_SHIFT
 *
 * @description
 * The shift that moves the highest bit of the field manl of ieee_l2bits_t to
 * bit 0: @p{LDBL_MANL_SIZE - 1}, 31 on x86_64 and 63 on arm64. fmodl() and
 * remquol() carry that bit into the upper part when they shift the
 * significand left.
 */
#define	LDBL_MANL_SHIFT	(LDBL_MANL_SIZE - 1)

/**
 * @macroname GET_LDBL_MAN
 *
 * @description
 * Gets the fields manh and manl of a long double (ieee_l2bits_t), the upper
 * and the lower bits of its significand.
 *
 * @params_macro
 * @row{h, @d{Receives the field manh.}}
 * @row{l, @d{Receives the field manl.}}
 * @row{v, @d{The long double.}}
 * @endtable
 */
#define	GET_LDBL_MAN(h, l, v) do {				\
	ieee_l2bits_t uv;					\
								\
	uv.e = v;						\
	h = uv.bits.manh;					\
	l = uv.bits.manl;					\
} while (0)

/**
 * @macroname GET_LDBL_MANL
 *
 * @description
 * Gets the field manl of a long double (ieee_l2bits_t), the lower bits of its
 * significand: 32 on x86_64, 64 on arm64.
 *
 * @params_macro
 * @row{l, @d{Receives the field manl.}}
 * @row{v, @d{The long double.}}
 * @endtable
 */
#define	GET_LDBL_MANL(l, v) do {				\
	ieee_l2bits_t uv;					\
								\
	uv.e = v;						\
	l = uv.bits.manl;					\
} while (0)

/**
 * @macroname lenof
 *
 * @description
 * The number of elements of the array x, for the polynomials of tgammal()
 * (jetos/libs/libm/ld128/tgammal.c).
 *
 * @params_macro
 * @row{x, @d{The array.}}
 * @endtable
 */
#define lenof(x) (sizeof(x) / sizeof(*(x)))

/**
 * @macroname SET_LDBL_EXPSIGN
 *
 * @description
 * Sets the 16 bits of the sign and the biased exponent of a long double (the
 * field expsign of ieee_l2bits_t), leaving its significand as it is.
 *
 * @params_macro
 * @row{fp, @d{The long double.}}
 * @row{v, @d{The bits.}}
 * @endtable
 */
#define	SET_LDBL_EXPSIGN(fp, v) do {				\
	ieee_l2bits_t se_u;					\
								\
	se_u.e = (fp);						\
	se_u.xbits.expsign = (v);				\
	(fp) = se_u.e;						\
} while (0)

/**
 * @macroname HYPOTL_DESW
 *
 * @description
 * The difference of the bits of the sign and the exponent (the field expsign
 * of ieee_l2bits_t) of two positive long doubles whose exponents differ by
 * @p exp: @p exp itself. hypotl() compares and scales its arguments with it.
 *
 * @params_macro
 * @row{exp, @d{The difference of the exponents.}}
 * @endtable
 */
#define	HYPOTL_DESW(exp)	(exp)

/**
 * @macroname HYPOTL_ESW
 *
 * @description
 * The bits of the sign and the exponent (the field expsign of ieee_l2bits_t)
 * of a positive long double whose exponent is @p exp: @p exp plus
 * @p{LDBL_MAX_EXP - 1}, the bias. hypotl() compares its arguments with it.
 *
 * @params_macro
 * @row{exp, @d{The exponent.}}
 * @endtable
 */
#define	HYPOTL_ESW(exp)	(LDBL_MAX_EXP - 1 + (exp))

/**
 * @macroname INVTRIGL_THRESH
 *
 * @description
 * The upper bits of the significand of 0.95 (the field manh of ieee_l2bits_t,
 * with the leading bit on x86_64), from which asinl() computes the arc sine of
 * an argument close to 1 in magnitude directly: 0x0.e666666666666666 (0.9,
 * the fraction of 1.9, the significand of 0.95) shifted down to the
 * @p{LDBL_MANH_BITS - 1} bits of the fraction in manh, with @p{LDBL_NBIT}.
 */
#define	INVTRIGL_THRESH	\
	((0xe666666666666666ULL >> (64 - (LDBL_MANH_BITS - 1))) | LDBL_NBIT)

/**
 * @macroname INVTRIGL_PIO2_HI
 *
 * @description
 * pi/2 rounded to a long double: the arc tangent of infinity in the table of
 * the upper parts of the arc tangents (@p{_ItL_atanhi[3]}).
 */
#define	INVTRIGL_PIO2_HI	(_ItL_atanhi[3])

/**
 * @macroname INVTRIGL_PIO2_LO
 *
 * @description
 * pi/2 minus @p{INVTRIGL_PIO2_HI}, rounded: the rest of the arc tangent of
 * infinity (@p{_ItL_atanlo[3]}).
 */
#define	INVTRIGL_PIO2_LO	(_ItL_atanlo[3])

/**
 * @macroname INVTRIGL_PIO4_HI
 *
 * @description
 * pi/4 rounded to a long double: the arc tangent of 1 in the table of the
 * upper parts of the arc tangents (@p{_ItL_atanhi[1]}).
 */
#define	INVTRIGL_PIO4_HI	(_ItL_atanhi[1])

/**
 * @macroname KEXPL_INTERVALS
 *
 * @description
 * The number of intervals into which __k_expl() divides ln 2, the entries of
 * its table: the argument is reduced to a multiple of ln2/128 and a rest of
 * at most half that in magnitude.
 */
#define	KEXPL_INTERVALS	128

/**
 * @macroname KEXPL_LOG2_INTERVALS
 *
 * @description
 * The base 2 logarithm of @p{KEXPL_INTERVALS}: the shift that takes the
 * power of 2 from the number of intervals in __k_expl().
 */
#define	KEXPL_LOG2_INTERVALS	7

/**
 * @macroname DBL_RNINT_SHIFT
 *
 * @description
 * 1.5 times 2 raised to the power 52, the number of bits of the fraction of a
 * double: a double of magnitude below 2 raised to the power 51, added to it
 * and taken from the sum, is rounded to an integer in the rounding direction
 * (to nearest in __k_expl() of binary128, FreeBSD's rnint()).
 */
#define	DBL_RNINT_SHIFT	0x1.8p52

/* ieee style elementary functions */
/**
 * @macroname EXP2_TBLBITS
 *
 * @description
 * The number of bits of the index of the table of exp2(): 8, the table
 * holding 2 raised to the power i/256 for the 256 values of i/256 in
 * [-1/2, 1/2).
 */
#define EXP2_TBLBITS 8

/**
 * @macroname EXP2_TBLSIZE
 *
 * @description
 * The number of entries of the table of exp2(): 2 raised to the power
 * @p{EXP2_TBLBITS}.
 */
#define EXP2_TBLSIZE (1 << EXP2_TBLBITS)

/**
 * @macroname EXP2L_TBLBITS
 *
 * @description
 * The number of bits of the index of the table of exp2l(): 7, the table
 * holding 2 raised to the power i/128 for the 128 values of i/128 in
 * [-1/2, 1/2) (for each long double format).
 */
#define EXP2L_TBLBITS 7

/**
 * @macroname EXP2L_TBLSIZE
 *
 * @description
 * The number of entries of the table of exp2l(): 2 raised to the power
 * @p{EXP2L_TBLBITS}.
 */
#define EXP2L_TBLSIZE (1 << EXP2L_TBLBITS)

/**
 * @macroname LOGL_INTERVALS
 *
 * @description
 * The number of intervals into which logl() divides [1, 2): 128, the
 * argument, scaled into [1, 2), being taken to the centre 1 + i/128 nearest
 * to it.
 */
#define	LOGL_INTERVALS	128

/**
 * @macroname LOGL_LOG2_INTERVALS
 *
 * @description
 * The base 2 logarithm of @p{LOGL_INTERVALS}: the number of bits of the
 * index of the tables of logl().
 */
#define	LOGL_LOG2_INTERVALS	7

/**
 * @macroname LOGL_TSIZE
 *
 * @description
 * The number of entries of the tables of logl(): @p{LOGL_INTERVALS} + 1,
 * the centres 1 + i/128 for i from 0 to 128 (the last entry also holds the
 * natural logarithm of 2).
 */
#define	LOGL_TSIZE	(LOGL_INTERVALS + 1)

/**
 * @typename logl_utbl_t
 *
 * @description
 * An entry of the table U of logl(), log10l(), log2l() and log1pl()
 * (jetos/libs/libm/ld80/logl.c and ld128/logl.c), for i from 0 to 128: the
 * centre H = 1 + i/128 and E = H*G - 1, both exact, with which the reduced
 * argument d = (x - H)*G + E is computed exactly.
 */
typedef struct {
	float	H;	/**< 1 + i/128 (exact). */
	float	E;	/**< H times G of the table T, minus 1 (exact). */
} logl_utbl_t;

/**
 * @typename logl_ld_t
 *
 * @description
 * The result of k_logl() (__k_logl() on arm64), the kernel of logl(), log10l()
 * and log2l(), and of the logarithm in extra precision of tgammal() on arm64:
 * the natural logarithm as the sum hi + lo, or hi alone (a special value) when
 * lo_set is 0 (FreeBSD's struct ld of s_logl.c).
 */
typedef struct {
	long double	hi;	/**< The upper part of the result. */
	long double	lo;	/**< The rest, if @p lo_set is 1. */
	int		lo_set;	/**< 1 if @p lo is set, 0 if not. */
} logl_ld_t;

/**
 * @typename b80u80_t
 *
 * @description
 * An 80-bit long double (x86_64) and its fields, for powl() of
 * jetos/libs/libm/ld80/powl.c (CORE-MATH): the significand m, with its leading
 * bit, and e, the sign and the 15 bits of the exponent.
 */
typedef union {
	long double	f;	/**< The long double. */
	struct {
		uint64_t	m;	/* the significand */
		uint16_t	e;	/* the sign and the exponent */
	};
	/**< Its significand m and its sign and exponent e. */
} b80u80_t;

/**
 * @typename b64u64_t
 *
 * @description
 * A double and its fields, for powl() of jetos/libs/libm/ld80/powl.c
 * (CORE-MATH): the 52 bits of the fraction m, the 11 bits of the exponent e
 * and the sign s, or the 64 bits u.
 */
typedef union {
	double	f;	/**< The double. */
	struct __attribute__((packed)) {
		uint64_t	m:52;	/* the fraction */
		uint32_t	e:11;	/* the exponent */
		uint32_t	s:1;	/* the sign */
	};
	/**< Its fraction m, exponent e and sign s. */
	uint64_t	u;	/**< Its 64 bits. */
} b64u64_t;

/**
 * @typename u128
 *
 * @description
 * An unsigned 128-bit integer (the compiler's unsigned __int128, an extension
 * of GNU C), for the arithmetic of qint64_t in powl() of
 * jetos/libs/libm/ld80/powl.c (CORE-MATH).
 */
typedef unsigned __int128 u128;

/**
 * @typename uint128_t
 *
 * @description
 * An unsigned 128-bit integer and its two 64-bit halves, for powl() of
 * jetos/libs/libm/ld80/powl.c (CORE-MATH).
 */
typedef union {
	u128	r;	/**< The integer. */
	struct {
		uint64_t	l;	/* the lower 64 bits */
		uint64_t	h;	/* the upper 64 bits */
	};
	/**< Its lower half l and its upper half h. */
} uint128_t;

/**
 * @typename qint64_t
 *
 * @description
 * A number in a floating-point format of 256 bits, for the accurate path of
 * powl() of jetos/libs/libm/ld80/powl.c (CORE-MATH): (-1)^sgn * m * 2^ex, with
 * the significand m = hh/2^63 + hl/2^127 + lh/2^191 + ll/2^255 in [1, 2)
 * (hh has its upper bit set) for a nonzero number; rh and rl are the same
 * 256 bits as two 128-bit halves (little-endian).
 */
typedef union {
	struct {
		u128	rl;	/* the lower 128 bits of the significand */
		u128	rh;	/* the upper 128 bits */
		int64_t	_ex;	/* the exponent */
		uint64_t	_sgn;	/* the sign */
	};
	/**< The significand as two 128-bit halves rl and rh. */
	struct {
		uint64_t	ll;	/* the lower low part */
		uint64_t	lh;	/* the upper low part */
		uint64_t	hl;	/* the lower high part */
		uint64_t	hh;	/* the upper high part */
		int64_t	ex;	/* the exponent */
		uint64_t	sgn;	/* the sign, 0 or 1 */
	};
	/**< The significand as four 64-bit words, the exponent and the sign. */
} qint64_t;

/**
 * @typename f64_u
 *
 * @description
 * A double and its 64 bits, for powl() of jetos/libs/libm/ld80/powl.c
 * (CORE-MATH).
 */
typedef union {
	double		f;	/**< The double. */
	uint64_t	u;	/**< Its 64 bits. */
} f64_u;

/**
 * @typename lut_t
 *
 * @description
 * An entry of the tables of the logarithm of powl() of
 * jetos/libs/libm/ld80/powl.c (CORE-MATH): r, an approximation of the inverse
 * of the argument with few bits, and z + mlogrh + mlogrl, minus the base 2
 * logarithm of r as a double-double (z its integer part).
 */
typedef struct {
	double		r;	/**< The approximation of 1/x. */
	double		mlogrh;	/**< The upper part of -log2(r) - z. */
	double		mlogrl;	/**< The rest of -log2(r) - z. */
	long int	z;	/**< The integer part of -log2(r). */
} lut_t;

/**
 * @typename corr_t
 *
 * @description
 * A correction of the tables of the exponential of powl() of
 * jetos/libs/libm/ld80/powl.c (CORE-MATH), in the fixed-point format of the
 * accurate path: h its upper 64 bits, l (or lh and ll) the lower 128.
 */
typedef struct {
	int64_t	h;	/**< The upper 64 bits. */
	union {
		unsigned __int128	l;	/* the lower 128 bits */
		struct {
			uint64_t	ll;	/* the lowest 64 bits */
			uint64_t	lh;	/* the next 64 bits */
		};
	};
	/**< The lower 128 bits l, or lh and ll. */
} corr_t;

/**
 * @macroname EXP2F_TBLBITS
 *
 * @description
 * The number of bits of the index of the table of exp2f(): 4, the table
 * holding 2 raised to the power i/16 for the 16 values of i/16 in
 * [-1/2, 1/2).
 */
#define EXP2F_TBLBITS 4

/**
 * @macroname EXP2F_TBLSIZE
 *
 * @description
 * The number of entries of the table of exp2f(): 2 raised to the power
 * @p{EXP2F_TBLBITS}.
 */
#define EXP2F_TBLSIZE (1 << EXP2F_TBLBITS)

/**
 * @macroname LOG_D_N
 *
 * @description
 * The number of intervals of the tables of the logarithm in extra precision
 * of tgamma() (logF_head[] and logF_tail[], N of FreeBSD's b_log.c): 128,
 * the tables holding the logarithm of 1 + j/128 for j from 0 to 128.
 */
#define LOG_D_N 128

/**
 * @typename libm_dd_t
 *
 * @description
 * A double-double: a number with twice the precision of a double, the sum of
 * two doubles, hi holding its 53 high-order bits. fma() computes the product
 * of its arguments and the sums with them exactly.
 */
typedef struct {
  double hi; /**< The 53 high-order bits of the number. */
  double lo; /**< The rest of the number. */
} libm_dd_t;

/**
 * @typename libm_ddf_t
 *
 * @description
 * A double-float: a number with twice the precision of a float, the sum of two
 * floats, hi holding its 24 high-order bits. fmaf() computes the product of
 * its arguments and the sums with them exactly.
 */
typedef struct {
  float hi; /**< The 24 high-order bits of the number. */
  float lo; /**< The rest of the number. */
} libm_ddf_t;

/**
 * @typename libm_ddl_t
 *
 * @description
 * A long double-double: a number with twice the precision of a long double,
 * the sum of two long doubles, hi holding its high-order bits (64 on x86_64,
 * 113 on arm64). fmal() computes the product of its arguments and the sums
 * with them exactly.
 */
typedef struct {
  long double hi; /**< The high-order bits of the number. */
  long double lo; /**< The rest of the number. */
} libm_ddl_t;

/** @prototypes */
extern double __ieee754_sqrt __P((double));
extern double __ieee754_acos __P((double));
extern double __ieee754_acosh __P((double));
extern double __ieee754_log __P((double));
extern double __ieee754_atanh __P((double));
extern double __ieee754_asin __P((double));
extern double __ieee754_atan2 __P((double,double));
extern double __ieee754_exp __P((double));
extern double __ieee754_cosh __P((double));
extern double __ieee754_fmod __P((double,double));
extern double __ieee754_pow __P((double,double));
extern double __ieee754_lgamma_r __P((double,int *));
extern double __ieee754_lgamma __P((double));
extern double __ieee754_log10 __P((double));
extern double __ieee754_log2 __P((double));
extern double __ieee754_sinh __P((double));
extern double __ieee754_hypot __P((double,double));
extern double __ieee754_j0 __P((double));
extern double __ieee754_j1 __P((double));
extern double __ieee754_y0 __P((double));
extern double __ieee754_y1 __P((double));
extern double __ieee754_jn __P((int,double));
extern double __ieee754_yn __P((int,double));
extern double __ieee754_remainder __P((double,double));
extern int32_t __ieee754_rem_pio2 __P((double,double*));

/* fdlibm kernel function */
extern double __kernel_sin __P((double,double,int));
extern double __kernel_cos __P((double,double));
extern double __kernel_tan __P((double,double,int));
extern double __kernel_log1p __P((double));
extern double __kernel_sinpi __P((double));
extern double __kernel_cospi __P((double));
extern int    __kernel_rem_pio2 __P((double*,double*,int,int,int));


/* ieee style elementary float functions */
extern float __ieee754_sqrtf __P((float));
extern float __ieee754_acosf __P((float));
extern float __ieee754_acoshf __P((float));
extern float __ieee754_logf __P((float));
extern float __ieee754_atanhf __P((float));
extern float __ieee754_asinf __P((float));
extern float __ieee754_atan2f __P((float,float));
extern float __ieee754_expf __P((float));
extern float __ieee754_coshf __P((float));
extern float __ieee754_fmodf __P((float,float));
extern float __ieee754_powf __P((float,float));
extern float __ieee754_lgammaf_r __P((float,int *));
extern float __ieee754_lgammaf __P((float));
extern float __ieee754_log10f __P((float));
extern float __ieee754_log2f __P((float));
extern float __ieee754_sinhf __P((float));
extern float __ieee754_hypotf __P((float,float));
extern float __ieee754_remainderf __P((float,float));
extern int32_t   __ieee754_rem_pio2f __P((float,double*));

/* float versions of fdlibm kernel functions, computed in double */
extern float __kernel_sindf __P((double));
extern float __kernel_cosdf __P((double));
extern float __kernel_tandf __P((double,int));
extern float __kernel_log1pf __P((float));

/* long double kernels, one for each format (jetos/libs/libm/ld80, ld128) */
extern long double __kernel_sinl __P((long double,long double,int));
extern long double __kernel_cosl __P((long double,long double));
extern long double __kernel_tanl __P((long double,long double,int));
extern int __ieee754_rem_pio2l __P((long double,long double*));

/*
 * The tables and the polynomials of the long double inverse trigonometric
 * functions, one for each format (jetos/libs/libm/ld80/invtrig.c, ld128).
 */
extern const long double _ItL_atanhi[];
extern const long double _ItL_atanlo[];
extern const long double _ItL_pi_lo;
extern long double _ItL_P __P((long double));
extern long double _ItL_Q __P((long double));
extern long double _ItL_T_even __P((long double));
extern long double _ItL_T_odd __P((long double));

/*
 * The kernels of the long double hyperbolic functions: __k_expl() for each
 * format (jetos/libs/libm/ld80/expl.c, ld128), __k_hexpl() and __hexpl()
 * shared (jetos/libs/libm/k_hexpl.c).
 */
extern void __k_expl __P((long double, long double *, long double *, int *));
extern void __k_hexpl __P((long double, long double *, long double *));
extern long double __hexpl __P((long double));

/*
 * The logarithm of the magnitude of the long double gamma function, one for
 * each format (jetos/libs/libm/ld80/lgammal_r.c, ld128), for lgammal().
 */
extern long double __ieee754_lgammal_r __P((long double,int *));

/*
 * The sine and the cosine of pi times x for a magnitude of x less than 1/4,
 * for the long double of x86_64 (jetos/libs/libm/ld80/k_sinpil.c, k_cospil.c),
 * for tgammal().
 */
extern long double __kernel_sinpil __P((long double));
extern long double __kernel_cospil __P((long double));

/*
 * The natural logarithm in extra precision of the long double of arm64
 * (jetos/libs/libm/ld128/logl.c), for tgammal() of
 * jetos/libs/libm/ld128/tgammal.c.
 */
extern void __k_logl __P((long double,logl_ld_t *));
/** @endprototypes */

#ifndef _USE_WRITE
#ifdef POK_NEEDS_LIBC_STDIO
#include <libc/stdio.h>

/**
 * @macroname WRITE2
 *
 * @description
 * Writes a message of libm to the console: with printf(), which ignores its
 * length (POK_NEEDS_LIBC_STDIO, without _USE_WRITE).
 *
 * @params_macro
 * @row{u, @d{The message.}}
 * @row{v, @d{Its length.}}
 * @endtable
 */
#define	WRITE2(u,v)	printf (u)
#else

/**
 * @macroname WRITE2
 *
 * @description
 * Writes a message of libm: does nothing (without POK_NEEDS_LIBC_STDIO and
 * _USE_WRITE).
 *
 * @params_macro
 * @row{u, @d{The message.}}
 * @row{v, @d{Its length.}}
 * @endtable
 */
#define	WRITE2(u,v)
#endif /* POK_NEEDS_STDIO */
#else	/* !defined(_USE_WRITE) */
#include <unistd.h>			/* write */
/**
 * @macroname WRITE2
 *
 * @description
 * Writes a message of libm to the standard error output with write()
 * (_USE_WRITE).
 *
 * @params_macro
 * @row{u, @d{The message.}}
 * @row{v, @d{Its length.}}
 * @endtable
 */
#define	WRITE2(u,v)	write(2, u, v)
#undef fflush
#endif	/* !defined(_USE_WRITE) */

#endif /* _MATH_PRIVATE_H_ */
