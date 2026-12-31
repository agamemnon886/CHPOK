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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; U suffixes for unsigned constants;
 * deviations are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct jet_kernel_shared_data is
 * the typedef jet_kernel_shared_t, struct jet_thread_shared_data is the
 * typedef jet_thread_shared_data_t; msection_t is used by its typedef name;
 * Doxygen comments for the file, its types and its macros.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_partition_mode_e (was pok_partition_mode_t); the Doxygen comment of the
 * file is removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: jet_thread_shared_data_t has
 * errno_value, the errno of the thread for libpok's C library, in what was
 * padding after msection_count (the structure keeps its size).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: JET_KERNEL_SHARED_SIZE: the area
 * has 8192 bytes. It had 4096, enough for 82 processes: with more of them, the
 * kernel wrote into the code of the partition.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: how a thread takes a signal:
 * signals_on, signal_request and signal_raised of a thread (they fill what was
 * padding), signal_entry and signal_faults of the partition.
 */

#ifndef JET_UAPI_KERNEL_SHARED_DATA_H
#define JET_UAPI_KERNEL_SHARED_DATA_H

#include <types.h>
#include <uapi/partition_arinc_types.h>
#include <uapi/msection.h>

/**
 * @macroname JET_KERNEL_SHARED_SIZE
 *
 * @description
 * The size of the area at the start of the memory of a partition that the
 * kernel shares with it, in bytes. A @p{jet_kernel_shared_t} lies in it, with
 * one element for each thread. There is room for the 128 processes that a
 * partition may have (@p{SYSTEM_LIMIT_NUMBER_OF_PROCESSES}), its main process
 * and its error handler: they need less than two pages, and one page isn't
 * enough. The deployment.c of the kernel checks it for each partition when the
 * kernel is built.
 *
 * The code of the partition begins behind this area: partition.lds of the board
 * has the same number, and the kernel doesn't load an image that begins in it.
 */
#define JET_KERNEL_SHARED_SIZE 8192U

/**
 * @typename jet_thread_shared_data_t
 *
 * @description
 * Data about the thread, shared between kernel and user spaces.
 */
typedef struct {
    /**
     * Priority of the current thread.
     *
     * This value may be changed by the kernel at any time.
     */
    volatile uint8_t priority;

    /**
     * Count of currently entered msections.
     *
     * This value is controlled from user space and checked in kernel.
     *
     * DEV: Actually kernel needs only zero-or-not comparision.
     */
    uint16_t msection_count;
    /**
     * The value of errno of the thread for libc (the kernel doesn't use it):
     * the errno of the current thread is the errno_value of its element of the
     * array tshd. It fills what was padding after msection_count, so the
     * structure keeps its size.
     */
    int32_t errno_value;
    /**
     * If thread is currently entering msection, this is a pointer to it.
     *
     * If thread is switched with this field is set, switching back to the
     * thread automatically enters into the critical section.
     *
     * DEV: This field is needed only on single-CPU for omit CAS instruction on
     * section entering.
     */
    msection_t* volatile msection_entering;

    /**
     * User space may "signal" kernel by setting these flags.
     */
    volatile uint8_t thread_kernel_flags;

    /**
     * Whether the kernel may interrupt the thread for signals: not 0 if it
     * may. The kernel sets it to 0 when it creates the thread and when it
     * enters signal_entry, and to 1 when the thread comes back from there.
     */
    volatile uint8_t signals_on;

    /**
     * Not 0 if the thread is to be interrupted as soon as it may be. The
     * library sets it, also for another thread, and clears it.
     */
    volatile uint8_t signal_request;

    /**
     * The number of the signal that the thread sends to itself with abort(),
     * or 0. Used only by user space.
     */
    volatile uint8_t signal_raised;

    /**
     * Next and previous threads in the waitqueue protected by msection
     * ('msection_wq_t').
     *
     * When thread is removed from the queue, both fields should be set to
     * JET_THREAD_ID_NONE.
     *
     * NOTE: Using these fields only it is impossible to distinguish "single
     * element" case from "thread doesn't belong to waitqueue". One need to
     * check waitqueue itself for that.
     *
     * This is the next thread: JET_THREAD_ID_NONE for the last thread.
     */
    pok_thread_id_t wq_next;
    /** The previous thread in the waitqueue (see wq_next):
     * JET_THREAD_ID_NONE for the first thread. */
    pok_thread_id_t wq_prev;

    /*
     * MISRA C:2025 Rule 19.2 deviation: the buffer holds the data of one wait
     * reason at a time; its layout is shared with the kernel.
     */
    union
    {
        const void* src;
        void* dst;
    } wq_buffer;
    /**<
     * Pointer to source or destination buffers when implements waiting on ARINC
     * buffer/blackboard (src for a message to send, dst for one to receive).
     * Used only by user space.
     */
    /**
     * Length of copied message for ARINC purposes.
     *
     * This could be an input or output parameter.
     *
     * Used only by user space.
     */
    size_t wq_len;

    /**
     * Priority of the waited thread for ARINC purposes.
     *
     * Used only by user space.
     */
    volatile uint8_t wq_priority;

} jet_thread_shared_data_t;

