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
 * The <stdarg.h> of C17 (XBD <stdarg.h>) for the kernel, the hypervisor, the
 * libraries and the partitions: the arguments of a function with a variable
 * number of them.
 *
 * A header that may define va_list but not the macros, <stdio.h>, defines
 * __need_va_list before it includes this one, which then defines only va_list.
 * The header can be included again for the rest.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <stdarg.h> header of the standard library (the kernel, the hypervisor, the
 * libraries and the partitions are built freestanding, without the system one
 * and without the compiler's own), so it defines the standard names, and takes
 * __need_va_list, a name reserved for the implementation, and its include guard
 * is a name reserved for the implementation, so that an application may use
 * every other name.
 *
 * MISRA C:2025 Rule 17.1 deviation (this header): it is <stdarg.h>, whose
 * macros the functions with a variable number of arguments use.
 *
 * MISRA C:2025 Dir 1.2 deviation (this header): va_list and the macros are the
 * compiler's built-in ones (__builtin_va_list, __builtin_va_start(), ...): only
 * the compiler knows how it passes the arguments, so C has no other way to
 * write them.
 */
#ifndef _JETOS_VA_LIST
#define _JETOS_VA_LIST
/**
 * @typename va_list
 *
 * @description
 * The arguments of a function with a variable number of them that va_arg() has
 * not given yet.
 */
typedef __builtin_va_list va_list;
#endif /* _JETOS_VA_LIST */

#ifdef __need_va_list
#undef __need_va_list
#else
#ifndef _JETOS_STDARG_H
#define _JETOS_STDARG_H

/**
 * @macroname va_start
 *
 * @description
 * Starts the traversal of the arguments of the function that uses it: va_arg()
 * then gives the first one after @p param. Each use has its va_end() in the
 * same function.
 *
 * @params_macro
 * @row{ap, @d{The object of type @p{va_list} to set.}}
 * @row{param, @d{The name of the last parameter before the variable ones.}}
 * @endtable
 */
#define va_start(ap, param) __builtin_va_start((ap), param)

/**
 * @macroname va_arg
 *
 * @description
 * The next argument, of the type @p type, which must be compatible with that of
 * the argument as it was passed (after the default argument promotions).
 *
 * @params_macro
 * @row{ap, @d{The object of type @p{va_list} that va_start() or va_copy()
 *   set.}}
 * @row{type, @d{The type of the argument.}}
 * @endtable
 */
#define va_arg(ap, type) __builtin_va_arg((ap), type)

/**
 * @macroname va_copy
 *
 * @description
 * Makes a copy of the state of a traversal, which goes on by itself. Each use
 * has its va_end() in the same function.
 *
 * @params_macro
 * @row{dest, @d{The object of type @p{va_list} to set.}}
 * @row{src, @d{The one to copy.}}
 * @endtable
 */
#define va_copy(dest, src) __builtin_va_copy((dest), (src))

/**
 * @macroname va_end
 *
 * @description
 * Ends the traversal that va_start() or va_copy() started.
 *
 * @params_macro
 * @row{ap, @d{The object of type @p{va_list}.}}
 * @endtable
 */
#define va_end(ap) __builtin_va_end((ap))

#endif /* _JETOS_STDARG_H */
#endif /* __need_va_list */
