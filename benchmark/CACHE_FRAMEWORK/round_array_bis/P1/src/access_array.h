/* Modified by Kirill Brazhnikov, 2026-12-24: the size of the array is described
 * by macros; include guard. */
#ifndef ACCESS_ARRAY_H
#define ACCESS_ARRAY_H

#include <stdint.h>

/* The size of the array that access_array() reads, in blocks: NB_SETS * NB_WAYS
 * cache lines of main.c. */
#define ACCESS_BLOCKS 640

/* The size of a block, in bytes: a cache line (LINE_SIZE of main.c). */
#define ACCESS_BLOCK_SIZE 32

void access_array(volatile uint32_t* arrayAdd);

#endif
