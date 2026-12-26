/*
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: essentially
 * Boolean conditions; the partition error handler takes a pok_bool_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: ported to x86_64: the GDB
 * partition enters the GDB server through jet_gdb_request() only when GDB
 * sends something (a packet, an acknowledgement or Ctrl-C) and drops
 * other characters; its stack has the default kernel size, as the server
 * runs on it; prototyped static functions, gdb_operations is defined in
 * the function that uses it, no message on every entry.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: pok_part_ops_t is used
 * by its typedef name; the macro is moved to gdb.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/gdb.c
 * (kernel/libc is split up: the GDB server, the monitor and readline are in
 * kernel/debug).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design.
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
 */

/**
 * @file
 * The GDB partition: a kernel-only partition which runs in the time slots
 * of type GDB, waits for GDB's characters on the second serial port (the
 * debug console) and hands requests to the GDB server.
 */

#include <config.h>

#ifdef POK_NEEDS_GDB

#include <libc.h>
#include <asp/arch.h>
#include <asp/stack.h>
#include <core/debug.h>
#include <core/partition.h>
#include <core/sched.h>
#include <cons.h>
#include <gdb.h>


/**
 * @funcname gdb_is_start_char
 *
 * @description
 * Tells whether a character starts a GDB request: a packet ($), an
 * acknowledgment (+) or an interrupt (Ctrl-C).
 *
 * @params
 * @table
 * @row{c, int32_t, [in] The character.}
 * @endtable
 *
 * @return TRUE if it does.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_GDB_IS_START_CHAR_01}: If a character from the debug
 *   console starts a request of the debugger (a packet, an acknowledgment or an
 *   interrupt), @p gdb_is_start_char() shall return true.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDB_GDB_IS_START_CHAR_01}
 * - @hlrid{HLRQ_GDB_GDB_IS_START_CHAR_02}: If a character from the debug
 *   console starts no request of the debugger, @p gdb_is_start_char() shall
 *   return false.
 *   @traced_from{SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDB_GDB_IS_START_CHAR_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_GDB_IS_START_CHAR_01}: If @p c is @p{'$'}, @p{'+'} or
 *   @p{GDB_CHAR_INTERRUPT}, @p gdb_is_start_char() shall return true.
 *   @traced_from{HLRQ_GDB_GDB_IS_START_CHAR_01}
 * - @llrid{LLRQ_GDB_GDB_IS_START_CHAR_02}: If @p c is none of @p{'$'}, @p{'+'}
 *   and @p{GDB_CHAR_INTERRUPT}, @p gdb_is_start_char() shall return false.
 *   @traced_from{HLRQ_GDB_GDB_IS_START_CHAR_02}
 *
 * @design
 * 1. Return @p{(c == (int32_t)'$') || (c == (int32_t)'+') || (c ==
 *    GDB_CHAR_INTERRUPT)}. @llrref{LLRQ_GDB_GDB_IS_START_CHAR_01},
 *    @llrref{LLRQ_GDB_GDB_IS_START_CHAR_02}
 *
 * @calls
 * None.
 */
static pok_bool_t gdb_is_start_char(int32_t c)
{
    return (c == (int32_t)'$') || (c == (int32_t)'+')
        || (c == GDB_CHAR_INTERRUPT);
}

