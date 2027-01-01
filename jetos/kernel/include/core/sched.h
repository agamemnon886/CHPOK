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
 * Modified by Kirill Brazhnikov, 2026-10-31: added
 * pok_partition_return_user_fp().
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; __user/__kuser are renamed
 * JET_USER/JET_KUSER; slot durations and offsets are pok_time_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; Doxygen comments for the file and its types (with their members).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macro QEMU_TRACING of
 * kernel/core/sched.c is moved here; the Doxygen comment of the file is removed
 * (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: pok_config_scheduling_major_frame
 * is removed: nothing reads it.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/include/core/sched.h; the comments name the files by their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: JET_KERNEL_STACKS.
 * Pok_sched_slot_is_over(). Pok_sched_update_timer(), SCHED_TIMER_OFF.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: jet_partition_cpu_time().
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: pok_sched_timer_ends_slot()
 * replaces pok_sched_slot_is_over().
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: jet_module_name.
 */


#ifndef POK_SCHED_H
#define POK_SCHED_H

#include <config.h>

#include <types.h>
#include <errno.h>
#include <core/partition.h>
#include <common.h>

/**
 * @macroname JET_KERNEL_STACKS
 *
 * @description
 * How many stacks the kernel takes from its heap that belong to no partition of
 * the configuration: those of the idle partition (pok_sched_init()), of the
 * monitor (pok_monitor_thread_init()), of the GDB server
 * (pok_gdb_thread_init()), and of the idle state (pok_sched_start()). Each has
 * KERNEL_STACK_SIZE_DEFAULT bytes.
 */
#define JET_KERNEL_STACKS 4U

/**
 * @macroname SCHED_TIMER_OFF
 *
 * @description
 * The time that the timer of the board is set to when it isn't set: later than
 * every other one.
 */
#define SCHED_TIMER_OFF INT64_MAX

/* 
 * Partition which does nothing.
 * 
 * It may be used in scheduling for time intervals which are not assigned
 * to other partitions.
 * 
 * This partition is used in deployment.c instead of special partition
 * (like GDB or monitor) which support is not enabled in the config.
 */
extern pok_partition_t partition_idle;


#ifdef POK_NEEDS_MONITOR
/*
 * Monitor partition.
 * 
 * It is defined in deployment.c.
 * 
 * For take effect, this partition should be assigned to a slot
 * in deployment.c.
 */
extern pok_partition_t partition_monitor;
#endif /* POK_NEEDS_MONITOR */

#ifdef POK_NEEDS_GDB

/*
 * GDB partition.
 * 
 * It should be defined in deployment.c and slot should be assigned to it.
 */
extern pok_partition_t partition_gdb;
#endif /* POK_NEEDS_GDB */

/**
 * @typename pok_sched_slot_t
 *
 * @description
 * A slot of the module's schedule (a window of the major time frame), set in
 * deployment.c.
 */
typedef struct
{
    pok_time_t duration; /**< Its duration. */
    pok_time_t offset; /**< Its offset in the major time frame. */

    pok_partition_t* partition; /**< The partition that runs in it. */

    /**
     * Whether the periodic processes of the partition start in it.
     */
    pok_bool_t periodic_processing_start;

    uint32_t id; /**< Its identifier. */
} pok_sched_slot_t;

/*
 * The name of the module, which is empty if its configuration gives none.
 *
 * Set in deployment.c.
 */
extern const char jet_module_name[MAX_NAME_LENGTH + 1];

/*
 * Array of schedule slots.
 * 
 * Set in deployment.c.
 */
extern const pok_sched_slot_t pok_module_sched[];

/*
 * Number of schedule slots.
 * 
 * Set in deployment.c.
 */
extern const uint8_t pok_module_sched_n;

/** @prototypes */
void pok_sched_init(void); /* Initialize scheduling stuff */


/*
 *  Starts critical section, when scheduler will not run.
 * 
 * Shouldn't be called from interrupt handler
 * (see pok_preemption_disable_from_interrupt below).
 * 
 * NOTE: Critical sections are NOT reentrant.
 */
void pok_preemption_disable(void);

/*
 *  Ends critical section, and runs scheduler.
 * 
 * Should be paired with pok_preemption_disable or
 * pok_preemption_disable_from_interrupt.
 */
void pok_preemption_enable(void);

/*
 *  Ends critical section without running scheduler.
 * 
 * Should be paired with pok_preemption_disable or
 * pok_preemption_disable_from_interrupt.
 * 
 * Should be used only if no action in the critical section affects
 * scheduler. Otherwise pok_preemption_enable() should be used.
 */
void __pok_preemption_enable(void);


/* 
 * Mark scheduler state as needed to be rechecked.
 * 
 * If called outside of critical section, action will be taken at next
 * scheduler run.
 */
void pok_sched_invalidate(void);

/*
 * Disables preemption in interrupt handler.
 * 
 * If preemption is not disabled by normal context, disable it
 * and return TRUE.
 * 
 * Otherwise return FALSE.
 * 
 * DEV: If preemption will be implemented via disabling interrupts,
 * this will return TRUE always.
 */
pok_bool_t pok_preemption_disable_from_interrupt(void);

/*
 * Set `invalidate` flag for scheduler.
 * 
 * Can be called outside of critical section. So scheduler will found
 * the flag set on the next call.
 */
void pok_sched_invalidate(void);

/*
 * Disable preemption before scheduler (re)start.
 * 
 * DEV: When kernel is initialized, this function should be called
 * before enabling interrupts. So, triggering timer interrupt will
 * not call scheduler until it will be ready.
 */
void pok_preemption_off(void);

/*
 * Start scheduler.
 * 
 * Never returns.
 * 
 * Should be called from context, different from ones used by partitions.
 * 
 * Assume partitions to be initialized at this step.
 */
void pok_sched_start(void);

/*
 * Retart scheduler.
 * 
 * Never returns.
 * 
 * Should be called from context, different from ones used by partitions.
 */
void pok_sched_restart(void);

/*
 * Should be called from interrupt handler after time is changed.
 * 
 * Called with disabled interrupts.
 */
void pok_sched_on_time_changed(void);

/*
 * Set the timer of the board to the next moment at which the kernel has
 * something to do, if it isn't set to an earlier one: when the end of the slot,
 * the timer of the current partition or the text for the console has changed.
 * Has to be called with interrupts disabled.
 */
void pok_sched_update_timer(void);

/*
 * Whether the timer of the board is set to the end of the current slot, so that
 * its interrupt has to do nothing else before the next slot begins.
 */
pok_bool_t pok_sched_timer_ends_slot(void);

/*
 * The time of a clock that runs only while the current partition has the
 * processor, in nanoseconds. Has to be called with preemption disabled.
 */
pok_time_t jet_partition_cpu_time(void);

/*
 * Return next release point for periodic process in current partition.
 * 
 * May be used by partition-specific code.
 */
pok_time_t get_next_periodic_processing_start(void);


/*
 * Jump into user code from partition.
 * 
 * `entry` and `stack_addr` denotes pointers to initial user-space
 * entries and stack values correspondingly.
 * 
 * `stack_kernel` is kernel stack which will be used for interrupts
 * occured while user-space code is executed.
 * 
 * Some part of this functions is executed with global(!) preemption
 * disabled, because its architecture-specific code uses registers
 * which are not stored on common context switch.
 * 
 * Also, just before jumping into user space local preemption is
 * enabled. It is assumed that partition never trust to user in
 * preemption-related things. Because of enabled local preemption
 * all pending callbacks for partition are triggered.
 */
void pok_partition_jump_user(void (* JET_USER entry)(void),
    jet_ustack_t stack_user,
    jet_stack_t stack_kernel);

/*
 * Return to the user space.
 *
 * Called from interrupt after partition has finished to process it.
 *
 * Just before jumping into user space local preemption is
 * enabled. It is assumed that partition never trust to user in
 * preemption-related things. Because of enabled local preemption
 * all pending callbacks for partition are triggered.
 */
void pok_partition_return_user(void);

/*
 * Restore floating point registers of the current thread, if the last
 * thread which used them is another one.
 *
 * Should be called (with preemption disabled) just before returning
 * to user space, whenever the thread to return to may differ from the
 * one which entered the kernel (e.g. on return from interrupt after
 * a partition switch).
 *
 * Called by pok_partition_return_user().
 */
void pok_partition_return_user_fp(void);

/* 
 * Restart current partition.
 * 
 * Because this function is called by partition itself,
 * '.restarted_externally' flag is not set.
 */
void pok_partition_restart(void);

/** @endprototypes */

/**
 * @macroname QEMU_TRACING
 *
 * @description
 * Set to 1 to trace the scheduling with QEMU (its variables and code in
 * pok_sched()); 0 leaves them out.
 */
#define QEMU_TRACING 0

#endif /* !POK_SCHED_H */
