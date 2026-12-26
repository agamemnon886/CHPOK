/*
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: essentially
 * Boolean conditions; U suffixes for unsigned constants; deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * that doesn't modify the parameters; deviations are documented where a
 * guideline can't be followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/memchr.c
 * (kernel/libc is split up: the routines only the kernel uses are in
 * kernel/core).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * memchr() of the kernel's C library.
 */

#include <libc.h>

/**
 * @funcname memchr
 *
 * @description
 * Finds the first byte of a value in a block of memory (C standard).
 *
 * @params
 * @table
 * @row{s, const void *, [in] The memory.}
 * @row{c, int, [in] The value (converted to unsigned char).}
 * @row{n, size_t, [in] The size of the memory.}
 * @endtable
 *
 * @return The address of the byte, or NULL if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the byte}
 * @row{p, const unsigned char *, The memory, as bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MEMCHR_MEMCHR_01}: If one of the first @p n bytes of a block
 *   has the value @p c (converted to @p{unsigned char}), @p memchr() shall
 *   return the address of the first such byte.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_MEMCHR_MEMCHR_01}
 * - @hlrid{HLRQ_MEMCHR_MEMCHR_02}: If none of the first @p n bytes of a block
 *   has the value @p c (converted to @p{unsigned char}), @p memchr() shall
 *   return @p NULL.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_MEMCHR_MEMCHR_02}
 *
 * @llr
 * - @llrid{LLRQ_MEMCHR_MEMCHR_01}: If one of the first @p n bytes at @p s is
 *   equal to @p c converted to @p{unsigned char}, @p memchr() shall return the
 *   address of the first such byte.
 *   @traced_from{HLRQ_MEMCHR_MEMCHR_01}
 * - @llrid{LLRQ_MEMCHR_MEMCHR_02}: If none of the first @p n bytes at @p s is
 *   equal to @p c converted to @p{unsigned char}, @p memchr() shall return
 *   NULL.
 *   @traced_from{HLRQ_MEMCHR_MEMCHR_02}
 *
 * @design
 * 1. Set @p p to @p s. @llrref{LLRQ_MEMCHR_MEMCHR_01},
 *    @llrref{LLRQ_MEMCHR_MEMCHR_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p n, repeat (after each
 *    pass: increment @p i): @llrref{LLRQ_MEMCHR_MEMCHR_01},
 *    @llrref{LLRQ_MEMCHR_MEMCHR_02}
 *    1. If @p{(unsigned char)c} is equal to @p{p[i]}:
 *       @llrref{LLRQ_MEMCHR_MEMCHR_01}
 *       1. Return @p{(void *)&p[i]}.
 * 3. Return @p NULL. @llrref{LLRQ_MEMCHR_MEMCHR_02}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memchr() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */
void *memchr(const void *s, int c, size_t n)
{
	const unsigned char *p = s;
	for (size_t i = 0U; i < n; i++) {
		if ((unsigned char)c == p[i]) {
			/*
			 * MISRA C:2025 Rule 11.8 deviation: the standard
			 * memchr() returns a pointer to void into the memory it
			 * gets as a pointer to const.
			 */
			return (void *)&p[i];
		}
	}
	return NULL;
}
