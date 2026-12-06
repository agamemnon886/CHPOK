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
 * Modified by Kirill Brazhnikov, 2026-11-13: the macros are moved to
 * libpok/libm/math_private.h; POK_ERRNO_HUGE_VAL is always the local variable
 * inf of __kernel_standard() (nothing else defines it).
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

/* @(#)k_standard.c 5.1 93/09/24 */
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
 * @p{__kernel_standard()} of libpok's math library (fdlibm, from Sun
 * Microsystems).
 */

#include <math.h>
#include "math_private.h"
#include <errno.h>

static const double zero = 0.0;	/* used as const */

/*
 * Standard conformance (non-IEEE) on exception cases.
 * Mapping:
 *	1 -- acos(|x|>1)
 *	2 -- asin(|x|>1)
 *	3 -- atan2(+-0,+-0)
 *	4 -- hypot overflow
 *	5 -- cosh overflow
 *	6 -- exp overflow
 *	7 -- exp underflow
 *	8 -- y0(0)
 *	9 -- y0(-ve)
 *	10-- y1(0)
 *	11-- y1(-ve)
 *	12-- yn(0)
 *	13-- yn(-ve)
 *	14-- lgamma(finite) overflow
 *	15-- lgamma(-integer)
 *	16-- log(0)
 *	17-- log(x<0)
 *	18-- log10(0)
 *	19-- log10(x<0)
 *	20-- pow(0.0,0.0)
 *	21-- pow(x,y) overflow
 *	22-- pow(x,y) underflow
 *	23-- pow(0,negative)
 *	24-- pow(neg,non-integral)
 *	25-- sinh(finite) overflow
 *	26-- sqrt(negative)
 *      27-- fmod(x,0)
 *      28-- remainder(x,0)
 *	29-- acosh(x<1)
 *	30-- atanh(|x|>1)
 *	31-- atanh(|x|=1)
 *	32-- scalb overflow
 *	33-- scalb underflow
 *	34-- j0(|x|>X_TLOSS)
 *	35-- y0(x>X_TLOSS)
 *	36-- j1(|x|>X_TLOSS)
 *	37-- y1(x>X_TLOSS)
 *	38-- jn(|x|>X_TLOSS, n)
 *	39-- yn(x>X_TLOSS, n)
 *	40-- gamma(finite) overflow
 *	41-- gamma(-integer)
 *	42-- pow(NaN,0.0)
 *	48-- log2(0)
 *	49-- log2(x<0)
 */


