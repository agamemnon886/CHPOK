/*
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the copy direction
 * is chosen by comparing the addresses as integers (the pointers may point
 * into different objects), and the copy loops use indexes.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/memmove.c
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
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * memmove() of the kernel's C library.
 */


#include <libc.h>

/**
 * @funcname memmove
 *
 * @description
 * Copies a block of memory that may overlap the destination (C standard):
 * forwards if the destination is before the source, backwards otherwise.
 *
 * @params
 * @table
 * @row{dest, void *, [out] The destination.}
 * @row{src, const void *, [in] The source.}
 * @row{count, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return dest.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, unsigned char *, The destination, as bytes}
 * @row{i, size_t, The index of the byte}
 * @row{s, const unsigned char *, The source, as bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MEMMOVE_MEMMOVE_01}: @p memmove() shall copy @p count bytes
 *   from a source block to a destination block that may overlap it, so that the
 *   destination gets the bytes that the source had, and give the destination.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_MEMMOVE_MEMMOVE_01, LLRQ_MEMMOVE_MEMMOVE_02,
 *     LLRQ_MEMMOVE_MEMMOVE_03}
 *
 * @llr
 * - @llrid{LLRQ_MEMMOVE_MEMMOVE_01}: If the address @p dest is not greater than
 *   the address @p src, @p memmove() shall copy the @p count bytes at @p src to
 *   @p dest, from the first byte on.
 *   @traced_from{HLRQ_MEMMOVE_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_MEMMOVE_02}: If the address @p dest is greater than the
 *   address @p src, @p memmove() shall copy the @p count bytes at @p src to
 *   @p dest, from the last byte back.
 *   @traced_from{HLRQ_MEMMOVE_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_MEMMOVE_03}: @p memmove() shall return @p dest.
 *   @traced_from{HLRQ_MEMMOVE_MEMMOVE_01}
 *
 * @design
 * 1. Set @p d to @p{(unsigned char *) dest}. @llrref{LLRQ_MEMMOVE_MEMMOVE_01},
 *    @llrref{LLRQ_MEMMOVE_MEMMOVE_02}
 * 2. Set @p s to @p{(const unsigned char *) src}.
 *    @llrref{LLRQ_MEMMOVE_MEMMOVE_01}, @llrref{LLRQ_MEMMOVE_MEMMOVE_02}
 * 3. If @p{(uintptr_t) dest} is less than or equal to @p{(uintptr_t) src}:
 *    @llrref{LLRQ_MEMMOVE_MEMMOVE_01}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p count, repeat
 *       (after each pass: increment @p i):
 *       1. Set @p{d[i]} to @p{s[i]}.
 * 4. Otherwise: @llrref{LLRQ_MEMMOVE_MEMMOVE_02}
 *    1. Set @p i to @p count.
 *    2. While @p i is greater than @p{0U}:
 *       1. Decrement @p i.
 *       2. Set @p{d[i]} to @p{s[i]}.
 * 5. Return @p dest. @llrref{LLRQ_MEMMOVE_MEMMOVE_03}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memmove() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */
void *memmove(void *dest, const void *src, size_t count)
{
	unsigned char *d = (unsigned char *) dest;
	const unsigned char *s = (const unsigned char *) src;

	/*
	 * MISRA C:2025 Rule 11.6 deviation: dest and src may point into
	 * different objects, which cannot be compared as pointers (Rule 18.3).
	 * Their addresses are compared as integers to choose the copy
	 * direction.
	 */
	if ((uintptr_t) dest <= (uintptr_t) src) {
		for (size_t i = 0U; i < count; i++) {
			d[i] = s[i];
		}
	} else {
		size_t i = count;

		while (i > 0U) {
			i--;
			d[i] = s[i];
		}
	}
	return dest;
}
