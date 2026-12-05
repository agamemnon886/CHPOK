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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: nested formats
 * (%c, %D, %T, ...) are processed with a stack of formats instead of
 * recursion, and numbers are printed without <stdarg.h>; every switch
 * clause ends with break. Fixed conversions: %m and %j were one less, %C
 * printed the year modulo 100, %e was zero-padded, %F used U+2212 instead of
 * '-', %G printed two digits, %I printed 01 for noon, %U, %V and %W were
 * computed wrongly and %U and %W were not zero-padded, %z treated the
 * timezone as minutes, and %% printed "%??". A literal text that didn't fit
 * was silently truncated instead of making strftime() return 0.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro and the type are moved
 * to time_internal.h; struct time_format_state is the typedef
 * time_format_state_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * strftime() of libpok. Conversions may be defined by other formats ("%c"
 * is "%a %b %e %T %Y", whose "%T" is "%H:%M:%S"); the formats being
 * processed are kept in a small stack instead of calling the formatter
 * recursively (Rule 17.2).
 */

/*
 * MISRA C:2025 Rule 21.10 deviation: this file implements one of the
 * <time.h> functions of libpok's C library.
 */
#include <time.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "time_internal.h"

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): the output position moves
 * forward by the number of bytes written.
 */

/**
 * @funcname time_print_char
 *
 * @description
 * Appends a single character to the output.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{c, char, [in] The character.}
 * @endtable
 *
 * @return true on success, false if there is no room for it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ok, bool, Whether it was appended}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p ok to @p false.
 * 2. If @p{tfs->n} is greater than @p{1U}:
 *    1. Set @p{*tfs->out} to @p c.
 *    2. Increment @p{tfs->out}.
 *    3. Decrement @p{tfs->n}.
 *    4. Increment @p{tfs->bytes_used_total}.
 *    5. Set @p ok to @p true.
 * 3. Return @p ok.
 *
 * @calls
 * None.
 */
static bool time_print_char(time_format_state_t* tfs, char c)
{
    bool ok = false;

    if(tfs->n > 1U) {
        *tfs->out = c;
        tfs->out++;
        tfs->n--;
        tfs->bytes_used_total++;
        ok = true;
    }
    return ok;
}

/**
 * @funcname time_print_string
 *
 * @description
 * Appends a string to the output.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{s, const char *, [in] The string.}
 * @endtable
 *
 * @return true on success, false if there is no room for it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bytes_needed, size_t, The length of the string}
 * @row{ok, bool, Whether it was appended}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p strlen() with the argument @p s, and store the result in
 *    @p bytes_needed.
 * 2. Set @p ok to @p false.
 * 3. If @p bytes_needed is less than @p{tfs->n}:
 *    1. Call @p memcpy() with the arguments @p{tfs->out}, @p s and
 *       @p bytes_needed.
 *    2. Add @p bytes_needed to @p{tfs->bytes_used_total}.
 *    3. Add @p bytes_needed to @p{tfs->out}.
 *    4. Subtract @p bytes_needed from @p{tfs->n}.
 *    5. Set @p ok to @p true.
 * 4. Return @p ok.
 *
 * @calls
 * - strlen()
 * - memcpy()
 */
static bool time_print_string(time_format_state_t* tfs, const char* s)
{
    size_t bytes_needed = strlen(s);
    bool ok = false;

    if(bytes_needed < tfs->n) {
        (void) memcpy(tfs->out, s, bytes_needed);
        tfs->bytes_used_total += bytes_needed;
        // Advance position
        tfs->out += bytes_needed;
        tfs->n -= bytes_needed;
        ok = true;
    }
    return ok;
}

