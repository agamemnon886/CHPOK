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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; the partition
 * error handler takes a pok_bool_t; monitor() and
 * pok_monitor_thread_init() are declared with (void); atoi() is replaced
 * by parse_number(), which saturates instead of overflowing; negative
 * partition numbers are rejected (they were used as an array index);
 * command and partition loops use unsigned counters; NULL for null
 * pointers.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025:
 * monitor_process_error() has internal linkage; one declarator per
 * declaration; increments and assignments are separate statements; unused
 * parameters are cast to void; the operations structure is defined in the
 * function that uses it; runcmd() doesn't modify its parameter; operands
 * of mixed precedence are parenthesized; deviations are documented where
 * a guideline can't be followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: jet_space_layout_t, pok_part_ops_t; the macros, the
 * type and the declarations of the commands are moved to kernel/include/libc.h;
 * struct Command is the typedef command_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/monitor.c
 * (kernel/libc is split up: the GDB server, the monitor and readline are in
 * kernel/debug).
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
 * Modified by Kirill Brazhnikov, 2026-11-18: pok_network_thread_init() has no
 * requirements and no design: it is compiled only with POK_NEEDS_NETWORKING,
 * which no configuration defines.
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
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the stack of the monitor has
 * KERNEL_STACK_SIZE_DEFAULT bytes, as those of all others.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the reset command writes the
 * output buffer of the main console before the reset.
 */

/**
 * @file
 * The kernel monitor: a kernel-only partition that, when a character comes
 * on the main console, pauses the ARINC 653 partitions and runs a command
 * line (help, ps, info_partition, pause, resume, restart, reset, exit).
 */


#include <config.h>

#include <libc.h>
#include <asp/arch.h>
#include <core/partition_arinc.h>
#include <cons.h>

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): thread and object IDs are
 * the index of an element, computed as the difference between its address
 * and the start of its array.
 */


#ifdef POK_NEEDS_NETWORKING
/**
 * @funcname pok_network_thread_init
 *
 * @description
 * Sets up the network thread (old POK interface, POK_NEEDS_NETWORKING): its
 * entry and its context.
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
 * None.
 */
static void pok_network_thread_init(void)
{
    pok_threads[NETWORK_THREAD].entry = pok_network_thread;
    pok_threads[NETWORK_THREAD].sp = pok_context_create(NETWORK_THREAD, 4096, (uintptr_t) pok_network_thread);
}
#endif




/*
 *  Don't use '[' in your command!
 */



/*
 * Convert string in int
 */

/**
 * @funcname parse_number
 *
 * @description
 * Reads a decimal number at the start of a string, saturating at INT32_MAX.
 *
 * @params
 * @table
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return The number (0 if there are no digits).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{digit, int32_t, The value of the digit}
 * @row{i, int32_t, The index of the digit}
 * @row{n, int32_t, The number so far}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_PARSE_NUMBER_01}: @p parse_number() shall read the
 *   decimal number at the start of a word of a monitor command, 0 without
 *   digits, and at most @p INT32_MAX.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_PARSE_NUMBER_01, LLRQ_MONITOR_PARSE_NUMBER_02,
 *     LLRQ_MONITOR_PARSE_NUMBER_03}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_PARSE_NUMBER_01}: @p parse_number() shall return the
 *   decimal number of the digits (@p{'0'} to @p{'9'}) at the start of @p s, up
 *   to the first character that is less than @p{'0'} or greater than @p{'9'},
 *   and 0 if @p s starts with no digit.
 *   @traced_from{HLRQ_MONITOR_PARSE_NUMBER_01}
 * - @llrid{LLRQ_MONITOR_PARSE_NUMBER_02}: If the number is greater than
 *   @p INT32_MAX minus a digit, divided by 10, when it reads that digit,
 *   @p parse_number() shall replace the number with @p INT32_MAX.
 *   @traced_from{HLRQ_MONITOR_PARSE_NUMBER_01}
 * - @llrid{LLRQ_MONITOR_PARSE_NUMBER_03}: If the number is not greater than
 *   @p INT32_MAX minus a digit, divided by 10, when it reads that digit,
 *   @p parse_number() shall replace the number with 10 times the number plus
 *   the digit.
 *   @traced_from{HLRQ_MONITOR_PARSE_NUMBER_01}
 *
 * @design
 * 1. Set @p n to @p 0. @llrref{LLRQ_MONITOR_PARSE_NUMBER_01}
 * 2. Set @p i to @p 0; then while @p{s[i]} is greater than or equal to @p{'0'}
 *    and @p{s[i]} is less than or equal to @p{'9'}, repeat (after each pass:
 *    increment @p i): @llrref{LLRQ_MONITOR_PARSE_NUMBER_01},
 *    @llrref{LLRQ_MONITOR_PARSE_NUMBER_02},
 *    @llrref{LLRQ_MONITOR_PARSE_NUMBER_03}
 *    1. Set @p digit to @p{s[i] - '0'}.
 *    2. If @p n is greater than @p{((INT32_MAX - digit) / 10)}:
 *       @llrref{LLRQ_MONITOR_PARSE_NUMBER_02}
 *       1. Set @p n to @p INT32_MAX.
 *    3. Otherwise: @llrref{LLRQ_MONITOR_PARSE_NUMBER_03}
 *       1. Set @p n to @p{(10 * n) + digit}.
 * 3. Return @p n. @llrref{LLRQ_MONITOR_PARSE_NUMBER_01}
 *
 * @calls
 * None.
 */
/* Decimal number at the start of s (MISRA C:2025 Rule 21.7: not the library
 * function atoi). */
static int32_t parse_number(const char * s)
{
    int32_t i;
    int32_t n = 0;
    for (i = 0; (s[i] >= '0') && (s[i] <= '9'); ++i) {
        int32_t digit = s[i] - '0';

        // Saturate instead of overflowing.
        if (n > ((INT32_MAX - digit) / 10)) {
            n = INT32_MAX;
        } else {
            n = (10 * n) + digit;
        }
    }
    return n;
}

/* 
 * N-th bit means that N-th ARINC partition should paused when
 * monitor leaves active mode.
 */
static uint32_t partition_on_pause_bits = 0U;

/**
 * @funcname partition_pause_set
 *
 * @description
 * Records whether a partition is to stay paused after the monitor.
 *
 * @params
 * @table
 * @row{id, pok_partition_id_t, [in] The partition (below 32).}
 * @row{is_paused, uint8_t, [in] Non-zero to keep it paused.}
 * @endtable
 *
 * @globals
 * @table
 * @row{partition_on_pause_bits, uint32_t, One bit per partition kept paused}
 * @endtable
 *
 * @locals
 * @table
 * @row{mask, uint32_t, The partition's bit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_PARTITION_PAUSE_SET_01}: @p partition_pause_set() shall
 *   record whether a partition is to stay paused when the monitor is left.
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_DBG_016}
 *   @traces_to{LLRQ_MONITOR_PARTITION_PAUSE_SET_01,
 *     LLRQ_MONITOR_PARTITION_PAUSE_SET_02}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_PARTITION_PAUSE_SET_01}: If @p is_paused is not 0,
 *   @p partition_pause_set() shall set the bit @p id of
 *   @p partition_on_pause_bits.
 *   @traced_from{HLRQ_MONITOR_PARTITION_PAUSE_SET_01}
 * - @llrid{LLRQ_MONITOR_PARTITION_PAUSE_SET_02}: If @p is_paused is 0,
 *   @p partition_pause_set() shall clear the bit @p id of
 *   @p partition_on_pause_bits.
 *   @traced_from{HLRQ_MONITOR_PARTITION_PAUSE_SET_01}
 *
 * @design
 * 1. Set @p mask to @p{(uint32_t) 1U << id}.
 *    @llrref{LLRQ_MONITOR_PARTITION_PAUSE_SET_01},
 *    @llrref{LLRQ_MONITOR_PARTITION_PAUSE_SET_02}
 * 2. If @p is_paused is not equal to @p{0U}:
 *    @llrref{LLRQ_MONITOR_PARTITION_PAUSE_SET_01}
 *    1. Set the bits @p mask in @p partition_on_pause_bits.
 * 3. Otherwise: @llrref{LLRQ_MONITOR_PARTITION_PAUSE_SET_02}
 *    1. Keep only the bits @p{~mask} of @p partition_on_pause_bits.
 *
 * @calls
 * None.
 */
static void partition_pause_set(pok_partition_id_t id, uint8_t is_paused)
{
    assert(id < 32U);
    
    uint32_t mask = (uint32_t) 1U << id;
    
    if(is_paused != 0U) {
        partition_on_pause_bits |= mask;
    } else {
        partition_on_pause_bits &= (~mask);
    }
}
/**
 * @funcname partition_pause_get
 *
 * @description
 * Tells whether a partition is to stay paused after the monitor.
 *
 * @params
 * @table
 * @row{id, pok_partition_id_t, [in] The partition (below 32).}
 * @endtable
 *
 * @return 1 if it stays paused, 0 otherwise.
 *
 * @globals
 * @table
 * @row{partition_on_pause_bits, uint32_t, One bit per partition kept paused}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_PARTITION_PAUSE_GET_01}: If a partition is to stay
 *   paused when the monitor is left, @p partition_pause_get() shall return 1.
 *   @traced_from{SRQ_JET_DBG_016}
 *   @traces_to{LLRQ_MONITOR_PARTITION_PAUSE_GET_01}
 * - @hlrid{HLRQ_MONITOR_PARTITION_PAUSE_GET_02}: If a partition is to run again
 *   when the monitor is left, @p partition_pause_get() shall return 0.
 *   @traced_from{SRQ_JET_DBG_016}
 *   @traces_to{LLRQ_MONITOR_PARTITION_PAUSE_GET_01}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_PARTITION_PAUSE_GET_01}: @p partition_pause_get() shall
 *   return the bit @p id of @p partition_on_pause_bits, as 0 or 1.
 *   @traced_from{HLRQ_MONITOR_PARTITION_PAUSE_GET_01,
 *     HLRQ_MONITOR_PARTITION_PAUSE_GET_02}
 *
 * @design
 * 1. Return @p{(uint8_t) ((partition_on_pause_bits >> id) & 1U)}.
 *    @llrref{LLRQ_MONITOR_PARTITION_PAUSE_GET_01}
 *
 * @calls
 * None.
 */
