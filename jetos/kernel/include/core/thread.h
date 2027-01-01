/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2014, 2016 ISPRAS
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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; __user/__kuser are renamed
 * JET_USER/JET_KUSER; braces around all if/else/loop bodies; U suffixes
 * for unsigned constants; next_activation is a pok_time_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of mixed
 * precedence are parenthesized; deviations are documented where a guideline
 * can't be followed; the structure tag is pok_thread instead of the reserved
 * _pok_thread; the msection syscalls are declared here instead of only in the
 * generated syscall map. Long lines are wrapped at 80 columns. The parameters
 * have the names and qualifiers of the definitions (Rule 8.3).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation; long member comments are wrapped.
 *
 * Modified by Kirill Brazhnikov, 2026-11-12: Doxygen headers for its types
 * and comments for their members; the function declarations are hidden from
 * Doxygen (\cond), which would otherwise document the functions a second
 * time, in the section of this header.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct delayed_event and struct
 * delayed_event_queue are typedefs, delayed_event_t and delayed_event_queue_t;
 * struct jet_context is used as the typedef jet_context_t (declared in
 * asp/cswitch.h); Doxygen headers for its macros; the structures and enums are
 * used by their typedef names: interrupt_frame, jet_fp_store_t, list_head_t,
 * msection_t, msection_wq_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_deadline_e (was pok_deadline_t), pok_queuing_discipline_e (was
 * pok_queuing_discipline_t), pok_ret_e (was pok_ret_t), pok_state_e (was
 * pok_state_t); the Doxygen comment of the file is removed (header files are
 * not documented); the Doxygen headers of the static inline functions are plain
 * comments (they are not documented).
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
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed:
 * the results of the kernel's services are EOK and the error numbers of POSIX
 * (<errno.h>) instead of the POK_ERRNO_* codes, and their type is int32_t
 * instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: DEFAULT_STACK_SIZE is
 * removed: the kernel stack of a partition has KERNEL_STACK_SIZE_DEFAULT bytes
 * (<asp/arch.h>), as all others.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the comment of pok_thread_create()
 * says when it returns EAGAIN.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: there is always a 0 behind the
 * name of a process, also if it has all 30 characters: it is printed as a
 * string.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: user_stack_addr, the address of a
 * stack that the partition gives itself. cpu_time, the processor time of a
 * thread, and jet_thread_cpu_time().
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: is_round_robin and slice_end: the
 * time slices of a thread. jet_thread_set_schedparam(),
 * jet_thread_set_schedprio() and jet_msection_wait_until(). calendar_limit.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: socket_ports and
 * jet_socket_wait(). is_room_wanted and jet_socket_wait_room().
 */

#ifndef POK_THREAD_H
#define POK_THREAD_H

#include <config.h>
#include <sys/types.h>

// Note: Should come before possible inclusion of <core/partition.h>

#include <uapi/thread_types.h>
#include <uapi/msection.h>
#include <uapi/socket_types.h>

#include <types.h>
#include <errno.h>

#include <core/delayed_event.h>
#include <list.h>

#include <asp/cswitch.h>

#include <core/space.h>

#ifdef POK_NEEDS_ERROR_HANDLING

/**
 * @typename pok_thread_error_bits_t
 *
 * @description
 * Bits signalled about different *sources* of error.
 * 
 * NOTE: Different bits may be mapped to the same error id.
 * This is needed, because errors may be set async, while error handler
 * is executed.
 */
typedef uint8_t pok_thread_error_bits_t;

/**
 * @name Error bits of a thread
 * The bits of pok_thread_error_bits_t: the sources of the errors signalled
 * for a thread (error_bits of pok_thread_t).
 * @{
 */

/**
 * @macroname POK_THREAD_ERROR_BIT_SYNC
 *
 * @description
 * Synchronous error has been generated for thread.
 * 
 * Because synchronous errors cannot be generated while thread is
 * inactive, and after each of them error handler will be launched,
 * at most one error can be active for given thread.
 * 
 * Moreover, as error handler preempts all other threads, at most
 * one syncrhonouse error can be active for *whole partition*.
 * 
 * Because of that, sync error id is stored in @p partition.sync_error.
 * 
 * Fault address is stored in partition.sync_error_fault_address.
 *
 * In case of application error thread.wait_buffer.src points to the
 * message and thread.wait_len contains length of that message.
 * 
 * NOTE: Thread's fields 'wait_buffer' and 'wait_len' are not reseted on
 * 'thread_stop()'/'thread_start()' calls.
 * So, information about error remains while error handler is executed.
 */
