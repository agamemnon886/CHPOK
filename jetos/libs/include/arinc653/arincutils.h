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
 * Created by matias on Wed May 04 09:34:13 2012 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros of
 * libpok/arinc653/error.c, partition.c, process.c, queueing.c, sampling.c and
 * time.c are moved here; an include guard is added.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 * Modified by Kirill Brazhnikov, 2026-12-26: CHECK_PROCESS_ID() refuses every
 * number that can't be a process of the partition, not only 0. The
 * modifications are distributed under the POK licence (BSD-2-Clause, see
 * POK-LICENSE).
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

#ifndef LIBJET_ARINC_ARINCUTILS_H
#define LIBJET_ARINC_ARINCUTILS_H

#include <config.h>

#ifdef POK_NEEDS_ARINC653_PROCESS

#include <arinc653/process.h>

/*
 * Struct for save data
 * NAME => Not use by pok
 * BASE_PRIORITY => This value, in pok, is modified. Here we save the base value
 */
/**
 * @typename ARINC_ATTRIBUTE
 *
 * @description
 * The attributes of a process that the kernel doesn't keep, saved by
 * libarinc653: the kernel changes the priority of a thread, so the base
 * priority is saved here.
 */
typedef struct {
  PROCESS_NAME_TYPE       NAME; /**< The name of the process (not used). */
  /**
   * The base priority of the process.
   */
  PRIORITY_TYPE           BASE_PRIORITY;
  /**
   * The size of the stack of the process.
   */
  STACK_SIZE_TYPE         STACK_SIZE;
} ARINC_ATTRIBUTE;

#endif

/**
 * @macroname MAP_ERROR
 *
 * @description
 * A case of a switch on a kernel result: for the result @p from, sets
 * @p{*RETURN_CODE} (the return code of the service, a parameter of the function
 * that uses the macro) to @p to and leaves the switch.
 *
 * Each MAP_ERROR()/MAP_ERROR_DEFAULT() expands to a whole switch-clause ending
 * with break (MISRA C:2025 Rule 16.3); cppcheck's MISRA addon doesn't see the
 * break inside the macro and reports these switches by mistake.
 *
 * @params_macro
 * @row{from, @d{The kernel result (EOK or an error number).}}
 * @row{to, @d{The return code.}}
 * @endtable
 */
#define MAP_ERROR(from, to) case (from): *RETURN_CODE = (to); break

/**
 * @macroname MAP_ERROR_DEFAULT
 *
 * @description
 * The default case of a switch on a kernel result: sets @p{*RETURN_CODE} to
 * @p to and leaves the switch (see MAP_ERROR()).
 *
 * @params_macro
 * @row{to, @d{The return code.}}
 * @endtable
 */
#define MAP_ERROR_DEFAULT(to) default: *RETURN_CODE = (to); break

/**
 * @macroname MAP_ERROR_CODE
 *
 * @description
 * A case of the switch of error_pok_to_arinc(): for the kernel error kind
 * @p from, returns the error code @p to.
 *
 * @params_macro
 * @row{from, @d{The kernel error kind (POK_ERROR_KIND_*).}}
 * @row{to, @d{The ARINC 653 error code.}}
 * @endtable
 */
#define MAP_ERROR_CODE(from, to) case (from): return (to)

/**
 * @macroname MAP_OPERATING_MODE
 *
 * @description
 * A case of the switch on the kernel's mode of the partition in
 * GET_PARTITION_STATUS(): for the mode @p from, sets
 * @p{PARTITION_STATUS->OPERATING_MODE} to @p to and leaves the switch.
 *
 * @params_macro
 * @row{from, @d{The kernel's mode (POK_PARTITION_MODE_*).}}
 * @row{to, @d{The ARINC 653 operating mode.}}
 * @endtable
 */
#define MAP_OPERATING_MODE(from, to) \
    case (from): PARTITION_STATUS->OPERATING_MODE = (to); break

/**
 * @macroname MAP_START_CONDITION
 *
 * @description
 * A case of the switch on the kernel's start condition of the partition in
 * GET_PARTITION_STATUS(): for the condition @p from, sets
 * @p{PARTITION_STATUS->START_CONDITION} to @p to and leaves the switch.
 *
 * @params_macro
 * @row{from, @d{The kernel's start condition (POK_START_CONDITION_*).}}
 * @row{to, @d{The ARINC 653 start condition.}}
 * @endtable
 */
#define MAP_START_CONDITION(from, to) \
    case (from): PARTITION_STATUS->START_CONDITION = (to); break

/**
 * @macroname CHECK_PROCESS_ID
 *
 * @description
 * Returns from the service with @p{*RETURN_CODE} set to INVALID_PARAM if
 * @p PROCESS_ID (a parameter of the function that uses the macro) can't be a
 * process of the partition: it is less than 1, or greater than the number of
 * its threads. This has to be checked before the identifier becomes a thread ID
 * of the kernel, which has 8 bits: a number that is too large by 256 would
 * stand for another process. Whether the process exists is checked by the
 * kernel.
 */
#define CHECK_PROCESS_ID() \
    if ((PROCESS_ID < 1) \
        || (PROCESS_ID > (PROCESS_ID_TYPE)kshd.max_n_threads)) { \
        *RETURN_CODE = INVALID_PARAM; \
        return; \
    }

/**
 * @macroname MAP_STATUS
 *
 * @description
 * A case of the switch on the kernel's state of the process in
 * GET_PROCESS_STATUS(): for the state @p from, sets
 * @p{PROCESS_STATUS->PROCESS_STATE} to @p to and leaves the switch.
 *
 * @params_macro
 * @row{from, @d{The kernel's state (POK_STATE_*).}}
 * @row{to, @d{The ARINC 653 process state.}}
 * @endtable
 */
#define MAP_STATUS(from, to) \
    case (from): PROCESS_STATUS->PROCESS_STATE = (to); break

/**
 * @macroname MAP_TIME_ERROR
 *
 * @description
 * A case of a switch on a kernel result in the time services: for the result
 * @p from, sets @p{*return_code} (the return code of the service, a parameter
 * of
 * the function that uses the macro) to @p to and leaves the switch.
 *
 * Each MAP_TIME_ERROR()/MAP_TIME_ERROR_DEFAULT() expands to a whole
 * switch-clause ending with break (MISRA C:2025 Rule 16.3); cppcheck's MISRA
 * addon doesn't see the break inside the macro and reports these switches by
 * mistake.
 *
 * @params_macro
 * @row{from, @d{The kernel result (EOK or an error number).}}
 * @row{to, @d{The return code.}}
 * @endtable
 */
#define MAP_TIME_ERROR(from, to) case (from): *return_code = (to); break

/**
 * @macroname MAP_TIME_ERROR_DEFAULT
 *
 * @description
 * The default case of a switch on a kernel result in the time services: sets
 * @p{*return_code} to @p to and leaves the switch (see MAP_TIME_ERROR()).
 *
 * @params_macro
 * @row{to, @d{The return code.}}
 * @endtable
 */
#define MAP_TIME_ERROR_DEFAULT(to) default: *return_code = (to); break

#endif /* LIBJET_ARINC_ARINCUTILS_H */