static uint8_t partition_pause_get(pok_partition_id_t id)
{
    assert(id < 32U);
    
    return (uint8_t) ((partition_on_pause_bits >> id) & 1U);
}

static pok_bool_t want_to_exit = FALSE; 

static command_t commands[] = {
    { "help", "" , "Display all list of commands", mon_help },
    { "help_about" , "/command/" , "Display descriptions of this command", help_about},
    {"ps", "" ,"Display list of partition",print_partition},
    {"info_partition", "/N/" ,"Display information about partition N",info_partition},
    {"pause", "/N/" ,"Pause partition N",pause_N},
    {"resume", "/N/" ,"Continue partition N",resume_N},
    {"restart", "/N/" ,"Restart partition N",restart_N},
    {"reset", "" ,"reset cpu", cpu_reset},
    {"exit", "" ,"Exit from console",exit_from_monitor},
};

/* 
 * Implementations of monitor commands
 */

/**
 * @funcname mon_help
 *
 * @description
 * The help command: lists the commands with their descriptions.
 *
 * @params
 * @table
 * @row{argc, int32_t, [in] The number of words of the command line.}
 * @row{argv, char **, [in] The words.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{commands, command_t[9], The monitor's commands}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, size_t, The index of a command}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_MON_HELP_01}: If there is no argument, @p mon_help()
 *   shall show the commands of the monitor with their arguments and
 *   descriptions, and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_MON_HELP_02}
 * - @hlrid{HLRQ_MONITOR_MON_HELP_02}: If there are arguments, @p mon_help()
 *   shall print that there are too many and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_MON_HELP_01}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_MON_HELP_01}: If @p argc is greater than 1,
 *   @p mon_help() shall call @p printf() with
 *   @p{"Too many arguments for help!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_MON_HELP_02}
 * - @llrid{LLRQ_MONITOR_MON_HELP_02}: If @p argc is not greater than 1,
 *   @p mon_help() shall call @p printf() with @p{"%%s %%s- %%s\n"} and @p name,
 *   @p argc and @p desc of each of the @p{NCOMMANDS} elements of @p commands,
 *   in their order, and return 0.
 *   @traced_from{HLRQ_MONITOR_MON_HELP_01}
 *
 * @design
 * 1. If @p argc is greater than @p 1: @llrref{LLRQ_MONITOR_MON_HELP_01}
 *    1. Call @p printf() with the argument
 *       @p{"Too many arguments for help!\n"}.
 *    2. Return @p 0.
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{NCOMMANDS}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_MONITOR_MON_HELP_02}
 *    1. Call @p printf() with the arguments @p{"%%s %%s- %%s\n"},
 *       @p{commands[i].name}, @p{commands[i].argc} and @p{commands[i].desc}.
 * 3. Return @p 0. @llrref{LLRQ_MONITOR_MON_HELP_02}
 *
 * @calls
 * - printf()
 */
int32_t
mon_help(int32_t argc, char **argv)
{
    if (argc > 1){
        (void) printf("Too many arguments for help!\n");
        return 0;
    }
    size_t i;
    (void) argc;
    (void) argv;
    for (i = 0U; i < NCOMMANDS; i++) {
        (void) printf("%s %s- %s\n", commands[i].name,commands[i].argc,
                      commands[i].desc);
    }
    return 0;
}

/**
 * @funcname help_about
 *
 * @description
 * The help_about command: shows the description of one command.
 *
 * @params
 * @table
 * @row{argc, int32_t, [in] The number of words of the command line.}
 * @row{argv, char **, [in] The words (argv[1]: the command).}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{commands, command_t[9], The monitor's commands}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, size_t, The index of a command}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_HELP_ABOUT_01}: If the one argument is the name of a
 *   command of the monitor, @p help_about() shall show its description and
 *   return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_HELP_ABOUT_03}
 * - @hlrid{HLRQ_MONITOR_HELP_ABOUT_02}: If there are two or more arguments,
 *   @p help_about() shall print that there are too many and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_HELP_ABOUT_01}
 * - @hlrid{HLRQ_MONITOR_HELP_ABOUT_03}: If there is no argument,
 *   @p help_about() shall print that the name of the command is missing and
 *   return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_HELP_ABOUT_02}
 * - @hlrid{HLRQ_MONITOR_HELP_ABOUT_04}: If the argument is not the name of a
 *   command of the monitor, @p help_about() shall print that there is no such
 *   command and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_HELP_ABOUT_04}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_HELP_ABOUT_01}: If @p argc is greater than 2,
 *   @p help_about() shall call @p printf() with
 *   @p{"Too many arguments for help_about!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_HELP_ABOUT_02}
 * - @llrid{LLRQ_MONITOR_HELP_ABOUT_02}: If @p argc is 1, @p help_about() shall
 *   call @p printf() with @p{"Missing parameter - Name of command!\n"} and
 *   return 0.
 *   @traced_from{HLRQ_MONITOR_HELP_ABOUT_03}
 * - @llrid{LLRQ_MONITOR_HELP_ABOUT_03}: If @p argc is neither greater than 2
 *   nor equal to 1, and @p strcmp() returns 0 for @p{argv[1]} and @p name of an
 *   element of @p commands, @p help_about() shall call @p printf() with
 *   @p{"%%s\n"} and @p desc of the first such element, and return 0.
 *   @traced_from{HLRQ_MONITOR_HELP_ABOUT_01}
 * - @llrid{LLRQ_MONITOR_HELP_ABOUT_04}: If @p argc is neither greater than 2
 *   nor equal to 1, and @p strcmp() returns a value other than 0 for
 *   @p{argv[1]} and @p name of each of the @p{NCOMMANDS} elements of
 *   @p commands, @p help_about() shall call @p printf() with
 *   @p{"There is no such command!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_HELP_ABOUT_04}
 *
 * @design
 * 1. If @p argc is greater than @p 2: @llrref{LLRQ_MONITOR_HELP_ABOUT_01}
 *    1. Call @p printf() with the argument
 *       @p{"Too many arguments for help_about!\n"}.
 *    2. Return @p 0.
 * 2. If @p argc is equal to @p 1: @llrref{LLRQ_MONITOR_HELP_ABOUT_02}
 *    1. Call @p printf() with the argument
 *       @p{"Missing parameter - Name of command!\n"}.
 *    2. Return @p 0.
 * 3. Set @p i to @p{0U}; then while @p i is less than @p{NCOMMANDS}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_MONITOR_HELP_ABOUT_03},
 *    @llrref{LLRQ_MONITOR_HELP_ABOUT_04}
 *    1. If @p{strcmp(argv[1], commands[i].name)} is equal to @p 0:
 *       @llrref{LLRQ_MONITOR_HELP_ABOUT_03}
 *       1. Call @p printf() with the arguments @p{"%%s\n"} and
 *          @p{commands[i].desc}.
 *       2. Return @p 0.
 * 4. Call @p printf() with the argument @p{"There is no such command!\n"}.
 *    @llrref{LLRQ_MONITOR_HELP_ABOUT_04}
 * 5. Return @p 0. @llrref{LLRQ_MONITOR_HELP_ABOUT_04}
 *
 * @calls
 * - printf()
 * - strcmp()
 */
int32_t 
help_about(int32_t argc,char **argv)
{
    if (argc > 2){
        (void) printf("Too many arguments for help_about!\n");
        return 0;
    }
    if (argc == 1){
        (void) printf("Missing parameter - Name of command!\n");
        return 0;
    }    
    for (size_t i = 0U; i < NCOMMANDS; i++) {
        if (strcmp(argv[1], commands[i].name) == 0){
            (void) printf("%s\n",commands[i].desc);
            return 0;            
        }    
    }
    (void) printf("There is no such command!\n");
    return 0;
}

