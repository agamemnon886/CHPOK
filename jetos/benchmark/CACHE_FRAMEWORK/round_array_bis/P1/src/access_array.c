/*
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from 32-bit x86
 * assembly (which expected the argument in %eax) to x86_64 and AArch64;
 * the pointer and the scratch register are asm operands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the assembler repeats the
 * instructions (.rept) instead of a string longer than C17 allows.
 */
#include <stdint.h>

#include "access_array.h"

/*
 * Reads one 32-bit word from each of the ACCESS_BLOCKS consecutive blocks of
 * ACCESS_BLOCK_SIZE bytes starting at arrayAdd. The loads are unrolled (by the
 * assembler) on purpose: the benchmark studies the cache behaviour of exactly
 * this access sequence.
 */
void access_array(volatile uint32_t* arrayAdd) {
	volatile uint32_t* p = arrayAdd;
	uint32_t tmp;

#if defined(__x86_64__)
	__asm__ __volatile__(
		".rept %c[blocks]\n\t"
		"mov (%[p]), %[tmp]\n\t"
		"add %[size], %[p]\n\t"
		".endr\n\t"
		: [p] "+r" (p), [tmp] "=&r" (tmp)
		: [blocks] "i" (ACCESS_BLOCKS), [size] "i" (ACCESS_BLOCK_SIZE)
		: "memory");
#elif defined(__aarch64__)
	__asm__ __volatile__(
		".rept %c[blocks]\n\t"
		"ldr %w[tmp], [%[p]], %[size]\n\t"
		".endr\n\t"
		: [p] "+r" (p), [tmp] "=&r" (tmp)
		: [blocks] "i" (ACCESS_BLOCKS), [size] "i" (ACCESS_BLOCK_SIZE)
		: "memory");
#else
#error "access_array: unsupported architecture"
#endif
	(void)tmp;
}
