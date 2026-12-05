/*
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; getchar() no
 * longer has i386 code.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: increments and
 * assignments are separate statements.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro and the type are moved
 * to kernel/include/cons.h; struct cons_buffer is the typedef cons_buffer_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/console.c
 * (kernel/libc is split up: the routines only the kernel uses are in
 * kernel/core).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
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
 * Modified by Kirill Brazhnikov, 2026-12-05: the function headers use the
 * shorthand commands of misc/docs/Doxyfile.common (@p, @table, @row,
 * @endtable, @traced_from, @traces_to), write every command with @ and name
 * the functions without backticks in @funcname and @calls.
 */

/**
 * @file
 * getchar() of the kernel: characters of the main console, through a ring
 * buffer.
 */
#include <libc.h>
#include <cons.h>


/*
*   Function described in cons.c:
*   data_to_read_0() - return 1 if there is data to read, or 0 otherwise
*   read_serial_0()  - read and return 1 word from receiver buffer
*/


/**
 * @funcname serial_proc_data
 *
 * @description
 * Reads one character of the main console, if there is one.
 *
 * @return The character, or -1 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CONSOLE_SERIAL_PROC_DATA_01}: @p serial_proc_data() shall
 *   give one character of the main console, or @p -1 if none has arrived.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONSOLE_SERIAL_PROC_DATA_01,
 *     LLRQ_CONSOLE_SERIAL_PROC_DATA_02}
 *
 * @llr
 * - @llrid{LLRQ_CONSOLE_SERIAL_PROC_DATA_01}: If @p data_to_read_0()
 *   returns 0, @p serial_proc_data() shall return -1 without calling
 *   @p read_serial_0().
 *   @traced_from{HLRQ_CONSOLE_SERIAL_PROC_DATA_01}
 * - @llrid{LLRQ_CONSOLE_SERIAL_PROC_DATA_02}: If @p data_to_read_0()
 *   returns a value other than 0, @p serial_proc_data() shall return the
 *   result of @p read_serial_0().
 *   @traced_from{HLRQ_CONSOLE_SERIAL_PROC_DATA_01}
 *
 * @design
 * 1. If @p data_to_read_0() is equal to @p 0:
 *    @llrref{LLRQ_CONSOLE_SERIAL_PROC_DATA_01}
 *    1. Return @p -1.
 * 2. Call @p read_serial_0(), and return its result.
 *    @llrref{LLRQ_CONSOLE_SERIAL_PROC_DATA_02}
 *
 * @calls
 * - data_to_read_0()
 * - read_serial_0()
 */
static int32_t
serial_proc_data(void) //Read data from DUART (1 word)
{
    if (data_to_read_0() == 0) {
        return -1;
    }
    return read_serial_0();
}


static cons_buffer_t cons;

/**
 * @funcname cons_intr
 *
 * @description
 * Moves the characters waiting on the main console into the ring buffer (NUL
 * characters are dropped).
 *
 * @globals
 * @table
 * @row{cons, cons_buffer_t, The ring buffer of input characters}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, int32_t, The character read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONSOLE_CONS_INTR_01}: @p cons_intr() shall move the
 *   characters that have arrived on the main console, except NUL characters,
 *   into the input ring buffer.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONSOLE_CONS_INTR_01, LLRQ_CONSOLE_CONS_INTR_02,
 *     LLRQ_CONSOLE_CONS_INTR_03, LLRQ_CONSOLE_CONS_INTR_04}
 *
 * @llr
 * - @llrid{LLRQ_CONSOLE_CONS_INTR_01}: @p cons_intr() shall call
 *   @p serial_proc_data() until it returns -1.
 *   @traced_from{HLRQ_CONSOLE_CONS_INTR_01}
 * - @llrid{LLRQ_CONSOLE_CONS_INTR_02}: For each result that is neither -1
 *   nor 0, @p cons_intr() shall store it at @p{cons.buf[cons.wpos]} and
 *   increment @p cons.wpos.
 *   @traced_from{HLRQ_CONSOLE_CONS_INTR_01}
 * - @llrid{LLRQ_CONSOLE_CONS_INTR_03}: If and only if @p cons.wpos is then
 *   @p{CONSBUFSIZE}, @p cons_intr() shall set it to 0.
 *   @traced_from{HLRQ_CONSOLE_CONS_INTR_01}
 * - @llrid{LLRQ_CONSOLE_CONS_INTR_04}: For each result 0, @p cons_intr()
 *   shall leave @p cons.buf and @p cons.wpos as they are.
 *   @traced_from{HLRQ_CONSOLE_CONS_INTR_01}
 *
 * @design
 * 1. Call @p serial_proc_data(), and store the result in @p c; then while
 *    @p c is not equal to @p -1, repeat (after each pass: call
 *    @p serial_proc_data(), and store the result in @p c):
 *    @llrref{LLRQ_CONSOLE_CONS_INTR_01}, @llrref{LLRQ_CONSOLE_CONS_INTR_02},
 *    @llrref{LLRQ_CONSOLE_CONS_INTR_04}
 *    1. If @p c is equal to @p 0: @llrref{LLRQ_CONSOLE_CONS_INTR_04}
 *       1. Go on with the next pass of the loop.
 *    2. Set @p{cons.buf[cons.wpos]} to @p c. @llrref{LLRQ_CONSOLE_CONS_INTR_02}
 *    3. Increment @p cons.wpos. @llrref{LLRQ_CONSOLE_CONS_INTR_02}
 *    4. If @p cons.wpos is equal to @p{CONSBUFSIZE}:
 *       @llrref{LLRQ_CONSOLE_CONS_INTR_03}
 *       1. Set @p cons.wpos to @p 0.
 *
 * @calls
 * - serial_proc_data()
 */
