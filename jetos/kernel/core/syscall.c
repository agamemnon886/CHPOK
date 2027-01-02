/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2013-2014, 2016 ISPRAS
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * This file also incorporates work covered by POK License.
 * Copyright (c) 2007-2009 POK team
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: removed the
 * POK_SYSCALL_GET_BSP_INFO syscall (PowerPC only).
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: dispatches the
 * POK_SYSCALL_ERROR_REPORT_APPLICATION_MESSAGE syscall.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-01: dispatches the
 * POK_SYSCALL_ERROR_HANDLER_CONFIGURE syscall.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; discarded results are cast to void;
 * deviations are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the use of the
 * SYSCALL_ENTRY() parameter with ## is explained; the unused infos
 * parameter is cast to void; deviations are documented where a guideline
 * can't be followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro of the dispatcher is
 * moved to kernel/include/core/syscall.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t), pok_syscall_id_e (was pok_syscall_id_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: the function headers follow
 * outb() and inb(), which call x86_outb() and x86_inb().
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: the requirements and the design of
 * pok_core_syscall_internal() no longer describe the system calls under
 * POK_NEEDS_IO and POK_NEEDS_THREAD_SLEEP_UNTIL, which no configuration builds.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed:
 * the results of the kernel's services are EOK and the error numbers of POSIX
 * (<errno.h>) instead of the POK_ERRNO_* codes, and their type is int32_t
 * instead of pok_ret_e. the clock calls trace to the monotonic clock too
 * (SRQ_JET_TIME_009).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the wrappers of the syscalls
 * (<uapi/syscall_map_arinc.h>) aren't generated any more (comments).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the console write system call runs
 * with interrupts enabled, like the others (SYSCALL_ENTRY).
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: a requirement is traced from the
 * one of the clocks of the processes.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: a requirement is traced from the
 * one of the clock of the partition. The system calls
 * POK_SYSCALL_THREAD_SET_SCHEDPARAM, POK_SYSCALL_THREAD_SET_SCHEDPRIO and
 * POK_SYSCALL_MSECTION_WAIT_UNTIL. POK_SYSCALL_CLOCK_SETTIME.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: the system calls for shared memory
 * objects. The system calls for the sockets. Those for volumes and files.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: dispatches the
 * POK_SYSCALL_SHM_LOOK syscall.
 */

#include <config.h>

#include <asp/arch.h>
#include <types.h>
#include <libc.h>
#include <ioports.h>

#include <errno.h>
#include <core/debug.h>
#include <core/syscall.h>
#include <core/partition_arinc.h>
#include <core/thread.h>
#include <core/time.h>
#include <core/error.h>
#include <asp/memory.h>

#include <cons.h>
#include <core/port.h>

/**
 * @funcname unprotected_syscall
 *
 * @description
 * Runs a syscall implementation with preemption enabled, then returns to user
 * mode as the implementation leaves it.
 *
 * @params
 * @table
 * @row{f, int32_t (*)(const pok_syscall_args_t* args), [in] The syscall's
 *   wrapper.}
 * @row{args, const pok_syscall_args_t *, [in] The syscall's arguments.}
 * @endtable
 *
 * @return The syscall's result.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SYSCALL_UNPROTECTED_SYSCALL_01}: @p unprotected_syscall() shall
 *   run a system call with preemption enabled.
 *   @traced_from{SRQ_JET_SYS_006}
 *   @traces_to{LLRQ_SYSCALL_UNPROTECTED_SYSCALL_01}
 * - @hlrid{HLRQ_SYSCALL_UNPROTECTED_SYSCALL_02}: @p unprotected_syscall() shall
 *   prepare the return to the partition when the call is done, so that its
 *   events are handled first.
 *   @traced_from{SRQ_JET_SYS_007}
 *   @traces_to{LLRQ_SYSCALL_UNPROTECTED_SYSCALL_02}
 *
 * @llr
 * - @llrid{LLRQ_SYSCALL_UNPROTECTED_SYSCALL_01}: @p unprotected_syscall() shall
 *   call @p ja_preempt_enable() once and then the function @p f once with
 *   @p args.
 *   @traced_from{HLRQ_SYSCALL_UNPROTECTED_SYSCALL_01}
 * - @llrid{LLRQ_SYSCALL_UNPROTECTED_SYSCALL_02}: @p unprotected_syscall() shall
 *   then call @p pok_partition_return_user() once and return the result of
 *   @p f.
 *   @traced_from{HLRQ_SYSCALL_UNPROTECTED_SYSCALL_02}
 *
 * @design
 * 1. Call @p ja_preempt_enable(). @llrref{LLRQ_SYSCALL_UNPROTECTED_SYSCALL_01}
 * 2. Call the function @p f with the argument @p args, and store the result in
 *    @p ret. @llrref{LLRQ_SYSCALL_UNPROTECTED_SYSCALL_02}
 * 3. Call @p pok_partition_return_user().
 *    @llrref{LLRQ_SYSCALL_UNPROTECTED_SYSCALL_02}
 * 4. Return @p ret. @llrref{LLRQ_SYSCALL_UNPROTECTED_SYSCALL_02}
 *
 * @calls
 * - ja_preempt_enable()
 * - @p f() (indirect)
 * - pok_partition_return_user()
 */
static int32_t unprotected_syscall(
   int32_t (*f)(const pok_syscall_args_t* args),
   const pok_syscall_args_t*    args)
{
   int32_t ret;
   ja_preempt_enable();
   ret = f(args);
   pok_partition_return_user();
   return ret;
}

/**
 * @file
 * The kernel's syscall entry and dispatch: each syscall ID goes to its
 * implementation (written by Julien Delange for POK).
 */

/**
 * @funcname pok_core_syscall_internal
 *
 * @description
 * Dispatches a syscall by its ID: the clock and time syscalls
 * directly, the others through their wrappers (SYSCALL_ENTRY), and the address
 * translation syscalls. An unknown ID is an illegal request.
 *
 * @params
 * @table
 * @row{syscall_id, const pok_syscall_id_e, [in] The syscall's ID.}
 * @row{args, const pok_syscall_args_t *, [in] The syscall's arguments.}
 * @row{infos, const pok_syscall_info_t *, [in] The calling partition (not
 *   used).}
 * @endtable
 *
 * @return The syscall's result; EINVAL for an unknown ID.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_01}:
 *   @p pok_core_syscall_internal() shall run the service that the identifier of
 *   a system call names, with its arguments, and give its result, for each
 *   system call that the kernel is built with.
 *   @traced_from{SRQ_JET_SYS_001, SRQ_JET_SYS_003}
 *   @traces_to{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 * - @hlrid{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_02}: If @p syscall_id names
 *   no system call that the kernel is built with,
 *   @p pok_core_syscall_internal() shall raise the error
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST} of the calling partition and return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_JET_SYS_004}
 *   @traces_to{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_06}
 * - @hlrid{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_03}:
 *   @p pok_core_syscall_internal() shall handle the clock and time calls
 *   itself.
 *   @traced_from{SRQ_JET_TIME_002, SRQ_JET_TIME_007, SRQ_JET_TIME_003,
 *     SRQ_JET_TIME_009, SRQ_JET_TIME_011, SRQ_JET_TIME_013}
 *   @traces_to{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_02,
 *     LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_03}
 * - @hlrid{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_05}:
 *   @p pok_core_syscall_internal() shall run the console write call with
 *   preemption enabled, and give its result.
 *   @traced_from{SRQ_JET_CONS_001, SRQ_JET_CONS_011}
 *   @traces_to{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_01}
 * - @hlrid{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}:
 *   @p pok_core_syscall_internal() shall convert addresses of the calling
 *   partition between virtual and physical on request.
 *   @traced_from{SRQ_JET_MEM_011}
 *   @traces_to{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_05}
 *
 * @llr
 * - @llrid{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_01}: If @p syscall_id is
 *   @p{POK_SYSCALL_CONSWRITE} (built in with @p{POK_NEEDS_CONSOLE} or
 *   @p{POK_NEEDS_DEBUG}), @p pok_core_syscall_internal() shall return the
 *   result of @p unprotected_syscall() for the wrapper of that identifier
 *   (@p pok_syscall_wrapper_POK_SYSCALL_CONSWRITE()) and @p args.
 *   @traced_from{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_05}
 * - @llrid{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_02}: If @p syscall_id is
 *   @p{POK_SYSCALL_CLOCK_GETTIME} (built in with @p{POK_NEEDS_GETTICK}),
 *   @p pok_core_syscall_internal() shall return the result of
 *   @p pok_clock_gettime() for @p arg1 of @p args as a clock and @p arg2 of
 *   @p args as a user address.
 *   @traced_from{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_03}
 * - @llrid{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_03}: If @p syscall_id is
 *   @p{POK_SYSCALL_TIME}, @p pok_core_syscall_internal() shall return the
 *   result of @p jet_time() for @p arg1 of @p args as an address.
 *   @traced_from{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_03}
 * - @llrid{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}: If @p syscall_id is
 *   @p{POK_SYSCALL_CLOCK_SETTIME}, @p{POK_SYSCALL_THREAD_CREATE},
 *   @p{POK_SYSCALL_THREAD_SLEEP},
 *   @p{POK_SYSCALL_THREAD_PERIOD}, @p{POK_SYSCALL_THREAD_SUSPEND},
 *   @p{POK_SYSCALL_THREAD_STATUS}, @p{POK_SYSCALL_THREAD_DELAYED_START},
 *   @p{POK_SYSCALL_THREAD_SET_PRIORITY}, @p{POK_SYSCALL_THREAD_RESUME},
 *   @p{POK_SYSCALL_THREAD_SUSPEND_TARGET}, @p{POK_SYSCALL_THREAD_YIELD},
 *   @p{POK_SYSCALL_THREAD_SET_SCHEDPARAM},
 *   @p{POK_SYSCALL_THREAD_SET_SCHEDPRIO}, @p{POK_SYSCALL_THREAD_REPLENISH},
 *   @p{POK_SYSCALL_THREAD_STOP}, @p{POK_SYSCALL_THREAD_STOPSELF},
 *   @p{POK_SYSCALL_THREAD_FIND}, @p{POK_SYSCALL_RESCHED},
 *   @p{POK_SYSCALL_MSECTION_ENTER_HELPER}, @p{POK_SYSCALL_MSECTION_WAIT},
 *   @p{POK_SYSCALL_MSECTION_NOTIFY}, @p{POK_SYSCALL_MSECTION_WQ_NOTIFY},
 *   @p{POK_SYSCALL_MSECTION_WQ_SIZE}, @p{POK_SYSCALL_MSECTION_WAIT_UNTIL},
 *   @p{POK_SYSCALL_PARTITION_SET_MODE}, @p{POK_SYSCALL_PARTITION_GET_STATUS},
 *   @p{POK_SYSCALL_PARTITION_INC_LOCK_LEVEL},
 *   @p{POK_SYSCALL_PARTITION_DEC_LOCK_LEVEL},
 *   @p{POK_SYSCALL_ERROR_HANDLER_CREATE},
 *   @p{POK_SYSCALL_ERROR_HANDLER_CONFIGURE},
 *   @p{POK_SYSCALL_ERROR_RAISE_APPLICATION_ERROR}, @p{POK_SYSCALL_ERROR_GET},
 *   @p{POK_SYSCALL_ERROR_REPORT_APPLICATION_MESSAGE},
 *   @p{POK_SYSCALL_ERROR_RAISE_OS_ERROR},
 *   @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_CREATE},
 *   @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_WRITE},
 *   @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_READ},
 *   @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_ID},
 *   @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_STATUS},
 *   @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_CHECK},
 *   @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_CREATE},
 *   @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_SEND},
 *   @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_RECEIVE},
 *   @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_ID},
 *   @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_STATUS},
 *   @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_CLEAR},
 *   @p{POK_SYSCALL_MEMORY_BLOCK_GET_STATUS}, @p{POK_SYSCALL_SHM_OPEN},
 *   @p{POK_SYSCALL_SHM_TRUNCATE}, @p{POK_SYSCALL_SHM_MAP},
 *   @p{POK_SYSCALL_SHM_GET_STATUS}, @p{POK_SYSCALL_SHM_LOOK},
 *   @p{POK_SYSCALL_SOCKET_OPEN},
 *   @p{POK_SYSCALL_SOCKET_CLOSE}, @p{POK_SYSCALL_SOCKET_JOIN},
 *   @p{POK_SYSCALL_SOCKET_SEND}, @p{POK_SYSCALL_SOCKET_RECEIVE},
 *   @p{POK_SYSCALL_SOCKET_WAIT}, @p{POK_SYSCALL_SOCKET_SET_BUFFER},
 *   @p{POK_SYSCALL_VOLUME_GET_STATUS}, @p{POK_SYSCALL_FILE_OPEN},
 *   @p{POK_SYSCALL_FILE_CLOSE}, @p{POK_SYSCALL_FILE_READ},
 *   @p{POK_SYSCALL_FILE_WRITE}, @p{POK_SYSCALL_FILE_RESIZE},
 *   @p{POK_SYSCALL_FILE_SYNC}, @p{POK_SYSCALL_FILE_GET_STATUS},
 *   @p{POK_SYSCALL_FILE_READ_DIRECTORY}, @p{POK_SYSCALL_FILE_FIND},
 *   @p{POK_SYSCALL_FILE_MAKE_DIRECTORY}, @p{POK_SYSCALL_FILE_LINK},
 *   @p{POK_SYSCALL_FILE_REMOVE} or @p{POK_SYSCALL_FILE_RENAME} (each built in
 *   as the configuration enables it), @p pok_core_syscall_internal() shall
 *   return the result of @p unprotected_syscall() for the wrapper of that
 *   identifier (@p{pok_syscall_wrapper_<id>}) and @p args.
 *   @traced_from{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_01}
 * - @llrid{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_05}: If @p syscall_id is
 *   @p{POK_SYSCALL_MEM_VIRT_TO_PHYS} or @p{POK_SYSCALL_MEM_PHYS_TO_VIRT},
 *   @p pok_core_syscall_internal() shall return the result of
 *   @p pok_virt_to_phys() or @p pok_phys_to_virt(), in this order, for @p arg1
 *   of @p args.
 *   @traced_from{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 * - @llrid{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_06}: If @p syscall_id is none
 *   of these identifiers, @p pok_core_syscall_internal() shall call @p printf()
 *   with @p{"Tried to use syscall %%d\n"} and @p syscall_id (with
 *   @p{POK_NEEDS_DEBUG}), then @p pok_raise_error() with
 *   @p{POK_ERROR_ID_ILLEGAL_REQUEST}, @p{TRUE} and NULL, and return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_02}
 *
 * @design
 * 1. Depending on @p{syscall_id}:
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_01},
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_02},
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_03},
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04},
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_05},
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_06}
 *    1. Case @p{SYSCALL_ENTRY(POK_SYSCALL_CONSWRITE)}:
 *       @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_01}
 *       1. Use the macro @p SYSCALL_ENTRY() with the argument
 *          @p{POK_SYSCALL_CONSWRITE}.
 *       2. Leave the switch.
 *    2. Case @p{POK_SYSCALL_CLOCK_GETTIME}:
 *       @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_02}
 *       1. Call @p pok_clock_gettime() with the arguments
 *          @p{(clockid_t)args->arg1} and @p{(pok_time_t* JET_USER)args->arg2},
 *          and return its result.
 *       2. Leave the switch.
 *    3. Case @p{POK_SYSCALL_TIME}:
 *       @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_03}
 *       1. Call @p jet_time() with the argument @p{(time_t*)args->arg1}, and
 *          return its result.
 *    4. Case @p{SYSCALL_ENTRY(POK_SYSCALL_CLOCK_SETTIME)}:
 *       @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *       1. Use the macro @p SYSCALL_ENTRY() with the argument
 *          @p{POK_SYSCALL_CLOCK_SETTIME}.
 *       2. Leave the switch.
 *    5. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_CREATE)}:
 *       @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *       1. Use the macro @p SYSCALL_ENTRY() with the argument
 *          @p{POK_SYSCALL_THREAD_CREATE}.
 *       2. Leave the switch.
 *    6. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_SLEEP)}:
 *       @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *       1. Use the macro @p SYSCALL_ENTRY() with the argument
 *          @p{POK_SYSCALL_THREAD_SLEEP}.
 *       2. Leave the switch.
 *    7. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_PERIOD)}:
 *       @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *       1. Use the macro @p SYSCALL_ENTRY() with the argument
 *          @p{POK_SYSCALL_THREAD_PERIOD}.
 *       2. Leave the switch.
 *    8. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_SUSPEND)}:
 *       @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *       1. Use the macro @p SYSCALL_ENTRY() with the argument
 *          @p{POK_SYSCALL_THREAD_SUSPEND}.
 *       2. Leave the switch.
 *    9. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_STATUS)}:
 *       @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *       1. Use the macro @p SYSCALL_ENTRY() with the argument
 *          @p{POK_SYSCALL_THREAD_STATUS}.
 *       2. Leave the switch.
 *    10. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_DELAYED_START)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_DELAYED_START}.
 *        2. Leave the switch.
 *    11. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_SET_PRIORITY)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_SET_PRIORITY}.
 *        2. Leave the switch.
 *    12. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_RESUME)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_RESUME}.
 *        2. Leave the switch.
 *    13. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_SUSPEND_TARGET)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_SUSPEND_TARGET}.
 *        2. Leave the switch.
 *    14. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_YIELD)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_YIELD}.
 *        2. Leave the switch.
 *    15. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_SET_SCHEDPARAM)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_SET_SCHEDPARAM}.
 *        2. Leave the switch.
 *    16. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_SET_SCHEDPRIO)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_SET_SCHEDPRIO}.
 *        2. Leave the switch.
 *    17. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_REPLENISH)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_REPLENISH}.
 *        2. Leave the switch.
 *    18. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_STOP)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_STOP}.
 *        2. Leave the switch.
 *    19. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_STOPSELF)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_STOPSELF}.
 *        2. Leave the switch.
 *    20. Case @p{SYSCALL_ENTRY(POK_SYSCALL_THREAD_FIND)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_THREAD_FIND}.
 *        2. Leave the switch.
 *    21. Case @p{SYSCALL_ENTRY(POK_SYSCALL_RESCHED)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_RESCHED}.
 *        2. Leave the switch.
 *    22. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MSECTION_ENTER_HELPER)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MSECTION_ENTER_HELPER}.
 *        2. Leave the switch.
 *    23. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MSECTION_WAIT)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MSECTION_WAIT}.
 *        2. Leave the switch.
 *    24. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MSECTION_NOTIFY)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MSECTION_NOTIFY}.
 *        2. Leave the switch.
 *    25. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MSECTION_WQ_NOTIFY)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MSECTION_WQ_NOTIFY}.
 *        2. Leave the switch.
 *    26. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MSECTION_WQ_SIZE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MSECTION_WQ_SIZE}.
 *        2. Leave the switch.
 *    27. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MSECTION_WAIT_UNTIL)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MSECTION_WAIT_UNTIL}.
 *        2. Leave the switch.
 *    28. Case @p{SYSCALL_ENTRY(POK_SYSCALL_PARTITION_SET_MODE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_PARTITION_SET_MODE}.
 *        2. Leave the switch.
 *    29. Case @p{SYSCALL_ENTRY(POK_SYSCALL_PARTITION_GET_STATUS)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_PARTITION_GET_STATUS}.
 *        2. Leave the switch.
 *    30. Case @p{SYSCALL_ENTRY(POK_SYSCALL_PARTITION_INC_LOCK_LEVEL)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_PARTITION_INC_LOCK_LEVEL}.
 *        2. Leave the switch.
 *    31. Case @p{SYSCALL_ENTRY(POK_SYSCALL_PARTITION_DEC_LOCK_LEVEL)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_PARTITION_DEC_LOCK_LEVEL}.
 *        2. Leave the switch.
 *    32. Case @p{SYSCALL_ENTRY(POK_SYSCALL_ERROR_HANDLER_CREATE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_ERROR_HANDLER_CREATE}.
 *        2. Leave the switch.
 *    33. Case @p{SYSCALL_ENTRY(POK_SYSCALL_ERROR_HANDLER_CONFIGURE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_ERROR_HANDLER_CONFIGURE}.
 *        2. Leave the switch.
 *    34. Case @p{SYSCALL_ENTRY(POK_SYSCALL_ERROR_RAISE_APPLICATION_ERROR)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_ERROR_RAISE_APPLICATION_ERROR}.
 *        2. Leave the switch.
 *    35. Case @p{SYSCALL_ENTRY(POK_SYSCALL_ERROR_GET)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_ERROR_GET}.
 *        2. Leave the switch.
 *    36. Case @p{SYSCALL_ENTRY(POK_SYSCALL_ERROR_REPORT_APPLICATION_MESSAGE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_ERROR_REPORT_APPLICATION_MESSAGE}.
 *        2. Leave the switch.
 *    37. Case @p{SYSCALL_ENTRY(POK_SYSCALL_ERROR_RAISE_OS_ERROR)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_ERROR_RAISE_OS_ERROR}.
 *        2. Leave the switch.
 *    38. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_CREATE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_CREATE}.
 *        2. Leave the switch.
 *    39. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_WRITE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_WRITE}.
 *        2. Leave the switch.
 *    40. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_READ)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_READ}.
 *        2. Leave the switch.
 *    41. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_ID)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_ID}.
 *        2. Leave the switch.
 *    42. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_STATUS)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_STATUS}.
 *        2. Leave the switch.
 *    43. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_CHECK)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_SAMPLING_CHECK}.
 *        2. Leave the switch.
 *    44. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_CREATE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_CREATE}.
 *        2. Leave the switch.
 *    45. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_SEND)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_SEND}.
 *        2. Leave the switch.
 *    46. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_RECEIVE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_RECEIVE}.
 *        2. Leave the switch.
 *    47. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_ID)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_ID}.
 *        2. Leave the switch.
 *    48. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_STATUS)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_STATUS}.
 *        2. Leave the switch.
 *    49. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_CLEAR)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MIDDLEWARE_QUEUEING_CLEAR}.
 *        2. Leave the switch.
 *    50. Case @p{POK_SYSCALL_MEM_VIRT_TO_PHYS}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_05}
 *        1. Call @p pok_virt_to_phys() with the argument @p{args->arg1}, and
 *           return its result.
 *        2. Leave the switch.
 *    51. Case @p{POK_SYSCALL_MEM_PHYS_TO_VIRT}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_05}
 *        1. Call @p pok_phys_to_virt() with the argument @p{args->arg1}, and
 *           return its result.
 *        2. Leave the switch.
 *    52. Case @p{SYSCALL_ENTRY(POK_SYSCALL_MEMORY_BLOCK_GET_STATUS)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_MEMORY_BLOCK_GET_STATUS}.
 *        2. Leave the switch.
 *    53. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SHM_OPEN)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SHM_OPEN}.
 *        2. Leave the switch.
 *    54. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SHM_TRUNCATE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SHM_TRUNCATE}.
 *        2. Leave the switch.
 *    55. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SHM_MAP)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SHM_MAP}.
 *        2. Leave the switch.
 *    56. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SHM_GET_STATUS)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SHM_GET_STATUS}.
 *        2. Leave the switch.
 *    57. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SHM_LOOK)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SHM_LOOK}.
 *        2. Leave the switch.
 *    58. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SOCKET_OPEN)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SOCKET_OPEN}.
 *        2. Leave the switch.
 *    59. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SOCKET_CLOSE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SOCKET_CLOSE}.
 *        2. Leave the switch.
 *    60. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SOCKET_JOIN)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SOCKET_JOIN}.
 *        2. Leave the switch.
 *    61. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SOCKET_SEND)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SOCKET_SEND}.
 *        2. Leave the switch.
 *    62. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SOCKET_RECEIVE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SOCKET_RECEIVE}.
 *        2. Leave the switch.
 *    63. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SOCKET_WAIT)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SOCKET_WAIT}.
 *        2. Leave the switch.
 *    64. Case @p{SYSCALL_ENTRY(POK_SYSCALL_SOCKET_SET_BUFFER)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_SOCKET_SET_BUFFER}.
 *        2. Leave the switch.
 *    65. Case @p{SYSCALL_ENTRY(POK_SYSCALL_VOLUME_GET_STATUS)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_VOLUME_GET_STATUS}.
 *        2. Leave the switch.
 *    66. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_OPEN)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_OPEN}.
 *        2. Leave the switch.
 *    67. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_CLOSE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_CLOSE}.
 *        2. Leave the switch.
 *    68. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_READ)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_READ}.
 *        2. Leave the switch.
 *    69. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_WRITE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_WRITE}.
 *        2. Leave the switch.
 *    70. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_RESIZE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_RESIZE}.
 *        2. Leave the switch.
 *    71. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_SYNC)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_SYNC}.
 *        2. Leave the switch.
 *    72. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_GET_STATUS)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_GET_STATUS}.
 *        2. Leave the switch.
 *    73. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_READ_DIRECTORY)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_READ_DIRECTORY}.
 *        2. Leave the switch.
 *    74. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_FIND)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_FIND}.
 *        2. Leave the switch.
 *    75. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_MAKE_DIRECTORY)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_MAKE_DIRECTORY}.
 *        2. Leave the switch.
 *    76. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_LINK)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_LINK}.
 *        2. Leave the switch.
 *    77. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_REMOVE)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_REMOVE}.
 *        2. Leave the switch.
 *    78. Case @p{SYSCALL_ENTRY(POK_SYSCALL_FILE_RENAME)}:
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_04}
 *        1. Use the macro @p SYSCALL_ENTRY() with the argument
 *           @p{POK_SYSCALL_FILE_RENAME}.
 *        2. Leave the switch.
 *    79. Otherwise (default):
 *        @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_06}
 *        1. Call @p printf() with the arguments
 *           @p{"Tried to use syscall %%d\n"} and @p syscall_id.
 *        2. Call @p pok_raise_error() with the arguments
 *           @p{POK_ERROR_ID_ILLEGAL_REQUEST}, @p{TRUE} and @p NULL.
 *        3. Leave the switch.
 * 2. Return @p{EINVAL}. @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_06}
 *
 * @calls
 * - unprotected_syscall()
 * - pok_clock_gettime()
 * - jet_time()
 * - pok_virt_to_phys()
 * - pok_phys_to_virt()
 * - printf()
 * - pok_raise_error()
 */
/*
 * MISRA C:2025 Rule 11.4 and Rule 11.6 deviation: syscall arguments arrive in
 * registers as integers (pok_syscall_args_t) and are converted to the
 * pointer types of the implementations, here and in the wrappers. The
 * implementations check user pointers (see uaccess.h).
 */
static inline int32_t pok_core_syscall_internal (
                            const pok_syscall_id_e       syscall_id,
                            const pok_syscall_args_t*    args,
                            const pok_syscall_info_t*    infos)
{
   (void) infos;

   switch (syscall_id)
   {
#if defined (POK_NEEDS_CONSOLE) || defined (POK_NEEDS_DEBUG)
      SYSCALL_ENTRY(POK_SYSCALL_CONSWRITE)
#endif

#if defined POK_NEEDS_GETTICK
      case POK_SYSCALL_CLOCK_GETTIME:
         return pok_clock_gettime ((clockid_t)args->arg1,
                                   (pok_time_t* JET_USER)args->arg2);
         break;
#endif
      case POK_SYSCALL_TIME:
         return jet_time((time_t*)args->arg1);

      SYSCALL_ENTRY(POK_SYSCALL_CLOCK_SETTIME)

      SYSCALL_ENTRY(POK_SYSCALL_THREAD_CREATE)

#ifdef POK_NEEDS_THREAD_SLEEP
      SYSCALL_ENTRY(POK_SYSCALL_THREAD_SLEEP)
#endif

#ifdef POK_NEEDS_THREAD_SLEEP_UNTIL
      SYSCALL_ENTRY(POK_SYSCALL_THREAD_SLEEP_UNTIL)
#endif

      SYSCALL_ENTRY(POK_SYSCALL_THREAD_PERIOD)

#if defined (POK_NEEDS_THREAD_SUSPEND) || defined (POK_NEEDS_ERROR_HANDLING)
      SYSCALL_ENTRY(POK_SYSCALL_THREAD_SUSPEND)
#endif

   SYSCALL_ENTRY(POK_SYSCALL_THREAD_STATUS)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_DELAYED_START)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_SET_PRIORITY)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_RESUME)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_SUSPEND_TARGET)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_YIELD)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_SET_SCHEDPARAM)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_SET_SCHEDPRIO)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_REPLENISH)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_STOP)
   SYSCALL_ENTRY(POK_SYSCALL_THREAD_STOPSELF)

   SYSCALL_ENTRY(POK_SYSCALL_THREAD_FIND)

   SYSCALL_ENTRY(POK_SYSCALL_RESCHED)
   SYSCALL_ENTRY(POK_SYSCALL_MSECTION_ENTER_HELPER)
   SYSCALL_ENTRY(POK_SYSCALL_MSECTION_WAIT)
   SYSCALL_ENTRY(POK_SYSCALL_MSECTION_NOTIFY)
   SYSCALL_ENTRY(POK_SYSCALL_MSECTION_WQ_NOTIFY)
   SYSCALL_ENTRY(POK_SYSCALL_MSECTION_WQ_SIZE)
   SYSCALL_ENTRY(POK_SYSCALL_MSECTION_WAIT_UNTIL)

