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
 * Modified by Kirill Brazhnikov, 2026-10-31: added the
 * POK_SYSCALL_ERROR_REPORT_APPLICATION_MESSAGE syscall, used by
 * REPORT_APPLICATION_MESSAGE; the arguments of a syscall are cast to uintptr_t
 * (64-bit support).
 *
 * Modified by Kirill Brazhnikov, 2026-11-01: added the
 * POK_SYSCALL_ERROR_HANDLER_CONFIGURE syscall, used by
 * CONFIGURE_ERROR_HANDLER.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: deviations are
 * documented where a guideline can't be followed. Parameters named "time"
 * are renamed (libpok defines the function time()), and the parameters of
 * pok_thread_delayed_start() have the names of its definition.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed. In the kernel, the
 * syscall implementations are no longer declared again next to their
 * wrappers (Rule 8.5).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions (the function headers are in
 * misc/templates/syscall_declarations_*.tpl).
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: msection_t, msection_wq_t; the comment naming the
 * removed alias pok_thread_status (libpok) is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_partition_mode_e (was pok_partition_mode_t); the Doxygen comment of the
 * file is removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the functions return int32_t, EOK
 * or an error number of <errno.h>, instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: this file is a source now. It was
 * generated from syscall_map_arinc.h.in and
 * misc/templates/syscall_declarations_kernel.tpl, which are removed. It has
 * both sides of each syscall; libpok's side was in the header of the same name
 * in jetos/libs/include/uapi, which is a link to this one now. It has an
 * include guard. The #undef lines for the IDs of the syscalls are removed: the
 * IDs are enumerators, so these lines did nothing.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries. The console write system call.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: jet_thread_set_schedparam(),
 * jet_thread_set_schedprio() and jet_msection_wait_until().
 * jet_clock_settime().
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: jet_shm_open(),
 * jet_shm_truncate(), jet_shm_map() and jet_shm_get_status(). The system calls
 * for the sockets. Those for volumes and files.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: jet_shm_look().
 */

/*
 * The syscalls that have functions of their own, each with both of its sides:
 * that of the kernel and that of the libraries (jetos/libs/include/uapi has a
 * link to this header). The two sides stand next to each other because they
 * have to agree: the same arguments, in the same order, with the same types. No
 * tool compares them.
 *
 * - The kernel, which is compiled with __JETOS_KERNEL__, has a wrapper: it
 *   calls the function that implements the syscall, with the arguments of the
 *   syscall converted to their types. The dispatcher calls the wrapper
 *   (SYSCALL_ENTRY, <core/syscall.h>).
 * - The libraries have a function with the name of that function: it performs
 *   the syscall, with its arguments converted to uintptr_t.
 *
 * A new syscall also needs its ID in <uapi/syscall_types.h> and a line
 * SYSCALL_ENTRY in jetos/kernel/core/syscall.c.
 */

/*
 * MISRA C:2025 Rule 11.4, Rule 11.6 and Rule 10.5 deviation (this header): the
 * arguments of a syscall go to the kernel as uintptr_t (pok_syscall_args_t), so
 * the libraries convert pointers and Boolean values to integers, and the kernel
 * converts them back.
 */

#ifndef JET_UAPI_SYSCALL_MAP_ARINC_H
#define JET_UAPI_SYSCALL_MAP_ARINC_H

#include <sys/types.h>
#include <uapi/types.h>
#include <uapi/thread_types.h>
#include <uapi/partition_types.h>
#include <uapi/partition_arinc_types.h>
#include <uapi/port_types.h>
#include <uapi/error_arinc_types.h>
#include <uapi/file_types.h>
#include <uapi/memblock_types.h>
#include <uapi/msection.h>
#include <uapi/shm_types.h>
#include <uapi/socket_types.h>

#if defined (POK_NEEDS_CONSOLE) || defined (POK_NEEDS_DEBUG)
/* POK_SYSCALL_CONSWRITE: jet_console_write_user() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_CONSWRITE(
    const pok_syscall_args_t* args)
{
    return jet_console_write_user(
        (const char* JET_USER)args->arg1,
        (size_t)args->arg2);
}
#else
static inline int32_t jet_console_write_user(const char* s, size_t length)
{
    return pok_syscall2(POK_SYSCALL_CONSWRITE,
        (uintptr_t)s,
        (uintptr_t)length);
}
#endif
#endif /* POK_NEEDS_CONSOLE || POK_NEEDS_DEBUG */

/* POK_SYSCALL_CLOCK_SETTIME: jet_clock_settime() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_CLOCK_SETTIME(
    const pok_syscall_args_t* args)
{
    return jet_clock_settime(
        (clockid_t)args->arg1,
        (const pok_time_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_clock_settime(clockid_t clk_id,
    const pok_time_t* val)
{
    return pok_syscall2(POK_SYSCALL_CLOCK_SETTIME,
        (uintptr_t)clk_id,
        (uintptr_t)val);
}
#endif

/* POK_SYSCALL_THREAD_CREATE: pok_thread_create() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_CREATE(
    const pok_syscall_args_t* args)
{
    return pok_thread_create(
        (const char* JET_USER)args->arg1,
        (void* JET_USER)args->arg2,
        (const pok_thread_attr_t* JET_USER)args->arg3,
        (pok_thread_id_t* JET_USER)args->arg4);
}
#else
static inline int32_t pok_thread_create(const char* name,
    void* entry,
    const pok_thread_attr_t* attr,
    pok_thread_id_t* thread_id)
{
    return pok_syscall4(POK_SYSCALL_THREAD_CREATE,
        (uintptr_t)name,
        (uintptr_t)entry,
        (uintptr_t)attr,
        (uintptr_t)thread_id);
}
#endif

#ifdef POK_NEEDS_THREAD_SLEEP
/* POK_SYSCALL_THREAD_SLEEP: pok_thread_sleep() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_SLEEP(
    const pok_syscall_args_t* args)
{
    return pok_thread_sleep(
        (const pok_time_t* JET_USER)args->arg1);
}
#else
static inline int32_t pok_thread_sleep(const pok_time_t* duration)
{
    return pok_syscall1(POK_SYSCALL_THREAD_SLEEP,
        (uintptr_t)duration);
}
#endif
#endif /* POK_NEEDS_THREAD_SLEEP */

