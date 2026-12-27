/*
	Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>

	Redistribution and use in source and binary forms, with or without
	modification, are permitted provided that the following conditions
	are met:

	1. Redistributions of source code must retain the above copyright
	   notice, this list of conditions and the following disclaimer.

	2. Redistributions in binary form must reproduce the above copyright
	   notice, this list of conditions and the following disclaimer in the
	   documentation and/or other materials provided with the distribution.

	THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
	"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
	LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
	A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
	HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
	SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
	LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
	DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
	THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
	(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
	OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

/*
	What ja_space_init() and ja_alloc_fp_store() take from the kernel heap
	on x86_64, for <asp/space.h>, which includes this header.
*/

#ifndef JET_X86_64_SPACE_H
#define JET_X86_64_SPACE_H

/**
 * @name The memory of the spaces
 * What the spaces and their threads need of the memory of the kernel.
 * @{
 */

/**
 * @macroname JA_TABLES_KERNEL
 *
 * @description
 * The number of page tables that the kernel needs without any partition:
 * the page directory of the RAM, which all spaces share, and the PML4 and the
 * page directory pointer table of the kernel's own space.
 */
#define JA_TABLES_KERNEL 3U

/**
 * @macroname JA_TABLES_SPACE
 *
 * @description
 * The number of page tables that each space needs whatever it maps:
 * its PML4 and its page directory pointer table.
 */
#define JA_TABLES_SPACE 2U

/**
 * @macroname JA_FP_STORE_SIZE
 *
 * @description
 * The size of jet_fp_store_t, in bytes, a multiple of @p{JA_STACK_ALIGN}:
 * the area of fxsave64.
 */
#define JA_FP_STORE_SIZE 512U

/** @} */

#endif /* JET_X86_64_SPACE_H */
