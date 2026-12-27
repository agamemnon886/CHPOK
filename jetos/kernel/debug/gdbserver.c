/*
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: ported to x86_64 and
 * rewritten to follow the GDB remote protocol: 64-bit clean parsing of
 * numbers and thread ids; registers, breakpoints, single-stepping and
 * hardware breakpoints and watchpoints through the architecture interface
 * (<asp/gdb.h>); memory is accessed only through ja_addr_to_gdb*();
 * correct replies to qSupported (with PacketSize), vAttach, Hg, D and
 * vKill; a stop reply is sent only when GDB waits for one; breakpoints
 * survive reloading of partitions; the system time stops while GDB holds
 * the system; Ctrl-C which comes while the system is stopped (e.g. during a
 * step) stops it again when GDB resumes it; memory reads and writes don't
 * see the inserted breakpoints; the registers of threads switched off in
 * the kernel aren't written. The PowerPC and i386 code is removed.
 * MISRA C:2025.
 *
 * Modified by Kirill Brazhnikov, 2026-11-05: arm64 too; a stop in the
 * kernel's code while a user partition runs is reported for the GDB
 * partition's thread, so that GDB finds the kernel's breakpoints and
 * watchpoints, and a step of the kernel's code ends in the thread which
 * has stepped; Z0 refuses an unaligned address.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: interrupt_frame, ja_gdb_hw_type_t, jet_fp_store_t,
 * jet_gdb_stop_reason_t, pok_part_sched_ops_t; the macros and the types are
 * moved to kernel/include/gdb.h; the structures are the typedefs gdb_thread_t,
 * gdb_thread_ref_t, gdb_sw_breakpoint_t and gdb_search_t; GDB_CHAR_INTERRUPT is
 * in gdb.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * ja_gdb_hw_type_e (was ja_gdb_hw_type_t), jet_gdb_stop_reason_e (was
 * jet_gdb_stop_reason_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/libc/gdbserver.c (kernel/libc is split up: the GDB server, the
 * monitor and readline are in kernel/debug).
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
 * conditional operator; the first process of the user partitions and the
 * largest memory block of a packet are named by macros of gdb.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the server doesn't write into the
 * code of a partition while it is being loaded (jet_gdb_space_loading()). If
 * GDB set or removed a breakpoint at that time, the instruction under it got
 * lost.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: gdb_stop() writes the output
 * buffer of the main console, so that it shows all text up to the stop.
 */

/**
 * @file
 * The kernel's GDB server: the GDB remote serial protocol on the debug
 * console (packets, threads of the partitions, registers, memory,
 * software and hardware breakpoints, watchpoints and single steps).
 */
#include <config.h>

#ifdef POK_NEEDS_GDB

/****************************************************************************

        THIS SOFTWARE IS NOT COPYRIGHTED

   HP offers the following for use in the public domain.  HP makes no
   warranty with regard to the software or it's performance and the
   user accepts the software "AS IS" with all faults.

   HP DISCLAIMS ANY WARRANTIES, EXPRESS OR IMPLIED, WITH REGARD
   TO THIS SOFTWARE INCLUDING BUT NOT LIMITED TO THE WARRANTIES
   OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.

****************************************************************************/

/****************************************************************************
 *  Header: remcom.c,v 1.34 91/03/09 12:29:49 glenne Exp $
 *
 *  Module name: remcom.c $
 *  Revision: 1.34 $
 *  Date: 91/03/09 12:29:49 $
 *  Contributor:     Lake Stevens Instrument Division$
 *
 *  Description:     low level support for gdb debugger. $
 *
 *  Considerations:  only works on target hardware $
 *
 *  Written by:      Glenn Engel $
 *  ModuleState:     Experimental $
 *
 *  NOTES:           See Below $
 *
 *  Modified for 386 by Jim Kingdon, Cygnus Support.
 *
 ****************************************************************************
 *
 * GDB server of JetOS.
 *
 * GDB talks to it over the second serial port, in extended-remote mode.
 * The server is entered from the architecture code (jet_gdb_trap()) with
 * interrupts disabled, so the whole system stops while GDB holds it
 * (all-stop mode). The ways in:
 *
 *  - the GDB partition (a time slot of type GDB, see gdb.c) sees data
 *    from GDB: a connection, or Ctrl-C while the system runs;
 *  - POK_NEEDS_WAIT_FOR_GDB: the kernel waits for GDB at boot;
 *  - a breakpoint, a single step, a hardware breakpoint or watchpoint.
 *
 * Supported packets: ?, !, qSupported, qC, qfThreadInfo, qsThreadInfo,
 * qThreadExtraInfo, qAttached, qSymbol, H, T, g, G, m, M, Z0-Z4, z0-z4,
 * c, C, s, S, vAttach, vKill, D, k. Other packets get the empty reply
 * ("not supported"); GDB falls back to the packets above.
 *
 * All commands and responses are sent with a packet which includes a
 * checksum.  A packet consists of
 *
 * $<packet info>#<checksum>.
 *
 * where
 * <packet info> :: <characters representing the command or response>
 * <checksum>    :: < two hex digits computed as modulo 256 sum of <packetinfo>>
 *
 * When a packet is received, it is first acknowledged with either '+' or '-'.
 * '+' indicates a successful transfer.  '-' indicates a failed transfer.
 *
 * Example:
 *
 * Host:                  Reply:
 * $m0,10#2a               +$00010203040506070809101112131415#42
 *
 ****************************************************************************/

#include <libc.h>
#include <cons.h>
#include <gdb.h>
#include <asp/time.h>
#include <asp/uaccess.h>
#include <core/debug.h>
#include <core/partition.h>
#include <core/sched.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the kernel addresses of
 * the memory GDB reads and writes (ja_addr_to_gdb*()), the data given to
 * the print callback and the thread data of a partition are pointers to
 * void, converted to the type of the data.
 */

/***********************************************************************
 *
 * Threading model of the POK.
 *
 * For each kernel-only partition with (relative) index K there is thread
 * 1.(K+1)
 *
 * For each partition with access to user space (space_id is not 0)
 * with (relative) index U there is inferior
 * (U+2). For each thread with index T within such partition there is
 * GDB thread (U+2).(T+1)
 *
 * In the GDB protocol, these are process (pid) 1 for the kernel-only
 * partitions and process U+2 for user partition U, so thread ids are
 * p1.(K+1) and p(U+2).(T+1). GDB lists the threads of the processes it
 * has attached to (vAttach); process 1 is attached on connection.
 */

static const char gdb_hex_chars[] = "0123456789abcdef";

/* Received packet; gdb_in_pos is the next character to parse. */
static char gdb_in[GDB_PACKET_SIZE + 1U];
static size_t gdb_in_len;
static size_t gdb_in_pos;

/* Reply being built. */
static char gdb_out[GDB_PACKET_SIZE + 1U];
static size_t gdb_out_len;

/* Character read ahead, which gdb_get_char() returns first (or -1). */
static int32_t gdb_pushback = -1;
/* Character which has made the GDB partition enter (or -1). */
static int32_t gdb_request_char = -1;

/* Whether the server is talking to GDB (inside gdb_stop()). */
static pok_bool_t gdb_in_server = FALSE;
/* Whether GDB is connected. */
static pok_bool_t gdb_session = FALSE;
/* Whether GDB waits for a stop reply (it has resumed the system). */
static pok_bool_t gdb_stop_reply_pending = FALSE;
/*
 * Whether Ctrl-C has come while the system was stopped (GDB sends it
 * when it waits for a stop, e.g. during a step): the system stops again
 * as soon as GDB resumes it, as gdbserver does.
 */
static pok_bool_t gdb_interrupt_pending = FALSE;
/* Processes GDB is attached to. */
static pok_bool_t gdb_attached[GDB_PID_MAX + 1U];
/* Stop reasons GDB understands (qSupported). */
static pok_bool_t gdb_swbreak_feature = FALSE;
static pok_bool_t gdb_hwbreak_feature = FALSE;

/* The stop: registers and thread which has stopped, and why. */
static interrupt_frame* gdb_stop_ctx;
static gdb_thread_t gdb_current;
static uint32_t gdb_stop_signal;
static jet_gdb_stop_reason_e gdb_stop_reason;
static uintptr_t gdb_stop_addr;
/* Thread for registers, memory and breakpoints (Hg). */
static gdb_thread_t gdb_selected;
/* Whether GDB has written registers (FP ones must be reloaded). */
static pok_bool_t gdb_registers_changed;

/*
 * Single step: the thread which steps. If the system stops for another
 * reason first, the step is cancelled: its trap is ignored when it comes.
 */
static pok_bool_t gdb_step_pending = FALSE;
static pok_bool_t gdb_step_cancelled = FALSE;
static gdb_thread_t gdb_step_thread;

/* Next thread for qsThreadInfo (pid 0: no more). */
static uint32_t gdb_list_pid;
static uint32_t gdb_list_tid;

static gdb_sw_breakpoint_t gdb_sw_breakpoints[GDB_SW_BREAKPOINTS];

/*
 * Whether an image is being loaded into a memory space. A load can take longer
 * than a time slot, so GDB can stop the system in the middle of it. Until the
 * end of the load, the breakpoints of the space are only in the table above:
 * the code under a breakpoint can't be saved before it is there.
 */
static pok_bool_t gdb_space_loading[GDB_SPACES];

/***********************************************************************
 * Partitions and threads.
 */

/* State of a search of partitions with for_each_partition(). */
static gdb_search_t gdb_search;

/**
 * @funcname gdb_partition_is_kernel
 *
 * @description
 * Tells whether a partition is kernel-only (no memory space).
 *
 * @params
 * @table
 * @row{part, const pok_partition_t *, [in] The partition.}
 * @endtable
 *
 * @return TRUE for a kernel-only partition.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_01}: If a partition is a
 *   kernel-only partition, one without a memory space,
 *   @p gdb_partition_is_kernel() shall return true.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_02}: If a partition has a
 *   memory space, @p gdb_partition_is_kernel() shall return false.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_01}: If @p space_id of
 *   @p part is 0, @p gdb_partition_is_kernel() shall return true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_02}: If @p space_id of
 *   @p part is not 0, @p gdb_partition_is_kernel() shall return false.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_02}
 *
 * @design
 * 1. Return @p{part->space_id == 0U}.
 *    @llrref{LLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PARTITION_IS_KERNEL_02}
 *
 * @calls
 * None.
 */
static pok_bool_t gdb_partition_is_kernel(const pok_partition_t* part)
{
    return part->space_id == 0U;
}

/**
 * @funcname gdb_search_cb
 *
 * @description
 * The callback of the partition search: counts the partitions of the kind
 * looked for, and notes the one at the index and the index of the one wanted.
 *
 * @params
 * @table
 * @row{part, pok_partition_t *, [in] A partition.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_search, gdb_search_t, The partition search of the GDB server (what
 *   is looked for, what was found)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SEARCH_CB_01}: @p gdb_search_cb() shall count the
 *   partitions of the kind searched for, and note the one at the index wanted
 *   and the index of the partition wanted.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SEARCH_CB_01,
 *     LLRQ_GDBSERVER_GDB_SEARCH_CB_02, LLRQ_GDBSERVER_GDB_SEARCH_CB_03,
 *     LLRQ_GDBSERVER_GDB_SEARCH_CB_04}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SEARCH_CB_01}: If the result of
 *   @p gdb_partition_is_kernel() for @p part is equal to
 *   @p gdb_search.is_kernel, @p gdb_search_cb() shall increment
 *   @p gdb_search.count.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SEARCH_CB_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_SEARCH_CB_02}: For such a partition, if and only
 *   if @p gdb_search.count before the increment is @p gdb_search.index,
 *   @p gdb_search_cb() shall set @p gdb_search.found to @p part.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SEARCH_CB_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_SEARCH_CB_03}: For such a partition, if and only
 *   if @p part is @p gdb_search.wanted, @p gdb_search_cb() shall set
 *   @p gdb_search.found_index to @p gdb_search.count before the increment.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SEARCH_CB_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_SEARCH_CB_04}: If the result of
 *   @p gdb_partition_is_kernel() for @p part is not equal to
 *   @p gdb_search.is_kernel, @p gdb_search_cb() shall leave @p gdb_search as it
 *   is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SEARCH_CB_01}
 *
 * @design
 * 1. If @p{gdb_partition_is_kernel(part)} is equal to @p{gdb_search.is_kernel}:
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_CB_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_CB_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_CB_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_CB_04}
 *    1. If @p gdb_search.count is equal to @p{gdb_search.index}:
 *       @llrref{LLRQ_GDBSERVER_GDB_SEARCH_CB_02}
 *       1. Set @p gdb_search.found to @p part.
 *    2. If @p part is equal to @p{gdb_search.wanted}:
 *       @llrref{LLRQ_GDBSERVER_GDB_SEARCH_CB_03}
 *       1. Set @p gdb_search.found_index to @p gdb_search.count.
 *    3. Increment @p gdb_search.count. @llrref{LLRQ_GDBSERVER_GDB_SEARCH_CB_01}
 *
 * @calls
 * - gdb_partition_is_kernel()
 */
static void gdb_search_cb(pok_partition_t* part)
{
    if (gdb_partition_is_kernel(part) == gdb_search.is_kernel)
    {
        if (gdb_search.count == gdb_search.index) {
            gdb_search.found = part;
        }
        if (part == gdb_search.wanted) {
            gdb_search.found_index = gdb_search.count;
        }
        gdb_search.count++;
    }
}

/**
 * @funcname gdb_search_run
 *
 * @description
 * Searches the partitions of one kind (kernel-only or user) for an index or for
 * a partition.
 *
 * @params
 * @table
 * @row{is_kernel, pok_bool_t, [in] The kind.}
 * @row{index, uint32_t, [in] The index looked for (GDB_NO_INDEX: none).}
 * @row{wanted, const pok_partition_t *, [in] The partition looked for, or
 *   NULL.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_search, gdb_search_t, The partition search of the GDB server (what
 *   is looked for, what was found)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SEARCH_RUN_01}: @p gdb_search_run() shall search
 *   the partitions of one kind, kernel-only or user, in their order, for an
 *   index or for a partition.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SEARCH_RUN_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SEARCH_RUN_01}: @p gdb_search_run() shall set, in
 *   @p gdb_search, @p is_kernel, @p index and @p wanted to the arguments of the
 *   same names, @p count to 0, @p found to NULL and @p found_index to
 *   @p{GDB_NO_INDEX}, and then call @p for_each_partition() once with
 *   @p{gdb_search_cb}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SEARCH_RUN_01}
 *
 * @design
 * 1. Set @p gdb_search.is_kernel to @p is_kernel.
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_RUN_01}
 * 2. Set @p gdb_search.index to @p index.
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_RUN_01}
 * 3. Set @p gdb_search.wanted to @p wanted.
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_RUN_01}
 * 4. Set @p gdb_search.count to @p{0U}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_RUN_01}
 * 5. Set @p gdb_search.found to @p NULL.
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_RUN_01}
 * 6. Set @p gdb_search.found_index to @p{GDB_NO_INDEX}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_RUN_01}
 * 7. Call @p for_each_partition() with the address of @p{gdb_search_cb}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SEARCH_RUN_01}
 *
 * @calls
 * - for_each_partition()
 */
static void gdb_search_run(pok_bool_t is_kernel, uint32_t index,
    const pok_partition_t* wanted)
{
    gdb_search.is_kernel = is_kernel;
    gdb_search.index = index;
    gdb_search.wanted = wanted;
    gdb_search.count = 0U;
    gdb_search.found = NULL;
    gdb_search.found_index = GDB_NO_INDEX;

    for_each_partition(&gdb_search_cb);
}

/**
 * @funcname gdb_partition_at
 *
 * @description
 * Returns the partition of a kind at an index.
 *
 * @params
 * @table
 * @row{is_kernel, pok_bool_t, [in] The kind.}
 * @row{index, uint32_t, [in] The index.}
 * @endtable
 *
 * @return The partition, or NULL.
 *
 * @globals
 * @table
 * @row{gdb_search, gdb_search_t, The partition search of the GDB server (what
 *   is looked for, what was found)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PARTITION_AT_01}: If there is a partition of the
 *   kind given at the index given among the partitions of that kind,
 *   @p gdb_partition_at() shall return it.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PARTITION_AT_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PARTITION_AT_02}: If there is no partition of the
 *   kind given at the index given, @p gdb_partition_at() shall return @p NULL.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PARTITION_AT_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PARTITION_AT_01}: @p gdb_partition_at() shall
 *   call @p gdb_search_run() once with @p is_kernel, @p index and NULL, and
 *   return @p gdb_search.found.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PARTITION_AT_01,
 *     HLRQ_GDBSERVER_GDB_PARTITION_AT_02}
 *
 * @design
 * 1. Call @p gdb_search_run() with the arguments @p is_kernel, @p index and
 *    @p NULL. @llrref{LLRQ_GDBSERVER_GDB_PARTITION_AT_01}
 * 2. Return @p gdb_search.found. @llrref{LLRQ_GDBSERVER_GDB_PARTITION_AT_01}
 *
 * @calls
 * - gdb_search_run()
 */
static pok_partition_t* gdb_partition_at(pok_bool_t is_kernel,
    uint32_t index)
{
    gdb_search_run(is_kernel, index, NULL);
    return gdb_search.found;
}

/**
 * @funcname gdb_partition_count
 *
 * @description
 * Returns the number of partitions of a kind.
 *
 * @params
 * @table
 * @row{is_kernel, pok_bool_t, [in] The kind.}
 * @endtable
 *
 * @return The number.
 *
 * @globals
 * @table
 * @row{gdb_search, gdb_search_t, The partition search of the GDB server (what
 *   is looked for, what was found)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PARTITION_COUNT_01}: @p gdb_partition_count()
 *   shall give the number of partitions of a kind.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PARTITION_COUNT_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PARTITION_COUNT_01}: @p gdb_partition_count()
 *   shall call @p gdb_search_run() once with @p is_kernel, @p{GDB_NO_INDEX} and
 *   NULL, and return @p gdb_search.count.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PARTITION_COUNT_01}
 *
 * @design
 * 1. Call @p gdb_search_run() with the arguments @p is_kernel, @p{GDB_NO_INDEX}
 *    and @p NULL. @llrref{LLRQ_GDBSERVER_GDB_PARTITION_COUNT_01}
 * 2. Return @p gdb_search.count. @llrref{LLRQ_GDBSERVER_GDB_PARTITION_COUNT_01}
 *
 * @calls
 * - gdb_search_run()
 */
static uint32_t gdb_partition_count(pok_bool_t is_kernel)
{
    gdb_search_run(is_kernel, GDB_NO_INDEX, NULL);
    return gdb_search.count;
}

/**
 * @funcname gdb_partition_index
 *
 * @description
 * Returns the index of a partition among the partitions of its kind.
 *
 * @params
 * @table
 * @row{part, const pok_partition_t *, [in] The partition.}
 * @endtable
 *
 * @return The index, or GDB_NO_INDEX.
 *
 * @globals
 * @table
 * @row{gdb_search, gdb_search_t, The partition search of the GDB server (what
 *   is looked for, what was found)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PARTITION_INDEX_01}: If a partition is among the
 *   partitions of its kind, @p gdb_partition_index() shall return its index
 *   among them.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PARTITION_INDEX_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PARTITION_INDEX_02}: If a partition is not among
 *   the partitions of its kind, @p gdb_partition_index() shall return
 *   @p{GDB_NO_INDEX}.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PARTITION_INDEX_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PARTITION_INDEX_01}: @p gdb_partition_index()
 *   shall call @p gdb_search_run() once with the result of
 *   @p gdb_partition_is_kernel() for @p part, @p{GDB_NO_INDEX} and @p part, and
 *   return @p gdb_search.found_index.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PARTITION_INDEX_01,
 *     HLRQ_GDBSERVER_GDB_PARTITION_INDEX_02}
 *
 * @design
 * 1. Call @p gdb_search_run() with the arguments
 *    @p{gdb_partition_is_kernel(part)}, @p{GDB_NO_INDEX} and @p part.
 *    @llrref{LLRQ_GDBSERVER_GDB_PARTITION_INDEX_01}
 * 2. Return @p gdb_search.found_index.
 *    @llrref{LLRQ_GDBSERVER_GDB_PARTITION_INDEX_01}
 *
 * @calls
 * - gdb_search_run()
 * - gdb_partition_is_kernel()
 */
static uint32_t gdb_partition_index(const pok_partition_t* part)
{
    gdb_search_run(gdb_partition_is_kernel(part), GDB_NO_INDEX, part);
    return gdb_search.found_index;
}

/**
 * @funcname gdb_partition_pid
 *
 * @description
 * Returns the GDB process of a partition: 1 for the kernel-only partitions
 * (threads of the kernel), 2 and up for the user partitions.
 *
 * @params
 * @table
 * @row{part, const pok_partition_t *, [in] The partition.}
 * @endtable
 *
 * @return The process ID.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{pid, uint32_t, The process ID}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PARTITION_PID_01}: If a partition is a
 *   kernel-only partition, @p gdb_partition_pid() shall return the debugger
 *   process @p{GDB_PID_KERNEL} (1).
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PARTITION_PID_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PARTITION_PID_02}: If a partition is a user
 *   partition, @p gdb_partition_pid() shall return 2 plus its index among the
 *   user partitions.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PARTITION_PID_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PARTITION_PID_01}: If
 *   @p gdb_partition_is_kernel() returns true for @p part,
 *   @p gdb_partition_pid() shall return @p{GDB_PID_KERNEL}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PARTITION_PID_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_PARTITION_PID_02}: If
 *   @p gdb_partition_is_kernel() returns false for @p part,
 *   @p gdb_partition_pid() shall return the result of @p gdb_partition_index()
 *   for @p part plus 2.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PARTITION_PID_02}
 *
 * @design
 * 1. Set @p pid to @p{GDB_PID_KERNEL}.
 *    @llrref{LLRQ_GDBSERVER_GDB_PARTITION_PID_01}
 * 2. If @p{gdb_partition_is_kernel(part)} is false:
 *    @llrref{LLRQ_GDBSERVER_GDB_PARTITION_PID_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PARTITION_PID_02}
 *    1. Set @p pid to @p{gdb_partition_index(part) + 2U}.
 *       @llrref{LLRQ_GDBSERVER_GDB_PARTITION_PID_02}
 * 3. Return @p pid. @llrref{LLRQ_GDBSERVER_GDB_PARTITION_PID_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PARTITION_PID_02}
 *
 * @calls
 * - gdb_partition_is_kernel()
 * - gdb_partition_index()
 */
static uint32_t gdb_partition_pid(const pok_partition_t* part)
{
    uint32_t pid = GDB_PID_KERNEL;

    if (!gdb_partition_is_kernel(part)) {
        pid = gdb_partition_index(part) + 2U;
    }

    return pid;
}

/**
 * @funcname gdb_process_partition
 *
 * @description
 * Returns the user partition of a GDB process (2 and up).
 *
 * @params
 * @table
 * @row{pid, uint32_t, [in] The process ID.}
 * @endtable
 *
 * @return The partition, or NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{part, pok_partition_t *, The partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_PARTITION_01}: If @p pid is from 2 to
 *   @p{GDB_PID_MAX} and there is a user partition at the index @p pid minus 2,
 *   @p gdb_process_partition() shall return that partition.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_PARTITION_02}: If @p pid is less than 2
 *   or greater than @p{GDB_PID_MAX}, or there is no user partition at the index
 *   @p pid minus 2, @p gdb_process_partition() shall return @p NULL.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_01,
 *     LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_01}: If @p pid is 2 or more and
 *   is not greater than @p{GDB_PID_MAX}, @p gdb_process_partition() shall
 *   return the result of @p gdb_partition_at() for @p{FALSE} and @p pid
 *   minus 2.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_PARTITION_01,
 *     HLRQ_GDBSERVER_GDB_PROCESS_PARTITION_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_02}: If @p pid is less than 2
 *   or is greater than @p{GDB_PID_MAX}, @p gdb_process_partition() shall return
 *   NULL without calling @p gdb_partition_at().
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_PARTITION_02}
 *
 * @design
 * 1. Set @p part to @p NULL. @llrref{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_02}
 * 2. If @p pid is greater than or equal to @p{2U} and @p pid is less than or
 *    equal to @p{GDB_PID_MAX}:
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_02}
 *    1. Call @p gdb_partition_at() with the arguments @p{FALSE} and
 *       @p{pid - 2U}, and store the result in @p part.
 *       @llrref{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_01}
 * 3. Return @p part. @llrref{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_PARTITION_02}
 *
 * @calls
 * - gdb_partition_at()
 */
static pok_partition_t* gdb_process_partition(uint32_t pid)
{
    pok_partition_t* part = NULL;

    if ((pid >= 2U) && (pid <= GDB_PID_MAX)) {
        part = gdb_partition_at(FALSE, pid - 2U);
    }

    return part;
}

/**
 * @funcname gdb_process_last
 *
 * @description
 * Returns the last GDB process ID (1 plus the number of user partitions).
 *
 * @return The last process ID.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_LAST_01}: @p gdb_process_last() shall
 *   give the last debugger process identifier: 1 plus the number of user
 *   partitions.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_LAST_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_LAST_01}: @p gdb_process_last() shall
 *   return the result of @p gdb_partition_count() for @p{FALSE} plus 1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_LAST_01}
 *
 * @design
 * 1. Return @p{gdb_partition_count(FALSE) + 1U}.
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_LAST_01}
 *
 * @calls
 * - gdb_partition_count()
 */
static uint32_t gdb_process_last(void)
{
    return gdb_partition_count(FALSE) + 1U;
}

/**
 * @funcname gdb_process_threads
 *
 * @description
 * Returns the number of threads of a GDB process: the kernel-only partitions
 * for process 1, the partition's threads otherwise.
 *
 * @params
 * @table
 * @row{pid, uint32_t, [in] The process ID.}
 * @endtable
 *
 * @return The number of threads (0 for no such process).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{n, uint32_t, The number}
 * @row{part, pok_partition_t *, The partition}
 * @row{threads, int32_t, The partition's number of threads}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_THREADS_01}: If the debugger process is
 *   process 1, @p gdb_process_threads() shall return the number of kernel-only
 *   partitions.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_THREADS_02}: If the debugger process is a
 *   partition that has threads, @p gdb_process_threads() shall return the
 *   number of its threads.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_02}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_THREADS_03}: If there is no such debugger
 *   process, or its partition has no thread, @p gdb_process_threads() shall
 *   return 0.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_01}: If @p pid is
 *   @p{GDB_PID_KERNEL}, @p gdb_process_threads() shall return the result of
 *   @p gdb_partition_count() for @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_THREADS_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_02}: If @p pid is not
 *   @p{GDB_PID_KERNEL}, @p gdb_process_partition() returns a partition for
 *   @p pid, and the function @p get_number_of_threads of its @p part_sched_ops
 *   returns a value greater than 0 for it, @p gdb_process_threads() shall
 *   return that value.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_THREADS_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_03}: If @p pid is not
 *   @p{GDB_PID_KERNEL}, and @p gdb_process_partition() returns NULL for @p pid
 *   or the function @p get_number_of_threads returns a value that is not
 *   greater than 0, @p gdb_process_threads() shall return 0.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_THREADS_03}
 *
 * @design
 * 1. Set @p n to @p{0U}. @llrref{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_03}
 * 2. If @p pid is equal to @p{GDB_PID_KERNEL}:
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_01}
 *    1. Call @p gdb_partition_count() with the argument @p{TRUE}, and store the
 *       result in @p n.
 * 3. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_03}
 *    1. Call @p gdb_process_partition() with the argument @p pid, and store the
 *       result in @p part.
 *    2. If @p part is not NULL:
 *       1. Call the function @p{part->part_sched_ops->get_number_of_threads}
 *          with the argument @p part, and store the result in @p threads.
 *       2. If @p threads is greater than @p 0:
 *          1. Set @p n to @p{(uint32_t)threads}.
 *             @llrref{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_02}
 * 4. Return @p n. @llrref{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_THREADS_03}
 *
 * @calls
 * - gdb_partition_count()
 * - gdb_process_partition()
 * - @p{part->part_sched_ops->get_number_of_threads()} (indirect)
 */
static uint32_t gdb_process_threads(uint32_t pid)
{
    uint32_t n = 0U;

    if (pid == GDB_PID_KERNEL)
    {
        n = gdb_partition_count(TRUE);
    }
    else
    {
        pok_partition_t* part = gdb_process_partition(pid);

        if (part != NULL)
        {
            int32_t threads =
                part->part_sched_ops->get_number_of_threads(part);

            if (threads > 0) {
                n = (uint32_t)threads;
            }
        }
    }

    return n;
}

/**
 * @funcname gdb_thread_index
 *
 * @description
 * Returns the index of a GDB thread in its partition (0 for a kernel thread).
 *
 * @params
 * @table
 * @row{t, const gdb_thread_t *, [in] The thread.}
 * @endtable
 *
 * @return The index.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{index, uint32_t, The index}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_INDEX_01}: If a debugger thread is a
 *   thread of the kernel, @p gdb_thread_index() shall return 0.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_INDEX_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_INDEX_02}: If a debugger thread is a
 *   thread of a user partition, @p gdb_thread_index() shall return its thread
 *   identifier minus 1, its index in the partition.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_INDEX_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_INDEX_01}: If @p pid of @p t is
 *   @p{GDB_PID_KERNEL}, @p gdb_thread_index() shall return 0.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_INDEX_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_INDEX_02}: If @p pid of @p t is not
 *   @p{GDB_PID_KERNEL}, @p gdb_thread_index() shall return @p tid of @p t
 *   minus 1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_INDEX_02}
 *
 * @design
 * 1. If @p{t->pid} is equal to @p{GDB_PID_KERNEL}:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_INDEX_01}
 *    1. Set @p index to @p{0U}.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_THREAD_INDEX_02}
 *    1. Set @p index to @p{t->tid - 1U}.
 * 3. Return @p{(int32_t)index}. @llrref{LLRQ_GDBSERVER_GDB_THREAD_INDEX_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_INDEX_02}
 *
 * @calls
 * None.
 */
static int32_t gdb_thread_index(const gdb_thread_t* t)
{
    uint32_t index;

    if (t->pid == GDB_PID_KERNEL) {
        // A kernel-only partition has a single thread.
        index = 0U;
    } else {
        index = t->tid - 1U;
    }

    return (int32_t)index;
}

/**
 * @funcname gdb_thread_find
 *
 * @description
 * Finds the GDB thread of a process and thread ID.
 *
 * @params
 * @table
 * @row{t, gdb_thread_t *, [out] Where the thread is stored.}
 * @row{pid, uint32_t, [in] The process ID.}
 * @row{tid, uint32_t, [in] The thread ID, from 1.}
 * @endtable
 *
 * @return TRUE if it exists.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{found, pok_bool_t, Whether it exists}
 * @row{index, int32_t, Its index in the partition}
 * @row{part, pok_partition_t *, Its partition}
 * @row{private, void *, The partition's data of the thread}
 * @row{thread_index, uint32_t, The thread ID minus 1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_FIND_01}: If @p tid names an existing
 *   thread of the debugger process @p pid, @p gdb_thread_find() shall store
 *   that thread at @p t and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_FIND_02,
 *     LLRQ_GDBSERVER_GDB_THREAD_FIND_03, LLRQ_GDBSERVER_GDB_THREAD_FIND_04}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_FIND_02}: If @p tid is 0 or greater than
 *   the number of threads of the process @p pid, or names no existing thread,
 *   @p gdb_thread_find() shall return @p{FALSE} without changing @p t.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_FIND_01,
 *     LLRQ_GDBSERVER_GDB_THREAD_FIND_02, LLRQ_GDBSERVER_GDB_THREAD_FIND_03,
 *     LLRQ_GDBSERVER_GDB_THREAD_FIND_05}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_FIND_01}: If @p tid is 0 or is greater
 *   than the result of @p gdb_process_threads() for @p pid,
 *   @p gdb_thread_find() shall return @p{FALSE} and leave the thread at @p t as
 *   it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_FIND_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_FIND_02}: If @p tid is not 0 and is not
 *   greater than the result of @p gdb_process_threads() for @p pid, and @p pid
 *   is @p{GDB_PID_KERNEL}, @p gdb_thread_find() shall take as the partition the
 *   result of @p gdb_partition_at() for @p{TRUE} and @p tid minus 1, and 0 as
 *   the index.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_FIND_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_FIND_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_FIND_03}: If @p tid is not 0 and is not
 *   greater than the result of @p gdb_process_threads() for @p pid, and @p pid
 *   is not @p{GDB_PID_KERNEL}, @p gdb_thread_find() shall take as the partition
 *   the result of @p gdb_process_partition() for @p pid, and @p tid minus 1 as
 *   the index.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_FIND_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_FIND_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_FIND_04}: If the partition taken is not
 *   NULL and the function @p get_thread_at_index of its @p part_sched_ops
 *   returns 0 for the partition, the index and the address of a private
 *   pointer, @p gdb_thread_find() shall set, at @p t, @p pid and @p tid to the
 *   arguments of the same names, @p part to the partition and @p part_private
 *   to the private pointer, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_FIND_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_FIND_05}: If the partition taken is NULL,
 *   or the function @p get_thread_at_index returns a value other than 0,
 *   @p gdb_thread_find() shall return @p{FALSE} and leave the thread at @p t as
 *   it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_FIND_02}
 *
 * @design
 * 1. Set @p found to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_05}
 * 2. Set @p part to @p NULL. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_03}
 * 3. Set @p index to @p 0. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_03}
 * 4. If @p tid is equal to @p{0U} or @p tid is greater than
 *    @p{gdb_process_threads(pid)}: @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_01}
 * 5. Otherwise, if @p pid is equal to @p{GDB_PID_KERNEL}:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_02}
 *    1. Call @p gdb_partition_at() with the arguments @p{TRUE} and
 *       @p{tid - 1U}, and store the result in @p part.
 * 6. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_03}
 *    1. Set @p thread_index to @p{tid - 1U}.
 *    2. Call @p gdb_process_partition() with the argument @p pid, and store the
 *       result in @p part.
 *    3. Set @p index to @p{(int32_t)thread_index}.
 * 7. If @p part is not NULL: @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_05}
 *    1. Set @p private to @p NULL.
 *    2. If @p{part->part_sched_ops->get_thread_at_index(part, index, &private)}
 *       is equal to @p 0:
 *       1. Set @p{t->pid} to @p pid. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_04}
 *       2. Set @p{t->tid} to @p tid. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_04}
 *       3. Set @p{t->part} to @p part.
 *          @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_04}
 *       4. Set @p{t->part_private} to @p private.
 *          @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_04}
 *       5. Set @p found to @p{TRUE}. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_04}
 * 8. Return @p found. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FIND_05}
 *
 * @calls
 * - gdb_process_threads()
 * - gdb_partition_at()
 * - gdb_process_partition()
 * - @p{part->part_sched_ops->get_thread_at_index()} (indirect)
 */
static pok_bool_t gdb_thread_find(gdb_thread_t* t, uint32_t pid,
    uint32_t tid)
{
    pok_bool_t found = FALSE;
    pok_partition_t* part = NULL;
    int32_t index = 0;

    if ((tid == 0U) || (tid > gdb_process_threads(pid)))
    {
        // No such thread.
    }
    else if (pid == GDB_PID_KERNEL)
    {
        part = gdb_partition_at(TRUE, tid - 1U);
    }
    else
    {
        uint32_t thread_index = tid - 1U;

        part = gdb_process_partition(pid);
        index = (int32_t)thread_index;
    }

    if (part != NULL)
    {
        void* private = NULL;

        if (part->part_sched_ops->get_thread_at_index(part, index,
            &private) == 0)
        {
            t->pid = pid;
            t->tid = tid;
            t->part = part;
            t->part_private = private;
            found = TRUE;
        }
    }

    return found;
}

/**
 * @funcname gdb_thread_equal
 *
 * @description
 * Tells whether two GDB threads are the same.
 *
 * @params
 * @table
 * @row{t1, const gdb_thread_t *, [in] A thread.}
 * @row{t2, const gdb_thread_t *, [in] Another thread.}
 * @endtable
 *
 * @return TRUE if their process and thread IDs are equal.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_EQUAL_01}: If two debugger threads have
 *   the same process and thread identifiers, @p gdb_thread_equal() shall return
 *   true.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_EQUAL_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_EQUAL_02}: If two debugger threads differ
 *   in their process or thread identifier, @p gdb_thread_equal() shall return
 *   false.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_EQUAL_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_EQUAL_01}: If @p pid and @p tid of @p t1
 *   are equal to @p pid and @p tid of @p t2, @p gdb_thread_equal() shall return
 *   true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_EQUAL_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_EQUAL_02}: If @p pid of @p t1 differs from
 *   @p pid of @p t2, or @p tid of @p t1 differs from @p tid of @p t2,
 *   @p gdb_thread_equal() shall return false.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_EQUAL_02}
 *
 * @design
 * 1. Return @p{(t1->pid == t2->pid) && (t1->tid == t2->tid)}.
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_EQUAL_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_EQUAL_02}
 *
 * @calls
 * None.
 */
static pok_bool_t gdb_thread_equal(const gdb_thread_t* t1,
    const gdb_thread_t* t2)
{
    return (t1->pid == t2->pid) && (t1->tid == t2->tid);
}