#ifdef POK_NEEDS_PARTITIONS
   SYSCALL_ENTRY(POK_SYSCALL_PARTITION_SET_MODE)
   SYSCALL_ENTRY(POK_SYSCALL_PARTITION_GET_STATUS)
   SYSCALL_ENTRY(POK_SYSCALL_PARTITION_INC_LOCK_LEVEL)
   SYSCALL_ENTRY(POK_SYSCALL_PARTITION_DEC_LOCK_LEVEL)
#endif

#ifdef POK_NEEDS_ERROR_HANDLING
   SYSCALL_ENTRY(POK_SYSCALL_ERROR_HANDLER_CREATE)
   SYSCALL_ENTRY(POK_SYSCALL_ERROR_HANDLER_CONFIGURE)
   SYSCALL_ENTRY(POK_SYSCALL_ERROR_RAISE_APPLICATION_ERROR)
   SYSCALL_ENTRY(POK_SYSCALL_ERROR_GET)
   SYSCALL_ENTRY(POK_SYSCALL_ERROR_REPORT_APPLICATION_MESSAGE)
#endif

   SYSCALL_ENTRY(POK_SYSCALL_ERROR_RAISE_OS_ERROR)

   /* Middleware syscalls */
#ifdef POK_NEEDS_PORTS_SAMPLING
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_CREATE)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_WRITE)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_READ)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_ID)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_STATUS)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_SAMPLING_CHECK)
#endif /* POK_NEEDS_PORTS_SAMPLING */