/**
 * @funcname print_partition
 *
 * @description
 * The ps command: lists the partitions with their mode and whether they are
 * paused.
 *
 * @params
 * @table
 * @row{argc, int32_t, [in] The number of words of the command line.}
 * @row{argv, char **, [in] The words.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{pok_partitions_arinc, pok_partition_arinc_t[], The ARINC 653 partitions
 *   (generated)}
 * @row{pok_partitions_arinc_n, const uint8_t, The number of ARINC 653
 *   partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a partition}
 * @row{part, pok_partition_arinc_t *, The partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_PRINT_PARTITION_01}: If there is no argument,
 *   @p print_partition() shall list the partitions of the module, by number and
 *   name, and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_PRINT_PARTITION_02,
 *     LLRQ_MONITOR_PRINT_PARTITION_03, LLRQ_MONITOR_PRINT_PARTITION_04}
 * - @hlrid{HLRQ_MONITOR_PRINT_PARTITION_02}: If there are arguments,
 *   @p print_partition() shall print that there are too many and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_PRINT_PARTITION_01}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_PRINT_PARTITION_01}: If @p argc is greater than 1,
 *   @p print_partition() shall call @p printf() with
 *   @p{"Too many arguments for ps!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_PRINT_PARTITION_02}
 * - @llrid{LLRQ_MONITOR_PRINT_PARTITION_02}: If @p argc is not greater than 1
 *   and @p pok_partitions_arinc_n is greater than 1, @p print_partition() shall
 *   call @p printf() with @p{"There are %%d partitions:\n"} and
 *   @p pok_partitions_arinc_n.
 *   @traced_from{HLRQ_MONITOR_PRINT_PARTITION_01}
 * - @llrid{LLRQ_MONITOR_PRINT_PARTITION_03}: If @p argc is not greater than 1
 *   and @p pok_partitions_arinc_n is not greater than 1, @p print_partition()
 *   shall call @p printf() with @p{"There is %%d partition:\n"} and
 *   @p pok_partitions_arinc_n.
 *   @traced_from{HLRQ_MONITOR_PRINT_PARTITION_01}
 * - @llrid{LLRQ_MONITOR_PRINT_PARTITION_04}: If @p argc is not greater than 1,
 *   @p print_partition() shall then call, for each @p i less than
 *   @p pok_partitions_arinc_n, @p printf() with @p{"Partition %%u: %%s"}, @p i
 *   and @p base_part.name of @p{pok_partitions_arinc[i]}, and @p printf() with
 *   @p{"\n"}, and return 0.
 *   @traced_from{HLRQ_MONITOR_PRINT_PARTITION_01}
 *
 * @design
 * 1. If @p argc is greater than @p 1: @llrref{LLRQ_MONITOR_PRINT_PARTITION_01}
 *    1. Call @p printf() with the argument @p{"Too many arguments for ps!\n"}.
 *    2. Return @p 0.
 * 2. If @p pok_partitions_arinc_n is greater than @p{1U}:
 *    @llrref{LLRQ_MONITOR_PRINT_PARTITION_02}
 *    1. Call @p printf() with the arguments @p{"There are %%d partitions:\n"}
 *       and @p pok_partitions_arinc_n.
 * 3. Otherwise: @llrref{LLRQ_MONITOR_PRINT_PARTITION_03}
 *    1. Call @p printf() with the arguments @p{"There is %%d partition:\n"} and
 *       @p pok_partitions_arinc_n.
 * 4. Set @p i to @p{0U}; then while @p i is less than
 *    @p pok_partitions_arinc_n, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_MONITOR_PRINT_PARTITION_04}
 *    1. Set @p part to the address of @p{pok_partitions_arinc[i]}.
 *    2. Call @p printf() with the arguments @p{"Partition %%u: %%s"}, @p i and
 *       @p{part->base_part.name}.
 *    3. Call @p printf() with the argument @p{"\n"}.
 * 5. Return @p 0. @llrref{LLRQ_MONITOR_PRINT_PARTITION_04}
 *
 * @calls
 * - printf()
 */
int32_t 
print_partition(int32_t argc, char **argv){

    if (argc > 1){
        (void) printf("Too many arguments for ps!\n");
        return 0;
    }

    if (pok_partitions_arinc_n > 1U) { 
        (void) printf("There are %d partitions:\n", pok_partitions_arinc_n);
    } else { 
        (void) printf("There is %d partition:\n", pok_partitions_arinc_n);
    }
   
    for (uint32_t i = 0U ; i < pok_partitions_arinc_n ; i++){
        pok_partition_arinc_t* part = &pok_partitions_arinc[i];
        (void) printf("Partition %u: %s", i, part->base_part.name);
        (void) printf("\n");    
    }

    (void) argc;
    (void) argv;
    return 0;
}

/**
 * @funcname info_partition
 *
 * @description
 * The info_partition command: shows a partition's state, memory, threads, lock
 * level and ports.
 *
 * @params
 * @table
 * @row{argc, int32_t, [in] The number of words of the command line.}
 * @row{argv, char **, [in] The words (argv[1]: the partition number).}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{pok_partitions_arinc, pok_partition_arinc_t[], The ARINC 653 partitions
 *   (generated)}
 * @row{pok_partitions_arinc_n, const uint8_t, The number of ARINC 653
 *   partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{current, ptrdiff_t, The current thread}
 * @row{locked, ptrdiff_t, The thread holding the lock}
 * @row{number, int32_t, The partition number}
 * @row{part, pok_partition_arinc_t *, The partition}
 * @row{space_layout, jet_space_layout_t, The partition's memory layout}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_INFO_PARTITION_01}: If the one argument is the number
 *   of a partition, @p info_partition() shall show its state: whether it stays
 *   paused, its memory, name, number of processes, period, duration, lock
 *   level, and its locking, current and main process, and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_INFO_PARTITION_04, LLRQ_MONITOR_INFO_PARTITION_05,
 *     LLRQ_MONITOR_INFO_PARTITION_06}
 * - @hlrid{HLRQ_MONITOR_INFO_PARTITION_02}: If the partition is not locked,
 *   @p info_partition() shall show @p UINT32_MAX as its locking process.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_INFO_PARTITION_07}
 * - @hlrid{HLRQ_MONITOR_INFO_PARTITION_03}: If there are two or more arguments,
 *   @p info_partition() shall print that there are too many and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_INFO_PARTITION_01}
 * - @hlrid{HLRQ_MONITOR_INFO_PARTITION_04}: If there is no argument,
 *   @p info_partition() shall print that the number of the partition is missing
 *   and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_INFO_PARTITION_02}
 * - @hlrid{HLRQ_MONITOR_INFO_PARTITION_05}: If the argument is not the number
 *   of a partition, @p info_partition() shall print that there is no such
 *   partition and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_INFO_PARTITION_03}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_INFO_PARTITION_01}: If @p argc is greater than 2,
 *   @p info_partition() shall call @p printf() with
 *   @p{"Too many arguments for info_partition!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_INFO_PARTITION_03}
 * - @llrid{LLRQ_MONITOR_INFO_PARTITION_02}: If @p argc is 1,
 *   @p info_partition() shall call @p printf() with
 *   @p{"Missing parameter - Number of partition!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_INFO_PARTITION_04}
 * - @llrid{LLRQ_MONITOR_INFO_PARTITION_03}: If @p argc is neither greater than
 *   2 nor equal to 1, and the result of @p parse_number() for @p{argv[1]} is
 *   less than 0 or is not less than @p pok_partitions_arinc_n,
 *   @p info_partition() shall call @p printf() with
 *   @p{"There is no such partition!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_INFO_PARTITION_05}
 * - @llrid{LLRQ_MONITOR_INFO_PARTITION_04}: If @p argc is neither greater than
 *   2 nor equal to 1, and the result of @p parse_number() for @p{argv[1]} (the
 *   number) is not less than 0 and is less than @p pok_partitions_arinc_n,
 *   @p info_partition() shall call @p ja_space_layout_get() with
 *   @p base_part.space_id of @p{pok_partitions_arinc[number]}, and then
 *   @p printf(), in this order, with @p{"\n\n"}, with
 *   @p{"Info about partition #%%d\n"} and the number, with
 *   @p{"is_paused = %%d\n"} and the result of @p partition_pause_get() for the
 *   number, with @p{"base_addr = %%p\n"} and @p kernel_addr of the layout, with
 *   @p{"base_vaddr = %%p\n"} and its @p user_addr, with @p{"size = 0x%%zx\n"}
 *   and its @p size, with @p{"name = %%s\n"} and @p base_part.name of the
 *   partition, with @p{"nthreads = %%lu\n"} and its @p nthreads, with
 *   @p{"period = %%lu\n"} and its @p base_part.period, with
 *   @p{"duration = %%lu\n"} and its @p base_part.duration, with
 *   @p{"lock_level = %%u\n"} and its @p lock_level, with
 *   @p{"prev_thread = %%u\n"} and the locking thread, with
 *   @p{"current_thread = %%u\n"} and the index of @p thread_current in
 *   @p threads, with @p{"thread_main = %%u\n"} and
 *   @p{POK_PARTITION_ARINC_MAIN_THREAD_ID}, and with @p{"\n\n"}.
 *   @traced_from{HLRQ_MONITOR_INFO_PARTITION_01}
 * - @llrid{LLRQ_MONITOR_INFO_PARTITION_05}: If @p argc is neither greater than
 *   2 nor equal to 1, and the number is not less than 0 and is less than
 *   @p pok_partitions_arinc_n, @p info_partition() shall return 0 after these
 *   calls.
 *   @traced_from{HLRQ_MONITOR_INFO_PARTITION_01}
 * - @llrid{LLRQ_MONITOR_INFO_PARTITION_06}: If @p lock_level of the partition
 *   is not 0, @p info_partition() shall give the index of @p thread_locked in
 *   @p threads as the locking thread.
 *   @traced_from{HLRQ_MONITOR_INFO_PARTITION_01}
 * - @llrid{LLRQ_MONITOR_INFO_PARTITION_07}: If @p lock_level of the partition
 *   is 0, @p info_partition() shall give @p UINT32_MAX as the locking thread.
 *   @traced_from{HLRQ_MONITOR_INFO_PARTITION_02}
 *
 * @design
 * 1. If @p argc is greater than @p 2: @llrref{LLRQ_MONITOR_INFO_PARTITION_01}
 *    1. Call @p printf() with the argument
 *       @p{"Too many arguments for info_partition!\n"}.
 *    2. Return @p 0.
 * 2. If @p argc is equal to @p 1: @llrref{LLRQ_MONITOR_INFO_PARTITION_02}
 *    1. Call @p printf() with the argument
 *       @p{"Missing parameter - Number of partition!\n"}.
 *    2. Return @p 0.
 * 3. Set @p number to @p 0. @llrref{LLRQ_MONITOR_INFO_PARTITION_03},
 *    @llrref{LLRQ_MONITOR_INFO_PARTITION_04},
 *    @llrref{LLRQ_MONITOR_INFO_PARTITION_05}
 * 4. Call @p parse_number() with the argument @p{argv[1]}, and store the result
 *    in @p number. @llrref{LLRQ_MONITOR_INFO_PARTITION_03},
 *    @llrref{LLRQ_MONITOR_INFO_PARTITION_04},
 *    @llrref{LLRQ_MONITOR_INFO_PARTITION_05}
 * 5. If @p number is less than @p 0 or @p number is greater than or equal to
 *    @p{(int32_t) pok_partitions_arinc_n}:
 *    @llrref{LLRQ_MONITOR_INFO_PARTITION_03}
 *    1. Call @p printf() with the argument @p{"There is no such partition!\n"}.
 *    2. Return @p 0.
 * 6. Set @p part to the address of @p{pok_partitions_arinc[number]}.
 *    @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 7. Call @p ja_space_layout_get() with the arguments
 *    @p{part->base_part.space_id} and the address of @p space_layout.
 *    @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 8. Call @p printf() with the argument @p{"\n\n"}.
 *    @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 9. Call @p printf() with the arguments @p{"Info about partition #%%d\n"} and
 *    @p number. @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 10. Call @p printf() with the arguments @p{"is_paused = %%d\n"} and
 *     @p{partition_pause_get(number)}. @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 11. Call @p printf() with the arguments @p{"base_addr = %%p\n"} and
 *     @p{(void *) space_layout.kernel_addr}.
 *     @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 12. Call @p printf() with the arguments @p{"base_vaddr = %%p\n"} and
 *     @p{(void *) space_layout.user_addr}.
 *     @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 13. Call @p printf() with the arguments @p{"size = 0x%%zx\n"} and
 *     @p space_layout.size. @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 14. Call @p printf() with the arguments @p{"name = %%s\n"} and
 *     @p{part->base_part.name}. @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 15. Call @p printf() with the arguments @p{"nthreads = %%lu\n"} and
 *     @p{(unsigned long)part->nthreads}.
 *     @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 16. Call @p printf() with the arguments @p{"period = %%lu\n"} and
 *     @p{(unsigned long)part->base_part.period}.
 *     @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 17. Call @p printf() with the arguments @p{"duration = %%lu\n"} and
 *     @p{(unsigned long)part->base_part.duration}.
 *     @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 18. Call @p printf() with the arguments @p{"lock_level = %%u\n"} and
 *     @p{(unsigned) part->lock_level}. @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 19. If @p{part->lock_level} is not equal to @p{0U}:
 *     @llrref{LLRQ_MONITOR_INFO_PARTITION_06}
 *     1. Set @p locked to @p{part->thread_locked - part->threads}.
 *     2. Call @p printf() with the arguments @p{"prev_thread = %%u\n"} and
 *        @p{(unsigned) locked}.
 * 20. Otherwise: @llrref{LLRQ_MONITOR_INFO_PARTITION_07}
 *     1. Call @p printf() with the arguments @p{"prev_thread = %%u\n"} and
 *        @p{(unsigned) UINT32_MAX}.
 * 21. Set @p current to @p{part->thread_current - part->threads}.
 *     @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 22. Call @p printf() with the arguments @p{"current_thread = %%u\n"} and
 *     @p{(unsigned) current}. @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 23. Call @p printf() with the arguments @p{"thread_main = %%u\n"} and
 *     @p{POK_PARTITION_ARINC_MAIN_THREAD_ID}.
 *     @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 24. Call @p printf() with the argument @p{"\n\n"}.
 *     @llrref{LLRQ_MONITOR_INFO_PARTITION_04}
 * 25. Return @p 0. @llrref{LLRQ_MONITOR_INFO_PARTITION_05}
 *
 * @calls
 * - printf()
 * - parse_number()
 * - ja_space_layout_get()
 * - partition_pause_get()
 */
