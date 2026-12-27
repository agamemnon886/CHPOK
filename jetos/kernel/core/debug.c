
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
 * This file also incorporates work covered by POK License.
 * Copyright (c) 2007-2009 POK team
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; pok_fatal() is
 * _Noreturn.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: debug_strlen()
 * doesn't modify its parameter; deviations are documented where a
 * guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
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
 * Modified by Kirill Brazhnikov, 2026-11-18: the design of hexdump() describes
 * the spaces that it prints.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: pok_fatal() is defined without
 * _Noreturn, a promise that nothing would check.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: pok_fatal() writes the output
 * buffer of the main console, and then its message directly.
 */

/**
 * @file
 * Kernel debugging helpers: the length of a message, the fatal error stop
 * and a hex dump.
 */

#include <config.h>

#ifdef POK_NEEDS_DEBUG

#include <asp/arch.h>
#include <errno.h>
#include <core/debug.h>
#include <cons.h>
#include <core/sched.h>
#include <core/thread.h>
#include <core/partition.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the code at an address is
 * dumped as bytes.
 */

/**
 * @funcname debug_strlen
 *
 * @description
 * Returns the length of a string, for pok_fatal() (which can't rely on the rest
 * of the C library).
 *
 * @params
 * @table
 * @row{str, const char *, [in] The string.}
 * @endtable
 *
 * @return The number of characters before the NUL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, int32_t, The index of the character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_DEBUG_DEBUG_STRLEN_01}: @p debug_strlen() shall give the number
 *   of characters of a string before its NUL, without the C library, for the
 *   fatal stop.
 *   @traced_from{SRQ_JET_DBG_011}
 *   @traces_to{LLRQ_DEBUG_DEBUG_STRLEN_01}
 *
 * @llr
 * - @llrid{LLRQ_DEBUG_DEBUG_STRLEN_01}: @p debug_strlen() shall count the
 *   characters from the first one until the first @p{'\0'} and return the
 *   count.
 *   @traced_from{HLRQ_DEBUG_DEBUG_STRLEN_01}
 *
 * @design
 * 1. Set @p i to @p 0. @llrref{LLRQ_DEBUG_DEBUG_STRLEN_01}
 * 2. While @p{str[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_DEBUG_DEBUG_STRLEN_01}
 *    1. Increment @p i.
 * 3. Return @p i. @llrref{LLRQ_DEBUG_DEBUG_STRLEN_01}
 *
 * @calls
 * None.
 */
int32_t debug_strlen (const char* str)
{
  int32_t		i = 0;

  while (str[i] != '\0')
  {
    i++;
  }
  return i;
}

/**
 * @funcname pok_debug_print_current_state
 *
 * @description
 * Prints the state of the current partition and thread (a debugging aid). The
 * printing code is commented out: it does nothing.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_DEBUG_POK_DEBUG_PRINT_CURRENT_STATE_01}:
 *   @p pok_debug_print_current_state() shall do nothing (its printing of the
 *   state of the current partition and thread is disabled).
 *   @traced_from{SRQ_JET_DBG_011}
 *   @traces_to{LLRQ_DEBUG_POK_DEBUG_PRINT_CURRENT_STATE_01}
 *
 * @llr
 * - @llrid{LLRQ_DEBUG_POK_DEBUG_PRINT_CURRENT_STATE_01}:
 *   @p pok_debug_print_current_state() shall return without any effect.
 *   @traced_from{HLRQ_DEBUG_POK_DEBUG_PRINT_CURRENT_STATE_01}
 *
 * @design
 * 1. Do nothing. @llrref{LLRQ_DEBUG_POK_DEBUG_PRINT_CURRENT_STATE_01}
 *
 * @calls
 * None.
 */
