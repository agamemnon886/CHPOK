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
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: discarded
 * results are cast to void.
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: discarded
 * results are cast to void in the POK_NEEDS_WAIT_FOR_GDB code.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
 * Modified by Kirill Brazhnikov, 2026-11-18: the requirements and the design of
 * jet_boot() describe neither the code under POK_NEEDS_NETWORKING,
 * POK_NEEDS_INSTRUMENTATION and POK_NEEDS_WAIT_FOR_GDB nor the build without
 * POK_NEEDS_PARTITIONS: these features are not in the features of the kernel
 * (JETOS_FEATURES in the Makefile).
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: jet_boot() creates the output
 * buffer of the main console before it starts the schedule.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: the ports of the sockets get their
 * memory. jet_boot() writes the name of the module. It makes the volumes ready.
 */

/**
 * @file
 * Boot function to start the kernel (written by Julien Delange for POK,
 * 2008-2009).
 */

#include <config.h>

#include <cons.h>

#include <core/time.h>
#include <core/thread.h>
#include <core/sched.h>
#include <core/partition.h>
#include <core/partition_arinc.h>
#include <core/channel.h>
#include <core/socket.h>
#include <fs/volume.h>
#include <asp/entries.h>
#include <libc.h>

#include <core/instrumentation.h>

#ifdef POK_NEEDS_GDB
#include <gdb.h>
#endif

/**
 * @funcname jet_boot
 *
 * @description
 * Starts the kernel after the architecture and board are set up: initializes
 * the partitions, the monitor and GDB threads, the scheduler, the channels and
 * the volumes, writes the name of the module, if it has one, then starts
 * scheduling. It doesn't return.
 *
 * @globals
 * @table
 * @row{jet_module_name, const char[MAX_NAME_LENGTH + 1], The name of the
 *   module, empty if it has none (generated)}
 * @row{kernel_state, pok_system_state_t, The kernel's system state}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BOOT_JET_BOOT_01}: @p jet_boot() shall initialize, after the
 *   processor and the board, the partitions, the kernel-only partitions that
 *   are configured, the scheduler, the channels and the volumes, in this order.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_CFG_011, SRQ_JET_FILE_003}
 *   @traces_to{LLRQ_BOOT_JET_BOOT_01}
 * - @hlrid{HLRQ_BOOT_JET_BOOT_04}: If and only if the configuration gives the
 *   module a name, @p jet_boot() shall then write it on the console.
 *   @traced_from{SRQ_JET_CFG_034}
 *   @traces_to{LLRQ_BOOT_JET_BOOT_04}
 * - @hlrid{HLRQ_BOOT_JET_BOOT_03}: @p jet_boot() shall then create the output
 *   buffer of the main console.
 *   @traced_from{SRQ_JET_CONS_010, SRQ_JET_CONS_015}
 *   @traces_to{LLRQ_BOOT_JET_BOOT_03}
 * - @hlrid{HLRQ_BOOT_JET_BOOT_02}: @p jet_boot() shall then start the schedule,
 *   without returning.
 *   @traced_from{SRQ_JET_BOOT_004, SRQ_JET_BOOT_007}
 *   @traces_to{LLRQ_BOOT_JET_BOOT_02}
 *
 * @llr
 * - @llrid{LLRQ_BOOT_JET_BOOT_01}: @p jet_boot() shall set @p kernel_state to
 *   @p{POK_SYSTEM_STATE_OS_MOD} and then call, in this order,
 *   @p pok_partition_arinc_init_all(), @p pok_monitor_thread_init(),
 *   @p pok_gdb_thread_init(), @p pok_sched_init(), @p{pok_channels_init_all()},
 *   @p{jet_sockets_init()}, @p jet_volumes_init() and @p pok_cons_write() with
 *   @p{"JET OS kernel initialized\n"} and 26.
 *   @traced_from{HLRQ_BOOT_JET_BOOT_01}
 * - @llrid{LLRQ_BOOT_JET_BOOT_04}: If and only if the first character of
 *   @p{jet_module_name} is not @p{'\0'}, @p jet_boot() shall then call
 *   @p printf() once with @p{"[KERNEL] Module name: %%s\n"} and
 *   @p{jet_module_name}.
 *   @traced_from{HLRQ_BOOT_JET_BOOT_04}
 * - @llrid{LLRQ_BOOT_JET_BOOT_03}: @p jet_boot() shall call
 *   @p jet_console_start() once after that.
 *   @traced_from{HLRQ_BOOT_JET_BOOT_03}
 * - @llrid{LLRQ_BOOT_JET_BOOT_02}: @p jet_boot() shall end with a call of
 *   @p pok_sched_start().
 *   @traced_from{HLRQ_BOOT_JET_BOOT_02}
 *
 * @design
 * 1. Set @p kernel_state to @p{POK_SYSTEM_STATE_OS_MOD}.
 *    @llrref{LLRQ_BOOT_JET_BOOT_01}
 * 2. Call @p pok_partition_arinc_init_all(). @llrref{LLRQ_BOOT_JET_BOOT_01}
 * 3. Call @p pok_monitor_thread_init(). @llrref{LLRQ_BOOT_JET_BOOT_01}
 * 4. Call @p pok_gdb_thread_init(). @llrref{LLRQ_BOOT_JET_BOOT_01}
 * 5. Call @p pok_sched_init(). @llrref{LLRQ_BOOT_JET_BOOT_01}
 * 6. Call @p pok_channels_init_all(). @llrref{LLRQ_BOOT_JET_BOOT_01}
 * 7. Call @p jet_sockets_init(). @llrref{LLRQ_BOOT_JET_BOOT_01}
 * 8. Call @p jet_volumes_init(). @llrref{LLRQ_BOOT_JET_BOOT_01}
 * 9. Call @p pok_cons_write() with the arguments
 *    @p{"JET OS kernel initialized\n"} and @p 26.
 *    @llrref{LLRQ_BOOT_JET_BOOT_01}
 * 10. If @p{jet_module_name[0]} is not equal to @p{'\0'}:
 *     @llrref{LLRQ_BOOT_JET_BOOT_04}
 *     1. Call @p printf() with the arguments @p{"[KERNEL] Module name: %%s\n"}
 *        and @p{jet_module_name}.
 * 11. Call @p jet_console_start(). @llrref{LLRQ_BOOT_JET_BOOT_03}
 * 12. Call @p pok_sched_start(). @llrref{LLRQ_BOOT_JET_BOOT_02}
 *
 * @calls
 * - pok_partition_arinc_init_all()
 * - pok_monitor_thread_init()
 * - pok_gdb_thread_init()
 * - pok_sched_init()
 * - pok_channels_init_all()
 * - jet_sockets_init()
 * - jet_volumes_init()
 * - pok_cons_write()
 * - printf()
 * - jet_console_start()
 * - pok_sched_start()
 */