#ifdef POK_NEEDS_PORTS_QUEUEING
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_CREATE)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_SEND)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_RECEIVE)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_ID)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_STATUS)
   SYSCALL_ENTRY(POK_SYSCALL_MIDDLEWARE_QUEUEING_CLEAR)
#endif /* POK_NEEDS_PORTS_QUEUEING */

#ifdef POK_NEEDS_IO
      case POK_SYSCALL_INB:
         if ((args->arg1 < pok_partitions[infos->partition].io_min) ||
             (args->arg1 > pok_partitions[infos->partition].io_max))
         {
            return -EPERM;
         }
         else
         {
            return inb((uint16_t) args->arg1);
         }
         break;

      case POK_SYSCALL_OUTB:
         if ((args->arg1 < pok_partitions[infos->partition].io_min) ||
             (args->arg1 > pok_partitions[infos->partition].io_max))
         {
            return -EPERM;
         }
         else
         {
            outb((uint16_t) args->arg1, (uint8_t) args->arg2);
            return EOK;
         }
       break;
#endif /* POK_NEEDS_IO */

      //TODO rewrite this! This two syscall needs to return int32_t!
      case POK_SYSCALL_MEM_VIRT_TO_PHYS:
         return pok_virt_to_phys(args->arg1);
         break;
      case POK_SYSCALL_MEM_PHYS_TO_VIRT:
         return pok_phys_to_virt(args->arg1);
         break;

      SYSCALL_ENTRY(POK_SYSCALL_MEMORY_BLOCK_GET_STATUS)
     SYSCALL_ENTRY(POK_SYSCALL_SHM_OPEN)
     SYSCALL_ENTRY(POK_SYSCALL_SHM_TRUNCATE)
     SYSCALL_ENTRY(POK_SYSCALL_SHM_MAP)
     SYSCALL_ENTRY(POK_SYSCALL_SHM_GET_STATUS)
     SYSCALL_ENTRY(POK_SYSCALL_SHM_LOOK)

     SYSCALL_ENTRY(POK_SYSCALL_SOCKET_OPEN)
     SYSCALL_ENTRY(POK_SYSCALL_SOCKET_CLOSE)
     SYSCALL_ENTRY(POK_SYSCALL_SOCKET_JOIN)
     SYSCALL_ENTRY(POK_SYSCALL_SOCKET_SEND)
     SYSCALL_ENTRY(POK_SYSCALL_SOCKET_RECEIVE)
     SYSCALL_ENTRY(POK_SYSCALL_SOCKET_WAIT)
     SYSCALL_ENTRY(POK_SYSCALL_SOCKET_SET_BUFFER)

     SYSCALL_ENTRY(POK_SYSCALL_VOLUME_GET_STATUS)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_OPEN)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_CLOSE)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_READ)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_WRITE)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_RESIZE)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_SYNC)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_GET_STATUS)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_READ_DIRECTORY)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_FIND)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_MAKE_DIRECTORY)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_LINK)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_REMOVE)
     SYSCALL_ENTRY(POK_SYSCALL_FILE_RENAME)

      default:
       /*
        * Unrecognized system call ID.
        */