/**
 * @funcname time_print_number
 *
 * @description
 * Appends a decimal number of at least a width, padded on the left; a negative
 * number is prefixed with '-'.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{value, int64_t, [in] The number.}
 * @row{width, uint32_t, [in] The width.}
 * @row{pad, char, [in] The padding character ('0' or ' ').}
 * @endtable
 *
 * @return true on success, false if there is no room for it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{buf, char[24], The characters, last first}
 * @row{digits, static const char[11], The digit characters}
 * @row{len, uint32_t, Their number}
 * @row{magnitude, uint64_t, The part not converted yet}
 * @row{ok, bool, Whether it was appended so far}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p len to @p{0U}.
 * 2. Set @p magnitude to @p{(0U - (uint64_t) value)} if @p value is less than
 *    @p 0, otherwise @p{(uint64_t) value}.
 * 3. Set @p ok to @p true.
 * 4. Repeat the following while @p magnitude is not equal to @p{0U} (at least
 *    once):
 *    1. Set @p{buf[len]} to @p{digits[magnitude % 10U]}.
 *    2. Increment @p len.
 *    3. Divide @p magnitude by @p{10U}.
 * 5. If @p value is less than @p 0:
 *    1. Set @p{buf[len]} to @p{'-'}.
 *    2. Increment @p len.
 * 6. While @p len is less than @p width and @p len is less than
 *    @p{(uint32_t) sizeof(buf)}:
 *    1. Set @p{buf[len]} to @p pad.
 *    2. Increment @p len.
 * 7. While @p ok is true and @p len is greater than @p{0U}:
 *    1. Decrement @p len.
 *    2. Call @p time_print_char() with the arguments @p tfs and @p{buf[len]},
 *       and store the result in @p ok.
 * 8. Return @p ok.
 *
 * @calls
 * - time_print_char()
 */
static bool time_print_number(time_format_state_t* tfs, int64_t value,
    uint32_t width, char pad)
{
    static const char digits[] = "0123456789";
    char buf[24];
    uint32_t len = 0U;
    uint64_t magnitude = (value < 0) ? (0U - (uint64_t) value)
        : (uint64_t) value;
    bool ok = true;

    do {
        buf[len] = digits[magnitude % 10U];
        len++;
        magnitude /= 10U;
    } while(magnitude != 0U);

    if(value < 0) {
        buf[len] = '-';
        len++;
    }
    while((len < width) && (len < (uint32_t) sizeof(buf))) {
        buf[len] = pad;
        len++;
    }
    while(ok && (len > 0U)) {
        len--;
        ok = time_print_char(tfs, buf[len]);
    }
    return ok;
}

/**
 * @funcname time_print_name
 *
 * @description
 * Appends a name from a locale table, or "?" if the index is out of range.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{names, const char * const[], [in] The table.}
 * @row{count, int32_t, [in] Its size.}
 * @row{index, int32_t, [in] The index.}
 * @endtable
 *
 * @return true on success, false if there is no room for it.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p time_print_string() with the arguments @p tfs and @p{names[index]}
 *    if (@p index is greater than or equal to @p 0 and @p index is less than
 *    @p count), otherwise @p{"?"}, and return its result.
 *
 * @calls
 * - time_print_string()
 */
static bool time_print_name(time_format_state_t* tfs,
    const char* const names[], int32_t count, int32_t index)
{
    return time_print_string(tfs,
        ((index >= 0) && (index < count)) ? names[index] : "?");
}

/**
 * @funcname iso_weeks_in_year
 *
 * @description
 * Returns the number of ISO 8601 weeks of a year: 53 if it starts on a
 * Thursday, or if it is a leap year which starts on a Wednesday (December 31st
 * is a Thursday then), else 52.
 *
 * @params
 * @table
 * @row{year, int32_t, [in] The year.}
 * @endtable
 *
 * @return 52 or 53.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{dec31_wday, int32_t, The weekday of December 31st of the year}
 * @row{prev, int32_t, The preceding year}
 * @row{prev_dec31_wday, int32_t, The weekday of its December 31st}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p dec31_wday to
 *    @p{(year + (year / 4) - (year / 100) + (year / 400)) % 7}.
 * 2. Set @p{prev} to @p{year - 1}.
 * 3. Set @p prev_dec31_wday to
 *    @p{(prev + (prev / 4) - (prev / 100) + (prev / 400)) % 7}.
 * 4. Return @p 53 if (@p dec31_wday is equal to @p 4 or @p prev_dec31_wday is
 *    equal to @p 3), otherwise @p 52.
 *
 * @calls
 * None.
 */