/**
 * @funcname pok_gdb_thread
 *
 * @description
 * The GDB server's thread: forever, reads the debug console and handles each
 * request with preemption disabled.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c, int32_t, The character read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_POK_GDB_THREAD_01}: @p pok_gdb_thread() shall, for ever,
 *   read the debug console and handle each request of the debugger, with the
 *   module stopped (preemption disabled) while it does.
 *   @traced_from{SRQ_JET_DBG_001, SRQ_JET_DBG_003}
 *   @traces_to{LLRQ_GDB_POK_GDB_THREAD_01, LLRQ_GDB_POK_GDB_THREAD_02,
 *     LLRQ_GDB_POK_GDB_THREAD_03, LLRQ_GDB_POK_GDB_THREAD_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_POK_GDB_THREAD_01}: @p pok_gdb_thread() shall call
 *   @p data_to_read_1() again and again, without returning.
 *   @traced_from{HLRQ_GDB_POK_GDB_THREAD_01}
 * - @llrid{LLRQ_GDB_POK_GDB_THREAD_02}: If @p data_to_read_1() returns 1 and
 *   @p gdb_is_start_char() returns true for the result of @p read_serial_1(),
 *   @p pok_gdb_thread() shall call, in this order, @p ja_preempt_disable(),
 *   @p jet_gdb_request() with that result, and @p ja_preempt_enable().
 *   @traced_from{HLRQ_GDB_POK_GDB_THREAD_01}
 * - @llrid{LLRQ_GDB_POK_GDB_THREAD_03}: If @p data_to_read_1() returns 1 and
 *   @p gdb_is_start_char() returns false for the result of @p read_serial_1(),
 *   @p pok_gdb_thread() shall call none of @p ja_preempt_disable(),
 *   @p jet_gdb_request() and @p ja_preempt_enable().
 *   @traced_from{HLRQ_GDB_POK_GDB_THREAD_01}
 * - @llrid{LLRQ_GDB_POK_GDB_THREAD_04}: If @p data_to_read_1() returns a value
 *   other than 1, @p pok_gdb_thread() shall not call @p read_serial_1().
 *   @traced_from{HLRQ_GDB_POK_GDB_THREAD_01}
 *
 * @design
 * 1. Repeat forever: @llrref{LLRQ_GDB_POK_GDB_THREAD_01}
 *    1. If @p data_to_read_1() is equal to @p 1:
 *       @llrref{LLRQ_GDB_POK_GDB_THREAD_02},
 *       @llrref{LLRQ_GDB_POK_GDB_THREAD_03},
 *       @llrref{LLRQ_GDB_POK_GDB_THREAD_04}
 *       1. Call @p read_serial_1(), and store the result in @p c.
 *          @llrref{LLRQ_GDB_POK_GDB_THREAD_02},
 *          @llrref{LLRQ_GDB_POK_GDB_THREAD_03}
 *       2. If @p{gdb_is_start_char(c)} is true:
 *          @llrref{LLRQ_GDB_POK_GDB_THREAD_02},
 *          @llrref{LLRQ_GDB_POK_GDB_THREAD_03}
 *          1. Call @p ja_preempt_disable(). @llrref{LLRQ_GDB_POK_GDB_THREAD_02}
 *          2. Call @p jet_gdb_request() with the argument @p c.
 *             @llrref{LLRQ_GDB_POK_GDB_THREAD_02}
 *          3. Call @p ja_preempt_enable(). @llrref{LLRQ_GDB_POK_GDB_THREAD_02}
 *
 * @calls
 * - data_to_read_1()
 * - read_serial_1()
 * - gdb_is_start_char()
 * - ja_preempt_disable()
 * - jet_gdb_request()
 * - ja_preempt_enable()
 */
static void pok_gdb_thread(void)
{
    for (;;) {
        if (data_to_read_1() == 1) {
            int32_t c = read_serial_1();

            if (gdb_is_start_char(c)) {
                ja_preempt_disable();
                jet_gdb_request(c);
                ja_preempt_enable();
            }
            // Other characters are dropped.
        }
    }
}

/**
 * @funcname gdb_process_error
 *
 * @description
 * The error processing of the GDB partition: any error in it is fatal.
 *
 * @params
 * @table
 * @row{partition_state, pok_system_state_t, [in] The system state (not used).}
 * @row{error_id, pok_error_id_t, [in] The error (not used).}
 * @row{state_byte_preempt_local, pok_bool_t, [in] Whether local preemption was
 *   disabled (not used).}
 * @row{failed_address, void *, [in] The faulting address (not used).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_GDB_PROCESS_ERROR_01}: @p gdb_process_error() shall treat
 *   any error of the GDB partition as fatal.
 *   @traced_from{SRQ_JET_HM_010}
 *   @traces_to{LLRQ_GDB_GDB_PROCESS_ERROR_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_GDB_PROCESS_ERROR_01}: @p gdb_process_error() shall call
 *   @p pok_fatal() with @p{"Error in gdb"}.
 *   @traced_from{HLRQ_GDB_GDB_PROCESS_ERROR_01}
 *
 * @design
 * 1. Call @p pok_fatal() with the argument @p{"Error in gdb"}.
 *    @llrref{LLRQ_GDB_GDB_PROCESS_ERROR_01}
 *
 * @calls
 * - pok_fatal()
 */
