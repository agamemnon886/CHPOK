/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

#ifndef LIBJET_ASSERT_OS_H
#define LIBJET_ASSERT_OS_H

#include <stdint.h>

/** @prototypes */
void assertion_os_fail(const char *expression, const char *file, int32_t line);
/** @endprototypes */

/**
 * @macroname assert_os
 *
 * @description
 * Checks a condition of the libraries themselves: if @p expr is false, calls
 * assertion_os_fail() with the expression, the file and the line.
 *
 * @params_macro
 * @row{expr, @d{The expression that must be true.}}
 * @endtable
 */
/*
 * MISRA C:2025 Rule 20.10 deviation: the failed expression is printed with
 * the # operator, as for the standard assert().
 */
#define assert_os(expr) ( \
        (expr) ? \
        ((void) 0) : \
        assertion_os_fail(#expr, __FILE__, __LINE__) \
    )

#endif /* LIBJET_ASSERT_OS_H */
