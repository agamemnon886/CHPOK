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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; essentially Boolean conditions;
 * discarded results are cast to void; includes <stdio.h> for printf() (it
 * relied on the caller); deviations are documented where a guideline
 * can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: assert() calls __assert_fail()
 * of libpok/libc/assert, which writes the message to stderr and calls
 * abort(); the header no longer includes <stdbool.h>, <stdio.h> and
 * <stdlib.h>. assert() is defined anew each time the header is included,
 * after NDEBUG as it is then. static_assert is defined.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_ASSERT_H, so that an application may
 * use every other name; __assert_fail() is declared without _Noreturn, a
 * promise that nothing would check.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <assert.h> header of JetOS's own C library (partitions are built
 * freestanding, without the system one), so it defines the standard names
 * assert and static_assert, and declares __assert_fail(), a name that the
 * standard reserves for the implementation. Its include guard is a name
 * reserved for the implementation, so that an application may use every other
 * name.
 */
#ifndef _LIBJET_ASSERT_H
#define _LIBJET_ASSERT_H

/**
 * @macroname static_assert
 *
 * @description
 * The keyword _Static_assert of C17: a declaration that checks a constant
 * expression when the program is compiled.
 */
/*
 * MISRA C:2025 Rule 20.4 deviation: the C standard defines static_assert in
 * <assert.h> as a macro that expands to the keyword _Static_assert.
 */
#define static_assert _Static_assert

/** @prototypes */
/* It never returns. */
void __assert_fail(const char *expression, const char *file,
                   int line, const char *function);
/** @endprototypes */

#endif /* _LIBJET_ASSERT_H */

/*
 * MISRA C:2025 Rule 20.5 deviation: as the C standard requires, assert() is
 * defined anew, after NDEBUG as it is now, each time <assert.h> is included.
 */
#undef assert

#ifdef NDEBUG

/**
 * @macroname assert
 *
 * @description
 * The standard assert(), with NDEBUG defined where <assert.h> was last
 * included: an expression of type void that does nothing; @p expression is
 * not evaluated.
 *
 * @params_macro
 * @row{expression, @d{The expression that must be true, not evaluated.}}
 * @endtable
 */
#define assert(expression) ((void) 0)
#else

/**
 * @macroname assert
 *
 * @description
 * The standard assert(), without NDEBUG where <assert.h> was last included:
 * an expression of type void that evaluates @p expression and, if it is
 * false, calls __assert_fail() with its text, the name of the file, the
 * number of the line and the name of the function, which writes them to
 * stderr and calls abort().
 *
 * @params_macro
 * @row{expression, @d{The expression that must be true, of scalar type.}}
 * @endtable
 */
/*
 * MISRA C:2025 Rule 20.10 deviation: the failed expression is written with
 * the # operator, as the C standard requires for assert().
 */
#define assert(expression)                                                  \
    ((expression) ? (void) 0 :                                              \
        __assert_fail(#expression, __FILE__, __LINE__, __func__))
#endif