int32_t info_partition(int32_t argc,char **argv){
    if (argc > 2){
        (void) printf("Too many arguments for info_partition!\n");
        return 0;
    }
    if (argc == 1){
        (void) printf("Missing parameter - Number of partition!\n");
        return 0;
    }    

    int32_t number = 0;
    number = parse_number(argv[1]);
    if ((number < 0) || (number >= (int32_t) pok_partitions_arinc_n)) {
        (void) printf("There is no such partition!\n");
        return 0;        
    }
    
    pok_partition_arinc_t* part = &pok_partitions_arinc[number];
    jet_space_layout_t space_layout;
    ja_space_layout_get(part->base_part.space_id, &space_layout);
    
    (void) printf("\n\n");
    (void) printf("Info about partition #%d\n",number);
    (void) printf("is_paused = %d\n", partition_pause_get(number));
    (void) printf("base_addr = %p\n", (void *) space_layout.kernel_addr);
    (void) printf("base_vaddr = %p\n", (void *) space_layout.user_addr);
    (void) printf("size = 0x%zx\n", space_layout.size);
    (void) printf("name = %s\n", part->base_part.name);
    (void) printf("nthreads = %lu\n", (unsigned long)part->nthreads);
    (void) printf("period = %lu\n", (unsigned long)part->base_part.period);
    (void) printf("duration = %lu\n", (unsigned long)part->base_part.duration);
    //printf("activation = %llu\n", part->base_part.activation);
    (void) printf("lock_level = %u\n", (unsigned) part->lock_level);
    if (part->lock_level != 0U) {
        ptrdiff_t locked = part->thread_locked - part->threads;

        (void) printf("prev_thread = %u\n", (unsigned) locked);
    } else {
        (void) printf("prev_thread = %u\n", (unsigned) UINT32_MAX);
    }
    ptrdiff_t current = part->thread_current - part->threads;

    (void) printf("current_thread = %u\n", (unsigned) current);
    (void) printf("thread_main = %u\n", POK_PARTITION_ARINC_MAIN_THREAD_ID);
#ifdef POK_NEEDS_IO
    //printf("io_min = %d\n",pok_partitions[number].io_min);        
    //printf("io_max = %d\n",pok_partitions[number].io_max);        
#endif
    (void) printf("\n\n");

    return 0;
}

/**
 * @funcname pause_N
 *
 * @description
 * The pause command: keeps a partition paused after the monitor.
 *
 * @params
 * @table
 * @row{argc, int32_t, [in] The number of words of the command line.}
 * @row{argv, char **, [in] The words (argv[1]: the partition number).}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{pok_partitions_arinc_n, const uint8_t, The number of ARINC 653
 *   partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{number, int32_t, The partition number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_PAUSE_N_01}: If the one argument is the number of a
 *   partition, @p pause_N() shall make the partition stay paused when the
 *   monitor is left, print that it is paused, and return 0.
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_DBG_016}
 *   @traces_to{LLRQ_MONITOR_PAUSE_N_04}
 * - @hlrid{HLRQ_MONITOR_PAUSE_N_02}: If there are two or more arguments,
 *   @p pause_N() shall print that there are too many and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_PAUSE_N_01}
 * - @hlrid{HLRQ_MONITOR_PAUSE_N_03}: If there is no argument, @p pause_N()
 *   shall print that the number of the partition is missing and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_PAUSE_N_02}
 * - @hlrid{HLRQ_MONITOR_PAUSE_N_04}: If the argument is not the number of a
 *   partition, @p pause_N() shall print that there is no such partition and
 *   return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_PAUSE_N_03}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_PAUSE_N_01}: If @p argc is greater than 2, @p pause_N()
 *   shall call @p printf() with @p{"Too many arguments for pause!\n"} and
 *   return 0.
 *   @traced_from{HLRQ_MONITOR_PAUSE_N_02}
 * - @llrid{LLRQ_MONITOR_PAUSE_N_02}: If @p argc is 1, @p pause_N() shall call
 *   @p printf() with @p{"Missing parameter - Number of partition!\n"} and
 *   return 0.
 *   @traced_from{HLRQ_MONITOR_PAUSE_N_03}
 * - @llrid{LLRQ_MONITOR_PAUSE_N_03}: If @p argc is neither greater than 2 nor
 *   equal to 1, and the result of @p parse_number() for @p{argv[1]} is less
 *   than 0 or is not less than @p pok_partitions_arinc_n, @p pause_N() shall
 *   call @p printf() with @p{"There is no such partition!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_PAUSE_N_04}
 * - @llrid{LLRQ_MONITOR_PAUSE_N_04}: If @p argc is neither greater than 2 nor
 *   equal to 1, and the result of @p parse_number() for @p{argv[1]} is not less
 *   than 0 and is less than @p pok_partitions_arinc_n, @p pause_N() shall call
 *   @p partition_pause_set() with that number and 1, and then @p printf() with
 *   @p{"Partition %%d paused\n"} and the number, and return 0.
 *   @traced_from{HLRQ_MONITOR_PAUSE_N_01}
 *
 * @design
 * 1. If @p argc is greater than @p 2: @llrref{LLRQ_MONITOR_PAUSE_N_01}
 *    1. Call @p printf() with the argument
 *       @p{"Too many arguments for pause!\n"}.
 *    2. Return @p 0.
 * 2. If @p argc is equal to @p 1: @llrref{LLRQ_MONITOR_PAUSE_N_02}
 *    1. Call @p printf() with the argument
 *       @p{"Missing parameter - Number of partition!\n"}.
 *    2. Return @p 0.
 * 3. Set @p number to @p 0. @llrref{LLRQ_MONITOR_PAUSE_N_03},
 *    @llrref{LLRQ_MONITOR_PAUSE_N_04}
 * 4. Call @p parse_number() with the argument @p{argv[1]}, and store the result
 *    in @p number. @llrref{LLRQ_MONITOR_PAUSE_N_03},
 *    @llrref{LLRQ_MONITOR_PAUSE_N_04}
 * 5. If @p number is less than @p 0 or @p number is greater than or equal to
 *    @p{(int32_t) pok_partitions_arinc_n}: @llrref{LLRQ_MONITOR_PAUSE_N_03}
 *    1. Call @p printf() with the argument @p{"There is no such partition!\n"}.
 *    2. Return @p 0.
 * 6. Call @p partition_pause_set() with the arguments @p number and @p 1.
 *    @llrref{LLRQ_MONITOR_PAUSE_N_04}
 * 7. Call @p printf() with the arguments @p{"Partition %%d paused\n"} and
 *    @p number. @llrref{LLRQ_MONITOR_PAUSE_N_04}
 * 8. Return @p 0. @llrref{LLRQ_MONITOR_PAUSE_N_04}
 *
 * @calls
 * - printf()
 * - parse_number()
 * - partition_pause_set()
 */