static void
cons_intr(void) //read all elements from DUART
{
    int32_t c;

    for (c = serial_proc_data(); c != -1; c = serial_proc_data()) {
        if (c == 0) {
            continue;
        }
        cons.buf[cons.wpos] = c;
        cons.wpos++;
        if (cons.wpos == CONSBUFSIZE) {
            cons.wpos = 0;
        }
    }
}

/**
 * @funcname cons_getc
 *
 * @description
 * Returns the next input character of the main console, from the ring buffer
 * after filling it.
 *
 * @return The character, or 0 if none is waiting.
 *
 * @globals
 * @table
 * @row{cons, cons_buffer_t, The ring buffer of input characters}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, int32_t, The character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONSOLE_CONS_GETC_01}: If an input character of the main
 *   console is waiting, @p cons_getc() shall return the next one, once.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONSOLE_CONS_GETC_01, LLRQ_CONSOLE_CONS_GETC_02,
 *     LLRQ_CONSOLE_CONS_GETC_03}
 * - @hlrid{HLRQ_CONSOLE_CONS_GETC_02}: If no input character of the main
 *   console is waiting, @p cons_getc() shall return @p 0.
 *   @traced_from{SRQ_JET_CONS_004}
 *   @traces_to{LLRQ_CONSOLE_CONS_GETC_04}
 *
 * @llr
 * - @llrid{LLRQ_CONSOLE_CONS_GETC_01}: @p cons_getc() shall first call
 *   @p cons_intr() once.
 *   @traced_from{HLRQ_CONSOLE_CONS_GETC_01}
 * - @llrid{LLRQ_CONSOLE_CONS_GETC_02}: If @p cons.rpos is not @p cons.wpos,
 *   @p cons_getc() shall return @p{cons.buf[cons.rpos]} and increment
 *   @p cons.rpos.
 *   @traced_from{HLRQ_CONSOLE_CONS_GETC_01}
 * - @llrid{LLRQ_CONSOLE_CONS_GETC_03}: If and only if @p cons.rpos is then
 *   @p{CONSBUFSIZE}, @p cons_getc() shall set it to 0.
 *   @traced_from{HLRQ_CONSOLE_CONS_GETC_01}
 * - @llrid{LLRQ_CONSOLE_CONS_GETC_04}: If @p cons.rpos is @p cons.wpos,
 *   @p cons_getc() shall return 0 and leave @p cons.rpos as it is.
 *   @traced_from{HLRQ_CONSOLE_CONS_GETC_02}
 *
 * @design
 * 1. Call @p cons_intr(). @llrref{LLRQ_CONSOLE_CONS_GETC_01}
 * 2. If @p cons.rpos is not equal to @p{cons.wpos}:
 *    @llrref{LLRQ_CONSOLE_CONS_GETC_02}, @llrref{LLRQ_CONSOLE_CONS_GETC_03}
 *    1. Set @p c to @p{cons.buf[cons.rpos]}.
 *    2. Increment @p cons.rpos.
 *    3. If @p cons.rpos is equal to @p{CONSBUFSIZE}:
 *       @llrref{LLRQ_CONSOLE_CONS_GETC_03}
 *       1. Set @p cons.rpos to @p 0.
 *    4. Return @p c.
 * 3. Return @p 0. @llrref{LLRQ_CONSOLE_CONS_GETC_04}
 *
 * @calls
 * - cons_intr()
 */
static int32_t
cons_getc(void) //Get 1 element from cons
{
    int32_t c;

    cons_intr();

    // grab the next character from the input buffer.
    if (cons.rpos != cons.wpos) {
        c = cons.buf[cons.rpos];
        cons.rpos++;
        if (cons.rpos == CONSBUFSIZE) {
            cons.rpos = 0;
        }
        return c;
    }
    return 0;
}


/**
 * @funcname getchar
 *
 * @description
 * Waits for the next character of the main console and returns it.
 *
 * @return The character.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c, int32_t, The character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CONSOLE_GETCHAR_01}: @p getchar() shall wait for the next
 *   character of the main console and give it.
 *   @traced_from{SRQ_JET_CONS_009, SRQ_JET_DBG_009}
 *   @traces_to{LLRQ_CONSOLE_GETCHAR_01}
 *
 * @llr
 * - @llrid{LLRQ_CONSOLE_GETCHAR_01}: @p getchar() shall call @p cons_getc()
 *   until it returns a value other than 0, and return that value.
 *   @traced_from{HLRQ_CONSOLE_GETCHAR_01}
 *
 * @design
 * 1. Repeat the following while @p c is equal to @p 0 (at least once):
 *    @llrref{LLRQ_CONSOLE_GETCHAR_01}
 *    1. Call @p cons_getc(), and store the result in @p c.
 * 2. Return @p c. @llrref{LLRQ_CONSOLE_GETCHAR_01}
 *
 * @calls
 * - cons_getc()
 */
int
getchar(void)
{
    int32_t c;

    do {
        c = cons_getc();
    } while (c == 0);
    return c;
}

