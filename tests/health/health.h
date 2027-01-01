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
	What the partitions of the test of the health monitoring share.

	MISRA C:2025 Rule 11.4 deviation (this header): config.xml gives the
	address of the memory block, as a number.
*/

#ifndef HEALTH_H
#define HEALTH_H

#include <stdint.h>

#define MILLISECOND 1000000LL

// No system call has this number.
#define UNKNOWN_CALL 9999
// Nothing is mapped at this address.
#define NOWHERE 0x10U

/*
	What a partition writes down about itself. All are 0 when the module
	starts, and stay as they are when the partition starts again.
*/
typedef struct {
    // How often it has started.
    uint32_t starts;
    // How many checks have failed in all its starts.
    int32_t fails;
    // A thread of the partition counts here, as long as the partition runs.
    uint32_t alive;
    // 1 when it is about to stop for good.
    uint32_t is_ending;
} notes_t;

// The notes of the partitions, in the memory block NOTES of config.xml.
#define NOTES ((volatile notes_t *) 0xe0000000U)
#define NOTES_P1 (&NOTES[0])
#define NOTES_P2 (&NOTES[1])

#endif /* HEALTH_H */