/**
 * @funcname gdb_process_current_tid
 *
 * @description
 * Returns the current thread of a GDB process: the stopped thread for its
 * process, the partition's current thread otherwise (1 by default).
 *
 * @params
 * @table
 * @row{pid, uint32_t, [in] The process ID.}
 * @endtable
 *
 * @return The thread ID.
 *
 * @globals
 * @table
 * @row{gdb_current, gdb_thread_t, The thread that stopped the system}
 * @endtable
 *
 * @locals
 * @table
 * @row{index, int32_t, The partition's current thread index}
 * @row{part, pok_partition_t *, The partition}
 * @row{tid, uint32_t, The thread ID}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_01}: If @p pid is the process
 *   of the stopped thread, @p gdb_process_current_tid() shall return the
 *   identifier of the stopped thread.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_02}: If @p pid is a user
 *   process other than that of the stopped thread and its partition has a
 *   current thread, @p gdb_process_current_tid() shall return the index of that
 *   thread plus 1.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_03}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_03}: If @p pid is not the
 *   process of the stopped thread, and is the kernel or a process without a
 *   partition or without a current thread, @p gdb_process_current_tid() shall
 *   return 1.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_02,
 *     LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_04}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_01}: If @p pid is
 *   @p gdb_current.pid, @p gdb_process_current_tid() shall return
 *   @p gdb_current.tid.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_02}: If @p pid is not
 *   @p gdb_current.pid and is @p{GDB_PID_KERNEL}, @p gdb_process_current_tid()
 *   shall return 1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_03}: If @p pid is neither
 *   @p gdb_current.pid nor @p{GDB_PID_KERNEL}, @p gdb_process_partition()
 *   returns a partition for @p pid, and the function
 *   @p get_current_thread_index of its @p part_sched_ops returns a value that
 *   is not less than 0, @p gdb_process_current_tid() shall return that value
 *   plus 1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_04}: If @p pid is neither
 *   @p gdb_current.pid nor @p{GDB_PID_KERNEL}, and @p gdb_process_partition()
 *   returns NULL for @p pid or the function @p get_current_thread_index returns
 *   a value less than 0, @p gdb_process_current_tid() shall return 1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_03}
 *
 * @design
 * 1. Set @p tid to @p{1U}. @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_04}
 * 2. If @p pid is equal to @p{gdb_current.pid}:
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_01}
 *    1. Set @p tid to @p gdb_current.tid.
 * 3. Otherwise, if @p pid is not equal to @p{GDB_PID_KERNEL}:
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_04}
 *    1. Call @p gdb_process_partition() with the argument @p pid, and store the
 *       result in @p part.
 *    2. If @p part is not NULL:
 *       1. Call the function @p{part->part_sched_ops->get_current_thread_index}
 *          with the argument @p part, and store the result in @p index.
 *       2. If @p index is greater than or equal to @p 0:
 *          1. Set @p tid to @p{(uint32_t)index + 1U}.
 *             @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_03}
 * 4. Return @p tid. @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_CURRENT_TID_04}
 *
 * @calls
 * - gdb_process_partition()
 * - @p{part->part_sched_ops->get_current_thread_index()} (indirect)
 */
static uint32_t gdb_process_current_tid(uint32_t pid)
{
    uint32_t tid = 1U;

    if (pid == gdb_current.pid)
    {
        tid = gdb_current.tid;
    }
    else if (pid != GDB_PID_KERNEL)
    {
        pok_partition_t* part = gdb_process_partition(pid);

        if (part != NULL)
        {
            int32_t index =
                part->part_sched_ops->get_current_thread_index(part);

            if (index >= 0) {
                tid = (uint32_t)index + 1U;
            }
        }
    }
    else
    {
        // Any thread of the kernel.
    }

    return tid;
}

/**
 * @funcname gdb_thread_get_current
 *
 * @description
 * Returns the GDB thread that runs in a context: the GDB partition stands for
 * the boot, the idle partition and the kernel's code run by a user partition;
 * otherwise the partition's current thread.
 *
 * @params
 * @table
 * @row{t, gdb_thread_t *, [out] Where the thread is stored.}
 * @row{ctx, const interrupt_frame *, [in] The context.}
 * @endtable
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{partition_gdb, pok_partition_t, The GDB server partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{index, int32_t, The partition's current thread index}
 * @row{part, pok_partition_t *, The partition that stands for the context}
 * @row{pid, uint32_t, The process ID}
 * @row{tid, uint32_t, The thread ID}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01}: If the stopped context is
 *   the boot, a kernel-only partition that the debugger does not list (the idle
 *   partition), or the code of the kernel run by a user partition,
 *   @p gdb_thread_get_current() shall give the thread of the GDB partition.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_04,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_05,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_06,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_07,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_08}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02}: If the stopped context is
 *   a kernel-only partition that the debugger lists, or the code of a user
 *   partition, @p gdb_thread_get_current() shall give the current thread of
 *   that partition.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_03,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_04,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_05,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_06,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_07,
 *     LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_08}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01}: If @p current_partition
 *   is NULL, or @p gdb_partition_is_kernel() returns true for it and
 *   @p gdb_partition_index() returns @p{GDB_NO_INDEX} for it,
 *   @p gdb_thread_get_current() shall take @p partition_gdb as the partition.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02}: If @p current_partition
 *   is not NULL, @p gdb_partition_is_kernel() returns false for it and
 *   @p ja_gdb_context_is_user() returns false for @p ctx,
 *   @p gdb_thread_get_current() shall take @p partition_gdb as the partition.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_03}: If @p current_partition
 *   is not NULL, and @p gdb_partition_is_kernel() returns true for it while
 *   @p gdb_partition_index() gives an index other than @p{GDB_NO_INDEX}, or
 *   @p gdb_partition_is_kernel() returns false for it while
 *   @p ja_gdb_context_is_user() returns true for @p ctx,
 *   @p gdb_thread_get_current() shall take @p current_partition as the
 *   partition.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_04}: If the result of
 *   @p gdb_partition_pid() for the partition is @p{GDB_PID_KERNEL},
 *   @p gdb_thread_get_current() shall take as the thread ID the result of
 *   @p gdb_partition_index() for the partition plus 1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_05}: If the result of
 *   @p gdb_partition_pid() for the partition is not @p{GDB_PID_KERNEL} and the
 *   result of the function @p get_current_thread_index of @p part_sched_ops of
 *   the partition is not less than 0, @p gdb_thread_get_current() shall take as
 *   the thread ID that result plus 1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_06}: If @p gdb_thread_find()
 *   returns false for @p t, that process ID and that thread ID,
 *   @p gdb_thread_get_current() shall set, at @p t, @p pid and @p tid to them,
 *   @p part to the partition and @p part_private to NULL.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_07}: If @p gdb_thread_find()
 *   returns true for @p t, that process ID and that thread ID,
 *   @p gdb_thread_get_current() shall leave the thread that it stored at @p t
 *   as it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_08}: If the result of
 *   @p gdb_partition_pid() for the partition is not @p{GDB_PID_KERNEL} and the
 *   result of the function @p get_current_thread_index of @p part_sched_ops of
 *   the partition is less than 0, @p gdb_thread_get_current() shall take 1 as
 *   the thread ID.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02}
 *
 * @design
 * 1. Set @p part to @p current_partition.
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_03}
 * 2. If @p part is NULL or (@p{gdb_partition_is_kernel(part) &&
 *    (gdb_partition_index(part) == GDB_NO_INDEX)} holds):
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_01}
 *    1. Set @p part to the address of @p partition_gdb.
 * 3. Otherwise, if @p{gdb_partition_is_kernel(part)} is false and
 *    @p{ja_gdb_context_is_user(ctx)} is false:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_03}
 *    1. Set @p part to the address of @p partition_gdb.
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_02}
 * 4. Call @p gdb_partition_pid() with the argument @p part, and store the
 *    result in @p pid. @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_08}
 * 5. If @p pid is equal to @p{GDB_PID_KERNEL}:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_04}
 *    1. Set @p tid to @p{gdb_partition_index(part) + 1U}.
 * 6. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_08}
 *    1. Call the function @p{part->part_sched_ops->get_current_thread_index}
 *       with the argument @p part, and store the result in @p index.
 *    2. If @p index is greater than or equal to @p 0:
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_05}
 *       1. Set @p tid to @p{(uint32_t)index + 1U}.
 *    3. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_08}
 *       1. Set @p tid to @p{1U}.
 * 7. If @p{gdb_thread_find(t, pid, tid)} is false:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_06},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_07}
 *    1. Set @p{t->pid} to @p pid.
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_06}
 *    2. Set @p{t->tid} to @p tid.
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_06}
 *    3. Set @p{t->part} to @p part.
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_06}
 *    4. Set @p{t->part_private} to @p NULL.
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_GET_CURRENT_06}
 *
 * @calls
 * - gdb_partition_is_kernel()
 * - gdb_partition_index()
 * - ja_gdb_context_is_user()
 * - gdb_partition_pid()
 * - @p{part->part_sched_ops->get_current_thread_index()} (indirect)
 * - gdb_thread_find()
 */
static void gdb_thread_get_current(gdb_thread_t* t,
    const interrupt_frame* ctx)
{
    pok_partition_t* part = current_partition;
    uint32_t pid;
    uint32_t tid;

    if ((part == NULL) || (gdb_partition_is_kernel(part)
        && (gdb_partition_index(part) == GDB_NO_INDEX)))
    {
        /*
         * Boot (POK_NEEDS_WAIT_FOR_GDB), or the idle partition, which GDB
         * doesn't see: the GDB partition stands for them.
         */
        part = &partition_gdb;
    }
    else if (!gdb_partition_is_kernel(part) && !ja_gdb_context_is_user(ctx))
    {
        /*
         * A user partition runs the kernel's code (a system call, an
         * interrupt). The program of the kernel, with its breakpoints and
         * watchpoints, is the one of process 1: GDB looks for them there
         * (by the program of the thread which has stopped), so the GDB
         * partition stands for the kernel here too. The partition's own
         * thread is shown where it has entered the kernel.
         */
        part = &partition_gdb;
    }
    else
    {
        // The partition that runs is the thread.
    }

    pid = gdb_partition_pid(part);
    if (pid == GDB_PID_KERNEL)
    {
        tid = gdb_partition_index(part) + 1U;
    }
    else
    {
        int32_t index = part->part_sched_ops->get_current_thread_index(part);

        if (index >= 0) {
            tid = (uint32_t)index + 1U;
        } else {
            tid = 1U;
        }
    }

    if (!gdb_thread_find(t, pid, tid))
    {
        // Can't happen: the thread which runs exists.
        t->pid = pid;
        t->tid = tid;
        t->part = part;
        t->part_private = NULL;
    }
}

/**
 * @funcname gdb_thread_resolve
 *
 * @description
 * Finds the GDB thread that a thread reference of a packet names (-1 or 0 for
 * "any": the current process or thread).
 *
 * @params
 * @table
 * @row{t, gdb_thread_t *, [out] Where the thread is stored.}
 * @row{ref, const gdb_thread_ref_t *, [in] The reference.}
 * @endtable
 *
 * @return TRUE if it exists.
 *
 * @globals
 * @table
 * @row{gdb_current, gdb_thread_t, The thread that stopped the system}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, pok_bool_t, Whether it exists}
 * @row{pid, uint32_t, The process ID}
 * @row{tid, uint32_t, The thread ID}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01}: If a thread reference of a
 *   packet names an existing thread, -1 or 0 meaning the current process or
 *   thread, @p gdb_thread_resolve() shall store that thread at @p t and return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_03,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_04,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_05,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_06,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_07}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}: If the process of a thread
 *   reference is above @p{GDB_PID_MAX} or the reference names no existing
 *   thread, @p gdb_thread_resolve() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_03,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_04,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_05,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_06,
 *     LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_07}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01}: If @p pid of @p ref is
 *   greater than @p{GDB_PID_MAX}, @p gdb_thread_resolve() shall return
 *   @p{FALSE} without calling @p gdb_thread_find().
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}: If @p pid of @p ref is
 *   greater than 0 and is not greater than @p{GDB_PID_MAX},
 *   @p gdb_thread_resolve() shall take it as the process.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_03}: If @p pid of @p ref is not
 *   greater than 0, @p gdb_thread_resolve() shall take @p gdb_current.pid as
 *   the process.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_04}: If @p tid of @p ref is not
 *   greater than 0, @p gdb_thread_resolve() shall take as the thread the result
 *   of @p gdb_process_current_tid() for the process.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_05}: If @p tid of @p ref is
 *   greater than 0 and is not greater than @p{GDB_NO_INDEX},
 *   @p gdb_thread_resolve() shall take it as the thread.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_06}: If @p tid of @p ref is
 *   greater than @p{GDB_NO_INDEX}, @p gdb_thread_resolve() shall take 0 as the
 *   thread.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_07}: If @p pid of @p ref is not
 *   greater than @p{GDB_PID_MAX}, @p gdb_thread_resolve() shall return the
 *   result of @p gdb_thread_find() for @p t, the process and the thread.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01,
 *     HLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}
 *
 * @design
 * 1. Set @p found to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01}
 * 2. Set @p pid to @p gdb_current.pid.
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_03}
 * 3. If @p{ref->pid} is greater than @p{(int64_t)GDB_PID_MAX}:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01}
 * 4. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_06},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_07}
 *    1. If @p{ref->pid} is greater than @p 0:
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02},
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_03}
 *       1. Set @p pid to @p{(uint32_t)ref->pid}.
 *          @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_02}
 *    2. If @p{ref->tid} is less than or equal to @p 0:
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_04}
 *       1. Call @p gdb_process_current_tid() with the argument @p pid, and
 *          store the result in @p tid.
 *    3. Otherwise, if @p{ref->tid} is less than or equal to
 *       @p{(int64_t)GDB_NO_INDEX}:
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_05}
 *       1. Set @p tid to @p{(uint32_t)ref->tid}.
 *    4. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_06}
 *       1. Set @p tid to @p{0U}.
 *    5. Call @p gdb_thread_find() with the arguments @p t, @p pid and @p tid,
 *       and store the result in @p found.
 *       @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_07}
 * 5. Return @p found. @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_RESOLVE_07}
 *
 * @calls
 * - gdb_process_current_tid()
 * - gdb_thread_find()
 */
static pok_bool_t gdb_thread_resolve(gdb_thread_t* t,
    const gdb_thread_ref_t* ref)
{
    pok_bool_t found = FALSE;
    uint32_t pid = gdb_current.pid;

    if (ref->pid > (int64_t)GDB_PID_MAX)
    {
        // No such process.
    }
    else
    {
        uint32_t tid;

        if (ref->pid > 0) {
            pid = (uint32_t)ref->pid;
        }

        if (ref->tid <= 0) {
            tid = gdb_process_current_tid(pid);
        } else if (ref->tid <= (int64_t)GDB_NO_INDEX) {
            tid = (uint32_t)ref->tid;
        } else {
            tid = 0U; // No such thread.
        }

        found = gdb_thread_find(t, pid, tid);
    }

    return found;
}

/**
 * @funcname gdb_thread_regs
 *
 * @description
 * Returns the registers of a GDB thread: the stopped context for the stopped
 * thread, the saved contexts of the partitions and threads otherwise.
 *
 * @params
 * @table
 * @row{t, const gdb_thread_t *, [in] The thread.}
 * @endtable
 *
 * @return The registers, or NULL.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @row{gdb_current, gdb_thread_t, The thread that stopped the system}
 * @row{gdb_stop_ctx, interrupt_frame *, The registers of the stopped context}
 * @endtable
 *
 * @locals
 * @table
 * @row{ctx, interrupt_frame *, The registers}
 * @row{part, pok_partition_t *, The thread's partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_REGS_01}: If a debugger thread is the
 *   stopped thread, @p gdb_thread_regs() shall return the context of the stop.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_REGS_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_REGS_02}: If a debugger thread is a thread
 *   of the kernel other than the stopped one, @p gdb_thread_regs() shall return
 *   the context that its partition saved when it last left it.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_REGS_02}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_REGS_03}: If a debugger thread is the
 *   current thread of a user partition, @p gdb_thread_regs() shall return the
 *   user registers that it saved when it last entered the kernel, or the
 *   context saved for the partition if it saved none.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_REGS_03,
 *     LLRQ_GDBSERVER_GDB_THREAD_REGS_04, LLRQ_GDBSERVER_GDB_THREAD_REGS_05,
 *     LLRQ_GDBSERVER_GDB_THREAD_REGS_06}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_REGS_04}: If a debugger thread is another
 *   thread of a user partition, @p gdb_thread_regs() shall return the registers
 *   that the partition keeps for it.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_REGS_07}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_REGS_05}: If the partition keeps no
 *   registers for the thread, @p gdb_thread_regs() shall return @p NULL.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_REGS_04,
 *     LLRQ_GDBSERVER_GDB_THREAD_REGS_07}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_REGS_01}: If @p gdb_thread_equal() returns
 *   true for @p t and @p gdb_current, @p gdb_thread_regs() shall return
 *   @p gdb_stop_ctx.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_REGS_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_REGS_02}: If @p gdb_thread_equal() returns
 *   false and @p pid of @p t is @p{GDB_PID_KERNEL}, @p gdb_thread_regs() shall
 *   return @p entry_sp of the partition of @p t.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_REGS_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_REGS_03}: If neither holds, the partition
 *   of @p t is @p current_partition, the result of @p gdb_process_current_tid()
 *   for @p pid of @p t is @p tid of @p t, and @p entry_sp_user of the partition
 *   is not NULL, @p gdb_thread_regs() shall return @p entry_sp_user of the
 *   partition.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_REGS_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_REGS_04}: If neither holds, the partition
 *   of @p t is @p current_partition, the result of @p gdb_process_current_tid()
 *   for @p pid of @p t is @p tid of @p t, and @p entry_sp_user of the partition
 *   is NULL, @p gdb_thread_regs() shall return the result of the function
 *   @p get_thread_registers of @p part_sched_ops of the partition for the
 *   partition, the result of @p gdb_thread_index() for @p t and @p part_private
 *   of @p t.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_REGS_03,
 *     HLRQ_GDBSERVER_GDB_THREAD_REGS_05}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_REGS_05}: If neither holds, the partition
 *   of @p t is not @p current_partition, the result of
 *   @p gdb_process_current_tid() for @p pid of @p t is @p tid of @p t,
 *   @p entry_sp of the partition is not NULL, @p ja_gdb_context_is_user()
 *   returns false for it and @p entry_sp_user of the partition is not NULL,
 *   @p gdb_thread_regs() shall return @p entry_sp_user of the partition.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_REGS_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_REGS_06}: If neither holds, the partition
 *   of @p t is not @p current_partition, the result of
 *   @p gdb_process_current_tid() for @p pid of @p t is @p tid of @p t, and
 *   @p entry_sp of the partition is NULL, or @p ja_gdb_context_is_user()
 *   returns true for it, or @p entry_sp_user of the partition is NULL,
 *   @p gdb_thread_regs() shall return @p entry_sp of the partition.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_REGS_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_REGS_07}: If neither holds and the result
 *   of @p gdb_process_current_tid() for @p pid of @p t is not @p tid of @p t,
 *   @p gdb_thread_regs() shall return the result of the function
 *   @p get_thread_registers of @p part_sched_ops of the partition for the
 *   partition, the result of @p gdb_thread_index() for @p t and @p part_private
 *   of @p t.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_REGS_04,
 *     HLRQ_GDBSERVER_GDB_THREAD_REGS_05}
 *
 * @design
 * 1. Set @p part to @p{t->part}. @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_06},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_07}
 * 2. If @p{gdb_thread_equal(t, &gdb_current)} is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_01}
 *    1. Set @p ctx to @p gdb_stop_ctx.
 * 3. Otherwise, if @p{t->pid} is equal to @p{GDB_PID_KERNEL}:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_02}
 *    1. Set @p ctx to @p{part->entry_sp}.
 * 4. Otherwise, if @p part is equal to @p current_partition and
 *    @p{gdb_process_current_tid(t->pid)} is equal to @p{t->tid}:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_04}
 *    1. Set @p ctx to @p{part->entry_sp_user}.
 *    2. If @p ctx is NULL:
 *       1. Call the function @p{part->part_sched_ops->get_thread_registers}
 *          with the arguments @p part, @p{gdb_thread_index(t)} and
 *          @p{t->part_private}, and store the result in @p ctx.
 *          @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_04}
 * 5. Otherwise, if @p part is not equal to @p current_partition and
 *    @p{gdb_process_current_tid(t->pid)} is equal to @p{t->tid}:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_06}
 *    1. Set @p ctx to @p{part->entry_sp}.
 *    2. If @p ctx is not NULL and @p{ja_gdb_context_is_user(ctx)} is false and
 *       @p{part->entry_sp_user} is not NULL:
 *       1. Set @p ctx to @p{part->entry_sp_user}.
 *          @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_05}
 * 6. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_07}
 *    1. Call the function @p{part->part_sched_ops->get_thread_registers} with
 *       the arguments @p part, @p{gdb_thread_index(t)} and @p{t->part_private},
 *       and store the result in @p ctx.
 * 7. Return @p ctx. @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_06},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_REGS_07}
 *
 * @calls
 * - gdb_thread_equal()
 * - gdb_process_current_tid()
 * - @p{part->part_sched_ops->get_thread_registers()} (indirect)
 * - gdb_thread_index()
 * - ja_gdb_context_is_user()
 */
static interrupt_frame* gdb_thread_regs(
    const gdb_thread_t* t)
{
    interrupt_frame* ctx;
    pok_partition_t* part = t->part;

    if (gdb_thread_equal(t, &gdb_current))
    {
        ctx = gdb_stop_ctx;
    }
    else if (t->pid == GDB_PID_KERNEL)
    {
        // Registers saved when the partition was switched off.
        ctx = part->entry_sp;
    }
    else if ((part == current_partition)
        && (gdb_process_current_tid(t->pid) == t->tid))
    {
        /*
         * Current thread of the partition which runs, in the kernel (see
         * gdb_thread_get_current()): where it has entered the kernel, or
         * where it last did if that isn't recorded yet.
         */
        ctx = part->entry_sp_user;
        if (ctx == NULL)
        {
            ctx = part->part_sched_ops->get_thread_registers(part,
                gdb_thread_index(t), t->part_private);
        }
    }
    else if ((part != current_partition)
        && (gdb_process_current_tid(t->pid) == t->tid))
    {
        /*
         * Current thread of a partition which isn't running: registers
         * saved when the partition was switched off. If it was in the
         * kernel then, show where it has left user space.
         */
        ctx = part->entry_sp;
        if ((ctx != NULL) && !ja_gdb_context_is_user(ctx)
            && (part->entry_sp_user != NULL))
        {
            ctx = part->entry_sp_user;
        }
    }
    else
    {
        ctx = part->part_sched_ops->get_thread_registers(part,
            gdb_thread_index(t), t->part_private);
    }

    return ctx;
}

/**
 * @funcname gdb_thread_fp
 *
 * @description
 * Returns the FP store of a user thread, if the partition has one.
 *
 * @params
 * @table
 * @row{t, const gdb_thread_t *, [in] The thread.}
 * @endtable
 *
 * @return The FP store, or NULL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fp, jet_fp_store_t *, The FP store}
 * @row{ops, const pok_part_sched_ops_t *, The partition's scheduler operations}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_FP_01}: If a debugger thread is a thread
 *   of a user partition that keeps floating point stores, @p gdb_thread_fp()
 *   shall return the floating point store of the thread.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_FP_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_THREAD_FP_02}: If a debugger thread is a thread
 *   of the kernel or of a partition that keeps no floating point stores,
 *   @p gdb_thread_fp() shall return @p NULL.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_THREAD_FP_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_FP_01}: If @p pid of @p t is not
 *   @p{GDB_PID_KERNEL} and @p get_thread_fp_store of @p part_sched_ops of the
 *   partition of @p t is not NULL, @p gdb_thread_fp() shall return the result
 *   of that function for the partition, the result of @p gdb_thread_index() for
 *   @p t and @p part_private of @p t.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_FP_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_THREAD_FP_02}: If @p pid of @p t is
 *   @p{GDB_PID_KERNEL} or @p get_thread_fp_store of @p part_sched_ops of the
 *   partition of @p t is NULL, @p gdb_thread_fp() shall return NULL.
 *   @traced_from{HLRQ_GDBSERVER_GDB_THREAD_FP_02}
 *
 * @design
 * 1. Set @p fp to @p NULL. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FP_02}
 * 2. Set @p ops to @p{t->part->part_sched_ops}.
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FP_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FP_02}
 * 3. If @p{t->pid} is not equal to @p{GDB_PID_KERNEL} and
 *    @p{ops->get_thread_fp_store} is not NULL:
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FP_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FP_02}
 *    1. Call the function @p{ops->get_thread_fp_store} with the arguments
 *       @p{t->part}, @p{gdb_thread_index(t)} and @p{t->part_private}, and store
 *       the result in @p fp. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FP_01}
 * 4. Return @p fp. @llrref{LLRQ_GDBSERVER_GDB_THREAD_FP_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_THREAD_FP_02}
 *
 * @calls
 * - @p{ops->get_thread_fp_store()} (indirect)
 * - gdb_thread_index()
 */
static jet_fp_store_t* gdb_thread_fp(const gdb_thread_t* t)
{
    jet_fp_store_t* fp = NULL;
    const pok_part_sched_ops_t* ops =
        t->part->part_sched_ops;

    if ((t->pid != GDB_PID_KERNEL) && (ops->get_thread_fp_store != NULL))
    {
        fp = ops->get_thread_fp_store(t->part, gdb_thread_index(t),
            t->part_private);
    }

    return fp;
}

/***********************************************************************
 * Processes GDB is attached to.
 */

/**
 * @funcname gdb_is_attached
 *
 * @description
 * Tells whether GDB is attached to a process.
 *
 * @params
 * @table
 * @row{pid, uint32_t, [in] The process ID.}
 * @endtable
 *
 * @return TRUE if attached.
 *
 * @globals
 * @table
 * @row{gdb_attached, pok_bool_t[257], Which GDB processes are attached}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_IS_ATTACHED_01}: If the debugger is attached to
 *   the process @p pid, @p gdb_is_attached() shall return true.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_IS_ATTACHED_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_IS_ATTACHED_02}: If the debugger is not attached
 *   to the process @p pid, or @p pid is greater than @p{GDB_PID_MAX},
 *   @p gdb_is_attached() shall return false.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_IS_ATTACHED_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_IS_ATTACHED_01}: If @p pid is not greater than
 *   @p{GDB_PID_MAX} and @p{gdb_attached[pid]} is true, @p gdb_is_attached()
 *   shall return true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_IS_ATTACHED_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_IS_ATTACHED_02}: If @p pid is greater than
 *   @p{GDB_PID_MAX}, or @p{gdb_attached[pid]} is false, @p gdb_is_attached()
 *   shall return false.
 *   @traced_from{HLRQ_GDBSERVER_GDB_IS_ATTACHED_02}
 *
 * @design
 * 1. Return @p{(pid <= GDB_PID_MAX) && gdb_attached[pid]}.
 *    @llrref{LLRQ_GDBSERVER_GDB_IS_ATTACHED_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_IS_ATTACHED_02}
 *
 * @calls
 * None.
 */
static pok_bool_t gdb_is_attached(uint32_t pid)
{
    return (pid <= GDB_PID_MAX) && gdb_attached[pid];
}

/**
 * @funcname gdb_attach
 *
 * @description
 * Attaches GDB to a process.
 *
 * @params
 * @table
 * @row{pid, uint32_t, [in] The process ID.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_attached, pok_bool_t[257], Which GDB processes are attached}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_ATTACH_01}: @p gdb_attach() shall attach the
 *   debugger to a process.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_ATTACH_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_ATTACH_01}: If and only if @p pid is not greater
 *   than @p{GDB_PID_MAX}, @p gdb_attach() shall set @p{gdb_attached[pid]} to
 *   @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_ATTACH_01}
 *
 * @design
 * 1. If @p pid is less than or equal to @p{GDB_PID_MAX}:
 *    @llrref{LLRQ_GDBSERVER_GDB_ATTACH_01}
 *    1. Set @p{gdb_attached[pid]} to @p{TRUE}.
 *
 * @calls
 * None.
 */
static void gdb_attach(uint32_t pid)
{
    if (pid <= GDB_PID_MAX) {
        gdb_attached[pid] = TRUE;
    }
}

/**
 * @funcname gdb_detach_all
 *
 * @description
 * Detaches GDB from every process.
 *
 * @globals
 * @table
 * @row{gdb_attached, pok_bool_t[257], Which GDB processes are attached}
 * @endtable
 *
 * @locals
 * @table
 * @row{pid, uint32_t, The process ID}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_DETACH_ALL_01}: @p gdb_detach_all() shall detach
 *   the debugger from every process.
 *   @traced_from{SRQ_JET_DBG_007, SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDBSERVER_GDB_DETACH_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_DETACH_ALL_01}: @p gdb_detach_all() shall set
 *   each of the elements 0 to @p{GDB_PID_MAX} of @p gdb_attached to @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_DETACH_ALL_01}
 *
 * @design
 * 1. Set @p pid to @p{0U}; then while @p pid is less than or equal to
 *    @p{GDB_PID_MAX}, repeat (after each pass: increment @p pid):
 *    @llrref{LLRQ_GDBSERVER_GDB_DETACH_ALL_01}
 *    1. Set @p{gdb_attached[pid]} to @p{FALSE}.
 *
 * @calls
 * None.
 */
static void gdb_detach_all(void)
{
    for (uint32_t pid = 0U; pid <= GDB_PID_MAX; pid++)
    {
        gdb_attached[pid] = FALSE;
    }
}

/**
 * @funcname gdb_attached_none
 *
 * @description
 * Tells whether GDB is attached to no process.
 *
 * @return TRUE if none is attached.
 *
 * @globals
 * @table
 * @row{gdb_attached, pok_bool_t[257], Which GDB processes are attached}
 * @endtable
 *
 * @locals
 * @table
 * @row{none, pok_bool_t, Whether none is attached}
 * @row{pid, uint32_t, The process ID}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_ATTACHED_NONE_01}: If the debugger is attached to
 *   no process, @p gdb_attached_none() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_007, SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_02}
 * - @hlrid{HLRQ_GDBSERVER_GDB_ATTACHED_NONE_02}: If the debugger is attached to
 *   a process, @p gdb_attached_none() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_007, SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_01}: If one of the elements 0 to
 *   @p{GDB_PID_MAX} of @p gdb_attached is true, @p gdb_attached_none() shall
 *   return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_ATTACHED_NONE_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_02}: If all the elements 0 to
 *   @p{GDB_PID_MAX} of @p gdb_attached are false, @p gdb_attached_none() shall
 *   return @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_ATTACHED_NONE_01}
 *
 * @design
 * 1. Set @p none to @p{TRUE}. @llrref{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_02}
 * 2. Set @p pid to @p{0U}; then while @p pid is less than or equal to
 *    @p{GDB_PID_MAX}, repeat (after each pass: increment @p pid):
 *    @llrref{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_02}
 *    1. If @p{gdb_attached[pid]} is true:
 *       1. Set @p none to @p{FALSE}.
 * 3. Return @p none. @llrref{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_ATTACHED_NONE_02}
 *
 * @calls
 * None.
 */
static pok_bool_t gdb_attached_none(void)
{
    pok_bool_t none = TRUE;

    for (uint32_t pid = 0U; pid <= GDB_PID_MAX; pid++)
    {
        if (gdb_attached[pid]) {
            none = FALSE;
        }
    }

    return none;
}

/**
 * @funcname gdb_process_next
 *
 * @description
 * Returns the next GDB process in the order of the thread list (the user
 * partitions, then the kernel's process 1, then 0 for the end).
 *
 * @params
 * @table
 * @row{pid, uint32_t, [in] The process ID (0: the start).}
 * @endtable
 *
 * @return The next process ID, or 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{last, uint32_t, The last process ID}
 * @row{next, uint32_t, The next process ID}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_NEXT_01}: If @p pid is 0 (the start of
 *   the list) and there are user partitions, @p gdb_process_next() shall return
 *   2, the first user process.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_NEXT_02}: If @p pid is a user process
 *   that is not the last one, @p gdb_process_next() shall return @p pid plus 1.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_04}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_NEXT_03}: If @p pid is the last user
 *   process, or is 0 and there are no user partitions, @p gdb_process_next()
 *   shall return @p{GDB_PID_KERNEL}.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_02,
 *     LLRQ_GDBSERVER_GDB_PROCESS_NEXT_05}
 * - @hlrid{HLRQ_GDBSERVER_GDB_PROCESS_NEXT_04}: If @p pid is
 *   @p{GDB_PID_KERNEL}, @p gdb_process_next() shall return 0, the end of the
 *   list.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_01}: If @p pid is 0 and the result
 *   of @p gdb_process_last() is @p{GDB_PID_PARTITIONS} or more,
 *   @p gdb_process_next() shall return @p{GDB_PID_PARTITIONS}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_NEXT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_02}: If @p pid is 0 and the result
 *   of @p gdb_process_last() is less than @p{GDB_PID_PARTITIONS},
 *   @p gdb_process_next() shall return @p{GDB_PID_KERNEL}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_NEXT_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_03}: If @p pid is
 *   @p{GDB_PID_KERNEL}, @p gdb_process_next() shall return 0.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_NEXT_04}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_04}: If @p pid is neither 0 nor
 *   @p{GDB_PID_KERNEL} and is less than the result of @p gdb_process_last(),
 *   @p gdb_process_next() shall return @p pid plus 1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_NEXT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_05}: If @p pid is neither 0 nor
 *   @p{GDB_PID_KERNEL} and is not less than the result of
 *   @p gdb_process_last(), @p gdb_process_next() shall return
 *   @p{GDB_PID_KERNEL}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PROCESS_NEXT_03}
 *
 * @design
 * 1. Call @p gdb_process_last(), and store the result in @p last.
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_05}
 * 2. If @p pid is equal to @p{0U}: @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_02}
 *    1. If @p last is greater than or equal to @p{GDB_PID_PARTITIONS}:
 *       @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_01}
 *       1. Set @p{next} to @p{GDB_PID_PARTITIONS}.
 *    2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_02}
 *       1. Set @p{next} to @p{GDB_PID_KERNEL}.
 * 3. Otherwise, if @p pid is equal to @p{GDB_PID_KERNEL}:
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_03}
 *    1. Set @p{next} to @p{0U}.
 * 4. Otherwise, if @p pid is less than @p{last}:
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_04}
 *    1. Set @p{next} to @p{pid + 1U}.
 * 5. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_05}
 *    1. Set @p{next} to @p{GDB_PID_KERNEL}.
 * 6. Return @p{next}. @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_PROCESS_NEXT_05}
 *
 * @calls
 * - gdb_process_last()
 */
static uint32_t gdb_process_next(uint32_t pid)
{
    uint32_t last = gdb_process_last();
    uint32_t next;

    if (pid == 0U) {
        if (last >= GDB_PID_PARTITIONS) {
            next = GDB_PID_PARTITIONS;
        } else {
            next = GDB_PID_KERNEL;
        }
    } else if (pid == GDB_PID_KERNEL) {
        next = 0U;
    } else if (pid < last) {
        next = pid + 1U;
    } else {
        next = GDB_PID_KERNEL;
    }

    return next;
}

/**
 * @funcname gdb_list_next
 *
 * @description
 * Moves the thread list to the next thread of an attached process.
 *
 * @return TRUE if there is one.
 *
 * @globals
 * @table
 * @row{gdb_list_pid, uint32_t, The process of the thread list being sent}
 * @row{gdb_list_tid, uint32_t, The thread of the thread list being sent}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_LIST_NEXT_01}: If a process that the debugger is
 *   attached to has a next thread in the list of threads, @p gdb_list_next()
 *   shall move the list to that thread and return true.
 *   @traced_from{SRQ_JET_DBG_002, SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_LIST_NEXT_01,
 *     LLRQ_GDBSERVER_GDB_LIST_NEXT_02}
 * - @hlrid{HLRQ_GDBSERVER_GDB_LIST_NEXT_02}: If no process that the debugger is
 *   attached to has a next thread in the list, @p gdb_list_next() shall move
 *   the list to its end and return false.
 *   @traced_from{SRQ_JET_DBG_002, SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_LIST_NEXT_01,
 *     LLRQ_GDBSERVER_GDB_LIST_NEXT_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_LIST_NEXT_01}: @p gdb_list_next() shall increment
 *   @p gdb_list_tid and then, while @p gdb_list_pid is not 0 and either
 *   @p gdb_is_attached() returns false for it or @p gdb_list_tid is greater
 *   than the result of @p gdb_process_threads() for it, set @p gdb_list_pid to
 *   the result of @p gdb_process_next() for it and @p gdb_list_tid to 1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_LIST_NEXT_01,
 *     HLRQ_GDBSERVER_GDB_LIST_NEXT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_LIST_NEXT_02}: If @p gdb_list_pid is then not 0,
 *   @p gdb_list_next() shall return true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_LIST_NEXT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_LIST_NEXT_03}: If @p gdb_list_pid is then 0,
 *   @p gdb_list_next() shall return false.
 *   @traced_from{HLRQ_GDBSERVER_GDB_LIST_NEXT_02}
 *
 * @design
 * 1. Increment @p gdb_list_tid. @llrref{LLRQ_GDBSERVER_GDB_LIST_NEXT_01}
 * 2. While @p gdb_list_pid is not equal to @p{0U} and
 *    (@p{gdb_is_attached(gdb_list_pid)} is false or @p gdb_list_tid is greater
 *    than @p{gdb_process_threads(gdb_list_pid)}):
 *    @llrref{LLRQ_GDBSERVER_GDB_LIST_NEXT_01}
 *    1. Call @p gdb_process_next() with the argument @p gdb_list_pid, and store
 *       the result in @p gdb_list_pid.
 *    2. Set @p gdb_list_tid to @p{1U}.
 * 3. Return @p{gdb_list_pid != 0U}. @llrref{LLRQ_GDBSERVER_GDB_LIST_NEXT_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_LIST_NEXT_03}
 *
 * @calls
 * - gdb_is_attached()
 * - gdb_process_threads()
 * - gdb_process_next()
 */
