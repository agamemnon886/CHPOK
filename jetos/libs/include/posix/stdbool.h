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
 * The <stdbool.h> of C17 (XBD <stdbool.h>) for the kernel, the hypervisor, the
 * libraries and the partitions: the type bool and its values.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <stdbool.h> header of the standard library (the kernel, the hypervisor, the
 * libraries and the partitions are built freestanding, without the system one
 * and without the compiler's own), so it defines the standard names, and its
 * include guard is a name reserved for the implementation, so that an
 * application may use every other name.
 */
#ifndef _JETOS_STDBOOL_H
#define _JETOS_STDBOOL_H

/**
 * @macroname bool
 *
 * @description
 * The Boolean type of C, @p{_Bool}: an object of it holds 0 or 1.
 */
#define bool _Bool

/**
 * @macroname true
 *
 * @description
 * The value true of a @p{bool}: 1, also in a preprocessing directive.
 */
#define true 1

/**
 * @macroname false
 *
 * @description
 * The value false of a @p{bool}: 0, also in a preprocessing directive.
 */
#define false 0

/**
 * @macroname __bool_true_false_are_defined
 *
 * @description
 * 1: tells that @p{bool}, @p{true} and @p{false} are defined.
 */
#define __bool_true_false_are_defined 1

#endif /* _JETOS_STDBOOL_H */
