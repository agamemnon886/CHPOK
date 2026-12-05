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
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; declared before its definition; deviations are
 * documented where a guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: one declarator per
 * declaration; the parameters aren't modified. The modifications are
 * distributed under the POK licence (BSD-2-Clause, see POK-LICENSE). The
 * deviation comment names only Rule 5.10: the declaration above the definition
 * satisfies Rule 8.4.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-13: the declaration of __udivdi3() is
 * moved to libpok/include/arch.h.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * @p{__udivdi3()}: the unsigned 64-bit division helper of the compiler's
 * run-time library (POK_CONFIG_NEEDS_FUNC_UDIVDI3).
 */

#include <core/dependencies.h>
#include <arch.h>

#ifdef  POK_CONFIG_NEEDS_FUNC_UDIVDI3

/*
 * MISRA C:2025 Rule 5.10 deviation: __udivdi3() is the 64-bit division
 * helper of the compiler's run-time library (libgcc), which the compiler
 * calls on 32-bit targets; it must have this reserved name and these types
 * (declared in arch.h).
 */

/**
 * @funcname __udivdi3
 *
 * @description
 * Divides two unsigned 64-bit numbers by shifting and subtracting (the helper
 * that the compiler calls on 32-bit targets).
 *
 * @params
 * @table
 * @row{num, unsigned long long, [in] The dividend.}
 * @row{den, unsigned long long, [in] The divisor.}
 * @endtable
 *
 * @return The quotient (0 for a division by 0).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{div, unsigned long long, The divisor, shifted}
 * @row{qbit, unsigned long long, The bit of the quotient}
 * @row{quot, unsigned long long, The quotient so far}
 * @row{rest, unsigned long long, The remainder so far}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p quot to @p{0U}.
 * 2. Set @p qbit to @p{1U}.
 * 3. Set @p rest to @p num.
 * 4. Set @p div to @p den.
 * 5. If @p div is equal to @p{0U}:
 *    1. Return @p 0.
 * 6. While @p{(long long) div} is greater than or equal to @p 0:
 *    1. Shift @p div left by @p 1 bits.
 *    2. Shift @p qbit left by @p 1 bits.
 * 7. While @p qbit is not equal to @p{0U}:
 *    1. If @p div is less than or equal to @p{rest}:
 *       1. Subtract @p div from @p rest.
 *       2. Add @p qbit to @p quot.
 *    2. Shift @p div right by @p 1 bits.
 *    3. Shift @p qbit right by @p 1 bits.
 * 8. Return @p quot.
 *
 * @calls
 * None.
 */
unsigned long long __udivdi3(unsigned long long num,
			     unsigned long long den)
{
  unsigned long long quot = 0U;
  unsigned long long qbit = 1U;
  unsigned long long rest = num;
  unsigned long long div = den;

  if (div == 0U) {
    return 0;
  }

  while ((long long) div >= 0)
  {
    div <<= 1;
    qbit <<= 1;
  }

  while (qbit != 0U)
  {
    if (div <= rest)
    {
      rest -= div;
      quot += qbit;
    }
    div >>= 1;
    qbit >>= 1;
  }

  return quot;
}
#endif