static pok_bool_t gdb_list_next(void)
{
    gdb_list_tid++;

    while ((gdb_list_pid != 0U) && (!gdb_is_attached(gdb_list_pid)
        || (gdb_list_tid > gdb_process_threads(gdb_list_pid))))
    {
        gdb_list_pid = gdb_process_next(gdb_list_pid);
        gdb_list_tid = 1U;
    }

    return gdb_list_pid != 0U;
}

/***********************************************************************
 * Software breakpoints.
 */

/**
 * @funcname gdb_sw_find
 *
 * @description
 * Finds a software breakpoint at an address of a memory space.
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The memory space.}
 * @row{addr, uintptr_t, [in] The address.}
 * @endtable
 *
 * @return The breakpoint, or NULL.
 *
 * @globals
 * @table
 * @row{gdb_sw_breakpoints, gdb_sw_breakpoint_t[64], The software breakpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{bp, gdb_sw_breakpoint_t *, The breakpoint found}
 * @row{i, uint32_t, The index of a breakpoint}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_FIND_01}: If a software breakpoint is set at
 *   the address @p addr of the memory space @p space_id, @p gdb_sw_find() shall
 *   return it.
 *   @traced_from{SRQ_JET_DBG_005, SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_FIND_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_FIND_02}: If no software breakpoint is set at
 *   the address @p addr of the memory space @p space_id, @p gdb_sw_find() shall
 *   return @p NULL.
 *   @traced_from{SRQ_JET_DBG_005, SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_FIND_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_FIND_01}: If one of the @p{GDB_SW_BREAKPOINTS}
 *   elements of @p gdb_sw_breakpoints has @p used true, @p space_id equal to
 *   @p space_id and @p addr equal to @p addr, @p gdb_sw_find() shall return the
 *   address of the last such element.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_FIND_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_FIND_02}: If every element of
 *   @p gdb_sw_breakpoints has @p used false, or a @p space_id other than
 *   @p space_id, or an @p addr other than @p addr, @p gdb_sw_find() shall
 *   return NULL.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_FIND_02}
 *
 * @design
 * 1. Set @p bp to @p NULL. @llrref{LLRQ_GDBSERVER_GDB_SW_FIND_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_FIND_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{GDB_SW_BREAKPOINTS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_FIND_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_FIND_02}
 *    1. If @p{gdb_sw_breakpoints[i].used} is true and
 *       @p{gdb_sw_breakpoints[i].space_id} is equal to @p space_id and
 *       @p{gdb_sw_breakpoints[i].addr} is equal to @p{addr}:
 *       @llrref{LLRQ_GDBSERVER_GDB_SW_FIND_01}
 *       1. Set @p bp to the address of @p{gdb_sw_breakpoints[i]}.
 * 3. Return @p bp. @llrref{LLRQ_GDBSERVER_GDB_SW_FIND_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_FIND_02}
 *
 * @calls
 * None.
 */
static gdb_sw_breakpoint_t* gdb_sw_find(jet_space_id space_id,
    uintptr_t addr)
{
    gdb_sw_breakpoint_t* bp = NULL;

    for (uint32_t i = 0U; i < GDB_SW_BREAKPOINTS; i++)
    {
        if (gdb_sw_breakpoints[i].used
            && (gdb_sw_breakpoints[i].space_id == space_id)
            && (gdb_sw_breakpoints[i].addr == addr))
        {
            bp = &gdb_sw_breakpoints[i];
        }
    }

    return bp;
}

/**
 * @funcname gdb_sw_write
 *
 * @description
 * Writes a software breakpoint into the code, saving the code under it. While
 * an image is being loaded into the memory space, it leaves the code alone:
 * jet_gdb_space_loaded() calls it again after the load.
 *
 * @params
 * @table
 * @row{bp, gdb_sw_breakpoint_t *, [in,out] The breakpoint.}
 * @endtable
 *
 * @return TRUE if the debugger may access the code.
 *
 * @globals
 * @table
 * @row{gdb_space_loading, pok_bool_t[256], Whether an image is being loaded
 *   into a memory space}
 * @row{ja_gdb_breakpoint_insn, const uint8_t[1], The breakpoint instruction of
 *   the architecture}
 * @endtable
 *
 * @locals
 * @table
 * @row{code, uint8_t *, The code, at its kernel address}
 * @row{i, uint32_t, The index of a byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_WRITE_01}: If the debugger may access the code
 *   at the address of a software breakpoint in its memory space, and no image
 *   is being loaded into this space, @p gdb_sw_write() shall write the
 *   breakpoint instruction there, keeping the code under it, and return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_WRITE_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_WRITE_02}: If the debugger may not access the
 *   code at the address of a software breakpoint, @p gdb_sw_write() shall
 *   return @p{FALSE} without writing.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_WRITE_02}
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_WRITE_03}: If the debugger may access the code
 *   at the address of a software breakpoint, and an image is being loaded into
 *   its memory space, @p gdb_sw_write() shall return @p{TRUE} without writing.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_WRITE_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_WRITE_01}: If @p ja_addr_to_gdb() returns an
 *   address for @p addr of @p bp, @p{JA_GDB_BREAKPOINT_SIZE} and @p space_id of
 *   @p bp, and the element of @p gdb_space_loading with the index @p space_id
 *   of @p bp is false, @p gdb_sw_write() shall copy the
 *   @p{JA_GDB_BREAKPOINT_SIZE} bytes there to @p saved of @p bp, replace them
 *   with the bytes of @p ja_gdb_breakpoint_insn, call @p ja_gdb_sync_icache()
 *   with the address and @p{JA_GDB_BREAKPOINT_SIZE}, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_WRITE_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_WRITE_02}: If @p ja_addr_to_gdb() returns NULL
 *   for @p addr of @p bp, @p{JA_GDB_BREAKPOINT_SIZE} and @p space_id of @p bp,
 *   @p gdb_sw_write() shall return @p{FALSE} and leave @p bp as it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_WRITE_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_WRITE_03}: If @p ja_addr_to_gdb() returns an
 *   address for @p addr of @p bp, @p{JA_GDB_BREAKPOINT_SIZE} and @p space_id of
 *   @p bp, and the element of @p gdb_space_loading with the index @p space_id
 *   of @p bp is true, @p gdb_sw_write() shall return @p{TRUE} and leave the
 *   code and @p bp as they are.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_WRITE_03}
 *
 * @design
 * 1. Call @p ja_addr_to_gdb() with the arguments @p{bp->addr},
 *    @p{JA_GDB_BREAKPOINT_SIZE} and @p{bp->space_id}, and store the result in
 *    @p code. @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_03}
 * 2. If @p code is not NULL and @p{gdb_space_loading[bp->space_id]} is false:
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_03}
 *    1. Set @p i to @p{0U}; then while @p i is less than
 *       @p{JA_GDB_BREAKPOINT_SIZE}, repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_01}
 *       1. Set @p{bp->saved[i]} to @p{code[i]}.
 *       2. Set @p{code[i]} to @p{ja_gdb_breakpoint_insn[i]}.
 *    2. Call @p ja_gdb_sync_icache() with the arguments @p code and
 *       @p{JA_GDB_BREAKPOINT_SIZE}. @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_01}
 * 3. Return @p{code != NULL}. @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_WRITE_03}
 *
 * @calls
 * - ja_addr_to_gdb()
 * - ja_gdb_sync_icache()
 */
static pok_bool_t gdb_sw_write(gdb_sw_breakpoint_t* bp)
{
    uint8_t* code = ja_addr_to_gdb(bp->addr, JA_GDB_BREAKPOINT_SIZE,
        bp->space_id);

    if ((code != NULL) && !gdb_space_loading[bp->space_id])
    {
        for (uint32_t i = 0U; i < JA_GDB_BREAKPOINT_SIZE; i++)
        {
            bp->saved[i] = code[i];
            code[i] = ja_gdb_breakpoint_insn[i];
        }
        ja_gdb_sync_icache(code, JA_GDB_BREAKPOINT_SIZE);
    }

    return code != NULL;
}

/**
 * @funcname gdb_sw_restore
 *
 * @description
 * Puts back the code under a software breakpoint. While an image is being
 * loaded into the memory space, it leaves the code alone: the breakpoint isn't
 * there.
 *
 * @params
 * @table
 * @row{bp, const gdb_sw_breakpoint_t *, [in] The breakpoint.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_space_loading, pok_bool_t[256], Whether an image is being loaded
 *   into a memory space}
 * @endtable
 *
 * @locals
 * @table
 * @row{code, uint8_t *, The code, at its kernel address}
 * @row{i, uint32_t, The index of a byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_RESTORE_01}: If no image is being loaded into
 *   the memory space of a software breakpoint, @p gdb_sw_restore() shall put
 *   back the code under it.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_RESTORE_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_RESTORE_02}: If an image is being loaded into
 *   the memory space of a software breakpoint, @p gdb_sw_restore() shall leave
 *   the code as it is.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_RESTORE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_RESTORE_01}: If and only if
 *   @p ja_addr_to_gdb() returns an address for @p addr of @p bp,
 *   @p{JA_GDB_BREAKPOINT_SIZE} and @p space_id of @p bp, and the element of
 *   @p gdb_space_loading with the index @p space_id of @p bp is false,
 *   @p gdb_sw_restore() shall copy the @p{JA_GDB_BREAKPOINT_SIZE} bytes of
 *   @p saved of @p bp there and call @p ja_gdb_sync_icache() with the address
 *   and @p{JA_GDB_BREAKPOINT_SIZE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_RESTORE_01,
 *     HLRQ_GDBSERVER_GDB_SW_RESTORE_02}
 *
 * @design
 * 1. Call @p ja_addr_to_gdb() with the arguments @p{bp->addr},
 *    @p{JA_GDB_BREAKPOINT_SIZE} and @p{bp->space_id}, and store the result in
 *    @p code. @llrref{LLRQ_GDBSERVER_GDB_SW_RESTORE_01}
 * 2. If @p code is not NULL and @p{gdb_space_loading[bp->space_id]} is false:
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_RESTORE_01}
 *    1. Set @p i to @p{0U}; then while @p i is less than
 *       @p{JA_GDB_BREAKPOINT_SIZE}, repeat (after each pass: increment @p i):
 *       1. Set @p{code[i]} to @p{bp->saved[i]}.
 *    2. Call @p ja_gdb_sync_icache() with the arguments @p code and
 *       @p{JA_GDB_BREAKPOINT_SIZE}.
 *
 * @calls
 * - ja_addr_to_gdb()
 * - ja_gdb_sync_icache()
 */
static void gdb_sw_restore(const gdb_sw_breakpoint_t* bp)
{
    uint8_t* code = ja_addr_to_gdb(bp->addr, JA_GDB_BREAKPOINT_SIZE,
        bp->space_id);

    if ((code != NULL) && !gdb_space_loading[bp->space_id])
    {
        for (uint32_t i = 0U; i < JA_GDB_BREAKPOINT_SIZE; i++)
        {
            code[i] = bp->saved[i];
        }
        ja_gdb_sync_icache(code, JA_GDB_BREAKPOINT_SIZE);
    }
}

/**
 * @funcname gdb_sw_insert
 *
 * @description
 * Inserts a software breakpoint (Z0): of the architecture's size, aligned; an
 * existing one is kept.
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The memory space.}
 * @row{addr, uintptr_t, [in] The address.}
 * @row{kind, uintptr_t, [in] The size GDB asks for.}
 * @endtable
 *
 * @return TRUE if it is in place.
 *
 * @globals
 * @table
 * @row{gdb_sw_breakpoints, gdb_sw_breakpoint_t[64], The software breakpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{bp, gdb_sw_breakpoint_t *, A free breakpoint}
 * @row{i, uint32_t, The index of a breakpoint}
 * @row{inserted, pok_bool_t, Whether it is in place}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_INSERT_01}: If @p kind is the size of a
 *   breakpoint instruction of the architecture, @p addr is aligned on it, and a
 *   software breakpoint is already at @p addr of the memory space or one can be
 *   written there into a free slot, @p gdb_sw_insert() shall keep or insert it
 *   and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_INSERT_03,
 *     LLRQ_GDBSERVER_GDB_SW_INSERT_04}
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_INSERT_02}: If @p kind is not the size of a
 *   breakpoint instruction, @p addr is not aligned on it, or no breakpoint is
 *   at @p addr and none can be written there into a free slot,
 *   @p gdb_sw_insert() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_INSERT_01,
 *     LLRQ_GDBSERVER_GDB_SW_INSERT_02, LLRQ_GDBSERVER_GDB_SW_INSERT_04,
 *     LLRQ_GDBSERVER_GDB_SW_INSERT_05}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_INSERT_01}: If @p kind is not
 *   @p{JA_GDB_BREAKPOINT_SIZE}, @p gdb_sw_insert() shall return @p{FALSE} and
 *   leave @p gdb_sw_breakpoints as it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_INSERT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_INSERT_02}: If @p kind is
 *   @p{JA_GDB_BREAKPOINT_SIZE} and @p addr is not a multiple of
 *   @p{JA_GDB_BREAKPOINT_SIZE}, @p gdb_sw_insert() shall return @p{FALSE} and
 *   leave @p gdb_sw_breakpoints as it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_INSERT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_INSERT_03}: If @p kind is
 *   @p{JA_GDB_BREAKPOINT_SIZE}, @p addr is a multiple of it and
 *   @p gdb_sw_find() returns an element for @p space_id and @p addr,
 *   @p gdb_sw_insert() shall return @p{TRUE} and leave @p gdb_sw_breakpoints as
 *   it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_INSERT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_INSERT_04}: If @p kind is
 *   @p{JA_GDB_BREAKPOINT_SIZE}, @p addr is a multiple of it and
 *   @p gdb_sw_find() returns NULL for @p space_id and @p addr,
 *   @p gdb_sw_insert() shall, for the elements of @p gdb_sw_breakpoints whose
 *   @p used is false, in their order, set @p space_id and @p addr of the
 *   element to the arguments, call @p gdb_sw_write() with it and set its
 *   @p used to the result, until a result is true, and return the last result.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_INSERT_01,
 *     HLRQ_GDBSERVER_GDB_SW_INSERT_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_INSERT_05}: If @p kind is
 *   @p{JA_GDB_BREAKPOINT_SIZE}, @p addr is a multiple of it, @p gdb_sw_find()
 *   returns NULL and @p used of every element of @p gdb_sw_breakpoints is true,
 *   @p gdb_sw_insert() shall return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_INSERT_02}
 *
 * @design
 * 1. Set @p inserted to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_05}
 * 2. If @p kind is not equal to @p{JA_GDB_BREAKPOINT_SIZE}:
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_01}
 * 3. Otherwise, if @p{(addr % JA_GDB_BREAKPOINT_SIZE)} is not equal to @p{0U}:
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_02}
 * 4. Otherwise, if @p{gdb_sw_find(space_id, addr)} is not NULL:
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_03}
 *    1. Set @p inserted to @p{TRUE}.
 * 5. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_05}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p{GDB_SW_BREAKPOINTS}
 *       and @p inserted is false, repeat (after each pass: increment @p i):
 *       1. Set @p bp to the address of @p{gdb_sw_breakpoints[i]}.
 *       2. If @p{bp->used} is false:
 *          1. Set @p{bp->space_id} to @p space_id.
 *             @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_04}
 *          2. Set @p{bp->addr} to @p addr.
 *             @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_04}
 *          3. Call @p gdb_sw_write() with the argument @p bp, and store the
 *             result in @p inserted. @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_04}
 *          4. Set @p{bp->used} to @p inserted.
 *             @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_04}
 * 6. Return @p inserted. @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_INSERT_05}
 *
 * @calls
 * - gdb_sw_find()
 * - gdb_sw_write()
 */
static pok_bool_t gdb_sw_insert(jet_space_id space_id, uintptr_t addr,
    uintptr_t kind)
{
    pok_bool_t inserted = FALSE;

    if (kind != JA_GDB_BREAKPOINT_SIZE)
    {
        // Another breakpoint instruction: not supported.
    }
    else if ((addr % JA_GDB_BREAKPOINT_SIZE) != 0U)
    {
        // Instructions are aligned (arm64): it isn't a place for code.
    }
    else if (gdb_sw_find(space_id, addr) != NULL)
    {
        inserted = TRUE; // Already there: the code is saved.
    }
    else
    {
        for (uint32_t i = 0U; (i < GDB_SW_BREAKPOINTS) && !inserted; i++)
        {
            gdb_sw_breakpoint_t* bp = &gdb_sw_breakpoints[i];

            if (!bp->used)
            {
                bp->space_id = space_id;
                bp->addr = addr;
                inserted = gdb_sw_write(bp);
                bp->used = inserted;
            }
        }
    }

    return inserted;
}

/**
 * @funcname gdb_sw_remove
 *
 * @description
 * Removes a software breakpoint (z0).
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The memory space.}
 * @row{addr, uintptr_t, [in] The address.}
 * @endtable
 *
 * @return TRUE if there was one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bp, gdb_sw_breakpoint_t *, The breakpoint}
 * @row{removed, pok_bool_t, Whether it was removed}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_REMOVE_01}: If a software breakpoint is set at
 *   the address @p addr of the memory space @p space_id, @p gdb_sw_remove()
 *   shall remove it, putting back the code, and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_REMOVE_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_REMOVE_02}: If no software breakpoint is set
 *   at the address @p addr of the memory space @p space_id, @p gdb_sw_remove()
 *   shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_REMOVE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_REMOVE_01}: If @p gdb_sw_find() returns an
 *   element for @p space_id and @p addr, @p gdb_sw_remove() shall call
 *   @p gdb_sw_restore() once with it, set its @p used to @p{FALSE}, and return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_REMOVE_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_REMOVE_02}: If @p gdb_sw_find() returns NULL
 *   for @p space_id and @p addr, @p gdb_sw_remove() shall return @p{FALSE}
 *   without calling @p gdb_sw_restore().
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_REMOVE_02}
 *
 * @design
 * 1. Call @p gdb_sw_find() with the arguments @p space_id and @p addr, and
 *    store the result in @p bp. @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_02}
 * 2. Set @p removed to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_02}
 * 3. If @p bp is not NULL: @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_02}
 *    1. Call @p gdb_sw_restore() with the argument @p bp.
 *       @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_01}
 *    2. Set @p{bp->used} to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_01}
 *    3. Set @p removed to @p{TRUE}. @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_01}
 * 4. Return @p removed. @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_02}
 *
 * @calls
 * - gdb_sw_find()
 * - gdb_sw_restore()
 */
static pok_bool_t gdb_sw_remove(jet_space_id space_id, uintptr_t addr)
{
    gdb_sw_breakpoint_t* bp = gdb_sw_find(space_id, addr);
    pok_bool_t removed = FALSE;

    if (bp != NULL)
    {
        gdb_sw_restore(bp);
        bp->used = FALSE;
        removed = TRUE;
    }

    return removed;
}

/**
 * @funcname gdb_sw_remove_all
 *
 * @description
 * Removes every software breakpoint (end of the session).
 *
 * @globals
 * @table
 * @row{gdb_sw_breakpoints, gdb_sw_breakpoint_t[64], The software breakpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a breakpoint}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_REMOVE_ALL_01}: @p gdb_sw_remove_all() shall
 *   remove every software breakpoint at the end of the session.
 *   @traced_from{SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_REMOVE_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_REMOVE_ALL_01}: For each of the
 *   @p{GDB_SW_BREAKPOINTS} elements of @p gdb_sw_breakpoints, if and only if
 *   its @p used is true, @p gdb_sw_remove_all() shall call @p gdb_sw_restore()
 *   with it and set its @p used to @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_REMOVE_ALL_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p{GDB_SW_BREAKPOINTS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_REMOVE_ALL_01}
 *    1. If @p{gdb_sw_breakpoints[i].used} is true:
 *       1. Call @p gdb_sw_restore() with the address of
 *          @p{gdb_sw_breakpoints[i]}.
 *       2. Set @p{gdb_sw_breakpoints[i].used} to @p{FALSE}.
 *
 * @calls
 * - gdb_sw_restore()
 */
static void gdb_sw_remove_all(void)
{
    for (uint32_t i = 0U; i < GDB_SW_BREAKPOINTS; i++)
    {
        if (gdb_sw_breakpoints[i].used)
        {
            gdb_sw_restore(&gdb_sw_breakpoints[i]);
            gdb_sw_breakpoints[i].used = FALSE;
        }
    }
}

/**
 * @funcname jet_gdb_is_breakpoint
 *
 * @description
 * Tells whether a software breakpoint of GDB is at an address (the
 * architecture's trap handler asks).
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The memory space.}
 * @row{addr, uintptr_t, [in] The address.}
 * @endtable
 *
 * @return TRUE if there is one.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_01}: If a software breakpoint
 *   of the debugger is at the address @p addr of the memory space @p space_id,
 *   @p jet_gdb_is_breakpoint() shall return true to the trap handler of the
 *   architecture.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_01}
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_02}: If no software breakpoint
 *   of the debugger is at the address @p addr of the memory space @p space_id,
 *   @p jet_gdb_is_breakpoint() shall return false.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_01}: If @p gdb_sw_find()
 *   returns an element for @p space_id and @p addr, @p jet_gdb_is_breakpoint()
 *   shall return true.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_01}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_02}: If @p gdb_sw_find()
 *   returns NULL for @p space_id and @p addr, @p jet_gdb_is_breakpoint() shall
 *   return false.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_02}
 *
 * @design
 * 1. Return @p{gdb_sw_find(space_id, addr) != NULL}.
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_01},
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_IS_BREAKPOINT_02}
 *
 * @calls
 * - gdb_sw_find()
 */
pok_bool_t jet_gdb_is_breakpoint(jet_space_id space_id, uintptr_t addr)
{
    return gdb_sw_find(space_id, addr) != NULL;
}

/**
 * @funcname jet_gdb_space_loading
 *
 * @description
 * Takes the software breakpoints of a memory space out of its code, before an
 * image is loaded into it (a partition start). Until jet_gdb_space_loaded(),
 * the server then doesn't write into this code. The load can take longer than a
 * time slot, so that GDB can set and remove breakpoints in the middle of it.
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The memory space.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_space_loading, pok_bool_t[256], Whether an image is being loaded
 *   into a memory space}
 * @row{gdb_sw_breakpoints, gdb_sw_breakpoint_t[64], The software breakpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{bp, const gdb_sw_breakpoint_t *, A breakpoint}
 * @row{i, uint32_t, The index of a breakpoint}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_01}: @p jet_gdb_space_loading()
 *   shall put back the code under the software breakpoints of a memory space.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_01,
 *     LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_03}
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_02}: @p jet_gdb_space_loading()
 *   shall keep the GDB server from writing software breakpoints into the code
 *   of a memory space until @p jet_gdb_space_loaded() is called for it.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_02,
 *     LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_01}: For each of the
 *   @p{GDB_SW_BREAKPOINTS} elements of @p gdb_sw_breakpoints, if and only if
 *   its @p used is true and its @p space_id is @p space_id,
 *   @p jet_gdb_space_loading() shall call @p gdb_sw_restore() with it.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_01}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_02}:
 *   @p jet_gdb_space_loading() shall then set the element of
 *   @p gdb_space_loading with the index @p space_id to @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_02}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_03}:
 *   @p jet_gdb_space_loading() shall call @p pok_preemption_disable() before
 *   its first access to @p gdb_sw_breakpoints and @p{__pok_preemption_enable()}
 *   after it has set the element of @p gdb_space_loading.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_01,
 *     HLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_02}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_03}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{GDB_SW_BREAKPOINTS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_01}
 *    1. Set @p bp to the address of @p{gdb_sw_breakpoints[i]}.
 *    2. If @p{bp->used} is true and @p{bp->space_id} is equal to @p{space_id}:
 *       1. Call @p gdb_sw_restore() with the argument @p bp.
 * 3. Set @p{gdb_space_loading[space_id]} to @p{TRUE}.
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_02}
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADING_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - gdb_sw_restore()
 * - @p{__pok_preemption_enable()}
 */
void jet_gdb_space_loading(jet_space_id space_id)
{
    // The GDB partition must not run in between: it uses the same table.
    pok_preemption_disable();
    for (uint32_t i = 0U; i < GDB_SW_BREAKPOINTS; i++)
    {
        const gdb_sw_breakpoint_t* bp = &gdb_sw_breakpoints[i];

        if (bp->used && (bp->space_id == space_id))
        {
            gdb_sw_restore(bp);
        }
    }
    gdb_space_loading[space_id] = TRUE;
    /*
     * Not pok_preemption_enable(): that one calls the scheduler before it turns
     * the interrupts on. This is needed if something has changed for the
     * scheduler, such as a process that is ready to run. Here, only the
     * breakpoints have changed.
     */
    __pok_preemption_enable();
}

/**
 * @funcname jet_gdb_space_loaded
 *
 * @description
 * Writes the software breakpoints of a memory space into its code, after an
 * image was loaded into it (a partition start): those that were there before,
 * and those that GDB has set since jet_gdb_space_loading().
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The memory space.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_space_loading, pok_bool_t[256], Whether an image is being loaded
 *   into a memory space}
 * @row{gdb_sw_breakpoints, gdb_sw_breakpoint_t[64], The software breakpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{bp, gdb_sw_breakpoint_t *, A breakpoint}
 * @row{i, uint32_t, The index of a breakpoint}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_01}: @p jet_gdb_space_loaded()
 *   shall write the software breakpoints of a memory space into its code after
 *   its image was loaded: those set before the load, so that they stay across a
 *   restart of the partition, and those set during the load.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_01,
 *     LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_03}
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_02}: @p jet_gdb_space_loaded()
 *   shall let the GDB server write software breakpoints into the code of the
 *   memory space again.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_02,
 *     LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_01}: For each of the
 *   @p{GDB_SW_BREAKPOINTS} elements of @p gdb_sw_breakpoints, if and only if
 *   its @p used is true and its @p space_id is @p space_id,
 *   @p jet_gdb_space_loaded() shall call @p gdb_sw_write() with it and set its
 *   @p used to the result.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_01}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_02}: Before that,
 *   @p jet_gdb_space_loaded() shall set the element of @p gdb_space_loading
 *   with the index @p space_id to @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_02}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_03}: @p jet_gdb_space_loaded()
 *   shall call @p pok_preemption_disable() before it sets the element of
 *   @p gdb_space_loading and @p{__pok_preemption_enable()} after its last
 *   access to @p gdb_sw_breakpoints.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_01,
 *     HLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_02}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_03}
 * 2. Set @p{gdb_space_loading[space_id]} to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_02}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p{GDB_SW_BREAKPOINTS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_01}
 *    1. Set @p bp to the address of @p{gdb_sw_breakpoints[i]}.
 *    2. If @p{bp->used} is true and @p{bp->space_id} is equal to @p{space_id}:
 *       1. Call @p gdb_sw_write() with the argument @p bp, and store the result
 *          in @p{bp->used}.
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_SPACE_LOADED_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - gdb_sw_write()
 * - @p{__pok_preemption_enable()}
 */
void jet_gdb_space_loaded(jet_space_id space_id)
{
    // The GDB partition must not run in between: it uses the same table.
    pok_preemption_disable();
    gdb_space_loading[space_id] = FALSE;
    for (uint32_t i = 0U; i < GDB_SW_BREAKPOINTS; i++)
    {
        gdb_sw_breakpoint_t* bp = &gdb_sw_breakpoints[i];

        if (bp->used && (bp->space_id == space_id))
        {
            // The code is new: save it again.
            bp->used = gdb_sw_write(bp);
        }
    }
    // Not pok_preemption_enable(), as in jet_gdb_space_loading().
    __pok_preemption_enable();
}

/**
 * @funcname gdb_sw_hide
 *
 * @description
 * Shows GDB the code under the software breakpoints in a copy of memory read.
 * While an image is being loaded into the memory space, there are none in its
 * code.
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The memory space.}
 * @row{addr, uintptr_t, [in] The address of the memory.}
 * @row{mem, uint8_t *, [out] The copy.}
 * @row{len, size_t, [in] Its length.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_space_loading, pok_bool_t[256], Whether an image is being loaded
 *   into a memory space}
 * @row{gdb_sw_breakpoints, gdb_sw_breakpoint_t[64], The software breakpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{bp, const gdb_sw_breakpoint_t *, A breakpoint}
 * @row{byte_addr, uintptr_t, The address of that byte}
 * @row{i, uint32_t, The index of a breakpoint}
 * @row{j, uint32_t, The index of a byte of the breakpoint}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_HIDE_01}: If no image is being loaded into the
 *   memory space, @p gdb_sw_hide() shall show the debugger, in the memory that
 *   it reads, the code under the software breakpoints instead of the
 *   breakpoints.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_HIDE_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_HIDE_02}: If an image is being loaded into the
 *   memory space, @p gdb_sw_hide() shall show the debugger the memory as it is.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_HIDE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_HIDE_01}: If the element of
 *   @p gdb_space_loading with the index @p space_id is false, then for each
 *   byte @p j, less than @p{JA_GDB_BREAKPOINT_SIZE}, of each element of
 *   @p gdb_sw_breakpoints whose @p used is true and whose @p space_id is
 *   @p space_id, if and only if the address of the byte (@p addr of the element
 *   plus @p j) is not less than @p addr and is less than @p addr plus @p len,
 *   @p gdb_sw_hide() shall store @p{saved[j]} of the element in @p mem at the
 *   index of that address minus @p addr.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_HIDE_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_HIDE_02}: If the element of
 *   @p gdb_space_loading with the index @p space_id is true, @p gdb_sw_hide()
 *   shall leave @p mem as it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_HIDE_02}
 *
 * @design
 * 1. If @p{gdb_space_loading[space_id]} is false:
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_HIDE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_HIDE_02}
 *    1. Set @p i to @p{0U}; then while @p i is less than
 *       @p{GDB_SW_BREAKPOINTS}, repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_GDBSERVER_GDB_SW_HIDE_01}
 *       1. Set @p bp to the address of @p{gdb_sw_breakpoints[i]}.
 *       2. Set @p j to @p{0U}; then while @p{bp->used} is true and
 *          @p{bp->space_id} is equal to @p space_id and @p j is less than
 *          @p{JA_GDB_BREAKPOINT_SIZE}, repeat (after each pass: increment
 *          @p j):
 *          1. Set @p byte_addr to @p{bp->addr + j}.
 *          2. If @p byte_addr is greater than or equal to @p addr and
 *             @p{(byte_addr - addr)} is less than @p{len}:
 *             1. Set @p{mem[byte_addr - addr]} to @p{bp->saved[j]}.
 *
 * @calls
 * None.
 */
static void gdb_sw_hide(jet_space_id space_id, uintptr_t addr, uint8_t* mem,
    size_t len)
{
    if (!gdb_space_loading[space_id])
    {
        for (uint32_t i = 0U; i < GDB_SW_BREAKPOINTS; i++)
        {
            const gdb_sw_breakpoint_t* bp = &gdb_sw_breakpoints[i];

            for (uint32_t j = 0U; bp->used && (bp->space_id == space_id)
                && (j < JA_GDB_BREAKPOINT_SIZE); j++)
            {
                uintptr_t byte_addr = bp->addr + j;

                if ((byte_addr >= addr) && ((byte_addr - addr) < len)) {
                    mem[byte_addr - addr] = bp->saved[j];
                }
            }
        }
    }
}

/**
 * @funcname gdb_sw_rewrite
 *
 * @description
 * Keeps the software breakpoints in memory that GDB wrote: the new bytes are
 * saved as the code under them, and the breakpoint goes back. While an image is
 * being loaded into the memory space, there are none in its code.
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The memory space.}
 * @row{addr, uintptr_t, [in] The address of the memory.}
 * @row{mem, uint8_t *, [in,out] The memory written.}
 * @row{len, size_t, [in] Its length.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_space_loading, pok_bool_t[256], Whether an image is being loaded
 *   into a memory space}
 * @row{gdb_sw_breakpoints, gdb_sw_breakpoint_t[64], The software breakpoints}
 * @row{ja_gdb_breakpoint_insn, const uint8_t[1], The breakpoint instruction of
 *   the architecture}
 * @endtable
 *
 * @locals
 * @table
 * @row{bp, gdb_sw_breakpoint_t *, A breakpoint}
 * @row{byte_addr, uintptr_t, The address of that byte}
 * @row{i, uint32_t, The index of a breakpoint}
 * @row{j, uint32_t, The index of a byte of the breakpoint}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_REWRITE_01}: If no image is being loaded into
 *   the memory space, @p gdb_sw_rewrite() shall keep the software breakpoints
 *   in memory that the debugger writes: the new bytes become the code under
 *   them.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_REWRITE_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_SW_REWRITE_02}: If an image is being loaded into
 *   the memory space, @p gdb_sw_rewrite() shall leave the bytes that the
 *   debugger has written as they are.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SW_REWRITE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_REWRITE_01}: If the element of
 *   @p gdb_space_loading with the index @p space_id is false, then for each
 *   byte @p j, less than @p{JA_GDB_BREAKPOINT_SIZE}, of each element of
 *   @p gdb_sw_breakpoints whose @p used is true and whose @p space_id is
 *   @p space_id, if and only if the address of the byte (@p addr of the element
 *   plus @p j) is not less than @p addr and is less than @p addr plus @p len,
 *   @p gdb_sw_rewrite() shall set @p{saved[j]} of the element to the byte of
 *   @p mem at the index of that address minus @p addr, and then replace that
 *   byte of @p mem with @p{ja_gdb_breakpoint_insn[j]}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_REWRITE_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_SW_REWRITE_02}: If the element of
 *   @p gdb_space_loading with the index @p space_id is true,
 *   @p gdb_sw_rewrite() shall leave @p mem and @p gdb_sw_breakpoints as they
 *   are.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SW_REWRITE_02}
 *
 * @design
 * 1. If @p{gdb_space_loading[space_id]} is false:
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_REWRITE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_SW_REWRITE_02}
 *    1. Set @p i to @p{0U}; then while @p i is less than
 *       @p{GDB_SW_BREAKPOINTS}, repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_GDBSERVER_GDB_SW_REWRITE_01}
 *       1. Set @p bp to the address of @p{gdb_sw_breakpoints[i]}.
 *       2. Set @p j to @p{0U}; then while @p{bp->used} is true and
 *          @p{bp->space_id} is equal to @p space_id and @p j is less than
 *          @p{JA_GDB_BREAKPOINT_SIZE}, repeat (after each pass: increment
 *          @p j):
 *          1. Set @p byte_addr to @p{bp->addr + j}.
 *          2. If @p byte_addr is greater than or equal to @p addr and
 *             @p{(byte_addr - addr)} is less than @p{len}:
 *             1. Set @p{bp->saved[j]} to @p{mem[byte_addr - addr]}.
 *             2. Set @p{mem[byte_addr - addr]} to
 *                @p{ja_gdb_breakpoint_insn[j]}.
 *
 * @calls
 * None.
 */
static void gdb_sw_rewrite(jet_space_id space_id, uintptr_t addr,
    uint8_t* mem, size_t len)
{
    if (!gdb_space_loading[space_id])
    {
        for (uint32_t i = 0U; i < GDB_SW_BREAKPOINTS; i++)
        {
            gdb_sw_breakpoint_t* bp = &gdb_sw_breakpoints[i];

            for (uint32_t j = 0U; bp->used && (bp->space_id == space_id)
                && (j < JA_GDB_BREAKPOINT_SIZE); j++)
            {
                uintptr_t byte_addr = bp->addr + j;

                if ((byte_addr >= addr) && ((byte_addr - addr) < len))
                {
                    bp->saved[j] = mem[byte_addr - addr];
                    mem[byte_addr - addr] = ja_gdb_breakpoint_insn[j];
                }
            }
        }
    }
}

/***********************************************************************
 * Serial line.
 */

/**
 * @funcname gdb_put_chars
 *
 * @description
 * Sends characters to GDB (the debug console).
 *
 * @params
 * @table
 * @row{s, const char *, [in] The characters.}
 * @row{len, size_t, [in] Their number.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PUT_CHARS_01}: @p gdb_put_chars() shall send
 *   characters to the debugger over the debug console.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PUT_CHARS_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PUT_CHARS_01}: @p gdb_put_chars() shall call
 *   @p pok_cons_write_1() once with @p s and @p len.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PUT_CHARS_01}
 *
 * @design
 * 1. Call @p pok_cons_write_1() with the arguments @p s and @p len.
 *    @llrref{LLRQ_GDBSERVER_GDB_PUT_CHARS_01}
 *
 * @calls
 * - pok_cons_write_1()
 */
static void gdb_put_chars(const char* s, size_t len)
{
    (void) pok_cons_write_1(s, len);
}

