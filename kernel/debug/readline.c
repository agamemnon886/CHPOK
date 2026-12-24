/*
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; discarded
 * results are cast to void; internal linkage for file-local definitions;
 * the character read is compared as char.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the parameter
 * of update_console() no longer hides the buffer buf; the characters read
 * are local to the loop; increments and assignments are separate
 * statements; the line buffer and the history state are defined in
 * readline(); operands of mixed precedence are parenthesized.
 * Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macros and the type are moved
 * to kernel/include/libc.h; struct buff is the typedef buff_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/readline.c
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
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators.
 */

/**
 * @file
 * readline() of the kernel monitor: a line from the main console, with
 * backspace and a history of the last 10 lines (up and down arrows).
 */
#include <libc.h>



/*
 * TRUE if we have more than 10 written commands
 */


static buff_t buffers[BUFMEM];



/**
 * @funcname buf_transfer
 *
 * @description
 * Copies the first j + 1 characters of a line into a history buffer (cleared
 * first).
 *
 * @params
 * @table
 * @row{buf1, char *, [in] The source.}
 * @row{buf2, char *, [out] The destination (BUFLEN bytes).}
 * @row{j, int32_t, [in] The index of the last character to copy.}
 * @endtable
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
 * - @hlrid{HLRQ_READLINE_BUF_TRANSFER_01}: @p buf_transfer() shall copy a line
 *   into a buffer of the history, the rest of the buffer being cleared.
 *   @traced_from{SRQ_JET_DBG_009}
 *   @traces_to{LLRQ_READLINE_BUF_TRANSFER_01}
 *
 * @llr
 * - @llrid{LLRQ_READLINE_BUF_TRANSFER_01}: @p buf_transfer() shall set the
 *   @p{BUFLEN} bytes at @p buf2 to 0 with @p memset() and then copy the bytes 0
 *   to @p j of @p buf1 to @p buf2.
 *   @traced_from{HLRQ_READLINE_BUF_TRANSFER_01}
 *
 * @design
 * 1. Call @p memset() with the arguments @p buf2, @p 0 and @p{BUFLEN}.
 *    @llrref{LLRQ_READLINE_BUF_TRANSFER_01}
 * 2. Set @p i to @p 0; then while @p i is less than or equal to @p j, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_READLINE_BUF_TRANSFER_01}
 *    1. Set @p{buf2[i]} to @p{buf1[i]}.
 *
 * @calls
 * - memset()
 */
static void buf_transfer(char *buf1,char *buf2,int32_t j){
    (void) memset(buf2, 0, BUFLEN);
    for (int32_t i = 0; i <= j; i++){
        buf2[i] = buf1[i];
    }
}

/**
 * @funcname upper_number_in_mem
 *
 * @description
 * Returns the history buffer before a buffer (older), staying at the oldest.
 *
 * @params
 * @table
 * @row{mem, int32_t, [in] The buffer's number.}
 * @endtable
 *
 * @return The older buffer's number.
 *
 * @globals
 * @table
 * @row{buffers, buff_t[10], The history of lines}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_READLINE_UPPER_NUMBER_IN_MEM_01}: @p upper_number_in_mem()
 *   shall give the history buffer of the line before a line, staying at the
 *   oldest one.
 *   @traced_from{SRQ_JET_DBG_009}
 *   @traces_to{LLRQ_READLINE_UPPER_NUMBER_IN_MEM_01,
 *     LLRQ_READLINE_UPPER_NUMBER_IN_MEM_02,
 *     LLRQ_READLINE_UPPER_NUMBER_IN_MEM_03}
 *
 * @llr
 * - @llrid{LLRQ_READLINE_UPPER_NUMBER_IN_MEM_01}: If @p tail of
 *   @p{buffers[mem]} is true, @p upper_number_in_mem() shall return @p mem.
 *   @traced_from{HLRQ_READLINE_UPPER_NUMBER_IN_MEM_01}
 * - @llrid{LLRQ_READLINE_UPPER_NUMBER_IN_MEM_02}: If @p tail of
 *   @p{buffers[mem]} is false and @p mem is greater than 0,
 *   @p upper_number_in_mem() shall return @p mem minus 1.
 *   @traced_from{HLRQ_READLINE_UPPER_NUMBER_IN_MEM_01}
 * - @llrid{LLRQ_READLINE_UPPER_NUMBER_IN_MEM_03}: If @p tail of
 *   @p{buffers[mem]} is false and @p mem is not greater than 0,
 *   @p upper_number_in_mem() shall return @p{BUFMEM - 1}.
 *   @traced_from{HLRQ_READLINE_UPPER_NUMBER_IN_MEM_01}
 *
 * @design
 * 1. If @p{buffers[mem].tail} is true:
 *    @llrref{LLRQ_READLINE_UPPER_NUMBER_IN_MEM_01}
 *    1. Return @p mem.
 * 2. If @p mem is greater than @p 0:
 *    @llrref{LLRQ_READLINE_UPPER_NUMBER_IN_MEM_02}
 *    1. Return @p{mem - 1}.
 * 3. Return @p{BUFMEM - 1}. @llrref{LLRQ_READLINE_UPPER_NUMBER_IN_MEM_03}
 *
 * @calls
 * None.
 */