#ifdef POK_NEEDS_DEBUG
            (void) printf ("Tried to use syscall %d\n", syscall_id);
#endif
         pok_raise_error(POK_ERROR_ID_ILLEGAL_REQUEST, TRUE, NULL);
         break;
   }

   return EINVAL; // TODO: Unreachable?
}

/**
 * @funcname pok_core_syscall
 *
 * @description
 * The kernel's syscall entry (called by the architecture's trap handler): with
 * the GDB server, records the user stack and that the CPU is in the kernel
 * around the dispatch.
 *
 * @params
 * @table
 * @row{syscall_id, const pok_syscall_id_e, [in] The syscall's ID.}
 * @row{args, const pok_syscall_args_t *, [in] The syscall's arguments.}
 * @row{infos, const pok_syscall_info_t *, [in] The calling partition.}
 * @endtable
 *
 * @return The syscall's result.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{global_thread_stack, interrupt_frame *, The user stack pointer at the
 *   trap (GDB)}
 * @row{pok_in_user_space, volatile pok_bool_t, Whether the CPU runs user code
 *   (GDB)}
 * @endtable
 *
 * @locals
 * @table
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SYSCALL_POK_CORE_SYSCALL_01}: @p pok_core_syscall() shall be
 *   the entry of the kernel for a system call from the trap handler of the
 *   architecture, and give the result of the call.
 *   @traced_from{SRQ_JET_SYS_002, SRQ_JET_SYS_009}
 *   @traces_to{LLRQ_SYSCALL_POK_CORE_SYSCALL_01}
 * - @hlrid{HLRQ_SYSCALL_POK_CORE_SYSCALL_02}: @p pok_core_syscall() shall let
 *   the GDB server see, while a call runs, the stack of the partition and that
 *   the processor is in the kernel.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_SYSCALL_POK_CORE_SYSCALL_02}
 *
 * @llr
 * - @llrid{LLRQ_SYSCALL_POK_CORE_SYSCALL_01}: @p pok_core_syscall() shall
 *   return the result of @p pok_core_syscall_internal() for @p syscall_id,
 *   @p args and @p infos.
 *   @traced_from{HLRQ_SYSCALL_POK_CORE_SYSCALL_01}
 * - @llrid{LLRQ_SYSCALL_POK_CORE_SYSCALL_02}: With @p{POK_NEEDS_GDB},
 *   @p pok_core_syscall() shall set @p entry_sp_user of @p current_partition to
 *   @p global_thread_stack and @p pok_in_user_space to @p{FALSE} before that
 *   call, and @p pok_in_user_space to @p{TRUE} after it.
 *   @traced_from{HLRQ_SYSCALL_POK_CORE_SYSCALL_02}
 *
 * @design
 * 1. Set @p{current_partition->entry_sp_user} to @p global_thread_stack.
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_02}
 * 2. Set @p pok_in_user_space to @p{FALSE}.
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_02}
 * 3. Call @p pok_core_syscall_internal() with the arguments @p syscall_id,
 *    @p args and @p infos, and store the result in @p ret.
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_01}
 * 4. Set @p pok_in_user_space to @p{TRUE}.
 *    @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_02}
 * 5. Return @p ret. @llrref{LLRQ_SYSCALL_POK_CORE_SYSCALL_01}
 *
 * @calls
 * - pok_core_syscall_internal()
 */
int32_t pok_core_syscall (const pok_syscall_id_e       syscall_id,
                            const pok_syscall_args_t*    args,
                            const pok_syscall_info_t*    infos)
{
    int32_t ret;
#ifdef POK_NEEDS_GDB
    current_partition->entry_sp_user = global_thread_stack;
    pok_in_user_space = FALSE;
#endif

    ret = pok_core_syscall_internal(syscall_id, args, infos);

#ifdef POK_NEEDS_GDB
    pok_in_user_space = TRUE;
#endif

    return ret;
}