int32_t 
pause_N(int32_t argc, char **argv){
    if (argc > 2){
        (void) printf("Too many arguments for pause!\n");
        return 0;
    }
    if (argc == 1){
        (void) printf("Missing parameter - Number of partition!\n");
        return 0;
    }    
    int32_t number = 0;
    number = parse_number(argv[1]);
    if ((number < 0) || (number >= (int32_t) pok_partitions_arinc_n)) {
        (void) printf("There is no such partition!\n");
        return 0;        
    }
    //Change mode of this partition to paused
    partition_pause_set(number, 1);
    (void) printf("Partition %d paused\n", number);

    return 0;
}

/**
 * @funcname resume_N
 *
 * @description
 * The resume command: lets a partition run after the monitor.
 *
 * @params
 * @table
 * @row{argc, int32_t, [in] The number of words of the command line.}
 * @row{argv, char **, [in] The words (argv[1]: the partition number).}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{pok_partitions_arinc_n, const uint8_t, The number of ARINC 653
 *   partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{number, int32_t, The partition number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_RESUME_N_01}: If the one argument is the number of a
 *   partition, @p resume_N() shall make the partition run again when the
 *   monitor is left, print that it is resumed, and return 0.
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_DBG_016}
 *   @traces_to{LLRQ_MONITOR_RESUME_N_04}
 * - @hlrid{HLRQ_MONITOR_RESUME_N_02}: If there are two or more arguments,
 *   @p resume_N() shall print that there are too many and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RESUME_N_01}
 * - @hlrid{HLRQ_MONITOR_RESUME_N_03}: If there is no argument, @p resume_N()
 *   shall print that the number of the partition is missing and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RESUME_N_02}
 * - @hlrid{HLRQ_MONITOR_RESUME_N_04}: If the argument is not the number of a
 *   partition, @p resume_N() shall print that there is no such partition and
 *   return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RESUME_N_03}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_RESUME_N_01}: If @p argc is greater than 2,
 *   @p resume_N() shall call @p printf() with
 *   @p{"Too many arguments for resume!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_RESUME_N_02}
 * - @llrid{LLRQ_MONITOR_RESUME_N_02}: If @p argc is 1, @p resume_N() shall call
 *   @p printf() with @p{"Missing parameter - Number of partition!\n"} and
 *   return 0.
 *   @traced_from{HLRQ_MONITOR_RESUME_N_03}
 * - @llrid{LLRQ_MONITOR_RESUME_N_03}: If @p argc is neither greater than 2 nor
 *   equal to 1, and the result of @p parse_number() for @p{argv[1]} is less
 *   than 0 or is not less than @p pok_partitions_arinc_n, @p resume_N() shall
 *   call @p printf() with @p{"There is no such partition!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_RESUME_N_04}
 * - @llrid{LLRQ_MONITOR_RESUME_N_04}: If @p argc is neither greater than 2 nor
 *   equal to 1, and the result of @p parse_number() for @p{argv[1]} is not less
 *   than 0 and is less than @p pok_partitions_arinc_n, @p resume_N() shall call
 *   @p partition_pause_set() with that number and 0, and then @p printf() with
 *   @p{"Partition %%d resumed\n"} and the number, and return 0.
 *   @traced_from{HLRQ_MONITOR_RESUME_N_01}
 *
 * @design
 * 1. If @p argc is greater than @p 2: @llrref{LLRQ_MONITOR_RESUME_N_01}
 *    1. Call @p printf() with the argument
 *       @p{"Too many arguments for resume!\n"}.
 *    2. Return @p 0.
 * 2. If @p argc is equal to @p 1: @llrref{LLRQ_MONITOR_RESUME_N_02}
 *    1. Call @p printf() with the argument
 *       @p{"Missing parameter - Number of partition!\n"}.
 *    2. Return @p 0.
 * 3. Set @p number to @p 0. @llrref{LLRQ_MONITOR_RESUME_N_03},
 *    @llrref{LLRQ_MONITOR_RESUME_N_04}
 * 4. Call @p parse_number() with the argument @p{argv[1]}, and store the result
 *    in @p number. @llrref{LLRQ_MONITOR_RESUME_N_03},
 *    @llrref{LLRQ_MONITOR_RESUME_N_04}
 * 5. If @p number is less than @p 0 or @p number is greater than or equal to
 *    @p{(int32_t) pok_partitions_arinc_n}: @llrref{LLRQ_MONITOR_RESUME_N_03}
 *    1. Call @p printf() with the argument @p{"There is no such partition!\n"}.
 *    2. Return @p 0.
 * 6. Call @p partition_pause_set() with the arguments @p number and @p 0.
 *    @llrref{LLRQ_MONITOR_RESUME_N_04}
 * 7. Call @p printf() with the arguments @p{"Partition %%d resumed\n"} and
 *    @p number. @llrref{LLRQ_MONITOR_RESUME_N_04}
 * 8. Return @p 0. @llrref{LLRQ_MONITOR_RESUME_N_04}
 *
 * @calls
 * - printf()
 * - parse_number()
 * - partition_pause_set()
 */
int32_t 
resume_N(int32_t argc, char **argv){

    if (argc > 2){
        (void) printf("Too many arguments for resume!\n");
        return 0;
    }
    if (argc == 1){
        (void) printf("Missing parameter - Number of partition!\n");
        return 0;
    }    

    int32_t number = 0;
    number = parse_number(argv[1]);
    if ((number < 0) || (number >= (int32_t) pok_partitions_arinc_n)) {
        (void) printf("There is no such partition!\n");
        return 0;        
    }
    //Change mode of this partition to not paused
    partition_pause_set(number, 0);
    (void) printf("Partition %d resumed\n",number);
    return 0;
}

/**
 * @funcname restart_N
 *
 * @description
 * The restart command: makes a partition restart (its context is dropped).
 *
 * @params
 * @table
 * @row{argc, int32_t, [in] The number of words of the command line.}
 * @row{argv, char **, [in] The words (argv[1]: the partition number).}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{pok_partitions_arinc, pok_partition_arinc_t[], The ARINC 653 partitions
 *   (generated)}
 * @row{pok_partitions_arinc_n, const uint8_t, The number of ARINC 653
 *   partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{number, int32_t, The partition number}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_RESTART_N_01}: If the one argument is the number of a
 *   partition, @p restart_N() shall make the partition start again at its entry
 *   the next time that it runs, print that it is restarted, and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RESTART_N_04}
 * - @hlrid{HLRQ_MONITOR_RESTART_N_02}: If there are two or more arguments,
 *   @p restart_N() shall print that there are too many and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RESTART_N_01}
 * - @hlrid{HLRQ_MONITOR_RESTART_N_03}: If there is no argument, @p restart_N()
 *   shall print that the number of the partition is missing and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RESTART_N_02}
 * - @hlrid{HLRQ_MONITOR_RESTART_N_04}: If the argument is not the number of a
 *   partition, @p restart_N() shall print that there is no such partition and
 *   return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RESTART_N_03}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_RESTART_N_01}: If @p argc is greater than 2,
 *   @p restart_N() shall call @p printf() with
 *   @p{"Too many arguments for restart!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_RESTART_N_02}
 * - @llrid{LLRQ_MONITOR_RESTART_N_02}: If @p argc is 1, @p restart_N() shall
 *   call @p printf() with @p{"Missing parameter - Number of partition!\n"} and
 *   return 0.
 *   @traced_from{HLRQ_MONITOR_RESTART_N_03}
 * - @llrid{LLRQ_MONITOR_RESTART_N_03}: If @p argc is neither greater than 2 nor
 *   equal to 1, and the result of @p parse_number() for @p{argv[1]} is less
 *   than 0 or is not less than @p pok_partitions_arinc_n, @p restart_N() shall
 *   call @p printf() with @p{"There is no such partition!\n"} and return 0.
 *   @traced_from{HLRQ_MONITOR_RESTART_N_04}
 * - @llrid{LLRQ_MONITOR_RESTART_N_04}: If @p argc is neither greater than 2 nor
 *   equal to 1, and the result of @p parse_number() for @p{argv[1]} is not less
 *   than 0 and is less than @p pok_partitions_arinc_n, @p restart_N() shall set
 *   @p base_part.sp of @p{pok_partitions_arinc[number]}, for that number, to
 *   NULL, and then call @p printf() with @p{"Partition %%d restarted\n"} and
 *   the number, and return 0.
 *   @traced_from{HLRQ_MONITOR_RESTART_N_01}
 *
 * @design
 * 1. If @p argc is greater than @p 2: @llrref{LLRQ_MONITOR_RESTART_N_01}
 *    1. Call @p printf() with the argument
 *       @p{"Too many arguments for restart!\n"}.
 *    2. Return @p 0.
 * 2. If @p argc is equal to @p 1: @llrref{LLRQ_MONITOR_RESTART_N_02}
 *    1. Call @p printf() with the argument
 *       @p{"Missing parameter - Number of partition!\n"}.
 *    2. Return @p 0.
 * 3. Set @p number to @p 0. @llrref{LLRQ_MONITOR_RESTART_N_03},
 *    @llrref{LLRQ_MONITOR_RESTART_N_04}
 * 4. Call @p parse_number() with the argument @p{argv[1]}, and store the result
 *    in @p number. @llrref{LLRQ_MONITOR_RESTART_N_03},
 *    @llrref{LLRQ_MONITOR_RESTART_N_04}
 * 5. If @p number is less than @p 0 or @p number is greater than or equal to
 *    @p{(int32_t) pok_partitions_arinc_n}: @llrref{LLRQ_MONITOR_RESTART_N_03}
 *    1. Call @p printf() with the argument @p{"There is no such partition!\n"}.
 *    2. Return @p 0.
 * 6. Set @p{pok_partitions_arinc[number].base_part.sp} to @p NULL.
 *    @llrref{LLRQ_MONITOR_RESTART_N_04}
 * 7. Call @p printf() with the arguments @p{"Partition %%d restarted\n"} and
 *    @p number. @llrref{LLRQ_MONITOR_RESTART_N_04}
 * 8. Return @p 0. @llrref{LLRQ_MONITOR_RESTART_N_04}
 *
 * @calls
 * - printf()
 * - parse_number()
 */
