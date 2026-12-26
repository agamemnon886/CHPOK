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
 * Modified by Kirill Brazhnikov, 2026-11-14: the types and macros are
 * documented; the member comments of the types shared with arm64 start with
 * x86_64:.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/include/arch/config.h (the code of the processor
 * architecture is in hypervisor/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the package has documents of its
 * own, so the definitions that arm64 has under the same names have a header in
 * each package.
 */

/*
 * x86_64 limits and serial ports (used by <hv/config.h> and the generated
 * VM table): the COM ports are the ISA serial ports, named by their base
 * I/O port.
 */

#ifndef HV_ARCH_CONFIG_H
#define HV_ARCH_CONFIG_H

// Limit of the CPU table; hvconfig.py checks it too.

/**
 * @macroname HV_MAX_CPUS
 *
 * @description
 * The size of the CPU table.
 */
#define HV_MAX_CPUS     16U

// Base I/O ports of the ISA serial ports.

/**
 * @macroname HV_PORT_COM1
 *
 * @description
 * The first serial port: its base I/O port.
 */
#define HV_PORT_COM1    0x3F8U

/**
 * @macroname HV_PORT_COM2
 *
 * @description
 * The second serial port: its base I/O port.
 */
#define HV_PORT_COM2    0x2F8U

/**
 * @macroname HV_PORT_COM3
 *
 * @description
 * The third serial port: its base I/O port.
 */
#define HV_PORT_COM3    0x3E8U

/**
 * @macroname HV_PORT_COM4
 *
 * @description
 * The fourth serial port: its base I/O port.
 */
#define HV_PORT_COM4    0x2E8U

#endif // HV_ARCH_CONFIG_H