void pok_debug_print_current_state (void)
{
   /*uint32_t i;
   printf ("\nCurrent state\n");
   printf ("-------------\n");
   printf ("Kernel thread        : %d\n", KERNEL_THREAD);
   printf ("Idle thread          : %d\n", IDLE_THREAD);
#ifdef POK_NEEDS_PARTITIONS
   printf ("Current partition    : %d\n", POK_SCHED_CURRENT_PARTITION);
   printf ("Thread index         : %lu\n",   (unsigned long) POK_CURRENT_PARTITION.thread_index);
   printf ("Thread low           : %lu\n",   (unsigned long) POK_CURRENT_PARTITION.thread_index_low);
   printf ("Thread high          : %lu\n",   (unsigned long) POK_CURRENT_PARTITION.thread_index_high);
   printf ("Thread capacity      : %lu\n",   (unsigned long) POK_CURRENT_PARTITION.nthreads);
   printf ("Base addr            : 0x%lx\n", (unsigned long) POK_CURRENT_PARTITION.base_addr);
   printf ("Base vaddr           : 0x%lx\n", (unsigned long) POK_CURRENT_PARTITION.base_vaddr);
   printf ("Size                 : %lu\n", (unsigned long) POK_CURRENT_PARTITION.size);
   printf ("Current thread       : %lu\n", (unsigned long) POK_CURRENT_PARTITION.current_thread);
   printf ("Prev current thread  : %lu\n", (unsigned long) POK_CURRENT_PARTITION.prev_thread);
   printf ("Main thread          : %u\n", POK_CURRENT_PARTITION.thread_main);
   printf ("Main thread entry    : 0x%lx\n", (unsigned long) POK_CURRENT_PARTITION.thread_main_entry);
   printf ("Partition threads sp :");
   for (i = POK_CURRENT_PARTITION.thread_index_low ; i < POK_CURRENT_PARTITION.thread_index_low + POK_CURRENT_PARTITION.thread_index ; i++)
   {
      printf (" 0x%lx", (unsigned long) pok_threads[i].sp);
   }
   printf ("\n");
   printf ("-------------\n");
#endif
   printf ("Current thread    : %d\n", POK_SCHED_CURRENT_THREAD);
   printf ("Period            : %lld\n", (long long) POK_CURRENT_THREAD.period);
   printf ("Deadline          : %d\n", POK_CURRENT_THREAD.deadline);
   printf ("Partition         : %d\n", POK_CURRENT_THREAD.partition);
   printf ("sp                : 0x%lx\n", (unsigned long) POK_CURRENT_THREAD.sp);
   printf ("init_stack_addr   : 0x%lx\n", (unsigned long) POK_CURRENT_THREAD.init_stack_addr);
   printf ("entry             : 0x%p\n", POK_CURRENT_THREAD.entry);*/
}

/**
 * @funcname pok_fatal
 *
 * @description
 * Stops the kernel after a fatal error: prints the text that is still in the
 * output buffer and the message, and loops forever.
 * It can be called from a kernel thread with preemption enabled.
 *
 * @params
 * @table
 * @row{message, const char *, [in] The error message.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_DEBUG_POK_FATAL_01}: @p pok_fatal() shall write
 *   @p{"FATAL ERROR: "} and the message of a fatal error to the main console,
 *   from any context of the kernel.
 *   @traced_from{SRQ_JET_DBG_011, SRQ_JET_BOOT_005, SRQ_JET_INT_004,
 *     SRQ_JET_CONS_014, SRQ_JET_CONS_015}
 *   @traces_to{LLRQ_DEBUG_POK_FATAL_01}
 * - @hlrid{HLRQ_DEBUG_POK_FATAL_02}: @p pok_fatal() shall then stop the kernel,
 *   halting the processor for good.
 *   @traced_from{SRQ_JET_DBG_011, SRQ_JET_BOOT_008, SRQ_JET_INT_004}
 *   @traces_to{LLRQ_DEBUG_POK_FATAL_01}
 *
 * @llr
 * - @llrid{LLRQ_DEBUG_POK_FATAL_01}: @p pok_fatal() shall call, in this order,
 *   @p ja_preempt_disable(), @p jet_console_set_direct() with @p{TRUE},
 *   @p jet_console_write() with @p{"FATAL ERROR: \n"} and 13 (without the line
 *   feed), @p jet_console_write() with @p message and the result of
 *   @p debug_strlen() for it, @p pok_debug_print_current_state() (the macro
 *   @p{POK_DEBUG_PRINT_CURRENT_STATE}, with @p{POK_NEEDS_DEBUG} only) and
 *   @p ja_inf_loop().
 *   @traced_from{HLRQ_DEBUG_POK_FATAL_01, HLRQ_DEBUG_POK_FATAL_02}
 *
 * @design
 * 1. Call @p ja_preempt_disable(). @llrref{LLRQ_DEBUG_POK_FATAL_01}
 * 2. Call @p jet_console_set_direct() with the argument @p{TRUE}.
 *    @llrref{LLRQ_DEBUG_POK_FATAL_01}
 * 3. Call @p jet_console_write() with the arguments @p{"FATAL ERROR: \n"} and
 *    @p 13. @llrref{LLRQ_DEBUG_POK_FATAL_01}
 * 4. Call @p jet_console_write() with the arguments @p message and
 *    @p{debug_strlen(message)}. @llrref{LLRQ_DEBUG_POK_FATAL_01}
 * 5. Use the macro @p{POK_DEBUG_PRINT_CURRENT_STATE}.
 *    @llrref{LLRQ_DEBUG_POK_FATAL_01}
 * 6. Call @p ja_inf_loop(). @llrref{LLRQ_DEBUG_POK_FATAL_01}
 *
 * @calls
 * - ja_preempt_disable()
 * - jet_console_set_direct()
 * - jet_console_write()
 * - debug_strlen()
 * - pok_debug_print_current_state()
 * - ja_inf_loop()
 */
