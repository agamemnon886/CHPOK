/*
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; deviations are documented where a guideline
 * can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: an index loop
 * that doesn't modify the parameters. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/strrchr.c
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
 * strrchr() of the kernel's C library.
 */

#include <libc.h>
/**
 * @funcname strrchr
 *
 * @description
 * Finds the last occurrence of a character in a string (C standard).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @row{c, int, [in] The character (converted to char).}
 * @endtable
 *
 * @return The address of the character, or NULL if it isn't there.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{done, bool, Whether the end of the string was reached}
 * @row{i, size_t, The index of the character}
 * @row{last, const char *, The last occurrence so far}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_STRRCHR_STRRCHR_01}: If a character occurs in a string, the NUL
 *   included, @p strrchr() shall return the address of its last occurrence.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRRCHR_STRRCHR_01}
 * - @hlrid{HLRQ_STRRCHR_STRRCHR_02}: If a character does not occur in a string,
 *   the NUL included, @p strrchr() shall return @p NULL.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRRCHR_STRRCHR_02}
 *
 * @llr
 * - @llrid{LLRQ_STRRCHR_STRRCHR_01}: If @p c converted to @p char is one of the
 *   characters of @p s up to and including its @p{'\0'}, @p strrchr() shall
 *   return the address of the last such character.
 *   @traced_from{HLRQ_STRRCHR_STRRCHR_01}
 * - @llrid{LLRQ_STRRCHR_STRRCHR_02}: If @p c converted to @p char is neither
 *   @p{'\0'} nor one of the characters of @p s before its @p{'\0'},
 *   @p strrchr() shall return NULL.
 *   @traced_from{HLRQ_STRRCHR_STRRCHR_02}
 *
 * @design
 * 1. Set @p last to @p NULL. @llrref{LLRQ_STRRCHR_STRRCHR_01},
 *    @llrref{LLRQ_STRRCHR_STRRCHR_02}
 * 2. Set @p i to @p{0U}. @llrref{LLRQ_STRRCHR_STRRCHR_01},
 *    @llrref{LLRQ_STRRCHR_STRRCHR_02}
 * 3. Set @p done to @p false. @llrref{LLRQ_STRRCHR_STRRCHR_01},
 *    @llrref{LLRQ_STRRCHR_STRRCHR_02}
 * 4. While @p done is false: @llrref{LLRQ_STRRCHR_STRRCHR_01},
 *    @llrref{LLRQ_STRRCHR_STRRCHR_02}
 *    1. If @p{s[i]} is equal to @p{(char)c}: @llrref{LLRQ_STRRCHR_STRRCHR_01}
 *       1. Set @p last to the address of @p{s[i]}.
 *    2. Set @p done to @p{(s[i] == '\0')}.
 *    3. Increment @p i.
 * 5. Return @p{(char *)last}. @llrref{LLRQ_STRRCHR_STRRCHR_01},
 *    @llrref{LLRQ_STRRCHR_STRRCHR_02}
 *
 * @calls
 * None.
 */
char *strrchr(const char *s, int c)
{
        const char *last = NULL;
        size_t i = 0U;
        bool done = false;

        while (!done) {
                if (s[i] == (char)c) {
                        last = &s[i];
                }
                done = (s[i] == '\0');
                i++;
        }
        /*
         * MISRA C:2025 Rule 11.8 deviation: the standard strrchr() returns a
         * pointer to char into the string it gets as a pointer to const.
         */
        return (char *)last;
}
