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
 * The <iso646.h> of C17 (XBD <iso646.h>) for the kernel, the hypervisor, the
 * libraries and the partitions: names for the operators whose characters some
 * keyboards don't have.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <iso646.h> header of the standard library (the kernel, the hypervisor, the
 * libraries and the partitions are built freestanding, without the system one
 * and without the compiler's own), so it defines the standard names, and its
 * include guard is a name reserved for the implementation, so that an
 * application may use every other name.
 */
#ifndef _JETOS_ISO646_H
#define _JETOS_ISO646_H

/** @name Names of the operators
 *
 * Each macro stands for the operator that its description names.
 * @{ */

/**
 * @macroname and
 *
 * @description
 * The operator of the logical AND.
 */
#define and &&

/**
 * @macroname and_eq
 *
 * @description
 * The operator of the bitwise AND with assignment.
 */
#define and_eq &=

/**
 * @macroname bitand
 *
 * @description
 * The operator of the bitwise AND.
 */
#define bitand &

/**
 * @macroname bitor
 *
 * @description
 * The operator of the bitwise OR.
 */
#define bitor |

/**
 * @macroname compl
 *
 * @description
 * The operator of the bitwise complement.
 */
#define compl ~

/**
 * @macroname not
 *
 * @description
 * The operator of the logical negation.
 */
#define not !

/**
 * @macroname not_eq
 *
 * @description
 * The operator of the inequality.
 */
#define not_eq !=

/**
 * @macroname or
 *
 * @description
 * The operator of the logical OR.
 */
#define or ||

/**
 * @macroname or_eq
 *
 * @description
 * The operator of the bitwise OR with assignment.
 */
#define or_eq |=

/**
 * @macroname xor
 *
 * @description
 * The operator of the bitwise exclusive OR.
 */
#define xor ^

/**
 * @macroname xor_eq
 *
 * @description
 * The operator of the bitwise exclusive OR with assignment.
 */
#define xor_eq ^=

/** @} */

#endif /* _JETOS_ISO646_H */
