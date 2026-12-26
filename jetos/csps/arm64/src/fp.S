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
 * Modified by Kirill Brazhnikov, 2026-11-05: struct jet_fp_store is in
 * space.h now (a comment).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/arch/arm64/fp.S
 * (the CPU support packages are in kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the places in struct jet_fp_store are
 * macros of space.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines have a type.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The floating point and SIMD registers of the user threads on arm64, in
 * assembly. The kernel never uses them (it is built without floating
 * point), so they are saved only when another user thread runs; their
 * area is struct jet_fp_store (space.h).
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Floating point registers of the user threads on arm64.
 */

#include "space.h"

#ifndef __DOXYGEN__
    .text
#endif

/**
 * @funcname ja_fp_save
 *
 * @description
 * Stores the floating point and SIMD registers of the running user thread
 * (q0 to q31, FPCR and FPSR) in @p fp_store.
 *
 * @params
 * @table
 * @row{fp_store, jet_fp_store_t *, [out] The area that receives the
 *   registers (in x0)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_FP_JA_FP_SAVE_01}: @p ja_fp_save() shall store q0 to q31,
 *   FPCR and FPSR in @p fp_store.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_THR_024}
 *   @traces_to{LLRQ_FP_JA_FP_SAVE_01}
 *
 * @llr
 * - @llrid{LLRQ_FP_JA_FP_SAVE_01}: @p ja_fp_save() shall store each pair
 *   qn and qn+1, n even from 0 to 30, at the offset n times
 *   @p{JA_FP_Q_SIZE} of @p fp_store, and FPCR and FPSR at the offset
 *   @p{JA_FP_STORE_FPCR}.
 *   @traced_from{HLRQ_FP_JA_FP_SAVE_01}
 *
 * @design
 * 1. Store the registers q in @p fp_store, whose address is in @p{x0}:
 *    @llrref{LLRQ_FP_JA_FP_SAVE_01}
 *    1. Store each pair @p qn and @p{qn+1}, n even from 0 to 30, at the
 *       offset n times @p{JA_FP_Q_SIZE} of @p fp_store, one stp each.
 * 2. Read @p fpcr into @p{x1}. @llrref{LLRQ_FP_JA_FP_SAVE_01}
 * 3. Read @p fpsr into @p{x2}. @llrref{LLRQ_FP_JA_FP_SAVE_01}
 * 4. Add @p{JA_FP_STORE_FPCR} to @p x0 (the offset is beyond the range of
 *    stp). @llrref{LLRQ_FP_JA_FP_SAVE_01}
 * 5. Store @p x1 and @p x2 at @p{x0}. @llrref{LLRQ_FP_JA_FP_SAVE_01}
 * 6. Return. @llrref{LLRQ_FP_JA_FP_SAVE_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void ja_fp_save(jet_fp_store_t *fp_store);
#else
    .globl ja_fp_save
    .type ja_fp_save, %function
ja_fp_save:
    stp q0, q1, [x0, #(0 * JA_FP_Q_SIZE)]
    stp q2, q3, [x0, #(2 * JA_FP_Q_SIZE)]
    stp q4, q5, [x0, #(4 * JA_FP_Q_SIZE)]
    stp q6, q7, [x0, #(6 * JA_FP_Q_SIZE)]
    stp q8, q9, [x0, #(8 * JA_FP_Q_SIZE)]
    stp q10, q11, [x0, #(10 * JA_FP_Q_SIZE)]
    stp q12, q13, [x0, #(12 * JA_FP_Q_SIZE)]
    stp q14, q15, [x0, #(14 * JA_FP_Q_SIZE)]
    stp q16, q17, [x0, #(16 * JA_FP_Q_SIZE)]
    stp q18, q19, [x0, #(18 * JA_FP_Q_SIZE)]
    stp q20, q21, [x0, #(20 * JA_FP_Q_SIZE)]
    stp q22, q23, [x0, #(22 * JA_FP_Q_SIZE)]
    stp q24, q25, [x0, #(24 * JA_FP_Q_SIZE)]
    stp q26, q27, [x0, #(26 * JA_FP_Q_SIZE)]
    stp q28, q29, [x0, #(28 * JA_FP_Q_SIZE)]
    stp q30, q31, [x0, #(30 * JA_FP_Q_SIZE)]
    mrs x1, fpcr
    mrs x2, fpsr
    add x0, x0, #JA_FP_STORE_FPCR
    stp x1, x2, [x0]
    ret
    .size ja_fp_save, . - ja_fp_save
#endif

/**
 * @funcname ja_fp_restore
 *
 * @description
 * Loads the floating point and SIMD registers of a user thread (q0 to q31,
 * FPCR and FPSR) from @p fp_store, where @p ja_fp_save() stored them.
 *
 * @params
 * @table
 * @row{fp_store, jet_fp_store_t *, [in] The area that holds the registers
 *   (in x0)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_FP_JA_FP_RESTORE_01}: @p ja_fp_restore() shall give q0 to
 *   q31, FPCR and FPSR the values stored in @p fp_store.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_THR_023, SRQ_JET_THR_024}
 *   @traces_to{LLRQ_FP_JA_FP_RESTORE_01}
 *
 * @llr
 * - @llrid{LLRQ_FP_JA_FP_RESTORE_01}: @p ja_fp_restore() shall load each
 *   pair qn and qn+1, n even from 0 to 30, from the offset n times
 *   @p{JA_FP_Q_SIZE} of @p fp_store, and FPCR and FPSR from the offset
 *   @p{JA_FP_STORE_FPCR}.
 *   @traced_from{HLRQ_FP_JA_FP_RESTORE_01}
 *
 * @design
 * 1. Load the registers q from @p fp_store, whose address is in @p{x0}:
 *    @llrref{LLRQ_FP_JA_FP_RESTORE_01}
 *    1. Load each pair @p qn and @p{qn+1}, n even from 0 to 30, from the
 *       offset n times @p{JA_FP_Q_SIZE} of @p fp_store, one ldp each.
 * 2. Add @p{JA_FP_STORE_FPCR} to @p x0 (the offset is beyond the range of
 *    ldp). @llrref{LLRQ_FP_JA_FP_RESTORE_01}
 * 3. Load @p x1 and @p x2 from @p{x0}. @llrref{LLRQ_FP_JA_FP_RESTORE_01}
 * 4. Write @p x1 to @p{fpcr}. @llrref{LLRQ_FP_JA_FP_RESTORE_01}
 * 5. Write @p x2 to @p{fpsr}. @llrref{LLRQ_FP_JA_FP_RESTORE_01}
 * 6. Return. @llrref{LLRQ_FP_JA_FP_RESTORE_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void ja_fp_restore(jet_fp_store_t *fp_store);
#else
    .globl ja_fp_restore
    .type ja_fp_restore, %function
ja_fp_restore:
    ldp q0, q1, [x0, #(0 * JA_FP_Q_SIZE)]
    ldp q2, q3, [x0, #(2 * JA_FP_Q_SIZE)]
    ldp q4, q5, [x0, #(4 * JA_FP_Q_SIZE)]
    ldp q6, q7, [x0, #(6 * JA_FP_Q_SIZE)]
    ldp q8, q9, [x0, #(8 * JA_FP_Q_SIZE)]
    ldp q10, q11, [x0, #(10 * JA_FP_Q_SIZE)]
    ldp q12, q13, [x0, #(12 * JA_FP_Q_SIZE)]
    ldp q14, q15, [x0, #(14 * JA_FP_Q_SIZE)]
    ldp q16, q17, [x0, #(16 * JA_FP_Q_SIZE)]
    ldp q18, q19, [x0, #(18 * JA_FP_Q_SIZE)]
    ldp q20, q21, [x0, #(20 * JA_FP_Q_SIZE)]
    ldp q22, q23, [x0, #(22 * JA_FP_Q_SIZE)]
    ldp q24, q25, [x0, #(24 * JA_FP_Q_SIZE)]
    ldp q26, q27, [x0, #(26 * JA_FP_Q_SIZE)]
    ldp q28, q29, [x0, #(28 * JA_FP_Q_SIZE)]
    ldp q30, q31, [x0, #(30 * JA_FP_Q_SIZE)]
    add x0, x0, #JA_FP_STORE_FPCR
    ldp x1, x2, [x0]
    msr fpcr, x1
    msr fpsr, x2
    ret
    .size ja_fp_restore, . - ja_fp_restore
#endif

/**
 * @funcname ja_fp_init
 *
 * @description
 * Gives the floating point and SIMD registers their initial state for a
 * user thread that hasn't used them: v0 to v31, FPCR (round to nearest,
 * no trap) and FPSR 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_FP_JA_FP_INIT_01}: @p ja_fp_init() shall set v0 to v31,
 *   FPCR and FPSR to 0.
 *   @traced_from{SRQ_JET_THR_013, SRQ_JET_THR_024}
 *   @traces_to{LLRQ_FP_JA_FP_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_FP_JA_FP_INIT_01}: @p ja_fp_init() shall set each of v0 to
 *   v31 to 0 with movi, and write the zero register to FPCR and FPSR.
 *   @traced_from{HLRQ_FP_JA_FP_INIT_01}
 *
 * @design
 * 1. Set @p v0 to @p v31 to 0, one movi each. @llrref{LLRQ_FP_JA_FP_INIT_01}
 * 2. Write @p xzr to @p{fpcr}. @llrref{LLRQ_FP_JA_FP_INIT_01}
 * 3. Write @p xzr to @p{fpsr}. @llrref{LLRQ_FP_JA_FP_INIT_01}
 * 4. Return. @llrref{LLRQ_FP_JA_FP_INIT_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void ja_fp_init(void);
#else
    .globl ja_fp_init
    .type ja_fp_init, %function
ja_fp_init:
    movi v0.2d, #0
    movi v1.2d, #0
    movi v2.2d, #0
    movi v3.2d, #0
    movi v4.2d, #0
    movi v5.2d, #0
    movi v6.2d, #0
    movi v7.2d, #0
    movi v8.2d, #0
    movi v9.2d, #0
    movi v10.2d, #0
    movi v11.2d, #0
    movi v12.2d, #0
    movi v13.2d, #0
    movi v14.2d, #0
    movi v15.2d, #0
    movi v16.2d, #0
    movi v17.2d, #0
    movi v18.2d, #0
    movi v19.2d, #0
    movi v20.2d, #0
    movi v21.2d, #0
    movi v22.2d, #0
    movi v23.2d, #0
    movi v24.2d, #0
    movi v25.2d, #0
    movi v26.2d, #0
    movi v27.2d, #0
    movi v28.2d, #0
    movi v29.2d, #0
    movi v30.2d, #0
    movi v31.2d, #0
    msr fpcr, xzr
    msr fpsr, xzr
    ret
    .size ja_fp_init, . - ja_fp_init
#endif