int32_t 
restart_N(int32_t argc, char **argv){

    if (argc > 2){
        (void) printf("Too many arguments for restart!\n");
        return 0;
    }
    if (argc == 1){
        (void) printf("Missing parameter - Number of partition!\n");
        return 0;
    }    

    int32_t number = 0;
    number = parse_number(argv[1]);
    if ((number < 0) || (number >= (int32_t) pok_partitions_arinc_n)) {
        (void) printf("There is no such partition!\n");
        return 0;        
    }

    // Restart partition via global scheduler.
    pok_partitions_arinc[number].base_part.sp = NULL;

    (void) printf("Partition %d restarted\n",number);

    return 0;
}

/**
 * @funcname exit_from_monitor
 *
 * @description
 * The exit command: leaves the monitor.
 *
 * @params
 * @table
 * @row{argc, int32_t, [in] The number of words (not used).}
 * @row{argv, char **, [in] The words (not used).}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * @table
 * @row{want_to_exit, pok_bool_t, Whether the monitor is to end}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_EXIT_FROM_MONITOR_01}: @p exit_from_monitor() shall end
 *   the command loop of the monitor and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_EXIT_FROM_MONITOR_01}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_EXIT_FROM_MONITOR_01}: @p exit_from_monitor() shall set
 *   @p want_to_exit to @p{TRUE} and return 0.
 *   @traced_from{HLRQ_MONITOR_EXIT_FROM_MONITOR_01}
 *
 * @design
 * 1. Set @p want_to_exit to @p{TRUE}.
 *    @llrref{LLRQ_MONITOR_EXIT_FROM_MONITOR_01}
 * 2. Return @p 0. @llrref{LLRQ_MONITOR_EXIT_FROM_MONITOR_01}
 *
 * @calls
 * None.
 */
int32_t 
exit_from_monitor(int32_t argc, char **argv){

    (void) argc;
    (void) argv;
    want_to_exit = TRUE;
    return 0;

}

/**
 * @funcname cpu_reset
 *
 * @description
 * The reset command: resets the CPU (the board).
 *
 * @params
 * @table
 * @row{argc, int32_t, [in] The number of words (not used).}
 * @row{argv, char **, [in] The words (not used).}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_CPU_RESET_01}: @p cpu_reset() shall reset the module
 *   after the main console has got all text of the output buffer.
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_CONS_014}
 *   @traces_to{LLRQ_MONITOR_CPU_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_CPU_RESET_01}: @p cpu_reset() shall call @p printf()
 *   with @p{"Rebooting\n"}, then @p ja_preempt_disable(),
 *   @p jet_console_set_direct() with @p{TRUE} and @p ja_cpu_reset(), and return
 *   0.
 *   @traced_from{HLRQ_MONITOR_CPU_RESET_01}
 *
 * @design
 * 1. Call @p printf() with the argument @p{"Rebooting\n"}.
 *    @llrref{LLRQ_MONITOR_CPU_RESET_01}
 * 2. Call @p ja_preempt_disable(). @llrref{LLRQ_MONITOR_CPU_RESET_01}
 * 3. Call @p jet_console_set_direct() with the argument @p{TRUE}.
 *    @llrref{LLRQ_MONITOR_CPU_RESET_01}
 * 4. Call @p ja_cpu_reset(). @llrref{LLRQ_MONITOR_CPU_RESET_01}
 * 5. Return @p 0. @llrref{LLRQ_MONITOR_CPU_RESET_01}
 *
 * @calls
 * - printf()
 * - ja_preempt_disable()
 * - jet_console_set_direct()
 * - ja_cpu_reset()
 */
int32_t cpu_reset(int32_t argc, char **argv)
{
    (void) argc;
    (void) argv;
    (void) printf("Rebooting\n");
    // The reset would come before the output buffer is empty.
    ja_preempt_disable();
    jet_console_set_direct(TRUE);
    ja_cpu_reset();

    return 0;
}



/*
 * Monitor command interpreter
 */


/**
 * @funcname runcmd
 *
 * @description
 * Splits a command line into words at whitespace and runs the command of the
 * first word.
 *
 * @params
 * @table
 * @row{line, char *, [in,out] The command line (changed: the words are
 *   NUL-terminated).}
 * @endtable
 *
 * @return The command's result, or 0 (no command, too many words, unknown
 *         command).
 *
 * @globals
 * @table
 * @row{commands, command_t[9], The monitor's commands}
 * @endtable
 *
 * @locals
 * @table
 * @row{argc, int32_t, The number of words}
 * @row{argv, char *[16], The words}
 * @row{buf, char *, The position in the line}
 * @row{i, size_t, The index of a command}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_RUNCMD_01}: If the first word of a command line, split
 *   into words at white space, is the name of a command of the monitor,
 *   @p runcmd() shall run the command with the words and return its result.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RUNCMD_01, LLRQ_MONITOR_RUNCMD_04}
 * - @hlrid{HLRQ_MONITOR_RUNCMD_02}: If a command line has too many words,
 *   @p runcmd() shall print that there are too many arguments and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RUNCMD_02}
 * - @hlrid{HLRQ_MONITOR_RUNCMD_03}: If a command line has no word, @p runcmd()
 *   shall return 0 without running a command.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RUNCMD_03}
 * - @hlrid{HLRQ_MONITOR_RUNCMD_04}: If the first word of a command line is not
 *   the name of a command of the monitor, @p runcmd() shall print that the
 *   command is unknown and return 0.
 *   @traced_from{SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_RUNCMD_05}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_RUNCMD_01}: @p runcmd() shall split @p line into words,
 *   replacing each character of @p{WHITESPACE} (@p strchr()) before a word with
 *   @p{'\0'} and taking as a word the characters up to the next character of
 *   @p{WHITESPACE} or the end of the line.
 *   @traced_from{HLRQ_MONITOR_RUNCMD_01}
 * - @llrid{LLRQ_MONITOR_RUNCMD_02}: If a word is found when @p{MAXARGS - 1}
 *   words have been taken, @p runcmd() shall call @p printf() with
 *   @p{"Too many arguments (max %%d)\n"} and @p{MAXARGS}, and return 0.
 *   @traced_from{HLRQ_MONITOR_RUNCMD_02}
 * - @llrid{LLRQ_MONITOR_RUNCMD_03}: If the line has no word, @p runcmd() shall
 *   return 0 without calling a command.
 *   @traced_from{HLRQ_MONITOR_RUNCMD_03}
 * - @llrid{LLRQ_MONITOR_RUNCMD_04}: If @p strcmp() returns 0 for the first word
 *   and @p name of an element of @p commands, @p runcmd() shall return the
 *   result of the function @p func of the first such element for the number of
 *   words and the array of the words, ended by NULL.
 *   @traced_from{HLRQ_MONITOR_RUNCMD_01}
 * - @llrid{LLRQ_MONITOR_RUNCMD_05}: If the line has a word and @p strcmp()
 *   returns a value other than 0 for the first word and @p name of each of the
 *   @p{NCOMMANDS} elements of @p commands, @p runcmd() shall call @p printf()
 *   with @p{"Unknown command '%%s'\n"} and the first word, and return 0.
 *   @traced_from{HLRQ_MONITOR_RUNCMD_04}
 *
 * @design
 * 1. Set @p buf to @p line. @llrref{LLRQ_MONITOR_RUNCMD_01}
 * 2. Set @p argc to @p 0. @llrref{LLRQ_MONITOR_RUNCMD_01}
 * 3. Set @p{argv[argc]} to @p NULL. @llrref{LLRQ_MONITOR_RUNCMD_01}
 * 4. While @p true is true: @llrref{LLRQ_MONITOR_RUNCMD_01},
 *    @llrref{LLRQ_MONITOR_RUNCMD_02}
 *    1. While the value at @p buf is not equal to @p{'\0'} and
 *       @p{strchr(WHITESPACE, *buf)} is not NULL:
 *       @llrref{LLRQ_MONITOR_RUNCMD_01}
 *       1. Set @p{*buf} to @p{'\0'}.
 *       2. Increment @p buf.
 *    2. If the value at @p buf is equal to @p{'\0'}:
 *       @llrref{LLRQ_MONITOR_RUNCMD_01}
 *       1. Leave the loop.
 *    3. If @p argc is equal to @p{(MAXARGS - 1)}:
 *       @llrref{LLRQ_MONITOR_RUNCMD_02}
 *       1. Call @p printf() with the arguments
 *          @p{"Too many arguments (max %%d)\n"} and @p{MAXARGS}.
 *       2. Return @p 0.
 *    4. Set @p{argv[argc]} to @p buf. @llrref{LLRQ_MONITOR_RUNCMD_01}
 *    5. Increment @p argc. @llrref{LLRQ_MONITOR_RUNCMD_01}
 *    6. While the value at @p buf is not equal to @p{'\0'} and
 *       @p{strchr(WHITESPACE, *buf)} is NULL: @llrref{LLRQ_MONITOR_RUNCMD_01}
 *       1. Increment @p buf.
 * 5. Set @p{argv[argc]} to @p NULL. @llrref{LLRQ_MONITOR_RUNCMD_01},
 *    @llrref{LLRQ_MONITOR_RUNCMD_04}
 * 6. If @p argc is equal to @p 0: @llrref{LLRQ_MONITOR_RUNCMD_03}
 *    1. Return @p 0.
 * 7. Set @p i to @p{0U}; then while @p i is less than @p{NCOMMANDS}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_MONITOR_RUNCMD_04},
 *    @llrref{LLRQ_MONITOR_RUNCMD_05}
 *    1. If @p{strcmp(argv[0], commands[i].name)} is equal to @p 0:
 *       @llrref{LLRQ_MONITOR_RUNCMD_04}
 *       1. Call the function @p{commands[i].func} with the arguments @p argc
 *          and @p argv, and return its result.
 * 8. Call @p printf() with the arguments @p{"Unknown command '%%s'\n"} and
 *    @p{argv[0]}. @llrref{LLRQ_MONITOR_RUNCMD_05}
 * 9. Return @p 0. @llrref{LLRQ_MONITOR_RUNCMD_05}
 *
 * @calls
 * - strchr()
 * - printf()
 * - strcmp()
 * - @p{commands[i].func()} (indirect)
 */
