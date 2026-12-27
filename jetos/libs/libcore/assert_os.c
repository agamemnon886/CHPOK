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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: discarded
 * results are cast to void; deviations are documented where a guideline
 * can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The file is moved from libpok/core/ to libpok/libcore/.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * assert_os() of libcore: a false assertion raises an OS error of the
 * partition.
 */

#include <core/assert_os.h>

#include <core/syscall.h>
/*
 * MISRA C:2025 Rule 21.6 deviation: snprintf() is JetOS's own formatting
 * function; no streams or files are used.
 */
#include <stdio.h>

/**
 * @funcname assertion_os_fail
 *
 * @description
 * Reports a false assertion (assert_os()): raises an OS error with a message
 * that names the expression, file and line.
 *
 * @params
 * @table
 * @row{expression, const char *, [in] The text of the expression.}
 * @row{file, const char *, [in] The source file.}
 * @row{line, int32_t, [in] The line.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{msg, static char[128], The message}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p snprintf() with the arguments @p msg, @p{sizeof(msg)},
 *    @p{"Assertion failed (%%s) in %%s:%%d\n"}, @p expression, @p file and
 *    @p line.
 * 2. Call @p pok_error_raise_os_error() with the arguments @p msg and
 *    @p{sizeof(msg)}.
 *
 * @calls
 * - snprintf()
 * - pok_error_raise_os_error()
 */
void assertion_os_fail(const char *expression, const char *file, int32_t line)
{
    static char msg[128];
    
    (void) snprintf(msg, sizeof(msg), "Assertion failed (%s) in %s:%d\n",
        expression, file, line);
    
    (void) pok_error_raise_os_error(msg, sizeof(msg));
}
