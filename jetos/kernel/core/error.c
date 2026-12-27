/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-10-31: the module-level RESET
 * action gives every partition start condition HM_MODULE_RESTART; module
 * RESET and SHUTDOWN are reported on the console.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; the default
 * multi-partition HM table gives SHUTDOWN for every error ID (only the
 * first one of each state was set, the others were IGNORE).
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro of the default HM
 * multi-partition table is moved to kernel/include/core/error.h (it is no
 * longer undefined after the table); pok_error_module_action_table_t is renamed
 * pok_error_hm_module_t, pok_error_level_selector_t is renamed
 * pok_error_levels_t (names too long for the tables of the documentation).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: pok_raise_error() restores the
 * state of preemption and of the local preemption of the partition when the
 * error processing of the partition returns, instead of choosing the state from
 * the local preemption flag.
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
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator; the last clause of a switch ends with break, not with a
 * call that doesn't return.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the shutdown of the module writes
 * the output buffer of the main console, and then its message directly.
 */

/**
 * @file
 * Health monitoring at the module level: an error is a module-level error
 * (handled by the module HM table: ignore, reset or shut down the module) or
 * a partition-level error (handed to the partition).
 */


#include <core/error.h>
#include <core/sched.h>
#include <core/partition.h>
#include <asp/arch.h>
#include <cons.h>

// TODO: this should be modified somewhere
pok_system_state_t kernel_state = POK_SYSTEM_STATE_INIT_PARTOS;

/**
 * @funcname get_module_action
 *
 * @description
 * Returns the action of a module HM table for an error in a system state.
 *
 * @params
 * @table
 * @row{table, const pok_error_hm_module_t *, [in] The module HM table.}
 * @row{system_state, pok_system_state_t, [in] The system state.}
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @endtable
 *
 * @return The action.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_GET_MODULE_ACTION_01}: @p get_module_action() shall give
 *   the action of a module health monitoring table for an error in a system
 *   state.
 *   @traced_from{SRQ_JET_HM_003, SRQ_JET_CFG_006, SRQ_JET_CFG_012}
 *   @traces_to{LLRQ_ERROR_GET_MODULE_ACTION_01}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_GET_MODULE_ACTION_01}: @p get_module_action() shall
 *   return the table's entry for the system state and the error ID.
 *   @traced_from{HLRQ_ERROR_GET_MODULE_ACTION_01}
 *
 * @design
 * 1. Return @p{table->actions[system_state][error_id]}.
 *    @llrref{LLRQ_ERROR_GET_MODULE_ACTION_01}
 *
 * @calls
 * None.
 */
static pok_error_module_action_t get_module_action(
    const pok_error_hm_module_t* table,
    pok_system_state_t system_state,
    pok_error_id_t error_id)
{
    return table->actions[system_state][error_id];
}

/**
 * @funcname set_hm_module_restart
 *
 * @description
 * Marks a partition as restarted by the module health monitor (a callback of
 * for_each_partition()).
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [out] The partition.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_SET_HM_MODULE_RESTART_01}: @p set_hm_module_restart()
 *   shall record that a partition starts because the health monitor restarted
 *   the module.
 *   @traced_from{SRQ_JET_PART_008}
 *   @traces_to{LLRQ_ERROR_SET_HM_MODULE_RESTART_01}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_SET_HM_MODULE_RESTART_01}: @p set_hm_module_restart()
 *   shall set the start condition of the partition to
 *   @p{POK_START_CONDITION_HM_MODULE_RESTART}.
 *   @traced_from{HLRQ_ERROR_SET_HM_MODULE_RESTART_01}
 *
 * @design
 * 1. Set @p{part->start_condition} to
 *    @p{POK_START_CONDITION_HM_MODULE_RESTART}.
 *    @llrref{LLRQ_ERROR_SET_HM_MODULE_RESTART_01}
 *
 * @calls
 * None.
 */
static void set_hm_module_restart(pok_partition_t* part)
{
    part->start_condition = POK_START_CONDITION_HM_MODULE_RESTART;
}

