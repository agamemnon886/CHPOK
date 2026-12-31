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
 * Modified by Kirill Brazhnikov, 2026-12-31: the result of a function is in
 * pthread_internal.h, for the signals, too, and __libc_find_named() is new.
 */

// What the files of the semaphores of libc share.

#ifndef LIBC_SEMAPHORE_INTERNAL_H
#define LIBC_SEMAPHORE_INTERNAL_H

#include <semaphore.h>
#include <posix_config.h>

/**
 * @macroname SEMAPHORE_VALID
 *
 * @description
 * The state of an object of type sem_t that is a semaphore: the letters "sema"
 * as a number, which an object that nobody has initialized hardly ever has.
 */
#define SEMAPHORE_VALID 0x73656d61U

/** @prototypes */
/*
	Finds what libc keeps for a named semaphore by the address of the
	semaphore. Returns NULL if the object isn't one.
*/
__libc_named_semaphore_t *__libc_find_named(const sem_t *sem);
/** @endprototypes */

#endif /* LIBC_SEMAPHORE_INTERNAL_H */