static int32_t upper_number_in_mem(int32_t mem){
    if (buffers[mem].tail) { 
        return mem;
    }
    if (mem > 0) {
        return mem - 1;
    }
    return BUFMEM - 1;
}

/**
 * @funcname lower_number_in_mem
 *
 * @description
 * Returns the history buffer after a buffer (newer), staying at the newest.
 *
 * @params
 * @table
 * @row{mem, int32_t, [in] The buffer's number.}
 * @endtable
 *
 * @return The newer buffer's number.
 *
 * @globals
 * @table
 * @row{buffers, buff_t[10], The history of lines}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_READLINE_LOWER_NUMBER_IN_MEM_01}: @p lower_number_in_mem()
 *   shall give the history buffer of the line after a line, staying at the
 *   newest one.
 *   @traced_from{SRQ_JET_DBG_009}
 *   @traces_to{LLRQ_READLINE_LOWER_NUMBER_IN_MEM_01,
 *     LLRQ_READLINE_LOWER_NUMBER_IN_MEM_02}
 *
 * @llr
 * - @llrid{LLRQ_READLINE_LOWER_NUMBER_IN_MEM_01}: If @p head of
 *   @p{buffers[mem]} is true, @p lower_number_in_mem() shall return @p mem.
 *   @traced_from{HLRQ_READLINE_LOWER_NUMBER_IN_MEM_01}
 * - @llrid{LLRQ_READLINE_LOWER_NUMBER_IN_MEM_02}: If @p head of
 *   @p{buffers[mem]} is false, @p lower_number_in_mem() shall return
 *   @p{(mem + 1) % BUFMEM}.
 *   @traced_from{HLRQ_READLINE_LOWER_NUMBER_IN_MEM_01}
 *
 * @design
 * 1. If @p{buffers[mem].head} is true:
 *    @llrref{LLRQ_READLINE_LOWER_NUMBER_IN_MEM_01}
 *    1. Return @p mem.
 * 2. Return @p{(mem + 1) % BUFMEM}.
 *    @llrref{LLRQ_READLINE_LOWER_NUMBER_IN_MEM_02}
 *
 * @calls
 * None.
 */
static int32_t lower_number_in_mem(int32_t mem){
    if (buffers[mem].head) {
        return mem;
    }
    return (mem + 1) % BUFMEM;
}

/**
 * @funcname clear_console
 *
 * @description
 * Clears the current console line: a carriage return and spaces.
 *
 * @params
 * @table
 * @row{lenght, int32_t, [in] The length of the line.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{j, int32_t, The number of spaces written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_READLINE_CLEAR_CONSOLE_01}: @p clear_console() shall blank the
 *   current line of the main console.
 *   @traced_from{SRQ_JET_DBG_009}
 *   @traces_to{LLRQ_READLINE_CLEAR_CONSOLE_01}
 *
 * @llr
 * - @llrid{LLRQ_READLINE_CLEAR_CONSOLE_01}: @p clear_console() shall call
 *   @p printf() with @p{"%%c"} and @p{'\r'}, and then @p printf() with @p{" "}
 *   as many times as @p lenght plus 2.
 *   @traced_from{HLRQ_READLINE_CLEAR_CONSOLE_01}
 *
 * @design
 * 1. Call @p printf() with the arguments @p{"%%c"} and @p{'\r'}.
 *    @llrref{LLRQ_READLINE_CLEAR_CONSOLE_01}
 * 2. Set @p j to @p 0; then while @p j is less than or equal to
 *    @p{(lenght + 1)}, repeat (after each pass: increment @p j):
 *    @llrref{LLRQ_READLINE_CLEAR_CONSOLE_01}
 *    1. Call @p printf() with the argument @p{" "}.
 *
 * @calls
 * - printf()
 */