/**
 * @funcname perform_module_action
 *
 * @description
 * Performs a module-level error action: ignore, restart the module (every
 * partition is reloaded and starts in COLD_START mode) or shut it down.
 *
 * @params
 * @table
 * @row{action, pok_error_module_action_t, [in] The action.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{msg_reset, static const char[39], The message of a module restart}
 * @row{msg_shutdown, static const char[42], The message of a module shutdown}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_PERFORM_MODULE_ACTION_01}: @p perform_module_action()
 *   shall perform a module action: ignore the error, restart the module, every
 *   partition starting again in @p{COLD_START} mode with the module restart as
 *   the reason, or shut the module down; each with a message on the console.
 *   @traced_from{SRQ_JET_HM_003, SRQ_JET_CONS_014, SRQ_JET_CONS_015}
 *   @traces_to{LLRQ_ERROR_PERFORM_MODULE_ACTION_01,
 *     LLRQ_ERROR_PERFORM_MODULE_ACTION_02, LLRQ_ERROR_PERFORM_MODULE_ACTION_03,
 *     LLRQ_ERROR_PERFORM_MODULE_ACTION_04}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_PERFORM_MODULE_ACTION_01}: If @p action is
 *   @p{POK_ERROR_MODULE_ACTION_IGNORE}, @p perform_module_action() shall return
 *   without calling @p ja_preempt_disable().
 *   @traced_from{HLRQ_ERROR_PERFORM_MODULE_ACTION_01}
 * - @llrid{LLRQ_ERROR_PERFORM_MODULE_ACTION_02}: If @p action is
 *   @p{POK_ERROR_MODULE_ACTION_RESET}, @p perform_module_action() shall call,
 *   in this order, @p ja_preempt_disable(), @p pok_cons_write() with
 *   @p{"[KERNEL] Module HM: restarting module\n"} and its length,
 *   @p for_each_partition() with @p{set_hm_module_restart} and
 *   @p pok_sched_restart().
 *   @traced_from{HLRQ_ERROR_PERFORM_MODULE_ACTION_01}
 * - @llrid{LLRQ_ERROR_PERFORM_MODULE_ACTION_03}: If @p action is
 *   @p{POK_ERROR_MODULE_ACTION_SHUTDOWN}, @p perform_module_action() shall
 *   call, in this order, @p ja_preempt_disable(), @p jet_console_set_direct()
 *   with @p{TRUE}, @p pok_cons_write() with
 *   @p{"[KERNEL] Module HM: shutting down module\n"} and its length, and
 *   @p ja_inf_loop().
 *   @traced_from{HLRQ_ERROR_PERFORM_MODULE_ACTION_01}
 * - @llrid{LLRQ_ERROR_PERFORM_MODULE_ACTION_04}: If @p action is none of
 *   @p{POK_ERROR_MODULE_ACTION_IGNORE}, @p{POK_ERROR_MODULE_ACTION_RESET} and
 *   @p{POK_ERROR_MODULE_ACTION_SHUTDOWN}, @p perform_module_action() shall call
 *   @p ja_preempt_disable(), @p jet_console_set_direct() with @p{TRUE} and
 *   then @p ja_inf_loop(), without calling @p pok_cons_write().
 *   @traced_from{HLRQ_ERROR_PERFORM_MODULE_ACTION_01}
 *
 * @design
 * 1. If @p action is equal to @p{POK_ERROR_MODULE_ACTION_IGNORE}:
 *    @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_01}
 *    1. Return.
 * 2. Call @p ja_preempt_disable().
 *    @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_02},
 *    @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_03},
 *    @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_04}
 * 3. Depending on @p{action}: @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_02},
 *    @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_03},
 *    @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_04}
 *    1. Case @p{POK_ERROR_MODULE_ACTION_RESET}:
 *       @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_02}
 *       1. Call @p pok_cons_write() with the arguments @p msg_reset and
 *          @p{sizeof(msg_reset) - 1U}.
 *       2. Call @p for_each_partition() with the address of
 *          @p{set_hm_module_restart}.
 *       3. Call @p pok_sched_restart().
 *       4. Leave the switch.
 *    2. Case @p{POK_ERROR_MODULE_ACTION_SHUTDOWN}:
 *       @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_03}
 *       1. Call @p jet_console_set_direct() with the argument @p{TRUE}.
 *       2. Call @p pok_cons_write() with the arguments @p msg_shutdown and
 *          @p{sizeof(msg_shutdown) - 1U}.
 *       3. Call @p ja_inf_loop().
 *       4. Leave the switch.
 *    3. Otherwise (default): @llrref{LLRQ_ERROR_PERFORM_MODULE_ACTION_04}
 *       1. Call @p jet_console_set_direct() with the argument @p{TRUE}.
 *       2. Call @p ja_inf_loop().
 *       3. Leave the switch.
 *
 * @calls
 * - ja_preempt_disable()
 * - pok_cons_write()
 * - for_each_partition()
 * - pok_sched_restart()
 * - jet_console_set_direct()
 * - ja_inf_loop()
 */
