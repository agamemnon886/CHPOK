/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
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
 * Modified by Kirill Brazhnikov, 2026-10-31: added
 * pok_error_report_application_message().
 *
 * Modified by Kirill Brazhnikov, 2026-11-01: added
 * pok_error_thread_configure() for CONFIGURE_ERROR_HANDLER.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; __user/__kuser are renamed
 * JET_USER/JET_KUSER; essentially Boolean conditions; U suffixes for
 * unsigned constants.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; Doxygen comments for the file, its types (with their members) and
 * its macros; pok_error_hm_partition_t is renamed pok_error_hm_part_t (names
 * too long for the tables of the documentation).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macro ERROR_THREAD_PRIORITY of
 * kernel/core/error_arinc.c is moved here; the enum types are named with _e:
 * pok_ret_e (was pok_ret_t); the Doxygen comment of the file is removed (header
 * files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: pok_thread_emit_os_error() is
 * declared.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: POK_ERROR_MAX_MSG_SIZE is 128, as
 * ARINC 653 says. It was 250, more than the memory that the error handler has
 * for the message.
 */

#ifndef POK_CORE_ERROR_ARINC_H
#define POK_CORE_ERROR_ARINC_H

#include <config.h>

#ifdef POK_NEEDS_ERROR_HANDLING

#include <types.h>
#include <core/error.h>
#include <core/sched.h>
#include <common.h>
#include <core/thread.h>

#include <uapi/error_arinc_types.h>

/**
 * @macroname POK_ERROR_MAX_MSG_SIZE
 *
 * @description
 * The maximum size of the message of an error (RAISE_APPLICATION_ERROR,
 * REPORT_APPLICATION_MESSAGE), as ARINC 653 and FACE have it: the error handler
 * has memory for so many bytes.
 */
#define POK_ERROR_MAX_MSG_SIZE                  128U


/**
 * @typename pok_thread_error_info_t
 *
 * @description
 * Information about thread-level error.
 */
typedef struct {
    pok_error_kind_t error_kind; /**< The kind of the error. */
    /**
     * Its description (the message of the error).
     */
    const char* error_description;
}pok_thread_error_info_t;

/**
 * @typename pok_thread_error_map_t
 *
 * @description
 * Mapping of errors in POK_SYSTEM_STATE_USER state into thread-level errors.
 */
typedef struct
{
    /**
     * The thread-level error of each error ID.
     */
    pok_thread_error_info_t map[POK_ERROR_ID_MAX + 1U];
}pok_thread_error_map_t;

/*
 * Creates an error-handler thread for the current partition.
 *
 * It's created in stopped state.
 */
/** @prototypes */
int32_t   pok_error_thread_create (uint32_t stack_size, void* JET_USER entry);

/*
 * Sets the concurrency control (POK_ERROR_HANDLER_PROCESSES_*) and the
 * processor core of the error-handler thread of the current partition.
 *
 * Used for ARINC CONFIGURE_ERROR_HANDLER. Allowed only in INIT modes and
 * after the error handler is created. processor_core_id is a core of the
 * partition (0 .. number of cores - 1) or POK_CORE_AFFINITY_NO_PREFERENCE.
 *
 * Returns:
 *  - ESRCH if the error handler isn't created,
 *  - EINVAL if concurrency_control is not a known value,
 *  - ERANGE if processor_core_id is not a core of the partition,
 *  - EPERM if the partition is in NORMAL mode.
 */
int32_t   pok_error_thread_configure (uint32_t concurrency_control,
                                        int32_t processor_core_id);

/*
 * Raise thread-level application error.
 *
 * This's a system call, it validates a couple of parameters
 * and passes them to pok_thread_error almost verbatim.
 */
int32_t   pok_error_raise_application_error (const char* JET_USER msg,
                                               size_t msg_size);

/*
 * Pass an application message to the health monitor.
 *
 * Used for ARINC REPORT_APPLICATION_MESSAGE. The message (msg_size bytes,
 * not necessarily NUL-terminated, possibly empty) is written to the
 * kernel console together with the name of the reporting partition.
 * No error is raised and the calling process continues.
 */
int32_t   pok_error_report_application_message (const char* JET_USER msg,
                                                  size_t msg_size);

/* 
 * Raise OS-error from user space.
 * 
 * Application never continues to work.
 */
int32_t pok_error_raise_os_error (const char* JET_USER msg, size_t msg_size);

/*
 * Pops an error from partition error queue.
 */
int32_t   pok_error_get (pok_error_status_t* status,
    void* JET_USER msg);


/* 
 * Check partition state after error handler is finished.
 * 
 * Should be called with local preemption disabled.
 */
void error_check_after_handler(void);

/*
 * If synchronous error is in the error list, clear it.
 * 
 * This function is called when error handler stops.
 * 
 * Because syncrhonous error cannot be generated while
 * error handler is executed, it always trigger error handler to start,
 * so it never can be missed because of race.
 */
void error_ignore_sync(void);

/** @endprototypes */

#endif

/**
 * @typename pok_error_action_t
 *
 * @description
 * The action taken for a partition-level error (POK_ERROR_ACTION_*).
 */
typedef uint8_t pok_error_action_t;

/**
 * @name Partition-level actions
 * The values of pok_error_action_t.
 * @{
 */

/**
 * @macroname POK_ERROR_ACTION_IGNORE
 *
 * @description
 * Ignore the error.
 */
#define POK_ERROR_ACTION_IGNORE 1U

/**
 * @macroname POK_ERROR_ACTION_IDLE
 *
 * @description
 * Stop the partition (IDLE mode).
 */
#define POK_ERROR_ACTION_IDLE 2U

/**
 * @macroname POK_ERROR_ACTION_COLD_START
 *
 * @description
 * Restart the partition (cold start).
 */
#define POK_ERROR_ACTION_COLD_START 3U

/**
 * @macroname POK_ERROR_ACTION_WARM_START
 *
 * @description
 * Restart the partition (warm start).
 */
#define POK_ERROR_ACTION_WARM_START 4U

/** @} */


/**
 * @typename pok_error_hm_part_t
 *
 * @description
 * Table of actions for partition-level errors.
 */
typedef struct {
    /**
     * Actions[STATE][ID] give action, which should be taken on module level.
     *
     * Only those [STATE][ID] cells are used, which corresponds to
     * partition-level errors.
     */
    pok_error_action_t
        actions[POK_SYSTEM_STATE_MAX + 1U][POK_ERROR_ID_MAX + 1U];
} pok_error_hm_part_t ;

/* 
 * Process (synchronous) error detected via interrupt.
 * 
 * Callback for `pok_partition_operations.process_partition_error`.
 */
/** @prototypes */
void pok_partition_arinc_process_error(
    pok_system_state_t partition_state,
    pok_error_id_t error_id,
    pok_bool_t preempt_local_disabled_old,
    void* failed_address);


/* 
 * Emit Deadline Missed event for given thread.
 * 
 * Should be called with local preemption disabled.
 * 
 * Function may be called at most once during single critical section.
 */
void pok_thread_emit_deadline_missed(pok_thread_t* thread);

/* 
 * Emit Deadline Out of range event for given thread.
 * 
 * Should be called with local preemption disabled.
 * 
 * Function may be called at most once during single critical section.
 * 
 * After subsequent pok_preemption_local_enable() given thread
 * should be stopped (or restarted).
 */
void pok_thread_emit_deadline_oor(pok_thread_t* thread);

/*
 * Reports data of the partition that a check of the kernel refuses: an
 * illegal request of a thread.
 */
void pok_thread_emit_os_error(pok_thread_t* thread);

/** @endprototypes */

/**
 * @macroname ERROR_THREAD_PRIORITY
 *
 * @description
 * The priority of the error handler process of a partition: above that of any
 * process (at most MAX_PRIORITY_VALUE, 239).
 */
#define ERROR_THREAD_PRIORITY 254

#endif /* POK_CORE_ERROR_ARINC_H */