/**
 * @funcname __kernel_standard
 *
 * @description
 * Handles an error of a wrapper as the selected standard (SVID, X/OPEN, POSIX
 * or IEEE) requires: the result and errno for the error type.
 *
 * @params
 * @table
 * @row{x, double, [in] The first argument of the wrapper.}
 * @row{y, double, [in] The second argument of the wrapper.}
 * @row{type, int, [in] The error type (the number of the wrapper's error).}
 * @endtable
 *
 * @return The result for the error.
 *
 * @globals
 * @table
 * @row{errno, uint32_t, The error number of the C library}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{exc, struct exception, A temporary of the computation}
 * @row{inf, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p inf to @p{0.0}.
 * 2. Use the macro @p SET_HIGH_WORD() with the arguments @p inf and
 *    @p{0x7ff00000}.
 * 3. Set @p exc.arg1 to @p x.
 * 4. Set @p exc.arg2 to @p y.
 * 5. Depending on @p{type}:
 *    1. Case @p 1 or @p 101:
 *       1. Set @p exc.type to @p{DOMAIN}.
 *       2. Set @p exc.name to @p{"acos"} if @p type is less than @p 100,
 *          otherwise @p{"acosf"}.
 *       3. Set @p exc.retval to @p zero.
 *       4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *          1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       5. Otherwise, if @p{matherr(&exc)} is false:
 *          1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *             1. Use the macro @p WRITE2() with the arguments
 *                @p{"acos: DOMAIN error\n"} and @p 19.
 *          2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       6. Leave the switch.
 *    2. Case @p 2 or @p 102:
 *       1. Set @p exc.type to @p{DOMAIN}.
 *       2. Set @p exc.name to @p{"asin"} if @p type is less than @p 100,
 *          otherwise @p{"asinf"}.
 *       3. Set @p exc.retval to @p zero.
 *       4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *          1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       5. Otherwise, if @p{matherr(&exc)} is false:
 *          1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *             1. Use the macro @p WRITE2() with the arguments
 *                @p{"asin: DOMAIN error\n"} and @p 19.
 *          2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       6. Leave the switch.
 *    3. Case @p 3 or @p 103:
 *       1. Set @p exc.arg1 to @p y.
 *       2. Set @p exc.arg2 to @p x.
 *       3. Set @p exc.type to @p{DOMAIN}.
 *       4. Set @p exc.name to @p{"atan2"} if @p type is less than @p 100,
 *          otherwise @p{"atan2f"}.
 *       5. Set @p exc.retval to @p zero.
 *       6. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *          1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       7. Otherwise, if @p{matherr(&exc)} is false:
 *          1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *             1. Use the macro @p WRITE2() with the arguments
 *                @p{"atan2: DOMAIN error\n"} and @p 20.
 *          2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       8. Leave the switch.
 *    4. Case @p 4 or @p 104:
 *       1. Set @p exc.type to @p{OVERFLOW}.
 *       2. Set @p exc.name to @p{"hypot"} if @p type is less than @p 100,
 *          otherwise @p{"hypotf"}.
 *       3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *          1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *       4. Otherwise:
 *          1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *       5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *          1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *       6. Otherwise, if @p{matherr(&exc)} is false:
 *          1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *       7. Leave the switch.
 *    5. Case @p 5 or @p 105:
 *       1. Set @p exc.type to @p{OVERFLOW}.
 *       2. Set @p exc.name to @p{"cosh"} if @p type is less than @p 100,
 *          otherwise @p{"coshf"}.
 *       3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *          1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *       4. Otherwise:
 *          1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *       5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *          1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *       6. Otherwise, if @p{matherr(&exc)} is false:
 *          1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *       7. Leave the switch.
 *    6. Case @p 6 or @p 106:
 *       1. Set @p exc.type to @p{OVERFLOW}.
 *       2. Set @p exc.name to @p{"exp"} if @p type is less than @p 100,
 *          otherwise @p{"expf"}.
 *       3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *          1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *       4. Otherwise:
 *          1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *       5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *          1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *       6. Otherwise, if @p{matherr(&exc)} is false:
 *          1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *       7. Leave the switch.
 *    7. Case @p 7 or @p 107:
 *       1. Set @p exc.type to @p{UNDERFLOW}.
 *       2. Set @p exc.name to @p{"exp"} if @p type is less than @p 100,
 *          otherwise @p{"expf"}.
 *       3. Set @p exc.retval to @p zero.
 *       4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *          1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *       5. Otherwise, if @p{matherr(&exc)} is false:
 *          1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *       6. Leave the switch.
 *    8. Case @p 8 or @p 108:
 *       1. Set @p exc.type to @p{DOMAIN}.
 *       2. Set @p exc.name to @p{"y0"} if @p type is less than @p 100,
 *          otherwise @p{"y0f"}.
 *       3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *          1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *       4. Otherwise:
 *          1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *       5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *          1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       6. Otherwise, if @p{matherr(&exc)} is false:
 *          1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *             1. Use the macro @p WRITE2() with the arguments
 *                @p{"y0: DOMAIN error\n"} and @p 17.
 *          2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       7. Leave the switch.
 *    9. Case @p 9 or @p 109:
 *       1. Set @p exc.type to @p{DOMAIN}.
 *       2. Set @p exc.name to @p{"y0"} if @p type is less than @p 100,
 *          otherwise @p{"y0f"}.
 *       3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *          1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *       4. Otherwise:
 *          1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *       5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *          1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       6. Otherwise, if @p{matherr(&exc)} is false:
 *          1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *             1. Use the macro @p WRITE2() with the arguments
 *                @p{"y0: DOMAIN error\n"} and @p 17.
 *          2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *       7. Leave the switch.
 *    10. Case @p 10 or @p 110:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"y1"} if @p type is less than @p 100,
 *           otherwise @p{"y1f"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"y1: DOMAIN error\n"} and @p 17.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    11. Case @p 11 or @p 111:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"y1"} if @p type is less than @p 100,
 *           otherwise @p{"y1f"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"y1: DOMAIN error\n"} and @p 17.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    12. Case @p 12 or @p 112:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"yn"} if @p type is less than @p 100,
 *           otherwise @p{"ynf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"yn: DOMAIN error\n"} and @p 17.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    13. Case @p 13 or @p 113:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"yn"} if @p type is less than @p 100,
 *           otherwise @p{"ynf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"yn: DOMAIN error\n"} and @p 17.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    14. Case @p 14 or @p 114:
 *        1. Set @p exc.type to @p{OVERFLOW}.
 *        2. Set @p exc.name to @p{"lgamma"} if @p type is less than @p 100,
 *           otherwise @p{"lgammaf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        7. Leave the switch.
 *    15. Case @p 15 or @p 115:
 *        1. Set @p exc.type to @p{SING}.
 *        2. Set @p exc.name to @p{"lgamma"} if @p type is less than @p 100,
 *           otherwise @p{"lgammaf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"lgamma: SING error\n"} and @p 19.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    16. Case @p 16 or @p 116:
 *        1. Set @p exc.type to @p{SING}.
 *        2. Set @p exc.name to @p{"log"} if @p type is less than @p 100,
 *           otherwise @p{"logf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"log: SING error\n"} and @p 16.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    17. Case @p 17 or @p 117:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"log"} if @p type is less than @p 100,
 *           otherwise @p{"logf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"log: DOMAIN error\n"} and @p 18.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    18. Case @p 18 or @p 118:
 *        1. Set @p exc.type to @p{SING}.
 *        2. Set @p exc.name to @p{"log10"} if @p type is less than @p 100,
 *           otherwise @p{"log10f"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"log10: SING error\n"} and @p 18.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    19. Case @p 19 or @p 119:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"log10"} if @p type is less than @p 100,
 *           otherwise @p{"log10f"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"log10: DOMAIN error\n"} and @p 20.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    20. Case @p 20 or @p 120:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"pow"} if @p type is less than @p 100,
 *           otherwise @p{"powf"}.
 *        3. Set @p exc.retval to @p zero.
 *        4. If @p{_LIB_VERSION} is not equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{1.0}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. Use the macro @p WRITE2() with the arguments
 *              @p{"pow(0,0): DOMAIN error\n"} and @p 23.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Leave the switch.
 *    21. Case @p 21 or @p 121:
 *        1. Set @p exc.type to @p{OVERFLOW}.
 *        2. Set @p exc.name to @p{"pow"} if @p type is less than @p 100,
 *           otherwise @p{"powf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *           2. Multiply @p y by @p{0.5}.
 *           3. If @p x is less than @p zero and @p{rint(y)} is not equal to
 *              @p{y}:
 *              1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *           2. Multiply @p y by @p{0.5}.
 *           3. If @p x is less than @p zero and @p{rint(y)} is not equal to
 *              @p{y}:
 *              1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        7. Leave the switch.
 *    22. Case @p 22 or @p 122:
 *        1. Set @p exc.type to @p{UNDERFLOW}.
 *        2. Set @p exc.name to @p{"pow"} if @p type is less than @p 100,
 *           otherwise @p{"powf"}.
 *        3. Set @p exc.retval to @p zero.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Leave the switch.
 *    23. Case @p 23 or @p 123:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"pow"} if @p type is less than @p 100,
 *           otherwise @p{"powf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p zero.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"pow(0,neg): DOMAIN error\n"} and @p 25.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    24. Case @p 24 or @p 124:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"pow"} if @p type is less than @p 100,
 *           otherwise @p{"powf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p zero.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{zero/zero}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"neg**non-integral: DOMAIN error\n"} and @p 32.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    25. Case @p 25 or @p 125:
 *        1. Set @p exc.type to @p{OVERFLOW}.
 *        2. Set @p exc.name to @p{"sinh"} if @p type is less than @p 100,
 *           otherwise @p{"sinhf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to
 *              @p{( (x>zero) ? POK_ERRNO_HUGE_VAL : -POK_ERRNO_HUGE_VAL)}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to
 *              @p{( (x>zero) ? POK_ERRNO_HUGE_VAL : -POK_ERRNO_HUGE_VAL)}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        7. Leave the switch.
 *    26. Case @p 26 or @p 126:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"sqrt"} if @p type is less than @p 100,
 *           otherwise @p{"sqrtf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p zero.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{zero/zero}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"sqrt: DOMAIN error\n"} and @p 19.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    27. Case @p 27 or @p 127:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"fmod"} if @p type is less than @p 100,
 *           otherwise @p{"fmodf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p x.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{zero/zero}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"fmod: DOMAIN error\n"} and @p 20.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    28. Case @p 28 or @p 128:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"remainder"} if @p type is less than @p 100,
 *           otherwise @p{"remainderf"}.
 *        3. Set @p exc.retval to @p{zero/zero}.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"remainder: DOMAIN error\n"} and @p 24.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Leave the switch.
 *    29. Case @p 29 or @p 129:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"acosh"} if @p type is less than @p 100,
 *           otherwise @p{"acoshf"}.
 *        3. Set @p exc.retval to @p{zero/zero}.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"acosh: DOMAIN error\n"} and @p 20.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Leave the switch.
 *    30. Case @p 30 or @p 130:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"atanh"} if @p type is less than @p 100,
 *           otherwise @p{"atanhf"}.
 *        3. Set @p exc.retval to @p{zero/zero}.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"atanh: DOMAIN error\n"} and @p 20.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Leave the switch.
 *    31. Case @p 31 or @p 131:
 *        1. Set @p exc.type to @p{SING}.
 *        2. Set @p exc.name to @p{"atanh"} if @p type is less than @p 100,
 *           otherwise @p{"atanhf"}.
 *        3. Set @p exc.retval to @p{x/zero}.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"atanh: SING error\n"} and @p 18.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Leave the switch.
 *    32. Case @p 32 or @p 132:
 *        1. Set @p exc.type to @p{OVERFLOW}.
 *        2. Set @p exc.name to @p{"scalb"} if @p type is less than @p 100,
 *           otherwise @p{"scalbf"}.
 *        3. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL} if @p x is greater than
 *           @p zero, otherwise @p{-POK_ERRNO_HUGE_VAL}.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Leave the switch.
 *    33. Case @p 33 or @p 133:
 *        1. Set @p exc.type to @p{UNDERFLOW}.
 *        2. Set @p exc.name to @p{"scalb"} if @p type is less than @p 100,
 *           otherwise @p{"scalbf"}.
 *        3. Call @p copysign() with the arguments @p zero and @p x, and store
 *           the result in @p exc.retval.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Leave the switch.
 *    34. Case @p 34 or @p 134:
 *        1. Set @p exc.type to @p{TLOSS}.
 *        2. Set @p exc.name to @p{"j0"} if @p type is less than @p 100,
 *           otherwise @p{"j0f"}.
 *        3. Set @p exc.retval to @p zero.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments @p exc.name and
 *                 @p 2.
 *              2. Use the macro @p WRITE2() with the arguments
 *                 @p{": TLOSS error\n"} and @p 14.
 *           2. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Leave the switch.
 *    35. Case @p 35 or @p 135:
 *        1. Set @p exc.type to @p{TLOSS}.
 *        2. Set @p exc.name to @p{"y0"} if @p type is less than @p 100,
 *           otherwise @p{"y0f"}.
 *        3. Set @p exc.retval to @p zero.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments @p exc.name and
 *                 @p 2.
 *              2. Use the macro @p WRITE2() with the arguments
 *                 @p{": TLOSS error\n"} and @p 14.
 *           2. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Leave the switch.
 *    36. Case @p 36 or @p 136:
 *        1. Set @p exc.type to @p{TLOSS}.
 *        2. Set @p exc.name to @p{"j1"} if @p type is less than @p 100,
 *           otherwise @p{"j1f"}.
 *        3. Set @p exc.retval to @p zero.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments @p exc.name and
 *                 @p 2.
 *              2. Use the macro @p WRITE2() with the arguments
 *                 @p{": TLOSS error\n"} and @p 14.
 *           2. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Leave the switch.
 *    37. Case @p 37 or @p 137:
 *        1. Set @p exc.type to @p{TLOSS}.
 *        2. Set @p exc.name to @p{"y1"} if @p type is less than @p 100,
 *           otherwise @p{"y1f"}.
 *        3. Set @p exc.retval to @p zero.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments @p exc.name and
 *                 @p 2.
 *              2. Use the macro @p WRITE2() with the arguments
 *                 @p{": TLOSS error\n"} and @p 14.
 *           2. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Leave the switch.
 *    38. Case @p 38 or @p 138:
 *        1. Set @p exc.type to @p{TLOSS}.
 *        2. Set @p exc.name to @p{"jn"} if @p type is less than @p 100,
 *           otherwise @p{"jnf"}.
 *        3. Set @p exc.retval to @p zero.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments @p exc.name and
 *                 @p 2.
 *              2. Use the macro @p WRITE2() with the arguments
 *                 @p{": TLOSS error\n"} and @p 14.
 *           2. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Leave the switch.
 *    39. Case @p 39 or @p 139:
 *        1. Set @p exc.type to @p{TLOSS}.
 *        2. Set @p exc.name to @p{"yn"} if @p type is less than @p 100,
 *           otherwise @p{"ynf"}.
 *        3. Set @p exc.retval to @p zero.
 *        4. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments @p exc.name and
 *                 @p 2.
 *              2. Use the macro @p WRITE2() with the arguments
 *                 @p{": TLOSS error\n"} and @p 14.
 *           2. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Leave the switch.
 *    40. Case @p 40 or @p 140:
 *        1. Set @p exc.type to @p{OVERFLOW}.
 *        2. Set @p exc.name to @p{"gamma"} if @p type is less than @p 100,
 *           otherwise @p{"gammaf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        7. Leave the switch.
 *    41. Case @p 41 or @p 141:
 *        1. Set @p exc.type to @p{SING}.
 *        2. Set @p exc.name to @p{"gamma"} if @p type is less than @p 100,
 *           otherwise @p{"gammaf"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"gamma: SING error\n"} and @p 18.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    42. Case @p 42 or @p 142:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"pow"} if @p type is less than @p 100,
 *           otherwise @p{"powf"}.
 *        3. Set @p exc.retval to @p x.
 *        4. If @p{_LIB_VERSION} is equal to @p{_IEEE_} or @p{_LIB_VERSION} is
 *           equal to @p{_POSIX_}:
 *           1. Set @p exc.retval to @p{1.0}.
 *        5. Otherwise, if @p{matherr(&exc)} is false:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Leave the switch.
 *    43. Case @p 48 or @p 148:
 *        1. Set @p exc.type to @p{SING}.
 *        2. Set @p exc.name to @p{"log2"} if @p type is less than @p 100,
 *           otherwise @p{"log2f"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_ERANGE}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"log2: SING error\n"} and @p 18.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    44. Case @p 49 or @p 149:
 *        1. Set @p exc.type to @p{DOMAIN}.
 *        2. Set @p exc.name to @p{"log2"} if @p type is less than @p 100,
 *           otherwise @p{"log2f"}.
 *        3. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        4. Otherwise:
 *           1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        5. If @p{_LIB_VERSION} is equal to @p{_POSIX_}:
 *           1. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        6. Otherwise, if @p{matherr(&exc)} is false:
 *           1. If @p{_LIB_VERSION} is equal to @p{_SVID_}:
 *              1. Use the macro @p WRITE2() with the arguments
 *                 @p{"log2: DOMAIN error\n"} and @p 20.
 *           2. Set @p errno to @p{POK_ERRNO_EDOM}.
 *        7. Leave the switch.
 *    45. Otherwise (default):
 *        1. Set @p exc.retval to @p{-POK_ERRNO_HUGE_VAL}.
 *        2. Leave the switch.
 * 6. Return @p exc.retval.
 *
 * @calls
 * - matherr()
 * - printf()
 * - rint()
 * - copysign()
 */
