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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: U suffixes for
 * unsigned constants.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: the state is a uint64_t,
 * rand_state (was unsigned long next); the requirements and the design links of
 * the functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries. The constants of the generator have names, the macros
 * __LIBC_RAND_* of <stdlib.h>, which rand_r() uses, too.
 */

/**
 * @file
 * rand() and srand() of libc (the generator of the example of the C
 * standard, with a state of 64 bits).
 */

#include <stdlib.h>
#include <stdint.h>

/* The state of the sequence of rand(): the seed 1 before srand(). */
static uint64_t rand_state = 1U;

/**
 * @funcname rand
 *
 * @description
 * Gives the next number of a sequence of pseudo-random integers from 0 to
 * RAND_MAX (C standard): the linear congruential generator of the example of
 * the C standard, with a state of 64 bits, whose period is 2^64. It is not safe
 * to call from several processes at the same time.
 *
 * @return The next number, from 0 to RAND_MAX.
 *
 * @globals
 * @table
 * @row{rand_state, uint64_t, The state of the sequence}
 * @endtable
 *
 * @locals
 * @table
 * @row{value, uint64_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RAND_RAND_01}: @p rand() shall return the next number of
 *   the pseudo-random sequence of the current seed, an integer from 0 to
 *   @p{RAND_MAX}, the sequence being the same for the same seed.
 *   @traced_from{SRQ_LIBC_STDLIB_016}
 *   @traces_to{LLRQ_LIBC_RAND_RAND_01}
 * - @hlrid{HLRQ_LIBC_RAND_RAND_02}: Before any call of @p srand(), @p rand()
 *   shall return the sequence of the seed 1.
 *   @traced_from{SRQ_LIBC_STDLIB_017}
 *   @traces_to{LLRQ_LIBC_RAND_RAND_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RAND_RAND_01}: @p rand() shall set @p{rand_state} to
 *   @p{rand_state} times @p{__LIBC_RAND_MULTIPLIER} plus
 *   @p{__LIBC_RAND_INCREMENT}, modulo 2 to the power 64, and return the new
 *   @p{rand_state} divided by @p{__LIBC_RAND_DIVISOR}, modulo
 *   @p{__LIBC_RAND_NUMBERS}.
 *   @traced_from{HLRQ_LIBC_RAND_RAND_01, HLRQ_LIBC_RAND_RAND_02}
 *
 * @design
 * 1. Set @p{rand_state} to
 *    @p{(rand_state * __LIBC_RAND_MULTIPLIER) + __LIBC_RAND_INCREMENT}.
 *    @llrref{LLRQ_LIBC_RAND_RAND_01}
 * 2. Set @p value to
 *    @p{(rand_state / __LIBC_RAND_DIVISOR) % __LIBC_RAND_NUMBERS}.
 *    @llrref{LLRQ_LIBC_RAND_RAND_01}
 * 3. Return @p{(int)value}. @llrref{LLRQ_LIBC_RAND_RAND_01}
 *
 * @calls
 * None.
 */
int rand(void)
{
    uint64_t value;

    rand_state = (rand_state * __LIBC_RAND_MULTIPLIER) +
                 __LIBC_RAND_INCREMENT;
    value = (rand_state / __LIBC_RAND_DIVISOR) % __LIBC_RAND_NUMBERS;
    return (int) value;
}

/**
 * @funcname srand
 *
 * @description
 * Starts a new sequence of pseudo-random numbers for rand() from a seed (C
 * standard).
 *
 * @params
 * @table
 * @row{seed, unsigned int, [in] The seed.}
 * @endtable
 *
 * @globals
 * @table
 * @row{rand_state, uint64_t, The state of the sequence}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RAND_SRAND_01}: After a call of @p srand() with @p seed,
 *   @p rand() shall return the sequence of that seed, the same for each call
 *   with the same seed.
 *   @traced_from{SRQ_LIBC_STDLIB_017}
 *   @traces_to{LLRQ_LIBC_RAND_SRAND_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RAND_SRAND_01}: @p srand() shall set @p{rand_state} to
 *   @p seed.
 *   @traced_from{HLRQ_LIBC_RAND_SRAND_01}
 *
 * @design
 * 1. Set @p{rand_state} to @p seed. @llrref{LLRQ_LIBC_RAND_SRAND_01}
 *
 * @calls
 * None.
 */
void srand(unsigned int seed)
{
    rand_state = seed;
}
