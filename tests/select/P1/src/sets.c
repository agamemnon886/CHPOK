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

// The checks of the sets of descriptors: FD_ZERO(), FD_SET(), FD_CLR() and
// FD_ISSET().

#include <limits.h>
#include <string.h>
// The FACE Technical Standard wants the functions in both headers.
#include <sys/time.h>
#include <sys/select.h>
#include "helpers.h"

// What a set has in all its bytes before FD_ZERO().
#define FILL 0xa5
#define WRONG_DESCRIPTORS 4

void test_sets(void)
{
    static const int wrong[WRONG_DESCRIPTORS] = {
        -1, FD_SETSIZE, INT_MIN, INT_MAX
    };
    fd_set set;

    (void) memset(&set, FILL, sizeof(set));
    FD_ZERO(&set);
    check_set("SRQ_LIBC_SELECT_003: FD_ZERO()", &set, NONE, NONE);
    FD_SET(0, &set);
    check_set("SRQ_LIBC_SELECT_004: FD_SET(), the first one", &set, 0, NONE);
    FD_SET(FD_SETSIZE - 1, &set);
    check_set("SRQ_LIBC_SELECT_004: the last one", &set, 0, FD_SETSIZE - 1);
    FD_SET(0, &set);
    check_set("  the first one again", &set, 0, FD_SETSIZE - 1);
    check("SRQ_LIBC_SELECT_006: FD_ISSET()", FD_ISSET(0, &set), 1);
    check("  the last one", FD_ISSET(FD_SETSIZE - 1, &set), 1);
    check("  one that isn't there", FD_ISSET(1, &set), 0);
    for (int i = 0; i < WRONG_DESCRIPTORS; i++) {
        FD_SET(wrong[i], &set);
        check_set("SRQ_LIBC_SELECT_004: no descriptor", &set, 0,
                  FD_SETSIZE - 1);
        check("SRQ_LIBC_SELECT_006: it is in no set", FD_ISSET(wrong[i], &set),
              0);
        FD_CLR(wrong[i], &set);
        check_set("SRQ_LIBC_SELECT_005: nor taken out", &set, 0,
                  FD_SETSIZE - 1);
    }
    FD_CLR(1, &set);
    check_set("SRQ_LIBC_SELECT_005: FD_CLR(), one that isn't there", &set, 0,
              FD_SETSIZE - 1);
    FD_CLR(0, &set);
    check_set("SRQ_LIBC_SELECT_005: the first one", &set, FD_SETSIZE - 1, NONE);
    FD_CLR(FD_SETSIZE - 1, &set);
    check_set("SRQ_LIBC_SELECT_005: the last one", &set, NONE, NONE);
}