static void clear_console(int32_t lenght){
    (void) printf("%c", '\r'); 
    for (int32_t j = 0; j <= (lenght + 1); j++) {
        (void) printf(" ");
    }
}
/**
 * @funcname update_console
 *
 * @description
 * Writes the prompt and a line again on the current console line.
 *
 * @params
 * @table
 * @row{line, const char *, [in] The line.}
 * @row{end, int32_t, [in] The length of the line.}
 * @row{prompt, const char *, [in] The prompt.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{j, int32_t, The index of the character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_READLINE_UPDATE_CONSOLE_01}: @p update_console() shall show the
 *   prompt and the line being edited again on the current line of the main
 *   console.
 *   @traced_from{SRQ_JET_DBG_009}
 *   @traces_to{LLRQ_READLINE_UPDATE_CONSOLE_01}
 *
 * @llr
 * - @llrid{LLRQ_READLINE_UPDATE_CONSOLE_01}: @p update_console() shall call, in
 *   this order, @p clear_console() with @p end plus the result of @p strlen()
 *   for @p prompt, @p printf() with @p{"%%c"} and @p{'\r'}, @p printf() with
 *   @p{"%%s"} and @p prompt, and @p printf() with @p{"%%c"} and each of the
 *   first @p end characters of @p line.
 *   @traced_from{HLRQ_READLINE_UPDATE_CONSOLE_01}
 *
 * @design
 * 1. Call @p clear_console() with the argument
 *    @p{end + (int32_t) strlen(prompt)}.
 *    @llrref{LLRQ_READLINE_UPDATE_CONSOLE_01}
 * 2. Call @p printf() with the arguments @p{"%%c"} and @p{'\r'}.
 *    @llrref{LLRQ_READLINE_UPDATE_CONSOLE_01}
 * 3. Call @p printf() with the arguments @p{"%%s"} and @p prompt.
 *    @llrref{LLRQ_READLINE_UPDATE_CONSOLE_01}
 * 4. Set @p j to @p 0; then while @p j is less than @p end, repeat (after each
 *    pass: increment @p j): @llrref{LLRQ_READLINE_UPDATE_CONSOLE_01}
 *    1. Call @p printf() with the arguments @p{"%%c"} and @p{line[j]}.
 *
 * @calls
 * - clear_console()
 * - strlen()
 * - printf()
 */
static void update_console(const char * line,int32_t end,const char * prompt){
    clear_console(end + (int32_t) strlen(prompt));
    (void) printf("%c", '\r');
    (void) printf("%s", prompt);
    for (int32_t j = 0; j < end; j++){
        (void) printf("%c", line[j]);
    }
}