static int32_t iso_weeks_in_year(int32_t year)
{
    // A year has 53 weeks if it starts on a Thursday, or if it is a leap year
    // which starts on a Wednesday (December 31st is a Thursday then).
    int32_t dec31_wday = (year + (year / 4) - (year / 100) + (year / 400)) % 7;
    int32_t prev = year - 1;
    int32_t prev_dec31_wday =
        (prev + (prev / 4) - (prev / 100) + (prev / 400)) % 7;

    return ((dec31_wday == 4) || (prev_dec31_wday == 3)) ? 53 : 52;
}

/**
 * @funcname iso_week
 *
 * @description
 * Returns the ISO 8601 (week-based) year and week of a date: weeks begin on a
 * Monday; week 1 of a year is the week which contains January 4th, so the days
 * before it belong to the last week of the preceding year, and December
 * 29th-31st may belong to week 1 of the following year.
 *
 * @params
 * @table
 * @row{timeptr, const struct tm *, [in] The date.}
 * @row{year, int32_t *, [out] Where the week-based year is stored.}
 * @row{week, int32_t *, [out] Where the week is stored.}
 * @endtable
 *
 * @globals
 * @table
 * @row{tm0_year, const int, The year of tm_year 0 (1900)}
 * @endtable
 *
 * @locals
 * @table
 * @row{w, int32_t, The week}
 * @row{wday_monday, int32_t, The weekday, 1 (Monday) to 7 (Sunday)}
 * @row{y, int32_t, The year}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p y to @p{timeptr->tm_year + tm0_year}.
 * 2. Set @p wday_monday to @p{((timeptr->tm_wday + 6) % 7) + 1}.
 * 3. Set @p w to @p{(((timeptr->tm_yday + 1) - wday_monday) + 10) / 7}.
 * 4. If @p w is less than @p 1:
 *    1. Decrement @p y.
 *    2. Call @p iso_weeks_in_year() with the argument @p y, and store the
 *       result in @p w.
 * 5. Otherwise, if @p w is greater than @p{iso_weeks_in_year(y)}:
 *    1. Increment @p y.
 *    2. Set @p w to @p 1.
 * 6. Otherwise:
 *    1. Do nothing.
 * 7. Set @p{*year} to @p y.
 * 8. Set @p{*week} to @p w.
 *
 * @calls
 * - iso_weeks_in_year()
 */
static void iso_week(const struct tm* timeptr, int32_t* year, int32_t* week)
{
    int32_t y = timeptr->tm_year + tm0_year;
    // 1 (Monday) - 7 (Sunday)
    int32_t wday_monday = ((timeptr->tm_wday + 6) % 7) + 1;
    int32_t w = (((timeptr->tm_yday + 1) - wday_monday) + 10) / 7;

    if(w < 1) {
        y--;
        w = iso_weeks_in_year(y);
    }
    else if(w > iso_weeks_in_year(y)) {
        y++;
        w = 1;
    }
    else {
        // The week belongs to the year of the date.
    }
    *year = y;
    *week = w;
}

/**
 * @funcname time_composite_format
 *
 * @description
 * Returns the format which defines a conversion (such as %%c, %%D or %%T).
 *
 * @params
 * @table
 * @row{spec, char, [in] The conversion.}
 * @endtable
 *
 * @return The format, or NULL if the conversion isn't defined by another
 *         format.
 *
 * @globals
 * @table
 * @row{current_locale_time, locale_time_t *, The time formats of the current
 *   locale}
 * @endtable
 *
 * @locals
 * @table
 * @row{format, const char *, The format}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Depending on @p{spec}:
 *    1. Case @p{'c'}:
 *       1. Set @p format to @p{current_locale_time->date_time_format}.
 *       2. Leave the switch.
 *    2. Case @p{'D'}:
 *       1. Set @p format to @p{"%%m/%%d/%%y"}.
 *       2. Leave the switch.
 *    3. Case @p{'F'}:
 *       1. Set @p format to @p{"%%Y-%%m-%%d"}.
 *       2. Leave the switch.
 *    4. Case @p{'h'}:
 *       1. Set @p format to @p{"%%b"}.
 *       2. Leave the switch.
 *    5. Case @p{'r'}:
 *       1. Set @p format to @p{current_locale_time->time_12_format}.
 *       2. Leave the switch.
 *    6. Case @p{'R'}:
 *       1. Set @p format to @p{"%%H:%%M"}.
 *       2. Leave the switch.
 *    7. Case @p{'T'}:
 *       1. Set @p format to @p{"%%H:%%M:%%S"}.
 *       2. Leave the switch.
 *    8. Case @p{'x'}:
 *       1. Set @p format to @p{current_locale_time->date_format}.
 *       2. Leave the switch.
 *    9. Case @p{'X'}:
 *       1. Set @p format to @p{current_locale_time->time_format}.
 *       2. Leave the switch.
 *    10. Otherwise (default):
 *        1. Set @p format to @p NULL.
 *        2. Leave the switch.
 * 2. Return @p format.
 *
 * @calls
 * None.
 */
