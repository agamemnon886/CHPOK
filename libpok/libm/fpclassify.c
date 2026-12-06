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
 * Created by julien on Sat Jan 31 15:49:24 2009 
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

/**
 * @file
 * @p{__fpclassifyf()} and @p{__fpclassifyd()} of libpok's math library (fdlibm,
 * from Sun Microsystems).
 */

#include <math.h>
#include <types.h>
#include "math_private.h"

/**
 * @funcname __fpclassifyf
 *
 * @description
 * Returns the class of a float: FP_NAN, FP_INFINITE, FP_ZERO, FP_SUBNORMAL or
 * FP_NORMAL.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The class.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{w, uint32_t, The bits of x}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p w and @p x.
 * 2. If @p w is equal to @p{0x00000000} or @p w is equal to @p{0x80000000}:
 *    1. Return @p{FP_ZERO}.
 * 3. Otherwise, if (@p w is greater than or equal to @p{0x00800000} and @p w is
 *    less than or equal to @p{0x7f7fffff}) or (@p w is greater than or equal to
 *    @p{0x80800000} and @p w is less than or equal to @p{0xff7fffff}):
 *    1. Return @p{FP_NORMAL}.
 * 4. Otherwise, if (@p w is greater than or equal to @p{0x00000001} and @p w is
 *    less than or equal to @p{0x007fffff}) or (@p w is greater than or equal to
 *    @p{0x80000001} and @p w is less than or equal to @p{0x807fffff}):
 *    1. Return @p{FP_SUBNORMAL}.
 * 5. Otherwise, if @p w is equal to @p{0x7f800000} or @p w is equal to
 *    @p{0xff800000}:
 *    1. Return @p{FP_INFINITE}.
 * 6. Otherwise:
 *    1. Return @p{FP_NAN}.
 *
 * @calls
 * None.
 */
int
__fpclassifyf (float x)
{
  uint32_t w;

  GET_FLOAT_WORD(w,x);
  
  if (w == 0x00000000 || w == 0x80000000)
    return FP_ZERO;
  else if ((w >= 0x00800000 && w <= 0x7f7fffff) ||
           (w >= 0x80800000 && w <= 0xff7fffff))
    return FP_NORMAL;
  else if ((w >= 0x00000001 && w <= 0x007fffff) ||
           (w >= 0x80000001 && w <= 0x807fffff))
    return FP_SUBNORMAL;
  else if (w == 0x7f800000 || w == 0xff800000)
    return FP_INFINITE;
  else
    return FP_NAN;
}

/**
 * @funcname __fpclassifyd
 *
 * @description
 * Returns the class of a double: FP_NAN, FP_INFINITE, FP_ZERO, FP_SUBNORMAL or
 * FP_NORMAL.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The class.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{lsw, uint32_t, The low word of x}
 * @row{msw, uint32_t, The high word of x}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p msw, @p lsw and
 *    @p x.
 * 2. If (@p msw is equal to @p{0x00000000} and @p lsw is equal to
 *    @p{0x00000000}) or (@p msw is equal to @p{0x80000000} and @p lsw is equal
 *    to @p{0x00000000}):
 *    1. Return @p{FP_ZERO}.
 * 3. Otherwise, if (@p msw is greater than or equal to @p{0x00100000} and
 *    @p msw is less than or equal to @p{0x7fefffff}) or (@p msw is greater than
 *    or equal to @p{0x80100000} and @p msw is less than or equal to
 *    @p{0xffefffff}):
 *    1. Return @p{FP_NORMAL}.
 * 4. Otherwise, if @p msw is less than or equal to @p{0x000fffff} or (@p msw is
 *    greater than or equal to @p{0x80000000} and @p msw is less than or equal
 *    to @p{0x800fffff}):
 *    1. Return @p{FP_SUBNORMAL}.
 * 5. Otherwise, if (@p msw is equal to @p{0x7ff00000} and @p lsw is equal to
 *    @p{0x00000000}) or (@p msw is equal to @p{0xfff00000} and @p lsw is equal
 *    to @p{0x00000000}):
 *    1. Return @p{FP_INFINITE}.
 * 6. Otherwise:
 *    1. Return @p{FP_NAN}.
 *
 * @calls
 * None.
 */
int
__fpclassifyd (double x)
{
  uint32_t msw, lsw;

  EXTRACT_WORDS(msw,lsw,x);

  if ((msw == 0x00000000 && lsw == 0x00000000) ||
      (msw == 0x80000000 && lsw == 0x00000000))
    return FP_ZERO;
  else if ((msw >= 0x00100000 && msw <= 0x7fefffff) ||
           (msw >= 0x80100000 && msw <= 0xffefffff))
    return FP_NORMAL;
  /*
  else if ((msw >= 0x00000000 && msw <= 0x000fffff) ||
bugfix : msw is an uint32_t (unsigned) value, always positive
  */
  else if ((msw <= 0x000fffff) ||
           (msw >= 0x80000000 && msw <= 0x800fffff))
    /* zero is already handled above */
    return FP_SUBNORMAL;
  else if ((msw == 0x7ff00000 && lsw == 0x00000000) ||
           (msw == 0xfff00000 && lsw == 0x00000000))
    return FP_INFINITE;
  else
    return FP_NAN;
}