static void perform_module_action(pok_error_module_action_t action)
{
    static const char msg_reset[] = "[KERNEL] Module HM: restarting module\n";
    static const char msg_shutdown[] = "[KERNEL] Module HM: shutting down module\n";

    if(action == POK_ERROR_MODULE_ACTION_IGNORE) {
        return;
    }

    ja_preempt_disable();

    switch(action) {

    case POK_ERROR_MODULE_ACTION_RESET:
        (void) pok_cons_write(msg_reset, sizeof(msg_reset) - 1U);
        /*
         * Software restart: every partition is reloaded and starts in
         * COLD_START mode (see pok_partition_reset()). Its start condition
         * is reported by GET_PARTITION_STATUS.
         */
        for_each_partition(&set_hm_module_restart);
        pok_sched_restart();
        break;

    case POK_ERROR_MODULE_ACTION_SHUTDOWN:
        jet_console_set_direct(TRUE);
        (void) pok_cons_write(msg_shutdown, sizeof(msg_shutdown) - 1U);
        ja_inf_loop();
        break;

    default:
        /*
         * Incorrect configuration table.
         *
         * We do not trust module HM table anymore.
         *
         * Forse shutdown.
         */
        // TODO: Force shutdown
        jet_console_set_direct(TRUE);
        ja_inf_loop();
        break;
    }
}

/**
 * @funcname get_current_state
 *
 * @description
 * Returns the system state in which an error happens.
 *
 * @params
 * @table
 * @row{user_space, pok_bool_t, [in] Whether the error happened in a partition's
 *   user code.}
 * @endtable
 *
 * @return The kernel's state during initialization; then OS_PART for kernel
 *         code, and ERROR_HANDLER or USER for user code (by the current
 *         partition).
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{kernel_state, pok_system_state_t, The kernel's system state}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_GET_CURRENT_STATE_01}: If the kernel is not yet running
 *   the partitions, @p get_current_state() shall return the state of the
 *   kernel.
 *   @traced_from{SRQ_JET_HM_002}
 *   @traces_to{LLRQ_ERROR_GET_CURRENT_STATE_01}
 * - @hlrid{HLRQ_ERROR_GET_CURRENT_STATE_02}: If the kernel runs the partitions
 *   and the error happens in kernel code, @p get_current_state() shall return
 *   @p{POK_SYSTEM_STATE_OS_PART}.
 *   @traced_from{SRQ_JET_HM_002}
 *   @traces_to{LLRQ_ERROR_GET_CURRENT_STATE_02}
 * - @hlrid{HLRQ_ERROR_GET_CURRENT_STATE_03}: If the kernel runs the partitions
 *   and the error happens in user code while the current partition runs its
 *   error handler, @p get_current_state() shall return
 *   @p{POK_SYSTEM_STATE_ERROR_HANDLER}.
 *   @traced_from{SRQ_JET_HM_002}
 *   @traces_to{LLRQ_ERROR_GET_CURRENT_STATE_03}
 * - @hlrid{HLRQ_ERROR_GET_CURRENT_STATE_04}: If the kernel runs the partitions
 *   and the error happens in user code while the current partition does not run
 *   its error handler, @p get_current_state() shall return
 *   @p{POK_SYSTEM_STATE_USER}.
 *   @traced_from{SRQ_JET_HM_002}
 *   @traces_to{LLRQ_ERROR_GET_CURRENT_STATE_04}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_GET_CURRENT_STATE_01}: If @p kernel_state is not
 *   @p{POK_SYSTEM_STATE_OS_PART}, @p get_current_state() shall return
 *   @p kernel_state.
 *   @traced_from{HLRQ_ERROR_GET_CURRENT_STATE_01}
 * - @llrid{LLRQ_ERROR_GET_CURRENT_STATE_02}: If @p kernel_state is
 *   @p{POK_SYSTEM_STATE_OS_PART} and @p user_space is false,
 *   @p get_current_state() shall return @p{POK_SYSTEM_STATE_OS_PART}.
 *   @traced_from{HLRQ_ERROR_GET_CURRENT_STATE_02}
 * - @llrid{LLRQ_ERROR_GET_CURRENT_STATE_03}: If @p kernel_state is
 *   @p{POK_SYSTEM_STATE_OS_PART}, @p user_space is true and @p is_error_handler
 *   of @p current_partition is true, @p get_current_state() shall return
 *   @p{POK_SYSTEM_STATE_ERROR_HANDLER}.
 *   @traced_from{HLRQ_ERROR_GET_CURRENT_STATE_03}
 * - @llrid{LLRQ_ERROR_GET_CURRENT_STATE_04}: If @p kernel_state is
 *   @p{POK_SYSTEM_STATE_OS_PART}, @p user_space is true and @p is_error_handler
 *   of @p current_partition is false, @p get_current_state() shall return
 *   @p{POK_SYSTEM_STATE_USER}.
 *   @traced_from{HLRQ_ERROR_GET_CURRENT_STATE_04}
 *
 * @design
 * 1. If @p kernel_state is not equal to @p{POK_SYSTEM_STATE_OS_PART}:
 *    @llrref{LLRQ_ERROR_GET_CURRENT_STATE_01}
 *    1. Return @p kernel_state.
 * 2. Set @p part to @p current_partition.
 *    @llrref{LLRQ_ERROR_GET_CURRENT_STATE_03},
 *    @llrref{LLRQ_ERROR_GET_CURRENT_STATE_04}
 * 3. If @p user_space is false: @llrref{LLRQ_ERROR_GET_CURRENT_STATE_02}
 *    1. Return @p{POK_SYSTEM_STATE_OS_PART}.
 * 4. If @p{part->is_error_handler} is true:
 *    @llrref{LLRQ_ERROR_GET_CURRENT_STATE_03}
 *    1. Return @p{POK_SYSTEM_STATE_ERROR_HANDLER}.
 * 5. Otherwise: @llrref{LLRQ_ERROR_GET_CURRENT_STATE_04}
 *    1. Return @p{POK_SYSTEM_STATE_USER}.
 *
 * @calls
 * None.
 */
