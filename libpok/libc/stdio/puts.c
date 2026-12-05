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
 * Modified by Kirill Brazhnikov, 2026-10-31: thread-safe output (see
 * stream.c).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; discarded results are cast to void; deviations
 * are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * that doesn't modify the parameter.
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
 */

/**
 * @file
 * puts() of libpok.
 */

/*
 * MISRA C:2025 Rule 21.6 deviation: this file implements puts() of libpok's
 * C library.
 */
#include <stdio.h>
#include "stream.h"

/**
 * @funcname puts
 *
 * @description
 * Writes a string and a newline to stdout (C standard).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{stdout, FILE *, The standard output stream}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @row{op, stdio_operation_t, The output operation}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p stdio_operation_begin() with the arguments the address of @p op
 *    and @p stdout.
 * 2. Set @p i to @p{0U}; then while @p{s[i]} is not equal to @p{'\0'}, repeat
 *    (after each pass: increment @p i):
 *    1. Call @p stdio_operation_emit_character() with the arguments @p{s[i]}
 *       and the address of @p op.
 * 3. Call @p stdio_operation_emit_character() with the arguments @p{'\n'} and
 *    the address of @p op.
 * 4. Call @p stdio_operation_end() with the address of @p op.
 * 5. Return @p 0.
 *
 * @calls
 * - stdio_operation_begin()
 * - stdio_operation_emit_character()
 * - stdio_operation_end()
 */
int puts(const char *s)
{
    stdio_operation_t op;

    stdio_operation_begin(&op, stdout);
    for(size_t i = 0U; s[i] != '\0'; i++) {
        stdio_operation_emit_character(s[i], &op);
    }
    stdio_operation_emit_character('\n', &op);
    (void) stdio_operation_end(&op);

    return 0;
}