static const char* time_composite_format(char spec)
{
    const char* format;

    switch(spec) {
        case 'c':
            format = current_locale_time->date_time_format;
            break;
        case 'D':
            format = "%m/%d/%y";
            break;
        case 'F':
            format = "%Y-%m-%d";
            break;
        case 'h':
            format = "%b";
            break;
        case 'r':
            format = current_locale_time->time_12_format;
            break;
        case 'R':
            format = "%H:%M";
            break;
        case 'T':
            format = "%H:%M:%S";
            break;
        case 'x':
            format = current_locale_time->date_format;
            break;
        case 'X':
            format = current_locale_time->time_format;
            break;
        default:
            format = NULL;
            break;
    }
    return format;
}

/**
 * @funcname time_convert
 *
 * @description
 * Appends the result of a conversion which isn't defined by another format (an
 * undefined one gives "??").
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{spec, char, [in] The conversion.}
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @endtable
 *
 * @return true on success, false if there is no room for it.
 *
 * @globals
 * @table
 * @row{current_locale_time, locale_time_t *, The time formats of the current
 *   locale}
 * @row{timezone, long, The difference between UTC and local time, in seconds}
 * @row{tm0_year, const int, The year of tm_year 0 (1900)}
 * @endtable
 *
 * @locals
 * @table
 * @row{east, int64_t, The offset of the time zone east of UTC, in seconds}
 * @row{iso_week_number, int32_t, The week-based week}
 * @row{iso_year, int32_t, The week-based year}
 * @row{locale, const locale_time_t *, The time formats of the locale}
 * @row{minutes, int64_t, Its magnitude, in minutes}
 * @row{ok, bool, Whether it was appended}
 * @row{year, int32_t, The year}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p locale to @p current_locale_time.
 * 2. Set @p year to @p{timeptr->tm_year + tm0_year}.
 * 3. Depending on @p{spec}:
 *    1. Case @p{'a'}:
 *       1. Call @p time_print_name() with the arguments @p tfs,
 *          @p{locale->weekday_abbrev}, @p 7 and @p{timeptr->tm_wday}, and store
 *          the result in @p ok.
 *       2. Leave the switch.
 *    2. Case @p{'A'}:
 *       1. Call @p time_print_name() with the arguments @p tfs,
 *          @p{locale->weekday}, @p 7 and @p{timeptr->tm_wday}, and store the
 *          result in @p ok.
 *       2. Leave the switch.
 *    3. Case @p{'b'}:
 *       1. Call @p time_print_name() with the arguments @p tfs,
 *          @p{locale->month_abbrev}, @p 12 and @p{timeptr->tm_mon}, and store
 *          the result in @p ok.
 *       2. Leave the switch.
 *    4. Case @p{'B'}:
 *       1. Call @p time_print_name() with the arguments @p tfs,
 *          @p{locale->month}, @p 12 and @p{timeptr->tm_mon}, and store the
 *          result in @p ok.
 *       2. Leave the switch.
 *    5. Case @p{'C'}:
 *       1. Call @p time_print_number() with the arguments @p tfs,
 *          @p{year / 100}, @p{2U} and @p{'0'}, and store the result in @p ok.
 *       2. Leave the switch.
 *    6. Case @p{'d'}:
 *       1. Call @p time_print_number() with the arguments @p tfs,
 *          @p{timeptr->tm_mday}, @p{2U} and @p{'0'}, and store the result in
 *          @p ok.
 *       2. Leave the switch.
 *    7. Case @p{'e'}:
 *       1. Call @p time_print_number() with the arguments @p tfs,
 *          @p{timeptr->tm_mday}, @p{2U} and @p{' '}, and store the result in
 *          @p ok.
 *       2. Leave the switch.
 *    8. Case @p{'g'}:
 *       1. Call @p iso_week() with the arguments @p timeptr, the address of
 *          @p iso_year and the address of @p iso_week_number.
 *       2. Call @p time_print_number() with the arguments @p tfs,
 *          @p{((iso_year % 100) + 100) % 100}, @p{2U} and @p{'0'}, and store
 *          the result in @p ok.
 *       3. Leave the switch.
 *    9. Case @p{'G'}:
 *       1. Call @p iso_week() with the arguments @p timeptr, the address of
 *          @p iso_year and the address of @p iso_week_number.
 *       2. Call @p time_print_number() with the arguments @p tfs, @p iso_year,
 *          @p{1U} and @p{'0'}, and store the result in @p ok.
 *       3. Leave the switch.
 *    10. Case @p{'H'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_hour}, @p{2U} and @p{'0'}, and store the result in
 *           @p ok.
 *        2. Leave the switch.
 *    11. Case @p{'I'}:
 *        1. Call @p time_print_number() with the arguments @p tfs, @p 12 if
 *           @p{(timeptr->tm_hour % 12)} is equal to @p 0, otherwise
 *           @p{(timeptr->tm_hour % 12)}, @p{2U} and @p{'0'}, and store the
 *           result in @p ok.
 *        2. Leave the switch.
 *    12. Case @p{'j'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_yday + 1}, @p{3U} and @p{'0'}, and store the result
 *           in @p ok.
 *        2. Leave the switch.
 *    13. Case @p{'m'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_mon + 1}, @p{2U} and @p{'0'}, and store the result
 *           in @p ok.
 *        2. Leave the switch.
 *    14. Case @p{'M'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_min}, @p{2U} and @p{'0'}, and store the result in
 *           @p ok.
 *        2. Leave the switch.
 *    15. Case @p{'n'}:
 *        1. Call @p time_print_char() with the arguments @p tfs and @p{'\n'},
 *           and store the result in @p ok.
 *        2. Leave the switch.
 *    16. Case @p{'p'}:
 *        1. Call @p time_print_name() with the arguments @p tfs,
 *           @p{locale->am_pm}, @p 2 and @p{timeptr->tm_hour / 12}, and store
 *           the result in @p ok.
 *        2. Leave the switch.
 *    17. Case @p{'S'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_sec}, @p{2U} and @p{'0'}, and store the result in
 *           @p ok.
 *        2. Leave the switch.
 *    18. Case @p{'t'}:
 *        1. Call @p time_print_char() with the arguments @p tfs and @p{'\t'},
 *           and store the result in @p ok.
 *        2. Leave the switch.
 *    19. Case @p{'u'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{((timeptr->tm_wday + 6) % 7) + 1}, @p{1U} and @p{'0'}, and store
 *           the result in @p ok.
 *        2. Leave the switch.
 *    20. Case @p{'U'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{((timeptr->tm_yday + 7) - timeptr->tm_wday) / 7}, @p{2U} and
 *           @p{'0'}, and store the result in @p ok.
 *        2. Leave the switch.
 *    21. Case @p{'V'}:
 *        1. Call @p iso_week() with the arguments @p timeptr, the address of
 *           @p iso_year and the address of @p iso_week_number.
 *        2. Call @p time_print_number() with the arguments @p tfs,
 *           @p iso_week_number, @p{2U} and @p{'0'}, and store the result in
 *           @p ok.
 *        3. Leave the switch.
 *    22. Case @p{'w'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{timeptr->tm_wday}, @p{1U} and @p{'0'}, and store the result in
 *           @p ok.
 *        2. Leave the switch.
 *    23. Case @p{'W'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{((timeptr->tm_yday + 7) - ((timeptr->tm_wday + 6) % 7)) / 7},
 *           @p{2U} and @p{'0'}, and store the result in @p ok.
 *        2. Leave the switch.
 *    24. Case @p{'y'}:
 *        1. Call @p time_print_number() with the arguments @p tfs,
 *           @p{((year % 100) + 100) % 100}, @p{2U} and @p{'0'}, and store the
 *           result in @p ok.
 *        2. Leave the switch.
 *    25. Case @p{'Y'}:
 *        1. Call @p time_print_number() with the arguments @p tfs, @p year,
 *           @p{1U} and @p{'0'}, and store the result in @p ok.
 *        2. Leave the switch.
 *    26. Case @p{'z'}:
 *        1. Set @p east to @p{-(int64_t) timezone}.
 *        2. Set @p minutes to @p{((east < 0) ? -east : east) / 60}.
 *        3. Call @p time_print_char() with the arguments @p tfs and @p{'-'} if
 *           @p east is less than @p 0, otherwise @p{'+'}, and store the result
 *           in @p ok.
 *        4. If @p ok is true:
 *           1. Call @p time_print_number() with the arguments @p tfs,
 *              @p{((minutes / 60) * 100) + (minutes % 60)}, @p{4U} and @p{'0'},
 *              and store the result in @p ok.
 *        5. Leave the switch.
 *    27. Case @p{'Z'}:
 *        1. Call @p time_print_string() with the arguments @p tfs and
 *           @p{locale->tz_name}, and store the result in @p ok.
 *        2. Leave the switch.
 *    28. Case @p{'%%'}:
 *        1. Call @p time_print_char() with the arguments @p tfs and @p{'%%'},
 *           and store the result in @p ok.
 *        2. Leave the switch.
 *    29. Otherwise (default):
 *        1. Call @p time_print_string() with the arguments @p tfs and @p{"??"},
 *           and store the result in @p ok.
 *        2. Leave the switch.
 * 4. Return @p ok.
 *
 * @calls
 * - time_print_name()
 * - time_print_number()
 * - iso_week()
 * - time_print_char()
 * - time_print_string()
 */