void jet_boot (void)
{
   kernel_state = POK_SYSTEM_STATE_OS_MOD; // TODO: is this choice for state right?

#ifdef POK_NEEDS_NETWORKING
   pok_network_init();
#endif

#ifdef POK_NEEDS_PARTITIONS
   pok_partition_arinc_init_all();
#endif
#ifdef POK_NEEDS_MONITOR
   pok_monitor_thread_init();
#endif
#ifdef POK_NEEDS_GDB
   pok_gdb_thread_init();
#endif

#if defined (POK_NEEDS_SCHED) || defined (POK_NEEDS_THREADS)
   pok_sched_init ();
#endif
#if defined (POK_NEEDS_PORTS_QUEUEING) || defined (POK_NEEDS_PORTS_SAMPLING)
   pok_channels_init_all ();
#endif
   jet_sockets_init();
   jet_volumes_init();

#if defined (POK_NEEDS_DEBUG) || defined (POK_NEEDS_CONSOLE)
  (void) pok_cons_write ("JET OS kernel initialized\n", 26);
  if (jet_module_name[0] != '\0') {
      (void) printf("[KERNEL] Module name: %s\n", jet_module_name);
  }
#endif

#ifdef POK_NEEDS_INSTRUMENTATION
  uint32_t tmp;
   printf ("[INSTRUMENTATION][CHEDDAR] <event_table>\n");
   printf ("[INSTRUMENTATION][CHEDDAR] <processor>\n");
   printf ("[INSTRUMENTATION][CHEDDAR] <name>pok_kernel</name>\n");

   for (tmp = 0 ; tmp < POK_CONFIG_NB_THREADS ; tmp++)
   {
      printf ("[INSTRUMENTATION][CHEDDAR] <task_activation>   0   task %lu</task_activation>\n", tmp);
   }
#endif

#ifdef POK_NEEDS_PARTITIONS
#if defined(POK_NEEDS_GDB) && defined(POK_NEEDS_WAIT_FOR_GDB)
  (void) printf("Waiting for GDB connection ...\n");
  (void) printf("\n");
  pok_trap();
#endif
  jet_console_start();
  pok_sched_start();
#else
  ja_preempt_enable();

  /*
   * If we don't use partitioning service, we execute a main
   * function. In that case, POK is acting like an executive,
   * not a real kernel
   */
  main ();
#endif
}
