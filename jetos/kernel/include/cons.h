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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; __user/__kuser are renamed
 * JET_USER/JET_KUSER.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; struct jet_console is the typedef jet_console_t; jet_iostream_t
 * is used by its typedef name; Doxygen comments for the file and its types.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macro CONSBUFSIZE and the type
 * cons_buffer_t of kernel/libc/console.c are moved here; the enum types are
 * named with _e: pok_ret_e (was pok_ret_t); the Doxygen comment of the file is
 * removed (header files are not documented).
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
 * Modified by Kirill Brazhnikov, 2026-12-27: the output buffer of the main
 * console, its limits and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: CONS_SLOT_PARTS.
 */

#ifndef JET_CONS_H
#define JET_CONS_H

#include <types.h>
#include <asp/cons.h>
#include <asp/stack.h>
#include <common.h>
#include <errno.h>
#include <stdint.h>

/* 
 * Do-nothing stream.
 * 
 * Everything which is written to it disappears.
 * 
 * Reading from it always returns 0.
 * 
 * Exposed for future use.
 */
extern jet_iostream_t jet_stream_null;

/**
 * @typename jet_console_t
 *
 * @description
 * Console which incorporates write and read streams.
 */
typedef struct {
    /**
     * Stream for write. Not NULL.
     */
    jet_iostream_t* write_stream;
    /**
     * Stream for read. Not NULL.
     */
    jet_iostream_t* read_stream;
} jet_console_t;

/* 
 * Main and debug consoles.
 * 
 * Exposed for future use.
 */
extern jet_console_t jet_console_main;
extern jet_console_t jet_console_debug;

/* 
 * Read characters from console until 'length' characters has been read
 * or none characters are left in the console.
 */
/** @prototypes */
size_t jet_console_read(char* s, size_t length);

/*
 * Write a text of the kernel into the main console: through its output buffer,
 * or directly (jet_console_set_direct()). It doesn't wait for room in the
 * buffer: a text that has none is lost, and the console says later how many
 * characters are. While the buffer is used, it has to be called with interrupts
 * disabled.
 *
 * Always returns 'length'.
 */
size_t jet_console_write(const char* s, size_t length);

/*
 * Write a text of the current partition into the output buffer of the main
 * console. Waits, with interrupts enabled, until the buffer has taken the whole
 * text. Has to be called with interrupts enabled.
 */
void jet_console_write_partition(const char* s, size_t length);

/* Create the output buffer of the main console, and use it from now on. */
void jet_console_start(void);

/*
 * Whether the main console is written directly, waiting for the device, instead
 * of through its output buffer. Has to be called with interrupts disabled.
 */
void jet_console_set_direct(pok_bool_t is_direct);

/*
 * Wait until the device has taken the whole output buffer. Has to be called
 * with interrupts disabled.
 */
void jet_console_flush(void);

/*
 * Give the device what it can take now from the output buffer, at most
 * CONS_SEND_SIZE characters. Has to be called with interrupts disabled.
 */
void jet_console_send(void);

/* Whether the output buffer has characters that the device hasn't taken yet. */
pok_bool_t jet_console_is_waiting(void);

/*
 * Whether the kernel can write CONS_KERNEL_ROOM characters without losing any.
 * Has to be called with interrupts disabled.
 */
pok_bool_t jet_console_has_room(void);

/* 
 * Read characters from debug console until 'length' characters has been read
 * or none characters are left in the console.
 */
size_t jet_console_read_debug(char* s, size_t length);

/*
 * Write characters into debug console until all of them will be written.
 * 
 * Currently always returns 'length'.
 */
size_t jet_console_write_debug(const char* s, size_t length);


/* Syscall for write into main console from user space. */
int32_t jet_console_write_user(const char* JET_USER s, size_t length);


// Functions for backward compatibility. TODO: Remove them and their usage.
pok_bool_t pok_cons_write (const char* s,
                       size_t length);
pok_bool_t pok_cons_write_1 (const char* s,
                       size_t length);

int32_t data_to_read_0(void);
int32_t read_serial_0(void);
int32_t data_to_read_1(void);
int32_t read_serial_1(void);

/** @endprototypes */

/**
 * @name Output buffer of the main console
 * Its shares, and how much is done at once with interrupts disabled.
 * @{
 */
/**
 * @macroname CONS_SHARE_SIZE
 *
 * @description
 * How many characters the kernel can have in the output buffer of the main
 * console at most, and so can each partition: its share. The buffer has room
 * for all shares, so that a partition which writes much takes no room from the
 * others. At 38400 baud, a serial line needs half a second for a share.
 */
#define CONS_SHARE_SIZE 2048U

