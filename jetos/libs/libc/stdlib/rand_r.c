/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
	rand_r() of libc: pseudo-random numbers with a state that the caller
	keeps.

	POSIX.1-2008 has this function and POSIX.1-2024 has removed it, so an
	application of the edition of 2024 may use its name for a function of its
	own. Therefore it has a file of its own, which is linked only if the
	application calls it, and no other function of the library calls it.
*/

/**
 * @file
 * rand_r() of libc (the generator of rand(), with the state of the caller).
 */

#include <stdlib.h>
#include <stdint.h>

/**
 * @funcname rand_r
 *
 * @description
 * Gives the next number of a sequence of pseudo-random integers from 0 to
 * RAND_MAX, as rand() does, but the caller keeps the state of the sequence
 * (POSIX.1-2008; POSIX.1-2024 has removed the function). It is safe to call
 * from several processes at the same time if each has a state of its own. A
 * state with the value of a seed gives the sequence of rand() after srand()
 * with this seed.
 *
 * @params
 * @table
 * @row{seed, unsigned int *, [in,out] The state of the sequence, first any
 *   value.}
 * @endtable
 *
 * @return The next number, from 0 to RAND_MAX.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{state, uint32_t, The new state of the sequence}
 * @row{value, uint32_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_RAND_R_RAND_R_01}: @p rand_r() shall return the next
 *   number of the pseudo-random sequence whose state is at @p seed, an integer
 *   from 0 to @p{RAND_MAX}, and store at @p seed the state after this number,
 *   the sequence being the same for the same first value at @p seed.
 *   @traced_from{SRQ_LIBC_STDLIB_030}
 *   @traces_to{LLRQ_LIBC_RAND_R_RAND_R_01}
 * - @hlrid{HLRQ_LIBC_RAND_R_RAND_R_02}: The sequence of a first value at
 *   @p seed shall be the one that @p rand() returns after a call of @p srand()
 *   with this value.
 *   @traced_from{SRQ_LIBC_STDLIB_030}
 *   @traces_to{LLRQ_LIBC_RAND_R_RAND_R_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_RAND_R_RAND_R_01}: @p rand_r() shall store at @p seed the
 *   value there times @p{__LIBC_RAND_MULTIPLIER} plus
 *   @p{__LIBC_RAND_INCREMENT}, modulo 2 to the power 32, and return this new
 *   value divided by @p{__LIBC_RAND_DIVISOR}, modulo @p{__LIBC_RAND_NUMBERS}.
 *   @traced_from{HLRQ_LIBC_RAND_R_RAND_R_01, HLRQ_LIBC_RAND_R_RAND_R_02}
 *
 * @design
 * 1. Set @p state to
 *    @p{(*seed * __LIBC_RAND_MULTIPLIER) + __LIBC_RAND_INCREMENT}.
 *    @llrref{LLRQ_LIBC_RAND_R_RAND_R_01}
 * 2. Set @p value to @p{(state / __LIBC_RAND_DIVISOR) % __LIBC_RAND_NUMBERS}.
 *    @llrref{LLRQ_LIBC_RAND_R_RAND_R_01}
 * 3. Set @p{*seed} to @p state. @llrref{LLRQ_LIBC_RAND_R_RAND_R_01}
 * 4. Return @p{(int) value}. @llrref{LLRQ_LIBC_RAND_R_RAND_R_01}
 *
 * @calls
 * None.
 */
int rand_r(unsigned int *seed)
{
    uint32_t state = (*seed * __LIBC_RAND_MULTIPLIER) + __LIBC_RAND_INCREMENT;
    uint32_t value = (state / __LIBC_RAND_DIVISOR) % __LIBC_RAND_NUMBERS;

    *seed = state;
    return (int) value;
}
