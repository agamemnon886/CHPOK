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
 * Created by julien on Wed Sep 30 17:30:02 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: the string literals of the Design
 * steps are wrapped at their spaces, each in one code span (they were cut
 * inside names).
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each.
 * Modified by Kirill Brazhnikov, 2026-11-18: the functions have no requirements
 * and no design: they are compiled only with POK_NEEDS_INSTRUMENTATION, which
 * no configuration defines.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * Instrumentation: the architecture of the partitions and threads, and the
 * running threads, printed in the format of the Cheddar scheduling analyzer.
 */

#include <config.h>

#ifdef POK_NEEDS_INSTRUMENTATION

#include <core/thread.h>
#include <core/partition.h>
#include <core/time.h>
#include <libc.h>

uint8_t pok_instrumentation_task_is_init = 0;
uint8_t pok_instrumentation_partition_is_init = 0;

/**
 * @funcname pok_instrumentation_task_archi
 *
 * @description
 * Prints the Cheddar description of a thread (a periodic task), after the end
 * of the address spaces list before the first one. The first thread of a
 * partition (its init thread) isn't printed.
 *
 * @params
 * @table
 * @row{id, const uint32_t, [in] The thread.}
 * @endtable
 *
 * @globals
 * @table
 * @row{pok_instrumentation_task_is_init, uint8_t, Whether the task list was
 *   started}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * None.
 *
 * @llr
 * None.
 *
 * @design
 * None.
 *
 * @calls
 * - printf()
 */
void pok_instrumentation_task_archi (const uint32_t id)
{
   /*
    * We don't print the first thread, this is the init thread
    */
   if (id == pok_partitions[pok_threads[id].partition].thread_index_low)
   {
      return;
   }

   if (pok_instrumentation_task_is_init == 0)
   {
      printf ("[INSTRUMENTATION][CHEDDAR][ARCHI] </address_spaces>\n");
      printf ("[INSTRUMENTATION][CHEDDAR][ARCHI] <tasks>\n");
   }

   pok_instrumentation_task_is_init = 1;

   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI] <task task_type=\"PERIODIC_TYPE\">\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <cpu_name>pokkernel</cpu_name>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <address_space_name>partition%d</address_space_name>\n", pok_threads[id].partition);
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <address_space_name>partition%d</address_space_name>\n", pok_threads[id].partition);
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <name>task%lu</name>\n", id);
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <capacity>%llu</capacity>\n", pok_threads[id].time_capacity);
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <start_time>0</start_time>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <policy>SCHED_FIFO</policy>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <deadline>%d</deadline>\n", pok_threads[id].deadline);
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <criticality>0</criticality>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <context_switch_overhead>0</context_switch_overhead>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <blocking_time>0</blocking_time>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <priority>1</priority>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <text_memory_size>0</text_memory_size>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <stack_memory_size>0</stack_memory_size>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <period>%llu</period>\n", pok_threads[id].period);
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]     <jitter>0</jitter>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI] </task>\n");
}

/**
 * @funcname pok_instrumentation_partition_archi
 *
 * @description
 * Prints the Cheddar description of a partition (an address space), after
 * starting the address space list before the first one.
 *
 * @params
 * @table
 * @row{id, const uint8_t, [in] The partition.}
 * @endtable
 *
 * @globals
 * @table
 * @row{pok_instrumentation_partition_is_init, uint8_t, Whether the address
 *   space list was started}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * None.
 *
 * @llr
 * None.
 *
 * @design
 * None.
 *
 * @calls
 * - printf()
 */
void pok_instrumentation_partition_archi (const uint8_t id)
{
   if (pok_instrumentation_partition_is_init == 0)
   {
      printf ("[INSTRUMENTATION][CHEDDAR][ARCHI] <address_spaces>\n");
   }

   pok_instrumentation_partition_is_init = 1;

   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI] <address_space>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]    <name>partition%d</name>\n", id);
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]    <cpu_name>pokkernel</cpu_name>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]    <text_memory_size> 0</text_memory_size>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]    <stack_memory_size> 0</stack_memory_size>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]    <data_memory_size> 0</data_memory_size>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]    <heap_memory_size> 0</heap_memory_size>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]    <scheduler quantum= \"%lu\">", pok_partitions[id].period);
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI]    POSIX_1003_HIGHEST_PRIORITY_FIRST_PROTOCOL </scheduler>\n");
   printf ("[INSTRUMENTATION][CHEDDAR][ARCHI] </address_space>\n");
}

/**
 * @funcname pok_instrumentation_running_task
 *
 * @description
 * Prints a Cheddar event: a thread runs from now on.
 *
 * @params
 * @table
 * @row{id, const uint32_t, [in] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * None.
 *
 * @llr
 * None.
 *
 * @design
 * None.
 *
 * @calls
 * - printf()
 * - ja_system_time()
 */
void pok_instrumentation_running_task (const uint32_t id)
{
   printf ("[INSTRUMENTATION][CHEDDAR][EVENTS] <running_task>   ");
   printf ("%llu", jet_system_time() );
   printf ("  task%lu", id);
   printf ("</running_task>\n");
}

#endif
