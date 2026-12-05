/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * boards/x86-qemu/pit.h to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros of
 * boards/x86_64-qemu/pit.c are moved here.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/x86_64-qemu/pit.h (the board support packages are in kernel/bsps);
 * port B is in include/bsps/x86_64-qemu/dev/i8254.h, shared with the
 * hypervisor.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#ifndef POK_X86_QEMU_PIT_H
#define POK_X86_QEMU_PIT_H

/* System control port B, which the hypervisor uses too. */
#include <dev/i8254.h>

/** @prototypes */
void pok_x86_qemu_timer_init (void);
/** @endprototypes */

/**
 * @macroname OSCILLATOR_RATE
 *
 * @description
 * The oscillation rate of x86 clock: the input frequency of the 8254 PIT,
 * in Hz.
 */
#define OSCILLATOR_RATE 1193180U

/**
 * @macroname PIT_BASE
 *
 * @description
 * The I/O port of the 8254 PIT's channel 0; channel 2 is at PIT_BASE + 2
 * and the mode/command register at PIT_BASE + 3.
 */
#define PIT_BASE 0x40

/**
 * @name Port B
 * Port 0x61: PIT channel 2 gate (bit 0), speaker (bit 1), channel 2 output
 * (bit 5).
 * @{
 */

/** @} */

/**
 * @macroname CALIBRATION_PIT_TICKS
 *
 * @description
 * Duration of TSC calibration (in PIT ticks, at most 0xffff): 50 ms.
 */
#define CALIBRATION_PIT_TICKS (OSCILLATOR_RATE / 20U)

#endif /* !__POK_X86_PIT_H_ */