#ifdef POK_NEEDS_THREAD_SLEEP_UNTIL
/* POK_SYSCALL_THREAD_SLEEP_UNTIL: pok_thread_sleep_until() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_SLEEP_UNTIL(
    const pok_syscall_args_t* args)
{
    return pok_thread_sleep_until(
        (const pok_time_t* JET_USER)args->arg1);
}
#else
static inline int32_t pok_thread_sleep_until(const pok_time_t* until)
{
    return pok_syscall1(POK_SYSCALL_THREAD_SLEEP_UNTIL,
        (uintptr_t)until);
}
#endif
#endif /* POK_NEEDS_THREAD_SLEEP_UNTIL */

/*
 * POK_SYSCALL_THREAD_PERIOD: pok_sched_end_period(), which the libraries also
 * call pok_thread_period() (<core/thread.h>)
 */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_PERIOD(
    const pok_syscall_args_t* args)
{
    (void) args;
    return pok_sched_end_period();
}
#else
static inline int32_t pok_sched_end_period(void)
{
    return pok_syscall0(POK_SYSCALL_THREAD_PERIOD);
}
#endif

#if defined (POK_NEEDS_THREAD_SUSPEND) || defined (POK_NEEDS_ERROR_HANDLING)
/* POK_SYSCALL_THREAD_SUSPEND: pok_thread_suspend() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_SUSPEND(
    const pok_syscall_args_t* args)
{
    return pok_thread_suspend(
        (const pok_time_t* JET_USER)args->arg1);
}
#else
static inline int32_t pok_thread_suspend(const pok_time_t* timeout)
{
    return pok_syscall1(POK_SYSCALL_THREAD_SUSPEND,
        (uintptr_t)timeout);
}
#endif
#endif /* POK_NEEDS_THREAD_SUSPEND || POK_NEEDS_ERROR_HANDLING */

/* POK_SYSCALL_THREAD_STATUS: pok_thread_get_status() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_STATUS(
    const pok_syscall_args_t* args)
{
    return pok_thread_get_status(
        (pok_thread_id_t)args->arg1,
        (char* JET_USER)args->arg2,
        (void** JET_USER)args->arg3,
        (pok_thread_status_t* JET_USER)args->arg4);
}
#else
static inline int32_t pok_thread_get_status(pok_thread_id_t thread_id,
    char* name,
    void** entry,
    pok_thread_status_t* status)
{
    return pok_syscall4(POK_SYSCALL_THREAD_STATUS,
        (uintptr_t)thread_id,
        (uintptr_t)name,
        (uintptr_t)entry,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_THREAD_DELAYED_START: pok_thread_delayed_start() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_DELAYED_START(
    const pok_syscall_args_t* args)
{
    return pok_thread_delayed_start(
        (pok_thread_id_t)args->arg1,
        (const pok_time_t* JET_USER)args->arg2);
}
#else
static inline int32_t pok_thread_delayed_start(pok_thread_id_t id,
    const pok_time_t* delay_time)
{
    return pok_syscall2(POK_SYSCALL_THREAD_DELAYED_START,
        (uintptr_t)id,
        (uintptr_t)delay_time);
}
#endif

/* POK_SYSCALL_THREAD_SET_PRIORITY: pok_thread_set_priority() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_SET_PRIORITY(
    const pok_syscall_args_t* args)
{
    return pok_thread_set_priority(
        (pok_thread_id_t)args->arg1,
        (uint32_t)args->arg2);
}
#else
static inline int32_t pok_thread_set_priority(pok_thread_id_t thread_id,
    uint32_t priority)
{
    return pok_syscall2(POK_SYSCALL_THREAD_SET_PRIORITY,
        (uintptr_t)thread_id,
        (uintptr_t)priority);
}
#endif

/* POK_SYSCALL_THREAD_RESUME: pok_thread_resume() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_RESUME(
    const pok_syscall_args_t* args)
{
    return pok_thread_resume(
        (pok_thread_id_t)args->arg1);
}
#else
static inline int32_t pok_thread_resume(pok_thread_id_t thread_id)
{
    return pok_syscall1(POK_SYSCALL_THREAD_RESUME,
        (uintptr_t)thread_id);
}
#endif

/* POK_SYSCALL_THREAD_SUSPEND_TARGET: pok_thread_suspend_target() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_SUSPEND_TARGET(
    const pok_syscall_args_t* args)
{
    return pok_thread_suspend_target(
        (pok_thread_id_t)args->arg1);
}
#else
static inline int32_t pok_thread_suspend_target(pok_thread_id_t thread_id)
{
    return pok_syscall1(POK_SYSCALL_THREAD_SUSPEND_TARGET,
        (uintptr_t)thread_id);
}
#endif

/* POK_SYSCALL_THREAD_YIELD: pok_thread_yield() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_YIELD(
    const pok_syscall_args_t* args)
{
    (void) args;
    return pok_thread_yield();
}
#else
static inline int32_t pok_thread_yield(void)
{
    return pok_syscall0(POK_SYSCALL_THREAD_YIELD);
}
#endif

/*
 * POK_SYSCALL_THREAD_REPLENISH: pok_sched_replenish(), which the libraries also
 * call pok_thread_replenish() (<core/time.h>)
 */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_REPLENISH(
    const pok_syscall_args_t* args)
{
    return pok_sched_replenish(
        (const pok_time_t* JET_USER)args->arg1);
}
#else
static inline int32_t pok_sched_replenish(const pok_time_t* budget)
{
    return pok_syscall1(POK_SYSCALL_THREAD_REPLENISH,
        (uintptr_t)budget);
}
#endif

