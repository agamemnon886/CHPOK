/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
	What the partitions of the test of the levels of errors share.

	MISRA C:2025 Rule 11.4 deviation (this header): config.xml gives the
	address of the memory block, as a number.
*/

#ifndef LEVELS_H
#define LEVELS_H

#include <stdint.h>

#define MILLISECOND 1000000LL
// After that, each error has been handled.
#define LATER (60 * MILLISECOND)
/*
	Between the last line of P1 and the end of the module: with COVERAGE=1,
	the kernel prints its counters half a second after that line.
*/
#define FAREWELL (1000 * MILLISECOND)

// What the partitions write into the memory block NOTES of config.xml.
typedef struct {
    // P2 counts here, as long as it runs.
    uint32_t alive;
    // 1 when P1 is about to shut down the module.
    uint32_t is_ending;
} notes_t;

#define NOTES ((volatile notes_t *) 0xe0000000U)

#endif /* LEVELS_H */