static pok_system_state_t get_current_state(pok_bool_t user_space)
{
    pok_partition_t* part;

    if(kernel_state != POK_SYSTEM_STATE_OS_PART) {
        return kernel_state;
    }

    part = current_partition;

    if(!user_space) {
        return POK_SYSTEM_STATE_OS_PART;
    }

    if (part->is_error_handler) {
        return POK_SYSTEM_STATE_ERROR_HANDLER;
    } else {
        return POK_SYSTEM_STATE_USER;
    }
}


/**
 * @funcname process_error_module
 *
 * @description
 * Handles an error if it is a module-level error.
 *
 * @params
 * @table
 * @row{system_state, pok_system_state_t, [in] The system state.}
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @endtable
 *
 * @return FALSE if the error is a partition-level error (to be handled by the
 *         partition), TRUE if it was handled.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{pok_hm_module_selector, pok_error_levels_t, The module HM selector
 *   (generated)}
 * @row{pok_hm_module_table, pok_error_hm_module_t, The module HM table
 *   (generated)}
 * @endtable
 *
 * @locals
 * @table
 * @row{action, pok_error_module_action_t, The module action}
 * @row{part, pok_partition_t *, The current partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_PROCESS_ERROR_MODULE_01}: If both the module selector of
 *   the configuration and the multi-partition selector of the current partition
 *   select the partition level for an error in a system state,
 *   @p process_error_module() shall return @p{FALSE} without taking an action
 *   of the module.
 *   @traced_from{SRQ_JET_HM_002}
 *   @traces_to{LLRQ_ERROR_PROCESS_ERROR_MODULE_01}
 * - @hlrid{HLRQ_ERROR_PROCESS_ERROR_MODULE_02}: If the module selector of the
 *   configuration selects the module level for an error in a system state,
 *   @p process_error_module() shall take at once the action of the module table
 *   for it and return @p{TRUE}.
 *   @traced_from{SRQ_JET_HM_003}
 *   @traces_to{LLRQ_ERROR_PROCESS_ERROR_MODULE_03}
 * - @hlrid{HLRQ_ERROR_PROCESS_ERROR_MODULE_03}: If the module selector of the
 *   configuration selects the partition level and the multi-partition selector
 *   of the current partition selects the module level for an error in a system
 *   state, @p process_error_module() shall take at once the action of the
 *   multi-partition table of the partition for it and return @p{TRUE}.
 *   @traced_from{SRQ_JET_HM_003}
 *   @traces_to{LLRQ_ERROR_PROCESS_ERROR_MODULE_02}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_PROCESS_ERROR_MODULE_01}: If @p pok_error_level_select()
 *   returns true for @p pok_hm_module_selector, @p system_state and
 *   @p error_id, and also for @p multi_partition_hm_selector of
 *   @p current_partition, @p process_error_module() shall return @p{FALSE}
 *   without calling @p perform_module_action().
 *   @traced_from{HLRQ_ERROR_PROCESS_ERROR_MODULE_01}
 * - @llrid{LLRQ_ERROR_PROCESS_ERROR_MODULE_02}: If @p pok_error_level_select()
 *   returns true for @p pok_hm_module_selector and false for
 *   @p multi_partition_hm_selector of @p current_partition,
 *   @p process_error_module() shall call @p perform_module_action() once with
 *   the result of @p get_module_action() for @p multi_partition_hm_table of the
 *   partition, @p system_state and @p error_id, and return @p{TRUE}.
 *   @traced_from{HLRQ_ERROR_PROCESS_ERROR_MODULE_03}
 * - @llrid{LLRQ_ERROR_PROCESS_ERROR_MODULE_03}: If @p pok_error_level_select()
 *   returns false for @p pok_hm_module_selector, @p process_error_module()
 *   shall call @p perform_module_action() once with the result of
 *   @p get_module_action() for @p pok_hm_module_table, @p system_state and
 *   @p error_id, and return @p{TRUE}.
 *   @traced_from{HLRQ_ERROR_PROCESS_ERROR_MODULE_02}
 *
 * @design
 * 1. If @p{pok_error_level_select(&pok_hm_module_selector, system_state,
 *    error_id)} is true: @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_01},
 *    @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_02}
 *    1. Set @p part to @p current_partition.
 *       @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_01},
 *       @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_02}
 *    2. If @p{pok_error_level_select(part->multi_partition_hm_selector,}
 *       @p{system_state, error_id)} is true:
 *       @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_01}
 *       1. Return @p{FALSE}.
 *    3. Call @p get_module_action() with the arguments
 *       @p{part->multi_partition_hm_table}, @p system_state and @p error_id,
 *       and store the result in @p action.
 *       @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_02}
 * 2. Otherwise: @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_03}
 *    1. Call @p get_module_action() with the arguments the address of
 *       @p pok_hm_module_table, @p system_state and @p error_id, and store the
 *       result in @p action.
 * 3. Call @p perform_module_action() with the argument @p action.
 *    @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_02},
 *    @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_03}
 * 4. Return @p{TRUE}. @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_02},
 *    @llrref{LLRQ_ERROR_PROCESS_ERROR_MODULE_03}
 *
 * @calls
 * - pok_error_level_select()
 * - get_module_action()
 * - perform_module_action()
 */