/**
 * @funcname readline
 *
 * @description
 * Reads a line from the main console, after a prompt: printable characters are
 * echoed, backspace erases, the arrow keys (ESC [ A, ESC [ B) walk the history,
 * Enter ends the line, which goes into the history.
 *
 * @params
 * @table
 * @row{prompt, const char *, [in] The prompt, or NULL.}
 * @endtable
 *
 * @return The line (in a static buffer), or NULL on a read error.
 *
 * @globals
 * @table
 * @row{buffers, buff_t[10], The history of lines}
 * @endtable
 *
 * @locals
 * @table
 * @row{buf, static char[1024], The line being edited}
 * @row{c, int32_t, The character read}
 * @row{ch, char, The character, as char}
 * @row{current_buf_number, static int32_t, The history line shown, BUFMEM for
 *   the new one, -1 for none}
 * @row{i, int32_t, The length of the line}
 * @row{more_than_2_in_MEM, static pok_bool_t, Whether the history holds more
 *   than 2 lines}
 * @row{number_of_last_buf, static int32_t, The newest history line, or -1}
 * @row{prev, int32_t, The previous newest history line}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_READLINE_READLINE_01}: If the main console gives no read error,
 *   @p readline() shall read a line from it after a prompt, with echo of the
 *   printable characters, erasing with backspace, the history of the lines
 *   typed through the up and down arrow keys, and an end at a carriage return
 *   or line feed, and return the line.
 *   @traced_from{SRQ_JET_DBG_009}
 *   @traces_to{LLRQ_READLINE_READLINE_01, LLRQ_READLINE_READLINE_03,
 *     LLRQ_READLINE_READLINE_04, LLRQ_READLINE_READLINE_05,
 *     LLRQ_READLINE_READLINE_06, LLRQ_READLINE_READLINE_07,
 *     LLRQ_READLINE_READLINE_08, LLRQ_READLINE_READLINE_09,
 *     LLRQ_READLINE_READLINE_10, LLRQ_READLINE_READLINE_11,
 *     LLRQ_READLINE_READLINE_12, LLRQ_READLINE_READLINE_13,
 *     LLRQ_READLINE_READLINE_14, LLRQ_READLINE_READLINE_15,
 *     LLRQ_READLINE_READLINE_16, LLRQ_READLINE_READLINE_17,
 *     LLRQ_READLINE_READLINE_18, LLRQ_READLINE_READLINE_19}
 * - @hlrid{HLRQ_READLINE_READLINE_02}: If the main console gives a read error,
 *   @p readline() shall print @p{read error} and return @p NULL.
 *   @traced_from{SRQ_JET_DBG_009}
 *   @traces_to{LLRQ_READLINE_READLINE_02}
 *
 * @llr
 * - @llrid{LLRQ_READLINE_READLINE_01}: If and only if @p prompt is not NULL,
 *   @p readline() shall first call @p printf() with @p{"%%s"} and @p prompt.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_02}: If @p getchar() returns a value less
 *   than 0, @p readline() shall call @p printf() with @p{"read error\n"} and
 *   return NULL.
 *   @traced_from{HLRQ_READLINE_READLINE_02}
 * - @llrid{LLRQ_READLINE_READLINE_03}: If the character read is @p{'\x7f'} or
 *   @p{'\b'}, @p readline() shall decrement the length of the line if and only
 *   if it is greater than 0, and then call @p update_console() with @p buf, the
 *   length and @p prompt.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_04}: If the character read is @p{'['},
 *   @p readline() shall store it at the end of the line in @p buf, call
 *   @p printf() with @p{"%%c"} and it, and read a second character with
 *   @p getchar().
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_05}: If the second character is none of
 *   @p{'A'}, @p{'B'}, @p{'\r'} and @p{'\n'}, @p readline() shall keep the
 *   @p{'['} in the line, add the second character to the line, call @p printf()
 *   with @p{"%%c"} and it, and read the next character.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_06}: If the second character is @p{'\r'} or
 *   @p{'\n'}, @p readline() shall keep the @p{'['} in the line and end the
 *   line.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_07}: If the second character is @p{'A'} and
 *   @p current_buf_number is @p{BUFMEM}, @p readline() shall copy the newest
 *   line of the history (@p{buffers[number_of_last_buf]}, its @p size) to
 *   @p buf with @p buf_transfer(), call @p clear_console() with the length of
 *   the line before plus the result of @p strlen() for @p prompt, set the
 *   length to that @p size plus 1, call @p update_console() with @p buf, the
 *   length and @p prompt, and set @p current_buf_number to
 *   @p number_of_last_buf.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_08}: If the second character is @p{'A'} and
 *   @p current_buf_number is neither -1 nor @p{BUFMEM}, @p readline() shall do
 *   the same with the line of the history whose number is the result of
 *   @p upper_number_in_mem() for @p current_buf_number, and set
 *   @p current_buf_number to that number.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_09}: If the second character is @p{'B'} and
 *   @p current_buf_number is neither -1 nor @p{BUFMEM}, @p readline() shall do
 *   the same with the line of the history whose number is the result of
 *   @p lower_number_in_mem() for @p current_buf_number, and set
 *   @p current_buf_number to that number.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_10}: If the second character is @p{'A'} and
 *   @p current_buf_number is -1, or the second character is @p{'B'} and
 *   @p current_buf_number is -1 or @p{BUFMEM}, @p readline() shall leave the
 *   line and @p current_buf_number as they are.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_11}: After a second character @p{'A'} or
 *   @p{'B'}, @p readline() shall call @p clear_console() with the length of the
 *   line plus the result of @p strlen() for @p prompt, and then
 *   @p update_console() with @p buf, the length and @p prompt.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_12}: If the character read is not negative,
 *   is none of @p{'\x7f'}, @p{'\b'} and @p{'['}, is @p{0x20} or more, and the
 *   length of the line is less than @p{BUFLEN - 1}, @p readline() shall call
 *   @p printf() with @p{"%%c"} and the character, and add it to the line.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_13}: If the character read is @p{'\r'} or
 *   @p{'\n'}, @p readline() shall end the line.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_14}: If the character read is less than
 *   @p{0x20} or the line has @p{BUFLEN - 1} characters, and the character is
 *   not negative and is none of @p{'\x7f'}, @p{'\b'}, @p{'['}, @p{'\r'} and
 *   @p{'\n'}, @p readline() shall leave the line as it is and read the next
 *   character.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_15}: To end the line, @p readline() shall
 *   call @p printf() with @p{"\n"}, store @p{'\0'} after the line in @p buf,
 *   copy the line to the new newest buffer of the history
 *   (@p{buffers[number_of_last_buf]}) with @p buf_transfer() for the length
 *   minus 1, set @p size of that buffer to the length minus 1 and its @p head
 *   to @p{TRUE}, and return @p buf.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_16}: If @p number_of_last_buf is -1 when the
 *   line ends, @p readline() shall set @p number_of_last_buf to 0,
 *   @p current_buf_number to @p{BUFMEM} and @p tail of @p{buffers[0]} to
 *   @p{TRUE}.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_17}: If @p number_of_last_buf is not -1 when
 *   the line ends, @p readline() shall set @p number_of_last_buf to the next
 *   number modulo @p{BUFMEM}, @p current_buf_number to @p{BUFMEM} and @p head
 *   of the buffer that was the newest to @p{FALSE}.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_18}: If and only if @p number_of_last_buf is
 *   not -1 when the line ends and @p more_than_2_in_MEM is true, @p readline()
 *   shall set @p tail of the buffer after the new newest one (modulo
 *   @p{BUFMEM}) to true if @p tail of the new newest buffer or its own @p tail
 *   is true, and then set @p tail of the buffer that was the newest and of the
 *   new newest buffer to @p{FALSE}.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 * - @llrid{LLRQ_READLINE_READLINE_19}: If and only if @p number_of_last_buf is
 *   not -1 when the line ends and its new value is greater than 1,
 *   @p readline() shall set @p more_than_2_in_MEM to @p{TRUE}.
 *   @traced_from{HLRQ_READLINE_READLINE_01}
 *
 * @design
 * 1. If @p prompt is not NULL: @llrref{LLRQ_READLINE_READLINE_01}
 *    1. Call @p printf() with the arguments @p{"%%s"} and @p prompt.
 * 2. Set @p i to @p 0. @llrref{LLRQ_READLINE_READLINE_12}
 * 3. While @p true is true: @llrref{LLRQ_READLINE_READLINE_02},
 *    @llrref{LLRQ_READLINE_READLINE_03}, @llrref{LLRQ_READLINE_READLINE_04},
 *    @llrref{LLRQ_READLINE_READLINE_05}, @llrref{LLRQ_READLINE_READLINE_06},
 *    @llrref{LLRQ_READLINE_READLINE_07}, @llrref{LLRQ_READLINE_READLINE_08},
 *    @llrref{LLRQ_READLINE_READLINE_09}, @llrref{LLRQ_READLINE_READLINE_10},
 *    @llrref{LLRQ_READLINE_READLINE_11}, @llrref{LLRQ_READLINE_READLINE_12},
 *    @llrref{LLRQ_READLINE_READLINE_13}, @llrref{LLRQ_READLINE_READLINE_14},
 *    @llrref{LLRQ_READLINE_READLINE_15}, @llrref{LLRQ_READLINE_READLINE_16},
 *    @llrref{LLRQ_READLINE_READLINE_17}, @llrref{LLRQ_READLINE_READLINE_18},
 *    @llrref{LLRQ_READLINE_READLINE_19}
 *    1. Call @p getchar(), and store the result in @p c.
 *    2. Set @p ch to @p{(char) c}.
 *    3. If @p c is less than @p 0: @llrref{LLRQ_READLINE_READLINE_02}
 *       1. Call @p printf() with the argument @p{"read error\n"}.
 *       2. Return @p NULL.
 *    4. Otherwise, if @p ch is equal to @p{'\x7f'} or @p ch is equal to
 *       @p{'\b'}: @llrref{LLRQ_READLINE_READLINE_03}
 *       1. If @p i is greater than @p 0:
 *          1. Decrement @p i.
 *       2. Call @p update_console() with the arguments @p buf, @p i and
 *          @p prompt.
 *    5. Otherwise, if @p ch is equal to @p{'['}:
 *       @llrref{LLRQ_READLINE_READLINE_04}, @llrref{LLRQ_READLINE_READLINE_05},
 *       @llrref{LLRQ_READLINE_READLINE_06}, @llrref{LLRQ_READLINE_READLINE_07},
 *       @llrref{LLRQ_READLINE_READLINE_08}, @llrref{LLRQ_READLINE_READLINE_09},
 *       @llrref{LLRQ_READLINE_READLINE_10}, @llrref{LLRQ_READLINE_READLINE_11}
 *       1. Set @p{buf[i]} to @p ch. @llrref{LLRQ_READLINE_READLINE_04}
 *       2. Call @p printf() with the arguments @p{"%%c"} and @p{buf[i]}.
 *          @llrref{LLRQ_READLINE_READLINE_04}
 *       3. Set @p ch to @p{(char) getchar()}.
 *          @llrref{LLRQ_READLINE_READLINE_04}
 *       4. If @p ch is not equal to @p{'A'} and @p ch is not equal to @p{'B'}:
 *          @llrref{LLRQ_READLINE_READLINE_05},
 *          @llrref{LLRQ_READLINE_READLINE_06}
 *          1. Increment @p i.
 *          2. If @p ch is equal to @p{'\r'} or @p ch is equal to @p{'\n'}:
 *             @llrref{LLRQ_READLINE_READLINE_06},
 *             @llrref{LLRQ_READLINE_READLINE_15},
 *             @llrref{LLRQ_READLINE_READLINE_16},
 *             @llrref{LLRQ_READLINE_READLINE_17},
 *             @llrref{LLRQ_READLINE_READLINE_18},
 *             @llrref{LLRQ_READLINE_READLINE_19}
 *             1. Call @p printf() with the argument @p{"\n"}.
 *                @llrref{LLRQ_READLINE_READLINE_15}
 *             2. If @p number_of_last_buf is not equal to @p -1:
 *                @llrref{LLRQ_READLINE_READLINE_17},
 *                @llrref{LLRQ_READLINE_READLINE_18},
 *                @llrref{LLRQ_READLINE_READLINE_19}
 *                1. Set @p{prev} to @p number_of_last_buf.
 *                2. Set @p number_of_last_buf to
 *                   @p{(number_of_last_buf + 1) % BUFMEM}.
 *                3. Set @p current_buf_number to @p{BUFMEM}.
 *                4. If @p more_than_2_in_MEM is true:
 *                   @llrref{LLRQ_READLINE_READLINE_18}
 *                   1. Set @p{buffers[(number_of_last_buf + 1) % BUFMEM].tail}
 *                      to @p{buffers[number_of_last_buf].tail ||}
 *                      @p{buffers[(number_of_last_buf + 1) % BUFMEM].tail}.
 *                   2. Set @p{buffers[prev].tail} to @p{FALSE}.
 *                   3. Set @p{buffers[number_of_last_buf].tail} to @p{FALSE}.
 *                5. Set @p{buffers[prev].head} to @p{FALSE}.
 *                6. If @p number_of_last_buf is greater than @p 1:
 *                   @llrref{LLRQ_READLINE_READLINE_19}
 *                   1. Set @p more_than_2_in_MEM to @p{TRUE}.
 *             3. Otherwise: @llrref{LLRQ_READLINE_READLINE_16}
 *                1. Set @p number_of_last_buf to
 *                   @p{(number_of_last_buf + 1) % BUFMEM}.
 *                2. Set @p current_buf_number to @p{BUFMEM}.
 *                3. Set @p{buffers[0].tail} to @p{TRUE}.
 *             4. Set @p{buf[i]} to @p{'\0'}. @llrref{LLRQ_READLINE_READLINE_15}
 *             5. Call @p buf_transfer() with the arguments @p buf,
 *                @p{buffers[number_of_last_buf].buf} and @p{i - 1}.
 *                @llrref{LLRQ_READLINE_READLINE_15}
 *             6. Set @p{buffers[number_of_last_buf].size} to @p{i - 1}.
 *                @llrref{LLRQ_READLINE_READLINE_15}
 *             7. Set @p{buffers[number_of_last_buf].head} to @p{TRUE}.
 *                @llrref{LLRQ_READLINE_READLINE_15}
 *             8. Return @p buf. @llrref{LLRQ_READLINE_READLINE_15}
 *          3. Set @p{buf[i]} to @p ch. @llrref{LLRQ_READLINE_READLINE_05}
 *          4. Increment @p i. @llrref{LLRQ_READLINE_READLINE_05}
 *          5. Call @p printf() with the arguments @p{"%%c"} and @p{buf[i - 1]}.
 *             @llrref{LLRQ_READLINE_READLINE_05}
 *          6. Go on with the next pass of the loop.
 *             @llrref{LLRQ_READLINE_READLINE_05}
 *       5. If @p ch is equal to @p{'A'} and @p current_buf_number is not equal
 *          to @p -1: @llrref{LLRQ_READLINE_READLINE_07},
 *          @llrref{LLRQ_READLINE_READLINE_08},
 *          @llrref{LLRQ_READLINE_READLINE_10}
 *          1. If @p current_buf_number is equal to @p{BUFMEM}:
 *             @llrref{LLRQ_READLINE_READLINE_07}
 *             1. Call @p buf_transfer() with the arguments
 *                @p{buffers[number_of_last_buf].buf}, @p buf and
 *                @p{buffers[number_of_last_buf].size}.
 *             2. Call @p clear_console() with the argument
 *                @p{i + (int32_t) strlen(prompt)}.
 *             3. Set @p i to @p{buffers[number_of_last_buf].size + 1}.
 *             4. Call @p update_console() with the arguments @p buf, @p i and
 *                @p prompt.
 *             5. Set @p current_buf_number to @p number_of_last_buf.
 *          2. Otherwise: @llrref{LLRQ_READLINE_READLINE_08}
 *             1. Call @p buf_transfer() with the arguments
 *                @p{buffers[upper_number_in_mem(current_buf_number)].buf},
 *                @p buf and
 *                @p{buffers[upper_number_in_mem(current_buf_number)].size}.
 *             2. Call @p clear_console() with the argument
 *                @p{i + (int32_t) strlen(prompt)}.
 *             3. Set @p i to
 *                @p{buffers[upper_number_in_mem(current_buf_number)].size + 1}.
 *             4. Call @p update_console() with the arguments @p buf, @p i and
 *                @p prompt.
 *             5. Call @p upper_number_in_mem() with the argument
 *                @p current_buf_number, and store the result in
 *                @p current_buf_number.
 *       6. Otherwise, if @p ch is equal to @p{'B'} and @p current_buf_number is
 *          not equal to @p -1 and @p current_buf_number is not equal to
 *          @p{BUFMEM}: @llrref{LLRQ_READLINE_READLINE_09},
 *          @llrref{LLRQ_READLINE_READLINE_10}
 *          1. Call @p buf_transfer() with the arguments
 *             @p{buffers[lower_number_in_mem(current_buf_number)].buf}, @p buf
 *             and @p{buffers[lower_number_in_mem(current_buf_number)].size}.
 *          2. Call @p clear_console() with the argument
 *             @p{i + (int32_t) strlen(prompt)}.
 *          3. Set @p i to
 *             @p{buffers[lower_number_in_mem(current_buf_number)].size + 1}.
 *          4. Call @p update_console() with the arguments @p buf, @p i and
 *             @p prompt.
 *          5. Call @p lower_number_in_mem() with the argument
 *             @p current_buf_number, and store the result in
 *             @p current_buf_number.
 *       7. Call @p clear_console() with the argument
 *          @p{i + (int32_t) strlen(prompt)}. @llrref{LLRQ_READLINE_READLINE_11}
 *       8. Call @p update_console() with the arguments @p buf, @p i and
 *          @p prompt. @llrref{LLRQ_READLINE_READLINE_11}
 *    6. Otherwise, if @p c is greater than or equal to @p{0x20} and @p i is
 *       less than @p{(BUFLEN - 1)}: @llrref{LLRQ_READLINE_READLINE_12}
 *       1. Call @p printf() with the arguments @p{"%%c"} and @p ch.
 *       2. Set @p{buf[i]} to @p ch.
 *       3. Increment @p i.
 *    7. Otherwise, if @p ch is equal to @p{'\r'} or @p ch is equal to @p{'\n'}:
 *       @llrref{LLRQ_READLINE_READLINE_13}, @llrref{LLRQ_READLINE_READLINE_14},
 *       @llrref{LLRQ_READLINE_READLINE_15}, @llrref{LLRQ_READLINE_READLINE_16},
 *       @llrref{LLRQ_READLINE_READLINE_17}, @llrref{LLRQ_READLINE_READLINE_18},
 *       @llrref{LLRQ_READLINE_READLINE_19}
 *       1. Call @p printf() with the argument @p{"\n"}.
 *          @llrref{LLRQ_READLINE_READLINE_15}
 *       2. If @p number_of_last_buf is not equal to @p -1:
 *          @llrref{LLRQ_READLINE_READLINE_17},
 *          @llrref{LLRQ_READLINE_READLINE_18},
 *          @llrref{LLRQ_READLINE_READLINE_19}
 *          1. Set @p{prev} to @p number_of_last_buf.
 *          2. Set @p number_of_last_buf to
 *             @p{(number_of_last_buf + 1) % BUFMEM}.
 *          3. Set @p current_buf_number to @p{BUFMEM}.
 *          4. If @p more_than_2_in_MEM is true:
 *             @llrref{LLRQ_READLINE_READLINE_18}
 *             1. Set @p{buffers[(number_of_last_buf + 1) % BUFMEM].tail} to
 *                @p{buffers[number_of_last_buf].tail ||}
 *                @p{buffers[(number_of_last_buf + 1) % BUFMEM].tail}.
 *             2. Set @p{buffers[prev].tail} to @p{FALSE}.
 *             3. Set @p{buffers[number_of_last_buf].tail} to @p{FALSE}.
 *          5. Set @p{buffers[prev].head} to @p{FALSE}.
 *          6. If @p number_of_last_buf is greater than @p 1:
 *             @llrref{LLRQ_READLINE_READLINE_19}
 *             1. Set @p more_than_2_in_MEM to @p{TRUE}.
 *       3. Otherwise: @llrref{LLRQ_READLINE_READLINE_16}
 *          1. Set @p number_of_last_buf to
 *             @p{(number_of_last_buf + 1) % BUFMEM}.
 *          2. Set @p current_buf_number to @p{BUFMEM}.
 *          3. Set @p{buffers[0].tail} to @p{TRUE}.
 *       4. Set @p{buf[i]} to @p{'\0'}. @llrref{LLRQ_READLINE_READLINE_15}
 *       5. Call @p buf_transfer() with the arguments @p buf,
 *          @p{buffers[number_of_last_buf].buf} and @p{i - 1}.
 *          @llrref{LLRQ_READLINE_READLINE_15}
 *       6. Set @p{buffers[number_of_last_buf].size} to @p{i - 1}.
 *          @llrref{LLRQ_READLINE_READLINE_15}
 *       7. Set @p{buffers[number_of_last_buf].head} to @p{TRUE}.
 *          @llrref{LLRQ_READLINE_READLINE_15}
 *       8. Return @p buf. @llrref{LLRQ_READLINE_READLINE_15}
 *
 * @calls
 * - printf()
 * - getchar()
 * - update_console()
 * - buf_transfer()
 * - clear_console()
 * - strlen()
 * - upper_number_in_mem()
 * - lower_number_in_mem()
 */