/* POK_SYSCALL_THREAD_SET_SCHEDPARAM: jet_thread_set_schedparam() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_SET_SCHEDPARAM(
    const pok_syscall_args_t* args)
{
    return jet_thread_set_schedparam(
        (pok_thread_id_t)args->arg1,
        (uint32_t)args->arg2,
        (uint32_t)args->arg3);
}
#else
static inline int32_t jet_thread_set_schedparam(pok_thread_id_t thread_id,
    uint32_t priority,
    uint32_t is_round_robin)
{
    return pok_syscall3(POK_SYSCALL_THREAD_SET_SCHEDPARAM,
        (uintptr_t)thread_id,
        (uintptr_t)priority,
        (uintptr_t)is_round_robin);
}
#endif

/* POK_SYSCALL_THREAD_SET_SCHEDPRIO: jet_thread_set_schedprio() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_SET_SCHEDPRIO(
    const pok_syscall_args_t* args)
{
    return jet_thread_set_schedprio(
        (pok_thread_id_t)args->arg1,
        (uint32_t)args->arg2,
        (uint32_t)args->arg3);
}
#else
static inline int32_t jet_thread_set_schedprio(pok_thread_id_t thread_id,
    uint32_t priority,
    uint32_t is_round_robin)
{
    return pok_syscall3(POK_SYSCALL_THREAD_SET_SCHEDPRIO,
        (uintptr_t)thread_id,
        (uintptr_t)priority,
        (uintptr_t)is_round_robin);
}
#endif

/* POK_SYSCALL_THREAD_STOP: pok_thread_stop_target() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_STOP(
    const pok_syscall_args_t* args)
{
    return pok_thread_stop_target(
        (pok_thread_id_t)args->arg1);
}
#else
static inline int32_t pok_thread_stop_target(pok_thread_id_t thread_id)
{
    return pok_syscall1(POK_SYSCALL_THREAD_STOP,
        (uintptr_t)thread_id);
}
#endif

/* POK_SYSCALL_THREAD_STOPSELF: pok_thread_stop() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_STOPSELF(
    const pok_syscall_args_t* args)
{
    (void) args;
    return pok_thread_stop();
}
#else
static inline int32_t pok_thread_stop(void)
{
    return pok_syscall0(POK_SYSCALL_THREAD_STOPSELF);
}
#endif

/* POK_SYSCALL_THREAD_FIND: pok_thread_find() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_THREAD_FIND(
    const pok_syscall_args_t* args)
{
    return pok_thread_find(
        (const char* JET_USER)args->arg1,
        (pok_thread_id_t* JET_USER)args->arg2);
}
#else
static inline int32_t pok_thread_find(const char* name,
    pok_thread_id_t* id)
{
    return pok_syscall2(POK_SYSCALL_THREAD_FIND,
        (uintptr_t)name,
        (uintptr_t)id);
}
#endif

/* POK_SYSCALL_RESCHED: jet_resched() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_RESCHED(
    const pok_syscall_args_t* args)
{
    (void) args;
    return jet_resched();
}
#else
static inline int32_t jet_resched(void)
{
    return pok_syscall0(POK_SYSCALL_RESCHED);
}
#endif

/* POK_SYSCALL_MSECTION_ENTER_HELPER: jet_msection_enter_helper() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MSECTION_ENTER_HELPER(
    const pok_syscall_args_t* args)
{
    return jet_msection_enter_helper(
        (msection_t* JET_USER)args->arg1);
}
#else
static inline int32_t jet_msection_enter_helper(msection_t* section)
{
    return pok_syscall1(POK_SYSCALL_MSECTION_ENTER_HELPER,
        (uintptr_t)section);
}
#endif

/* POK_SYSCALL_MSECTION_WAIT: jet_msection_wait() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MSECTION_WAIT(
    const pok_syscall_args_t* args)
{
    return jet_msection_wait(
        (msection_t* JET_USER)args->arg1,
        (const pok_time_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_msection_wait(msection_t* section,
    const pok_time_t* timeout)
{
    return pok_syscall2(POK_SYSCALL_MSECTION_WAIT,
        (uintptr_t)section,
        (uintptr_t)timeout);
}
#endif

/* POK_SYSCALL_MSECTION_WAIT_UNTIL: jet_msection_wait_until() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MSECTION_WAIT_UNTIL(
    const pok_syscall_args_t* args)
{
    return jet_msection_wait_until(
        (msection_t* JET_USER)args->arg1,
        (clockid_t)args->arg2,
        (const pok_time_t* JET_USER)args->arg3);
}
#else
static inline int32_t jet_msection_wait_until(msection_t* section,
    clockid_t clk_id,
    const pok_time_t* limit)
{
    return pok_syscall3(POK_SYSCALL_MSECTION_WAIT_UNTIL,
        (uintptr_t)section,
        (uintptr_t)clk_id,
        (uintptr_t)limit);
}
#endif

/* POK_SYSCALL_MSECTION_NOTIFY: jet_msection_notify() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MSECTION_NOTIFY(
    const pok_syscall_args_t* args)
{
    return jet_msection_notify(
        (msection_t* JET_USER)args->arg1,
        (pok_thread_id_t)args->arg2);
}
#else
static inline int32_t jet_msection_notify(msection_t* section,
    pok_thread_id_t thread_id)
{
    return pok_syscall2(POK_SYSCALL_MSECTION_NOTIFY,
        (uintptr_t)section,
        (uintptr_t)thread_id);
}
#endif

/* POK_SYSCALL_MSECTION_WQ_NOTIFY: jet_msection_wq_notify() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MSECTION_WQ_NOTIFY(
    const pok_syscall_args_t* args)
{
    return jet_msection_wq_notify(
        (msection_t* JET_USER)args->arg1,
        (msection_wq_t* JET_USER)args->arg2,
        (pok_bool_t)args->arg3);
}
#else
static inline int32_t jet_msection_wq_notify(msection_t* section,
    msection_wq_t* wq,
    pok_bool_t is_all)
{
    return pok_syscall3(POK_SYSCALL_MSECTION_WQ_NOTIFY,
        (uintptr_t)section,
        (uintptr_t)wq,
        (uintptr_t)is_all);
}
#endif

/* POK_SYSCALL_MSECTION_WQ_SIZE: jet_msection_wq_size() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MSECTION_WQ_SIZE(
    const pok_syscall_args_t* args)
{
    return jet_msection_wq_size(
        (msection_t* JET_USER)args->arg1,
        (msection_wq_t* JET_USER)args->arg2,
        (size_t* JET_USER)args->arg3);
}
#else
static inline int32_t jet_msection_wq_size(msection_t* section,
    msection_wq_t* wq,
    size_t* size)
{
    return pok_syscall3(POK_SYSCALL_MSECTION_WQ_SIZE,
        (uintptr_t)section,
        (uintptr_t)wq,
        (uintptr_t)size);
}
#endif

#ifdef POK_NEEDS_PARTITIONS
/*
 * POK_SYSCALL_PARTITION_SET_MODE: pok_partition_set_mode_current(), which the
 * libraries also call pok_partition_set_mode() (<core/partition.h>)
 */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_PARTITION_SET_MODE(
    const pok_syscall_args_t* args)
{
    return pok_partition_set_mode_current(
        (pok_partition_mode_e)args->arg1);
}
#else
static inline int32_t pok_partition_set_mode_current(pok_partition_mode_e mode)
{
    return pok_syscall1(POK_SYSCALL_PARTITION_SET_MODE,
        (uintptr_t)mode);
}
#endif