static void gdb_process_error(pok_system_state_t partition_state,
        pok_error_id_t error_id,
        pok_bool_t state_byte_preempt_local,
        void* failed_address)
{
    (void) partition_state;
    (void) error_id;
    (void) state_byte_preempt_local;
    (void) failed_address;
    pok_fatal("Error in gdb");
}

/**
 * @funcname pok_gdb_thread_init
 *
 * @description
 * Initializes the GDB server's partition at boot: a kernel-only partition
 * running pok_gdb_thread().
 *
 * @globals
 * @table
 * @row{partition_gdb, pok_partition_t, The GDB server partition}
 * @row{partition_sched_ops_kernel, const pok_part_sched_ops_t, The scheduler
 *   operations of kernel-only partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{gdb_operations, static const pok_part_ops_t, The operations of the GDB
 *   partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_POK_GDB_THREAD_INIT_01}: @p pok_gdb_thread_init() shall set
 *   up, at boot, the GDB server as a kernel-only partition that runs the GDB
 *   thread, and tell the user where to connect the debugger.
 *   @traced_from{SRQ_JET_PART_010, SRQ_JET_DBG_001}
 *   @traces_to{LLRQ_GDB_POK_GDB_THREAD_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_POK_GDB_THREAD_INIT_01}: @p pok_gdb_thread_init() shall
 *   call @p pok_partition_init() with the address of @p partition_gdb, set its
 *   @p part_sched_ops to the address of @p partition_sched_ops_kernel, its
 *   @p part_ops to the address of @p gdb_operations (whose @p{start} is
 *   @p{pok_gdb_thread} and whose @p process_partition_error is
 *   @p{gdb_process_error}) and its @p initial_sp to the result of
 *   @p pok_stack_alloc() for @p{KERNEL_STACK_SIZE_DEFAULT}, and then call
 *   @p printf() with @p{"GDB server: connect GDB to the second serial port\n"}.
 *   @traced_from{HLRQ_GDB_POK_GDB_THREAD_INIT_01}
 *
 * @design
 * 1. Call @p pok_partition_init() with the address of @p partition_gdb.
 *    @llrref{LLRQ_GDB_POK_GDB_THREAD_INIT_01}
 * 2. Set @p partition_gdb.part_sched_ops to the address of
 *    @p partition_sched_ops_kernel. @llrref{LLRQ_GDB_POK_GDB_THREAD_INIT_01}
 * 3. Set @p partition_gdb.part_ops to the address of @p gdb_operations.
 *    @llrref{LLRQ_GDB_POK_GDB_THREAD_INIT_01}
 * 4. Call @p pok_stack_alloc() with the argument @p{KERNEL_STACK_SIZE_DEFAULT},
 *    and store the result in @p partition_gdb.initial_sp.
 *    @llrref{LLRQ_GDB_POK_GDB_THREAD_INIT_01}
 * 5. Call @p printf() with the argument
 *    @p{"GDB server: connect GDB to the second serial port\n"}.
 *    @llrref{LLRQ_GDB_POK_GDB_THREAD_INIT_01}
 *
 * @calls
 * - pok_partition_init()
 * - pok_stack_alloc()
 * - printf()
 */
void pok_gdb_thread_init(void)
{
    static const pok_part_ops_t gdb_operations =
    {
        .start = pok_gdb_thread,
        .process_partition_error = gdb_process_error
    };

    pok_partition_init(&partition_gdb);
    partition_gdb.part_sched_ops = &partition_sched_ops_kernel;
    partition_gdb.part_ops = &gdb_operations;
    // The GDB server runs on this stack when GDB interrupts the system.
    partition_gdb.initial_sp = pok_stack_alloc(KERNEL_STACK_SIZE_DEFAULT);

    (void) printf("GDB server: connect GDB to the second serial port\n");
}

#endif /* POK_NEEDS_GDB */