char *
readline(const char *prompt)
{
    static char buf[BUFLEN];
    static pok_bool_t more_than_2_in_MEM = FALSE;
    // Current number in buffers that we have printed on the screen
    static int32_t current_buf_number = -1;
    // Position in buf memory of the last written buf
    static int32_t number_of_last_buf = -1;

    if (prompt != NULL) {
        (void) printf("%s", prompt);
    }
    int32_t i = 0;
    while (true) {
        int32_t c = getchar();
        char ch = (char) c;
        if (c < 0) {
            (void) printf("read error\n");
            return NULL;
        }  else if ((ch == '\x7f') || (ch == '\b')) {//if c=backspace
            if (i > 0) {
                i--;         
            }
            update_console(buf,i,prompt);
        // if c=up arrow it consist of 2 simbols - '[A' or down arrow -'[B'
        }  else if (ch == '[') {
            buf[i] = ch;               
            (void) printf("%c",buf[i]);
            ch = (char) getchar();
            // Check that second simbol != 'A' or 'B'
            if ((ch != 'A') && (ch != 'B')) {
                    i++;
                    // if c=Enter or end of string
                    if ((ch == '\r') || (ch == '\n')) {
                        (void) printf("\n");
                        if (number_of_last_buf != -1){
                            int32_t prev = number_of_last_buf;
                            number_of_last_buf = (number_of_last_buf + 1) % BUFMEM;
                            current_buf_number = BUFMEM;
                            if (more_than_2_in_MEM){
                                buffers[(number_of_last_buf + 1)
                                        % BUFMEM].tail =
                                    buffers[number_of_last_buf].tail
                                    || buffers[(number_of_last_buf + 1)
                                               % BUFMEM].tail;
                                buffers[prev].tail = FALSE;
                                buffers[number_of_last_buf].tail = FALSE;
                            }
                            buffers[prev].head = FALSE;
                            if (number_of_last_buf > 1) {
                                more_than_2_in_MEM = TRUE;
                            }
                            }else{
                                number_of_last_buf = (number_of_last_buf + 1) % BUFMEM;
                                current_buf_number = BUFMEM;
                                buffers[0].tail = TRUE;
                            }
                        buf[i] = '\0';
                        buf_transfer(buf,buffers[number_of_last_buf].buf,i - 1);
                        buffers[number_of_last_buf].size = i - 1;
                        buffers[number_of_last_buf].head = TRUE;
                        return buf;
                    }
                    buf[i] = ch;
                    i++;
                    (void) printf("%c",buf[i - 1]);
                    continue;
            }
            if ((ch == 'A') && (current_buf_number != -1)){
                if (current_buf_number == BUFMEM){
                    buf_transfer(buffers[number_of_last_buf].buf,buf,buffers[number_of_last_buf].size);
                    clear_console(i + (int32_t) strlen(prompt));
                    i = buffers[number_of_last_buf].size + 1;
                    update_console(buf,i,prompt);
                    current_buf_number = number_of_last_buf;
                }else{    
                    buf_transfer(buffers[upper_number_in_mem(current_buf_number)].buf,buf,buffers[upper_number_in_mem(current_buf_number)].size);
                    clear_console(i + (int32_t) strlen(prompt));
                    i = buffers[upper_number_in_mem(current_buf_number)].size + 1;
                    update_console(buf,i,prompt);
                    current_buf_number = upper_number_in_mem(current_buf_number);
            }
            }else if ((ch == 'B') && (current_buf_number != -1)
                      && (current_buf_number != BUFMEM)){
                buf_transfer(buffers[lower_number_in_mem(current_buf_number)].buf,buf,buffers[lower_number_in_mem(current_buf_number)].size);
                clear_console(i + (int32_t) strlen(prompt));
                i = buffers[lower_number_in_mem(current_buf_number)].size + 1;
                update_console(buf,i,prompt);
                current_buf_number = lower_number_in_mem(current_buf_number);
            } else {
                // No history to move to.
            }
            clear_console(i + (int32_t) strlen(prompt));
            update_console(buf,i,prompt);
        // if c=simbol (' ' or above)
        }  else if ((c >= 0x20) && (i < (BUFLEN - 1))) {
            (void) printf("%c",ch);
            buf[i] = ch;
            i++;
        }  else if ((ch == '\r') || (ch == '\n')) {//if c=Enter or end of string
            (void) printf("\n");
            if (number_of_last_buf != -1){
                int32_t prev = number_of_last_buf;
                number_of_last_buf = (number_of_last_buf + 1) % BUFMEM;
                current_buf_number = BUFMEM;
                if (more_than_2_in_MEM){
                    buffers[(number_of_last_buf + 1) % BUFMEM].tail =
                        buffers[number_of_last_buf].tail
                        || buffers[(number_of_last_buf + 1)
                                   % BUFMEM].tail;
                    buffers[prev].tail = FALSE;
                    buffers[number_of_last_buf].tail = FALSE;
                }
                buffers[prev].head = FALSE;
                if (number_of_last_buf > 1) {
                    more_than_2_in_MEM = TRUE;
                }
            }else{
                number_of_last_buf = (number_of_last_buf + 1) % BUFMEM;
                current_buf_number = BUFMEM;
                buffers[0].tail = TRUE;
            }
            buf[i] = '\0';
            buf_transfer(buf,buffers[number_of_last_buf].buf,i - 1);
            buffers[number_of_last_buf].size = i - 1;
            buffers[number_of_last_buf].head = TRUE;
            return buf;
        } else {
            // Other control characters are ignored.
        }
    }
}

