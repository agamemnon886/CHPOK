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
 * Created by julien on Wed Jan 21 23:07:15 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: includes
 * <core/kernel.h>, which declares the functions defined here.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * Restart and stop of the whole kernel (error handling); not implemented.
 */

#include <config.h>
#include <core/kernel.h>

#ifdef POK_NEEDS_ERROR_HANDLING

/**
 * @funcname pok_kernel_restart
 *
 * @description
 * Restarts the kernel, as an error handling action of the module. Not
 * implemented: it does nothing.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_KERNEL_POK_KERNEL_RESTART_01}: @p pok_kernel_restart() shall do
 *   nothing: the module restart of the health monitor is made by the module
 *   error handling, not by this function.
 *   @traced_from{SRQ_JET_HM_003}
 *   @traces_to{LLRQ_KERNEL_POK_KERNEL_RESTART_01}
 *
 * @llr
 * - @llrid{LLRQ_KERNEL_POK_KERNEL_RESTART_01}: @p pok_kernel_restart() shall
 *   return without any effect.
 *   @traced_from{HLRQ_KERNEL_POK_KERNEL_RESTART_01}
 *
 * @design
 * 1. Do nothing. @llrref{LLRQ_KERNEL_POK_KERNEL_RESTART_01}
 *
 * @calls
 * None.
 */
void pok_kernel_restart (void)
{
   /*
    * Needs to be implemented
    */
}

/**
 * @funcname pok_kernel_stop
 *
 * @description
 * Stops the kernel, as an error handling action of the module. Not implemented:
 * it does nothing.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_KERNEL_POK_KERNEL_STOP_01}: @p pok_kernel_stop() shall do
 *   nothing: the shutdown of the module by the health monitor is made by the
 *   module error handling, not by this function.
 *   @traced_from{SRQ_JET_HM_003}
 *   @traces_to{LLRQ_KERNEL_POK_KERNEL_STOP_01}
 *
 * @llr
 * - @llrid{LLRQ_KERNEL_POK_KERNEL_STOP_01}: @p pok_kernel_stop() shall return
 *   without any effect.
 *   @traced_from{HLRQ_KERNEL_POK_KERNEL_STOP_01}
 *
 * @design
 * 1. Do nothing. @llrref{LLRQ_KERNEL_POK_KERNEL_STOP_01}
 *
 * @calls
 * None.
 */
void pok_kernel_stop (void)
{
   /*
    * Needs to be implemented
    */
}
#endif