#define POK_THREAD_ERROR_BIT_SYNC 1U
/**
 * @macroname POK_THREAD_ERROR_BIT_DEADLINE
 *
 * @description
 * Deadline triggered.
 * 
 * Error id is POK_ERROR_ID_DEADLINE_MISSED.
 * 
 * Fault address is NULL.
 */
#define POK_THREAD_ERROR_BIT_DEADLINE 2U

/**
 * @macroname POK_THREAD_ERROR_BIT_DEADLINE_OOR
 *
 * @description
 * While calculating next deadline, resulted time is out-of-range.
 * 
 * Error id is POK_ERROR_ID_ILLEGAL_REQUEST.
 * 
 * Fault address is NULL.
 * 
 * Note: While this event is incompatible with previous one
 * (Deadline missed), we need different bits for distinguish them.
 */
#define POK_THREAD_ERROR_BIT_DEADLINE_OOR 4U

/** @} */

#endif /* POK_NEEDS_ERROR_HANDLING */

/**
 * @typename pok_thread_t
 *
 * @description
 * A thread of the kernel: an ARINC 653 process of a partition, or a
 * partition's main or error handler thread. It holds the attributes given
 * when the process is created, its state, its events (deadline, delays),
 * what it waits for, its contexts (kernel stack, user stack, floating
 * point registers) and its name. The threads of a partition are in its
 * array of threads (pok_partition_arinc_t).
 */