/**
 * @funcname gdb_get_char
 *
 * @description
 * Reads the next character from GDB (or the one read ahead).
 *
 * @return The character.
 *
 * @globals
 * @table
 * @row{gdb_pushback, int32_t, A character read ahead, or -1}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, int32_t, The character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_GET_CHAR_01}: @p gdb_get_char() shall give the
 *   next character from the debugger, starting with one that was read ahead.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_GET_CHAR_01, LLRQ_GDBSERVER_GDB_GET_CHAR_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_CHAR_01}: If @p gdb_pushback is not less than
 *   0, @p gdb_get_char() shall return it and set @p gdb_pushback to -1, without
 *   calling @p getchar2().
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_CHAR_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_CHAR_02}: If @p gdb_pushback is less than 0,
 *   @p gdb_get_char() shall return the result of @p getchar2().
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_CHAR_01}
 *
 * @design
 * 1. Set @p c to @p gdb_pushback. @llrref{LLRQ_GDBSERVER_GDB_GET_CHAR_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_CHAR_02}
 * 2. If @p c is greater than or equal to @p 0:
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_CHAR_01}
 *    1. Set @p gdb_pushback to @p -1.
 * 3. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_GET_CHAR_02}
 *    1. Call @p getchar2(), and store the result in @p c.
 * 4. Return @p c. @llrref{LLRQ_GDBSERVER_GDB_GET_CHAR_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_CHAR_02}
 *
 * @calls
 * - getchar2()
 */
static int32_t gdb_get_char(void)
{
    int32_t c = gdb_pushback;

    if (c >= 0) {
        gdb_pushback = -1;
    } else {
        c = getchar2();
    }

    return c;
}

/**
 * @funcname gdb_hex_value
 *
 * @description
 * Returns the value of a hex digit.
 *
 * @params
 * @table
 * @row{c, int32_t, [in] The character.}
 * @endtable
 *
 * @return 0-15, or -1 if it isn't a hex digit.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, int32_t, The value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_HEX_VALUE_01}: @p gdb_hex_value() shall give the
 *   value of a hexadecimal digit of the protocol, or -1 for another character.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_HEX_VALUE_01,
 *     LLRQ_GDBSERVER_GDB_HEX_VALUE_02, LLRQ_GDBSERVER_GDB_HEX_VALUE_03,
 *     LLRQ_GDBSERVER_GDB_HEX_VALUE_04}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_HEX_VALUE_01}: If @p c is from @p{'0'} to
 *   @p{'9'}, @p gdb_hex_value() shall return @p c minus @p{'0'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HEX_VALUE_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_HEX_VALUE_02}: If @p c is from @p{'a'} to
 *   @p{'f'}, @p gdb_hex_value() shall return @p c minus @p{'a'} plus 10.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HEX_VALUE_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_HEX_VALUE_03}: If @p c is from @p{'A'} to
 *   @p{'F'}, @p gdb_hex_value() shall return @p c minus @p{'A'} plus 10.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HEX_VALUE_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_HEX_VALUE_04}: If @p c is not from @p{'0'} to
 *   @p{'9'}, not from @p{'a'} to @p{'f'} and not from @p{'A'} to @p{'F'},
 *   @p gdb_hex_value() shall return -1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HEX_VALUE_01}
 *
 * @design
 * 1. Set @p value to @p -1. @llrref{LLRQ_GDBSERVER_GDB_HEX_VALUE_04}
 * 2. If @p c is greater than or equal to @p{(int32_t)'0'} and @p c is less than
 *    or equal to @p{(int32_t)'9'}: @llrref{LLRQ_GDBSERVER_GDB_HEX_VALUE_01}
 *    1. Set @p value to @p{c - (int32_t)'0'}.
 * 3. Otherwise, if @p c is greater than or equal to @p{(int32_t)'a'} and @p c
 *    is less than or equal to @p{(int32_t)'f'}:
 *    @llrref{LLRQ_GDBSERVER_GDB_HEX_VALUE_02}
 *    1. Set @p value to @p{(c - (int32_t)'a') + 10}.
 * 4. Otherwise, if @p c is greater than or equal to @p{(int32_t)'A'} and @p c
 *    is less than or equal to @p{(int32_t)'F'}:
 *    @llrref{LLRQ_GDBSERVER_GDB_HEX_VALUE_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_HEX_VALUE_04}
 *    1. Set @p value to @p{(c - (int32_t)'A') + 10}.
 * 5. Return @p value. @llrref{LLRQ_GDBSERVER_GDB_HEX_VALUE_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_HEX_VALUE_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_HEX_VALUE_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_HEX_VALUE_04}
 *
 * @calls
 * None.
 */
static int32_t gdb_hex_value(int32_t c)
{
    int32_t value = -1;

    if ((c >= (int32_t)'0') && (c <= (int32_t)'9')) {
        value = c - (int32_t)'0';
    } else if ((c >= (int32_t)'a') && (c <= (int32_t)'f')) {
        value = (c - (int32_t)'a') + 10;
    } else if ((c >= (int32_t)'A') && (c <= (int32_t)'F')) {
        value = (c - (int32_t)'A') + 10;
    } else {
        // Not a digit.
    }

    return value;
}

/**
 * @funcname gdb_get_packet_data
 *
 * @description
 * Reads a packet's data after its $, up to # and the checksum, and acknowledges
 * it (+, or - if it is bad or too long); a $ restarts the packet.
 *
 * @return TRUE if a good packet was received.
 *
 * @globals
 * @table
 * @row{gdb_in, char[4097], The packet received}
 * @row{gdb_in_len, size_t, The length of the packet received}
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, int32_t, The character read}
 * @row{checksum, int32_t, The checksum received}
 * @row{end, pok_bool_t, Whether # was read}
 * @row{high, int32_t, The first checksum digit}
 * @row{len, size_t, The length of the data}
 * @row{low, int32_t, The second checksum digit}
 * @row{overflow, pok_bool_t, Whether the data is too long}
 * @row{received, pok_bool_t, Whether the packet is good}
 * @row{sum, uint8_t, The checksum of the data}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01}: If the data of a packet up
 *   to its @p{'#'} fits in the buffer and its checksum is right,
 *   @p gdb_get_packet_data() shall keep the data, acknowledge the packet with
 *   @p{'+'} and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01,
 *     LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03,
 *     LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_05,
 *     LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_06}
 * - @hlrid{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_02}: @p gdb_get_packet_data()
 *   shall start the packet again at a @p{'$'} in its data.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_02}
 * - @hlrid{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}: If the data of a packet is
 *   too long or its checksum is wrong, @p gdb_get_packet_data() shall
 *   acknowledge the packet with @p{'-'} and return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01,
 *     LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03,
 *     LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_04,
 *     LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_05,
 *     LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_07}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01}: @p gdb_get_packet_data()
 *   shall read characters with @p gdb_get_char() until one of them is @p{'#'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01,
 *     HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_02}: If a character read is
 *   @p{'$'}, @p gdb_get_packet_data() shall start again: with no data, the sum
 *   0 and no overflow.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}: If a character read is
 *   neither @p{'#'} nor @p{'$'} and fewer than @p{GDB_PACKET_SIZE} characters
 *   of data are stored, @p gdb_get_packet_data() shall add it to the sum,
 *   modulo 256, and store it at the next index of @p gdb_in.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01,
 *     HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_04}: If a character read is
 *   neither @p{'#'} nor @p{'$'} and @p{GDB_PACKET_SIZE} characters of data are
 *   stored, @p gdb_get_packet_data() shall add it to the sum, modulo 256, and
 *   note an overflow, without storing it.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_05}: After the @p{'#'},
 *   @p gdb_get_packet_data() shall read two characters with @p gdb_get_char()
 *   and take their values (@p gdb_hex_value()) as the high and the low digit of
 *   the checksum.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01,
 *     HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_06}: If there is no overflow,
 *   both values are not less than 0 and the high value times 16 plus the low
 *   value is the sum, @p gdb_get_packet_data() shall store @p{'\0'} after the
 *   data in @p gdb_in, set @p gdb_in_len to the length of the data and
 *   @p gdb_in_pos to 0, call @p gdb_put_chars() with @p{"+"} and 1, and return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_07}: If there is an overflow, or
 *   one of the two values is less than 0, or the high value times 16 plus the
 *   low value is not the sum, @p gdb_get_packet_data() shall call
 *   @p gdb_put_chars() with @p{"-"} and 1, and return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}
 *
 * @design
 * 1. Set @p len to @p{0U}. @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}
 * 2. Set @p sum to @p{0U}. @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}
 * 3. Set @p overflow to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_06}
 * 4. Set @p end to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01}
 * 5. Set @p received to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_07}
 * 6. While @p end is false: @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_04}
 *    1. Call @p gdb_get_char(), and store the result in @p c.
 *    2. If @p c is equal to @p{(int32_t)'#'}:
 *       @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_01}
 *       1. Set @p end to @p{TRUE}.
 *    3. Otherwise, if @p c is equal to @p{(int32_t)'$'}:
 *       @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_02}
 *       1. Set @p len to @p{0U}.
 *       2. Set @p sum to @p{0U}.
 *       3. Set @p overflow to @p{FALSE}.
 *    4. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03},
 *       @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_04}
 *       1. Set @p sum to @p{(uint8_t)(sum + (uint8_t)c)}.
 *       2. If @p len is less than @p{GDB_PACKET_SIZE}:
 *          @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_03}
 *          1. Set @p{gdb_in[len]} to @p{(char)c}.
 *          2. Increment @p len.
 *       3. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_04}
 *          1. Set @p overflow to @p{TRUE}.
 * 7. Call @p gdb_hex_value() with the argument @p gdb_get_char(), and store the
 *    result in @p high. @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_05}
 * 8. Call @p gdb_hex_value() with the argument @p gdb_get_char(), and store the
 *    result in @p low. @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_05}
 * 9. Set @p checksum to @p{(high * 16) + low}.
 *    @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_05}
 * 10. If @p overflow is false and @p high is greater than or equal to @p 0 and
 *     @p low is greater than or equal to @p 0 and @p checksum is equal to
 *     @p{(int32_t)sum}: @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_06}
 *     1. Set @p{gdb_in[len]} to @p{'\0'}.
 *     2. Set @p gdb_in_len to @p len.
 *     3. Set @p gdb_in_pos to @p{0U}.
 *     4. Call @p gdb_put_chars() with the arguments @p{"+"} and @p{1U}.
 *     5. Set @p received to @p{TRUE}.
 * 11. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_07}
 *     1. Call @p gdb_put_chars() with the arguments @p{"-"} and @p{1U}.
 * 12. Return @p received. @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_06},
 *     @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_DATA_07}
 *
 * @calls
 * - gdb_get_char()
 * - gdb_hex_value()
 * - gdb_put_chars()
 */
static pok_bool_t gdb_get_packet_data(void)
{
    size_t len = 0U;
    uint8_t sum = 0U;
    pok_bool_t overflow = FALSE;
    pok_bool_t end = FALSE;
    pok_bool_t received = FALSE;

    while (!end)
    {
        int32_t c = gdb_get_char();

        if (c == (int32_t)'#')
        {
            end = TRUE;
        }
        else if (c == (int32_t)'$')
        {
            // A new packet starts: the previous one is lost.
            len = 0U;
            sum = 0U;
            overflow = FALSE;
        }
        else
        {
            sum = (uint8_t)(sum + (uint8_t)c);
            if (len < GDB_PACKET_SIZE)
            {
                gdb_in[len] = (char)c;
                len++;
            }
            else
            {
                overflow = TRUE;
            }
        }
    }

    int32_t high = gdb_hex_value(gdb_get_char());
    int32_t low = gdb_hex_value(gdb_get_char());
    int32_t checksum = (high * 16) + low;

    if (!overflow && (high >= 0) && (low >= 0)
        && (checksum == (int32_t)sum))
    {
        gdb_in[len] = '\0';
        gdb_in_len = len;
        gdb_in_pos = 0U;
        gdb_put_chars("+", 1U);
        received = TRUE;
    }
    else
    {
        gdb_put_chars("-", 1U);
    }

    return received;
}

/**
 * @funcname gdb_get_packet
 *
 * @description
 * Waits for a good packet from GDB, noting Ctrl-C on the way.
 *
 * @globals
 * @table
 * @row{gdb_interrupt_pending, pok_bool_t, Whether GDB sent Ctrl-C}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, int32_t, The character read}
 * @row{received, pok_bool_t, Whether a packet was received}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_GET_PACKET_01}: @p gdb_get_packet() shall wait
 *   for a good packet from the debugger, noting an interrupt request that comes
 *   before it.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_GET_PACKET_01,
 *     LLRQ_GDBSERVER_GDB_GET_PACKET_02, LLRQ_GDBSERVER_GDB_GET_PACKET_03,
 *     LLRQ_GDBSERVER_GDB_GET_PACKET_04}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_01}: @p gdb_get_packet() shall read
 *   characters with @p gdb_get_char() until @p gdb_get_packet_data() returns
 *   true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_02}: If a character read is @p{'$'},
 *   @p gdb_get_packet() shall call @p gdb_get_packet_data() once.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_03}: If a character read is
 *   @p{GDB_CHAR_INTERRUPT}, @p gdb_get_packet() shall set
 *   @p gdb_interrupt_pending to @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_GET_PACKET_04}: If a character read is neither
 *   @p{'$'} nor @p{GDB_CHAR_INTERRUPT}, @p gdb_get_packet() shall read the next
 *   character and leave @p gdb_interrupt_pending as it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_GET_PACKET_01}
 *
 * @design
 * 1. Set @p received to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_01}
 * 2. While @p received is false: @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_01}
 *    1. Call @p gdb_get_char(), and store the result in @p c.
 *    2. If @p c is equal to @p{(int32_t)'$'}:
 *       @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_02}
 *       1. Call @p gdb_get_packet_data(), and store the result in @p received.
 *    3. Otherwise, if @p c is equal to @p{GDB_CHAR_INTERRUPT}:
 *       @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_03},
 *       @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_04}
 *       1. Set @p gdb_interrupt_pending to @p{TRUE}.
 *          @llrref{LLRQ_GDBSERVER_GDB_GET_PACKET_03}
 *
 * @calls
 * - gdb_get_char()
 * - gdb_get_packet_data()
 */
static void gdb_get_packet(void)
{
    pok_bool_t received = FALSE;

    while (!received)
    {
        int32_t c = gdb_get_char();

        if (c == (int32_t)'$') {
            received = gdb_get_packet_data();
        } else if (c == GDB_CHAR_INTERRUPT) {
            gdb_interrupt_pending = TRUE;
        } else {
            // Acknowledgements are ignored here.
        }
    }
}

/**
 * @funcname gdb_wait_ack
 *
 * @description
 * Waits for GDB's acknowledgment of a packet sent; a new packet counts as an
 * acknowledgment (it is read ahead), Ctrl-C is noted.
 *
 * @return The acknowledgment: + or -.
 *
 * @globals
 * @table
 * @row{gdb_interrupt_pending, pok_bool_t, Whether GDB sent Ctrl-C}
 * @row{gdb_pushback, int32_t, A character read ahead, or -1}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, int32_t, The character read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_WAIT_ACK_01}: If the debugger acknowledges a
 *   packet sent with @p{'+'}, or starts a new packet with @p{'$'},
 *   @p gdb_wait_ack() shall return @p{'+'}, keeping the @p{'$'} for the new
 *   packet.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_WAIT_ACK_01, LLRQ_GDBSERVER_GDB_WAIT_ACK_02,
 *     LLRQ_GDBSERVER_GDB_WAIT_ACK_03}
 * - @hlrid{HLRQ_GDBSERVER_GDB_WAIT_ACK_02}: If the debugger answers a packet
 *   sent with @p{'-'}, @p gdb_wait_ack() shall return @p{'-'}.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_WAIT_ACK_01, LLRQ_GDBSERVER_GDB_WAIT_ACK_03}
 * - @hlrid{HLRQ_GDBSERVER_GDB_WAIT_ACK_03}: If an interrupt request comes
 *   before the acknowledgment, @p gdb_wait_ack() shall note it.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_WAIT_ACK_04}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_WAIT_ACK_01}: If a character read with
 *   @p gdb_get_char() is @p{'+'} or @p{'-'}, @p gdb_wait_ack() shall return it.
 *   @traced_from{HLRQ_GDBSERVER_GDB_WAIT_ACK_01,
 *     HLRQ_GDBSERVER_GDB_WAIT_ACK_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_WAIT_ACK_02}: If a character read is @p{'$'},
 *   @p gdb_wait_ack() shall set @p gdb_pushback to it and return @p{'+'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_WAIT_ACK_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_WAIT_ACK_03}: If a character read is none of
 *   @p{'+'}, @p{'-'} and @p{'$'}, @p gdb_wait_ack() shall read the next
 *   character with @p gdb_get_char().
 *   @traced_from{HLRQ_GDBSERVER_GDB_WAIT_ACK_01,
 *     HLRQ_GDBSERVER_GDB_WAIT_ACK_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_WAIT_ACK_04}: If and only if a character read
 *   that is none of @p{'+'}, @p{'-'} and @p{'$'} is @p{GDB_CHAR_INTERRUPT},
 *   @p gdb_wait_ack() shall set @p gdb_interrupt_pending to @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_WAIT_ACK_03}
 *
 * @design
 * 1. Call @p gdb_get_char(), and store the result in @p c.
 *    @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_01}
 * 2. While @p c is not equal to @p{(int32_t)'+'} and @p c is not equal to
 *    @p{(int32_t)'-'}: @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_04}
 *    1. If @p c is equal to @p{(int32_t)'$'}:
 *       @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_02}
 *       1. Set @p gdb_pushback to @p c.
 *       2. Set @p c to @p{(int32_t)'+'}.
 *    2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_03},
 *       @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_04}
 *       1. If @p c is equal to @p{GDB_CHAR_INTERRUPT}:
 *          @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_04}
 *          1. Set @p gdb_interrupt_pending to @p{TRUE}.
 *       2. Call @p gdb_get_char(), and store the result in @p c.
 *          @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_03}
 * 3. Return @p c. @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_WAIT_ACK_02}
 *
 * @calls
 * - gdb_get_char()
 */
static int32_t gdb_wait_ack(void)
{
    int32_t c = gdb_get_char();

    while ((c != (int32_t)'+') && (c != (int32_t)'-'))
    {
        if (c == (int32_t)'$')
        {
            // GDB has sent a packet instead: take that as '+'.
            gdb_pushback = c;
            c = (int32_t)'+';
        }
        else
        {
            if (c == GDB_CHAR_INTERRUPT) {
                gdb_interrupt_pending = TRUE;
            }
            c = gdb_get_char();
        }
    }

    return c;
}

/**
 * @funcname gdb_put_packet
 *
 * @description
 * Sends the reply packet ($data#checksum) until GDB acknowledges it.
 *
 * @globals
 * @table
 * @row{gdb_hex_chars, const char[17], The hex digit characters}
 * @row{gdb_out, char[4097], The packet to send}
 * @row{gdb_out_len, size_t, The length of the packet to send}
 * @endtable
 *
 * @locals
 * @table
 * @row{acked, pok_bool_t, Whether GDB acknowledged it}
 * @row{frame, static char[4100], The packet}
 * @row{i, size_t, The index of a character of the data}
 * @row{len, size_t, The length of the packet}
 * @row{sum, uint8_t, The checksum of the data}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_PUT_PACKET_01}: @p gdb_put_packet() shall send
 *   the reply as a packet, with its checksum, until the debugger acknowledges
 *   it.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_PUT_PACKET_01,
 *     LLRQ_GDBSERVER_GDB_PUT_PACKET_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}: @p gdb_put_packet() shall build a
 *   frame of @p{'$'}, the @p gdb_out_len characters of @p gdb_out, @p{'#'}, and
 *   the two characters of @p gdb_hex_chars for the high and the low 4 bits of
 *   the sum of these characters modulo 256.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_PUT_PACKET_02}: @p gdb_put_packet() shall call
 *   @p gdb_put_chars() with the frame and its length and then
 *   @p gdb_wait_ack(), and do so again until @p gdb_wait_ack() returns @p{'+'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 *
 * @design
 * 1. Set @p len to @p{0U}. @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 2. Set @p sum to @p{0U}. @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 3. Set @p acked to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_02}
 * 4. Set @p{frame[len]} to @p{'$'}. @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 5. Increment @p len. @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 6. Set @p i to @p{0U}; then while @p i is less than @p gdb_out_len, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 *    1. Set @p{frame[len]} to @p{gdb_out[i]}.
 *    2. Increment @p len.
 *    3. Set @p sum to @p{(uint8_t)(sum + (uint8_t)gdb_out[i])}.
 * 7. Set @p{frame[len]} to @p{'#'}. @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 8. Increment @p len. @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 9. Set @p{frame[len]} to @p{gdb_hex_chars[sum >> 4]}.
 *    @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 10. Increment @p len. @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 11. Set @p{frame[len]} to @p{gdb_hex_chars[sum & 0xFU]}.
 *     @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 12. Increment @p len. @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_01}
 * 13. While @p acked is false: @llrref{LLRQ_GDBSERVER_GDB_PUT_PACKET_02}
 *     1. Call @p gdb_put_chars() with the arguments @p frame and @p len.
 *     2. Set @p acked to @p{(gdb_wait_ack() == (int32_t)'+')}.
 *
 * @calls
 * - gdb_put_chars()
 * - gdb_wait_ack()
 */
static void gdb_put_packet(void)
{
    static char frame[GDB_PACKET_SIZE + 4U];
    size_t len = 0U;
    uint8_t sum = 0U;
    pok_bool_t acked = FALSE;

    frame[len] = '$';
    len++;
    for (size_t i = 0U; i < gdb_out_len; i++)
    {
        frame[len] = gdb_out[i];
        len++;
        sum = (uint8_t)(sum + (uint8_t)gdb_out[i]);
    }
    frame[len] = '#';
    len++;
    frame[len] = gdb_hex_chars[sum >> 4];
    len++;
    frame[len] = gdb_hex_chars[sum & 0xFU];
    len++;

    while (!acked)
    {
        gdb_put_chars(frame, len);
        acked = (gdb_wait_ack() == (int32_t)'+');
    }
}

/***********************************************************************
 * Building the reply.
 */

/**
 * @funcname out_reset
 *
 * @description
 * Empties the reply packet.
 *
 * @globals
 * @table
 * @row{gdb_out_len, size_t, The length of the packet to send}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_OUT_RESET_01}: @p out_reset() shall make the reply
 *   packet empty.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_OUT_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_OUT_RESET_01}: @p out_reset() shall set
 *   @p gdb_out_len to 0.
 *   @traced_from{HLRQ_GDBSERVER_OUT_RESET_01}
 *
 * @design
 * 1. Set @p gdb_out_len to @p{0U}. @llrref{LLRQ_GDBSERVER_OUT_RESET_01}
 *
 * @calls
 * None.
 */
static void out_reset(void)
{
    gdb_out_len = 0U;
}

/**
 * @funcname out_char
 *
 * @description
 * Adds a character to the reply packet, if it has room.
 *
 * @params
 * @table
 * @row{c, char, [in] The character.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_out, char[4097], The packet to send}
 * @row{gdb_out_len, size_t, The length of the packet to send}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_OUT_CHAR_01}: @p out_char() shall add a character to
 *   the reply packet while it has room.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_OUT_CHAR_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_OUT_CHAR_01}: If and only if @p gdb_out_len is less
 *   than @p{GDB_PACKET_SIZE}, @p out_char() shall store @p c at
 *   @p{gdb_out[gdb_out_len]} and increment @p gdb_out_len.
 *   @traced_from{HLRQ_GDBSERVER_OUT_CHAR_01}
 *
 * @design
 * 1. If @p gdb_out_len is less than @p{GDB_PACKET_SIZE}:
 *    @llrref{LLRQ_GDBSERVER_OUT_CHAR_01}
 *    1. Set @p{gdb_out[gdb_out_len]} to @p c.
 *    2. Increment @p gdb_out_len.
 *
 * @calls
 * None.
 */
static void out_char(char c)
{
    if (gdb_out_len < GDB_PACKET_SIZE)
    {
        gdb_out[gdb_out_len] = c;
        gdb_out_len++;
    }
}

/**
 * @funcname out_str
 *
 * @description
 * Adds a string to the reply packet.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_OUT_STR_01}: @p out_str() shall add a string to the
 *   reply packet.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_OUT_STR_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_OUT_STR_01}: @p out_str() shall call @p out_char()
 *   with each character of @p s before its @p{'\0'}, in their order.
 *   @traced_from{HLRQ_GDBSERVER_OUT_STR_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p{s[i]} is not equal to @p{'\0'}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_GDBSERVER_OUT_STR_01}
 *    1. Call @p out_char() with the argument @p{s[i]}.
 *
 * @calls
 * - out_char()
 */
static void out_str(const char* s)
{
    for (size_t i = 0U; s[i] != '\0'; i++)
    {
        out_char(s[i]);
    }
}

/**
 * @funcname out_byte
 *
 * @description
 * Adds a byte to the reply packet, as two hex digits.
 *
 * @params
 * @table
 * @row{b, uint8_t, [in] The byte.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_hex_chars, const char[17], The hex digit characters}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_OUT_BYTE_01}: @p out_byte() shall add a byte to the
 *   reply packet as two hexadecimal digits.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_OUT_BYTE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_OUT_BYTE_01}: @p out_byte() shall call @p out_char()
 *   with the character of @p gdb_hex_chars for the high 4 bits of @p b, and
 *   then with the one for its low 4 bits.
 *   @traced_from{HLRQ_GDBSERVER_OUT_BYTE_01}
 *
 * @design
 * 1. Call @p out_char() with the argument @p{gdb_hex_chars[b >> 4]}.
 *    @llrref{LLRQ_GDBSERVER_OUT_BYTE_01}
 * 2. Call @p out_char() with the argument @p{gdb_hex_chars[b & 0xFU]}.
 *    @llrref{LLRQ_GDBSERVER_OUT_BYTE_01}
 *
 * @calls
 * - out_char()
 */
static void out_byte(uint8_t b)
{
    out_char(gdb_hex_chars[b >> 4]);
    out_char(gdb_hex_chars[b & 0xFU]);
}

/**
 * @funcname out_bytes
 *
 * @description
 * Adds bytes to the reply packet, in hex.
 *
 * @params
 * @table
 * @row{data, const uint8_t *, [in] The bytes.}
 * @row{len, size_t, [in] Their number.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_OUT_BYTES_01}: @p out_bytes() shall add bytes to the
 *   reply packet in hexadecimal.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_OUT_BYTES_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_OUT_BYTES_01}: @p out_bytes() shall call
 *   @p out_byte() with each of the @p len bytes of @p data, in their order.
 *   @traced_from{HLRQ_GDBSERVER_OUT_BYTES_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p len, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDBSERVER_OUT_BYTES_01}
 *    1. Call @p out_byte() with the argument @p{data[i]}.
 *
 * @calls
 * - out_byte()
 */
static void out_bytes(const uint8_t* data, size_t len)
{
    for (size_t i = 0U; i < len; i++)
    {
        out_byte(data[i]);
    }
}

/**
 * @funcname out_unavailable
 *
 * @description
 * Adds bytes that can't be read to the reply packet (xx each).
 *
 * @params
 * @table
 * @row{len, size_t, [in] Their number.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_OUT_UNAVAILABLE_01}: @p out_unavailable() shall add
 *   to the reply packet the marks of bytes that cannot be read.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_OUT_UNAVAILABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_OUT_UNAVAILABLE_01}: @p out_unavailable() shall call
 *   @p out_str() with @p{"xx"} @p len times.
 *   @traced_from{HLRQ_GDBSERVER_OUT_UNAVAILABLE_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p len, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDBSERVER_OUT_UNAVAILABLE_01}
 *    1. Call @p out_str() with the argument @p{"xx"}.
 *
 * @calls
 * - out_str()
 */
static void out_unavailable(size_t len)
{
    for (size_t i = 0U; i < len; i++)
    {
        out_str("xx");
    }
}

/**
 * @funcname out_hex
 *
 * @description
 * Adds a number to the reply packet, in hex without leading zeros.
 *
 * @params
 * @table
 * @row{value, uint64_t, [in] The number.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_hex_chars, const char[17], The hex digit characters}
 * @endtable
 *
 * @locals
 * @table
 * @row{digit, uint64_t, The digit}
 * @row{digit_shift, uint32_t, The position of the digit}
 * @row{shift, uint32_t, The position after the digit}
 * @row{started, pok_bool_t, Whether a digit was written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_OUT_HEX_01}: @p out_hex() shall add a number to the
 *   reply packet in hexadecimal, without leading zeros.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_OUT_HEX_01, LLRQ_GDBSERVER_OUT_HEX_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_OUT_HEX_01}: @p out_hex() shall call @p out_char()
 *   with the character of @p gdb_hex_chars for each of the 16 hexadecimal
 *   digits of @p value, from the highest one on, that is not 0, or follows a
 *   digit given before, or is the last digit.
 *   @traced_from{HLRQ_GDBSERVER_OUT_HEX_01}
 * - @llrid{LLRQ_GDBSERVER_OUT_HEX_02}: @p out_hex() shall not call
 *   @p out_char() for a digit of @p value that is 0, has no digit given before
 *   it and is not the last digit.
 *   @traced_from{HLRQ_GDBSERVER_OUT_HEX_01}
 *
 * @design
 * 1. Set @p started to @p{FALSE}. @llrref{LLRQ_GDBSERVER_OUT_HEX_01},
 *    @llrref{LLRQ_GDBSERVER_OUT_HEX_02}
 * 2. Set @p shift to @p{64U}; then while @p shift is greater than @p{0U},
 *    repeat (after each pass: subtract @p{4U} from @p shift):
 *    @llrref{LLRQ_GDBSERVER_OUT_HEX_01}, @llrref{LLRQ_GDBSERVER_OUT_HEX_02}
 *    1. Set @p digit_shift to @p{shift - 4U}.
 *    2. Set @p digit to @p{value >> digit_shift}.
 *    3. Keep only the bits @p{0xFU} of @p digit.
 *    4. If @p digit is not equal to @p{0U} or @p started is true or @p shift is
 *       equal to @p{4U}:
 *       1. Call @p out_char() with the argument @p{gdb_hex_chars[digit]}.
 *          @llrref{LLRQ_GDBSERVER_OUT_HEX_01}
 *       2. Set @p started to @p{TRUE}. @llrref{LLRQ_GDBSERVER_OUT_HEX_01}
 *
 * @calls
 * - out_char()
 */
static void out_hex(uint64_t value)
{
    pok_bool_t started = FALSE;

    for (uint32_t shift = 64U; shift > 0U; shift -= 4U)
    {
        uint32_t digit_shift = shift - 4U;
        uint64_t digit = value >> digit_shift;

        digit &= 0xFU;

        if ((digit != 0U) || started || (shift == 4U))
        {
            out_char(gdb_hex_chars[digit]);
            started = TRUE;
        }
    }
}

/**
 * @funcname out_thread_id
 *
 * @description
 * Adds a thread ID to the reply packet: @p{p<pid>.<tid>}.
 *
 * @params
 * @table
 * @row{t, const gdb_thread_t *, [in] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_OUT_THREAD_ID_01}: @p out_thread_id() shall add a
 *   thread identifier to the reply packet as @p{p<pid>.<tid>}.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_OUT_THREAD_ID_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_OUT_THREAD_ID_01}: @p out_thread_id() shall call, in
 *   this order, @p out_char() with @p{'p'}, @p out_hex() with @p pid of @p t,
 *   @p out_char() with @p{'.'} and @p out_hex() with @p tid of @p t.
 *   @traced_from{HLRQ_GDBSERVER_OUT_THREAD_ID_01}
 *
 * @design
 * 1. Call @p out_char() with the argument @p{'p'}.
 *    @llrref{LLRQ_GDBSERVER_OUT_THREAD_ID_01}
 * 2. Call @p out_hex() with the argument @p{t->pid}.
 *    @llrref{LLRQ_GDBSERVER_OUT_THREAD_ID_01}
 * 3. Call @p out_char() with the argument @p{'.'}.
 *    @llrref{LLRQ_GDBSERVER_OUT_THREAD_ID_01}
 * 4. Call @p out_hex() with the argument @p{t->tid}.
 *    @llrref{LLRQ_GDBSERVER_OUT_THREAD_ID_01}
 *
 * @calls
 * - out_char()
 * - out_hex()
 */
static void out_thread_id(const gdb_thread_t* t)
{
    out_char('p');
    out_hex(t->pid);
    out_char('.');
    out_hex(t->tid);
}

/**
 * @funcname out_print_cb
 *
 * @description
 * The print callback of the partitions' thread descriptions: adds the bytes in
 * hex.
 *
 * @params
 * @table
 * @row{data, const void *, [in] The bytes.}
 * @row{len, size_t, [in] Their number.}
 * @row{cb_data, void *, [in] Not used.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bytes, const uint8_t *, The bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_OUT_PRINT_CB_01}: @p out_print_cb() shall add the
 *   description of a thread, which a partition gives, to the reply packet in
 *   hexadecimal.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_OUT_PRINT_CB_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_OUT_PRINT_CB_01}: @p out_print_cb() shall call
 *   @p out_bytes() once with @p data and @p len.
 *   @traced_from{HLRQ_GDBSERVER_OUT_PRINT_CB_01}
 *
 * @design
 * 1. Set @p bytes to @p data. @llrref{LLRQ_GDBSERVER_OUT_PRINT_CB_01}
 * 2. Call @p out_bytes() with the arguments @p bytes and @p len.
 *    @llrref{LLRQ_GDBSERVER_OUT_PRINT_CB_01}
 *
 * @calls
 * - out_bytes()
 */
static void out_print_cb(const void* data, size_t len, void* cb_data)
{
    const uint8_t* bytes = data;

    (void) cb_data;
    out_bytes(bytes, len);
}

/***********************************************************************
 * Parsing the packet.
 */

/**
 * @funcname in_peek
 *
 * @description
 * Returns the next character of the packet received, without reading it.
 *
 * @return The character, or NUL at the end.
 *
 * @globals
 * @table
 * @row{gdb_in, char[4097], The packet received}
 * @row{gdb_in_len, size_t, The length of the packet received}
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_IN_PEEK_01}: If characters of the packet received
 *   remain, @p in_peek() shall return the next one without reading it.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_IN_PEEK_01}
 * - @hlrid{HLRQ_GDBSERVER_IN_PEEK_02}: If no character of the packet received
 *   remains, @p in_peek() shall return @p{'\0'}.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_IN_PEEK_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_IN_PEEK_01}: If @p gdb_in_pos is less than
 *   @p gdb_in_len, @p in_peek() shall return @p{gdb_in[gdb_in_pos]}.
 *   @traced_from{HLRQ_GDBSERVER_IN_PEEK_01}
 * - @llrid{LLRQ_GDBSERVER_IN_PEEK_02}: If @p gdb_in_pos is not less than
 *   @p gdb_in_len, @p in_peek() shall return @p{'\0'}.
 *   @traced_from{HLRQ_GDBSERVER_IN_PEEK_02}
 *
 * @design
 * 1. If @p gdb_in_pos is less than @p gdb_in_len:
 *    @llrref{LLRQ_GDBSERVER_IN_PEEK_01}
 *    1. Return @p{gdb_in[gdb_in_pos]}.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_IN_PEEK_02}
 *    1. Return @p{'\0'}.
 *
 * @calls
 * None.
 */
static char in_peek(void)
{
    if (gdb_in_pos < gdb_in_len) {
        return gdb_in[gdb_in_pos];
    } else {
        return '\0';
    }
}

/**
 * @funcname in_skip
 *
 * @description
 * Skips the next character of the packet received.
 *
 * @globals
 * @table
 * @row{gdb_in_len, size_t, The length of the packet received}
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_IN_SKIP_01}: @p in_skip() shall skip the next
 *   character of the packet received.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_IN_SKIP_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_IN_SKIP_01}: If and only if @p gdb_in_pos is less
 *   than @p gdb_in_len, @p in_skip() shall increment @p gdb_in_pos.
 *   @traced_from{HLRQ_GDBSERVER_IN_SKIP_01}
 *
 * @design
 * 1. If @p gdb_in_pos is less than @p{gdb_in_len}:
 *    @llrref{LLRQ_GDBSERVER_IN_SKIP_01}
 *    1. Increment @p gdb_in_pos.
 *
 * @calls
 * None.
 */
static void in_skip(void)
{
    if (gdb_in_pos < gdb_in_len) {
        gdb_in_pos++;
    }
}

/**
 * @funcname in_expect
 *
 * @description
 * Reads a character of the packet received if it is the one expected.
 *
 * @params
 * @table
 * @row{c, char, [in] The character expected.}
 * @endtable
 *
 * @return TRUE if it was there.
 *
 * @globals
 * @table
 * @row{gdb_in, char[4097], The packet received}
 * @row{gdb_in_len, size_t, The length of the packet received}
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, pok_bool_t, Whether it was there}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_IN_EXPECT_01}: If the next character of the packet
 *   received is @p c, @p in_expect() shall read it and return true.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_IN_EXPECT_01}
 * - @hlrid{HLRQ_GDBSERVER_IN_EXPECT_02}: If no character of the packet received
 *   remains or the next one is not @p c, @p in_expect() shall return false
 *   without reading.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_IN_EXPECT_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_IN_EXPECT_01}: If @p gdb_in_pos is less than
 *   @p gdb_in_len and @p{gdb_in[gdb_in_pos]} is @p c, @p in_expect() shall
 *   increment @p gdb_in_pos and return true.
 *   @traced_from{HLRQ_GDBSERVER_IN_EXPECT_01}
 * - @llrid{LLRQ_GDBSERVER_IN_EXPECT_02}: If @p gdb_in_pos is not less than
 *   @p gdb_in_len, or @p{gdb_in[gdb_in_pos]} is not @p c, @p in_expect() shall
 *   return false and leave @p gdb_in_pos as it is.
 *   @traced_from{HLRQ_GDBSERVER_IN_EXPECT_02}
 *
 * @design
 * 1. Set @p found to
 *    @p{(gdb_in_pos < gdb_in_len) && (gdb_in[gdb_in_pos] == c)}.
 *    @llrref{LLRQ_GDBSERVER_IN_EXPECT_01}, @llrref{LLRQ_GDBSERVER_IN_EXPECT_02}
 * 2. If @p found is true: @llrref{LLRQ_GDBSERVER_IN_EXPECT_01},
 *    @llrref{LLRQ_GDBSERVER_IN_EXPECT_02}
 *    1. Increment @p gdb_in_pos. @llrref{LLRQ_GDBSERVER_IN_EXPECT_01}
 * 3. Return @p found. @llrref{LLRQ_GDBSERVER_IN_EXPECT_01},
 *    @llrref{LLRQ_GDBSERVER_IN_EXPECT_02}
 *
 * @calls
 * None.
 */
