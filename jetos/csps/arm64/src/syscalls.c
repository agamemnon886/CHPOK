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
 * Modified by Kirill Brazhnikov, 2026-10-31: adapted from
 * kernel/arch/x86/syscalls.c for arm64.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t), pok_syscall_id_e (was pok_syscall_id_t).
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/syscalls.c (the CPU support packages are in kernel/csps).
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs. A system call whose arguments the
 * partition may not access returns POK_ERRNO_EFAULT (was POK_ERRNO_EINVAL), as
 * for the other bad addresses.
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e. The
 * modifications are distributed under the POK licence (BSD-2-Clause, see
 * POK-LICENSE). Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators.
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/arm64/syscalls.c; the comments name the files by their new
 * places.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the syscall that ends a signal.
 */

/**
 * @file
 * System calls on arm64: the handler of svc from user space.
 */

#include <core/debug.h>
#include <core/signal.h>
#include <core/syscall.h>
#include <core/uaccess.h>

#include "interrupt.h"

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
 * helpers return the kernel address of user memory as a pointer to void,
 * which is converted to the type of the object the user passed.
 */

/**
 * @funcname process_syscall
 *
 * @description
 * Performs a syscall (from ja_exception_sync_user()). The convention (see
 * jetos/libs/libcore/arm64/syscall.c) is svc \#0 with the syscall ID in x0 and
 * the address of its pok_syscall_args_t in x1; the result is returned in x0.
 *
 * The syscall that ends a signal is made here: it gets the address of a
 * jet_signal_context_t in place of that of the arguments, and changes all
 * registers of the process.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{syscall_args, pok_syscall_args_t *, The arguments, at their kernel
 *   address}
 * @row{syscall_args_user, pok_syscall_args_t *, The arguments, at their user
 *   address}
 * @row{syscall_id, pok_syscall_id_e, The syscall ID}
 * @row{syscall_info, pok_syscall_info_t, Information about the caller (not
 *   used)}
 * @row{syscall_ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01}: @p process_syscall() shall
 *   take a system call from the supervisor call instruction: the identifier in
 *   x0 and the address of the arguments in x1, and give the result back in x0.
 *   @traced_from{SRQ_JET_SYS_002, SRQ_JET_SYS_009, SRQ_JET_SYS_003}
 *   @traces_to{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}
 * - @hlrid{HLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}: @p process_syscall() shall
 *   refuse arguments that the partition may not access with
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_SYS_005, SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01}
 * - @hlrid{HLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_03}: If the system call is the
 *   one that ends a signal, @p process_syscall() shall give the process the
 *   registers that it had when it was interrupted.
 *   @traced_from{SRQ_JET_SIG_006}
 *   @traces_to{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_03}
 * - @hlrid{HLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_04}: If the process has given no
 *   valid registers for that, @p process_syscall() shall give the error back in
 *   x0.
 *   @traced_from{SRQ_JET_SIG_006, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_04}
 *
 * @llr
 * - @llrid{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01}: If the identifier in
 *   @p{x[0]} of @p frame is not @p{POK_SYSCALL_SIGNAL_RETURN} and
 *   @p jet_user_to_kernel_typed() gives NULL for the address in @p{x[1]} of
 *   @p frame, @p process_syscall() shall set @p{x[0]} of @p frame to
 *   @p{EFAULT}, sign-extended to 64 bits, without calling
 *   @p pok_core_syscall().
 *   @traced_from{HLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}
 * - @llrid{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}: If the identifier in
 *   @p{x[0]} of @p frame is not @p{POK_SYSCALL_SIGNAL_RETURN} and
 *   @p jet_user_to_kernel_typed() gives an address other than NULL for the
 *   address in @p{x[1]} of @p frame, @p process_syscall() shall call
 *   @p pok_core_syscall() once with the identifier in @p{x[0]} of @p frame,
 *   that address and the address of a @p{pok_syscall_info_t} whose
 *   @p partition, @p base_addr and @p thread are 0, and set @p{x[0]} of
 *   @p frame to its result, sign-extended to 64 bits.
 *   @traced_from{HLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01}
 * - @llrid{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_03}: If the identifier in
 *   @p{x[0]} of @p frame is @p{POK_SYSCALL_SIGNAL_RETURN}, and
 *   @p jet_signal_return() returns @p{EOK} for @p frame and the address in
 *   @p{x[1]} of @p frame, @p process_syscall() shall not change @p frame after
 *   that.
 *   @traced_from{HLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_03}
 * - @llrid{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_04}: If the identifier is
 *   @p{POK_SYSCALL_SIGNAL_RETURN}, and @p jet_signal_return() does not return
 *   @p{EOK}, @p process_syscall() shall set @p{x[0]} of @p frame to its result,
 *   sign-extended to 64 bits.
 *   @traced_from{HLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_04}
 *
 * @design
 * 1. Set @p syscall_info.partition to @p 0.
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}
 * 2. Set @p syscall_info.base_addr to @p 0.
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}
 * 3. Set @p syscall_info.thread to @p 0.
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}
 * 4. Set @p syscall_id to @p{(pok_syscall_id_e) frame->x[0]}.
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01},
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02},
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_03},
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_04}
 * 5. If @p syscall_id is equal to @p{POK_SYSCALL_SIGNAL_RETURN}:
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_03},
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_04}
 *    1. Call @p jet_signal_return() with the arguments @p frame and
 *       @p{(const jet_signal_context_t*)frame->x[1]}, and store the result in
 *       @p syscall_ret.
 *    2. If @p syscall_ret is equal to @p{EOK}:
 *       @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_03},
 *       @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_04}
 *       1. Return. @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_03}
 * 6. Otherwise: @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01},
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}
 *    1. Set @p syscall_args_user to @p{(void*)frame->x[1]}.
 *       @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01},
 *       @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}
 *    2. Set @p syscall_args to @p{jet_user_to_kernel_typed(syscall_args_user)}.
 *       @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01},
 *       @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}
 *    3. If @p syscall_args is NULL:
 *       @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01}
 *       1. Set @p syscall_ret to @p{EFAULT}.
 *    4. Otherwise: @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02}
 *       1. Call @p pok_core_syscall() with the arguments @p syscall_id,
 *          @p syscall_args and the address of @p syscall_info, and store the
 *          result in @p syscall_ret.
 * 7. Set @p{frame->x[0]} to @p{(uint64_t)(int64_t)syscall_ret}.
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_01},
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_02},
 *    @llrref{LLRQ_SYSCALLS_ARM64_PROCESS_SYSCALL_04}
 *
 * @calls
 * - jet_signal_return()
 * - jet_user_to_kernel()
 * - pok_core_syscall()
 */