typedef struct pok_thread {
    /**
     * The priority given at process creation.
     * 
     * Final after create_process().
     */
    uint8_t             base_priority;

    /**
     * Current priority (can be adjusted with SET_PRIORITY).
     *
     * Initialized to base_priority when process is started.
     */
    uint8_t             priority;

    /**
     * If process is periodic, this is (positive) process's period.
     * If process aperiodic, this is POK_TIME_INFINITY.
     * 
     * Final after create_process().
     */
    pok_time_t          period;

    /**
     * Deadline type (soft or hard).
     * 
     * As per ARINC-653, it's only used only by error handling process,
     * and the interpretation is up to programmer.
     */
    pok_deadline_e      deadline;

    /**
     * If process has time is limited, this is (positive) time capacity.
     * Otherwise this is POK_TIME_INFINITY.
     *
     * Final after create_process().
     */
    pok_time_t          time_capacity;

    /**
     * Deadline event (called DEADLINE_TIME in ARINC-653).
     *
     * When this time hits, HM event is generated (error handling),
     * and process becomes... TODO what it becomes?
     *
     * Empty list if the process (currently) has no deadline.
     */
    delayed_event_t thread_deadline_event;

    /** 
     * Any other event delayed for a time.
     * 
     * Empty list if the process currently has no delayed event.
     */
    delayed_event_t thread_delayed_event;

    /**
     * If @p{thread_delayed_event} is for a time of the clock CLOCK_REALTIME,
     * this time, in nanoseconds since the Epoch: the system time of the event
     * changes when a partition sets this clock. Infinite for a system time.
     */
    pok_time_t calendar_limit;

    /**
     * A bit for each port of the sockets whose next message ends the wait of
     * the thread (jet_socket_wait()). 0 if it doesn't wait for a message.
     */
    uint32_t socket_ports;

    /**
     * Whether the thread waits until a port of the sockets has room
     * (jet_socket_wait_room()).
     */
    pok_bool_t is_room_wanted;

    /** When process is started in INIT_* mode, it sets this field
     * to the delay.
     * 
     * TODO: This field can be combined(union) with @p{thread_delayed_event}.
     */
    pok_time_t delayed_time;

    /** 
     * Function, processing delayed event in @p{thread_deadline_event}.
     * 
     * Used only in conjunction with that field.
     */
    void (*thread_delayed_func)(struct pok_thread* t);

    /**
     * Element in the wait queue on some object.
     * 
     * Empty list if the process currently doesn't wait on object.
     */
    list_head_t       wait_elem;

    /**
     * If wait queue uses priority/FIFO order, this field stores
     * priority at the moment when thread has been added to the queue.
     * 
     * Used only in conjunction with @p{wait_elem}.
     */
    uint8_t wait_priority;

    /*
     * MISRA C:2025 Rule 19.2 deviation: the wait buffer holds the data of one
     * wait reason at a time; the union keeps the thread structure small.
     */
    union {
        const void* src;
        void* dest;
    } wait_buffer;
    /**<
     * If wait on queuing port, this is pointer to the message which
     * should be sent/received from it.
     * 
     * Used only in conjunction with @p{wait_elem}. The message to send is
     * src, the buffer of the message to receive is dest.
     */

    /**
     * If wait on port, this is length of the message.
     * This is OUT parameter for receive port and IN - for send port.
     * 
     * Used only in conjunction with @p{wait_elem}.
     */
    size_t wait_len;

    /**
     * If wait on something, here will be stored result of this wait.
     */
    int32_t wait_result;

    /**
     * Next activation for periodic process (called "release point" in ARINC-653).
     *
     * It's calculated when:
     *  - START/DELAYED_START is called in NORMAL mode
     *  - SET_PARTITION_MODE is called, and START/DELAYED start was
     *    already called before
     *  - TIMED_WAIT (pok_sched_end_period) is called
     * 
     * This also implies that for currently active periodic process,
     * next_activation actually refers to time of _current_ activation.
     *
     * Is not defined for aperiodic processes,
     * and when process is not yet started (or not in normal mode).
     */
    pok_time_t          next_activation;

    /**
     * How long the thread has run since its creation, in nanoseconds: until the
     * last switch from it to another one, if it is the current one.
     */
    pok_time_t          cpu_time;

    /**
     * Whether the thread has time slices (SCHED_RR of POSIX): at the end of
     * each one, it goes behind the other ready threads of its priority.
     */
    pok_bool_t          is_round_robin;

    /**
     * The processor time (cpu_time) at which its present time slice ends.
     *
     * Used only in conjunction with is_round_robin.
     */
    pok_time_t          slice_end;

    /**
     * Process state.
     */
    pok_state_e         state;

    /**
     * The flag is set if process is suspended.
     *
     * It cannot be implemented as a separate state because
     * process can be suspended in any state, and it must return
     * to that state when it's resumed.
     *
     * If suspension was implemented with states, it would require
     * something like "state stack", which would be overkill.
     */
    pok_bool_t          suspended;

    /**
     * If preempted process entering the msection, it is a pointer to it.
     * 
     * Otherwise NULL.
     * 
     * When process continues to execute, it enters msection automatically.
     * 
     * This field is also set when the process waits via 'msection_wait()'.
     */
    msection_t* JET_KUSER msection_entering;

    struct {
        /* 
         * First element in the list, which needs to donate execution time
         * to us for being able to do any progress.
         * 
         * Invariant (if not NULL):
         *   t->relations_stop.first_donator->donate_target == t
         * 
         * NULL if no one STOP()'s us.
         */
        struct pok_thread* first_donator;
        /* 
         * Next element in the list, which needs to donate execution time
         * to the same '.donate_target' as we have.
         * 
         * Has a sence only if '.donate_target' is not NULL.
         * 
         * Invariant(if not NULL):
         *   t->relations_stop.donate_target ==
         *   t->relations_stop.next_donator->relations_stop.donate_target
         * 
         * NULL if there is no other threads.
         */
        struct pok_thread* next_donator;
        /* 
         * Target for our donation.
         * 
         * Whenever this field is cleared for part->thread_selected,
         * pok_sched_local_invalidate() should be called.
         * 
         * NULL if we need no one to terminate.
         */
        struct pok_thread* donate_target;
    } relations_stop;
    /**<
     * Relations between callers and targets of STOP() function.
     * 
     * Relation is initiated when the target of STOP() function needs to
     * execute code (until it leaves the last msection) before terminating.
     * 
     * Such execution may be performed on *donating* basis:
     * thread, which needs some other one to terminate, donates its time for
     * other thread.
     * 
     * 
     * General form of such relation is a list of threads (STOP() *callers*),
     * each of them may continue to work, when a single thread
     * (STOP() *target*) is stopped.
     * 
     * If any thread in the list is a target for some STOP() call, then
     * caller of that function should be *after* given thread in the list.
     * 
     * Such list organization is possible, because:
     * 1. After being STOP() *target*, thread cannot call STOP().
     *     (calling STOP() within msection is prohibited).
     *
     * Its fields: first_donator, the first thread in the list, which needs
     * to donate its time to this one (NULL if no thread STOP()s this one);
     * next_donator, the next thread in the list, which donates to the same
     * donate_target (NULL if there is none); donate_target, the thread this
     * one donates its time to (NULL if it needs no thread to terminate).
     */

    /**
     * Process entry point.
     * 
     * Final after create_process().
     */
    void* JET_USER        entry;

    /**
     * Kernel stack address.
     *
     * It's used to implement context switch.
     *
     * It's initially set in pok_thread_create,
     * and updated by pok_context_switch.
     *
     */
    jet_context_t*	        sp;

    /**
     * Initial value of kernel stack (when it was allocated).
     *
     * Used for restarting thread.
     * 
     * Final after thread's initialization.
     */
    jet_stack_t         initial_sp;

    /**
     * Pointer to area for save floating point registers for given thread.
     * It is allocated at partition's initialization.
     */

    jet_fp_store_t*    fp_store;

    /**
     * ???
     *
     * Apparently, it's initial virtual address of user stack.
     *
     * It's supposed to be used when thread is restarted (I think).
     * 
     * Final after create_process().
     */
    jet_ustack_t        init_stack_addr;

    /**
     * Size of the user space stack.
     */
    uint32_t            user_stack_size;

    /**
     * The lowest address of the user space stack, if the partition gives the
     * memory for it, or NULL.
     */
    void* JET_USER        user_stack_addr;

    /**
     *  Linkage in the @p eligible_threads in partition.
     * 
     * If the process is not eligible, then empty list.
     */
    list_head_t       eligible_elem;

#ifdef POK_NEEDS_ERROR_HANDLING
    list_head_t       error_elem;       /**< Linkage for partition's
                                              * @p{.error_list}. */
    /** The sources of the errors signalled for the thread. */
    pok_thread_error_bits_t error_bits;
#endif

    /** Whether the thread is in an unrecoverable error state. */
    pok_bool_t is_unrecoverable;

#ifdef POK_NEEDS_GDB
    /**
     * Interrupt context where all user space registers have been saved.
     * 
     * If user space has never been called yet, this is 0.
     */
    interrupt_frame* entry_sp_user;
#endif /* POK_NEEDS_GDB */
    /**
     * Name of the process. Nothing writes to the last byte, which stays 0: a
     * name of MAX_NAME_LENGTH characters comes from the partition without a 0.
     *
     * Empty ("") name means that process is not created.
     */
    char                name[MAX_NAME_LENGTH + 1];
} pok_thread_t;