void pok_fatal (const char* message)
{
  // it can be called from a kernel thread
  // with preemption enabled
  // also, some bugs somehow reenable preemption
  // where it shouldn't be enabled
  ja_preempt_disable();
  // From now on, no timer interrupt empties the output buffer.
  jet_console_set_direct(TRUE);

  (void) jet_console_write ("FATAL ERROR: \n", 13);
  (void) jet_console_write (message , debug_strlen(message));

  POK_DEBUG_PRINT_CURRENT_STATE
  ja_inf_loop();
}

/**
 * @funcname hexdump
 *
 * @description
 * Prints a block of memory as hex bytes, 16 per line with their offset and
 * their printable characters.
 *
 * @params
 * @table
 * @row{addr, const void *, [in] The memory.}
 * @row{len, int32_t, [in] The number of bytes.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{buff, uint8_t[17], The printable characters of the current line}
 * @row{i, int32_t, The index of the byte}
 * @row{pc, const uint8_t *, The memory, as bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_DEBUG_HEXDUMP_01}: @p hexdump() shall print a block of memory
 *   on the console: 16 bytes per line in hexadecimal, after the offset of the
 *   line, followed by the bytes as characters, with a dot for each byte that is
 *   not printable.
 *   @traced_from{SRQ_JET_DBG_012}
 *   @traces_to{LLRQ_DEBUG_HEXDUMP_01, LLRQ_DEBUG_HEXDUMP_02,
 *     LLRQ_DEBUG_HEXDUMP_03, LLRQ_DEBUG_HEXDUMP_04, LLRQ_DEBUG_HEXDUMP_05,
 *     LLRQ_DEBUG_HEXDUMP_06, LLRQ_DEBUG_HEXDUMP_07}
 *
 * @llr
 * - @llrid{LLRQ_DEBUG_HEXDUMP_01}: If @p len is 0, @p hexdump() shall call
 *   @p printf() once with @p{"Len is zero\n"} and return.
 *   @traced_from{HLRQ_DEBUG_HEXDUMP_01}
 * - @llrid{LLRQ_DEBUG_HEXDUMP_02}: For each index @p i less than @p len that is
 *   a multiple of 16 and not 0, @p hexdump() shall call @p printf() with a
 *   format of two spaces and @p{"%%s\n"}, and the characters of the line
 *   before.
 *   @traced_from{HLRQ_DEBUG_HEXDUMP_01}
 * - @llrid{LLRQ_DEBUG_HEXDUMP_03}: For each index @p i less than @p len that is
 *   a multiple of 16, @p hexdump() shall then call @p printf() with a format of
 *   two spaces and @p{"%04x "}, and @p i.
 *   @traced_from{HLRQ_DEBUG_HEXDUMP_01}
 * - @llrid{LLRQ_DEBUG_HEXDUMP_04}: For each index @p i less than @p len,
 *   @p hexdump() shall call @p printf() with @p{" %02x"} and the byte @p i at
 *   @p addr.
 *   @traced_from{HLRQ_DEBUG_HEXDUMP_01}
 * - @llrid{LLRQ_DEBUG_HEXDUMP_05}: If the byte @p i is less than @p{0x20} or
 *   greater than @p{0x7e}, @p hexdump() shall put @p{'.'} at the index
 *   @p{i % 16} of the characters of the line, followed by @p{'\0'}.
 *   @traced_from{HLRQ_DEBUG_HEXDUMP_01}
 * - @llrid{LLRQ_DEBUG_HEXDUMP_06}: If the byte @p i is from @p{0x20} to
 *   @p{0x7e}, @p hexdump() shall put the byte at the index @p{i % 16} of the
 *   characters of the line, followed by @p{'\0'}.
 *   @traced_from{HLRQ_DEBUG_HEXDUMP_01}
 * - @llrid{LLRQ_DEBUG_HEXDUMP_07}: If @p len is not 0, @p hexdump() shall,
 *   after the bytes, call @p printf() with three spaces for each index from
 *   @p len up to the next multiple of 16, and then with a format of two spaces
 *   and @p{"%%s\n"}, and the characters of the line.
 *   @traced_from{HLRQ_DEBUG_HEXDUMP_01}
 *
 * @design
 * 1. Set @p pc to @p{(const uint8_t*)addr}. @llrref{LLRQ_DEBUG_HEXDUMP_04},
 *    @llrref{LLRQ_DEBUG_HEXDUMP_05}, @llrref{LLRQ_DEBUG_HEXDUMP_06}
 * 2. If @p len is equal to @p 0: @llrref{LLRQ_DEBUG_HEXDUMP_01}
 *    1. Call @p printf() with the argument @p{"Len is zero\n"}.
 *    2. Return.
 * 3. Set @p i to @p 0; then while @p i is less than @p len, repeat (after each
 *    pass: increment @p i): @llrref{LLRQ_DEBUG_HEXDUMP_02},
 *    @llrref{LLRQ_DEBUG_HEXDUMP_03}, @llrref{LLRQ_DEBUG_HEXDUMP_04},
 *    @llrref{LLRQ_DEBUG_HEXDUMP_05}, @llrref{LLRQ_DEBUG_HEXDUMP_06}
 *    1. If @p{(i % 16)} is equal to @p 0:
 *       1. If @p i is not equal to @p 0: @llrref{LLRQ_DEBUG_HEXDUMP_02}
 *          1. Call @p printf() with a format of two spaces and @p{"%%s\n"}, and
 *             @p buff.
 *       2. Call @p printf() with a format of two spaces and @p{"%04x "}, and
 *          @p i. @llrref{LLRQ_DEBUG_HEXDUMP_03}
 *    2. Call @p printf() with the arguments @p{" %02x"} and @p{pc[i]}.
 *       @llrref{LLRQ_DEBUG_HEXDUMP_04}
 *    3. If @p{pc[i]} is less than @p{0x20U} or @p{pc[i]} is greater than
 *       @p{0x7eU}: @llrref{LLRQ_DEBUG_HEXDUMP_05}
 *       1. Set @p{buff[i % 16]} to @p{'.'}.
 *    4. Otherwise: @llrref{LLRQ_DEBUG_HEXDUMP_06}
 *       1. Set @p{buff[i % 16]} to @p{pc[i]}.
 *    5. Set @p{buff[(i % 16) + 1]} to @p{'\0'}. @llrref{LLRQ_DEBUG_HEXDUMP_05},
 *       @llrref{LLRQ_DEBUG_HEXDUMP_06}
 * 4. While @p{(i % 16)} is not equal to @p 0: @llrref{LLRQ_DEBUG_HEXDUMP_07}
 *    1. Call @p printf() with a string of three spaces.
 *    2. Increment @p i.
 * 5. Call @p printf() with a format of two spaces and @p{"%%s\n"}, and @p buff.
 *    @llrref{LLRQ_DEBUG_HEXDUMP_07}
 *
 * @calls
 * - printf()
 */
void hexdump (const void *addr, int32_t len)
{
    int32_t i;
    uint8_t buff[17];
    const uint8_t *pc = (const uint8_t*)addr;

    if (len == 0) {
        (void) printf("Len is zero\n");
        return;
    }

    // Process every byte in the data.
    for (i = 0; i < len; i++) {
        // Multiple of 16 means new line (with line offset).

        if ((i % 16) == 0) {
            // Just don't print ASCII for the zeroth line.
            if (i != 0) {
                (void) printf("  %s\n", buff);
            }

            // Output the offset.
            (void) printf("  %04x ", i);
        }

        // Now the hex code for the specific character.
        (void) printf(" %02x", pc[i]);

        // And store a printable ASCII character for later.
        if ((pc[i] < 0x20U) || (pc[i] > 0x7eU)) {
            buff[i % 16] = '.';
        } else {
            buff[i % 16] = pc[i];
        }
        buff[(i % 16) + 1] = '\0';
    }

    // Pad out last line if not exactly 16 characters.
    while ((i % 16) != 0) {
        (void) printf("   ");
        i++;
    }

    // And print the final ASCII bit.
    (void) printf("  %s\n", buff);
}

#endif /* POK_CONFIG_NEEDS_DEBUG */