/* POK_SYSCALL_PARTITION_GET_STATUS: pok_current_partition_get_status() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_PARTITION_GET_STATUS(
    const pok_syscall_args_t* args)
{
    return pok_current_partition_get_status(
        (pok_partition_status_t* JET_USER)args->arg1);
}
#else
static inline int32_t pok_current_partition_get_status(
    pok_partition_status_t* status)
{
    return pok_syscall1(POK_SYSCALL_PARTITION_GET_STATUS,
        (uintptr_t)status);
}
#endif

/*
 * POK_SYSCALL_PARTITION_INC_LOCK_LEVEL: pok_current_partition_inc_lock_level(),
 * which the libraries also call pok_partition_inc_lock_level()
 * (<core/partition.h>)
 */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_PARTITION_INC_LOCK_LEVEL(
    const pok_syscall_args_t* args)
{
    return pok_current_partition_inc_lock_level(
        (int32_t* JET_USER)args->arg1);
}
#else
static inline int32_t pok_current_partition_inc_lock_level(int32_t* lock_level)
{
    return pok_syscall1(POK_SYSCALL_PARTITION_INC_LOCK_LEVEL,
        (uintptr_t)lock_level);
}
#endif

/*
 * POK_SYSCALL_PARTITION_DEC_LOCK_LEVEL: pok_current_partition_dec_lock_level(),
 * which the libraries also call pok_partition_dec_lock_level()
 * (<core/partition.h>)
 */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_PARTITION_DEC_LOCK_LEVEL(
    const pok_syscall_args_t* args)
{
    return pok_current_partition_dec_lock_level(
        (int32_t* JET_USER)args->arg1);
}
#else
static inline int32_t pok_current_partition_dec_lock_level(int32_t* lock_level)
{
    return pok_syscall1(POK_SYSCALL_PARTITION_DEC_LOCK_LEVEL,
        (uintptr_t)lock_level);
}
#endif
#endif /* POK_NEEDS_PARTITIONS */

#ifdef POK_NEEDS_ERROR_HANDLING
/* POK_SYSCALL_ERROR_HANDLER_CREATE: pok_error_thread_create() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_ERROR_HANDLER_CREATE(
    const pok_syscall_args_t* args)
{
    return pok_error_thread_create(
        (uint32_t)args->arg1,
        (void* JET_USER)args->arg2);
}
#else
static inline int32_t pok_error_thread_create(uint32_t stack_size,
    void* entry)
{
    return pok_syscall2(POK_SYSCALL_ERROR_HANDLER_CREATE,
        (uintptr_t)stack_size,
        (uintptr_t)entry);
}
#endif

/* POK_SYSCALL_ERROR_HANDLER_CONFIGURE: pok_error_thread_configure() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_ERROR_HANDLER_CONFIGURE(
    const pok_syscall_args_t* args)
{
    return pok_error_thread_configure(
        (uint32_t)args->arg1,
        (int32_t)args->arg2);
}
#else
static inline int32_t pok_error_thread_configure(uint32_t concurrency_control,
    int32_t processor_core_id)
{
    return pok_syscall2(POK_SYSCALL_ERROR_HANDLER_CONFIGURE,
        (uintptr_t)concurrency_control,
        (uintptr_t)processor_core_id);
}
#endif

/*
 * POK_SYSCALL_ERROR_RAISE_APPLICATION_ERROR:
 * pok_error_raise_application_error()
 */
#if defined(__JETOS_KERNEL__)
static inline int32_t
pok_syscall_wrapper_POK_SYSCALL_ERROR_RAISE_APPLICATION_ERROR(
    const pok_syscall_args_t* args)
{
    return pok_error_raise_application_error(
        (const char* JET_USER)args->arg1,
        (size_t)args->arg2);
}
#else
static inline int32_t pok_error_raise_application_error(const char* msg,
    size_t msg_size)
{
    return pok_syscall2(POK_SYSCALL_ERROR_RAISE_APPLICATION_ERROR,
        (uintptr_t)msg,
        (uintptr_t)msg_size);
}
#endif

/* POK_SYSCALL_ERROR_GET: pok_error_get() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_ERROR_GET(
    const pok_syscall_args_t* args)
{
    return pok_error_get(
        (pok_error_status_t* JET_USER)args->arg1,
        (void* JET_USER)args->arg2);
}
#else
static inline int32_t pok_error_get(pok_error_status_t* status,
    void* msg)
{
    return pok_syscall2(POK_SYSCALL_ERROR_GET,
        (uintptr_t)status,
        (uintptr_t)msg);
}
#endif

/*
 * POK_SYSCALL_ERROR_REPORT_APPLICATION_MESSAGE:
 * pok_error_report_application_message()
 */
#if defined(__JETOS_KERNEL__)
static inline int32_t
pok_syscall_wrapper_POK_SYSCALL_ERROR_REPORT_APPLICATION_MESSAGE(
    const pok_syscall_args_t* args)
{
    return pok_error_report_application_message(
        (const char* JET_USER)args->arg1,
        (size_t)args->arg2);
}
#else
static inline int32_t pok_error_report_application_message(const char* msg,
    size_t msg_size)
{
    return pok_syscall2(POK_SYSCALL_ERROR_REPORT_APPLICATION_MESSAGE,
        (uintptr_t)msg,
        (uintptr_t)msg_size);
}
#endif
#endif /* POK_NEEDS_ERROR_HANDLING */