void process_syscall(interrupt_frame* frame)
{
   pok_syscall_info_t   syscall_info;
   int32_t            syscall_ret;
   pok_syscall_args_t*  syscall_args;
   pok_syscall_id_e     syscall_id;

   syscall_info.partition = 0; // Has no sence with new scheduler
   syscall_info.base_addr = 0; // Has no sence with new scheduler
   syscall_info.thread = 0; // Has no sence with new scheduler

   syscall_id = (pok_syscall_id_e) frame->x[0];

   if(syscall_id == POK_SYSCALL_SIGNAL_RETURN)
   {
      /* MISRA C:2025 Rule 11.4 deviation: the user-space address of the context
       * is passed in the register for that of the arguments. */
      syscall_ret = jet_signal_return(frame,
         (const jet_signal_context_t* JET_USER)frame->x[1]);
      if(syscall_ret == EOK)
      {
         return; // The registers are those of the context now.
      }
   }
   else
   {
      /* MISRA C:2025 Rule 11.6 deviation: the user-space address of the
       * arguments is passed in a register. */
      pok_syscall_args_t* JET_USER syscall_args_user = (void*)frame->x[1];
      // Get kernel address of them.
      syscall_args = jet_user_to_kernel_typed(syscall_args_user);
      if(syscall_args == NULL)
      {
         syscall_ret = EFAULT;
      }
      else
      {
         syscall_ret = pok_core_syscall(syscall_id, syscall_args,
            &syscall_info);
      }
   }

   frame->x[0] = (uint64_t)(int64_t)syscall_ret;
}
