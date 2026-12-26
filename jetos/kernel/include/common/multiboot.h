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
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: the alignment of the header,
 * MULTIBOOT_HEADER_ALIGN.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * include/common/multiboot.h; the comments name the files by their new places.
 */

/*
 * The Multiboot (version 1) header, by which a boot loader (QEMU's
 * -kernel) finds and loads an image: the kernel and the hypervisor both
 * start with one. The header is read by assembly code.
 *
 * The definitions were in jetos/csps/x86_64/src/entry.S and in
 * hypervisor/csps/x86_64/src/entry.S, each with its own copy.
 */

#ifndef JET_COMMON_MULTIBOOT_H
#define JET_COMMON_MULTIBOOT_H

/**
 * @macroname MULTIBOOT_MAGIC
 *
 * @description
 * The magic number of a Multiboot header.
 */
#define MULTIBOOT_MAGIC         0x1BADB002

/**
 * @macroname MULTIBOOT_LOAD_ADDRS
 *
 * @description
 * The flag of a Multiboot header: the load addresses of the image are
 * in the header (the a.out kludge).
 */
#define MULTIBOOT_LOAD_ADDRS    0x00010000

/**
 * @macroname MULTIBOOT_HEADER_ALIGN
 *
 * @description
 * The alignment of a Multiboot header, in bytes: 4.
 */
#define MULTIBOOT_HEADER_ALIGN  4

#endif /* JET_COMMON_MULTIBOOT_H */
