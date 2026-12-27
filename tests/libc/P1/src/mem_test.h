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
	The checks of memcpy(), memmove() and memset() in the libc test
	(mem_test.c), which the main process of P1 runs (main.c).
*/

#ifndef MEM_TEST_H
#define MEM_TEST_H

#include <stdint.h>

/*
	The requirements that the checks verify. Each architecture has its own
	functions, in assembly.
*/
#if defined(__aarch64__)
#define HLR_MEMCPY "HLRQ_LIBC_MEMCPY_ARM64_MEMCPY_01"
#define HLR_MEMMOVE "HLRQ_LIBC_MEMMOVE_ARM64_MEMMOVE_01"
#define HLR_MEMSET "HLRQ_LIBC_MEMSET_ARM64_MEMSET_01"
#else
#define HLR_MEMCPY "HLRQ_LIBC_MEMCPY_X86_64_MEMCPY_01"
#define HLR_MEMMOVE "HLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01"
#define HLR_MEMSET "HLRQ_LIBC_MEMSET_X86_64_MEMSET_01"
#endif

/*
	Runs the checks, printing a line for each, and returns the number of
	checks that failed.
*/
int32_t mem_test(void);

#endif /* MEM_TEST_H */