static pok_bool_t process_error_module(pok_system_state_t system_state,
    pok_error_id_t error_id)
{
    pok_error_module_action_t action;

    if(pok_error_level_select(&pok_hm_module_selector, system_state, error_id))
    {
        // Partition level error
        pok_partition_t* part = current_partition;

        if(pok_error_level_select(part->multi_partition_hm_selector,
            system_state, error_id)) {

            return FALSE; // Error should be processed in partition-specific way.
        }

        action = get_module_action(part->multi_partition_hm_table,
            system_state, error_id);
    }
    else
    {
        action = get_module_action(&pok_hm_module_table,
            system_state, error_id);
    }

    perform_module_action(action);

    return TRUE;
}

/**
 * @funcname pok_raise_error
 *
 * @description
 * Raises an error: a module-level one is handled at once, a partition-level one
 * is handed to the current partition's error processing.
 *
 * @params
 * @table
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @row{user_space, pok_bool_t, [in] Whether it happened in user code.}
 * @row{failed_address, void *, [in] The faulting address, if any.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{need_call_process_partition_error, pok_bool_t, Whether the partition
 *   processes it}
 * @row{part, pok_partition_t *, The current partition}
 * @row{preempt_disabled_old, pok_bool_t, Whether preemption was disabled at the
 *   entry}
 * @row{preempt_local_disabled_old, pok_bool_t, Whether local preemption was
 *   disabled}
 * @row{system_state, pok_system_state_t, The system state}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_POK_RAISE_ERROR_01}: @p pok_raise_error() shall handle at
 *   once an error that the configuration makes an error of the module in the
 *   system state in which it happens.
 *   @traced_from{SRQ_JET_HM_001, SRQ_JET_HM_002}
 *   @traces_to{LLRQ_ERROR_POK_RAISE_ERROR_01, LLRQ_ERROR_POK_RAISE_ERROR_02,
 *     LLRQ_ERROR_POK_RAISE_ERROR_03}
 * - @hlrid{HLRQ_ERROR_POK_RAISE_ERROR_02}: @p pok_raise_error() shall give an
 *   error that is not an error of the module to the error processing of the
 *   current partition.
 *   @traced_from{SRQ_JET_HM_001, SRQ_JET_HM_002}
 *   @traces_to{LLRQ_ERROR_POK_RAISE_ERROR_01, LLRQ_ERROR_POK_RAISE_ERROR_04,
 *     LLRQ_ERROR_POK_RAISE_ERROR_05, LLRQ_ERROR_POK_RAISE_ERROR_06,
 *     LLRQ_ERROR_POK_RAISE_ERROR_11}
 * - @hlrid{HLRQ_ERROR_POK_RAISE_ERROR_03}: @p pok_raise_error() shall return
 *   with preemption and the local preemption of the current partition as they
 *   were when it was called.
 *   @traced_from{SRQ_JET_INT_002}
 *   @traces_to{LLRQ_ERROR_POK_RAISE_ERROR_03, LLRQ_ERROR_POK_RAISE_ERROR_07,
 *     LLRQ_ERROR_POK_RAISE_ERROR_08, LLRQ_ERROR_POK_RAISE_ERROR_09,
 *     LLRQ_ERROR_POK_RAISE_ERROR_10, LLRQ_ERROR_POK_RAISE_ERROR_11}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_01}: If @p ja_preempt_enabled() returns
 *   true, @p pok_raise_error() shall call @p pok_preemption_disable() once,
 *   before it calls @p get_current_state().
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_01, HLRQ_ERROR_POK_RAISE_ERROR_02}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_02}: @p pok_raise_error() shall call
 *   @p process_error_module() once with the result of @p get_current_state()
 *   for @p user_space, and @p error_id.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_01}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_03}: If @p process_error_module() returns
 *   true, @p pok_raise_error() shall call @p pok_preemption_enable() if and
 *   only if @p ja_preempt_enabled() returned true, and call no operation of the
 *   partition.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_01, HLRQ_ERROR_POK_RAISE_ERROR_03}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_04}: If @p process_error_module() returns
 *   false and @p part_ops of @p current_partition and its
 *   @p process_partition_error are not NULL, @p pok_raise_error() shall set
 *   @p preempt_local_disabled of the partition to @p{FALSE} and then call
 *   @p process_partition_error once with the state, @p error_id, the value that
 *   @p preempt_local_disabled had before and @p failed_address.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_02}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_05}: If @p process_error_module() returns
 *   false, @p part_ops of @p current_partition and its
 *   @p process_partition_error are not NULL and @p preempt_local_disabled of
 *   the partition was false, @p pok_raise_error() shall call
 *   @p pok_preemption_enable() once before it calls @p process_partition_error.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_02}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_06}: If @p process_error_module() returns
 *   false, @p part_ops of @p current_partition and its
 *   @p process_partition_error are not NULL and @p preempt_local_disabled of
 *   the partition was true, @p pok_raise_error() shall call
 *   @p process_partition_error without calling @p pok_preemption_enable()
 *   before it.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_02}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_07}: If @p process_error_module() returns
 *   false and @p part_ops of @p current_partition and its
 *   @p process_partition_error are not NULL, @p pok_raise_error() shall, when
 *   @p process_partition_error returns, set @p preempt_local_disabled of the
 *   partition back to the value that it had before.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_03}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_08}: If @p process_error_module() returns
 *   false, @p part_ops of @p current_partition and its
 *   @p process_partition_error are not NULL, @p preempt_local_disabled of the
 *   partition was true and @p ja_preempt_enabled() returned true,
 *   @p pok_raise_error() shall call @p pok_preemption_enable() once when
 *   @p process_partition_error returns.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_03}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_09}: If @p process_error_module() returns
 *   false, @p part_ops of @p current_partition and its
 *   @p process_partition_error are not NULL, @p preempt_local_disabled of the
 *   partition was false and @p ja_preempt_enabled() returned false,
 *   @p pok_raise_error() shall call @p pok_preemption_disable() once when
 *   @p process_partition_error returns.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_03}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_10}: If @p process_error_module() returns
 *   false, @p part_ops of @p current_partition and its
 *   @p process_partition_error are not NULL, and @p preempt_local_disabled of
 *   the partition was true and @p ja_preempt_enabled() returned false, or
 *   @p preempt_local_disabled was false and @p ja_preempt_enabled() returned
 *   true, @p pok_raise_error() shall call neither @p pok_preemption_enable()
 *   nor @p pok_preemption_disable() when @p process_partition_error returns.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_03}
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_11}: If @p process_error_module() returns
 *   false, and @p part_ops of @p current_partition is NULL or its
 *   @p process_partition_error is NULL, @p pok_raise_error() shall call
 *   @p pok_preemption_enable() if and only if @p ja_preempt_enabled() returned
 *   true, and call no operation of the partition.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_02, HLRQ_ERROR_POK_RAISE_ERROR_03}
 *
 * @design
 * 1. Set @p part to @p NULL. @llrref{LLRQ_ERROR_POK_RAISE_ERROR_04}
 * 2. Set @p need_call_process_partition_error to @p{FALSE}.
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_03},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_11}
 * 3. Set @p preempt_disabled_old to @p{!ja_preempt_enabled()}.
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_01},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_03},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_08},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_09},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_10},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_11}
 * 4. Set @p preempt_local_disabled_old to @p{FALSE}.
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_04}
 * 5. If @p preempt_disabled_old is false:
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_01}
 *    1. Call @p pok_preemption_disable().
 * 6. Call @p get_current_state() with the argument @p user_space, and store the
 *    result in @p system_state. @llrref{LLRQ_ERROR_POK_RAISE_ERROR_02}
 * 7. If @p{process_error_module(system_state, error_id)} is false:
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_02},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_03},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_04},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_11}
 *    1. Set @p part to @p current_partition.
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_04},
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_11}
 *    2. If @p{part->part_ops} is not NULL and
 *       @p{part->part_ops->process_partition_error} is not NULL:
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_04},
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_11}
 *       1. Set @p need_call_process_partition_error to @p{TRUE}.
 *       2. Set @p preempt_local_disabled_old to
 *          @p{part->preempt_local_disabled}.
 *       3. Set @p{part->preempt_local_disabled} to @p{FALSE}.
 * 8. If @p need_call_process_partition_error is false:
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_03},
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_11}
 *    1. If @p preempt_disabled_old is false:
 *       1. Call @p pok_preemption_enable().
 * 9. Otherwise: @llrref{LLRQ_ERROR_POK_RAISE_ERROR_04}
 *    1. If @p preempt_local_disabled_old is false:
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_05},
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_06}
 *       1. Call @p pok_preemption_enable().
 *    2. Call the function @p{part->part_ops->process_partition_error} with the
 *       arguments @p system_state, @p error_id, @p preempt_local_disabled_old
 *       and @p failed_address. @llrref{LLRQ_ERROR_POK_RAISE_ERROR_04}
 *    3. Set @p{part->preempt_local_disabled} to @p preempt_local_disabled_old.
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_07}
 *    4. If @p preempt_local_disabled_old is true and @p preempt_disabled_old is
 *       false: @llrref{LLRQ_ERROR_POK_RAISE_ERROR_08},
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_10}
 *       1. Call @p pok_preemption_enable().
 *          @llrref{LLRQ_ERROR_POK_RAISE_ERROR_08}
 *    5. Otherwise, if @p preempt_local_disabled_old is false and
 *       @p preempt_disabled_old is true:
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_09},
 *       @llrref{LLRQ_ERROR_POK_RAISE_ERROR_10}
 *       1. Call @p pok_preemption_disable().
 *          @llrref{LLRQ_ERROR_POK_RAISE_ERROR_09}
 *
 * @calls
 * - ja_preempt_enabled()
 * - pok_preemption_disable()
 * - get_current_state()
 * - process_error_module()
 * - pok_preemption_enable()
 * - @p{part->part_ops->process_partition_error()} (indirect)
 */