static pok_bool_t in_expect(char c)
{
    pok_bool_t found = (gdb_in_pos < gdb_in_len) && (gdb_in[gdb_in_pos] == c);

    if (found) {
        gdb_in_pos++;
    }

    return found;
}

/**
 * @funcname in_prefix
 *
 * @description
 * Reads a string of the packet received if the packet goes on with it.
 *
 * @params
 * @table
 * @row{prefix, const char *, [in] The string.}
 * @endtable
 *
 * @return TRUE if it was there.
 *
 * @globals
 * @table
 * @row{gdb_in, char[4097], The packet received}
 * @row{gdb_in_len, size_t, The length of the packet received}
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, pok_bool_t, Whether it was there}
 * @row{len, size_t, Its length}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_IN_PREFIX_01}: If the packet received continues with
 *   the string @p prefix, @p in_prefix() shall read it and return true.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_IN_PREFIX_01}
 * - @hlrid{HLRQ_GDBSERVER_IN_PREFIX_02}: If the packet received does not
 *   continue with the string @p prefix, @p in_prefix() shall return false
 *   without reading.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_IN_PREFIX_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_IN_PREFIX_01}: If at least as many characters as the
 *   length of @p prefix (@p strlen()) remain from @p gdb_in_pos to
 *   @p gdb_in_len and @p strncmp() returns 0 for them and @p prefix,
 *   @p in_prefix() shall add that length to @p gdb_in_pos and return true.
 *   @traced_from{HLRQ_GDBSERVER_IN_PREFIX_01}
 * - @llrid{LLRQ_GDBSERVER_IN_PREFIX_02}: If fewer characters than the length of
 *   @p prefix remain from @p gdb_in_pos to @p gdb_in_len, or @p strncmp()
 *   returns a value other than 0 for them and @p prefix, @p in_prefix() shall
 *   return false and leave @p gdb_in_pos as it is.
 *   @traced_from{HLRQ_GDBSERVER_IN_PREFIX_02}
 *
 * @design
 * 1. Call @p strlen() with the argument @p prefix, and store the result in
 *    @p len. @llrref{LLRQ_GDBSERVER_IN_PREFIX_01},
 *    @llrref{LLRQ_GDBSERVER_IN_PREFIX_02}
 * 2. Set @p found to
 *    @p{((gdb_in_len - gdb_in_pos) >= len) && (strncmp(&gdb_in[gdb_in_pos],}
 *    @p{prefix, len) == 0)}. @llrref{LLRQ_GDBSERVER_IN_PREFIX_01},
 *    @llrref{LLRQ_GDBSERVER_IN_PREFIX_02}
 * 3. If @p found is true: @llrref{LLRQ_GDBSERVER_IN_PREFIX_01},
 *    @llrref{LLRQ_GDBSERVER_IN_PREFIX_02}
 *    1. Add @p len to @p gdb_in_pos. @llrref{LLRQ_GDBSERVER_IN_PREFIX_01}
 * 4. Return @p found. @llrref{LLRQ_GDBSERVER_IN_PREFIX_01},
 *    @llrref{LLRQ_GDBSERVER_IN_PREFIX_02}
 *
 * @calls
 * - strlen()
 * - strncmp()
 */
static pok_bool_t in_prefix(const char* prefix)
{
    size_t len = strlen(prefix);
    pok_bool_t found = ((gdb_in_len - gdb_in_pos) >= len)
        && (strncmp(&gdb_in[gdb_in_pos], prefix, len) == 0);

    if (found) {
        gdb_in_pos += len;
    }

    return found;
}

/**
 * @funcname in_hex
 *
 * @description
 * Reads a hex number of the packet received.
 *
 * @params
 * @table
 * @row{value, uintptr_t *, [out] Where the number is stored.}
 * @endtable
 *
 * @return TRUE if there were digits and no overflow.
 *
 * @globals
 * @table
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @endtable
 *
 * @locals
 * @table
 * @row{digit, int32_t, The value of the digit}
 * @row{digits, uint32_t, The number of digits}
 * @row{overflow, pok_bool_t, Whether it overflowed}
 * @row{v, uintptr_t, The number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_IN_HEX_01}: If the packet received continues with a
 *   hexadecimal number that fits in an address, @p in_hex() shall read it,
 *   store its value at @p value and return true.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_GDBSERVER_IN_HEX_01, LLRQ_GDBSERVER_IN_HEX_02}
 * - @hlrid{HLRQ_GDBSERVER_IN_HEX_02}: If the packet received continues with no
 *   hexadecimal digit, or with a number that does not fit in an address,
 *   @p in_hex() shall read the digits and return false.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_GDBSERVER_IN_HEX_01, LLRQ_GDBSERVER_IN_HEX_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_IN_HEX_01}: @p in_hex() shall read the hexadecimal
 *   digits from @p gdb_in_pos on (the characters for which @p gdb_hex_value()
 *   of @p in_peek() is not less than 0), advance @p gdb_in_pos past them, and
 *   store at @p value the number that they make, with only its low bits if it
 *   does not fit.
 *   @traced_from{HLRQ_GDBSERVER_IN_HEX_01, HLRQ_GDBSERVER_IN_HEX_02}
 * - @llrid{LLRQ_GDBSERVER_IN_HEX_02}: If there is at least one digit and no
 *   digit is added to a value greater than the largest @p uintptr_t shifted
 *   right by 4 bits, @p in_hex() shall return true.
 *   @traced_from{HLRQ_GDBSERVER_IN_HEX_01}
 * - @llrid{LLRQ_GDBSERVER_IN_HEX_03}: If there is no digit, or a digit is added
 *   to a value greater than the largest @p uintptr_t shifted right by 4 bits,
 *   @p in_hex() shall return false.
 *   @traced_from{HLRQ_GDBSERVER_IN_HEX_02}
 *
 * @design
 * 1. Set @p v to @p{0U}. @llrref{LLRQ_GDBSERVER_IN_HEX_01}
 * 2. Set @p digits to @p{0U}. @llrref{LLRQ_GDBSERVER_IN_HEX_01}
 * 3. Set @p overflow to @p{FALSE}. @llrref{LLRQ_GDBSERVER_IN_HEX_01}
 * 4. Call @p gdb_hex_value() with the argument @p{(int32_t)in_peek()}, and
 *    store the result in @p digit. @llrref{LLRQ_GDBSERVER_IN_HEX_01}
 * 5. While @p digit is greater than or equal to @p 0:
 *    @llrref{LLRQ_GDBSERVER_IN_HEX_01}
 *    1. If @p v is greater than @p{(~(uintptr_t)0U >> 4)}:
 *       @llrref{LLRQ_GDBSERVER_IN_HEX_02}, @llrref{LLRQ_GDBSERVER_IN_HEX_03}
 *       1. Set @p overflow to @p{TRUE}.
 *    2. Set @p v to @p{(v << 4) | (uintptr_t)digit}.
 *    3. Increment @p digits.
 *    4. Increment @p gdb_in_pos.
 *    5. Call @p gdb_hex_value() with the argument @p{(int32_t)in_peek()}, and
 *       store the result in @p digit.
 * 6. Set @p{*value} to @p v. @llrref{LLRQ_GDBSERVER_IN_HEX_01}
 * 7. Return @p{(digits != 0U) && !overflow}. @llrref{LLRQ_GDBSERVER_IN_HEX_02},
 *    @llrref{LLRQ_GDBSERVER_IN_HEX_03}
 *
 * @calls
 * - gdb_hex_value()
 * - in_peek()
 */
static pok_bool_t in_hex(uintptr_t* value)
{
    uintptr_t v = 0U;
    uint32_t digits = 0U;
    pok_bool_t overflow = FALSE;
    int32_t digit = gdb_hex_value((int32_t)in_peek());

    while (digit >= 0)
    {
        if (v > (~(uintptr_t)0U >> 4)) {
            overflow = TRUE;
        }
        v = (v << 4) | (uintptr_t)digit;
        digits++;
        gdb_in_pos++;
        digit = gdb_hex_value((int32_t)in_peek());
    }

    *value = v;
    return (digits != 0U) && !overflow;
}

/**
 * @funcname in_bytes
 *
 * @description
 * Reads bytes in hex from the packet received.
 *
 * @params
 * @table
 * @row{data, uint8_t *, [out] Where the bytes are stored.}
 * @row{len, size_t, [in] Their number.}
 * @endtable
 *
 * @return TRUE if they were all there.
 *
 * @globals
 * @table
 * @row{gdb_in, char[4097], The packet received}
 * @row{gdb_in_len, size_t, The length of the packet received}
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @endtable
 *
 * @locals
 * @table
 * @row{high, int32_t, The first digit}
 * @row{i, size_t, The index of the byte}
 * @row{low, int32_t, The second digit}
 * @row{ok, pok_bool_t, Whether they are good so far}
 * @row{value, int32_t, The byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_IN_BYTES_01}: If the packet received continues with
 *   @p len bytes in hexadecimal, @p in_bytes() shall read them into @p data and
 *   return true.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_IN_BYTES_02, LLRQ_GDBSERVER_IN_BYTES_03}
 * - @hlrid{HLRQ_GDBSERVER_IN_BYTES_02}: If fewer than @p len bytes in
 *   hexadecimal remain in the packet received, or a character of one of them is
 *   not a hexadecimal digit, @p in_bytes() shall return false.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_IN_BYTES_01, LLRQ_GDBSERVER_IN_BYTES_02,
 *     LLRQ_GDBSERVER_IN_BYTES_04}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_IN_BYTES_01}: If fewer than 2 times @p len characters
 *   remain from @p gdb_in_pos to @p gdb_in_len, @p in_bytes() shall return
 *   false without reading them.
 *   @traced_from{HLRQ_GDBSERVER_IN_BYTES_02}
 * - @llrid{LLRQ_GDBSERVER_IN_BYTES_02}: If at least 2 times @p len characters
 *   remain, @p in_bytes() shall, for each @p i less than @p len for which
 *   @p gdb_hex_value() is not less than 0 for the next two characters of
 *   @p gdb_in and for those of the bytes before, store at @p{data[i]} the byte
 *   of these two characters (the value of the first times 16 plus the value of
 *   the second) and add 2 to @p gdb_in_pos.
 *   @traced_from{HLRQ_GDBSERVER_IN_BYTES_01, HLRQ_GDBSERVER_IN_BYTES_02}
 * - @llrid{LLRQ_GDBSERVER_IN_BYTES_03}: If at least 2 times @p len characters
 *   remain and @p gdb_hex_value() is not less than 0 for each of the next 2
 *   times @p len characters of @p gdb_in, @p in_bytes() shall return true.
 *   @traced_from{HLRQ_GDBSERVER_IN_BYTES_01}
 * - @llrid{LLRQ_GDBSERVER_IN_BYTES_04}: If @p gdb_hex_value() is less than 0
 *   for one of the two characters of a byte, @p in_bytes() shall return false
 *   without storing that byte or the bytes after it.
 *   @traced_from{HLRQ_GDBSERVER_IN_BYTES_02}
 *
 * @design
 * 1. Set @p ok to @p{(gdb_in_len - gdb_in_pos) >= (2U * len)}.
 *    @llrref{LLRQ_GDBSERVER_IN_BYTES_01}, @llrref{LLRQ_GDBSERVER_IN_BYTES_02},
 *    @llrref{LLRQ_GDBSERVER_IN_BYTES_03}
 * 2. Set @p i to @p{0U}; then while @p ok is true and @p i is less than @p len,
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDBSERVER_IN_BYTES_02}, @llrref{LLRQ_GDBSERVER_IN_BYTES_03},
 *    @llrref{LLRQ_GDBSERVER_IN_BYTES_04}
 *    1. Call @p gdb_hex_value() with the argument
 *       @p{(int32_t)gdb_in[gdb_in_pos]}, and store the result in @p high.
 *    2. Call @p gdb_hex_value() with the argument
 *       @p{(int32_t)gdb_in[gdb_in_pos + 1U]}, and store the result in @p low.
 *    3. If @p high is greater than or equal to @p 0 and @p low is greater than
 *       or equal to @p 0: @llrref{LLRQ_GDBSERVER_IN_BYTES_02}
 *       1. Set @p value to @p{(high * 16) + low}.
 *       2. Set @p{data[i]} to @p{(uint8_t)value}.
 *       3. Add @p{2U} to @p gdb_in_pos.
 *    4. Otherwise: @llrref{LLRQ_GDBSERVER_IN_BYTES_04}
 *       1. Set @p ok to @p{FALSE}.
 * 3. Return @p ok. @llrref{LLRQ_GDBSERVER_IN_BYTES_01},
 *    @llrref{LLRQ_GDBSERVER_IN_BYTES_03}, @llrref{LLRQ_GDBSERVER_IN_BYTES_04}
 *
 * @calls
 * - gdb_hex_value()
 */
static pok_bool_t in_bytes(uint8_t* data, size_t len)
{
    pok_bool_t ok = (gdb_in_len - gdb_in_pos) >= (2U * len);

    for (size_t i = 0U; ok && (i < len); i++)
    {
        int32_t high = gdb_hex_value((int32_t)gdb_in[gdb_in_pos]);
        int32_t low = gdb_hex_value((int32_t)gdb_in[gdb_in_pos + 1U]);

        if ((high >= 0) && (low >= 0))
        {
            int32_t value = (high * 16) + low;

            data[i] = (uint8_t)value;
            gdb_in_pos += 2U;
        }
        else
        {
            ok = FALSE;
        }
    }

    return ok;
}

/**
 * @funcname in_id
 *
 * @description
 * Reads a process or thread ID of the packet received (-1 means all).
 *
 * @params
 * @table
 * @row{id, int64_t *, [out] Where the ID is stored.}
 * @endtable
 *
 * @return TRUE if it is good.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ok, pok_bool_t, Whether it is good}
 * @row{value, uintptr_t, The number read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_IN_ID_01}: If the packet received continues with
 *   @p -1 (all) or with a process or thread identifier not greater than
 *   @p{GDB_NO_INDEX}, @p in_id() shall read it, store it at @p id and return
 *   true.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_IN_ID_01, LLRQ_GDBSERVER_IN_ID_03}
 * - @hlrid{HLRQ_GDBSERVER_IN_ID_02}: If the packet received continues with a
 *   @p{'-'} not followed by 1, or with no identifier or one greater than
 *   @p{GDB_NO_INDEX}, @p in_id() shall return false.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_IN_ID_02, LLRQ_GDBSERVER_IN_ID_04}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_IN_ID_01}: If @p in_expect() returns true for
 *   @p{'-'}, and @p in_hex() returns true and gives 1, @p in_id() shall store
 *   -1 at @p id and return true.
 *   @traced_from{HLRQ_GDBSERVER_IN_ID_01}
 * - @llrid{LLRQ_GDBSERVER_IN_ID_02}: If @p in_expect() returns true for
 *   @p{'-'}, and @p in_hex() returns false or gives a value other than 1,
 *   @p in_id() shall store -1 at @p id and return false.
 *   @traced_from{HLRQ_GDBSERVER_IN_ID_02}
 * - @llrid{LLRQ_GDBSERVER_IN_ID_03}: If @p in_expect() returns false for
 *   @p{'-'}, and @p in_hex() returns true and gives a value that is not greater
 *   than @p{GDB_NO_INDEX}, @p in_id() shall store that value at @p id and
 *   return true.
 *   @traced_from{HLRQ_GDBSERVER_IN_ID_01}
 * - @llrid{LLRQ_GDBSERVER_IN_ID_04}: If @p in_expect() returns false for
 *   @p{'-'}, and @p in_hex() returns false or gives a value greater than
 *   @p{GDB_NO_INDEX}, @p in_id() shall store the value that @p in_hex() gives
 *   at @p id and return false.
 *   @traced_from{HLRQ_GDBSERVER_IN_ID_02}
 *
 * @design
 * 1. If @p{in_expect('-')} is true: @llrref{LLRQ_GDBSERVER_IN_ID_01},
 *    @llrref{LLRQ_GDBSERVER_IN_ID_02}
 *    1. Set @p ok to @p{in_hex(&value) && (value == 1U)}.
 *    2. Set @p{*id} to @p -1.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_IN_ID_03},
 *    @llrref{LLRQ_GDBSERVER_IN_ID_04}
 *    1. Set @p ok to @p{in_hex(&value) && (value <= GDB_NO_INDEX)}.
 *    2. Set @p{*id} to @p{(int64_t)value}.
 * 3. Return @p ok. @llrref{LLRQ_GDBSERVER_IN_ID_01},
 *    @llrref{LLRQ_GDBSERVER_IN_ID_02}, @llrref{LLRQ_GDBSERVER_IN_ID_03},
 *    @llrref{LLRQ_GDBSERVER_IN_ID_04}
 *
 * @calls
 * - in_expect()
 * - in_hex()
 */
static pok_bool_t in_id(int64_t* id)
{
    uintptr_t value;
    pok_bool_t ok;

    if (in_expect('-'))
    {
        ok = in_hex(&value) && (value == 1U);
        *id = -1;
    }
    else
    {
        ok = in_hex(&value) && (value <= GDB_NO_INDEX);
        *id = (int64_t)value;
    }

    return ok;
}

/**
 * @funcname in_thread_ref
 *
 * @description
 * Reads a thread reference of the packet received: @p{p<pid>.<tid>},
 * @p{p<pid>} (all its threads) or @p{<tid>}.
 *
 * @params
 * @table
 * @row{ref, gdb_thread_ref_t *, [out] Where the reference is stored.}
 * @endtable
 *
 * @return TRUE if it is good.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ok, pok_bool_t, Whether it is good}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_IN_THREAD_REF_01}: If the packet received continues
 *   with a good thread reference (@p{p<pid>.<tid>}, @p{p<pid>} for all its
 *   threads, or @p{<tid>}), @p in_thread_ref() shall read it into @p ref and
 *   return true.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_IN_THREAD_REF_01,
 *     LLRQ_GDBSERVER_IN_THREAD_REF_03, LLRQ_GDBSERVER_IN_THREAD_REF_04}
 * - @hlrid{HLRQ_GDBSERVER_IN_THREAD_REF_02}: If the packet received continues
 *   with no good thread reference, @p in_thread_ref() shall return false.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_IN_THREAD_REF_01,
 *     LLRQ_GDBSERVER_IN_THREAD_REF_02, LLRQ_GDBSERVER_IN_THREAD_REF_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_IN_THREAD_REF_01}: If @p in_expect() returns false
 *   for @p{'p'}, @p in_thread_ref() shall set @p pid of @p ref to 0 and return
 *   the result of @p in_id() for @p tid of @p ref.
 *   @traced_from{HLRQ_GDBSERVER_IN_THREAD_REF_01,
 *     HLRQ_GDBSERVER_IN_THREAD_REF_02}
 * - @llrid{LLRQ_GDBSERVER_IN_THREAD_REF_02}: If @p in_expect() returns true for
 *   @p{'p'} and @p in_id() returns false for @p pid of @p ref,
 *   @p in_thread_ref() shall set @p tid of @p ref to 0 and return false.
 *   @traced_from{HLRQ_GDBSERVER_IN_THREAD_REF_02}
 * - @llrid{LLRQ_GDBSERVER_IN_THREAD_REF_03}: If @p in_expect() returns true for
 *   @p{'p'}, @p in_id() returns true for @p pid of @p ref and @p in_expect()
 *   returns true for @p{'.'}, @p in_thread_ref() shall return the result of
 *   @p in_id() for @p tid of @p ref.
 *   @traced_from{HLRQ_GDBSERVER_IN_THREAD_REF_01,
 *     HLRQ_GDBSERVER_IN_THREAD_REF_02}
 * - @llrid{LLRQ_GDBSERVER_IN_THREAD_REF_04}: If @p in_expect() returns true for
 *   @p{'p'}, @p in_id() returns true for @p pid of @p ref and @p in_expect()
 *   returns false for @p{'.'}, @p in_thread_ref() shall set @p tid of @p ref to
 *   -1 and return true.
 *   @traced_from{HLRQ_GDBSERVER_IN_THREAD_REF_01}
 *
 * @design
 * 1. Set @p{ref->pid} to @p 0. @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_01},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_02},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_03},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_04}
 * 2. Set @p{ref->tid} to @p 0. @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_01},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_02},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_03},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_04}
 * 3. If @p{in_expect('p')} is true: @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_02},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_03},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_04}
 *    1. Call @p in_id() with the address of @p{ref->pid}, and store the result
 *       in @p ok.
 *    2. If @p ok is true:
 *       1. If @p{in_expect('.')} is true:
 *          @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_03}
 *          1. Call @p in_id() with the address of @p{ref->tid}, and store the
 *             result in @p ok.
 *       2. Otherwise: @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_04}
 *          1. Set @p{ref->tid} to @p -1.
 * 4. Otherwise: @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_01}
 *    1. Call @p in_id() with the address of @p{ref->tid}, and store the result
 *       in @p ok.
 * 5. Return @p ok. @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_01},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_02},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_03},
 *    @llrref{LLRQ_GDBSERVER_IN_THREAD_REF_04}
 *
 * @calls
 * - in_expect()
 * - in_id()
 */
static pok_bool_t in_thread_ref(gdb_thread_ref_t* ref)
{
    pok_bool_t ok;

    ref->pid = 0;
    ref->tid = 0;

    if (in_expect('p'))
    {
        ok = in_id(&ref->pid);
        if (ok)
        {
            if (in_expect('.')) {
                ok = in_id(&ref->tid);
            } else {
                ref->tid = -1; // All threads of the process.
            }
        }
    }
    else
    {
        ok = in_id(&ref->tid);
    }

    return ok;
}

/**
 * @funcname in_has_feature
 *
 * @description
 * Tells whether the rest of the packet received names a feature (in a
 * qSupported list).
 *
 * @params
 * @table
 * @row{feature, const char *, [in] The feature.}
 * @endtable
 *
 * @return TRUE if it is there.
 *
 * @globals
 * @table
 * @row{gdb_in, char[4097], The packet received}
 * @row{gdb_in_len, size_t, The length of the packet received}
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @endtable
 *
 * @locals
 * @table
 * @row{end, size_t, Its end}
 * @row{found, pok_bool_t, Whether it is there}
 * @row{len, size_t, The feature's length}
 * @row{pos, size_t, The position looked at}
 * @row{start, size_t, The start of a feature in the list}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_IN_HAS_FEATURE_01}: If the rest of the packet
 *   received names the feature @p feature in its list of features,
 *   @p in_has_feature() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_IN_HAS_FEATURE_01}
 * - @hlrid{HLRQ_GDBSERVER_IN_HAS_FEATURE_02}: If the rest of the packet
 *   received does not name the feature @p feature, @p in_has_feature() shall
 *   return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_IN_HAS_FEATURE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_IN_HAS_FEATURE_01}: If, after a @p{':'} or a @p{';'}
 *   of @p gdb_in from @p gdb_in_pos on, the characters of the length of
 *   @p feature (@p strlen()) end at or before @p gdb_in_len, @p strncmp()
 *   returns 0 for them and @p feature, and they end at @p gdb_in_len or a
 *   @p{';'} follows them, @p in_has_feature() shall return @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_IN_HAS_FEATURE_01}
 * - @llrid{LLRQ_GDBSERVER_IN_HAS_FEATURE_02}: If, after every @p{':'} and
 *   @p{';'} of @p gdb_in from @p gdb_in_pos on, the characters of the length of
 *   @p feature end after @p gdb_in_len, or @p strncmp() returns a value other
 *   than 0 for them and @p feature, or a character other than @p{';'} follows
 *   them, @p in_has_feature() shall return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_IN_HAS_FEATURE_02}
 *
 * @design
 * 1. Call @p strlen() with the argument @p feature, and store the result in
 *    @p len. @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_01},
 *    @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_02}
 * 2. Set @p found to @p{FALSE}. @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_01},
 *    @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_02}
 * 3. Set @p pos to @p gdb_in_pos. @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_01},
 *    @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_02}
 * 4. While @p pos is less than @p{gdb_in_len}:
 *    @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_01},
 *    @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_02}
 *    1. If @p{gdb_in[pos]} is equal to @p{':'} or @p{gdb_in[pos]} is equal to
 *       @p{';'}:
 *       1. Set @p{start} to @p{pos + 1U}.
 *       2. Set @p end to @p{start + len}.
 *       3. If @p end is less than or equal to @p gdb_in_len and
 *          @p{strncmp(&gdb_in[start], feature, len)} is equal to @p 0 and (@p
 *          end is equal to @p gdb_in_len or @p{gdb_in[end]} is equal to
 *          @p{';'}):
 *          1. Set @p found to @p{TRUE}.
 *             @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_01}
 *    2. Increment @p pos.
 * 5. Return @p found. @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_01},
 *    @llrref{LLRQ_GDBSERVER_IN_HAS_FEATURE_02}
 *
 * @calls
 * - strlen()
 * - strncmp()
 */
static pok_bool_t in_has_feature(const char* feature)
{
    size_t len = strlen(feature);
    pok_bool_t found = FALSE;
    size_t pos = gdb_in_pos;

    // Features are separated by ';' and follow ':'.
    while (pos < gdb_in_len)
    {
        if ((gdb_in[pos] == ':') || (gdb_in[pos] == ';'))
        {
            size_t start = pos + 1U;
            size_t end = start + len;

            if ((end <= gdb_in_len)
                && (strncmp(&gdb_in[start], feature, len) == 0)
                && ((end == gdb_in_len) || (gdb_in[end] == ';')))
            {
                found = TRUE;
            }
        }
        pos++;
    }

    return found;
}

/***********************************************************************
 * Session.
 */

/**
 * @funcname gdb_session_start
 *
 * @description
 * Starts a GDB session at its first packet: no pending stop reply or Ctrl-C, no
 * features, attached to the current process only.
 *
 * @globals
 * @table
 * @row{gdb_current, gdb_thread_t, The thread that stopped the system}
 * @row{gdb_hwbreak_feature, pok_bool_t, Whether GDB supports hwbreak stop
 *   replies}
 * @row{gdb_interrupt_pending, pok_bool_t, Whether GDB sent Ctrl-C}
 * @row{gdb_session, pok_bool_t, Whether a GDB session is open}
 * @row{gdb_stop_reply_pending, pok_bool_t, Whether a stop reply is owed to GDB}
 * @row{gdb_swbreak_feature, pok_bool_t, Whether GDB supports swbreak stop
 *   replies}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SESSION_START_01}: @p gdb_session_start() shall
 *   start a session of the debugger at its first packet: no stop reply owed, no
 *   interrupt pending, no stop reason features, and the debugger attached to
 *   the current process only.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SESSION_START_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SESSION_START_01}: @p gdb_session_start() shall
 *   set @p gdb_session to @p{TRUE} and @p gdb_stop_reply_pending,
 *   @p gdb_interrupt_pending, @p gdb_swbreak_feature and @p gdb_hwbreak_feature
 *   to @p{FALSE}, and then call @p gdb_detach_all() and @p gdb_attach() with
 *   @p gdb_current.pid.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SESSION_START_01}
 *
 * @design
 * 1. Set @p gdb_session to @p{TRUE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_START_01}
 * 2. Set @p gdb_stop_reply_pending to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_START_01}
 * 3. Set @p gdb_interrupt_pending to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_START_01}
 * 4. Set @p gdb_swbreak_feature to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_START_01}
 * 5. Set @p gdb_hwbreak_feature to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_START_01}
 * 6. Call @p gdb_detach_all(). @llrref{LLRQ_GDBSERVER_GDB_SESSION_START_01}
 * 7. Call @p gdb_attach() with the argument @p gdb_current.pid.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_START_01}
 *
 * @calls
 * - gdb_detach_all()
 * - gdb_attach()
 */
static void gdb_session_start(void)
{
    gdb_session = TRUE;
    gdb_stop_reply_pending = FALSE;
    gdb_interrupt_pending = FALSE;
    gdb_swbreak_feature = FALSE;
    gdb_hwbreak_feature = FALSE;
    gdb_detach_all();
    gdb_attach(gdb_current.pid);
}

/**
 * @funcname gdb_session_end
 *
 * @description
 * Ends the GDB session: removes the breakpoints and watchpoints, detaches from
 * every process and cancels a pending step.
 *
 * @globals
 * @table
 * @row{gdb_interrupt_pending, pok_bool_t, Whether GDB sent Ctrl-C}
 * @row{gdb_session, pok_bool_t, Whether a GDB session is open}
 * @row{gdb_step_cancelled, pok_bool_t, Whether the pending step was cancelled}
 * @row{gdb_stop_reply_pending, pok_bool_t, Whether a stop reply is owed to GDB}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SESSION_END_01}: @p gdb_session_end() shall end
 *   the session of the debugger: remove all its breakpoints and watchpoints,
 *   detach it from every process and cancel a step in progress.
 *   @traced_from{SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SESSION_END_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SESSION_END_01}: @p gdb_session_end() shall call,
 *   in this order, @p gdb_sw_remove_all(), @p ja_gdb_hw_remove_all() and
 *   @p gdb_detach_all(), and then set @p gdb_session, @p gdb_stop_reply_pending
 *   and @p gdb_interrupt_pending to @p{FALSE} and @p gdb_step_cancelled to
 *   @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SESSION_END_01}
 *
 * @design
 * 1. Call @p gdb_sw_remove_all(). @llrref{LLRQ_GDBSERVER_GDB_SESSION_END_01}
 * 2. Call @p ja_gdb_hw_remove_all(). @llrref{LLRQ_GDBSERVER_GDB_SESSION_END_01}
 * 3. Call @p gdb_detach_all(). @llrref{LLRQ_GDBSERVER_GDB_SESSION_END_01}
 * 4. Set @p gdb_session to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_END_01}
 * 5. Set @p gdb_stop_reply_pending to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_END_01}
 * 6. Set @p gdb_interrupt_pending to @p{FALSE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_END_01}
 * 7. Set @p gdb_step_cancelled to @p{TRUE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SESSION_END_01}
 *
 * @calls
 * - gdb_sw_remove_all()
 * - ja_gdb_hw_remove_all()
 * - gdb_detach_all()
 */
static void gdb_session_end(void)
{
    gdb_sw_remove_all();
    ja_gdb_hw_remove_all();
    gdb_detach_all();
    gdb_session = FALSE;
    gdb_stop_reply_pending = FALSE;
    gdb_interrupt_pending = FALSE;
    // A step in progress: ignore its trap.
    gdb_step_cancelled = TRUE;
}

/***********************************************************************
 * Packets.
 */

/**
 * @funcname gdb_out_stop_reply
 *
 * @description
 * Writes the stop reply: the signal, the thread, its frame pointer, stack
 * pointer and PC, and the reason (breakpoint or watchpoint); GDB is then
 * attached to the thread's process.
 *
 * @globals
 * @table
 * @row{gdb_current, gdb_thread_t, The thread that stopped the system}
 * @row{gdb_hwbreak_feature, pok_bool_t, Whether GDB supports hwbreak stop
 *   replies}
 * @row{gdb_stop_addr, uintptr_t, The address of the watchpoint that stopped the
 *   system}
 * @row{gdb_stop_ctx, interrupt_frame *, The registers of the stopped context}
 * @row{gdb_stop_reason, jet_gdb_stop_reason_e, Why the system stopped}
 * @row{gdb_stop_signal, uint32_t, The signal of the stop}
 * @row{gdb_swbreak_feature, pok_bool_t, Whether GDB supports swbreak stop
 *   replies}
 * @endtable
 *
 * @locals
 * @table
 * @row{expedited, static const uint32_t[3], The registers sent with the reply}
 * @row{i, uint32_t, The index of a register in expedited}
 * @row{regno, uint32_t, The register}
 * @row{value, uint8_t[16], The value of a register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}: @p gdb_out_stop_reply() shall
 *   tell the debugger why and where the module stopped: the signal, the thread,
 *   its frame pointer, stack pointer and program counter, and a breakpoint or
 *   watchpoint (with its address) as the reason; and attach the debugger to the
 *   thread's process.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01,
 *     LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_02,
 *     LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_03,
 *     LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_04,
 *     LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_05,
 *     LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_06,
 *     LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_07}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}: @p gdb_out_stop_reply() shall
 *   call, in this order, @p out_char() with @p{'T'}, @p out_byte() with
 *   @p gdb_stop_signal, @p out_str() with @p{"thread:"}, @p out_thread_id()
 *   with the address of @p gdb_current, and @p out_char() with @p{';'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_02}: For each of
 *   @p{JA_GDB_REG_FP}, @p{JA_GDB_REG_SP} and @p{JA_GDB_REG_PC}, in this order,
 *   if and only if @p ja_gdb_register_get() returns true for @p gdb_stop_ctx,
 *   NULL, the register and a buffer, @p gdb_out_stop_reply() shall call
 *   @p out_byte() with the number of the register, @p out_char() with @p{':'},
 *   @p out_bytes() with the buffer and the result of @p ja_gdb_register_size()
 *   for the register, and @p out_char() with @p{';'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_03}: If @p gdb_stop_reason is
 *   @p{JET_GDB_STOP_SW_BREAKPOINT}, @p gdb_out_stop_reply() shall call
 *   @p out_str() with @p{"swbreak:;"} if and only if @p gdb_swbreak_feature is
 *   true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_04}: If @p gdb_stop_reason is
 *   @p{JET_GDB_STOP_HW_BREAKPOINT}, @p gdb_out_stop_reply() shall call
 *   @p out_str() with @p{"hwbreak:;"} if and only if @p gdb_hwbreak_feature is
 *   true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_05}: If @p gdb_stop_reason is
 *   @p{JET_GDB_STOP_WATCH}, @p{JET_GDB_STOP_RWATCH} or @p{JET_GDB_STOP_AWATCH},
 *   @p gdb_out_stop_reply() shall call @p out_str() with @p{"watch:"},
 *   @p{"rwatch:"} or @p{"awatch:"}, in this order, and then @p out_hex() with
 *   @p gdb_stop_addr and @p out_char() with @p{';'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_06}: If @p gdb_stop_reason is none
 *   of @p{JET_GDB_STOP_SW_BREAKPOINT}, @p{JET_GDB_STOP_HW_BREAKPOINT},
 *   @p{JET_GDB_STOP_WATCH}, @p{JET_GDB_STOP_RWATCH} and
 *   @p{JET_GDB_STOP_AWATCH}, @p gdb_out_stop_reply() shall add nothing for the
 *   reason.
 *   @traced_from{HLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_07}: @p gdb_out_stop_reply() shall
 *   end with a call of @p gdb_attach() with @p gdb_current.pid.
 *   @traced_from{HLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 *
 * @design
 * 1. Call @p out_char() with the argument @p{'T'}.
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * 2. Call @p out_byte() with the argument @p{(uint8_t)gdb_stop_signal}.
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * 3. Call @p out_str() with the argument @p{"thread:"}.
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * 4. Call @p out_thread_id() with the address of @p gdb_current.
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * 5. Call @p out_char() with the argument @p{';'}.
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_01}
 * 6. Set @p i to @p{0U}; then while @p i is less than
 *    @p{(sizeof(expedited) / sizeof(expedited[0]))}, repeat (after each pass:
 *    increment @p i): @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_02}
 *    1. Set @p regno to @p{expedited[i]}.
 *    2. If @p{ja_gdb_register_get(gdb_stop_ctx, NULL, regno, value)} is true:
 *       1. Call @p out_byte() with the argument @p{(uint8_t)regno}.
 *       2. Call @p out_char() with the argument @p{':'}.
 *       3. Call @p out_bytes() with the arguments @p value and
 *          @p{ja_gdb_register_size(regno)}.
 *       4. Call @p out_char() with the argument @p{';'}.
 * 7. Depending on @p{gdb_stop_reason}:
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_06}
 *    1. Case @p{JET_GDB_STOP_SW_BREAKPOINT}:
 *       @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_03}
 *       1. If @p gdb_swbreak_feature is true:
 *          1. Call @p out_str() with the argument @p{"swbreak:;"}.
 *       2. Leave the switch.
 *    2. Case @p{JET_GDB_STOP_HW_BREAKPOINT}:
 *       @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_04}
 *       1. If @p gdb_hwbreak_feature is true:
 *          1. Call @p out_str() with the argument @p{"hwbreak:;"}.
 *       2. Leave the switch.
 *    3. Case @p{JET_GDB_STOP_WATCH}:
 *       @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_05}
 *       1. Call @p out_str() with the argument @p{"watch:"}.
 *       2. Call @p out_hex() with the argument @p gdb_stop_addr.
 *       3. Call @p out_char() with the argument @p{';'}.
 *       4. Leave the switch.
 *    4. Case @p{JET_GDB_STOP_RWATCH}:
 *       @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_05}
 *       1. Call @p out_str() with the argument @p{"rwatch:"}.
 *       2. Call @p out_hex() with the argument @p gdb_stop_addr.
 *       3. Call @p out_char() with the argument @p{';'}.
 *       4. Leave the switch.
 *    5. Case @p{JET_GDB_STOP_AWATCH}:
 *       @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_05}
 *       1. Call @p out_str() with the argument @p{"awatch:"}.
 *       2. Call @p out_hex() with the argument @p gdb_stop_addr.
 *       3. Call @p out_char() with the argument @p{';'}.
 *       4. Leave the switch.
 *    6. Otherwise (default): @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_06}
 *       1. Leave the switch.
 * 8. Call @p gdb_attach() with the argument @p gdb_current.pid.
 *    @llrref{LLRQ_GDBSERVER_GDB_OUT_STOP_REPLY_07}
 *
 * @calls
 * - out_char()
 * - out_byte()
 * - out_str()
 * - out_thread_id()
 * - ja_gdb_register_get()
 * - out_bytes()
 * - ja_gdb_register_size()
 * - out_hex()
 * - gdb_attach()
 */