/**
 * @macroname THREAD_KERNEL_FLAG_KILLED
 *
 * @description
 * Thread is killed. When last msection is leaved, jet_sched() should be called.
 */
#define THREAD_KERNEL_FLAG_KILLED 1U

/**
 * @typename jet_kernel_shared_t
 *
 * @description
 * Instance of this struct will be shared between kernel and user spaces.
 */
typedef struct {
    /**
     * Set by the kernel, read by the user.
     *
     * Race while reading is impossible, as changing mode invalidates all
     * running threads.
     */
    pok_partition_mode_e partition_mode;

    /**
     * Set by the kernel, read by the user.
     *
     * NOTE: Any thread has its id, even main and error. For ARINC requests, id
     * is filtered out.
     *
     * Each thread sees its own id, race is impossible.
     *
     * DEV: When porting to multicore, this should be stored in the register.
     */
    pok_thread_id_t current_thread_id;

    /**
     * Actually, accessed only by the user.
     *
     * Set once before partition's entry is executed. Read when need to check
     * process_id from ARINC.
     */
    pok_thread_id_t main_thread_id;

    /**
     * Set by the kernel when error thread is created. Until that, it is
     * JET_THREAD_ID_NONE.
     *
     * Read by the user when it needs to determine whether error thread
     * currently is executed or when need to check process_id from ARINC.
     *
     * Race is impossible, as the field is changed in INIT mode.
     */
    pok_thread_id_t error_thread_id;

    /**
     * Maximum number of threads.
     *
     * TODO: Does partition really need that info?
     */
    pok_thread_id_t max_n_threads;

    /**
     * Start of the heap.
     *
     * Set by the kernel in elf loader.
     *
     * Read by the user for his allocator.
     */
    char* heap_start;

    /**
     * End of the heap.
     *
     * Set by the kernel according to configuration.
     *
     * Read by the user for his allocator.
     */
    char* heap_end;

    /**
     * Where the kernel enters the library in a thread that it interrupts for a
     * signal: the address of a function. The user sets it before the first
     * signal.
     */
    uintptr_t signal_entry;

    /**
     * For which mistakes of a thread the kernel enters the library instead of
     * calling the health monitor: a bit for each jet_signal_cause_e, whose
     * number is its value. Set by the user.
     */
    volatile uint32_t signal_faults;

    /*
     * Open-bounds array of thread shared data.
     *
     * MISRA C:2025 Rule 18.7 deviation: the number of threads is set by the
     * configuration of each partition; the shared area has room for the
     * largest number (JET_KERNEL_SHARED_SIZE), and the user indexes it with
     * thread IDs below max_n_threads.
     */
    /**
     * Open-bounds array of thread shared data: one for each thread, indexed by
     * thread ID (max_n_threads elements).
     */
    jet_thread_shared_data_t tshd[];
} jet_kernel_shared_t;

#endif /* JET_UAPI_KERNEL_SHARED_DATA_H */
