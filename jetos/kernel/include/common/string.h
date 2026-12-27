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
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * include/common/string.h; the comments name the files by their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: memcpy() and memset() are written
 * in assembly, for each architecture. The routines include this header for the
 * new macros JET_MEM_*; its C declarations are left out there.
 */

/*
 * The memory routines that the kernel and the hypervisor share (memcpy.S and
 * memset.S in jetos/csps/<arch>/src). They have the standard names and types:
 * the compiler may call them for structure copies and initializations, and
 * neither program is linked with a C library. The kernel has memmove() too
 * (memmove.S there, declared in jetos/kernel/include/libc.h).
 *
 * The declarations were in jetos/kernel/include/libc.h, and the hypervisor
 * had its own functions (hv_memcpy() and hv_memset(), with memcpy() and
 * memset() on top of them).
 */

#ifndef JET_COMMON_STRING_H
#define JET_COMMON_STRING_H

/**
 * @name Steps of the memory routines
 * How memcpy(), memmove() and memset() go through the memory (memcpy.S,
 * memmove.S and memset.S of each architecture): in pieces of several bytes
 * where they can, and in single bytes at the ends.
 * @{
 */

/**
 * @macroname JET_MEM_WORD
 *
 * @description
 * The size of a 64-bit register, in bytes: 8. x86_64 copies and sets the memory
 * in pieces of this size. On arm64, two 32-bit registers have this size, too,
 * and memset() sets blocks that begin at multiples of it.
 */
#define JET_MEM_WORD 8U

/**
 * @macroname JET_MEM_WORD_SHIFT
 *
 * @description
 * The number of bits by which x86_64 shifts a number of bytes to the right to
 * get the number of whole pieces of @p{JET_MEM_WORD} bytes in it: 3, because 8
 * is 2 to the power of 3.
 */
#define JET_MEM_WORD_SHIFT 3U

/**
 * @macroname JET_MEM_BLOCK
 *
 * @description
 * What one pass of a loop of arm64 copies or sets, in bytes: 16, which are four
 * 32-bit registers or two 64-bit ones.
 */
#define JET_MEM_BLOCK 16U

/**
 * @macroname JET_MEM_ALIGN
 *
 * @description
 * The size of a 32-bit register, in bytes: 4. arm64 copies blocks only from and
 * to multiples of it. The kernel keeps the messages of the ports at such
 * multiples (jetos/kernel/core/channel.c).
 */
#define JET_MEM_ALIGN 4U

/**
 * @macroname JET_MEM_BYTES
 *
 * @description
 * A 64-bit number with the value 1 in each of its bytes. The product of it and
 * a byte has this byte eight times: memset() stores it.
 */
#define JET_MEM_BYTES 0x0101010101010101UL

/** @} */

#ifndef __ASSEMBLER__

#include <stddef.h>

/*
 * MISRA C:2025 Rules 20.15 and 5.10 deviation: memcpy() and memset() are
 * the standard names, which the programs have to define themselves.
 */
/** @prototypes */
void *memcpy(void *to, const void *from, size_t n);
void *memset(void *dest, int val, size_t count);
/** @endprototypes */

#endif /* !__ASSEMBLER__ */

#endif /* JET_COMMON_STRING_H */