static void gdb_out_stop_reply(void)
{
    uint8_t value[JA_GDB_REGISTER_SIZE_MAX];
    static const uint32_t expedited[] = {
        JA_GDB_REG_FP, JA_GDB_REG_SP, JA_GDB_REG_PC
    };

    out_char('T');
    out_byte((uint8_t)gdb_stop_signal);
    out_str("thread:");
    out_thread_id(&gdb_current);
    out_char(';');

    for (uint32_t i = 0U; i < (sizeof(expedited) / sizeof(expedited[0]));
        i++)
    {
        uint32_t regno = expedited[i];

        if (ja_gdb_register_get(gdb_stop_ctx, NULL, regno, value))
        {
            out_byte((uint8_t)regno);
            out_char(':');
            out_bytes(value, ja_gdb_register_size(regno));
            out_char(';');
        }
    }

    switch (gdb_stop_reason)
    {
    case JET_GDB_STOP_SW_BREAKPOINT:
        if (gdb_swbreak_feature) {
            out_str("swbreak:;");
        }
        break;
    case JET_GDB_STOP_HW_BREAKPOINT:
        if (gdb_hwbreak_feature) {
            out_str("hwbreak:;");
        }
        break;
    case JET_GDB_STOP_WATCH:
        out_str("watch:");
        out_hex(gdb_stop_addr);
        out_char(';');
        break;
    case JET_GDB_STOP_RWATCH:
        out_str("rwatch:");
        out_hex(gdb_stop_addr);
        out_char(';');
        break;
    case JET_GDB_STOP_AWATCH:
        out_str("awatch:");
        out_hex(gdb_stop_addr);
        out_char(';');
        break;
    default:
        // Nothing more to say.
        break;
    }

    // GDB will know this process now.
    gdb_attach(gdb_current.pid);
}

/**
 * @funcname gdb_cmd_supported
 *
 * @description
 * Answers qSupported: the packet size, multiprocess, and the stop reasons GDB
 * supports.
 *
 * @globals
 * @table
 * @row{gdb_hwbreak_feature, pok_bool_t, Whether GDB supports hwbreak stop
 *   replies}
 * @row{gdb_swbreak_feature, pok_bool_t, Whether GDB supports swbreak stop
 *   replies}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}: @p gdb_cmd_supported() shall
 *   answer the debugger's list of features with the packet size, multiprocess,
 *   and the stop reasons that both support.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01,
 *     LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_02, LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}: @p gdb_cmd_supported() shall
 *   set @p gdb_swbreak_feature to the result of @p in_has_feature() for
 *   @p{"swbreak+"} and @p gdb_hwbreak_feature to its result for @p{"hwbreak+"},
 *   and then call @p out_str() with @p{"PacketSize="}, @p out_hex() with
 *   @p{GDB_PACKET_SIZE} and @p out_str() with @p{";multiprocess+"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_02}: If and only if
 *   @p gdb_swbreak_feature is then true, @p gdb_cmd_supported() shall call
 *   @p out_str() with @p{";swbreak+"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_03}: If and only if
 *   @p gdb_hwbreak_feature is then true, @p gdb_cmd_supported() shall call
 *   @p out_str() with @p{";hwbreak+"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}
 *
 * @design
 * 1. Call @p in_has_feature() with the argument @p{"swbreak+"}, and store the
 *    result in @p gdb_swbreak_feature.
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}
 * 2. Call @p in_has_feature() with the argument @p{"hwbreak+"}, and store the
 *    result in @p gdb_hwbreak_feature.
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}
 * 3. Call @p out_str() with the argument @p{"PacketSize="}.
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}
 * 4. Call @p out_hex() with the argument @p{GDB_PACKET_SIZE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}
 * 5. Call @p out_str() with the argument @p{";multiprocess+"}.
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_01}
 * 6. If @p gdb_swbreak_feature is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_02}
 *    1. Call @p out_str() with the argument @p{";swbreak+"}.
 * 7. If @p gdb_hwbreak_feature is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SUPPORTED_03}
 *    1. Call @p out_str() with the argument @p{";hwbreak+"}.
 *
 * @calls
 * - in_has_feature()
 * - out_str()
 * - out_hex()
 */
static void gdb_cmd_supported(void)
{
    gdb_swbreak_feature = in_has_feature("swbreak+");
    gdb_hwbreak_feature = in_has_feature("hwbreak+");

    out_str("PacketSize=");
    out_hex(GDB_PACKET_SIZE);
    out_str(";multiprocess+");
    if (gdb_swbreak_feature) {
        out_str(";swbreak+");
    }
    if (gdb_hwbreak_feature) {
        out_str(";hwbreak+");
    }
}

/**
 * @funcname gdb_cmd_thread_info
 *
 * @description
 * Answers qfThreadInfo and qsThreadInfo: the next threads of the attached
 * processes (m...), or l at the end.
 *
 * @globals
 * @table
 * @row{gdb_list_pid, uint32_t, The process of the thread list being sent}
 * @row{gdb_list_tid, uint32_t, The thread of the thread list being sent}
 * @row{gdb_out_len, size_t, The length of the packet to send}
 * @endtable
 *
 * @locals
 * @table
 * @row{more, pok_bool_t, Whether there are more threads}
 * @row{t, gdb_thread_t, A thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01}: @p gdb_cmd_thread_info()
 *   shall give the debugger the next threads of the processes that it is
 *   attached to, as many as fit in a packet, or the end of the list.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01,
 *     LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_02,
 *     LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_03,
 *     LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_04,
 *     LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_05}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01}: If @p gdb_list_next()
 *   returns false, @p gdb_cmd_thread_info() shall call @p out_char() once with
 *   @p{'l'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_02}: If @p gdb_list_next()
 *   returns true, @p gdb_cmd_thread_info() shall call @p out_char() with
 *   @p{'m'} and then, while there is a next thread and @p gdb_out_len plus 32
 *   is less than @p{GDB_PACKET_SIZE}, call @p out_thread_id() with the thread
 *   @p gdb_list_pid, @p gdb_list_tid if @p gdb_thread_find() returns true for
 *   it, and call @p gdb_list_next() again if @p gdb_out_len plus 32 is still
 *   less than @p{GDB_PACKET_SIZE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_03}: If and only if
 *   @p gdb_out_len is greater than 1 before a thread is added,
 *   @p gdb_cmd_thread_info() shall first call @p out_char() with @p{','}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_04}: If @p gdb_thread_find()
 *   returns false for a thread of the list, @p gdb_cmd_thread_info() shall add
 *   nothing for it.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_05}: If and only if
 *   @p gdb_out_len is 1 after the list, @p gdb_cmd_thread_info() shall call
 *   @p out_reset() and then @p out_char() with @p{'l'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01}
 *
 * @design
 * 1. Call @p gdb_list_next(), and store the result in @p more.
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_02}
 * 2. If @p more is false: @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_01}
 *    1. Call @p out_char() with the argument @p{'l'}.
 * 3. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_05}
 *    1. Call @p out_char() with the argument @p{'m'}.
 *    2. While @p more is true and @p{(gdb_out_len + 32U)} is less than
 *       @p{GDB_PACKET_SIZE}: @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_02},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_03},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_04}
 *       1. If @p{gdb_thread_find(&t, gdb_list_pid, gdb_list_tid)} is true:
 *          @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_02},
 *          @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_04}
 *          1. If @p gdb_out_len is greater than @p{1U}:
 *             @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_03}
 *             1. Call @p out_char() with the argument @p{','}.
 *          2. Call @p out_thread_id() with the address of @p t.
 *             @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_02}
 *       2. Set @p more to
 *          @p{((gdb_out_len + 32U) < GDB_PACKET_SIZE) && gdb_list_next()}.
 *          @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_02}
 *    3. If @p gdb_out_len is equal to @p{1U}:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_INFO_05}
 *       1. Call @p out_reset().
 *       2. Call @p out_char() with the argument @p{'l'}.
 *
 * @calls
 * - gdb_list_next()
 * - out_char()
 * - gdb_thread_find()
 * - out_thread_id()
 * - out_reset()
 */
static void gdb_cmd_thread_info(void)
{
    gdb_thread_t t;
    pok_bool_t more = gdb_list_next();

    if (!more)
    {
        out_char('l');
    }
    else
    {
        out_char('m');
        // A thread id takes at most 21 characters.
        while (more && ((gdb_out_len + 32U) < GDB_PACKET_SIZE))
        {
            if (gdb_thread_find(&t, gdb_list_pid, gdb_list_tid))
            {
                if (gdb_out_len > 1U) {
                    out_char(',');
                }
                out_thread_id(&t);
            }
            more = ((gdb_out_len + 32U) < GDB_PACKET_SIZE)
                && gdb_list_next();
        }

        if (gdb_out_len == 1U)
        {
            // None of the threads left exists: the end of the list.
            out_reset();
            out_char('l');
        }
    }
}

/**
 * @funcname gdb_cmd_thread_extra_info
 *
 * @description
 * Answers qThreadExtraInfo: the partition's name and the thread's description,
 * in hex.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of a character}
 * @row{name, const char *, The partition's name}
 * @row{ref, gdb_thread_ref_t, The thread reference}
 * @row{t, gdb_thread_t, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_THREAD_EXTRA_INFO_01}:
 *   @p gdb_cmd_thread_extra_info() shall give the debugger the name of the
 *   partition and the description of a thread, in hexadecimal.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_THREAD_EXTRA_INFO_01,
 *     LLRQ_GDBSERVER_GDB_CMD_THREAD_EXTRA_INFO_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_THREAD_EXTRA_INFO_01}: If @p in_thread_ref()
 *   returns true and @p gdb_thread_resolve() returns true for the reference,
 *   @p gdb_cmd_thread_extra_info() shall call @p out_byte() with each character
 *   of @p name of the partition of the thread before its @p{'\0'}, at most
 *   @p{MAX_NAME_LENGTH} of them, then @p out_byte() with @p{'.'}, and then the
 *   function @p get_thread_info of @p part_sched_ops of the partition with the
 *   partition, the result of @p gdb_thread_index() for the thread, its
 *   @p part_private, @p{out_print_cb} and NULL.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_THREAD_EXTRA_INFO_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_THREAD_EXTRA_INFO_02}: If @p in_thread_ref()
 *   returns false, or @p gdb_thread_resolve() returns false for the reference,
 *   @p gdb_cmd_thread_extra_info() shall call @p out_str() with @p{"E01"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_THREAD_EXTRA_INFO_01}
 *
 * @design
 * 1. If @p{in_thread_ref(&ref) && gdb_thread_resolve(&t, &ref)} holds:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_EXTRA_INFO_01}
 *    1. Set @p name to @p{t.part->name}.
 *    2. Set @p i to @p{0U}; then while @p i is less than
 *       @p{(size_t)MAX_NAME_LENGTH} and @p{name[i]} is not equal to @p{'\0'},
 *       repeat (after each pass: increment @p i):
 *       1. Call @p out_byte() with the argument @p{(uint8_t)name[i]}.
 *    3. Call @p out_byte() with the argument @p{(uint8_t)'.'}.
 *    4. Call the function @p{t.part->part_sched_ops->get_thread_info} with the
 *       arguments @p t.part, @p{gdb_thread_index(&t)}, @p t.part_private, the
 *       address of @p{out_print_cb} and @p NULL.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_EXTRA_INFO_02}
 *    1. Call @p out_str() with the argument @p{"E01"}.
 *
 * @calls
 * - in_thread_ref()
 * - gdb_thread_resolve()
 * - out_byte()
 * - @p{t.part->part_sched_ops->get_thread_info()} (indirect)
 * - gdb_thread_index()
 * - out_str()
 */
static void gdb_cmd_thread_extra_info(void)
{
    gdb_thread_ref_t ref;
    gdb_thread_t t;

    if (in_thread_ref(&ref) && gdb_thread_resolve(&t, &ref))
    {
        const char* name = t.part->name;

        for (size_t i = 0U; (i < (size_t)MAX_NAME_LENGTH) && (name[i] != '\0');
            i++)
        {
            out_byte((uint8_t)name[i]);
        }
        out_byte((uint8_t)'.');
        t.part->part_sched_ops->get_thread_info(t.part, gdb_thread_index(&t),
            t.part_private, &out_print_cb, NULL);
    }
    else
    {
        out_str("E01");
    }
}

/**
 * @funcname gdb_cmd_query
 *
 * @description
 * Answers the q packets: Supported, fThreadInfo, sThreadInfo, ThreadExtraInfo,
 * Attached, Symbol and C; others get an empty reply.
 *
 * @globals
 * @table
 * @row{gdb_list_pid, uint32_t, The process of the thread list being sent}
 * @row{gdb_list_tid, uint32_t, The thread of the thread list being sent}
 * @row{gdb_selected, gdb_thread_t, The thread that GDB selected (Hg)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_QUERY_01}: @p gdb_cmd_query() shall answer
 *   the query packets: the features, the thread list, the thread descriptions,
 *   whether attached, symbols and the current thread.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_QUERY_01,
 *     LLRQ_GDBSERVER_GDB_CMD_QUERY_02, LLRQ_GDBSERVER_GDB_CMD_QUERY_03,
 *     LLRQ_GDBSERVER_GDB_CMD_QUERY_04, LLRQ_GDBSERVER_GDB_CMD_QUERY_05,
 *     LLRQ_GDBSERVER_GDB_CMD_QUERY_06, LLRQ_GDBSERVER_GDB_CMD_QUERY_07}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_QUERY_02}: @p gdb_cmd_query() shall give an
 *   empty reply to the other query packets.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_QUERY_08}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_QUERY_01}: If @p in_prefix() returns true for
 *   @p{"Supported"}, @p gdb_cmd_query() shall call @p gdb_cmd_supported().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_QUERY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_QUERY_02}: If @p in_prefix() returns true for
 *   @p{"fThreadInfo"}, @p gdb_cmd_query() shall set @p gdb_list_pid to the
 *   result of @p gdb_process_next() for 0 and @p gdb_list_tid to 0, and call
 *   @p gdb_cmd_thread_info().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_QUERY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_QUERY_03}: If @p in_prefix() returns true for
 *   @p{"sThreadInfo"}, @p gdb_cmd_query() shall call @p gdb_cmd_thread_info().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_QUERY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_QUERY_04}: If @p in_prefix() returns true for
 *   @p{"ThreadExtraInfo,"}, @p gdb_cmd_query() shall call
 *   @p gdb_cmd_thread_extra_info().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_QUERY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_QUERY_05}: If @p in_prefix() returns true for
 *   @p{"Attached"}, @p gdb_cmd_query() shall call @p out_char() with @p{'1'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_QUERY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_QUERY_06}: If @p in_prefix() returns true for
 *   @p{"Symbol::"}, @p gdb_cmd_query() shall call @p out_str() with @p{"OK"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_QUERY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_QUERY_07}: If @p in_prefix() returns false
 *   for these six prefixes and true for @p{"C"}, and @p in_peek() then returns
 *   @p{'\0'}, @p gdb_cmd_query() shall call @p out_str() with @p{"QC"} and
 *   @p out_thread_id() with the address of @p gdb_selected.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_QUERY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_QUERY_08}: If @p in_prefix() returns false
 *   for these six prefixes, and it returns false for @p{"C"} or @p in_peek()
 *   does not return @p{'\0'} after it, @p gdb_cmd_query() shall add nothing to
 *   the reply.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_QUERY_02}
 *
 * @design
 * 1. If @p{in_prefix("Supported")} is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_01}
 *    1. Call @p gdb_cmd_supported().
 * 2. Otherwise, if @p{in_prefix("fThreadInfo")} is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_02}
 *    1. Call @p gdb_process_next() with the argument @p{0U}, and store the
 *       result in @p gdb_list_pid.
 *    2. Set @p gdb_list_tid to @p{0U}.
 *    3. Call @p gdb_cmd_thread_info().
 * 3. Otherwise, if @p{in_prefix("sThreadInfo")} is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_03}
 *    1. Call @p gdb_cmd_thread_info().
 * 4. Otherwise, if @p{in_prefix("ThreadExtraInfo,")} is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_04}
 *    1. Call @p gdb_cmd_thread_extra_info().
 * 5. Otherwise, if @p{in_prefix("Attached")} is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_05}
 *    1. Call @p out_char() with the argument @p{'1'}.
 * 6. Otherwise, if @p{in_prefix("Symbol::")} is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_06}
 *    1. Call @p out_str() with the argument @p{"OK"}.
 * 7. Otherwise, if @p{in_prefix("C") && (in_peek() == '\0')} holds:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_07},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_08}
 *    1. Call @p out_str() with the argument @p{"QC"}.
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_07}
 *    2. Call @p out_thread_id() with the address of @p gdb_selected.
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_QUERY_07}
 *
 * @calls
 * - in_prefix()
 * - gdb_cmd_supported()
 * - gdb_process_next()
 * - gdb_cmd_thread_info()
 * - gdb_cmd_thread_extra_info()
 * - out_char()
 * - out_str()
 * - in_peek()
 * - out_thread_id()
 */
static void gdb_cmd_query(void)
{
    if (in_prefix("Supported"))
    {
        gdb_cmd_supported();
    }
    else if (in_prefix("fThreadInfo"))
    {
        gdb_list_pid = gdb_process_next(0U);
        gdb_list_tid = 0U;
        gdb_cmd_thread_info();
    }
    else if (in_prefix("sThreadInfo"))
    {
        gdb_cmd_thread_info();
    }
    else if (in_prefix("ThreadExtraInfo,"))
    {
        gdb_cmd_thread_extra_info();
    }
    else if (in_prefix("Attached"))
    {
        out_char('1'); // Processes exist before GDB attaches to them.
    }
    else if (in_prefix("Symbol::"))
    {
        out_str("OK");
    }
    else if (in_prefix("C") && (in_peek() == '\0'))
    {
        // The thread of the last stop or attach (vAttach).
        out_str("QC");
        out_thread_id(&gdb_selected);
    }
    else
    {
        // Not supported.
    }
}

/**
 * @funcname gdb_cmd_set_thread
 *
 * @description
 * Answers H: Hc is accepted (resuming resumes everything), Hg selects the
 * thread of the register and memory commands.
 *
 * @globals
 * @table
 * @row{gdb_selected, gdb_thread_t, The thread that GDB selected (Hg)}
 * @endtable
 *
 * @locals
 * @table
 * @row{op, char, The operation: c or g}
 * @row{ref, gdb_thread_ref_t, The thread reference}
 * @row{t, gdb_thread_t, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01}: @p gdb_cmd_set_thread() shall
 *   select the thread of the register and memory requests (@p Hg), and accept
 *   the thread for resuming (@p Hc), as the whole module resumes.
 *   @traced_from{SRQ_JET_DBG_004, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01,
 *     LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_02,
 *     LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_03,
 *     LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_04,
 *     LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_05}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01}: If @p in_thread_ref() returns
 *   false after the operation character (@p in_peek(), @p in_skip()),
 *   @p gdb_cmd_set_thread() shall call @p out_str() with @p{"E01"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_02}: If @p in_thread_ref() returns
 *   true and the operation character is @p{'c'}, @p gdb_cmd_set_thread() shall
 *   call @p out_str() with @p{"OK"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_03}: If @p in_thread_ref() returns
 *   true, the operation character is @p{'g'} and @p gdb_thread_resolve()
 *   returns true for the reference, @p gdb_cmd_set_thread() shall set
 *   @p gdb_selected to the thread and call @p out_str() with @p{"OK"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_04}: If @p in_thread_ref() returns
 *   true, the operation character is @p{'g'} and @p gdb_thread_resolve()
 *   returns false for the reference, @p gdb_cmd_set_thread() shall call
 *   @p out_str() with @p{"E01"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_05}: If @p in_thread_ref() returns
 *   true and the operation character is neither @p{'c'} nor @p{'g'},
 *   @p gdb_cmd_set_thread() shall add nothing to the reply.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01}
 *
 * @design
 * 1. Call @p in_peek(), and store the result in @p op.
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_05}
 * 2. Call @p in_skip(). @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_05}
 * 3. If @p{in_thread_ref(&ref)} is false:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_01}
 *    1. Call @p out_str() with the argument @p{"E01"}.
 * 4. Otherwise, if @p op is equal to @p{'c'}:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_02}
 *    1. Call @p out_str() with the argument @p{"OK"}.
 * 5. Otherwise, if @p op is equal to @p{'g'}:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_05}
 *    1. If @p{gdb_thread_resolve(&t, &ref)} is true:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_03}
 *       1. Set @p gdb_selected to @p t.
 *       2. Call @p out_str() with the argument @p{"OK"}.
 *    2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_SET_THREAD_04}
 *       1. Call @p out_str() with the argument @p{"E01"}.
 *
 * @calls
 * - in_peek()
 * - in_skip()
 * - in_thread_ref()
 * - out_str()
 * - gdb_thread_resolve()
 */
static void gdb_cmd_set_thread(void)
{
    gdb_thread_ref_t ref;
    gdb_thread_t t;
    char op = in_peek();

    in_skip();
    if (!in_thread_ref(&ref))
    {
        out_str("E01");
    }
    else if (op == 'c')
    {
        out_str("OK"); // Resuming always resumes the whole system.
    }
    else if (op == 'g')
    {
        if (gdb_thread_resolve(&t, &ref))
        {
            gdb_selected = t;
            out_str("OK");
        }
        else
        {
            out_str("E01");
        }
    }
    else
    {
        // Not supported.
    }
}

/**
 * @funcname gdb_cmd_thread_alive
 *
 * @description
 * Answers T: OK if the thread exists in an attached process.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ref, gdb_thread_ref_t, The thread reference}
 * @row{t, gdb_thread_t, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_01}: If the thread that the
 *   debugger names exists in a process that it is attached to,
 *   @p gdb_cmd_thread_alive() shall answer @p{OK}.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_02}: If the thread that the
 *   debugger names is malformed, does not exist, or is in a process that it is
 *   not attached to, @p gdb_cmd_thread_alive() shall answer @p E01.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_01}: If @p in_thread_ref()
 *   returns true, @p gdb_thread_resolve() returns true for the reference and
 *   @p gdb_is_attached() returns true for @p pid of the thread,
 *   @p gdb_cmd_thread_alive() shall call @p out_str() with @p{"OK"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_02}: If @p in_thread_ref()
 *   returns false, or @p gdb_thread_resolve() returns false for the reference,
 *   or @p gdb_is_attached() returns false for @p pid of the thread,
 *   @p gdb_cmd_thread_alive() shall call @p out_str() with @p{"E01"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_02}
 *
 * @design
 * 1. If @p{in_thread_ref(&ref) && gdb_thread_resolve(&t, &ref) &&}
 *    @p{gdb_is_attached(t.pid)} holds:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_01}
 *    1. Call @p out_str() with the argument @p{"OK"}.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_THREAD_ALIVE_02}
 *    1. Call @p out_str() with the argument @p{"E01"}.
 *
 * @calls
 * - in_thread_ref()
 * - gdb_thread_resolve()
 * - gdb_is_attached()
 * - out_str()
 */
static void gdb_cmd_thread_alive(void)
{
    gdb_thread_ref_t ref;
    gdb_thread_t t;

    if (in_thread_ref(&ref) && gdb_thread_resolve(&t, &ref)
        && gdb_is_attached(t.pid))
    {
        out_str("OK");
    }
    else
    {
        out_str("E01");
    }
}

/**
 * @funcname gdb_cmd_read_registers
 *
 * @description
 * Answers g: the registers of the selected thread (xx for those that can't be
 * read).
 *
 * @globals
 * @table
 * @row{gdb_selected, gdb_thread_t, The thread that GDB selected (Hg)}
 * @endtable
 *
 * @locals
 * @table
 * @row{ctx, const interrupt_frame *, The registers}
 * @row{fp, const jet_fp_store_t *, The FP store}
 * @row{regno, uint32_t, The register}
 * @row{size, size_t, Its size}
 * @row{value, uint8_t[16], The value of a register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_01}:
 *   @p gdb_cmd_read_registers() shall give the debugger the registers of the
 *   selected thread, marking those that cannot be read.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_01,
 *     LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_01}: For each register
 *   @p regno less than @p{JA_GDB_NUM_REGS}, in their order, for which
 *   @p ja_gdb_register_get() returns true for the context of @p gdb_selected
 *   (@p gdb_thread_regs()), its FP store (@p gdb_thread_fp()), @p regno and a
 *   buffer, @p gdb_cmd_read_registers() shall call @p out_bytes() with the
 *   buffer and the result of @p ja_gdb_register_size() for @p regno.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_02}: For each register
 *   @p regno less than @p{JA_GDB_NUM_REGS} for which @p ja_gdb_register_get()
 *   returns false, @p gdb_cmd_read_registers() shall call @p out_unavailable()
 *   with the result of @p ja_gdb_register_size() for @p regno.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_01}
 *
 * @design
 * 1. Call @p gdb_thread_regs() with the address of @p gdb_selected, and store
 *    the result in @p ctx. @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_02}
 * 2. Call @p gdb_thread_fp() with the address of @p gdb_selected, and store the
 *    result in @p fp. @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_02}
 * 3. Set @p regno to @p{0U}; then while @p regno is less than
 *    @p{JA_GDB_NUM_REGS}, repeat (after each pass: increment @p regno):
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_02}
 *    1. Call @p ja_gdb_register_size() with the argument @p regno, and store
 *       the result in @p size.
 *    2. If @p{ja_gdb_register_get(ctx, fp, regno, value)} is true:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_01}
 *       1. Call @p out_bytes() with the arguments @p value and @p size.
 *    3. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_REGISTERS_02}
 *       1. Call @p out_unavailable() with the argument @p size.
 *
 * @calls
 * - gdb_thread_regs()
 * - gdb_thread_fp()
 * - ja_gdb_register_size()
 * - ja_gdb_register_get()
 * - out_bytes()
 * - out_unavailable()
 */
static void gdb_cmd_read_registers(void)
{
    const interrupt_frame* ctx = gdb_thread_regs(&gdb_selected);
    const jet_fp_store_t* fp = gdb_thread_fp(&gdb_selected);
    uint8_t value[JA_GDB_REGISTER_SIZE_MAX];

    for (uint32_t regno = 0U; regno < JA_GDB_NUM_REGS; regno++)
    {
        size_t size = ja_gdb_register_size(regno);

        if (ja_gdb_register_get(ctx, fp, regno, value)) {
            out_bytes(value, size);
        } else {
            out_unavailable(size);
        }
    }
}

/**
 * @funcname gdb_cmd_write_registers
 *
 * @description
 * Answers G: writes the registers of the selected thread (xx keeps a register);
 * only user contexts or the stopped context are written.
 *
 * @globals
 * @table
 * @row{gdb_in_len, size_t, The length of the packet received}
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @row{gdb_registers_changed, pok_bool_t, Whether GDB wrote registers}
 * @row{gdb_selected, gdb_thread_t, The thread that GDB selected (Hg)}
 * @row{gdb_stop_ctx, interrupt_frame *, The registers of the stopped context}
 * @endtable
 *
 * @locals
 * @table
 * @row{ctx, interrupt_frame *, The registers}
 * @row{fp, jet_fp_store_t *, The FP store}
 * @row{ok, pok_bool_t, Whether the packet is good so far}
 * @row{regno, uint32_t, The register}
 * @row{size, size_t, Its size}
 * @row{value, uint8_t[16], The value of a register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01}:
 *   @p gdb_cmd_write_registers() shall write the registers that the debugger
 *   gives into the selected thread, keeping those marked @p{"xx"}, and only
 *   into a user context or the stopped context.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_02,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_04,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_05,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_06,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_07,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_08}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_02}: If the packet gives each
 *   register in hexadecimal or as @p{"xx"}, @p gdb_cmd_write_registers() shall
 *   reply @p{"OK"}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_05,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_07}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03}: If the packet gives a
 *   register that is neither in hexadecimal nor @p{"xx"}, or is too short for
 *   it, @p gdb_cmd_write_registers() shall reply @p{"E01"}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_04,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_06,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_08}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01}: If the context of
 *   @p gdb_selected (@p gdb_thread_regs()) is not NULL, is not @p gdb_stop_ctx
 *   and @p ja_gdb_context_is_user() returns false for it,
 *   @p gdb_cmd_write_registers() shall give NULL to @p ja_gdb_register_set() as
 *   the context.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_02}: If the context of
 *   @p gdb_selected is NULL, or is @p gdb_stop_ctx, or
 *   @p ja_gdb_context_is_user() returns true for it,
 *   @p gdb_cmd_write_registers() shall give it to @p ja_gdb_register_set() as
 *   it is.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03}: For each register
 *   @p regno less than @p{JA_GDB_NUM_REGS}, in their order, while the packet is
 *   good and @p gdb_in_pos is less than @p{gdb_in_len}: if @p in_peek() returns
 *   @p{'x'} and at least 2 times the size of the register
 *   (@p ja_gdb_register_size()) characters remain, @p gdb_cmd_write_registers()
 *   shall add that number to @p gdb_in_pos without writing the register.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01,
 *     HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_04}: If @p in_peek() returns
 *   @p{'x'} for a register and fewer than 2 times its size characters remain,
 *   @p gdb_cmd_write_registers() shall take the packet as bad.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01,
 *     HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_05}: If @p in_peek() does not
 *   return @p{'x'} for a register and @p in_bytes() returns true for a buffer
 *   and its size, @p gdb_cmd_write_registers() shall call
 *   @p ja_gdb_register_set() with the context, the FP store of @p gdb_selected
 *   (@p gdb_thread_fp()), @p regno and the buffer.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01,
 *     HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_06}: If @p in_peek() does not
 *   return @p{'x'} for a register and @p in_bytes() returns false for a buffer
 *   and its size, @p gdb_cmd_write_registers() shall take the packet as bad.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01,
 *     HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_07}: If the packet is good,
 *   @p gdb_cmd_write_registers() shall then set @p gdb_registers_changed to
 *   @p{TRUE} and call @p out_str() once with @p{"OK"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01,
 *     HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_08}: If the packet is bad,
 *   @p gdb_cmd_write_registers() shall then set @p gdb_registers_changed to
 *   @p{TRUE} and call @p out_str() once with @p{"E01"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01,
 *     HLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03}
 *
 * @design
 * 1. Call @p gdb_thread_regs() with the address of @p gdb_selected, and store
 *    the result in @p ctx. @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_02}
 * 2. Call @p gdb_thread_fp() with the address of @p gdb_selected, and store the
 *    result in @p fp. @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_05}
 * 3. If @p ctx is not NULL and @p ctx is not equal to @p gdb_stop_ctx and
 *    @p{ja_gdb_context_is_user(ctx)} is false:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_02}
 *    1. Set @p ctx to @p NULL.
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_01}
 * 4. Set @p ok to @p{TRUE}. @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_07},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_08}
 * 5. Set @p regno to @p{0U}; then while @p ok is true and @p regno is less than
 *    @p{JA_GDB_NUM_REGS} and @p gdb_in_pos is less than @p gdb_in_len, repeat
 *    (after each pass: increment @p regno):
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_06}
 *    1. Call @p ja_gdb_register_size() with the argument @p regno, and store
 *       the result in @p size.
 *    2. If @p in_peek() is equal to @p{'x'}:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_04}
 *       1. Set @p ok to @p{(gdb_in_len - gdb_in_pos) >= (2U * size)}.
 *       2. If @p ok is true:
 *          1. Add @p{2U * size} to @p gdb_in_pos.
 *             @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_03}
 *    3. Otherwise, if @p{in_bytes(value, size)} is true:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_05}
 *       1. Call @p ja_gdb_register_set() with the arguments @p ctx, @p fp,
 *          @p regno and @p value.
 *    4. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_06}
 *       1. Set @p ok to @p{FALSE}.
 * 6. Set @p gdb_registers_changed to @p{TRUE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_07},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_08}
 * 7. If @p ok is true: @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_07}
 *    1. Call @p out_str() with the argument @p{"OK"}.
 * 8. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_REGISTERS_08}
 *    1. Call @p out_str() with the argument @p{"E01"}.
 *
 * @calls
 * - gdb_thread_regs()
 * - gdb_thread_fp()
 * - ja_gdb_context_is_user()
 * - ja_gdb_register_size()
 * - in_peek()
 * - in_bytes()
 * - ja_gdb_register_set()
 * - out_str()
 */
static void gdb_cmd_write_registers(void)
{
    interrupt_frame* ctx = gdb_thread_regs(&gdb_selected);
    jet_fp_store_t* fp = gdb_thread_fp(&gdb_selected);

    if ((ctx != NULL) && (ctx != gdb_stop_ctx)
        && !ja_gdb_context_is_user(ctx))
    {
        ctx = NULL;
    }
    uint8_t value[JA_GDB_REGISTER_SIZE_MAX];
    pok_bool_t ok = TRUE;

    for (uint32_t regno = 0U;
        ok && (regno < JA_GDB_NUM_REGS) && (gdb_in_pos < gdb_in_len);
        regno++)
    {
        size_t size = ja_gdb_register_size(regno);

        if (in_peek() == 'x')
        {
            ok = (gdb_in_len - gdb_in_pos) >= (2U * size);
            if (ok) {
                gdb_in_pos += 2U * size;
            }
        }
        else if (in_bytes(value, size))
        {
            (void) ja_gdb_register_set(ctx, fp, regno, value);
        }
        else
        {
            ok = FALSE;
        }
    }

    gdb_registers_changed = TRUE;
    if (ok) {
        out_str("OK");
    } else {
        out_str("E01");
    }
}

/**
 * @funcname gdb_selected_space
 *
 * @description
 * Returns the memory space of the selected thread.
 *
 * @return The memory space.
 *
 * @globals
 * @table
 * @row{gdb_selected, gdb_thread_t, The thread that GDB selected (Hg)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_SELECTED_SPACE_01}: @p gdb_selected_space() shall
 *   give the memory space of the selected thread.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_SELECTED_SPACE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_SELECTED_SPACE_01}: @p gdb_selected_space() shall
 *   return @p space_id of the partition of @p gdb_selected.
 *   @traced_from{HLRQ_GDBSERVER_GDB_SELECTED_SPACE_01}
 *
 * @design
 * 1. Return @p{gdb_selected.part->space_id}.
 *    @llrref{LLRQ_GDBSERVER_GDB_SELECTED_SPACE_01}
 *
 * @calls
 * None.
 */
static jet_space_id gdb_selected_space(void)
{
    return gdb_selected.part->space_id;
}