void pok_raise_error(pok_error_id_t error_id, pok_bool_t user_space, void* failed_address)
{
    pok_system_state_t system_state;

    pok_partition_t* part = NULL;
    pok_bool_t need_call_process_partition_error = FALSE;
    // The state of preemption at the entry, which is restored at the exit.
    pok_bool_t preempt_disabled_old = !ja_preempt_enabled();
    pok_bool_t preempt_local_disabled_old = FALSE;

    if(!preempt_disabled_old) {
        pok_preemption_disable();
    }

    system_state = get_current_state(user_space);

    if(!process_error_module(system_state, error_id))
    {
        part = current_partition;
        assert(part != NULL);
        if((part->part_ops != NULL)
           && (part->part_ops->process_partition_error != NULL))
        {
            need_call_process_partition_error = TRUE;
            preempt_local_disabled_old = part->preempt_local_disabled;
            part->preempt_local_disabled = FALSE;
        }
    }

    if(!need_call_process_partition_error)
    {
        if(!preempt_disabled_old) {
            pok_preemption_enable();
        }
    }
    else
    {
        /*
         * The partition processes the error with preemption enabled (a
         * restart of the partition needs it), unless its local preemption
         * was disabled.
         */
        if(!preempt_local_disabled_old) {
            pok_preemption_enable();
        }

        part->part_ops->process_partition_error(system_state, error_id,
            preempt_local_disabled_old, failed_address);

        // If the partition goes on, both are restored as they were.
        part->preempt_local_disabled = preempt_local_disabled_old;
        if(preempt_local_disabled_old && !preempt_disabled_old) {
            pok_preemption_enable();
        } else if(!preempt_local_disabled_old && preempt_disabled_old) {
            pok_preemption_disable();
        } else {
            // Preemption is already as it was at the entry.
        }
    }
}

