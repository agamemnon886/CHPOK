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
 * Modified by Kirill Brazhnikov, 2026-10-31: GET_PARTITION_STATUS
 * converts the start condition to START_CONDITION_TYPE explicitly and
 * fills NUM_ASSIGNED_CORES.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the status
 * switches have a default clause and the status syscall is checked.
 * Modified by Kirill Brazhnikov, 2026-11-03: the parameters have the names of
 * the declarations in <arinc653/partition.h> (Rule 8.3).
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-13: the macros MAP_ERROR() and
 * MAP_ERROR_DEFAULT() are moved to libpok/include/arinc653/arincutils.h; the
 * two MAP() of GET_PARTITION_STATUS() are MAP_OPERATING_MODE() and
 * MAP_START_CONDITION(), in libpok/include/arinc653/arincutils.h.
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_partition_mode_e (was pok_partition_mode_t), pok_ret_e (was pok_ret_t).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: moved from libpok/arinc653/ to
 * libpok/libarinc653/; it includes <uapi/jetos_errno.h> for the POK_ERRNO_*
 * codes instead of <errno.h>, which is now the <errno.h> of POSIX.1-2024.
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed;
 * the services map the error numbers of POSIX that the kernel returns
 * (<errno.h>), instead of the POK_ERRNO_* codes, to the same return codes of
 * ARINC 653; the results of the kernel are int32_t instead of pok_ret_e. The
 * modifications are distributed under the POK licence (BSD-2-Clause, see
 * POK-LICENSE).
 */

/**
 * @file
 * ARINC 653 partition services: GET_PARTITION_STATUS and
 * SET_PARTITION_MODE.
 */

#include <config.h>

#ifdef POK_NEEDS_ARINC653_PARTITION

#include <arinc653/types.h>
#include <arinc653/partition.h>

#include <core/partition.h>

#include <errno.h>
#include <utils.h>
#include <core/assert_os.h>
#include <arinc653/arincutils.h>