static int32_t
runcmd(char *line) 
{
    char *buf = line;
    int32_t argc;
    char *argv[MAXARGS];
    size_t i;

    // Parse the command buffer into whitespace-separated arguments
    argc = 0;
    argv[argc] = NULL;
    while (true) {
        // gobble whitespace
        while (((*buf) != '\0') && (strchr(WHITESPACE, *buf) != NULL)) {
            *buf = '\0';
            buf++;
        }
        if (*buf == '\0') {
            break;
        }

        // save and scan past next arg
        if (argc == (MAXARGS - 1)) {
            (void) printf("Too many arguments (max %d)\n", MAXARGS);
            return 0;
        }
        argv[argc] = buf;
        argc++;
        while (((*buf) != '\0') && (strchr(WHITESPACE, *buf) == NULL)) {
            buf++;
        }
    }
    argv[argc] = NULL;

    // Lookup and invoke the command
    if (argc == 0) {
        return 0;
    }
    for (i = 0U; i < NCOMMANDS; i++) {
        if (strcmp(argv[0], commands[i].name) == 0) {
            return commands[i].func(argc, argv);
        }
    }
    (void) printf("Unknown command '%s'\n", argv[0]);
    return 0;
}

/**
 * @funcname monitor
 *
 * @description
 * The monitor's command loop: reads a line with the prompt "K> " and runs it,
 * until the exit command.
 *
 * @globals
 * @table
 * @row{want_to_exit, pok_bool_t, Whether the monitor is to end}
 * @endtable
 *
 * @locals
 * @table
 * @row{buf, char *, The line read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_MONITOR_01}: @p monitor() shall greet the user and read
 *   and run monitor commands, after the prompt @p{"K> "}, until the exit
 *   command.
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_DBG_009}
 *   @traces_to{LLRQ_MONITOR_MONITOR_01, LLRQ_MONITOR_MONITOR_02,
 *     LLRQ_MONITOR_MONITOR_03, LLRQ_MONITOR_MONITOR_04}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_MONITOR_01}: @p monitor() shall set @p want_to_exit to
 *   @p{FALSE}, call @p printf() with @p{"Welcome to the monitor!\n"} and then
 *   with @p{"Type 'help' for a list of commands.\n"}, and then call
 *   @p readline() with @p{"K> "} while @p want_to_exit is false.
 *   @traced_from{HLRQ_MONITOR_MONITOR_01}
 * - @llrid{LLRQ_MONITOR_MONITOR_02}: If @p readline() returns a line and
 *   @p runcmd() returns a value less than 0 for it, @p monitor() shall return
 *   without calling @p readline() again.
 *   @traced_from{HLRQ_MONITOR_MONITOR_01}
 * - @llrid{LLRQ_MONITOR_MONITOR_03}: If @p readline() returns a line and
 *   @p runcmd() returns 0 or more for it, @p monitor() shall go on with the
 *   next line while @p want_to_exit is false.
 *   @traced_from{HLRQ_MONITOR_MONITOR_01}
 * - @llrid{LLRQ_MONITOR_MONITOR_04}: If @p readline() returns NULL,
 *   @p monitor() shall go on with the next line without calling @p runcmd().
 *   @traced_from{HLRQ_MONITOR_MONITOR_01}
 *
 * @design
 * 1. Set @p want_to_exit to @p{FALSE}. @llrref{LLRQ_MONITOR_MONITOR_01}
 * 2. Call @p printf() with the argument @p{"Welcome to the monitor!\n"}.
 *    @llrref{LLRQ_MONITOR_MONITOR_01}
 * 3. Call @p printf() with the argument
 *    @p{"Type 'help' for a list of commands.\n"}.
 *    @llrref{LLRQ_MONITOR_MONITOR_01}
 * 4. While @p want_to_exit is false: @llrref{LLRQ_MONITOR_MONITOR_01},
 *    @llrref{LLRQ_MONITOR_MONITOR_02}, @llrref{LLRQ_MONITOR_MONITOR_03},
 *    @llrref{LLRQ_MONITOR_MONITOR_04}
 *    1. Call @p readline() with the argument @p{"K> "}, and store the result in
 *       @p buf. @llrref{LLRQ_MONITOR_MONITOR_01}
 *    2. If @p buf is not NULL: @llrref{LLRQ_MONITOR_MONITOR_02},
 *       @llrref{LLRQ_MONITOR_MONITOR_03}, @llrref{LLRQ_MONITOR_MONITOR_04}
 *       1. If @p{runcmd(buf)} is less than @p 0:
 *          @llrref{LLRQ_MONITOR_MONITOR_02}, @llrref{LLRQ_MONITOR_MONITOR_03}
 *          1. Leave the loop.
 *
 * @calls
 * - printf()
 * - readline()
 * - runcmd()
 */
void
monitor(void)
{
    char *buf;
    want_to_exit = FALSE;
    (void) printf("Welcome to the monitor!\n");
    (void) printf("Type 'help' for a list of commands.\n");


    while (!want_to_exit) {
        buf = readline("K> ");
        if (buf != NULL) {
            if (runcmd(buf) < 0) {
                break;
            }
        }
            
    }
}