/**
 * @funcname pok_raise_error_by_partition
 *
 * @description
 * Raises an error found by a partition's own error processing: handles it if it
 * is a module-level error.
 *
 * @params
 * @table
 * @row{system_state, pok_system_state_t, [in] The system state (a partition
 *   state).}
 * @row{error_id, pok_error_id_t, [in] The error.}
 * @endtable
 *
 * @return FALSE if it is a partition-level error, TRUE if it was handled.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ERROR_POK_RAISE_ERROR_BY_PARTITION_01}:
 *   @p pok_raise_error_by_partition() shall handle an error that the error
 *   processing of a partition found, if it is an error of the module, and tell
 *   whether it did.
 *   @traced_from{SRQ_JET_HM_002, SRQ_JET_HM_003}
 *   @traces_to{LLRQ_ERROR_POK_RAISE_ERROR_BY_PARTITION_01}
 *
 * @llr
 * - @llrid{LLRQ_ERROR_POK_RAISE_ERROR_BY_PARTITION_01}:
 *   @p pok_raise_error_by_partition() shall return the result of
 *   @p process_error_module() for @p system_state and @p error_id.
 *   @traced_from{HLRQ_ERROR_POK_RAISE_ERROR_BY_PARTITION_01}
 *
 * @design
 * 1. Call @p process_error_module() with the arguments @p system_state and
 *    @p error_id, and return its result.
 *    @llrref{LLRQ_ERROR_POK_RAISE_ERROR_BY_PARTITION_01}
 *
 * @calls
 * - process_error_module()
 */