static bool time_convert(time_format_state_t* tfs, char spec,
    const struct tm* timeptr)
{
    const locale_time_t* locale = current_locale_time;
    int32_t year = timeptr->tm_year + tm0_year;
    int32_t iso_year;
    int32_t iso_week_number;
    bool ok;

    switch(spec) {
        case 'a':
            ok = time_print_name(tfs, locale->weekday_abbrev, 7,
                                 timeptr->tm_wday);
            break;
        case 'A':
            ok = time_print_name(tfs, locale->weekday, 7, timeptr->tm_wday);
            break;
        case 'b':
            ok = time_print_name(tfs, locale->month_abbrev, 12,
                                 timeptr->tm_mon);
            break;
        case 'B':
            ok = time_print_name(tfs, locale->month, 12, timeptr->tm_mon);
            break;
        case 'C': // 00-99, the year divided by 100.
            ok = time_print_number(tfs, year / 100, 2U, '0');
            break;
        case 'd': // 01-31
            ok = time_print_number(tfs, timeptr->tm_mday, 2U, '0');
            break;
        case 'e': // 1-31, single digit prepended by space.
            ok = time_print_number(tfs, timeptr->tm_mday, 2U, ' ');
            break;
        case 'g': // 00-99, week-based.
            iso_week(timeptr, &iso_year, &iso_week_number);
            ok = time_print_number(tfs, ((iso_year % 100) + 100) % 100, 2U,
                                   '0');
            break;
        case 'G': // Week-based.
            iso_week(timeptr, &iso_year, &iso_week_number);
            ok = time_print_number(tfs, iso_year, 1U, '0');
            break;
        case 'H': // 00-23.
            ok = time_print_number(tfs, timeptr->tm_hour, 2U, '0');
            break;
        case 'I': // 01-12.
            ok = time_print_number(tfs,
                ((timeptr->tm_hour % 12) == 0) ? 12 : (timeptr->tm_hour % 12),
                2U, '0');
            break;
        case 'j': // 001-366.
            ok = time_print_number(tfs, timeptr->tm_yday + 1, 3U, '0');
            break;
        case 'm': // 01-12.
            ok = time_print_number(tfs, timeptr->tm_mon + 1, 2U, '0');
            break;
        case 'M': // 00-59.
            ok = time_print_number(tfs, timeptr->tm_min, 2U, '0');
            break;
        case 'n':
            ok = time_print_char(tfs, '\n');
            break;
        case 'p':
            ok = time_print_name(tfs, locale->am_pm, 2, timeptr->tm_hour / 12);
            break;
        case 'S': // 00-60.
            ok = time_print_number(tfs, timeptr->tm_sec, 2U, '0');
            break;
        case 't':
            ok = time_print_char(tfs, '\t');
            break;
        case 'u': // 1-7, since Monday
            ok = time_print_number(tfs, ((timeptr->tm_wday + 6) % 7) + 1, 1U,
                                   '0');
            break;
        case 'U': // 00-53, the first Sunday is the first day of week 1.
            ok = time_print_number(tfs,
                ((timeptr->tm_yday + 7) - timeptr->tm_wday) / 7, 2U, '0');
            break;
        case 'V': // 01-53, week-based.
            iso_week(timeptr, &iso_year, &iso_week_number);
            ok = time_print_number(tfs, iso_week_number, 2U, '0');
            break;
        case 'w': // 0-6, since Sunday
            ok = time_print_number(tfs, timeptr->tm_wday, 1U, '0');
            break;
        case 'W': // 00-53, the first Monday is the first day of week 1.
            ok = time_print_number(tfs,
                ((timeptr->tm_yday + 7) - ((timeptr->tm_wday + 6) % 7)) / 7,
                2U, '0');
            break;
        case 'y': // 00-99.
            ok = time_print_number(tfs, ((year % 100) + 100) % 100, 2U, '0');
            break;
        case 'Y':
            ok = time_print_number(tfs, year, 1U, '0');
            break;
        case 'z':
            {
                // 'timezone' is the number of seconds west of UTC; %z is
                // +hhmm east of it.
                int64_t east = -(int64_t) timezone;
                int64_t minutes = ((east < 0) ? -east : east) / 60;

                ok = time_print_char(tfs, (east < 0) ? '-' : '+');
                if(ok) {
                    ok = time_print_number(tfs,
                        ((minutes / 60) * 100) + (minutes % 60), 4U, '0');
                }
            }
            break;
        case 'Z':
            ok = time_print_string(tfs, locale->tz_name);
            break;
        case '%':
            ok = time_print_char(tfs, '%');
            break;
        default: // Behaviour is undefined.
            ok = time_print_string(tfs, "??");
            break;
    }
    return ok;
}