/**
 * @funcname monitor_start_func
 *
 * @description
 * The start operation of the monitor partition: forever, when a character comes
 * on the main console, pauses every partition, runs the monitor, then resumes
 * the partitions not kept paused.
 *
 * @globals
 * @table
 * @row{pok_partitions_arinc, pok_partition_arinc_t[], The ARINC 653 partitions
 *   (generated)}
 * @row{pok_partitions_arinc_n, const uint8_t, The number of ARINC 653
 *   partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, pok_partition_id_t, The index of a partition}
 * @row{part, pok_partition_arinc_t *, The partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_MONITOR_START_FUNC_01}: @p monitor_start_func() shall,
 *   when a character is typed on the main console, pause every partition, run
 *   the monitor, and then resume the partitions that are not kept paused.
 *   @traced_from{SRQ_JET_DBG_008, SRQ_JET_DBG_016}
 *   @traces_to{LLRQ_MONITOR_MONITOR_START_FUNC_01,
 *     LLRQ_MONITOR_MONITOR_START_FUNC_02, LLRQ_MONITOR_MONITOR_START_FUNC_03,
 *     LLRQ_MONITOR_MONITOR_START_FUNC_04, LLRQ_MONITOR_MONITOR_START_FUNC_05,
 *     LLRQ_MONITOR_MONITOR_START_FUNC_06}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_MONITOR_START_FUNC_01}: @p monitor_start_func() shall
 *   first call @p partition_pause_set() with @p i and 1 for each @p i less than
 *   @p pok_partitions_arinc_n, and then call @p data_to_read_0() again and
 *   again, without returning.
 *   @traced_from{HLRQ_MONITOR_MONITOR_START_FUNC_01}
 * - @llrid{LLRQ_MONITOR_MONITOR_START_FUNC_02}: If @p data_to_read_0() returns
 *   1, @p monitor_start_func() shall call @p pok_preemption_disable(), then,
 *   for each partition @p{pok_partitions_arinc[i]} whose @p base_part.is_paused
 *   is false, call @p partition_pause_set() with @p i and 0 and set its
 *   @p base_part.is_paused to @p{TRUE}, and then call
 *   @p pok_preemption_enable() and @p monitor().
 *   @traced_from{HLRQ_MONITOR_MONITOR_START_FUNC_01}
 * - @llrid{LLRQ_MONITOR_MONITOR_START_FUNC_03}: For a partition whose
 *   @p base_part.is_paused is true at that time, @p monitor_start_func() shall
 *   leave its @p base_part.is_paused as it is, without calling
 *   @p partition_pause_set() for it.
 *   @traced_from{HLRQ_MONITOR_MONITOR_START_FUNC_01}
 * - @llrid{LLRQ_MONITOR_MONITOR_START_FUNC_04}: When @p monitor() returns,
 *   @p monitor_start_func() shall call @p pok_preemption_disable(), set
 *   @p base_part.is_paused to @p{FALSE} for each partition @p i for which
 *   @p partition_pause_get() returns 0, and then call
 *   @p pok_preemption_enable().
 *   @traced_from{HLRQ_MONITOR_MONITOR_START_FUNC_01}
 * - @llrid{LLRQ_MONITOR_MONITOR_START_FUNC_05}: For a partition for which
 *   @p partition_pause_get() returns a value other than 0 at that time,
 *   @p monitor_start_func() shall leave its @p base_part.is_paused as it is.
 *   @traced_from{HLRQ_MONITOR_MONITOR_START_FUNC_01}
 * - @llrid{LLRQ_MONITOR_MONITOR_START_FUNC_06}: If @p data_to_read_0() returns
 *   a value other than 1, @p monitor_start_func() shall call neither
 *   @p pok_preemption_disable() nor @p monitor().
 *   @traced_from{HLRQ_MONITOR_MONITOR_START_FUNC_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than
 *    @p pok_partitions_arinc_n, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_01}
 *    1. Call @p partition_pause_set() with the arguments @p i and @p{1U}.
 * 2. Repeat forever: @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_01}
 *    1. If @p data_to_read_0() is equal to @p 1:
 *       @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_02},
 *       @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_03},
 *       @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_04},
 *       @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_05},
 *       @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_06}
 *       1. Call @p pok_preemption_disable().
 *          @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_02}
 *       2. Set @p i to @p{0U}; then while @p i is less than
 *          @p pok_partitions_arinc_n, repeat (after each pass: increment @p i):
 *          @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_02},
 *          @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_03}
 *          1. Set @p part to the address of @p{pok_partitions_arinc[i]}.
 *          2. If @p{part->base_part.is_paused} is false:
 *             1. Call @p partition_pause_set() with the arguments @p i and
 *                @p{0U}. @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_02}
 *             2. Set @p{part->base_part.is_paused} to @p{TRUE}.
 *                @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_02}
 *       3. Call @p pok_preemption_enable().
 *          @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_02}
 *       4. Call @p monitor(). @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_02}
 *       5. Call @p pok_preemption_disable().
 *          @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_04}
 *       6. Set @p i to @p{0U}; then while @p i is less than
 *          @p pok_partitions_arinc_n, repeat (after each pass: increment @p i):
 *          @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_04},
 *          @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_05}
 *          1. If @p{partition_pause_get(i)} is equal to @p{0U}:
 *             1. Set @p{pok_partitions_arinc[i].base_part.is_paused} to
 *                @p{FALSE}. @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_04}
 *       7. Call @p pok_preemption_enable().
 *          @llrref{LLRQ_MONITOR_MONITOR_START_FUNC_04}
 *
 * @calls
 * - partition_pause_set()
 * - data_to_read_0()
 * - pok_preemption_disable()
 * - pok_preemption_enable()
 * - monitor()
 * - partition_pause_get()
 */
static void monitor_start_func(void)
{
    for (pok_partition_id_t i = 0U; i < pok_partitions_arinc_n; i++){
        partition_pause_set(i, 1U);
    }
    for (;;) {
        if (data_to_read_0() == 1) {
            /*
             * Set all partitions on pause
             */
            pok_preemption_disable();
            for (pok_partition_id_t i = 0U; i < pok_partitions_arinc_n; i++){
                pok_partition_arinc_t* part = &pok_partitions_arinc[i];
                if (!part->base_part.is_paused){ 
                    partition_pause_set(i, 0U);
                    part->base_part.is_paused = TRUE;
                }
            }
            pok_preemption_enable();
            
            monitor();

            pok_preemption_disable();
            for (pok_partition_id_t i = 0U; i < pok_partitions_arinc_n; i++){
                if (partition_pause_get(i) == 0U){ 
                    pok_partitions_arinc[i].base_part.is_paused = FALSE;
                }
            }
            pok_preemption_enable();
        }
    }
}

/**
 * @funcname monitor_process_error
 *
 * @description
 * The error processing of the monitor partition: any error in it is fatal.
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
 * - @hlrid{HLRQ_MONITOR_MONITOR_PROCESS_ERROR_01}: @p monitor_process_error()
 *   shall treat any error of the monitor partition as fatal.
 *   @traced_from{SRQ_JET_HM_010}
 *   @traces_to{LLRQ_MONITOR_MONITOR_PROCESS_ERROR_01}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_MONITOR_PROCESS_ERROR_01}: @p monitor_process_error()
 *   shall call @p pok_fatal() with @p{"Error in monitor"}.
 *   @traced_from{HLRQ_MONITOR_MONITOR_PROCESS_ERROR_01}
 *
 * @design
 * 1. Call @p pok_fatal() with the argument @p{"Error in monitor"}.
 *    @llrref{LLRQ_MONITOR_MONITOR_PROCESS_ERROR_01}
 *
 * @calls
 * - pok_fatal()
 */
static void monitor_process_error(pok_system_state_t partition_state,
        pok_error_id_t error_id,
        pok_bool_t state_byte_preempt_local,
        void* failed_address)
{
    (void) partition_state;
    (void) error_id;
    (void) state_byte_preempt_local;
    (void) failed_address;
    pok_fatal("Error in monitor");
}


/**
 * @funcname pok_monitor_thread_init
 *
 * @description
 * Initializes the monitor partition at boot (POK_NEEDS_MONITOR): a kernel-only
 * partition running monitor_start_func().
 *
 * @globals
 * @table
 * @row{partition_monitor, pok_partition_t, The monitor partition}
 * @row{partition_sched_ops_kernel, const pok_part_sched_ops_t, The scheduler
 *   operations of kernel-only partitions}
 * @endtable
 *
 * @locals
 * @table
 * @row{monitor_operations, static const pok_part_ops_t, The operations of the
 *   monitor partition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MONITOR_POK_MONITOR_THREAD_INIT_01}:
 *   @p pok_monitor_thread_init() shall set up, at boot, the monitor as a
 *   kernel-only partition that runs the monitor's start function.
 *   @traced_from{SRQ_JET_PART_010, SRQ_JET_DBG_008}
 *   @traces_to{LLRQ_MONITOR_POK_MONITOR_THREAD_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_MONITOR_POK_MONITOR_THREAD_INIT_01}:
 *   @p pok_monitor_thread_init() shall call @p pok_partition_init() with the
 *   address of @p partition_monitor, set its @p part_sched_ops to the address
 *   of @p partition_sched_ops_kernel, its @p part_ops to the address of
 *   @p monitor_operations (whose @p{start} is @p{monitor_start_func} and whose
 *   @p process_partition_error is @p{monitor_process_error}) and its
 *   @p initial_sp to the result of @p pok_stack_alloc() for
 *   @p{KERNEL_STACK_SIZE_DEFAULT}.
 *   @traced_from{HLRQ_MONITOR_POK_MONITOR_THREAD_INIT_01}
 *
 * @design
 * 1. Call @p pok_partition_init() with the address of @p partition_monitor.
 *    @llrref{LLRQ_MONITOR_POK_MONITOR_THREAD_INIT_01}
 * 2. Set @p partition_monitor.part_sched_ops to the address of
 *    @p partition_sched_ops_kernel.
 *    @llrref{LLRQ_MONITOR_POK_MONITOR_THREAD_INIT_01}
 * 3. Set @p partition_monitor.part_ops to the address of @p monitor_operations.
 *    @llrref{LLRQ_MONITOR_POK_MONITOR_THREAD_INIT_01}
 * 4. Call @p pok_stack_alloc() with the argument @p{KERNEL_STACK_SIZE_DEFAULT},
 *    and store the result in @p partition_monitor.initial_sp.
 *    @llrref{LLRQ_MONITOR_POK_MONITOR_THREAD_INIT_01}
 *
 * @calls
 * - pok_partition_init()
 * - pok_stack_alloc()
 */
void pok_monitor_thread_init(void)
{
    static const pok_part_ops_t monitor_operations =
    {
        .start = monitor_start_func,
        .process_partition_error = monitor_process_error
    };

#ifdef POK_NEEDS_MONITOR
    pok_partition_init(&partition_monitor);

    partition_monitor.part_sched_ops = &partition_sched_ops_kernel;
    partition_monitor.part_ops = &monitor_operations;
    partition_monitor.initial_sp =
        pok_stack_alloc(KERNEL_STACK_SIZE_DEFAULT);
#endif
}