pok_bool_t pok_raise_error_by_partition(pok_system_state_t system_state,
    pok_error_id_t error_id)
{
    assert(system_state >= POK_SYSTEM_STATE_MIN_PARTITION);

    return process_error_module(system_state, error_id);
}

// Default HM multi-partition selector - all errors are partition-level.
pok_error_levels_t pok_hm_multi_partition_selector_default = {
    .levels = {
        0x7f,   /* POK_ERROR_ID_MODPOSTPROCEVENT_ELIST */
        0x7f,   /* POK_ERROR_ID_ILLEGAL_REQUEST */
        0x7f,   /* POK_ERROR_ID_APPLICATION_ERROR */
        0x7f,   /* POK_ERROR_ID_PARTLOAD_ERROR */
        0x7f,   /* POK_ERROR_ID_NUMERIC_ERROR */
        0x7f,   /* POK_ERROR_ID_MEMORY_VIOLATION */
        0x7f,   /* POK_ERROR_ID_DEADLINE_MISSED */
        0x7f,   /* POK_ERROR_ID_HARDWARE_FAULT */
        0x7f,   /* POK_ERROR_ID_POWER_FAIL */
        0x7f,   /* POK_ERROR_ID_STACK_OVERFLOW */
        0x7f,   /* POK_ERROR_ID_PROCINIT_ERROR */
        0x7f,   /* POK_ERROR_ID_NOMEMORY_PROCDATA */
        0x7f,   /* POK_ERROR_ID_ASSERT */
        0x7f,   /* POK_ERROR_ID_CONFIG_ERROR */
        0x7f,   /* POK_ERROR_ID_CHECK_POOL */
        0x7f,   /* POK_ERROR_ID_UNHANDLED_INT */
    }
};

/*
 * Default HM multi-partition table - shutdown for all errors.
 *
 * Every element is given (MISRA C:2025 Rule 9.3): the rows used to list
 * only the first error ID, so the others were 0, i.e. IGNORE.
 */
pok_error_hm_module_t pok_hm_multi_partition_table_default = {
    .actions = {
        SHUTDOWN_FOR_ALL_ERRORS, /* POK_SYSTEM_STATE_INIT_PARTOS */
        SHUTDOWN_FOR_ALL_ERRORS, /* POK_SYSTEM_STATE_INIT_PARTUSER */
        SHUTDOWN_FOR_ALL_ERRORS, /* POK_SYSTEM_STATE_INTERRUPT_HANDLER */
        SHUTDOWN_FOR_ALL_ERRORS, /* POK_SYSTEM_STATE_OS_MOD */
        SHUTDOWN_FOR_ALL_ERRORS, /* POK_SYSTEM_STATE_OS_PART */
        SHUTDOWN_FOR_ALL_ERRORS, /* POK_SYSTEM_STATE_ERROR_HANDLER */
        SHUTDOWN_FOR_ALL_ERRORS, /* POK_SYSTEM_STATE_USER */
    }
};