/**
 * @funcname GET_PARTITION_STATUS
 *
 * @description
 * Returns the status of the partition (ARINC 653 service): its ID, period,
 * duration, lock level, operating mode, start condition and number of cores
 * (1).
 *
 * @params
 * @table
 * @row{PARTITION_STATUS, PARTITION_STATUS_TYPE *, [out] Where the status is
 *   stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_ret, int32_t, The kernel's result}
 * @row{core_status, pok_partition_status_t, The kernel's status}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p pok_current_partition_get_status() with the address of
 *    @p core_status, and store the result in @p core_ret.
 * 2. Check that @p{core_ret == EOK} holds (assert_os: stop otherwise).
 * 3. Set @p{PARTITION_STATUS->IDENTIFIER} to @p core_status.id.
 * 4. Set @p{PARTITION_STATUS->PERIOD} to @p core_status.period.
 * 5. Set @p{PARTITION_STATUS->DURATION} to @p core_status.duration.
 * 6. Set @p{PARTITION_STATUS->LOCK_LEVEL} to @p core_status.lock_level.
 * 7. Depending on @p{core_status.mode}:
 *    1. Case @p{MAP_OPERATING_MODE(POK_PARTITION_MODE_IDLE, IDLE)}:
 *       1. Use the macro @p MAP_OPERATING_MODE() with the arguments
 *          @p{POK_PARTITION_MODE_IDLE} and @p{IDLE}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_OPERATING_MODE(POK_PARTITION_MODE_NORMAL, NORMAL)}:
 *       1. Use the macro @p MAP_OPERATING_MODE() with the arguments
 *          @p{POK_PARTITION_MODE_NORMAL} and @p{NORMAL}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_OPERATING_MODE(POK_PARTITION_MODE_INIT_COLD, COLD_START)}:
 *       1. Use the macro @p MAP_OPERATING_MODE() with the arguments
 *          @p{POK_PARTITION_MODE_INIT_COLD} and @p{COLD_START}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_OPERATING_MODE(POK_PARTITION_MODE_INIT_WARM, WARM_START)}:
 *       1. Use the macro @p MAP_OPERATING_MODE() with the arguments
 *          @p{POK_PARTITION_MODE_INIT_WARM} and @p{WARM_START}.
 *       2. Leave the switch.
 *    5. Otherwise (default):
 *       1. Check that @p{FALSE} holds (assert_os: stop otherwise).
 *       2. Leave the switch.
 * 8. Depending on @p{core_status.start_condition}:
 *    1. Case @p{MAP_START_CONDITION(POK_START_CONDITION_PARTITION_RESTART,
 *       PARTITION_RESTART)}:
 *       1. Use the macro @p MAP_START_CONDITION() with the arguments
 *          @p{POK_START_CONDITION_PARTITION_RESTART} and @p{PARTITION_RESTART}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_START_CONDITION(POK_START_CONDITION_HM_MODULE_RESTART,
 *       HM_MODULE_RESTART)}:
 *       1. Use the macro @p MAP_START_CONDITION() with the arguments
 *          @p{POK_START_CONDITION_HM_MODULE_RESTART} and @p{HM_MODULE_RESTART}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_START_CONDITION(POK_START_CONDITION_HM_PARTITION_RESTART,
 *       HM_PARTITION_RESTART)}:
 *       1. Use the macro @p MAP_START_CONDITION() with the arguments
 *          @p{POK_START_CONDITION_HM_PARTITION_RESTART} and
 *          @p{HM_PARTITION_RESTART}.
 *       2. Leave the switch.
 *    4. Case @p{MAP_START_CONDITION(POK_START_CONDITION_NORMAL_START,
 *       NORMAL_START)}:
 *       1. Use the macro @p MAP_START_CONDITION() with the arguments
 *          @p{POK_START_CONDITION_NORMAL_START} and @p{NORMAL_START}.
 *       2. Leave the switch.
 *    5. Otherwise (default):
 *       1. Set @p{PARTITION_STATUS->START_CONDITION} to @p{NORMAL_START}.
 *       2. Leave the switch.
 * 9. Set @p{PARTITION_STATUS->NUM_ASSIGNED_CORES} to @p 1.
 * 10. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - pok_current_partition_get_status()
 * - assertion_os_fail()
 */