/**
 * @funcname time_format
 *
 * @description
 * Produces the string of a format and a broken-down time according to the rules
 * of strftime(), without the terminating NUL; the E and O modifiers are
 * ignored.
 *
 * @params
 * @table
 * @row{tfs, time_format_state_t *, [in,out] The output.}
 * @row{format, const char *, [in] The format.}
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @endtable
 *
 * @return true on success, false if there isn't enough room.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{depth, uint32_t, The index of the innermost one}
 * @row{done, bool, Whether the format has ended}
 * @row{formats, const char *[3], The formats being processed}
 * @row{ok, bool, Whether the output is complete so far}
 * @row{spec, char, The conversion}
 * @row{sub_format, const char *, The format of a composite conversion}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p depth to @p{0U}.
 * 2. Set @p ok to @p true.
 * 3. Set @p done to @p false.
 * 4. Set @p{formats[0]} to @p format.
 * 5. While @p ok is true and @p done is false:
 *    1. If the value at @p{formats[depth]} is equal to @p{'\0'}:
 *       1. If @p depth is equal to @p{0U}:
 *          1. Set @p done to @p true.
 *       2. Otherwise:
 *          1. Decrement @p depth.
 *    2. Otherwise, if the value at @p{formats[depth]} is not equal to @p{'%%'}:
 *       1. Call @p time_print_char() with the arguments @p tfs and the value at
 *          @p{formats[depth]}, and store the result in @p ok.
 *       2. Increment @p{formats[depth]}.
 *    3. Otherwise:
 *       1. Increment @p{formats[depth]}.
 *       2. While the value at @p{formats[depth]} is equal to @p{'E'} or the
 *          value at @p{formats[depth]} is equal to @p{'O'}:
 *          1. Increment @p{formats[depth]}.
 *       3. Set @p spec to the value at @p{formats[depth]}.
 *       4. If @p spec is equal to @p{'\0'}:
 *          1. Set @p done to @p true.
 *       5. Otherwise:
 *          1. Increment @p{formats[depth]}.
 *          2. Call @p time_composite_format() with the argument @p spec, and
 *             store the result in @p sub_format.
 *          3. If @p sub_format is not NULL and @p depth is less than
 *             @p{(TIME_FORMAT_DEPTH - 1U)}:
 *             1. Increment @p depth.
 *             2. Set @p{formats[depth]} to @p sub_format.
 *          4. Otherwise:
 *             1. Call @p time_convert() with the arguments @p tfs, @p spec and
 *                @p timeptr, and store the result in @p ok.
 * 6. Return @p ok.
 *
 * @calls
 * - time_print_char()
 * - time_composite_format()
 * - time_convert()
 */