/**
 * @macroname CONS_KERNEL_SHARE
 *
 * @description
 * The number of the share of the kernel. The share of a partition has the
 * number of its space (space_id), which begins with 1.
 */
#define CONS_KERNEL_SHARE 0U

/**
 * @macroname CONS_WRITE_SIZE
 *
 * @description
 * How many characters go into the output buffer at once, with interrupts
 * disabled. A text of a partition that isn't longer stays in one piece on the
 * console. The buffer of a stream of libc has as many (BUFSIZ).
 */
#define CONS_WRITE_SIZE 256U

/**
 * @macroname CONS_SEND_SIZE
 *
 * @description
 * How many characters the device gets at once, with interrupts disabled: as
 * many as the transmit FIFO of a 16550 has.
 */
#define CONS_SEND_SIZE 16U

/**
 * @macroname CONS_SEND_PERIOD
 *
 * @description
 * The time between two interrupts of the timer that give the device the next
 * characters while nothing else happens, in ns: at 38400 baud, a line has sent
 * CONS_SEND_SIZE characters by then, and a 16550 takes the next ones. It is
 * less in a short slot (CONS_SLOT_PARTS).
 */
#define CONS_SEND_PERIOD 4000000

/**
 * @macroname CONS_SLOT_PARTS
 *
 * @description
 * The timer interrupts for the console after the duration of the slot divided
 * by this, if that is less than CONS_SEND_PERIOD: in the middle of a short
 * slot, far from its start and from its end.
 */
#define CONS_SLOT_PARTS 2

/**
 * @macroname CONS_KERNEL_ROOM
 *
 * @description
 * How many characters have room in the share of the kernel when printf() begins
 * with interrupts enabled (jet_console_has_room()): half of the share, more
 * than any message of the kernel has.
 */
#define CONS_KERNEL_ROOM (CONS_SHARE_SIZE / 2U)

/**
 * @macroname CONS_LOST_SIZE
 *
 * @description
 * The room that the share of the kernel must have for the line which says how
 * many characters of the kernel are lost: it is longer than this line can be.
 */
#define CONS_LOST_SIZE 64U

/**
 * @macroname CONS_LOST_DIGITS
 *
 * @description
 * The most digits that the number in this line can have: it has 32 bits.
 */
#define CONS_LOST_DIGITS 10U

/**
 * @macroname CONS_LOST_BASE
 *
 * @description
 * The base of the number in this line: it is decimal.
 */
#define CONS_LOST_BASE 10U
/** @} */

/**
 * @typename cons_char_t
 *
 * @description
 * A character in the output buffer of the main console.
 */
typedef struct {
    char c; /**< The character. */
    uint8_t share; /**< The number of the share that it is in. */
} cons_char_t;

/**
 * @typename cons_output_t
 *
 * @description
 * The output buffer of the main console: the characters that the device hasn't
 * taken yet, in the order in which they were written. It is only used with
 * interrupts disabled.
 */
typedef struct {
    cons_char_t* chars; /**< The ring buffer. */
    uint32_t* used; /**< How many characters each share has in it. */
    uint32_t size; /**< The room for characters in the ring buffer. */
    uint32_t count; /**< The number of characters in it. */
    uint32_t rpos; /**< Where the next character is read. */
    uint32_t wpos; /**< Where the next character is written. */
    /**
     * How many characters of the kernel had no room since the last line which
     * said so.
     */
    uint32_t lost;
    /**
     * Whether the console is written directly: before the schedule starts, and
     * when the module stops.
     */
    pok_bool_t is_direct;
} cons_output_t;

/**
 * @macroname JET_CONSOLE_MEMORY
 *
 * @description
 * How many bytes jet_console_start() takes from the heap of the kernel.
 *
 * @params_macro
 * @row{partitions, @d{The number of the ARINC 653 partitions.}}
 * @endtable
 */
#define JET_CONSOLE_MEMORY(partitions) \
    JET_ROUND_UP(((partitions) + 1U) \
        * ((CONS_SHARE_SIZE * sizeof(cons_char_t)) + sizeof(uint32_t)), \
        JA_STACK_ALIGN)

/**
 * @macroname CONSBUFSIZE
 *
 * @description
 * The size of the ring buffer of the characters read from the main console
 * (cons_buffer_t).
 */
#define CONSBUFSIZE 512U

/**
 * @typename cons_buffer_t
 *
 * @description
 * The ring buffer of the characters read from the main console and not yet
 * taken by getchar() (cons_intr() fills it).
 */
typedef struct {
    uint8_t buf[CONSBUFSIZE]; /**< The characters. */
    uint32_t rpos; /**< Where the next character is read. */
    uint32_t wpos; /**< Where the next character is written. */
} cons_buffer_t;

#endif /* JET_CONS_H */