/**
 * @funcname gdb_cmd_read_memory
 *
 * @description
 * Answers m: reads memory of the selected thread's space (as much as can be
 * read), with the code under the breakpoints.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{addr, uintptr_t, The address}
 * @row{copy, static uint8_t[GDB_MEMORY_MAX], A copy of the memory}
 * @row{len, uintptr_t, The length asked for}
 * @row{mem, const uint8_t *, The memory, at its kernel address}
 * @row{readable, size_t, The length that can be read}
 * @row{size, size_t, The length read}
 * @row{space_id, jet_space_id, The memory space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01}: @p gdb_cmd_read_memory()
 *   shall give the debugger the memory of the space of the selected thread, as
 *   much of it as can be read, showing the code under the software breakpoints.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01,
 *     LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_02,
 *     LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_03,
 *     LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_04,
 *     LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_05,
 *     LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_06}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01}: If @p in_hex() returns false
 *   for the address, or @p in_expect() returns false for @p{','}, or
 *   @p in_hex() returns false for the length, @p gdb_cmd_read_memory() shall
 *   call @p out_str() with @p{"E01"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_02}: If the packet is good and
 *   the length is less than @p{GDB_MEMORY_MAX}, @p gdb_cmd_read_memory() shall
 *   take the length as the size.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_03}: If @p ja_addr_to_gdb_ro()
 *   returns an address for the address, the size and the result of
 *   @p gdb_selected_space(), @p gdb_cmd_read_memory() shall copy the bytes
 *   there to a buffer with @p memcpy(), call @p gdb_sw_hide() with the space,
 *   the address, the buffer and the size, and then @p out_bytes() with the
 *   buffer and the size.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_04}: If and only if
 *   @p ja_addr_to_gdb_ro() returns NULL and the size is greater than 1,
 *   @p gdb_cmd_read_memory() shall reduce the size to the number of bytes, from
 *   the address on, for each of which @p ja_addr_to_gdb_ro() returns an address
 *   for 1 byte, and call @p ja_addr_to_gdb_ro() again with the address and that
 *   size.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_05}: If the last result of
 *   @p ja_addr_to_gdb_ro() for the address and the size is NULL,
 *   @p gdb_cmd_read_memory() shall call @p out_str() with @p{"E03"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_06}: If the packet is good and
 *   the length is not less than @p{GDB_MEMORY_MAX}, @p gdb_cmd_read_memory()
 *   shall take @p{GDB_MEMORY_MAX} as the size.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01}
 *
 * @design
 * 1. If @p{in_hex(&addr) && in_expect(',') && in_hex(&len)} holds:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_06}
 *    1. Call @p gdb_selected_space(), and store the result in @p space_id.
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_03}
 *    2. If @p len is less than @p{GDB_MEMORY_MAX}:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_02}
 *       1. Set @p size to @p len.
 *    3. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_06}
 *       1. Set @p size to @p{GDB_MEMORY_MAX}.
 *    4. Call @p ja_addr_to_gdb_ro() with the arguments @p addr, @p size and
 *       @p space_id, and store the result in @p mem.
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_03},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_04},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_05}
 *    5. If @p mem is NULL and @p size is greater than @p{1U}:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_04}
 *       1. Set @p readable to @p{0U}.
 *       2. While @p readable is less than @p size and
 *          @p{ja_addr_to_gdb_ro(addr + readable, 1U, space_id)} is not NULL:
 *          1. Increment @p readable.
 *       3. Set @p size to @p readable.
 *       4. Call @p ja_addr_to_gdb_ro() with the arguments @p addr, @p size and
 *          @p space_id, and store the result in @p mem.
 *    6. If @p mem is not NULL: @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_03}
 *       1. Call @p memcpy() with the arguments @p copy, @p mem and @p size.
 *       2. Call @p gdb_sw_hide() with the arguments @p space_id, @p addr,
 *          @p copy and @p size.
 *       3. Call @p out_bytes() with the arguments @p copy and @p size.
 *    7. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_05}
 *       1. Call @p out_str() with the argument @p{"E03"}.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_READ_MEMORY_01}
 *    1. Call @p out_str() with the argument @p{"E01"}.
 *
 * @calls
 * - in_hex()
 * - in_expect()
 * - gdb_selected_space()
 * - ja_addr_to_gdb_ro()
 * - memcpy()
 * - gdb_sw_hide()
 * - out_bytes()
 * - out_str()
 */
static void gdb_cmd_read_memory(void)
{
    uintptr_t addr;
    uintptr_t len;

    if (in_hex(&addr) && in_expect(',') && in_hex(&len))
    {
        jet_space_id space_id = gdb_selected_space();
        size_t size;

        if (len < GDB_MEMORY_MAX) {
            size = len;
        } else {
            size = GDB_MEMORY_MAX;
        }

        const uint8_t* mem = ja_addr_to_gdb_ro(addr, size, space_id);

        if ((mem == NULL) && (size > 1U))
        {
            size_t readable = 0U;

            while ((readable < size)
                && (ja_addr_to_gdb_ro(addr + readable, 1U, space_id) != NULL))
            {
                readable++;
            }
            size = readable;
            mem = ja_addr_to_gdb_ro(addr, size, space_id);
        }

        if (mem != NULL)
        {
            // GDB doesn't see the breakpoints it has inserted.
            static uint8_t copy[GDB_MEMORY_MAX];

            (void) memcpy(copy, mem, size);
            gdb_sw_hide(space_id, addr, copy, size);
            out_bytes(copy, size);
        }
        else
        {
            out_str("E03");
        }
    }
    else
    {
        out_str("E01");
    }
}

/**
 * @funcname gdb_cmd_write_memory
 *
 * @description
 * Answers M: writes memory of the selected thread's space, keeping the
 * breakpoints, and syncs the instruction cache.
 *
 * @globals
 * @table
 * @row{gdb_in_len, size_t, The length of the packet received}
 * @row{gdb_in_pos, size_t, The position read in the packet received}
 * @endtable
 *
 * @locals
 * @table
 * @row{addr, uintptr_t, The address}
 * @row{len, uintptr_t, The length}
 * @row{mem, uint8_t *, The memory, at its kernel address}
 * @row{space_id, jet_space_id, The memory space}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_01}: @p gdb_cmd_write_memory()
 *   shall write the bytes that the debugger gives into the memory of the space
 *   of the selected thread, keeping the breakpoints, and make the instruction
 *   cache see them.
 *   @traced_from{SRQ_JET_DBG_004, SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_01,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_02,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_03,
 *     LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_04}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_01}: If @p in_hex() returns
 *   false for the address, or @p in_expect() returns false for @p{','}, or
 *   @p in_hex() returns false for the length, or @p in_expect() returns false
 *   for @p{':'}, or the length is greater than @p{GDB_PACKET_SIZE / 2}, or the
 *   number of characters that remain is not 2 times the length,
 *   @p gdb_cmd_write_memory() shall call @p out_str() with @p{"E01"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_02}: If the packet is good and
 *   the length is 0, @p gdb_cmd_write_memory() shall call @p out_str() with
 *   @p{"OK"} and write no memory.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_03}: If the packet is good, the
 *   length is not 0, @p ja_addr_to_gdb() returns an address for the address,
 *   the length and the result of @p gdb_selected_space(), and @p in_bytes()
 *   returns true for that memory and the length, @p gdb_cmd_write_memory()
 *   shall call @p gdb_sw_rewrite() with the space, the address, the memory and
 *   the length, then @p ja_gdb_sync_icache() with the memory and the length,
 *   and @p out_str() with @p{"OK"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_04}: If the packet is good, the
 *   length is not 0, and @p ja_addr_to_gdb() returns NULL or @p in_bytes()
 *   returns false, @p gdb_cmd_write_memory() shall call @p out_str() with
 *   @p{"E03"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_01}
 *
 * @design
 * 1. If
 *    @p{in_hex(&addr) && in_expect(',') && in_hex(&len) && in_expect(':') &&}
 *    @p{(len <= (GDB_PACKET_SIZE / 2U)) && ((gdb_in_len - gdb_in_pos) == (2U *}
 *    @p{len))} holds: @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_04}
 *    1. Call @p gdb_selected_space(), and store the result in @p space_id.
 *    2. Call @p ja_addr_to_gdb() with the arguments @p addr, @p len and
 *       @p space_id, and store the result in @p mem.
 *    3. If @p len is equal to @p{0U}:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_02}
 *       1. Call @p out_str() with the argument @p{"OK"}.
 *    4. Otherwise, if @p mem is not NULL and @p{in_bytes(mem, len)} is true:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_03}
 *       1. Call @p gdb_sw_rewrite() with the arguments @p space_id, @p addr,
 *          @p mem and @p len.
 *       2. Call @p ja_gdb_sync_icache() with the arguments @p mem and @p len.
 *       3. Call @p out_str() with the argument @p{"OK"}.
 *    5. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_04}
 *       1. Call @p out_str() with the argument @p{"E03"}.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_WRITE_MEMORY_01}
 *    1. Call @p out_str() with the argument @p{"E01"}.
 *
 * @calls
 * - in_hex()
 * - in_expect()
 * - gdb_selected_space()
 * - ja_addr_to_gdb()
 * - out_str()
 * - in_bytes()
 * - gdb_sw_rewrite()
 * - ja_gdb_sync_icache()
 */
static void gdb_cmd_write_memory(void)
{
    uintptr_t addr;
    uintptr_t len;

    if (in_hex(&addr) && in_expect(',') && in_hex(&len) && in_expect(':')
        && (len <= (GDB_PACKET_SIZE / 2U))
        && ((gdb_in_len - gdb_in_pos) == (2U * len)))
    {
        jet_space_id space_id = gdb_selected_space();
        uint8_t* mem = ja_addr_to_gdb(addr, len, space_id);

        if (len == 0U)
        {
            out_str("OK");
        }
        else if ((mem != NULL) && in_bytes(mem, len))
        {
            // Breakpoints stay where GDB has inserted them.
            gdb_sw_rewrite(space_id, addr, mem, len);
            ja_gdb_sync_icache(mem, len);
            out_str("OK");
        }
        else
        {
            out_str("E03");
        }
    }
    else
    {
        out_str("E01");
    }
}

/**
 * @funcname gdb_cmd_breakpoint
 *
 * @description
 * Answers Z and z: inserts or removes a software breakpoint (type 0) or a
 * hardware breakpoint or watchpoint (types 1-4).
 *
 * @params
 * @table
 * @row{insert, pok_bool_t, [in] TRUE for Z, FALSE for z.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{addr, uintptr_t, The address}
 * @row{hw_type, ja_gdb_hw_type_e, The hardware type}
 * @row{kind, uintptr_t, The size}
 * @row{ok, pok_bool_t, Whether it worked}
 * @row{space_id, jet_space_id, The memory space}
 * @row{supported, pok_bool_t, Whether the type is supported}
 * @row{type, uintptr_t, The type}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}: @p gdb_cmd_breakpoint() shall
 *   insert or remove a software breakpoint (type 0) or, as far as the processor
 *   supports it, a hardware breakpoint (1) or a write, read or access
 *   watchpoint (2 to 4), in the space of the selected thread.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01,
 *     LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_02,
 *     LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03,
 *     LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_04,
 *     LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_05,
 *     LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_06,
 *     LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_07,
 *     LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}: If @p in_hex() returns false
 *   for the type, or @p in_expect() returns false for @p{','}, or @p in_hex()
 *   returns false for the address, or @p in_expect() returns false for the
 *   second @p{','}, or @p in_hex() returns false for the kind,
 *   @p gdb_cmd_breakpoint() shall call @p out_str() with @p{"E01"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_02}: If the packet is good, the
 *   type is 0 and @p insert is true, @p gdb_cmd_breakpoint() shall take as the
 *   result that of @p gdb_sw_insert() for the result of
 *   @p gdb_selected_space(), the address and the kind.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03}: If the packet is good, the
 *   type is 1, 2, 3 or 4 and @p insert is true, @p gdb_cmd_breakpoint() shall
 *   take as the result that of @p ja_gdb_hw_insert() for @p{JA_GDB_HW_EXEC},
 *   @p{JA_GDB_HW_WRITE}, @p{JA_GDB_HW_READ} or @p{JA_GDB_HW_ACCESS}, in this
 *   order, the address, the kind and the result of @p gdb_selected_space().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_04}: If the packet is good, the
 *   type is from 0 to 4 and the result is true, @p gdb_cmd_breakpoint() shall
 *   call @p out_str() with @p{"OK"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_05}: If the packet is good, the
 *   type is from 0 to 4 and the result is false, @p gdb_cmd_breakpoint() shall
 *   call @p out_str() with @p{"E22"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_06}: If the packet is good and the
 *   type is greater than 4, @p gdb_cmd_breakpoint() shall add nothing to the
 *   reply and call none of @p gdb_sw_insert(), @p gdb_sw_remove(),
 *   @p ja_gdb_hw_insert() and @p ja_gdb_hw_remove().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_07}: If the packet is good, the
 *   type is 0 and @p insert is false, @p gdb_cmd_breakpoint() shall take as the
 *   result that of @p gdb_sw_remove() for the result of @p gdb_selected_space()
 *   and the address.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}: If the packet is good, the
 *   type is 1, 2, 3 or 4 and @p insert is false, @p gdb_cmd_breakpoint() shall
 *   take as the result that of @p ja_gdb_hw_remove() for @p{JA_GDB_HW_EXEC},
 *   @p{JA_GDB_HW_WRITE}, @p{JA_GDB_HW_READ} or @p{JA_GDB_HW_ACCESS}, in this
 *   order, the address, the kind and the result of @p gdb_selected_space().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}
 *
 * @design
 * 1. If @p{in_hex(&type) && in_expect(',') && in_hex(&addr) &&
 *    in_expect(',') &&} @p{in_hex(&kind)} holds:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_06},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_07},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}
 *    1. Call @p gdb_selected_space(), and store the result in @p space_id.
 *    2. Set @p ok to @p{FALSE}.
 *    3. Set @p{supported} to @p{TRUE}.
 *    4. Set @p hw_type to @p{JA_GDB_HW_EXEC}.
 *    5. Depending on @p{type}: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_02},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_06},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_07},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}
 *       1. Case @p{0U}: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_02},
 *          @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_07}
 *          1. If @p insert is true:
 *             @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_02}
 *             1. Call @p gdb_sw_insert() with the arguments @p space_id,
 *                @p addr and @p kind, and store the result in @p ok.
 *          2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_07}
 *             1. Call @p gdb_sw_remove() with the arguments @p space_id and
 *                @p addr, and store the result in @p ok.
 *          3. Leave the switch.
 *       2. Case @p{1U}: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03},
 *          @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}
 *          1. Set @p hw_type to @p{JA_GDB_HW_EXEC}.
 *          2. Leave the switch.
 *       3. Case @p{2U}: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03},
 *          @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}
 *          1. Set @p hw_type to @p{JA_GDB_HW_WRITE}.
 *          2. Leave the switch.
 *       4. Case @p{3U}: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03},
 *          @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}
 *          1. Set @p hw_type to @p{JA_GDB_HW_READ}.
 *          2. Leave the switch.
 *       5. Case @p{4U}: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03},
 *          @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}
 *          1. Set @p hw_type to @p{JA_GDB_HW_ACCESS}.
 *          2. Leave the switch.
 *       6. Otherwise (default): @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_06}
 *          1. Set @p{supported} to @p{FALSE}.
 *          2. Leave the switch.
 *    6. If @p{supported} is true and @p type is not equal to @p{0U}:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}
 *       1. If @p insert is true: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_03}
 *          1. Call @p ja_gdb_hw_insert() with the arguments @p hw_type,
 *             @p addr, @p kind and @p space_id, and store the result in @p ok.
 *       2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_08}
 *          1. Call @p ja_gdb_hw_remove() with the arguments @p hw_type,
 *             @p addr, @p kind and @p space_id, and store the result in @p ok.
 *    7. If @p{supported} is true:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_04},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_05}
 *       1. If @p ok is true: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_04}
 *          1. Call @p out_str() with the argument @p{"OK"}.
 *       2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_05}
 *          1. Call @p out_str() with the argument @p{"E22"}.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_BREAKPOINT_01}
 *    1. Call @p out_str() with the argument @p{"E01"}.
 *
 * @calls
 * - in_hex()
 * - in_expect()
 * - gdb_selected_space()
 * - gdb_sw_insert()
 * - gdb_sw_remove()
 * - ja_gdb_hw_insert()
 * - ja_gdb_hw_remove()
 * - out_str()
 */
static void gdb_cmd_breakpoint(pok_bool_t insert)
{
    uintptr_t type;
    uintptr_t addr;
    uintptr_t kind;

    if (in_hex(&type) && in_expect(',') && in_hex(&addr) && in_expect(',')
        && in_hex(&kind))
    {
        jet_space_id space_id = gdb_selected_space();
        pok_bool_t ok = FALSE;
        pok_bool_t supported = TRUE;
        ja_gdb_hw_type_e hw_type = JA_GDB_HW_EXEC;

        switch (type)
        {
        case 0U:
            if (insert) {
                ok = gdb_sw_insert(space_id, addr, kind);
            } else {
                ok = gdb_sw_remove(space_id, addr);
            }
            break;
        case 1U: hw_type = JA_GDB_HW_EXEC; break;
        case 2U: hw_type = JA_GDB_HW_WRITE; break;
        case 3U: hw_type = JA_GDB_HW_READ; break;
        case 4U: hw_type = JA_GDB_HW_ACCESS; break;
        default: supported = FALSE; break;
        }

        if (supported && (type != 0U))
        {
            if (insert) {
                ok = ja_gdb_hw_insert(hw_type, addr, kind, space_id);
            } else {
                ok = ja_gdb_hw_remove(hw_type, addr, kind, space_id);
            }
        }

        if (supported) {
            if (ok) {
                out_str("OK");
            } else {
                out_str("E22");
            }
        }
    }
    else
    {
        out_str("E01");
    }
}

/**
 * @funcname gdb_cmd_resume
 *
 * @description
 * Prepares a resume (c, C, s, S): an address sets the PC; a step sets the
 * single step for the stopped thread; a stop reply is owed.
 *
 * @params
 * @table
 * @row{with_signal, pok_bool_t, [in] Whether the packet has a signal (C, S).}
 * @row{step, pok_bool_t, [in] Whether it is a step (s, S).}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_current, gdb_thread_t, The thread that stopped the system}
 * @row{gdb_step_cancelled, pok_bool_t, Whether the pending step was cancelled}
 * @row{gdb_step_pending, pok_bool_t, Whether a single step is pending}
 * @row{gdb_step_thread, gdb_thread_t, The thread that steps}
 * @row{gdb_stop_ctx, interrupt_frame *, The registers of the stopped context}
 * @row{gdb_stop_reply_pending, pok_bool_t, Whether a stop reply is owed to GDB}
 * @endtable
 *
 * @locals
 * @table
 * @row{has_addr, pok_bool_t, Whether an address was given}
 * @row{value, uintptr_t, The number read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_RESUME_01}: @p gdb_cmd_resume() shall prepare
 *   the module to resume, at a new address if the debugger gives one, one
 *   instruction at a time for a step, with a stop reply owed.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_RESUME_01,
 *     LLRQ_GDBSERVER_GDB_CMD_RESUME_02, LLRQ_GDBSERVER_GDB_CMD_RESUME_03,
 *     LLRQ_GDBSERVER_GDB_CMD_RESUME_04, LLRQ_GDBSERVER_GDB_CMD_RESUME_05}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_RESUME_01}: If @p with_signal is true,
 *   @p gdb_cmd_resume() shall call @p in_hex() once for the signal, and take an
 *   address as given if @p in_expect() then returns true for @p{';'} and
 *   @p in_hex() returns true after it.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_RESUME_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_RESUME_02}: If @p with_signal is false,
 *   @p gdb_cmd_resume() shall take an address as given if @p in_hex() returns
 *   true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_RESUME_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_RESUME_03}: If and only if an address is
 *   given, @p gdb_cmd_resume() shall call @p ja_gdb_pc_set() with
 *   @p gdb_stop_ctx and the address.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_RESUME_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_RESUME_04}: If and only if @p step is true,
 *   @p gdb_cmd_resume() shall call @p ja_gdb_single_step() with @p gdb_stop_ctx
 *   and @p{TRUE}, and set @p gdb_step_pending to @p{TRUE},
 *   @p gdb_step_cancelled to @p{FALSE} and @p gdb_step_thread to
 *   @p gdb_current.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_RESUME_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_RESUME_05}: @p gdb_cmd_resume() shall set
 *   @p gdb_stop_reply_pending to @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_RESUME_01}
 *
 * @design
 * 1. If @p with_signal is true: @llrref{LLRQ_GDBSERVER_GDB_CMD_RESUME_01}
 *    1. Call @p in_hex() with the address of @p value.
 *    2. Set @p has_addr to @p{in_expect(';') && in_hex(&value)}.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_RESUME_02}
 *    1. Call @p in_hex() with the address of @p value, and store the result in
 *       @p has_addr.
 * 3. If @p has_addr is true: @llrref{LLRQ_GDBSERVER_GDB_CMD_RESUME_03}
 *    1. Call @p ja_gdb_pc_set() with the arguments @p gdb_stop_ctx and
 *       @p value.
 * 4. If @p step is true: @llrref{LLRQ_GDBSERVER_GDB_CMD_RESUME_04}
 *    1. Call @p ja_gdb_single_step() with the arguments @p gdb_stop_ctx and
 *       @p{TRUE}.
 *    2. Set @p gdb_step_pending to @p{TRUE}.
 *    3. Set @p gdb_step_cancelled to @p{FALSE}.
 *    4. Set @p gdb_step_thread to @p gdb_current.
 * 5. Set @p gdb_stop_reply_pending to @p{TRUE}.
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_RESUME_05}
 *
 * @calls
 * - in_hex()
 * - in_expect()
 * - ja_gdb_pc_set()
 * - ja_gdb_single_step()
 */
static void gdb_cmd_resume(pok_bool_t with_signal, pok_bool_t step)
{
    uintptr_t value;
    pok_bool_t has_addr;

    if (with_signal)
    {
        // The signal is ignored: partitions have no signals.
        (void) in_hex(&value);
        has_addr = in_expect(';') && in_hex(&value);
    }
    else
    {
        has_addr = in_hex(&value);
    }

    if (has_addr) {
        ja_gdb_pc_set(gdb_stop_ctx, value);
    }

    if (step)
    {
        ja_gdb_single_step(gdb_stop_ctx, TRUE);
        gdb_step_pending = TRUE;
        gdb_step_cancelled = FALSE;
        gdb_step_thread = gdb_current;
    }

    gdb_stop_reply_pending = TRUE;
}

/**
 * @funcname gdb_detach
 *
 * @description
 * Detaches GDB from a process; with no process left, the session ends.
 *
 * @params
 * @table
 * @row{pid, uint32_t, [in] The process ID.}
 * @endtable
 *
 * @return TRUE if the session ended (the system resumes).
 *
 * @globals
 * @table
 * @row{gdb_attached, pok_bool_t[257], Which GDB processes are attached}
 * @endtable
 *
 * @locals
 * @table
 * @row{gone, pok_bool_t, Whether no process is attached}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_DETACH_01}: If the debugger is attached to no
 *   process after it detaches from the process @p pid, @p gdb_detach() shall
 *   end the session and return true.
 *   @traced_from{SRQ_JET_DBG_007, SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDBSERVER_GDB_DETACH_01, LLRQ_GDBSERVER_GDB_DETACH_02}
 * - @hlrid{HLRQ_GDBSERVER_GDB_DETACH_02}: If the debugger is still attached to
 *   a process after it detaches from the process @p pid, @p gdb_detach() shall
 *   return false without ending the session.
 *   @traced_from{SRQ_JET_DBG_007, SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDBSERVER_GDB_DETACH_01, LLRQ_GDBSERVER_GDB_DETACH_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_DETACH_01}: If and only if @p pid is not greater
 *   than @p{GDB_PID_MAX}, @p gdb_detach() shall set @p{gdb_attached[pid]} to
 *   @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_DETACH_01, HLRQ_GDBSERVER_GDB_DETACH_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_DETACH_02}: If @p gdb_attached_none() then
 *   returns true, @p gdb_detach() shall call @p gdb_session_end() and return
 *   true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_DETACH_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_DETACH_03}: If @p gdb_attached_none() then
 *   returns false, @p gdb_detach() shall return false without calling
 *   @p gdb_session_end().
 *   @traced_from{HLRQ_GDBSERVER_GDB_DETACH_02}
 *
 * @design
 * 1. If @p pid is less than or equal to @p{GDB_PID_MAX}:
 *    @llrref{LLRQ_GDBSERVER_GDB_DETACH_01}
 *    1. Set @p{gdb_attached[pid]} to @p{FALSE}.
 * 2. Call @p gdb_attached_none(), and store the result in @p gone.
 *    @llrref{LLRQ_GDBSERVER_GDB_DETACH_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_DETACH_03}
 * 3. If @p gone is true: @llrref{LLRQ_GDBSERVER_GDB_DETACH_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_DETACH_03}
 *    1. Call @p gdb_session_end(). @llrref{LLRQ_GDBSERVER_GDB_DETACH_02}
 * 4. Return @p gone. @llrref{LLRQ_GDBSERVER_GDB_DETACH_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_DETACH_03}
 *
 * @calls
 * - gdb_attached_none()
 * - gdb_session_end()
 */
static pok_bool_t gdb_detach(uint32_t pid)
{
    pok_bool_t gone;

    if (pid <= GDB_PID_MAX) {
        gdb_attached[pid] = FALSE;
    }

    gone = gdb_attached_none();
    if (gone) {
        gdb_session_end();
    }

    return gone;
}

/**
 * @funcname gdb_cmd_attach
 *
 * @description
 * Answers vAttach: attaches to a process and selects its current thread.
 *
 * @globals
 * @table
 * @row{gdb_selected, gdb_thread_t, The thread that GDB selected (Hg)}
 * @endtable
 *
 * @locals
 * @table
 * @row{pid, uintptr_t, The process ID}
 * @row{t, gdb_thread_t, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_ATTACH_01}: @p gdb_cmd_attach() shall attach
 *   the debugger to a process and select its current thread.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_ATTACH_01,
 *     LLRQ_GDBSERVER_GDB_CMD_ATTACH_02}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_ATTACH_01}: If @p in_hex() returns true for
 *   the process ID, the ID is not greater than @p{GDB_PID_MAX} and
 *   @p gdb_thread_find() returns true for the ID and the result of
 *   @p gdb_process_current_tid() for it, @p gdb_cmd_attach() shall call
 *   @p gdb_attach() with @p pid of the thread found, set @p gdb_selected to the
 *   thread, and call @p out_char() with @p{'T'}, @p out_byte() with
 *   @p{GDB_SIGNAL_NONE}, @p out_str() with @p{"thread:"}, @p out_thread_id()
 *   with the thread and @p out_char() with @p{';'}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_ATTACH_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_ATTACH_02}: If @p in_hex() returns false for
 *   the process ID, or the ID is greater than @p{GDB_PID_MAX}, or
 *   @p gdb_thread_find() returns false, @p gdb_cmd_attach() shall call
 *   @p out_str() with @p{"E01"}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_ATTACH_01}
 *
 * @design
 * 1. If @p{in_hex(&pid) && (pid <= GDB_PID_MAX) && gdb_thread_find(&t,}
 *    @p{(uint32_t)pid, gdb_process_current_tid((uint32_t)pid))} holds:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_ATTACH_01}
 *    1. Call @p gdb_attach() with the argument @p t.pid.
 *    2. Set @p gdb_selected to @p t.
 *    3. Call @p out_char() with the argument @p{'T'}.
 *    4. Call @p out_byte() with the argument @p{(uint8_t)GDB_SIGNAL_NONE}.
 *    5. Call @p out_str() with the argument @p{"thread:"}.
 *    6. Call @p out_thread_id() with the address of @p t.
 *    7. Call @p out_char() with the argument @p{';'}.
 * 2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_ATTACH_02}
 *    1. Call @p out_str() with the argument @p{"E01"}.
 *
 * @calls
 * - in_hex()
 * - gdb_thread_find()
 * - gdb_process_current_tid()
 * - gdb_attach()
 * - out_char()
 * - out_byte()
 * - out_str()
 * - out_thread_id()
 */
static void gdb_cmd_attach(void)
{
    uintptr_t pid;
    gdb_thread_t t;

    if (in_hex(&pid) && (pid <= GDB_PID_MAX)
        && gdb_thread_find(&t, (uint32_t)pid,
            gdb_process_current_tid((uint32_t)pid)))
    {
        gdb_attach(t.pid);
        gdb_selected = t;
        out_char('T');
        out_byte((uint8_t)GDB_SIGNAL_NONE);
        out_str("thread:");
        out_thread_id(&t);
        out_char(';');
    }
    else
    {
        out_str("E01");
    }
}

/**
 * @funcname gdb_cmd_v
 *
 * @description
 * Answers the v packets: vAttach and vKill (a detach).
 *
 * @return TRUE if the system resumes.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{pid, uintptr_t, The process ID}
 * @row{resume, pok_bool_t, Whether the system resumes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_V_01}: If the request is an attach request,
 *   @p gdb_cmd_v() shall answer it and return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_V_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_V_02}: If the request is a kill request with
 *   a process identifier and the debugger is then attached to no process,
 *   @p gdb_cmd_v() shall detach from the process, end the session, reply
 *   @p{"OK"} and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_V_02, LLRQ_GDBSERVER_GDB_CMD_V_05}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_V_03}: If the request is a kill request with
 *   a process identifier and the debugger is then still attached to a process,
 *   @p gdb_cmd_v() shall detach from the process, reply @p{"OK"} and return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_V_02, LLRQ_GDBSERVER_GDB_CMD_V_05}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_V_04}: If the request is a kill request
 *   without a process identifier, @p gdb_cmd_v() shall reply @p{"E01"} and
 *   return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_V_03}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_V_05}: If the request is neither an attach
 *   nor a kill request, @p gdb_cmd_v() shall return @p{FALSE} with an empty
 *   reply.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_V_04}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_V_01}: If @p in_prefix() returns true for
 *   @p{"Attach;"}, @p gdb_cmd_v() shall call @p gdb_cmd_attach() and return
 *   @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_V_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_V_02}: If @p in_prefix() returns true for
 *   @p{"Kill;"} and @p in_hex() returns true for a process ID that is not
 *   greater than @p{GDB_PID_MAX}, @p gdb_cmd_v() shall call @p gdb_detach()
 *   with the ID, call @p out_str() with @p{"OK"}, and return the result of
 *   @p gdb_detach().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_V_02, HLRQ_GDBSERVER_GDB_CMD_V_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_V_03}: If @p in_prefix() returns true for
 *   @p{"Kill;"} and @p in_hex() returns false, @p gdb_cmd_v() shall call
 *   @p out_str() with @p{"E01"} and return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_V_04}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_V_04}: If @p in_prefix() returns false for
 *   @p{"Attach;"} and for @p{"Kill;"}, @p gdb_cmd_v() shall return @p{FALSE}
 *   and add nothing to the reply.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_V_05}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_V_05}: If @p in_prefix() returns true for
 *   @p{"Kill;"} and @p in_hex() returns true for a process ID that is greater
 *   than @p{GDB_PID_MAX}, @p gdb_cmd_v() shall call @p gdb_detach() with 0,
 *   call @p out_str() with @p{"OK"}, and return the result of @p gdb_detach().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_V_02, HLRQ_GDBSERVER_GDB_CMD_V_03}
 *
 * @design
 * 1. Set @p resume to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_CMD_V_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_V_03}, @llrref{LLRQ_GDBSERVER_GDB_CMD_V_04}
 * 2. If @p{in_prefix("Attach;")} is true: @llrref{LLRQ_GDBSERVER_GDB_CMD_V_01}
 *    1. Call @p gdb_cmd_attach().
 * 3. Otherwise, if @p{in_prefix("Kill;")} is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_V_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_V_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_V_04}, @llrref{LLRQ_GDBSERVER_GDB_CMD_V_05}
 *    1. If @p{in_hex(&pid)} is true: @llrref{LLRQ_GDBSERVER_GDB_CMD_V_02},
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_V_05}
 *       1. If @p pid is less than or equal to @p{GDB_PID_MAX}:
 *          @llrref{LLRQ_GDBSERVER_GDB_CMD_V_02}
 *          1. Call @p gdb_detach() with the argument @p{(uint32_t)pid}, and
 *             store the result in @p resume.
 *       2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_V_05}
 *          1. Call @p gdb_detach() with the argument @p{0U}, and store the
 *             result in @p resume.
 *       3. Call @p out_str() with the argument @p{"OK"}.
 *    2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_V_03}
 *       1. Call @p out_str() with the argument @p{"E01"}.
 * 4. Return @p resume. @llrref{LLRQ_GDBSERVER_GDB_CMD_V_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_V_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_V_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_V_04}, @llrref{LLRQ_GDBSERVER_GDB_CMD_V_05}
 *
 * @calls
 * - in_prefix()
 * - gdb_cmd_attach()
 * - in_hex()
 * - gdb_detach()
 * - out_str()
 */
static pok_bool_t gdb_cmd_v(void)
{
    pok_bool_t resume = FALSE;
    uintptr_t pid;

    if (in_prefix("Attach;"))
    {
        gdb_cmd_attach();
    }
    else if (in_prefix("Kill;"))
    {
        if (in_hex(&pid)) {
            if (pid <= GDB_PID_MAX) {
                resume = gdb_detach((uint32_t)pid);
            } else {
                resume = gdb_detach(0U);
            }
            out_str("OK");
        } else {
            out_str("E01");
        }
    }
    else
    {
        // Not supported (vCont, vMustReplyEmpty, vRun, ...).
    }

    return resume;
}

/**
 * @funcname gdb_cmd_detach
 *
 * @description
 * Answers D: ends the session, or detaches from one process.
 *
 * @return TRUE if the system resumes.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{pid, uintptr_t, The process ID}
 * @row{resume, pok_bool_t, Whether the system resumes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_DETACH_01}: If the detach request names no
 *   process, @p gdb_cmd_detach() shall end the session, reply @p{"OK"} and
 *   return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_007, SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_DETACH_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_DETACH_02}: If the detach request names a
 *   process and the debugger is then attached to no process,
 *   @p gdb_cmd_detach() shall detach from it, end the session, reply @p{"OK"}
 *   and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_007, SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_DETACH_02,
 *     LLRQ_GDBSERVER_GDB_CMD_DETACH_04}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_DETACH_03}: If the detach request names a
 *   process and the debugger is then still attached to a process,
 *   @p gdb_cmd_detach() shall detach from it, reply @p{"OK"} and return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_DETACH_02,
 *     LLRQ_GDBSERVER_GDB_CMD_DETACH_04}
 * - @hlrid{HLRQ_GDBSERVER_GDB_CMD_DETACH_04}: If the detach request has a
 *   @p{';'} without a process identifier, @p gdb_cmd_detach() shall reply
 *   @p{"E01"} and return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_CMD_DETACH_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_DETACH_01}: If @p in_expect() returns false
 *   for @p{';'}, @p gdb_cmd_detach() shall call @p gdb_session_end() and
 *   @p out_str() with @p{"OK"}, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_DETACH_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_DETACH_02}: If @p in_expect() returns true
 *   for @p{';'} and @p in_hex() returns true for a process ID that is not
 *   greater than @p{GDB_PID_MAX}, @p gdb_cmd_detach() shall call
 *   @p gdb_detach() with the ID, call @p out_str() with @p{"OK"}, and return
 *   the result of @p gdb_detach().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_DETACH_02,
 *     HLRQ_GDBSERVER_GDB_CMD_DETACH_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_DETACH_03}: If @p in_expect() returns true
 *   for @p{';'} and @p in_hex() returns false, @p gdb_cmd_detach() shall call
 *   @p out_str() with @p{"E01"} and return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_DETACH_04}
 * - @llrid{LLRQ_GDBSERVER_GDB_CMD_DETACH_04}: If @p in_expect() returns true
 *   for @p{';'} and @p in_hex() returns true for a process ID that is greater
 *   than @p{GDB_PID_MAX}, @p gdb_cmd_detach() shall call @p gdb_detach() with
 *   0, call @p out_str() with @p{"OK"}, and return the result of
 *   @p gdb_detach().
 *   @traced_from{HLRQ_GDBSERVER_GDB_CMD_DETACH_02,
 *     HLRQ_GDBSERVER_GDB_CMD_DETACH_03}
 *
 * @design
 * 1. Set @p resume to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_03}
 * 2. If @p{in_expect(';')} is false: @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_01}
 *    1. Call @p gdb_session_end().
 *    2. Set @p resume to @p{TRUE}.
 *    3. Call @p out_str() with the argument @p{"OK"}.
 * 3. Otherwise, if @p{in_hex(&pid)} is true:
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_04}
 *    1. If @p pid is less than or equal to @p{GDB_PID_MAX}:
 *       @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_02}
 *       1. Call @p gdb_detach() with the argument @p{(uint32_t)pid}, and store
 *          the result in @p resume.
 *    2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_04}
 *       1. Call @p gdb_detach() with the argument @p{0U}, and store the result
 *          in @p resume.
 *    3. Call @p out_str() with the argument @p{"OK"}.
 * 4. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_03}
 *    1. Call @p out_str() with the argument @p{"E01"}.
 * 5. Return @p resume. @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_01},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_CMD_DETACH_04}
 *
 * @calls
 * - in_expect()
 * - gdb_session_end()
 * - out_str()
 * - in_hex()
 * - gdb_detach()
 */
static pok_bool_t gdb_cmd_detach(void)
{
    pok_bool_t resume = FALSE;
    uintptr_t pid;

    if (!in_expect(';'))
    {
        gdb_session_end();
        resume = TRUE;
        out_str("OK");
    }
    else if (in_hex(&pid))
    {
        if (pid <= GDB_PID_MAX) {
            resume = gdb_detach((uint32_t)pid);
        } else {
            resume = gdb_detach(0U);
        }
        out_str("OK");
    }
    else
    {
        out_str("E01");
    }

    return resume;
}