double
__kernel_standard(double x, double y, int type)
{
	struct exception exc;
	double inf = 0.0;

	SET_HIGH_WORD(inf,0x7ff00000);	/* set inf to infinite */

#ifdef _USE_WRITE
	(void) fflush(stdout);
#endif
	exc.arg1 = x;
	exc.arg2 = y;
	switch(type) {
	    case 1:
	    case 101:
		/* acos(|x|>1) */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "acos" : "acosf";
		exc.retval = zero;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if(_LIB_VERSION == _SVID_) {
		    WRITE2("acos: DOMAIN error\n", 19);
		  }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 2:
	    case 102:
		/* asin(|x|>1) */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "asin" : "asinf";
		exc.retval = zero;
		if(_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if(_LIB_VERSION == _SVID_) {
		    	WRITE2("asin: DOMAIN error\n", 19);
		  }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 3:
	    case 103:
		/* atan2(+-0,+-0) */
		exc.arg1 = y;
		exc.arg2 = x;
		exc.type = DOMAIN;
		exc.name = type < 100 ? "atan2" : "atan2f";
		exc.retval = zero;
		if(_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if(_LIB_VERSION == _SVID_) {
			WRITE2("atan2: DOMAIN error\n", 20);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 4:
	    case 104:
		/* hypot(finite,finite) overflow */
		exc.type = OVERFLOW;
		exc.name = type < 100 ? "hypot" : "hypotf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 5:
	    case 105:
		/* cosh(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = type < 100 ? "cosh" : "coshf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 6:
	    case 106:
		/* exp(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = type < 100 ? "exp" : "expf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 7:
	    case 107:
		/* exp(finite) underflow */
		exc.type = UNDERFLOW;
		exc.name = type < 100 ? "exp" : "expf";
		exc.retval = zero;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 8:
	    case 108:
		/* y0(0) = -inf */
		exc.type = DOMAIN;	/* should be SING for IEEE */
		exc.name = type < 100 ? "y0" : "y0f";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("y0: DOMAIN error\n", 17);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 9:
	    case 109:
		/* y0(x<0) = NaN */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "y0" : "y0f";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("y0: DOMAIN error\n", 17);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 10:
	    case 110:
		/* y1(0) = -inf */
		exc.type = DOMAIN;	/* should be SING for IEEE */
		exc.name = type < 100 ? "y1" : "y1f";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("y1: DOMAIN error\n", 17);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 11:
	    case 111:
		/* y1(x<0) = NaN */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "y1" : "y1f";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("y1: DOMAIN error\n", 17);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 12:
	    case 112:
		/* yn(n,0) = -inf */
		exc.type = DOMAIN;	/* should be SING for IEEE */
		exc.name = type < 100 ? "yn" : "ynf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("yn: DOMAIN error\n", 17);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 13:
	    case 113:
		/* yn(x<0) = NaN */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "yn" : "ynf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("yn: DOMAIN error\n", 17);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 14:
	    case 114:
		/* lgamma(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = type < 100 ? "lgamma" : "lgammaf";
                if (_LIB_VERSION == _SVID_)
		            exc.retval = POK_ERRNO_HUGE_VAL;
                else
                  exc.retval = POK_ERRNO_HUGE_VAL;
                if (_LIB_VERSION == _POSIX_)
			errno = POK_ERRNO_ERANGE;
                else if (!matherr(&exc)) {
                        errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 15:
	    case 115:
		/* lgamma(-integer) or lgamma(0) */
		exc.type = SING;
		exc.name = type < 100 ? "lgamma" : "lgammaf";
                if (_LIB_VERSION == _SVID_)
		            exc.retval = POK_ERRNO_HUGE_VAL;
                else
                  exc.retval = POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("lgamma: SING error\n", 19);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 16:
	    case 116:
		/* log(0) */
		exc.type = SING;
		exc.name = type < 100 ? "log" : "logf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("log: SING error\n", 16);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 17:
	    case 117:
		/* log(x<0) */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "log" : "logf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("log: DOMAIN error\n", 18);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 18:
	    case 118:
		/* log10(0) */
		exc.type = SING;
		exc.name = type < 100 ? "log10" : "log10f";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("log10: SING error\n", 18);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 19:
	    case 119:
		/* log10(x<0) */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "log10" : "log10f";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("log10: DOMAIN error\n", 20);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 20:
	    case 120:
		/* pow(0.0,0.0) */
		/* error only if _LIB_VERSION == _SVID_ */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "pow" : "powf";
		exc.retval = zero;
		if (_LIB_VERSION != _SVID_) exc.retval = 1.0;
		else if (!matherr(&exc)) {
			WRITE2("pow(0,0): DOMAIN error\n", 23);
			errno = POK_ERRNO_EDOM;
		}
		break;
	    case 21:
	    case 121:
		/* pow(x,y) overflow */
		exc.type = OVERFLOW;
		exc.name = type < 100 ? "pow" : "powf";
		if (_LIB_VERSION == _SVID_) {
		  exc.retval = POK_ERRNO_HUGE_VAL;
		  y *= 0.5;
		  if(x<zero&&rint(y)!=y) exc.retval = -POK_ERRNO_HUGE_VAL;
		} else {
		  exc.retval = POK_ERRNO_HUGE_VAL;
		  y *= 0.5;
		  if(x<zero&&rint(y)!=y) exc.retval = -POK_ERRNO_HUGE_VAL;
		}
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 22:
	    case 122:
		/* pow(x,y) underflow */
		exc.type = UNDERFLOW;
		exc.name = type < 100 ? "pow" : "powf";
		exc.retval =  zero;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 23:
	    case 123:
		/* 0**neg */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "pow" : "powf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = zero;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("pow(0,neg): DOMAIN error\n", 25);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 24:
	    case 124:
		/* neg**non-integral */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "pow" : "powf";
		if (_LIB_VERSION == _SVID_)
		    exc.retval = zero;
		else
		    exc.retval = zero/zero;	/* X/Open allow NaN */
		if (_LIB_VERSION == _POSIX_)
		   errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("neg**non-integral: DOMAIN error\n", 32);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 25:
	    case 125:
		/* sinh(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = type < 100 ? "sinh" : "sinhf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = ( (x>zero) ? POK_ERRNO_HUGE_VAL : -POK_ERRNO_HUGE_VAL);
		else
		  exc.retval = ( (x>zero) ? POK_ERRNO_HUGE_VAL : -POK_ERRNO_HUGE_VAL);
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 26:
	    case 126:
		/* sqrt(x<0) */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "sqrt" : "sqrtf";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = zero;
		else
		  exc.retval = zero/zero;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("sqrt: DOMAIN error\n", 19);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
            case 27:
	    case 127:
                /* fmod(x,0) */
                exc.type = DOMAIN;
                exc.name = type < 100 ? "fmod" : "fmodf";
                if (_LIB_VERSION == _SVID_)
                    exc.retval = x;
		else
		    exc.retval = zero/zero;
                if (_LIB_VERSION == _POSIX_)
                  errno = POK_ERRNO_EDOM;
                else if (!matherr(&exc)) {
                  if (_LIB_VERSION == _SVID_) {
                    WRITE2("fmod:  DOMAIN error\n", 20);
                  }
                  errno = POK_ERRNO_EDOM;
                }
                break;
            case 28:
	    case 128:
                /* remainder(x,0) */
                exc.type = DOMAIN;
                exc.name = type < 100 ? "remainder" : "remainderf";
                exc.retval = zero/zero;
                if (_LIB_VERSION == _POSIX_)
                  errno = POK_ERRNO_EDOM;
                else if (!matherr(&exc)) {
                  if (_LIB_VERSION == _SVID_) {
                    WRITE2("remainder: DOMAIN error\n", 24);
                  }
                  errno = POK_ERRNO_EDOM;
                }
                break;
            case 29:
	    case 129:
                /* acosh(x<1) */
                exc.type = DOMAIN;
                exc.name = type < 100 ? "acosh" : "acoshf";
                exc.retval = zero/zero;
                if (_LIB_VERSION == _POSIX_)
                  errno = POK_ERRNO_EDOM;
                else if (!matherr(&exc)) {
                  if (_LIB_VERSION == _SVID_) {
                    WRITE2("acosh: DOMAIN error\n", 20);
                  }
                  errno = POK_ERRNO_EDOM;
                }
                break;
            case 30:
	    case 130:
                /* atanh(|x|>1) */
                exc.type = DOMAIN;
                exc.name = type < 100 ? "atanh" : "atanhf";
                exc.retval = zero/zero;
                if (_LIB_VERSION == _POSIX_)
                  errno = POK_ERRNO_EDOM;
                else if (!matherr(&exc)) {
                  if (_LIB_VERSION == _SVID_) {
                    WRITE2("atanh: DOMAIN error\n", 20);
                  }
                  errno = POK_ERRNO_EDOM;
                }
                break;
            case 31:
	    case 131:
                /* atanh(|x|=1) */
                exc.type = SING;
                exc.name = type < 100 ? "atanh" : "atanhf";
		exc.retval = x/zero;	/* sign(x)*inf */
                if (_LIB_VERSION == _POSIX_)
                  errno = POK_ERRNO_EDOM;
                else if (!matherr(&exc)) {
                  if (_LIB_VERSION == _SVID_) {
                    WRITE2("atanh: SING error\n", 18);
                  }
                  errno = POK_ERRNO_EDOM;
                }
                break;
	    case 32:
	    case 132:
		/* scalb overflow; SVID also returns +-POK_ERRNO_HUGE_VAL */
		exc.type = OVERFLOW;
		exc.name = type < 100 ? "scalb" : "scalbf";
		exc.retval = x > zero ? POK_ERRNO_HUGE_VAL : -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 33:
	    case 133:
		/* scalb underflow */
		exc.type = UNDERFLOW;
		exc.name = type < 100 ? "scalb" : "scalbf";
		exc.retval = copysign(zero,x);
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_ERANGE;
		}
		break;
	    case 34:
	    case 134:
		/* j0(|x|>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = type < 100 ? "j0" : "j0f";
                exc.retval = zero;
                if (_LIB_VERSION == _POSIX_)
                        errno = POK_ERRNO_ERANGE;
                else if (!matherr(&exc)) {
                        if (_LIB_VERSION == _SVID_) {
                                WRITE2(exc.name, 2);
                                WRITE2(": TLOSS error\n", 14);
                        }
                        errno = POK_ERRNO_ERANGE;
                }
		break;
	    case 35:
	    case 135:
		/* y0(x>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = type < 100 ? "y0" : "y0f";
                exc.retval = zero;
                if (_LIB_VERSION == _POSIX_)
                        errno = POK_ERRNO_ERANGE;
                else if (!matherr(&exc)) {
                        if (_LIB_VERSION == _SVID_) {
                                WRITE2(exc.name, 2);
                                WRITE2(": TLOSS error\n", 14);
                        }
                        errno = POK_ERRNO_ERANGE;
                }
		break;
	    case 36:
	    case 136:
		/* j1(|x|>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = type < 100 ? "j1" : "j1f";
                exc.retval = zero;
                if (_LIB_VERSION == _POSIX_)
                        errno = POK_ERRNO_ERANGE;
                else if (!matherr(&exc)) {
                        if (_LIB_VERSION == _SVID_) {
                                WRITE2(exc.name, 2);
                                WRITE2(": TLOSS error\n", 14);
                        }
                        errno = POK_ERRNO_ERANGE;
                }
		break;
	    case 37:
	    case 137:
		/* y1(x>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = type < 100 ? "y1" : "y1f";
                exc.retval = zero;
                if (_LIB_VERSION == _POSIX_)
                        errno = POK_ERRNO_ERANGE;
                else if (!matherr(&exc)) {
                        if (_LIB_VERSION == _SVID_) {
                                WRITE2(exc.name, 2);
                                WRITE2(": TLOSS error\n", 14);
                        }
                        errno = POK_ERRNO_ERANGE;
                }
		break;
	    case 38:
	    case 138:
		/* jn(|x|>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = type < 100 ? "jn" : "jnf";
                exc.retval = zero;
                if (_LIB_VERSION == _POSIX_)
                        errno = POK_ERRNO_ERANGE;
                else if (!matherr(&exc)) {
                        if (_LIB_VERSION == _SVID_) {
                                WRITE2(exc.name, 2);
                                WRITE2(": TLOSS error\n", 14);
                        }
                        errno = POK_ERRNO_ERANGE;
                }
		break;
	    case 39:
	    case 139:
		/* yn(x>X_TLOSS) */
                exc.type = TLOSS;
                exc.name = type < 100 ? "yn" : "ynf";
                exc.retval = zero;
                if (_LIB_VERSION == _POSIX_)
                        errno = POK_ERRNO_ERANGE;
                else if (!matherr(&exc)) {
                        if (_LIB_VERSION == _SVID_) {
                                WRITE2(exc.name, 2);
                                WRITE2(": TLOSS error\n", 14);
                        }
                        errno = POK_ERRNO_ERANGE;
                }
		break;
	    case 40:
	    case 140:
		/* gamma(finite) overflow */
		exc.type = OVERFLOW;
		exc.name = type < 100 ? "gamma" : "gammaf";
                if (_LIB_VERSION == _SVID_)
		            exc.retval = POK_ERRNO_HUGE_VAL;
                else
                  exc.retval = POK_ERRNO_HUGE_VAL;
                if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
                else if (!matherr(&exc)) {
                  errno = POK_ERRNO_ERANGE;
                }
		break;
	    case 41:
	    case 141:
		/* gamma(-integer) or gamma(0) */
		exc.type = SING;
		exc.name = type < 100 ? "gamma" : "gammaf";
                if (_LIB_VERSION == _SVID_)
		            exc.retval = POK_ERRNO_HUGE_VAL;
                else
                  exc.retval = POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("gamma: SING error\n", 18);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 42:
	    case 142:
		/* pow(NaN,0.0) */
		/* error only if _LIB_VERSION == _SVID_ & _XOPEN_ */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "pow" : "powf";
		exc.retval = x;
		if (_LIB_VERSION == _IEEE_ ||
		    _LIB_VERSION == _POSIX_) exc.retval = 1.0;
		else if (!matherr(&exc)) {
			errno = POK_ERRNO_EDOM;
		}
		break;
	    case 48:
	    case 148:
		/* log2(0) */
		exc.type = SING;
		exc.name = type < 100 ? "log2" : "log2f";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_ERANGE;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("log2: SING error\n", 18);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;
	    case 49:
	    case 149:
		/* log2(x<0) */
		exc.type = DOMAIN;
		exc.name = type < 100 ? "log2" : "log2f";
		if (_LIB_VERSION == _SVID_)
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		else
		  exc.retval = -POK_ERRNO_HUGE_VAL;
		if (_LIB_VERSION == _POSIX_)
		  errno = POK_ERRNO_EDOM;
		else if (!matherr(&exc)) {
		  if (_LIB_VERSION == _SVID_) {
			WRITE2("log2: DOMAIN error\n", 20);
		      }
		  errno = POK_ERRNO_EDOM;
		}
		break;

       default:
		  exc.retval = -POK_ERRNO_HUGE_VAL;
        break;
        /*
         * Default case introduced for POK to avoid a warning
         */
	}
	return exc.retval;
}