void GET_PARTITION_STATUS (PARTITION_STATUS_TYPE *PARTITION_STATUS,
                           RETURN_CODE_TYPE      *RETURN_CODE)
{
  pok_partition_status_t core_status;

  // Can't fail: core_status is a local object.
  int32_t core_ret = pok_current_partition_get_status(&core_status);
  assert_os(core_ret == EOK);

  PARTITION_STATUS->IDENTIFIER = core_status.id;
  PARTITION_STATUS->PERIOD = core_status.period;
  PARTITION_STATUS->DURATION = core_status.duration;
  PARTITION_STATUS->LOCK_LEVEL = core_status.lock_level;

  switch (core_status.mode) {
    MAP_OPERATING_MODE(POK_PARTITION_MODE_IDLE, IDLE);
    MAP_OPERATING_MODE(POK_PARTITION_MODE_NORMAL, NORMAL);
    MAP_OPERATING_MODE(POK_PARTITION_MODE_INIT_COLD, COLD_START);
    MAP_OPERATING_MODE(POK_PARTITION_MODE_INIT_WARM, WARM_START);
    default: assert_os(FALSE); break;   // the kernel has no other modes
  }

  switch (core_status.start_condition) {
    MAP_START_CONDITION(POK_START_CONDITION_PARTITION_RESTART,
                        PARTITION_RESTART);
    MAP_START_CONDITION(POK_START_CONDITION_HM_MODULE_RESTART,
                        HM_MODULE_RESTART);
    MAP_START_CONDITION(POK_START_CONDITION_HM_PARTITION_RESTART,
                        HM_PARTITION_RESTART);
    MAP_START_CONDITION(POK_START_CONDITION_NORMAL_START, NORMAL_START);
    default: PARTITION_STATUS->START_CONDITION = NORMAL_START; break;
  }

  // The kernel is single-core: each partition runs on one core.
  PARTITION_STATUS->NUM_ASSIGNED_CORES = 1;

  *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname SET_PARTITION_MODE
 *
 * @description
 * Sets the operating mode of the partition (ARINC 653 service).
 *
 * @params
 * @table
 * @row{OPERATING_MODE, OPERATING_MODE_TYPE, [in] The mode: IDLE, NORMAL,
 *   COLD_START or WARM_START.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, NO_ACTION, INVALID_MODE or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{core_mode, pok_partition_mode_e, The kernel's mode}
 * @row{core_ret, int32_t, The kernel's result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Depending on @p{OPERATING_MODE}:
 *    1. Case @p{IDLE}:
 *       1. Set @p core_mode to @p{POK_PARTITION_MODE_IDLE}.
 *       2. Leave the switch.
 *    2. Case @p{NORMAL}:
 *       1. Set @p core_mode to @p{POK_PARTITION_MODE_NORMAL}.
 *       2. Leave the switch.
 *    3. Case @p{COLD_START}:
 *       1. Set @p core_mode to @p{POK_PARTITION_MODE_INIT_COLD}.
 *       2. Leave the switch.
 *    4. Case @p{WARM_START}:
 *       1. Set @p core_mode to @p{POK_PARTITION_MODE_INIT_WARM}.
 *       2. Leave the switch.
 *    5. Otherwise (default):
 *       1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *       2. Return.
 * 2. Call @p pok_partition_set_mode_current() with the argument @p core_mode,
 *    and store the result in @p core_ret.
 * 3. Depending on @p{core_ret}:
 *    1. Case @p{MAP_ERROR(EOK, NO_ERROR)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments @p{EOK} and
 *          @p{NO_ERROR}.
 *       2. Leave the switch.
 *    2. Case @p{MAP_ERROR(EALREADY, NO_ACTION)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{EALREADY} and @p{NO_ACTION}.
 *       2. Leave the switch.
 *    3. Case @p{MAP_ERROR(EPERM, INVALID_MODE)}:
 *       1. Use the macro @p MAP_ERROR() with the arguments
 *          @p{EPERM} and @p{INVALID_MODE}.
 *       2. Leave the switch.
 *    4. Otherwise (default):
 *       1. Use the macro @p MAP_ERROR_DEFAULT() with the argument
 *          @p{INVALID_PARAM}.
 *       2. Leave the switch.
 *
 * @calls
 * - pok_partition_set_mode_current()
 */
void SET_PARTITION_MODE (OPERATING_MODE_TYPE OPERATING_MODE,
                         RETURN_CODE_TYPE *RETURN_CODE)
{
  pok_partition_mode_e core_mode;
  int32_t            core_ret;

   switch (OPERATING_MODE)
   {
      case IDLE:
         core_mode = POK_PARTITION_MODE_IDLE;
         break;

      case NORMAL:
         core_mode = POK_PARTITION_MODE_NORMAL;
         break;

      case COLD_START:
         core_mode = POK_PARTITION_MODE_INIT_COLD;
         break;

      case WARM_START:
         core_mode = POK_PARTITION_MODE_INIT_WARM;
         break;

      default:
         *RETURN_CODE = INVALID_PARAM;
         return;
   }

   core_ret = pok_partition_set_mode (core_mode);

   switch (core_ret) {
      MAP_ERROR(EOK, NO_ERROR);
      MAP_ERROR(EALREADY, NO_ACTION);
      MAP_ERROR(EPERM, INVALID_MODE);
      MAP_ERROR_DEFAULT(INVALID_PARAM);
   }
}

#endif
