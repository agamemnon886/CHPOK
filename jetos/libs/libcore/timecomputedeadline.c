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
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
 * Modified by Kirill Brazhnikov, 2026-11-19: the design of
 * pok_time_compute_deadline() is None.: it is compiled only with
 * POK_NEEDS_TIME, which no configuration defines.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The file is moved from libpok/core/ to libpok/libcore/.
 * Modified by Kirill Brazhnikov, 2026-12-06: it includes <uapi/jetos_errno.h>
 * for the POK_ERRNO_* codes instead of <errno.h>, which is now the <errno.h>
 * of POSIX.1-2024.
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed:
 * the results of the kernel's services are EOK and the error numbers of POSIX
 * (<errno.h>) instead of the POK_ERRNO_* codes, and their type is int32_t
 * instead of pok_ret_e.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * pok_time_compute_deadline() of the old POK interface (not built: the
 * generated code configuration always has
 * POK_CONFIG_OPTIMIZE_FOR_GENERATED_CODE).
 */

#include <config.h>

#ifndef POK_CONFIG_OPTIMIZE_FOR_GENERATED_CODE

#ifdef POK_NEEDS_TIME
#include <errno.h>
#include <types.h>
#include <core/time.h>

/**
 * @funcname pok_time_compute_deadline
 *
 * @description
 * Computes a deadline from now: the current time plus a relative time.
 *
 * @params
 * @table
 * @row{relative, const pok_time_t, [in] The relative time.}
 * @row{absolute, pok_time_t *, [out] Where the deadline is stored.}
 * @endtable
 *
 * @return EOK, or EINVAL if the time can't be read.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * None.
 *
 * @calls
 * - pok_time_gettick()
 */
int32_t pok_time_compute_deadline (const pok_time_t relative,
    pok_time_t* absolute)
{
   if (pok_time_gettick (absolute) != EOK)
   {
      return (EINVAL);
   }
   *absolute = *absolute + relative;
   return EOK;
}

#endif

#endif /* POK_CONFIG_OPTIMIZE_FOR_GENERATED_CODE */

