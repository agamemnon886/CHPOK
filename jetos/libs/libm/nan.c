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
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * nan() of libm: a quiet NaN.
 */

/**
 * @file
 * nan() of libm.
 */

#include <math.h>

/**
 * @funcname nan
 *
 * @description
 * Returns a quiet NaN (C standard). The library has one quiet NaN of each type,
 * the one that strtod() returns for NAN and NAN(...), so @p tagp selects no
 * other content: the NaN is the same for every string.
 *
 * @params
 * @table
 * @row{tagp, const char *, [in] A string that may select the content of the
 *   NaN; the function doesn't read it.}
 * @endtable
 *
 * @return A quiet NaN with its sign bit clear.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_NAN_NAN_01}: @p nan() shall return the quiet NaN whose
 *   bits are @p{0x7ff8000000000000}, whatever string @p tagp points to.
 *   @traced_from{SRQ_LIBM_MANIP_002}
 *   @traces_to{LLRQ_LIBM_NAN_NAN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_NAN_NAN_01}: @p nan() shall return @p{NAN} converted to a
 *   double.
 *   @traced_from{HLRQ_LIBM_NAN_NAN_01}
 *
 * @design
 * 1. Return @p{(double) NAN}. @llrref{LLRQ_LIBM_NAN_NAN_01}
 *
 * @calls
 * None.
 */
double nan(const char *tagp)
{
    (void) tagp;
    return (double) NAN;
}