/* POK_SYSCALL_ERROR_RAISE_OS_ERROR: pok_error_raise_os_error() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_ERROR_RAISE_OS_ERROR(
    const pok_syscall_args_t* args)
{
    return pok_error_raise_os_error(
        (const char* JET_USER)args->arg1,
        (size_t)args->arg2);
}
#else
static inline int32_t pok_error_raise_os_error(const char* msg,
    size_t msg_size)
{
    return pok_syscall2(POK_SYSCALL_ERROR_RAISE_OS_ERROR,
        (uintptr_t)msg,
        (uintptr_t)msg_size);
}
#endif

/* Middleware syscalls */

#ifdef POK_NEEDS_PORTS_SAMPLING
/* POK_SYSCALL_MIDDLEWARE_SAMPLING_CREATE: pok_port_sampling_create() */
#if defined(__JETOS_KERNEL__)
static inline int32_t
pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_SAMPLING_CREATE(
    const pok_syscall_args_t* args)
{
    return pok_port_sampling_create(
        (const char* JET_USER)args->arg1,
        (pok_port_size_t)args->arg2,
        (pok_port_direction_t)args->arg3,
        (const pok_time_t* JET_USER)args->arg4,
        (pok_port_id_t* JET_USER)args->arg5);
}
#else
static inline int32_t pok_port_sampling_create(const char* name,
    pok_port_size_t size,
    pok_port_direction_t direction,
    const pok_time_t* refresh,
    pok_port_id_t* id)
{
    return pok_syscall5(POK_SYSCALL_MIDDLEWARE_SAMPLING_CREATE,
        (uintptr_t)name,
        (uintptr_t)size,
        (uintptr_t)direction,
        (uintptr_t)refresh,
        (uintptr_t)id);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_SAMPLING_WRITE: pok_port_sampling_write() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_SAMPLING_WRITE(
    const pok_syscall_args_t* args)
{
    return pok_port_sampling_write(
        (pok_port_id_t)args->arg1,
        (const void* JET_USER)args->arg2,
        (pok_port_size_t)args->arg3);
}
#else
static inline int32_t pok_port_sampling_write(pok_port_id_t id,
    const void* data,
    pok_port_size_t len)
{
    return pok_syscall3(POK_SYSCALL_MIDDLEWARE_SAMPLING_WRITE,
        (uintptr_t)id,
        (uintptr_t)data,
        (uintptr_t)len);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_SAMPLING_READ: pok_port_sampling_read() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_SAMPLING_READ(
    const pok_syscall_args_t* args)
{
    return pok_port_sampling_read(
        (pok_port_id_t)args->arg1,
        (void* JET_USER)args->arg2,
        (pok_port_size_t* JET_USER)args->arg3,
        (pok_bool_t* JET_USER)args->arg4);
}
#else
static inline int32_t pok_port_sampling_read(pok_port_id_t id,
    void* data,
    pok_port_size_t* len,
    pok_bool_t* valid)
{
    return pok_syscall4(POK_SYSCALL_MIDDLEWARE_SAMPLING_READ,
        (uintptr_t)id,
        (uintptr_t)data,
        (uintptr_t)len,
        (uintptr_t)valid);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_SAMPLING_ID: pok_port_sampling_id() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_SAMPLING_ID(
    const pok_syscall_args_t* args)
{
    return pok_port_sampling_id(
        (const char* JET_USER)args->arg1,
        (pok_port_id_t* JET_USER)args->arg2);
}
#else
static inline int32_t pok_port_sampling_id(const char* name,
    pok_port_id_t* id)
{
    return pok_syscall2(POK_SYSCALL_MIDDLEWARE_SAMPLING_ID,
        (uintptr_t)name,
        (uintptr_t)id);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_SAMPLING_STATUS: pok_port_sampling_status() */
#if defined(__JETOS_KERNEL__)
static inline int32_t
pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_SAMPLING_STATUS(
    const pok_syscall_args_t* args)
{
    return pok_port_sampling_status(
        (pok_port_id_t)args->arg1,
        (pok_port_sampling_status_t* JET_USER)args->arg2);
}
#else
static inline int32_t pok_port_sampling_status(pok_port_id_t id,
    pok_port_sampling_status_t* status)
{
    return pok_syscall2(POK_SYSCALL_MIDDLEWARE_SAMPLING_STATUS,
        (uintptr_t)id,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_SAMPLING_CHECK: pok_port_sampling_check() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_SAMPLING_CHECK(
    const pok_syscall_args_t* args)
{
    return pok_port_sampling_check(
        (pok_port_id_t)args->arg1);
}
#else
static inline int32_t pok_port_sampling_check(pok_port_id_t id)
{
    return pok_syscall1(POK_SYSCALL_MIDDLEWARE_SAMPLING_CHECK,
        (uintptr_t)id);
}
#endif
#endif /* POK_NEEDS_PORTS_SAMPLING */

#ifdef POK_NEEDS_PORTS_QUEUEING
/* POK_SYSCALL_MIDDLEWARE_QUEUEING_CREATE: pok_port_queuing_create_packed() */
#if defined(__JETOS_KERNEL__)
static inline int32_t
pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_QUEUEING_CREATE(
    const pok_syscall_args_t* args)
{
    return pok_port_queuing_create_packed(
        (const char* JET_USER)args->arg1,
        (const pok_port_queuing_create_arg_t* JET_USER)args->arg2,
        (pok_port_id_t* JET_USER)args->arg3);
}
#else
static inline int32_t pok_port_queuing_create_packed(const char* name,
    const pok_port_queuing_create_arg_t* arg,
    pok_port_id_t* id)
{
    return pok_syscall3(POK_SYSCALL_MIDDLEWARE_QUEUEING_CREATE,
        (uintptr_t)name,
        (uintptr_t)arg,
        (uintptr_t)id);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_QUEUEING_SEND: pok_port_queuing_send() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_QUEUEING_SEND(
    const pok_syscall_args_t* args)
{
    return pok_port_queuing_send(
        (pok_port_id_t)args->arg1,
        (const void* JET_USER)args->arg2,
        (pok_port_size_t)args->arg3,
        (const pok_time_t* JET_USER)args->arg4);
}
#else
static inline int32_t pok_port_queuing_send(pok_port_id_t id,
    const void* data,
    pok_port_size_t len,
    const pok_time_t* timeout)
{
    return pok_syscall4(POK_SYSCALL_MIDDLEWARE_QUEUEING_SEND,
        (uintptr_t)id,
        (uintptr_t)data,
        (uintptr_t)len,
        (uintptr_t)timeout);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_QUEUEING_RECEIVE: pok_port_queuing_receive() */
#if defined(__JETOS_KERNEL__)
static inline int32_t
pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_QUEUEING_RECEIVE(
    const pok_syscall_args_t* args)
{
    return pok_port_queuing_receive(
        (pok_port_id_t)args->arg1,
        (const pok_time_t* JET_USER)args->arg2,
        (void* JET_USER)args->arg3,
        (pok_port_size_t* JET_USER)args->arg4);
}
#else
static inline int32_t pok_port_queuing_receive(pok_port_id_t id,
    const pok_time_t* timeout,
    void* data,
    pok_port_size_t* len)
{
    return pok_syscall4(POK_SYSCALL_MIDDLEWARE_QUEUEING_RECEIVE,
        (uintptr_t)id,
        (uintptr_t)timeout,
        (uintptr_t)data,
        (uintptr_t)len);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_QUEUEING_ID: pok_port_queuing_id() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_QUEUEING_ID(
    const pok_syscall_args_t* args)
{
    return pok_port_queuing_id(
        (const char* JET_USER)args->arg1,
        (pok_port_id_t* JET_USER)args->arg2);
}
#else
static inline int32_t pok_port_queuing_id(const char* name,
    pok_port_id_t* id)
{
    return pok_syscall2(POK_SYSCALL_MIDDLEWARE_QUEUEING_ID,
        (uintptr_t)name,
        (uintptr_t)id);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_QUEUEING_STATUS: pok_port_queuing_status() */
#if defined(__JETOS_KERNEL__)
static inline int32_t
pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_QUEUEING_STATUS(
    const pok_syscall_args_t* args)
{
    return pok_port_queuing_status(
        (pok_port_id_t)args->arg1,
        (pok_port_queuing_status_t* JET_USER)args->arg2);
}
#else
static inline int32_t pok_port_queuing_status(pok_port_id_t id,
    pok_port_queuing_status_t* status)
{
    return pok_syscall2(POK_SYSCALL_MIDDLEWARE_QUEUEING_STATUS,
        (uintptr_t)id,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_MIDDLEWARE_QUEUEING_CLEAR: pok_port_queuing_clear() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MIDDLEWARE_QUEUEING_CLEAR(
    const pok_syscall_args_t* args)
{
    return pok_port_queuing_clear(
        (pok_port_id_t)args->arg1);
}
#else
static inline int32_t pok_port_queuing_clear(pok_port_id_t id)
{
    return pok_syscall1(POK_SYSCALL_MIDDLEWARE_QUEUEING_CLEAR,
        (uintptr_t)id);
}
#endif
#endif /* POK_NEEDS_PORTS_QUEUEING */

/* POK_SYSCALL_MEMORY_BLOCK_GET_STATUS: pok_memory_block_get_status() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_MEMORY_BLOCK_GET_STATUS(
    const pok_syscall_args_t* args)
{
    return pok_memory_block_get_status(
        (const char* JET_USER)args->arg1,
        (jet_memory_block_status_t* JET_USER)args->arg2);
}
#else
static inline int32_t pok_memory_block_get_status(const char* name,
    jet_memory_block_status_t* status)
{
    return pok_syscall2(POK_SYSCALL_MEMORY_BLOCK_GET_STATUS,
        (uintptr_t)name,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_SHM_OPEN: jet_shm_open() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SHM_OPEN(
    const pok_syscall_args_t* args)
{
    return jet_shm_open(
        (const char* JET_USER)args->arg1,
        (uint32_t)args->arg2,
        (uint32_t)args->arg3,
        (jet_shm_status_t* JET_USER)args->arg4);
}
#else
static inline int32_t jet_shm_open(const char* name, uint32_t flags,
    uint32_t mode, jet_shm_status_t* status)
{
    return pok_syscall4(POK_SYSCALL_SHM_OPEN,
        (uintptr_t)name,
        (uintptr_t)flags,
        (uintptr_t)mode,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_SHM_TRUNCATE: jet_shm_truncate() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SHM_TRUNCATE(
    const pok_syscall_args_t* args)
{
    return jet_shm_truncate(
        (uint32_t)args->arg1,
        (size_t)args->arg2);
}
#else
static inline int32_t jet_shm_truncate(uint32_t id, size_t size)
{
    return pok_syscall2(POK_SYSCALL_SHM_TRUNCATE,
        (uintptr_t)id,
        (uintptr_t)size);
}
#endif

/* POK_SYSCALL_SHM_MAP: jet_shm_map() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SHM_MAP(
    const pok_syscall_args_t* args)
{
    return jet_shm_map(
        (uint32_t)args->arg1,
        (const jet_shm_part_t* JET_USER)args->arg2,
        (uintptr_t* JET_USER)args->arg3);
}
#else
static inline int32_t jet_shm_map(uint32_t id, const jet_shm_part_t* part,
    uintptr_t* address)
{
    return pok_syscall3(POK_SYSCALL_SHM_MAP,
        (uintptr_t)id,
        (uintptr_t)part,
        (uintptr_t)address);
}
#endif

/* POK_SYSCALL_SHM_GET_STATUS: jet_shm_get_status() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SHM_GET_STATUS(
    const pok_syscall_args_t* args)
{
    return jet_shm_get_status(
        (const char* JET_USER)args->arg1,
        (jet_shm_status_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_shm_get_status(const char* name,
    jet_shm_status_t* status)
{
    return pok_syscall2(POK_SYSCALL_SHM_GET_STATUS,
        (uintptr_t)name,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_SHM_LOOK: jet_shm_look() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SHM_LOOK(
    const pok_syscall_args_t* args)
{
    return jet_shm_look(
        (uint32_t)args->arg1,
        (jet_shm_status_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_shm_look(uint32_t id, jet_shm_status_t* status)
{
    return pok_syscall2(POK_SYSCALL_SHM_LOOK,
        (uintptr_t)id,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_SOCKET_OPEN: jet_socket_open() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SOCKET_OPEN(
    const pok_syscall_args_t* args)
{
    return jet_socket_open(
        (uint32_t)args->arg1,
        (jet_socket_status_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_socket_open(uint32_t number, jet_socket_status_t*
    status)
{
    return pok_syscall2(POK_SYSCALL_SOCKET_OPEN,
        (uintptr_t)number,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_SOCKET_CLOSE: jet_socket_close() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SOCKET_CLOSE(
    const pok_syscall_args_t* args)
{
    return jet_socket_close(
        (uint32_t)args->arg1);
}
#else
static inline int32_t jet_socket_close(uint32_t id)
{
    return pok_syscall1(POK_SYSCALL_SOCKET_CLOSE,
        (uintptr_t)id);
}
#endif

/* POK_SYSCALL_SOCKET_JOIN: jet_socket_join() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SOCKET_JOIN(
    const pok_syscall_args_t* args)
{
    return jet_socket_join(
        (uint32_t)args->arg1,
        (uint32_t)args->arg2,
        (pok_bool_t)args->arg3);
}
#else
static inline int32_t jet_socket_join(uint32_t id, uint32_t group, pok_bool_t
    is_member)
{
    return pok_syscall3(POK_SYSCALL_SOCKET_JOIN,
        (uintptr_t)id,
        (uintptr_t)group,
        (uintptr_t)is_member);
}
#endif

/* POK_SYSCALL_SOCKET_SEND: jet_socket_send() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SOCKET_SEND(
    const pok_syscall_args_t* args)
{
    return jet_socket_send(
        (const void* JET_USER)args->arg1,
        (size_t)args->arg2,
        (const jet_socket_route_t* JET_USER)args->arg3);
}
#else
static inline int32_t jet_socket_send(const void* data, size_t size,
    const jet_socket_route_t* route)
{
    return pok_syscall3(POK_SYSCALL_SOCKET_SEND,
        (uintptr_t)data,
        (uintptr_t)size,
        (uintptr_t)route);
}
#endif

/* POK_SYSCALL_SOCKET_RECEIVE: jet_socket_receive() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SOCKET_RECEIVE(
    const pok_syscall_args_t* args)
{
    return jet_socket_receive(
        (uint32_t)args->arg1,
        (void* JET_USER)args->arg2,
        (size_t)args->arg3,
        (uint32_t)args->arg4,
        (jet_socket_message_t* JET_USER)args->arg5);
}
#else
static inline int32_t jet_socket_receive(uint32_t id, void* data, size_t size,
    uint32_t flags, jet_socket_message_t* message)
{
    return pok_syscall5(POK_SYSCALL_SOCKET_RECEIVE,
        (uintptr_t)id,
        (uintptr_t)data,
        (uintptr_t)size,
        (uintptr_t)flags,
        (uintptr_t)message);
}
#endif

/* POK_SYSCALL_SOCKET_WAIT: jet_socket_wait() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SOCKET_WAIT(
    const pok_syscall_args_t* args)
{
    return jet_socket_wait(
        (msection_t* JET_USER)args->arg1,
        (uint32_t)args->arg2,
        (const jet_socket_room_t* JET_USER)args->arg3,
        (uint32_t)args->arg4,
        (const pok_time_t* JET_USER)args->arg5);
}
#else
static inline int32_t jet_socket_wait(msection_t* section, uint32_t ports,
    const jet_socket_room_t* rooms, uint32_t nrooms, const pok_time_t* limit)
{
    return pok_syscall5(POK_SYSCALL_SOCKET_WAIT,
        (uintptr_t)section,
        (uintptr_t)ports,
        (uintptr_t)rooms,
        (uintptr_t)nrooms,
        (uintptr_t)limit);
}
#endif

/* POK_SYSCALL_SOCKET_SET_BUFFER: jet_socket_set_buffer() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_SOCKET_SET_BUFFER(
    const pok_syscall_args_t* args)
{
    return jet_socket_set_buffer(
        (uint32_t)args->arg1,
        (uint32_t)args->arg2);
}
#else
static inline int32_t jet_socket_set_buffer(uint32_t id, uint32_t size)
{
    return pok_syscall2(POK_SYSCALL_SOCKET_SET_BUFFER,
        (uintptr_t)id,
        (uintptr_t)size);
}
#endif

/* POK_SYSCALL_VOLUME_GET_STATUS: jet_volume_get_status() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_VOLUME_GET_STATUS(
    const pok_syscall_args_t* args)
{
    return jet_volume_get_status(
        (uint32_t)args->arg1,
        (jet_volume_status_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_volume_get_status(uint32_t volume,
    jet_volume_status_t* status)
{
    return pok_syscall2(POK_SYSCALL_VOLUME_GET_STATUS,
        (uintptr_t)volume,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_FILE_OPEN: jet_file_open() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_OPEN(
    const pok_syscall_args_t* args)
{
    return jet_file_open(
        (const jet_file_path_t* JET_USER)args->arg1,
        (uint32_t)args->arg2,
        (uint32_t)args->arg3,
        (jet_file_status_t* JET_USER)args->arg4);
}
#else
static inline int32_t jet_file_open(const jet_file_path_t* path, uint32_t flags,
    uint32_t mode, jet_file_status_t* status)
{
    return pok_syscall4(POK_SYSCALL_FILE_OPEN,
        (uintptr_t)path,
        (uintptr_t)flags,
        (uintptr_t)mode,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_FILE_CLOSE: jet_file_close() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_CLOSE(
    const pok_syscall_args_t* args)
{
    return jet_file_close(
        (uint32_t)args->arg1);
}
#else
static inline int32_t jet_file_close(uint32_t id)
{
    return pok_syscall1(POK_SYSCALL_FILE_CLOSE,
        (uintptr_t)id);
}
#endif

/* POK_SYSCALL_FILE_READ: jet_file_read() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_READ(
    const pok_syscall_args_t* args)
{
    return jet_file_read(
        (uint32_t)args->arg1,
        (void* JET_USER)args->arg2,
        (jet_file_part_t* JET_USER)args->arg3);
}
#else
static inline int32_t jet_file_read(uint32_t id, void* data,
    jet_file_part_t* part)
{
    return pok_syscall3(POK_SYSCALL_FILE_READ,
        (uintptr_t)id,
        (uintptr_t)data,
        (uintptr_t)part);
}
#endif

/* POK_SYSCALL_FILE_WRITE: jet_file_write() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_WRITE(
    const pok_syscall_args_t* args)
{
    return jet_file_write(
        (uint32_t)args->arg1,
        (const void* JET_USER)args->arg2,
        (jet_file_part_t* JET_USER)args->arg3);
}
#else
static inline int32_t jet_file_write(uint32_t id, const void* data,
    jet_file_part_t* part)
{
    return pok_syscall3(POK_SYSCALL_FILE_WRITE,
        (uintptr_t)id,
        (uintptr_t)data,
        (uintptr_t)part);
}
#endif

/* POK_SYSCALL_FILE_RESIZE: jet_file_resize() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_RESIZE(
    const pok_syscall_args_t* args)
{
    return jet_file_resize(
        (uint32_t)args->arg1,
        (uint64_t)args->arg2);
}
#else
static inline int32_t jet_file_resize(uint32_t id, uint64_t size)
{
    return pok_syscall2(POK_SYSCALL_FILE_RESIZE,
        (uintptr_t)id,
        (uintptr_t)size);
}
#endif

/* POK_SYSCALL_FILE_SYNC: jet_file_sync() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_SYNC(
    const pok_syscall_args_t* args)
{
    return jet_file_sync(
        (uint32_t)args->arg1);
}
#else
static inline int32_t jet_file_sync(uint32_t id)
{
    return pok_syscall1(POK_SYSCALL_FILE_SYNC,
        (uintptr_t)id);
}
#endif

/* POK_SYSCALL_FILE_GET_STATUS: jet_file_get_status() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_GET_STATUS(
    const pok_syscall_args_t* args)
{
    return jet_file_get_status(
        (uint32_t)args->arg1,
        (jet_file_status_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_file_get_status(uint32_t id,
    jet_file_status_t* status)
{
    return pok_syscall2(POK_SYSCALL_FILE_GET_STATUS,
        (uintptr_t)id,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_FILE_READ_DIRECTORY: jet_file_read_directory() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_READ_DIRECTORY(
    const pok_syscall_args_t* args)
{
    return jet_file_read_directory(
        (uint32_t)args->arg1,
        (jet_file_entry_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_file_read_directory(uint32_t id,
    jet_file_entry_t* entry)
{
    return pok_syscall2(POK_SYSCALL_FILE_READ_DIRECTORY,
        (uintptr_t)id,
        (uintptr_t)entry);
}
#endif

/* POK_SYSCALL_FILE_FIND: jet_file_find() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_FIND(
    const pok_syscall_args_t* args)
{
    return jet_file_find(
        (const jet_file_path_t* JET_USER)args->arg1,
        (jet_file_status_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_file_find(const jet_file_path_t* path,
    jet_file_status_t* status)
{
    return pok_syscall2(POK_SYSCALL_FILE_FIND,
        (uintptr_t)path,
        (uintptr_t)status);
}
#endif

/* POK_SYSCALL_FILE_MAKE_DIRECTORY: jet_file_make_directory() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_MAKE_DIRECTORY(
    const pok_syscall_args_t* args)
{
    return jet_file_make_directory(
        (const jet_file_path_t* JET_USER)args->arg1,
        (uint32_t)args->arg2);
}
#else
static inline int32_t jet_file_make_directory(const jet_file_path_t* path,
    uint32_t mode)
{
    return pok_syscall2(POK_SYSCALL_FILE_MAKE_DIRECTORY,
        (uintptr_t)path,
        (uintptr_t)mode);
}
#endif

/* POK_SYSCALL_FILE_LINK: jet_file_link() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_LINK(
    const pok_syscall_args_t* args)
{
    return jet_file_link(
        (const jet_file_path_t* JET_USER)args->arg1,
        (const jet_file_path_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_file_link(const jet_file_path_t* from,
    const jet_file_path_t* to)
{
    return pok_syscall2(POK_SYSCALL_FILE_LINK,
        (uintptr_t)from,
        (uintptr_t)to);
}
#endif

/* POK_SYSCALL_FILE_REMOVE: jet_file_remove() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_REMOVE(
    const pok_syscall_args_t* args)
{
    return jet_file_remove(
        (const jet_file_path_t* JET_USER)args->arg1,
        (pok_bool_t)args->arg2);
}
#else
static inline int32_t jet_file_remove(const jet_file_path_t* path,
    pok_bool_t is_directory)
{
    return pok_syscall2(POK_SYSCALL_FILE_REMOVE,
        (uintptr_t)path,
        (uintptr_t)is_directory);
}
#endif

/* POK_SYSCALL_FILE_RENAME: jet_file_rename() */
#if defined(__JETOS_KERNEL__)
static inline int32_t pok_syscall_wrapper_POK_SYSCALL_FILE_RENAME(
    const pok_syscall_args_t* args)
{
    return jet_file_rename(
        (const jet_file_path_t* JET_USER)args->arg1,
        (const jet_file_path_t* JET_USER)args->arg2);
}
#else
static inline int32_t jet_file_rename(const jet_file_path_t* from,
    const jet_file_path_t* to)
{
    return pok_syscall2(POK_SYSCALL_FILE_RENAME,
        (uintptr_t)from,
        (uintptr_t)to);
}
#endif

#endif /* JET_UAPI_SYSCALL_MAP_ARINC_H */