/**
 * @funcname gdb_handle_packet
 *
 * @description
 * Handles a packet received and sends its reply (resumes reply only when the
 * system stops; a resume after Ctrl-C stops at once).
 *
 * @return TRUE if the system resumes.
 *
 * @globals
 * @table
 * @row{gdb_interrupt_pending, pok_bool_t, Whether GDB sent Ctrl-C}
 * @row{gdb_stop_reason, jet_gdb_stop_reason_e, Why the system stopped}
 * @row{gdb_stop_reply_pending, pok_bool_t, Whether a stop reply is owed to GDB}
 * @row{gdb_stop_signal, uint32_t, The signal of the stop}
 * @endtable
 *
 * @locals
 * @table
 * @row{cmd, char, The packet's command}
 * @row{reply, pok_bool_t, Whether a reply is sent now}
 * @row{resume, pok_bool_t, Whether the system resumes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}: If the request is a query, a
 *   selection or check of a thread, a read or write of registers or memory, a
 *   breakpoint request, @p{!} or an unknown request, @p gdb_handle_packet()
 *   shall send its reply and return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_01,
 *     LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02, LLRQ_GDBSERVER_GDB_HANDLE_PACKET_03,
 *     LLRQ_GDBSERVER_GDB_HANDLE_PACKET_04, LLRQ_GDBSERVER_GDB_HANDLE_PACKET_09}
 * - @hlrid{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}: @p gdb_handle_packet() shall
 *   answer a resume request only when the module stops again.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_07}
 * - @hlrid{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_03}: If a resume request comes
 *   after an interrupt request, @p gdb_handle_packet() shall stop the module at
 *   once with a stop reply and return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_06}
 * - @hlrid{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_04}: If the request is a resume
 *   request (@p c, @p C, @p s or @p S) and no interrupt request is pending,
 *   @p gdb_handle_packet() shall return @p{TRUE} without a reply.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_07}
 * - @hlrid{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_05}: If the request is @p k,
 *   @p gdb_handle_packet() shall end the session and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_08}
 * - @hlrid{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_06}: If the request is @p v or @p D
 *   and it makes the module resume, @p gdb_handle_packet() shall send its reply
 *   and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_05}
 * - @hlrid{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_07}: If the request is @p v or @p D
 *   and it does not make the module resume, @p gdb_handle_packet() shall send
 *   its reply and return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_007}
 *   @traces_to{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_05}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}: @p gdb_handle_packet() shall
 *   take the first character of the packet as the command (@p in_peek(),
 *   @p in_skip()) and call @p out_reset().
 *   @traced_from{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}: If the command is @p{'?'},
 *   @p{'q'}, @p{'H'}, @p{'T'}, @p{'g'}, @p{'G'}, @p{'m'} or @p{'M'},
 *   @p gdb_handle_packet() shall call @p gdb_out_stop_reply(),
 *   @p gdb_cmd_query(), @p gdb_cmd_set_thread(), @p gdb_cmd_thread_alive(),
 *   @p gdb_cmd_read_registers(), @p gdb_cmd_write_registers(),
 *   @p gdb_cmd_read_memory() or @p gdb_cmd_write_memory(), in this order, then
 *   @p gdb_put_packet(), and return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_03}: If the command is @p{'!'},
 *   @p gdb_handle_packet() shall call @p out_str() with @p{"OK"}, then
 *   @p gdb_put_packet(), and return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_04}: If the command is @p{'Z'} or
 *   @p{'z'}, @p gdb_handle_packet() shall call @p gdb_cmd_breakpoint() with
 *   @p{TRUE} or @p{FALSE}, in this order, then @p gdb_put_packet(), and return
 *   @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_05}: If the command is @p{'v'} or
 *   @p{'D'}, @p gdb_handle_packet() shall call @p gdb_cmd_v() or
 *   @p gdb_cmd_detach(), in this order, then @p gdb_put_packet(), and return
 *   the result of that function.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_06,
 *     HLRQ_GDBSERVER_GDB_HANDLE_PACKET_07}
 * - @llrid{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_06}: If the command is @p{'c'},
 *   @p{'C'}, @p{'s'} or @p{'S'} and @p gdb_interrupt_pending is true,
 *   @p gdb_handle_packet() shall set @p gdb_interrupt_pending to @p{FALSE},
 *   call @p gdb_cmd_resume() with whether the command is @p{'C'} or @p{'S'} and
 *   @p{FALSE}, set @p gdb_stop_reply_pending to @p{FALSE}, @p gdb_stop_signal
 *   to @p{GDB_SIGNAL_INT} and @p gdb_stop_reason to @p{JET_GDB_STOP_REQUEST},
 *   call @p gdb_out_stop_reply() and @p gdb_put_packet(), and return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_07}: If the command is @p{'c'},
 *   @p{'C'}, @p{'s'} or @p{'S'} and @p gdb_interrupt_pending is false,
 *   @p gdb_handle_packet() shall call @p gdb_cmd_resume() with whether the
 *   command is @p{'C'} or @p{'S'} and whether it is @p{'s'} or @p{'S'}, and
 *   return @p{TRUE} without calling @p gdb_put_packet().
 *   @traced_from{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_02,
 *     HLRQ_GDBSERVER_GDB_HANDLE_PACKET_04}
 * - @llrid{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_08}: If the command is @p{'k'},
 *   @p gdb_handle_packet() shall call @p gdb_session_end() and return @p{TRUE}
 *   without calling @p gdb_put_packet().
 *   @traced_from{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_05}
 * - @llrid{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_09}: If the command is none of
 *   @p{'?'}, @p{'!'}, @p{'q'}, @p{'H'}, @p{'T'}, @p{'g'}, @p{'G'}, @p{'m'},
 *   @p{'M'}, @p{'Z'}, @p{'z'}, @p{'v'}, @p{'D'}, @p{'c'}, @p{'C'}, @p{'s'},
 *   @p{'S'} and @p{'k'}, @p gdb_handle_packet() shall call @p gdb_put_packet()
 *   with an empty reply and return @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 *
 * @design
 * 1. Set @p resume to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 * 2. Set @p reply to @p{TRUE}. @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 * 3. Call @p in_peek(), and store the result in @p cmd.
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 * 4. Call @p in_skip(). @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 * 5. Call @p out_reset(). @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_01}
 * 6. Depending on @p{cmd}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_06},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_07},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_08},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_09}
 *    1. Case @p{'?'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}
 *       1. Call @p gdb_out_stop_reply().
 *       2. Leave the switch.
 *    2. Case @p{'!'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_03}
 *       1. Call @p out_str() with the argument @p{"OK"}.
 *       2. Leave the switch.
 *    3. Case @p{'q'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}
 *       1. Call @p gdb_cmd_query().
 *       2. Leave the switch.
 *    4. Case @p{'H'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}
 *       1. Call @p gdb_cmd_set_thread().
 *       2. Leave the switch.
 *    5. Case @p{'T'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}
 *       1. Call @p gdb_cmd_thread_alive().
 *       2. Leave the switch.
 *    6. Case @p{'g'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}
 *       1. Call @p gdb_cmd_read_registers().
 *       2. Leave the switch.
 *    7. Case @p{'G'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}
 *       1. Call @p gdb_cmd_write_registers().
 *       2. Leave the switch.
 *    8. Case @p{'m'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}
 *       1. Call @p gdb_cmd_read_memory().
 *       2. Leave the switch.
 *    9. Case @p{'M'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02}
 *       1. Call @p gdb_cmd_write_memory().
 *       2. Leave the switch.
 *    10. Case @p{'Z'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_04}
 *        1. Call @p gdb_cmd_breakpoint() with the argument @p{TRUE}.
 *        2. Leave the switch.
 *    11. Case @p{'z'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_04}
 *        1. Call @p gdb_cmd_breakpoint() with the argument @p{FALSE}.
 *        2. Leave the switch.
 *    12. Case @p{'v'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_05}
 *        1. Call @p gdb_cmd_v(), and store the result in @p resume.
 *        2. Leave the switch.
 *    13. Case @p{'D'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_05}
 *        1. Call @p gdb_cmd_detach(), and store the result in @p resume.
 *        2. Leave the switch.
 *    14. Case @p{'c'} or @p{'C'} or @p{'s'} or @p{'S'}:
 *        @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_06},
 *        @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_07}
 *        1. If @p gdb_interrupt_pending is true:
 *           @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_06}
 *           1. Set @p gdb_interrupt_pending to @p{FALSE}.
 *           2. Call @p gdb_cmd_resume() with the arguments
 *              @p{(cmd == 'C') || (cmd == 'S')} and @p{FALSE}.
 *           3. Set @p gdb_stop_reply_pending to @p{FALSE}.
 *           4. Set @p gdb_stop_signal to @p{GDB_SIGNAL_INT}.
 *           5. Set @p gdb_stop_reason to @p{JET_GDB_STOP_REQUEST}.
 *           6. Call @p gdb_out_stop_reply().
 *        2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_07}
 *           1. Call @p gdb_cmd_resume() with the arguments
 *              @p{(cmd == 'C') || (cmd == 'S')} and
 *              @p{(cmd == 's') || (cmd == 'S')}.
 *           2. Set @p resume to @p{TRUE}.
 *           3. Set @p reply to @p{FALSE}.
 *        3. Leave the switch.
 *    15. Case @p{'k'}: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_08}
 *        1. Call @p gdb_session_end().
 *        2. Set @p resume to @p{TRUE}.
 *        3. Set @p reply to @p{FALSE}.
 *        4. Leave the switch.
 *    16. Otherwise (default): @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_09}
 *        1. Leave the switch.
 * 7. If @p reply is true: @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_06},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_07},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_08},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_09}
 *    1. Call @p gdb_put_packet().
 * 8. Return @p resume. @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_06},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_07},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_08},
 *    @llrref{LLRQ_GDBSERVER_GDB_HANDLE_PACKET_09}
 *
 * @calls
 * - in_peek()
 * - in_skip()
 * - out_reset()
 * - gdb_out_stop_reply()
 * - out_str()
 * - gdb_cmd_query()
 * - gdb_cmd_set_thread()
 * - gdb_cmd_thread_alive()
 * - gdb_cmd_read_registers()
 * - gdb_cmd_write_registers()
 * - gdb_cmd_read_memory()
 * - gdb_cmd_write_memory()
 * - gdb_cmd_breakpoint()
 * - gdb_cmd_v()
 * - gdb_cmd_detach()
 * - gdb_cmd_resume()
 * - gdb_session_end()
 * - gdb_put_packet()
 */
static pok_bool_t gdb_handle_packet(void)
{
    pok_bool_t resume = FALSE;
    pok_bool_t reply = TRUE;
    char cmd = in_peek();

    in_skip();
    out_reset();

    switch (cmd)
    {
    case '?': gdb_out_stop_reply(); break;
    case '!': out_str("OK"); break; // Extended mode.
    case 'q': gdb_cmd_query(); break;
    case 'H': gdb_cmd_set_thread(); break;
    case 'T': gdb_cmd_thread_alive(); break;
    case 'g': gdb_cmd_read_registers(); break;
    case 'G': gdb_cmd_write_registers(); break;
    case 'm': gdb_cmd_read_memory(); break;
    case 'M': gdb_cmd_write_memory(); break;
    case 'Z': gdb_cmd_breakpoint(TRUE); break;
    case 'z': gdb_cmd_breakpoint(FALSE); break;
    case 'v': resume = gdb_cmd_v(); break;
    case 'D': resume = gdb_cmd_detach(); break;
    case 'c':
    case 'C':
    case 's':
    case 'S':
        if (gdb_interrupt_pending)
        {
            // Ctrl-C has come: stop again at once, without a step.
            gdb_interrupt_pending = FALSE;
            gdb_cmd_resume((cmd == 'C') || (cmd == 'S'), FALSE);
            gdb_stop_reply_pending = FALSE;
            gdb_stop_signal = GDB_SIGNAL_INT;
            gdb_stop_reason = JET_GDB_STOP_REQUEST;
            gdb_out_stop_reply();
        }
        else
        {
            gdb_cmd_resume((cmd == 'C') || (cmd == 'S'),
                (cmd == 's') || (cmd == 'S'));
            resume = TRUE;
            reply = FALSE; // The reply comes when the system stops.
        }
        break;
    case 'k':
        gdb_session_end();
        resume = TRUE;
        reply = FALSE;
        break;
    default:
        // Not supported: the empty reply.
        break;
    }

    if (reply) {
        gdb_put_packet();
    }

    return resume;
}

/***********************************************************************
 * Stops.
 */

/**
 * @funcname gdb_stop
 *
 * @description
 * Holds the stopped system for GDB: stops the system time, sends the stop reply
 * owed, and handles packets until GDB resumes the system.
 *
 * @params
 * @table
 * @row{ctx, interrupt_frame *, [in,out] The stopped context.}
 * @row{current, const gdb_thread_t *, [in] The stopped thread.}
 * @row{signal, uint32_t, [in] The signal.}
 * @row{reason, jet_gdb_stop_reason_e, [in] Why the system stopped.}
 * @row{addr, uintptr_t, [in] The address of a watchpoint, if any.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_current, gdb_thread_t, The thread that stopped the system}
 * @row{gdb_in_server, pok_bool_t, Whether the CPU runs the GDB server}
 * @row{gdb_registers_changed, pok_bool_t, Whether GDB wrote registers}
 * @row{gdb_selected, gdb_thread_t, The thread that GDB selected (Hg)}
 * @row{gdb_session, pok_bool_t, Whether a GDB session is open}
 * @row{gdb_step_cancelled, pok_bool_t, Whether the pending step was cancelled}
 * @row{gdb_step_pending, pok_bool_t, Whether a single step is pending}
 * @row{gdb_step_thread, gdb_thread_t, The thread that steps}
 * @row{gdb_stop_addr, uintptr_t, The address of the watchpoint that stopped the
 *   system}
 * @row{gdb_stop_ctx, interrupt_frame *, The registers of the stopped context}
 * @row{gdb_stop_reason, jet_gdb_stop_reason_e, Why the system stopped}
 * @row{gdb_stop_reply_pending, pok_bool_t, Whether a stop reply is owed to GDB}
 * @row{gdb_stop_signal, uint32_t, The signal of the stop}
 * @endtable
 *
 * @locals
 * @table
 * @row{resume, pok_bool_t, Whether the system resumes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_STOP_01}: @p gdb_stop() shall hold the stopped
 *   module for the debugger, with the system time stopped, until the debugger
 *   resumes it, the time stopped not being counted.
 *   @traced_from{SRQ_JET_DBG_003, SRQ_JET_DBG_013}
 *   @traces_to{LLRQ_GDBSERVER_GDB_STOP_01}
 * - @hlrid{HLRQ_GDBSERVER_GDB_STOP_04}: If the module has stopped in a
 *   partition or on request, @p gdb_stop() shall first write the whole output
 *   buffer to the main console, in the time that is not counted.
 *   @traced_from{SRQ_JET_CONS_014}
 *   @traces_to{LLRQ_GDBSERVER_GDB_STOP_11}
 * - @hlrid{HLRQ_GDBSERVER_GDB_STOP_05}: If the module has stopped in the kernel
 *   and not on request, @p gdb_stop() shall leave the output buffer as it is.
 *   @traced_from{SRQ_JET_CONS_014}
 *   @traces_to{LLRQ_GDBSERVER_GDB_STOP_12}
 * - @hlrid{HLRQ_GDBSERVER_GDB_STOP_02}: @p gdb_stop() shall send the stop reply
 *   that is owed and handle requests of the debugger until it resumes the
 *   module, starting a session at the first request.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_STOP_04, LLRQ_GDBSERVER_GDB_STOP_05,
 *     LLRQ_GDBSERVER_GDB_STOP_06, LLRQ_GDBSERVER_GDB_STOP_07,
 *     LLRQ_GDBSERVER_GDB_STOP_08, LLRQ_GDBSERVER_GDB_STOP_09,
 *     LLRQ_GDBSERVER_GDB_STOP_10}
 * - @hlrid{HLRQ_GDBSERVER_GDB_STOP_03}: @p gdb_stop() shall show the debugger
 *   the floating point state of the processor and load it again if the debugger
 *   changed registers.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDBSERVER_GDB_STOP_02, LLRQ_GDBSERVER_GDB_STOP_03}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_01}: @p gdb_stop() shall first set
 *   @p gdb_in_server to @p{TRUE} and call @p ja_system_time_stop() and
 *   @p ja_gdb_hw_enter(), and at the end call @p ja_gdb_hw_leave() and
 *   @p ja_system_time_resume() and set @p gdb_in_server to @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_11}: If @p ja_gdb_context_is_user() returns
 *   true for @p ctx or @p reason is @p{JET_GDB_STOP_REQUEST}, @p gdb_stop()
 *   shall call @p jet_console_flush() once after @p ja_gdb_hw_enter(), which
 *   has switched the hardware breakpoints and the stepping off.
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_04}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_12}: If @p ja_gdb_context_is_user() returns
 *   false for @p ctx and @p reason is not @p{JET_GDB_STOP_REQUEST},
 *   @p gdb_stop() shall not call @p jet_console_flush().
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_05}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_02}: @p gdb_stop() shall call
 *   @p jet_fp_sync() once after @p ja_gdb_hw_enter().
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_03}: If and only if @p gdb_registers_changed
 *   is true when a packet resumes the module, @p gdb_stop() shall call
 *   @p jet_fp_reload() before @p ja_gdb_hw_leave().
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_04}: @p gdb_stop() shall set @p gdb_stop_ctx
 *   to @p ctx, @p gdb_current and @p gdb_selected to the thread at @p current,
 *   @p gdb_stop_signal to @p signal, @p gdb_stop_reason to @p reason,
 *   @p gdb_stop_addr to @p addr and @p gdb_registers_changed to @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_05}: If @p gdb_step_pending is true,
 *   @p reason is @p{JET_GDB_STOP_STEP} and @p gdb_thread_equal() returns true
 *   for @p current and @p gdb_step_thread, @p gdb_stop() shall set
 *   @p gdb_step_pending to @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_06}: If @p gdb_step_pending is true, and
 *   @p reason is not @p{JET_GDB_STOP_STEP} or @p gdb_thread_equal() returns
 *   false for @p current and @p gdb_step_thread, @p gdb_stop() shall set
 *   @p gdb_step_cancelled to @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_07}: If @p gdb_step_pending is false,
 *   @p gdb_stop() shall leave @p gdb_step_pending and @p gdb_step_cancelled as
 *   they are.
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_08}: If and only if
 *   @p gdb_stop_reply_pending is true, @p gdb_stop() shall call @p out_reset(),
 *   @p gdb_out_stop_reply() and @p gdb_put_packet(), and set
 *   @p gdb_stop_reply_pending to @p{FALSE}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_09}: @p gdb_stop() shall then call
 *   @p gdb_get_packet() and @p gdb_handle_packet(), and do so again until
 *   @p gdb_handle_packet() returns true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_STOP_10}: If and only if @p gdb_session is false
 *   after @p gdb_get_packet(), @p gdb_stop() shall call @p gdb_session_start()
 *   before @p gdb_handle_packet().
 *   @traced_from{HLRQ_GDBSERVER_GDB_STOP_02}
 *
 * @design
 * 1. Set @p resume to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_STOP_09}
 * 2. Set @p gdb_in_server to @p{TRUE}. @llrref{LLRQ_GDBSERVER_GDB_STOP_01}
 * 3. Call @p ja_system_time_stop(). @llrref{LLRQ_GDBSERVER_GDB_STOP_01}
 * 4. Call @p ja_gdb_hw_enter(). @llrref{LLRQ_GDBSERVER_GDB_STOP_01}
 * 5. If @p{ja_gdb_context_is_user(ctx)} is true or @p reason is equal to
 *    @p{JET_GDB_STOP_REQUEST}: @llrref{LLRQ_GDBSERVER_GDB_STOP_11},
 *    @llrref{LLRQ_GDBSERVER_GDB_STOP_12}
 *    1. Call @p jet_console_flush(). @llrref{LLRQ_GDBSERVER_GDB_STOP_11}
 * 6. Call @p jet_fp_sync(). @llrref{LLRQ_GDBSERVER_GDB_STOP_02}
 * 7. Set @p gdb_stop_ctx to @p ctx. @llrref{LLRQ_GDBSERVER_GDB_STOP_04}
 * 8. Set @p gdb_current to the value at @p current.
 *    @llrref{LLRQ_GDBSERVER_GDB_STOP_04}
 * 9. Set @p gdb_selected to the value at @p current.
 *    @llrref{LLRQ_GDBSERVER_GDB_STOP_04}
 * 10. Set @p gdb_stop_signal to @p signal. @llrref{LLRQ_GDBSERVER_GDB_STOP_04}
 * 11. Set @p gdb_stop_reason to @p reason. @llrref{LLRQ_GDBSERVER_GDB_STOP_04}
 * 12. Set @p gdb_stop_addr to @p addr. @llrref{LLRQ_GDBSERVER_GDB_STOP_04}
 * 13. Set @p gdb_registers_changed to @p{FALSE}.
 *     @llrref{LLRQ_GDBSERVER_GDB_STOP_04}
 * 14. If @p gdb_step_pending is true: @llrref{LLRQ_GDBSERVER_GDB_STOP_05},
 *     @llrref{LLRQ_GDBSERVER_GDB_STOP_06}, @llrref{LLRQ_GDBSERVER_GDB_STOP_07}
 *     1. If @p reason is equal to @p{JET_GDB_STOP_STEP} and
 *        @p{gdb_thread_equal(current, &gdb_step_thread)} is true:
 *        @llrref{LLRQ_GDBSERVER_GDB_STOP_05}
 *        1. Set @p gdb_step_pending to @p{FALSE}.
 *     2. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_STOP_06}
 *        1. Set @p gdb_step_cancelled to @p{TRUE}.
 * 15. If @p gdb_stop_reply_pending is true: @llrref{LLRQ_GDBSERVER_GDB_STOP_08}
 *     1. Call @p out_reset().
 *     2. Call @p gdb_out_stop_reply().
 *     3. Call @p gdb_put_packet().
 *     4. Set @p gdb_stop_reply_pending to @p{FALSE}.
 * 16. While @p resume is false: @llrref{LLRQ_GDBSERVER_GDB_STOP_09},
 *     @llrref{LLRQ_GDBSERVER_GDB_STOP_10}
 *     1. Call @p gdb_get_packet(). @llrref{LLRQ_GDBSERVER_GDB_STOP_09}
 *     2. If @p gdb_session is false: @llrref{LLRQ_GDBSERVER_GDB_STOP_10}
 *        1. Call @p gdb_session_start().
 *     3. Call @p gdb_handle_packet(), and store the result in @p resume.
 *        @llrref{LLRQ_GDBSERVER_GDB_STOP_09}
 * 17. If @p gdb_registers_changed is true: @llrref{LLRQ_GDBSERVER_GDB_STOP_03}
 *     1. Call @p jet_fp_reload().
 * 18. Call @p ja_gdb_hw_leave(). @llrref{LLRQ_GDBSERVER_GDB_STOP_01}
 * 19. Call @p ja_system_time_resume(). @llrref{LLRQ_GDBSERVER_GDB_STOP_01}
 * 20. Set @p gdb_in_server to @p{FALSE}. @llrref{LLRQ_GDBSERVER_GDB_STOP_01}
 *
 * @calls
 * - ja_system_time_stop()
 * - ja_gdb_hw_enter()
 * - ja_gdb_context_is_user()
 * - jet_console_flush()
 * - jet_fp_sync()
 * - gdb_thread_equal()
 * - out_reset()
 * - gdb_out_stop_reply()
 * - gdb_put_packet()
 * - gdb_get_packet()
 * - gdb_session_start()
 * - gdb_handle_packet()
 * - jet_fp_reload()
 * - ja_gdb_hw_leave()
 * - ja_system_time_resume()
 */
static void gdb_stop(interrupt_frame* ctx,
    const gdb_thread_t* current, uint32_t signal,
    jet_gdb_stop_reason_e reason, uintptr_t addr)
{
    pok_bool_t resume = FALSE;

    gdb_in_server = TRUE;
    ja_system_time_stop();
    ja_gdb_hw_enter();
    // Only now: a breakpoint or a step in the code of the console would be a
    // trap inside the server. The console gets all text up to this stop. If the
    // kernel was stopped, it may be using the output buffer.
    if (ja_gdb_context_is_user(ctx) || (reason == JET_GDB_STOP_REQUEST)) {
        jet_console_flush();
    }
    jet_fp_sync();

    gdb_stop_ctx = ctx;
    gdb_current = *current;
    gdb_selected = *current;
    gdb_stop_signal = signal;
    gdb_stop_reason = reason;
    gdb_stop_addr = addr;
    gdb_registers_changed = FALSE;

    if (gdb_step_pending)
    {
        if ((reason == JET_GDB_STOP_STEP)
            && gdb_thread_equal(current, &gdb_step_thread))
        {
            gdb_step_pending = FALSE;
        }
        else
        {
            gdb_step_cancelled = TRUE;
        }
    }

    if (gdb_stop_reply_pending)
    {
        out_reset();
        gdb_out_stop_reply();
        gdb_put_packet();
        gdb_stop_reply_pending = FALSE;
    }

    while (!resume)
    {
        gdb_get_packet();
        if (!gdb_session) {
            gdb_session_start();
        }
        resume = gdb_handle_packet();
    }

    if (gdb_registers_changed) {
        jet_fp_reload();
    }
    ja_gdb_hw_leave();
    ja_system_time_resume();
    gdb_in_server = FALSE;
}

/**
 * @funcname gdb_request_signal
 *
 * @description
 * Returns the signal of a stop asked for by a character of GDB: Ctrl-C gives
 * SIGINT in a session; a packet's start is read ahead (and ends an old
 * session).
 *
 * @return The signal.
 *
 * @globals
 * @table
 * @row{gdb_interrupt_pending, pok_bool_t, Whether GDB sent Ctrl-C}
 * @row{gdb_pushback, int32_t, A character read ahead, or -1}
 * @row{gdb_request_char, int32_t, The character that started the request, or
 *   -1}
 * @row{gdb_session, pok_bool_t, Whether a GDB session is open}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, int32_t, The character}
 * @row{signal, uint32_t, The signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_01}: If the character of the
 *   debugger that asked for the stop is an interrupt request during a session,
 *   @p gdb_request_signal() shall return @p{GDB_SIGNAL_INT}.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_01,
 *     LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_02}
 * - @hlrid{HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_02}: If the character is an
 *   interrupt request outside a session, or another character,
 *   @p gdb_request_signal() shall return @p{GDB_SIGNAL_TRAP}.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_01,
 *     LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_03,
 *     LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_04}
 * - @hlrid{HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_03}: If the character is not an
 *   interrupt request, @p gdb_request_signal() shall keep it for the next
 *   packet and end a session that is open.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_05,
 *     LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_06}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_01}: @p gdb_request_signal() shall
 *   take the character in @p gdb_request_char and set @p gdb_request_char to
 *   -1.
 *   @traced_from{HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_01,
 *     HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_02}: If the character is
 *   @p{GDB_CHAR_INTERRUPT} and @p gdb_session is true, @p gdb_request_signal()
 *   shall set @p gdb_interrupt_pending to @p{FALSE} and return
 *   @p{GDB_SIGNAL_INT}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_01}
 * - @llrid{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_03}: If the character is
 *   @p{GDB_CHAR_INTERRUPT} and @p gdb_session is false, @p gdb_request_signal()
 *   shall set @p gdb_interrupt_pending to @p{FALSE} and return
 *   @p{GDB_SIGNAL_TRAP}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_04}: If the character is not
 *   @p{GDB_CHAR_INTERRUPT}, @p gdb_request_signal() shall return
 *   @p{GDB_SIGNAL_TRAP}.
 *   @traced_from{HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_02}
 * - @llrid{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_05}: If the character is not
 *   @p{GDB_CHAR_INTERRUPT}, @p gdb_request_signal() shall set @p gdb_pushback
 *   to it if and only if it is not less than 0.
 *   @traced_from{HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_03}
 * - @llrid{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_06}: If the character is not
 *   @p{GDB_CHAR_INTERRUPT}, @p gdb_request_signal() shall call
 *   @p gdb_session_end() if and only if @p gdb_session is true.
 *   @traced_from{HLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_03}
 *
 * @design
 * 1. Set @p c to @p gdb_request_char.
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_01}
 * 2. Set @p signal to @p{GDB_SIGNAL_TRAP}.
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_04}
 * 3. Set @p gdb_request_char to @p -1.
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_01}
 * 4. If @p c is equal to @p{GDB_CHAR_INTERRUPT}:
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_03}
 *    1. If @p gdb_session is true:
 *       1. Set @p signal to @p{GDB_SIGNAL_INT}.
 *          @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_02}
 *    2. Set @p gdb_interrupt_pending to @p{FALSE}.
 * 5. Otherwise: @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_04},
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_05},
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_06}
 *    1. If @p c is greater than or equal to @p 0:
 *       @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_05}
 *       1. Set @p gdb_pushback to @p c.
 *    2. If @p gdb_session is true:
 *       @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_06}
 *       1. Call @p gdb_session_end().
 * 6. Return @p signal. @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_02},
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_03},
 *    @llrref{LLRQ_GDBSERVER_GDB_REQUEST_SIGNAL_04}
 *
 * @calls
 * - gdb_session_end()
 */
static uint32_t gdb_request_signal(void)
{
    int32_t c = gdb_request_char;
    uint32_t signal = GDB_SIGNAL_TRAP;

    gdb_request_char = -1;

    if (c == GDB_CHAR_INTERRUPT)
    {
        if (gdb_session) {
            signal = GDB_SIGNAL_INT; // Ctrl-C.
        }
        gdb_interrupt_pending = FALSE;
    }
    else
    {
        if (c >= 0) {
            gdb_pushback = c; // Start of a packet.
        }
        if (gdb_session) {
            // GDB has connected again: forget the previous one.
            gdb_session_end();
        }
    }

    return signal;
}

/**
 * @funcname jet_gdb_trap
 *
 * @description
 * The entry of the GDB server from the architecture's trap handler: a request,
 * a breakpoint, a watchpoint or a single step stops the system for GDB; a
 * cancelled step goes on.
 *
 * @params
 * @table
 * @row{ctx, interrupt_frame *, [in,out] The context of the trap.}
 * @row{reason, jet_gdb_stop_reason_e, [in] Why it trapped.}
 * @row{addr, uintptr_t, [in] The address of a watchpoint, if any.}
 * @endtable
 *
 * @return FALSE if the trap isn't GDB's (no session).
 *
 * @globals
 * @table
 * @row{gdb_in_server, pok_bool_t, Whether the CPU runs the GDB server}
 * @row{gdb_session, pok_bool_t, Whether a GDB session is open}
 * @row{gdb_step_cancelled, pok_bool_t, Whether the pending step was cancelled}
 * @row{gdb_step_pending, pok_bool_t, Whether a single step is pending}
 * @row{gdb_step_thread, gdb_thread_t, The thread that steps}
 * @endtable
 *
 * @locals
 * @table
 * @row{current, gdb_thread_t, The thread that stopped}
 * @row{handled, pok_bool_t, Whether the trap is GDB's}
 * @row{signal, uint32_t, The signal of a request}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_TRAP_01}: If the trap is a request of the
 *   debugger, or a breakpoint, a watchpoint or the end of a step during a
 *   session, @p jet_gdb_trap() shall stop the module for the debugger and
 *   return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_TRAP_02, LLRQ_GDBSERVER_JET_GDB_TRAP_03,
 *     LLRQ_GDBSERVER_JET_GDB_TRAP_06}
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_TRAP_02}: @p jet_gdb_trap() shall treat a
 *   trap inside the GDB server as fatal.
 *   @traced_from{SRQ_JET_DBG_011}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_TRAP_01}
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_TRAP_03}: If the trap is the end of a step
 *   that was cancelled or that ends after the session, @p jet_gdb_trap() shall
 *   return @p{TRUE} without stopping the module.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_TRAP_04}
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_TRAP_04}: If the trap is not a request of the
 *   debugger and comes outside a session, @p jet_gdb_trap() shall return
 *   @p{FALSE} without stopping the module.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_TRAP_05}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_TRAP_01}: If @p gdb_in_server is true,
 *   @p jet_gdb_trap() shall call @p pok_fatal() with
 *   @p{"GDB: trap inside the GDB server"}.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_TRAP_02}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_TRAP_02}: @p jet_gdb_trap() shall take the
 *   current thread with @p gdb_thread_get_current() for @p ctx, and take
 *   @p gdb_step_thread in its place if and only if @p reason is
 *   @p{JET_GDB_STOP_STEP}, @p gdb_step_pending is true, @p pid of the current
 *   thread is @p{GDB_PID_KERNEL} and @p pid of @p gdb_step_thread is
 *   @p{GDB_PID_KERNEL}.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_TRAP_01}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_TRAP_03}: If @p reason is
 *   @p{JET_GDB_STOP_REQUEST}, @p jet_gdb_trap() shall call @p gdb_stop() once
 *   with @p ctx, the thread, the result of @p gdb_request_signal(), @p reason
 *   and @p addr, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_TRAP_01}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_TRAP_04}: If @p reason is
 *   @p{JET_GDB_STOP_STEP}, @p gdb_step_pending is true, @p gdb_step_cancelled
 *   is true or @p gdb_session is false, and @p gdb_thread_equal() returns true
 *   for the thread and @p gdb_step_thread, @p jet_gdb_trap() shall set
 *   @p gdb_step_pending to @p{FALSE} and return @p{TRUE} without calling
 *   @p gdb_stop().
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_TRAP_03}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_TRAP_05}: If @p reason is not
 *   @p{JET_GDB_STOP_REQUEST}, the step of the requirement before is not the
 *   case and @p gdb_session is false, @p jet_gdb_trap() shall return @p{FALSE}
 *   without calling @p gdb_stop().
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_TRAP_04}
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_TRAP_06}: If @p reason is not
 *   @p{JET_GDB_STOP_REQUEST}, the step of the requirement before the last is
 *   not the case and @p gdb_session is true, @p jet_gdb_trap() shall call
 *   @p gdb_stop() once with @p ctx, the thread, @p{GDB_SIGNAL_TRAP}, @p reason
 *   and @p addr, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_TRAP_01}
 *
 * @design
 * 1. Set @p handled to @p{TRUE}. @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_03},
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_04},
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_06}
 * 2. If @p gdb_in_server is true: @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_01}
 *    1. Call @p pok_fatal() with the argument
 *       @p{"GDB: trap inside the GDB server"}.
 * 3. Call @p gdb_thread_get_current() with the arguments the address of
 *    @p current and @p ctx. @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_02}
 * 4. If @p reason is equal to @p{JET_GDB_STOP_STEP} and @p gdb_step_pending is
 *    true and @p current.pid is equal to @p{GDB_PID_KERNEL} and
 *    @p gdb_step_thread.pid is equal to @p{GDB_PID_KERNEL}:
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_02}
 *    1. Set @p current to @p gdb_step_thread.
 * 5. If @p reason is equal to @p{JET_GDB_STOP_REQUEST}:
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_03}
 *    1. Call @p gdb_request_signal(), and store the result in @p signal.
 *    2. Call @p gdb_stop() with the arguments @p ctx, the address of
 *       @p current, @p signal, @p reason and @p addr.
 * 6. Otherwise, if @p reason is equal to @p{JET_GDB_STOP_STEP} and
 *    @p gdb_step_pending is true and (@p gdb_step_cancelled is true or
 *    @p gdb_session is false) and
 *    @p{gdb_thread_equal(&current, &gdb_step_thread)} is true:
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_04}
 *    1. Set @p gdb_step_pending to @p{FALSE}.
 * 7. Otherwise, if @p gdb_session is false:
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_05}
 *    1. Set @p handled to @p{FALSE}.
 * 8. Otherwise: @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_06}
 *    1. Call @p gdb_stop() with the arguments @p ctx, the address of
 *       @p current, @p{GDB_SIGNAL_TRAP}, @p reason and @p addr.
 * 9. Return @p handled. @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_03},
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_04},
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_05},
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_TRAP_06}
 *
 * @calls
 * - pok_fatal()
 * - gdb_thread_get_current()
 * - gdb_request_signal()
 * - gdb_stop()
 * - gdb_thread_equal()
 */
pok_bool_t jet_gdb_trap(interrupt_frame* ctx,
    jet_gdb_stop_reason_e reason, uintptr_t addr)
{
    pok_bool_t handled = TRUE;
    gdb_thread_t current;

    if (gdb_in_server) {
        pok_fatal("GDB: trap inside the GDB server");
    }

    gdb_thread_get_current(&current, ctx);

    if ((reason == JET_GDB_STOP_STEP) && gdb_step_pending
        && (current.pid == GDB_PID_KERNEL)
        && (gdb_step_thread.pid == GDB_PID_KERNEL))
    {
        /*
         * A step of the kernel's code ends in the context which has
         * stepped, but the thread which stands for it may have changed
         * (the step has switched partitions): it's still the one which
         * has stepped.
         */
        current = gdb_step_thread;
    }

    if (reason == JET_GDB_STOP_REQUEST)
    {
        uint32_t signal = gdb_request_signal();

        gdb_stop(ctx, &current, signal, reason, addr);
    }
    else if ((reason == JET_GDB_STOP_STEP) && gdb_step_pending
        && (gdb_step_cancelled || !gdb_session)
        && gdb_thread_equal(&current, &gdb_step_thread))
    {
        // The step was cancelled: just go on.
        gdb_step_pending = FALSE;
    }
    else if (!gdb_session)
    {
        handled = FALSE;
    }
    else
    {
        gdb_stop(ctx, &current, GDB_SIGNAL_TRAP, reason, addr);
    }

    return handled;
}

/**
 * @funcname jet_gdb_request
 *
 * @description
 * Asks the GDB server to stop the system for a character that GDB sent (a
 * trap).
 *
 * @params
 * @table
 * @row{c, int32_t, [in] The character.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gdb_request_char, int32_t, The character that started the request, or
 *   -1}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDBSERVER_JET_GDB_REQUEST_01}: @p jet_gdb_request() shall make
 *   the GDB server stop the module for a character that the debugger sent.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDBSERVER_JET_GDB_REQUEST_01}
 *
 * @llr
 * - @llrid{LLRQ_GDBSERVER_JET_GDB_REQUEST_01}: @p jet_gdb_request() shall set
 *   @p gdb_request_char to @p c and then call @p pok_trap() once.
 *   @traced_from{HLRQ_GDBSERVER_JET_GDB_REQUEST_01}
 *
 * @design
 * 1. Set @p gdb_request_char to @p c.
 *    @llrref{LLRQ_GDBSERVER_JET_GDB_REQUEST_01}
 * 2. Call @p pok_trap(). @llrref{LLRQ_GDBSERVER_JET_GDB_REQUEST_01}
 *
 * @calls
 * - pok_trap()
 */
void jet_gdb_request(int32_t c)
{
    gdb_request_char = c;
    pok_trap();
}

#endif /* POK_NEEDS_GDB */