/**
 * @typename pok_thread_wq_t
 *
 * @description
 * Queue of threads, waited for specific event.
 * 
 * All methods for the queue should be called with local preemption
 * disabled.
 */
typedef struct {
    /** Ordered list of wait threads (linkage it wait_elem). */
    list_head_t waits;
} pok_thread_wq_t;

/* Initialize wait queue with empty list of threads. */
/** @prototypes */
void pok_thread_wq_init(pok_thread_wq_t* wq);

/*
 * Add thread into the queue with FIFO order.
 */
void pok_thread_wq_add(pok_thread_wq_t* wq, pok_thread_t* t);

/*
 * Add thread into the queue with priority/FIFO order.
 */
void pok_thread_wq_add_prio(pok_thread_wq_t* wq, pok_thread_t* t);
/** @endprototypes */

/*
 * Adds a thread to a wait queue in the queue's discipline: FIFO order or
 * priority order.
 */
static inline void pok_thread_wq_add_common(pok_thread_wq_t* wq,
    pok_thread_t* t, pok_queuing_discipline_e discipline)
{
    if(discipline == POK_QUEUING_DISCIPLINE_FIFO) {
        pok_thread_wq_add(wq, t);
    } else {
        pok_thread_wq_add_prio(wq, t);
    }
}

/*
 * Remove thread from wait queue, if it was.
 */
/** @prototypes */
void pok_thread_wq_remove(pok_thread_t* t);

/*
 * Wake up thread in the queue.
 * 
 * Thread will be removed from the queue.
 * 
 * Return thread awoken or NULL is queue is empty.
 */
pok_thread_t* pok_thread_wq_wake_up(pok_thread_wq_t* wq);


/*
 * Return number of threads in the wait queue.
 * 
 * NOTE: complexity is linear.
 */
int32_t pok_thread_wq_get_nwaits(pok_thread_wq_t* wq);


/*
 * Return TRUE if wait queue is empty.
 * 
 * Return FALSE is not empty.
 * 
 * NOTE: complexity is constant.
 */
pok_bool_t pok_thread_wq_is_empty(pok_thread_wq_t* wq);
/** @endprototypes */