static bool time_format(time_format_state_t* tfs, const char* format,
    const struct tm * timeptr)
{
    const char* formats[TIME_FORMAT_DEPTH]; // Formats being processed.
    uint32_t depth = 0U; // Index of the innermost format in 'formats'.
    bool ok = true;
    bool done = false;

    formats[0] = format;

    while(ok && !done) {
        const char* sub_format;
        char spec;

        if(*formats[depth] == '\0') {
            // End of this format: continue with the enclosing one.
            if(depth == 0U) {
                done = true;
            }
            else {
                depth--;
            }
        }
        else if(*formats[depth] != '%') {
            ok = time_print_char(tfs, *formats[depth]);
            formats[depth]++;
        }
        else {
            formats[depth]++; // First character after '%'

            // Currently 'E' and 'O' modifiers are ignored.
            while((*formats[depth] == 'E') || (*formats[depth] == 'O')) {
                formats[depth]++;
            }

            spec = *formats[depth];
            if(spec == '\0') {
                // Missed actual specifier after '%': stop here.
                done = true;
            }
            else {
                formats[depth]++;
                sub_format = time_composite_format(spec);
                if((sub_format != NULL) && (depth < (TIME_FORMAT_DEPTH - 1U))) {
                    depth++;
                    formats[depth] = sub_format;
                }
                else {
                    ok = time_convert(tfs, spec, timeptr);
                }
            }
        }
    }
    return ok;
}

/**
 * @funcname strftime
 *
 * @description
 * Formats a broken-down time into a buffer of a size (C standard).
 *
 * @params
 * @table
 * @row{s, char *, [out] The buffer.}
 * @row{maxsize, size_t, [in] Its size.}
 * @row{format, const char *, [in] The format.}
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @endtable
 *
 * @return The number of characters (without the NUL), or 0 if they don't fit.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, size_t, The number of characters}
 * @row{tfs, time_format_state_t, The output}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p result to @p{0U}.
 * 2. Set @p tfs.out to @p s.
 * 3. Set @p tfs.n to @p maxsize.
 * 4. Set @p tfs.bytes_used_total to @p{0U}.
 * 5. If @p maxsize is not equal to @p{0U}:
 *    1. If @p{time_format(&tfs, format, timeptr)} is true:
 *       1. Set @p{*tfs.out} to @p{'\0'}.
 *       2. Set @p result to @p tfs.bytes_used_total.
 * 6. Return @p result.
 *
 * @calls
 * - time_format()
 */
size_t strftime(char * s, size_t maxsize, const char * format,
                const struct tm * timeptr)
{
    time_format_state_t tfs;
    size_t result = 0U;

    tfs.out = s;
    tfs.n = maxsize;
    tfs.bytes_used_total = 0U;

    if(maxsize != 0U) {
        if(time_format(&tfs, format, timeptr)) {
            // Append terminating null.
            *tfs.out = '\0';
            result = tfs.bytes_used_total;
        }
    }
    return result;
}