/*
 * Tells whether a thread is periodic (its period is finite).
 */
static inline
pok_bool_t pok_thread_is_periodic(const pok_thread_t *thread)
{
    return !pok_time_is_infinity(thread->period);
}

/*
 * Tells whether a thread can run: runnable and not suspended.
 */
static inline
pok_bool_t pok_thread_is_runnable(const pok_thread_t *thread)
{
    return (thread->state == POK_STATE_RUNNABLE) && !thread->suspended;
}


/*
 * Create a thread inside a partition
 * Return EOK if no error.
 * Return EAGAIN if the partition has as many processes as its configuration
 * gives: the place of its error handler isn't for them.
 */
/** @prototypes */
int32_t pok_thread_create (const char* JET_USER name,
    void* JET_USER entry,
    const pok_thread_attr_t* JET_USER attr,
    pok_thread_id_t* JET_USER thread_id);

int32_t pok_thread_start(pok_thread_id_t id);
int32_t pok_thread_suspend(const pok_time_t* timeout);
int32_t pok_thread_suspend_target(pok_thread_id_t id);
int32_t pok_thread_yield (void);
int32_t pok_thread_stop(void);
int32_t pok_thread_stop_target(pok_thread_id_t id);
int32_t pok_thread_delayed_start (pok_thread_id_t id,
                                    const pok_time_t* JET_USER delay_time);
int32_t pok_thread_get_id_self(pok_thread_id_t* JET_USER thread_id);
int32_t pok_thread_get_id(const char* JET_USER name,
                            pok_thread_id_t* JET_USER thread_id);

int32_t pok_thread_get_status(pok_thread_id_t id,
    char* JET_USER name,
    void** JET_USER entry,
    pok_thread_status_t* JET_USER status);

int32_t pok_thread_set_priority(pok_thread_id_t id, uint32_t priority);

/* For pthread_setschedparam() and pthread_setschedprio() of POSIX. */
int32_t jet_thread_set_schedparam(pok_thread_id_t id, uint32_t priority,
    uint32_t is_round_robin);
int32_t jet_thread_set_schedprio(pok_thread_id_t id, uint32_t priority,
    uint32_t is_round_robin);

int32_t pok_thread_resume(pok_thread_id_t id);

/*
 * The processor time of a process of the current partition, in nanoseconds. Has
 * to be called with preemption disabled.
 */
int32_t jet_thread_cpu_time(pok_thread_id_t id, pok_time_t* cpu_time);
/** @endprototypes */

#ifdef POK_NEEDS_THREAD_SLEEP
/** @prototypes */
int32_t pok_thread_sleep(const pok_time_t* JET_USER duration);
/** @endprototypes */
#endif

#ifdef POK_NEEDS_THREAD_SLEEP_UNTIL
/** @prototypes */
int32_t pok_thread_sleep_until(const pok_time_t* JET_USER time);
/** @endprototypes */
#endif

/* Find thread by its name. GET_PROCESS_ID in ARINC. */
/** @prototypes */
int32_t pok_thread_find(const char* JET_USER name, pok_thread_id_t* id);

int32_t pok_sched_end_period(void);
int32_t pok_sched_replenish(const pok_time_t* JET_USER budget);

int32_t pok_sched_get_current(pok_thread_id_t* JET_USER thread_id);

/* Syscalls for the msections (see <uapi/msection.h>). */
int32_t jet_msection_enter_helper(msection_t* JET_USER section);
int32_t jet_msection_wait(msection_t* JET_USER section,
    const pok_time_t* JET_USER timeout);
int32_t jet_msection_wait_until(msection_t* JET_USER section, clockid_t clk_id,
    const pok_time_t* JET_USER limit);
int32_t jet_socket_wait(msection_t* JET_USER section, uint32_t ports,
    const pok_time_t* JET_USER limit);
int32_t jet_socket_wait_room(msection_t* JET_USER section,
    const jet_socket_route_t* JET_USER route, size_t size,
    const pok_time_t* JET_USER limit);
int32_t jet_msection_notify(msection_t* JET_USER section,
    pok_thread_id_t thread_id);
int32_t jet_msection_wq_notify(msection_t* JET_USER section,
    msection_wq_t* JET_USER wq,
    pok_bool_t is_all);
int32_t jet_msection_wq_size(msection_t* JET_USER section,
    msection_wq_t* JET_USER wq,
    size_t* JET_USER size);
/** @endprototypes */

#endif /* POK_THREAD_H */
