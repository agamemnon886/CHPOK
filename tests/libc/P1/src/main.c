/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: <strings.h> is included for
 * strncasecmp(), which is declared there, no longer in <string.h>. Checks of
 * errno (its start value, one per process, in a second process ERRNO that
 * runs in NORMAL mode and prints the DONE line), strerror() and
 * strerror_r() are added.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: the ctype checks take every
 * argument from -1 to 255 and arguments outside that range, against
 * reference classes of the C locale; DEL is a control character only. The
 * string functions have checks named after their HLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: checks of the functions of
 * <stdlib.h> (abs(), div(), atoi(), strtol(), bsearch(), qsort(), rand() and
 * their variants), named after their HLRs; checks of the allocation of
 * memory (malloc() and the like, strdup(), strndup()), with an error handler
 * that checks the application error of a bad free(); checks of <inttypes.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-11: checks of strtod(), strtof(),
 * strtold() and atof().
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: checks of the functions of
 * formatted output (the conversions, numbered arguments, the errors,
 * snprintf(), sprintf(), vsnprintf()), named after their HLRs; checks of the
 * streams (fputc(), putc(), fputs(), puts(), fwrite(), fprintf(), fflush(),
 * setvbuf(), setbuf(), ferror(), feof(), clearerr(), perror()). Checks of
 * sscanf() and vsscanf(), named after their HLRs. Checks of the two clocks
 * of clock_gettime(): CLOCK_REALTIME gives the calendar time, CLOCK_MONOTONIC
 * the time since the start. The checks of the time functions are named after
 * their HLRs and cover the dates before 1970 and up to the limits of tm_year,
 * EOVERFLOW, mktime() normalising, asctime() ranges, clock(), clock_getres(),
 * timespec_get(), tzset() and tzname, and the flags, widths, %s, %z and %Z of
 * strftime(). Checks of setlocale() and localeconv(), named after their
 * HLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: checks of setjmp() and
 * longjmp(), named after their HLRs. The process ERRNO waits 500 ms before
 * it prints the DONE line, so that a failure of the partition P2 (assert()
 * and abort()) after its own DONE line would come before the end of the
 * test.
 *
 * Modified by Kirill Brazhnikov, 2026-12-16: checks of strtod(), strtof(),
 * strtold(), atof() and the floating conversions of snprintf() in the four
 * rounding directions of <fenv.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: checks of the macros and types of
 * <unistd.h>, <sys/types.h> and <limits.h> and of the macros of the compilation
 * environment (__STDC_NO_COMPLEX__, __STDC_NO_THREADS__), named after their
 * SRQs. The main process also runs the checks of the headers of C of
 * posix/include (lang_test.c), which a file of their own keeps apart:
 * <iso646.h> makes macros of words such as and and not. SSIZE_MAX is LLONG_MAX.
 * The warning of clang about the conversion %mls, which it doesn't know, is
 * turned off for its two checks; if and else instead of the conditional
 * operator; the check of DBL_MAX names the requirement of the double, HLR 05 of
 * __libc_format_float(); the entry points of processes and the error handler
 * are converted to SYSTEM_ADDRESS_TYPE with a cast; jump_back() and jump_from()
 * are defined without _Noreturn; checks that a char is signed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the two checks of the conversion
 * %mls call scan_v() instead of sscanf(): no warning has to be turned off.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries. The checks of clock() don't depend on how long the calls
 * take: clock_gettime() is called before and after it. memcpy(), memmove() and
 * memset() have more checks, in mem_test.c. Checks of rand_r(), named after its
 * HLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: a check of
 * _POSIX_THREAD_THREADS_MAX.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: clock() is checked against the
 * clock of the processor time. A check of _POSIX_THREAD_PRIORITY_SCHEDULING.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: asctime_r() and ctime_r(), the
 * limits of the values of threads, and more options of <unistd.h>.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: the functions that read and
 * position a stream, with stdin and stdout; vprintf().
 */

/*
 * libc test, partition P1.
 *
 * Checks libc: string and memory functions, snprintf() formats, sscanf(),
 * ctype, the time functions, the locale, setjmp() and longjmp(), errno,
 * strerror() and strerror_r(), and the macros and types of the profile
 * (<unistd.h>, <sys/types.h>, <limits.h>). The checks of <float.h>, <stddef.h>,
 * <stdint.h> and the like are in lang_test.c, and those of memcpy(), memmove()
 * and memset() with many lengths and addresses in mem_test.c. The comparisons
 * use local helpers, not the functions under test. The main process runs the
 * checks, then starts the process ERRNO and sets the partition to NORMAL mode;
 * ERRNO checks that its errno is its own and prints the last line, "P1 DONE: <n>
 * failure(s)" (see tests/README). Checks named after a requirement (HLRQ_...)
 * verify it.
 */

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stdlib.h>
#include <limits.h>
#include <float.h>
#include <stdarg.h>
/*
 * MISRA C:2025 Rule 21.10 deviation: the test checks the functions of <time.h>
 * of libc, so it has to use them.
 */
#include <time.h>
#include <stdint.h>
#include <inttypes.h>
#include <locale.h>
/*
 * MISRA C:2025 Rule 21.12 deviation: the test sets the rounding direction
 * with fesetround() of <fenv.h>, to check the conversions in each of them.
 */
#include <fenv.h>
/*
 * MISRA C:2025 Rule 21.4 deviation: the test checks libc's setjmp() and
 * longjmp().
 */
#include <setjmp.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/error.h>
#include <arinc653/time.h>
#include "lang_test.h"
#include "mem_test.h"

/*
 * The time that the process ERRNO waits before the DONE line: 500 ms, in
 * nanoseconds, for the partition P2 to end (see P2/src/main.c).
 */
#define DONE_WAIT 500000000

static int32_t fails;

/* The address of the errno of the main process, for the process ERRNO. */
static int *main_errno;

static pok_bool_t same(const char *a, const char *b)
{
    size_t i = 0U;

    while ((a[i] != '\0') && (a[i] == b[i])) {
        i++;
    }
    return a[i] == b[i];
}

static void check_int(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

static void check_true(const char *name, pok_bool_t ok)
{
    if (ok) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL\n", name);
        fails++;
    }
}

static void check_str(const char *name, const char *got, const char *want)
{
    if ((got != NULL) && same(got, want)) {
        (void) printf("TEST %s: PASS\n", name);
    } else if (got != NULL) {
        (void) printf("TEST %s: FAIL (got \"%s\", want \"%s\")\n", name, got,
                      want);
        fails++;
    } else {
        (void) printf("TEST %s: FAIL (got NULL, want \"%s\")\n", name, want);
        fails++;
    }
}

/* -1, 0 or 1 for the sign of v. */
static int64_t sign(int64_t v)
{
    if (v < 0) {
        return -1;
    } else if (v > 0) {
        return 1;
    } else {
        return 0;
    }
}

static void test_string(void)
{
    char buf[32];
    char tok[] = "a,b;;c";
    const char *s = "hello world";
    const char *high = "a\xe9" "b\xe9";
    const char *t;

    check_int("strlen empty", (int64_t) strlen(""), 0);
    check_int("strlen", (int64_t) strlen("abc"), 3);
    check_int("strcmp equal", strcmp("abc", "abc"), 0);
    check_int("strcmp less", sign(strcmp("abc", "abd")), -1);
    check_int("strcmp greater", sign(strcmp("b", "a")), 1);
    check_int("strcmp prefix", sign(strcmp("ab", "abc")), -1);
    check_int("strncmp equal prefix", strncmp("abcx", "abcy", 3), 0);
    check_int("strncmp differs", sign(strncmp("abcx", "abcy", 4)), -1);
    check_int("strncasecmp equal", strncasecmp("HeLLo", "hello", 5), 0);
    check_int("strncasecmp less", sign(strncasecmp("abc", "ABD", 3)), -1);
    check_int("strncasecmp greater", sign(strncasecmp("b", "A", 1)), 1);
    check_int("strncasecmp length", strncasecmp("Zeta", "zeta1", 4), 0);
    check_int("strncasecmp prefix", sign(strncasecmp("ab", "ABC", 3)), -1);

    (void) memset(buf, (int) 'x', sizeof(buf));
    (void) strncpy(buf, "ab", 5);
    check_true("strncpy pads with NUL",
               (buf[2] == '\0') && (buf[4] == '\0') && (buf[5] == 'x'));
    (void) memset(buf, (int) 'x', sizeof(buf));
    (void) strncpy(buf, "abcdef", 3);
    check_true("strncpy truncates without NUL",
               (buf[2] == 'c') && (buf[3] == 'x'));
    (void) strcpy(buf, "foo");
    (void) strcat(buf, "bar");
    check_str("strcpy+strcat", buf, "foobar");
    (void) strncat(buf, "bazqux", 3);
    check_str("strncat", buf, "foobarbaz");

    check_true("strchr", strchr(s, (int) 'l') == &s[2]);
    check_true("strrchr", strrchr(s, (int) 'o') == &s[7]);
    check_true("strchr NUL", strchr(s, (int) '\0') == &s[11]);
    check_true("strchr missing", strchr(s, (int) 'z') == NULL);
    check_true("strchr byte above 0x7f", strchr(high, 0xe9) == &high[1]);
    check_true("strrchr byte above 0x7f", strrchr(high, 0xe9) == &high[3]);
    check_true("strrchr NUL", strrchr(high, (int) '\0') == &high[4]);
    check_true("strpbrk byte above 0x7f", strpbrk(high, "\xe9") == &high[1]);
    check_true("strstr", strstr(s, "o w") == &s[4]);
    check_true("strstr empty", strstr(s, "") == s);
    check_true("strstr missing", strstr(s, "xyz") == NULL);
    check_int("strspn", (int64_t) strspn("abcde", "abc"), 3);
    check_int("strcspn", (int64_t) strcspn("abcde", "dc"), 2);
    check_true("strpbrk", strpbrk(s, "ow") == &s[4]);

    t = strtok(tok, ",;");
    check_str("strtok 1", t, "a");
    t = strtok(NULL, ",;");
    check_str("strtok 2", t, "b");
    t = strtok(NULL, ",;");
    check_str("strtok 3", t, "c");
    check_true("strtok end", strtok(NULL, ",;") == NULL);
}

static void test_memory(void)
{
    char buf[16];
    const unsigned char bytes[4] = { 1U, 2U, 0xabU, 4U };
    /* "abc", "ab\x01", "ab\x02", "\x80" and "\x01" as bytes. */
    const uint8_t abc1[3] = { 0x61U, 0x62U, 0x63U };
    const uint8_t abc2[3] = { 0x61U, 0x62U, 0x63U };
    const uint8_t ab1[3] = { 0x61U, 0x62U, 0x01U };
    const uint8_t ab2[3] = { 0x61U, 0x62U, 0x02U };
    const uint8_t b80[1] = { 0x80U };
    const uint8_t b01[1] = { 0x01U };

    (void) memcpy(buf, "0123456789", 11);
    (void) memmove(&buf[2], buf, 5);           /* overlapping, forward */
    check_str("memmove forward", buf, "0101234789");
    (void) memcpy(buf, "0123456789", 11);
    (void) memmove(buf, &buf[3], 5);           /* overlapping, backward */
    check_str("memmove backward", buf, "3456756789");
    (void) memset(buf, 0xab, 3);
    check_int("memset value", (unsigned char) buf[1], 0xab);
    check_true("memset length", buf[3] == '6');
    check_int("memcmp equal", memcmp(abc1, abc2, 3), 0);
    check_int("memcmp less", sign(memcmp(ab1, ab2, 3)), -1);
    check_int("memcmp unsigned bytes", sign(memcmp(b80, b01, 1)), 1);
    check_true("memchr", memchr(bytes, 0xab, 4) == &bytes[2]);
    check_true("memchr missing", memchr(bytes, 5, 4) == NULL);
    (void) memcpy(buf, "0123456789", 11);
    (void) memmove(&buf[4], buf, 4);           /* adjacent, no overlap */
    check_str("memmove adjacent", buf, "0123012389");
    (void) memmove(buf, buf, 10);              /* same area */
    check_str("memmove same", buf, "0123012389");
}

/* The string functions, each check named after the HLR it verifies. */
/* Whether the n bytes at a and b are equal (memcmp() is under test). */
static pok_bool_t same_bytes(const char *a, const char *b, size_t n)
{
    size_t i = 0U;

    while ((i < n) && (a[i] == b[i])) {
        i++;
    }
    return i == n;
}

static void test_string_hlr(void)
{
    static const char hay[] = "abcabcd";
    static const char nonul[4] = { 'a', 'b', 'c', 'd' };
    static const unsigned char m_abc[3] = { 0x61U, 0x62U, 0x63U };
    static const unsigned char m_abc2[3] = { 0x61U, 0x62U, 0x63U };
    static const unsigned char m_abd[3] = { 0x61U, 0x62U, 0x64U };
    static const unsigned char m_a80[2] = { 0x61U, 0x80U };
    static const unsigned char m_a01[2] = { 0x61U, 0x01U };
    const char *s = "hello world";
    char buf[16];
    char tok[] = ",,ab,,cd";
    char seps[] = ",,,";
    char tok2[] = "x y";
    char *state = NULL;
    char *p;

    check_true("HLRQ_LIBC_MEMCHR_MEMCHR_01: memchr() finds the first",
               memchr(hay, 'c', 7U) == &hay[2]);
    check_true("HLRQ_LIBC_MEMCHR_MEMCHR_01: memchr() converts c to a byte",
               memchr(hay, 0x162, 7U) == &hay[1]);
    check_true("HLRQ_LIBC_MEMCHR_MEMCHR_02: memchr() of a missing byte",
               memchr(hay, 'z', 7U) == NULL);
    check_true("HLRQ_LIBC_MEMCHR_MEMCHR_02: memchr() with n 0",
               memchr(hay, 'a', 0U) == NULL);

    check_int("HLRQ_LIBC_MEMCMP_MEMCMP_01: memcmp() of equal bytes",
              memcmp(m_abc, m_abc2, 3U), 0);
    check_int("HLRQ_LIBC_MEMCMP_MEMCMP_01: memcmp() with n 0",
              memcmp(m_abc, m_abd, 0U), 0);
    check_int("HLRQ_LIBC_MEMCMP_MEMCMP_02: memcmp() of unsigned bytes",
              memcmp(m_a80, m_a01, 2U), 0x7f);
    check_int("HLRQ_LIBC_MEMCMP_MEMCMP_02: memcmp() of a smaller byte",
              memcmp(m_abc, m_abd, 3U), -1);

    (void) memset(buf, 'x', sizeof(buf));
    check_true(HLR_MEMCPY ": memcpy() returns s1",
               memcpy(buf, "abcd", 3U) == buf);
    check_true(HLR_MEMCPY ": memcpy() copies n bytes",
               same_bytes(buf, "abcx", 4U));

    check_true("HLRQ_LIBC_MEMMEM_MEMMEM_01: memmem() of an empty needle",
               memmem(hay, 7U, "x", 0U) == hay);
    check_true("HLRQ_LIBC_MEMMEM_MEMMEM_02: memmem() finds the first",
               memmem(hay, 7U, "bc", 2U) == &hay[1]);
    check_true("HLRQ_LIBC_MEMMEM_MEMMEM_02: memmem() at the end",
               memmem(hay, 7U, "cd", 2U) == &hay[5]);
    check_true("HLRQ_LIBC_MEMMEM_MEMMEM_03: memmem() of a missing needle",
               memmem(hay, 7U, "db", 2U) == NULL);
    check_true("HLRQ_LIBC_MEMMEM_MEMMEM_03: memmem() only in haystacklen",
               memmem(hay, 6U, "cd", 2U) == NULL);
    check_true("HLRQ_LIBC_MEMMEM_MEMMEM_03: memmem() of a longer needle",
               memmem("ab", 2U, "abc", 3U) == NULL);

    (void) strcpy(buf, "abcdef");
    check_true(HLR_MEMMOVE ": memmove() returns s1",
               memmove(&buf[1], buf, 4U) == &buf[1]);
    check_str(HLR_MEMMOVE ": memmove() to a later area",
              buf, "aabcdf");
    (void) strcpy(buf, "abcdef");
    (void) memmove(buf, &buf[2], 4U);
    check_str(HLR_MEMMOVE ": memmove() to an earlier area",
              buf, "cdefef");

    (void) memset(buf, 'x', sizeof(buf));
    check_true(HLR_MEMSET ": memset() returns s",
               memset(buf, 0x141, 3U) == buf);
    check_true(HLR_MEMSET ": memset() stores c as a byte",
               same_bytes(buf, "AAAx", 4U));

    (void) strcpy(buf, "ab");
    check_true("HLRQ_LIBC_STRCAT_STRCAT_01: strcat() returns s1",
               strcat(buf, "cd") == buf);
    check_str("HLRQ_LIBC_STRCAT_STRCAT_01: strcat() appends", buf, "abcd");
    (void) strcpy(buf, "ab");
    check_true("HLRQ_LIBC_STRCAT_STRNCAT_01: strncat() returns s1",
               strncat(buf, "cdef", 2U) == buf);
    check_str("HLRQ_LIBC_STRCAT_STRNCAT_01: strncat() appends n bytes",
              buf, "abcd");
    (void) strncat(buf, "e", 5U);
    check_str("HLRQ_LIBC_STRCAT_STRNCAT_01: strncat() of a short string",
              buf, "abcde");

    check_true("HLRQ_LIBC_STRCHR_STRCHR_01: strchr() finds the first",
               strchr(s, 'o') == &s[4]);
    check_true("HLRQ_LIBC_STRCHR_STRCHR_01: strchr() finds the null byte",
               strchr(s, 0) == &s[11]);
    check_true("HLRQ_LIBC_STRCHR_STRCHR_02: strchr() of a missing byte",
               strchr(s, 'z') == NULL);
    check_true("HLRQ_LIBC_STRCHR_STRRCHR_01: strrchr() finds the last",
               strrchr(s, 'o') == &s[7]);
    check_true("HLRQ_LIBC_STRCHR_STRRCHR_01: strrchr() of the null byte",
               strrchr(s, 0) == &s[11]);
    check_true("HLRQ_LIBC_STRCHR_STRRCHR_02: strrchr() of a missing byte",
               strrchr(s, 'z') == NULL);

    check_int("HLRQ_LIBC_STRCMP_STRCMP_01: strcmp() of equal strings",
              strcmp("abc", "abc"), 0);
    check_int("HLRQ_LIBC_STRCMP_STRCMP_02: strcmp() of bytes above 127",
              strcmp("a\xe9", "aA"), 0xe9 - 0x41);
    check_int("HLRQ_LIBC_STRCMP_STRCMP_02: strcmp() of a shorter string",
              strcmp("ab", "abc"), -99);
    check_int("HLRQ_LIBC_STRCMP_STRNCMP_01: strncmp() equal in n bytes",
              strncmp("abcX", "abcY", 3U), 0);
    check_int("HLRQ_LIBC_STRCMP_STRNCMP_01: strncmp() with n 0",
              strncmp("a", "b", 0U), 0);
    check_int("HLRQ_LIBC_STRCMP_STRNCMP_01: strncmp() to the null bytes",
              strncmp("ab", "ab", 9U), 0);
    check_int("HLRQ_LIBC_STRCMP_STRNCMP_02: strncmp() of different bytes",
              strncmp("a\xe9", "aA", 2U), 0xe9 - 0x41);

    check_int("HLRQ_LIBC_STRCOLL_STRCOLL_01: strcoll() of equal strings",
              strcoll("abc", "abc"), 0);
    check_int("HLRQ_LIBC_STRCOLL_STRCOLL_02: strcoll() is the byte order",
              strcoll("a\xe9", "aA"), 0xe9 - 0x41);
    (void) memset(buf, 'x', sizeof(buf));
    check_int("HLRQ_LIBC_STRCOLL_STRXFRM_01: strxfrm() returns the length",
              (int64_t) strxfrm(buf, "abc", 4U), 3);
    check_str("HLRQ_LIBC_STRCOLL_STRXFRM_01: strxfrm() copies the string",
              buf, "abc");
    (void) memset(buf, 'x', sizeof(buf));
    check_int("HLRQ_LIBC_STRCOLL_STRXFRM_02: strxfrm() of a long string",
              (int64_t) strxfrm(buf, "abc", 3U), 3);
    check_true("HLRQ_LIBC_STRCOLL_STRXFRM_02: strxfrm() stores nothing",
               buf[0] == 'x');
    check_int("HLRQ_LIBC_STRCOLL_STRXFRM_02: strxfrm() of NULL with n 0",
              (int64_t) strxfrm(NULL, "abcd", 0U), 4);

    check_true("HLRQ_LIBC_STRCPY_STPCPY_01: stpcpy() returns the end",
               stpcpy(buf, "abc") == &buf[3]);
    check_str("HLRQ_LIBC_STRCPY_STPCPY_01: stpcpy() copies", buf, "abc");
    check_true("HLRQ_LIBC_STRCPY_STRCPY_01: strcpy() returns s1",
               strcpy(buf, "xyz") == buf);
    check_str("HLRQ_LIBC_STRCPY_STRCPY_01: strcpy() copies", buf, "xyz");
    (void) memset(buf, 'x', sizeof(buf));
    check_true("HLRQ_LIBC_STRCPY_STPNCPY_01: stpncpy() returns a null byte",
               stpncpy(buf, "ab", 5U) == &buf[2]);
    check_true("HLRQ_LIBC_STRCPY_STPNCPY_01: stpncpy() fills with nulls",
               same_bytes(buf, "ab\0\0\0" "x", 6U));
    (void) memset(buf, 'x', sizeof(buf));
    check_true("HLRQ_LIBC_STRCPY_STPNCPY_02: stpncpy() returns s1 + n",
               stpncpy(buf, "abcdef", 3U) == &buf[3]);
    check_true("HLRQ_LIBC_STRCPY_STPNCPY_02: stpncpy() copies n bytes",
               same_bytes(buf, "abcx", 4U));
    (void) memset(buf, 'x', sizeof(buf));
    check_true("HLRQ_LIBC_STRCPY_STRNCPY_01: strncpy() returns s1",
               strncpy(buf, "ab", 4U) == buf);
    check_true("HLRQ_LIBC_STRCPY_STRNCPY_01: strncpy() fills with nulls",
               same_bytes(buf, "ab\0\0" "x", 5U));
    (void) memset(buf, 'x', sizeof(buf));
    check_true("HLRQ_LIBC_STRCPY_STRNCPY_02: strncpy() of a long string",
               strncpy(buf, "abcdef", 3U) == buf);
    check_true("HLRQ_LIBC_STRCPY_STRNCPY_02: strncpy() copies n bytes",
               same_bytes(buf, "abcx", 4U));

    (void) memset(buf, 'x', sizeof(buf));
    check_int("HLRQ_LIBC_STRLCPY_STRLCPY_01: strlcpy() returns strlen(src)",
              (int64_t) strlcpy(buf, "abcdef", 4U), 6);
    check_str("HLRQ_LIBC_STRLCPY_STRLCPY_01: strlcpy() cuts the copy",
              buf, "abc");
    (void) memset(buf, 'x', sizeof(buf));
    check_int("HLRQ_LIBC_STRLCPY_STRLCPY_02: strlcpy() with dstsize 0",
              (int64_t) strlcpy(buf, "abc", 0U), 3);
    check_true("HLRQ_LIBC_STRLCPY_STRLCPY_02: strlcpy() stores nothing",
               buf[0] == 'x');
    (void) strcpy(buf, "ab");
    check_int("HLRQ_LIBC_STRLCPY_STRLCAT_01: strlcat() returns the lengths",
              (int64_t) strlcat(buf, "cdef", 5U), 6);
    check_str("HLRQ_LIBC_STRLCPY_STRLCAT_01: strlcat() cuts the result",
              buf, "abcd");
    (void) memset(buf, 'x', sizeof(buf));
    check_int("HLRQ_LIBC_STRLCPY_STRLCAT_02: strlcat() without a null byte",
              (int64_t) strlcat(buf, "ab", 4U), 6);
    check_true("HLRQ_LIBC_STRLCPY_STRLCAT_02: strlcat() stores nothing",
               (buf[3] == 'x') && (buf[4] == 'x'));

    check_int("HLRQ_LIBC_STRLEN_STRLEN_01: strlen()",
              (int64_t) strlen("hello"), 5);
    check_int("HLRQ_LIBC_STRLEN_STRNLEN_01: strnlen() of a short string",
              (int64_t) strnlen("abc", 5U), 3);
    check_int("HLRQ_LIBC_STRLEN_STRNLEN_02: strnlen() without a null byte",
              (int64_t) strnlen(nonul, 4U), 4);

    check_int("HLRQ_LIBC_STRCASECMP_FOLD_CASE_01: uppercase letters fold",
              strcasecmp("HeLLo", "hello"), 0);
    check_int("HLRQ_LIBC_STRCASECMP_FOLD_CASE_02: bytes above 127 unsigned",
              strcasecmp("\xe9", "a"), 0xe9 - 0x61);
    check_int("HLRQ_LIBC_STRCASECMP_STRCASECMP_01: strcasecmp() equal",
              strcasecmp("ABC", "abc"), 0);
    check_int("HLRQ_LIBC_STRCASECMP_STRCASECMP_02: strcasecmp() differ",
              strcasecmp("abc", "ABD"), -1);
    check_int("HLRQ_LIBC_STRCASECMP_STRNCASECMP_01: strncasecmp() n bytes",
              strncasecmp("abcX", "ABCy", 3U), 0);
    check_int("HLRQ_LIBC_STRCASECMP_STRNCASECMP_01: strncasecmp() n 0",
              strncasecmp("a", "b", 0U), 0);
    check_int("HLRQ_LIBC_STRCASECMP_STRNCASECMP_02: strncasecmp() > 127",
              strncasecmp("\xe9", "A", 1U), 0xe9 - 0x61);

    check_true("HLRQ_LIBC_STRPBRK_STRPBRK_01: strpbrk() finds the first",
               strpbrk(s, "ow") == &s[4]);
    check_true("HLRQ_LIBC_STRPBRK_STRPBRK_02: strpbrk() of missing bytes",
               strpbrk(s, "xyz") == NULL);

    check_int("HLRQ_LIBC_STRSPN_STRCSPN_01: strcspn()",
              (int64_t) strcspn(s, " o"), 4);
    check_int("HLRQ_LIBC_STRSPN_STRCSPN_01: strcspn() of no match",
              (int64_t) strcspn("abc", "xyz"), 3);
    check_int("HLRQ_LIBC_STRSPN_STRSPN_01: strspn()",
              (int64_t) strspn(s, "hel"), 4);
    check_int("HLRQ_LIBC_STRSPN_STRSPN_01: strspn() of an empty set",
              (int64_t) strspn(s, ""), 0);

    check_true("HLRQ_LIBC_STRSTR_STRSTR_01: strstr() of an empty string",
               strstr(s, "") == s);
    check_true("HLRQ_LIBC_STRSTR_STRSTR_02: strstr() finds the first",
               strstr(s, "o") == &s[4]);
    check_true("HLRQ_LIBC_STRSTR_STRSTR_02: strstr() at the end",
               strstr(s, "rld") == &s[8]);
    check_true("HLRQ_LIBC_STRSTR_STRSTR_03: strstr() of a missing string",
               strstr(s, "worlds") == NULL);

    p = strtok_r(tok, ",", &state);
    check_true("HLRQ_LIBC_STRTOK_STRTOK_R_01: strtok_r() skips separators",
               p == &tok[2]);
    check_str("HLRQ_LIBC_STRTOK_STRTOK_R_02: strtok_r() ends the token",
              p, "ab");
    check_true("HLRQ_LIBC_STRTOK_STRTOK_R_02: strtok_r() keeps the next",
               state == &tok[5]);
    p = strtok_r(NULL, ",", &state);
    check_str("HLRQ_LIBC_STRTOK_STRTOK_R_01: strtok_r() goes on", p, "cd");
    check_true("HLRQ_LIBC_STRTOK_STRTOK_R_03: strtok_r() at the last token",
               state == NULL);
    check_true("HLRQ_LIBC_STRTOK_STRTOK_R_05: strtok_r() with nothing left",
               strtok_r(NULL, ",", &state) == NULL);
    check_true("HLRQ_LIBC_STRTOK_STRTOK_R_05: strtok_r() leaves state",
               state == NULL);
    state = tok;
    check_true("HLRQ_LIBC_STRTOK_STRTOK_R_04: strtok_r() of separators",
               strtok_r(seps, ",", &state) == NULL);
    check_true("HLRQ_LIBC_STRTOK_STRTOK_R_04: strtok_r() clears state",
               state == NULL);
    check_str("HLRQ_LIBC_STRTOK_STRTOK_01: strtok() first token",
              strtok(tok2, " "), "x");
    check_str("HLRQ_LIBC_STRTOK_STRTOK_01: strtok() next token",
              strtok(NULL, " "), "y");
    check_true("HLRQ_LIBC_STRTOK_STRTOK_01: strtok() with nothing left",
               strtok(NULL, " ") == NULL);
}

/* The number of calls of the comparison functions of the stdlib checks. */
static int32_t cmp_calls;

/*
 * MISRA C:2025 Rule 11.5 deviation: the comparison functions of qsort(),
 * qsort_r() and bsearch() take their arguments as pointers to void, which
 * point to the int elements of the arrays of the checks (and, for the third
 * argument of qsort_r(), to a counter).
 */

/* Orders two int values: less than 0, 0 or more than 0. */
static int cmp_int(const void *x, const void *y)
{
    const int a = *(const int *) x;
    const int b = *(const int *) y;
    int result = 0;

    cmp_calls++;
    if (a < b) {
        result = -1;
    } else if (a > b) {
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

/* cmp_int() for qsort_r(): z points to a counter of the calls. */
static int cmp_int_r(const void *x, const void *y, void *z)
{
    int32_t *calls = z;

    (*calls)++;
    return cmp_int(x, y);
}

/* Whether the n int values at a are in ascending order. */
static pok_bool_t ascending(const int *a, size_t n)
{
    size_t i = 1U;

    while ((i < n) && (a[i - 1U] <= a[i])) {
        i++;
    }
    return i >= n;
}

/*
 * MISRA C:2025 Rule 21.7, Rule 21.9, Rule 22.8 and Rule 22.9 deviation (this
 * function): it checks libc's atoi(), atol(), atoll(), bsearch() and qsort(),
 * so it calls them, and it checks how the strto*() functions set errno,
 * setting errno before a call and testing it after only where a check needs
 * it.
 */

/* The functions of <stdlib.h>, each check named after its HLR. */
static void test_stdlib(void)
{
    static const char *const sl = "  -0x1Fz";
    static const int sorted[5] = { 1, 3, 5, 7, 9 };
    int arr[8] = { 5, 1, 4, 1, 3, 9, 2, 6 };
    int one[1] = { 4 };
    int key = 7;
    int32_t calls = 0;
    uint64_t state = 1U;
    uint64_t want;
    char *end = NULL;
    const char *s;
    pok_bool_t in_range = TRUE;
    int saved_errno = errno;
    int first[3];
    int i;
    div_t d;
    ldiv_t ld;
    lldiv_t lld;

    check_int("HLRQ_LIBC_ABS_ABS_01: abs() of a positive value", abs(5), 5);
    check_int("HLRQ_LIBC_ABS_ABS_01: abs() of 0", abs(0), 0);
    check_int("HLRQ_LIBC_ABS_ABS_02: abs() of a negative value", abs(-5), 5);
    check_int("HLRQ_LIBC_ABS_ABS_03: abs() of INT_MIN", abs(INT_MIN),
              INT_MIN);
    check_int("HLRQ_LIBC_ABS_LABS_02: labs() of a negative value",
              labs(-5000000000L), 5000000000L);
    check_int("HLRQ_LIBC_ABS_LABS_03: labs() of LONG_MIN", labs(LONG_MIN),
              LONG_MIN);
    check_int("HLRQ_LIBC_ABS_LLABS_01: llabs() of a positive value",
              llabs(7LL), 7);
    check_int("HLRQ_LIBC_ABS_LLABS_03: llabs() of LLONG_MIN",
              llabs(LLONG_MIN), LLONG_MIN);

    d = div(7, 2);
    check_true("HLRQ_LIBC_DIV_DIV_01: div(7, 2)",
               (d.quot == 3) && (d.rem == 1));
    d = div(-7, 2);
    check_true("HLRQ_LIBC_DIV_DIV_01: div() truncates toward zero",
               (d.quot == -3) && (d.rem == -1));
    d = div(7, 0);
    check_true("HLRQ_LIBC_DIV_DIV_02: div() by 0",
               (d.quot == 0) && (d.rem == 7));
    d = div(INT_MIN, -1);
    check_true("HLRQ_LIBC_DIV_DIV_03: div(INT_MIN, -1)",
               (d.quot == INT_MIN) && (d.rem == 0));
    ld = ldiv(-7000000000L, 3L);
    check_true("HLRQ_LIBC_DIV_LDIV_01: ldiv()",
               (ld.quot == -2333333333L) && (ld.rem == -1L));
    ld = ldiv(LONG_MIN, -1L);
    check_true("HLRQ_LIBC_DIV_LDIV_03: ldiv(LONG_MIN, -1)",
               (ld.quot == LONG_MIN) && (ld.rem == 0L));
    lld = lldiv(9LL, 0LL);
    check_true("HLRQ_LIBC_DIV_LLDIV_02: lldiv() by 0",
               (lld.quot == 0LL) && (lld.rem == 9LL));

    check_int("HLRQ_LIBC_ATOI_ATOI_01: atoi()", atoi("  -42x"), -42);
    check_int("HLRQ_LIBC_ATOI_ATOI_02: atoi() above INT_MAX",
              atoi("99999999999"), INT_MAX);
    check_int("HLRQ_LIBC_ATOI_ATOI_03: atoi() below INT_MIN",
              atoi("-99999999999"), INT_MIN);
    check_int("HLRQ_LIBC_ATOI_ATOI_04: atoi() of no integer", atoi("x1"), 0);
    errno = EDOM;
    (void) atoi("99999999999999999999");
    check_int("HLRQ_LIBC_ATOI_ATOI_05: atoi() leaves errno", errno, EDOM);
    check_int("HLRQ_LIBC_ATOI_ATOL_01: atol()", atol(" +123"), 123);
    check_int("HLRQ_LIBC_ATOI_ATOL_02: atol() above LONG_MAX",
              atol("99999999999999999999"), LONG_MAX);
    check_int("HLRQ_LIBC_ATOI_ATOL_03: atol() below LONG_MIN",
              atol("-99999999999999999999"), LONG_MIN);
    check_int("HLRQ_LIBC_ATOI_ATOL_04: atol() of no integer", atol(""), 0);
    check_int("HLRQ_LIBC_ATOI_ATOL_05: atol() leaves errno", errno, EDOM);
    check_int("HLRQ_LIBC_ATOI_ATOLL_01: atoll()",
              atoll("-9223372036854775808"), LLONG_MIN);
    check_int("HLRQ_LIBC_ATOI_ATOLL_05: atoll() leaves errno", errno, EDOM);

    errno = 0;
    check_int("HLRQ_LIBC_STRTOL_STRTOL_01: strtol() base 0, hexadecimal",
              strtol(sl, &end, 0), -31);
    check_true("HLRQ_LIBC_STRTOL_STRTOL_01: strtol() end of the integer",
               end == &sl[7]);
    check_int("HLRQ_LIBC_STRTOL_STRTOL_01: strtol() leaves errno", errno, 0);
    s = "0755";
    check_int("HLRQ_LIBC_STRTOL_PARSE_INTEGER_02: base 0, octal",
              strtol(s, &end, 0), 493);
    check_true("HLRQ_LIBC_STRTOL_PARSE_INTEGER_02: end of an octal",
               end == &s[4]);
    s = "0xg";
    check_int("HLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_02: 0x without a digit",
              strtol(s, &end, 0), 0);
    check_true("HLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_02: ends before the x",
               end == &s[1]);
    check_int("HLRQ_LIBC_STRTOL_HAS_HEX_PREFIX_01: base 16 with 0x",
              strtol("0X10", NULL, 16), 16);
    check_int("HLRQ_LIBC_STRTOL_DIGIT_VALUE_02: letters in base 36",
              strtol("zZ", NULL, 36), 1295);
    s = "1012";
    check_int("HLRQ_LIBC_STRTOL_DIGIT_VALUE_01: digits in base 2",
              strtol(s, &end, 2), 5);
    check_true("HLRQ_LIBC_STRTOL_DIGIT_VALUE_01: ends at a digit too big",
               end == &s[3]);
    check_int("HLRQ_LIBC_STRTOL_STRTOL_01: strtol() of LONG_MIN",
              strtol("-9223372036854775808", NULL, 10), LONG_MIN);
    check_int("HLRQ_LIBC_STRTOL_STRTOL_01: no ERANGE for LONG_MIN", errno,
              0);
    s = "9223372036854775808!";
    check_int("HLRQ_LIBC_STRTOL_STRTOL_02: strtol() above LONG_MAX",
              strtol(s, &end, 10), LONG_MAX);
    check_int("HLRQ_LIBC_STRTOL_STRTOL_02: strtol() sets ERANGE", errno,
              ERANGE);
    check_true("HLRQ_LIBC_STRTOL_STRTOL_02: strtol() ends after the digits",
               end == &s[19]);
    errno = 0;
    check_int("HLRQ_LIBC_STRTOL_STRTOL_03: strtol() below LONG_MIN",
              strtol("-99999999999999999999999", NULL, 10), LONG_MIN);
    check_int("HLRQ_LIBC_STRTOL_STRTOL_03: strtol() sets ERANGE", errno,
              ERANGE);
    errno = 0;
    s = "  +";
    check_int("HLRQ_LIBC_STRTOL_STRTOL_04: strtol() of no integer",
              strtol(s, &end, 10), 0);
    check_true("HLRQ_LIBC_STRTOL_STRTOL_04: strtol() ends at nptr",
               end == s);
    check_int("HLRQ_LIBC_STRTOL_STRTOL_04: strtol() leaves errno", errno, 0);
    s = "10";
    check_int("HLRQ_LIBC_STRTOL_STRTOL_05: strtol() of base 1",
              strtol(s, &end, 1), 0);
    check_int("HLRQ_LIBC_STRTOL_STRTOL_05: strtol() sets EINVAL", errno,
              EINVAL);
    check_true("HLRQ_LIBC_STRTOL_STRTOL_05: strtol() ends at nptr",
               end == s);
    errno = 0;
    check_int("HLRQ_LIBC_STRTOL_PARSE_INTEGER_01: base 37",
              strtol("10", NULL, 37), 0);
    check_int("HLRQ_LIBC_STRTOL_PARSE_INTEGER_01: base 37 sets EINVAL",
              errno, EINVAL);
    errno = 0;
    check_int("HLRQ_LIBC_STRTOL_STRTOLL_01: strtoll()",
              strtoll(" 077", NULL, 0), 63);
    check_int("HLRQ_LIBC_STRTOL_STRTOLL_02: strtoll() above LLONG_MAX",
              strtoll("0x8000000000000000", NULL, 0), LLONG_MAX);
    check_int("HLRQ_LIBC_STRTOL_STRTOLL_02: strtoll() sets ERANGE", errno,
              ERANGE);

    errno = 0;
    check_true("HLRQ_LIBC_STRTOL_STRTOUL_01: strtoul() of ULONG_MAX",
               strtoul("18446744073709551615", NULL, 10) == ULONG_MAX);
    check_int("HLRQ_LIBC_STRTOL_STRTOUL_01: strtoul() leaves errno", errno,
              0);
    check_true("HLRQ_LIBC_STRTOL_STRTOUL_02: strtoul() of -1",
               strtoul("-1", NULL, 10) == ULONG_MAX);
    check_true("HLRQ_LIBC_STRTOL_STRTOUL_02: strtoul() of -0",
               strtoul("-0", NULL, 10) == 0UL);
    check_true("HLRQ_LIBC_STRTOL_STRTOUL_03: strtoul() above ULONG_MAX",
               strtoul("18446744073709551616", NULL, 10) == ULONG_MAX);
    check_int("HLRQ_LIBC_STRTOL_STRTOUL_03: strtoul() sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOL_TO_UNSIGNED_03: -ULONG_MAX - 1",
               strtoul("-18446744073709551616", NULL, 10) == ULONG_MAX);
    check_int("HLRQ_LIBC_STRTOL_TO_UNSIGNED_03: sets ERANGE", errno, ERANGE);
    errno = 0;
    s = "z";
    check_true("HLRQ_LIBC_STRTOL_STRTOUL_04: strtoul() of no integer",
               strtoul(s, &end, 10) == 0UL);
    check_true("HLRQ_LIBC_STRTOL_STRTOUL_04: strtoul() ends at str",
               end == s);
    check_true("HLRQ_LIBC_STRTOL_STRTOUL_05: strtoul() of base -1",
               strtoul("1", NULL, -1) == 0UL);
    check_int("HLRQ_LIBC_STRTOL_STRTOUL_05: strtoul() sets EINVAL", errno,
              EINVAL);
    check_true("HLRQ_LIBC_STRTOL_STRTOULL_01: strtoull() base 16",
               strtoull("ffFFffFFffFFffFF", NULL, 16) == ULLONG_MAX);

    cmp_calls = 0;
    check_true("HLRQ_LIBC_BSEARCH_BSEARCH_01: bsearch() finds the key",
               bsearch(&key, sorted, 5U, sizeof(int), cmp_int) ==
               &sorted[3]);
    key = 4;
    check_true("HLRQ_LIBC_BSEARCH_BSEARCH_02: bsearch() of a missing key",
               bsearch(&key, sorted, 5U, sizeof(int), cmp_int) == NULL);
    cmp_calls = 0;
    check_true("HLRQ_LIBC_BSEARCH_BSEARCH_02: bsearch() with nel 0",
               bsearch(&key, sorted, 0U, sizeof(int), cmp_int) == NULL);
    check_int("HLRQ_LIBC_BSEARCH_BSEARCH_03: no call with nel 0",
              cmp_calls, 0);

    qsort(arr, 8U, sizeof(int), cmp_int);
    check_true("HLRQ_LIBC_QSORT_QSORT_01: qsort() sorts",
               ascending(arr, 8U) && (arr[0] == 1) && (arr[7] == 9));
    cmp_calls = 0;
    qsort(one, 1U, sizeof(int), cmp_int);
    check_true("HLRQ_LIBC_QSORT_QSORT_02: qsort() of 1 element",
               (one[0] == 4) && (cmp_calls == 0));
    qsort(one, 0U, sizeof(int), cmp_int);
    check_int("HLRQ_LIBC_QSORT_QSORT_02: no call with nel 0", cmp_calls, 0);
    arr[0] = 8;
    arr[7] = 0;
    qsort_r(arr, 8U, sizeof(int), cmp_int_r, &calls);
    check_true("HLRQ_LIBC_QSORT_QSORT_R_01: qsort_r() sorts",
               ascending(arr, 8U) && (arr[0] == 0) && (arr[7] == 8));
    check_true("HLRQ_LIBC_QSORT_QSORT_R_01: qsort_r() passes arg",
               calls > 0);
    calls = 0;
    qsort_r(arr, 0U, sizeof(int), cmp_int_r, &calls);
    check_int("HLRQ_LIBC_QSORT_QSORT_R_02: no call with nel 0", calls, 0);

    for (i = 0; i < 3; i++) {
        first[i] = rand();
    }
    for (i = 0; i < 3; i++) {
        state = (state * 1103515245U) + 12345U;
        want = (state / 65536U) % 32768U;
        check_int("HLRQ_LIBC_RAND_RAND_02: the sequence of the seed 1",
                  first[i], (int64_t) want);
    }
    srand(1U);
    check_int("HLRQ_LIBC_RAND_SRAND_01: srand(1) repeats the sequence",
              rand(), first[0]);
    srand(42U);
    first[0] = rand();
    first[1] = rand();
    srand(42U);
    check_true("HLRQ_LIBC_RAND_SRAND_01: the same seed, the same sequence",
               (rand() == first[0]) && (rand() == first[1]));
    for (i = 0; i < 1000; i++) {
        int r = rand();

        if ((r < 0) || (r > RAND_MAX)) {
            in_range = FALSE;
        }
    }
    check_true("HLRQ_LIBC_RAND_RAND_01: rand() from 0 to RAND_MAX",
               in_range);
    /* The process ERRNO checks the errno of the main process. */
    errno = saved_errno;
}

/*
 * rand_r(): the numbers and the states against the generator computed here,
 * the numbers of rand() after srand() with the same value, two sequences and
 * that of rand() that don't disturb each other, and the range of the numbers,
 * from the largest state on.
 */
static void test_rand_r(void)
{
    static const unsigned int starts[] = { 1U, 0U, 42U, UINT_MAX };
    pok_bool_t numbers = TRUE;
    pok_bool_t states = TRUE;
    pok_bool_t as_rand = TRUE;
    pok_bool_t in_range = TRUE;
    pok_bool_t apart = TRUE;
    unsigned int a = 5U;
    unsigned int b = 5U;
    unsigned int c = 6U;
    size_t i;
    int j;

    for (i = 0U; i < (sizeof(starts) / sizeof(starts[0])); i++) {
        uint32_t want = starts[i];
        unsigned int seed = starts[i];

        srand(starts[i]);
        for (j = 0; j < 1000; j++) {
            int r = rand_r(&seed);
            uint32_t number;

            want = (want * 1103515245U) + 12345U;
            number = (want >> 16) & 0x7fffU;
            if (r != (int) number) {
                numbers = FALSE;
            }
            if (seed != want) {
                states = FALSE;
            }
            if (r != rand()) {
                as_rand = FALSE;
            }
            if ((r < 0) || (r > RAND_MAX)) {
                in_range = FALSE;
            }
        }
    }
    check_true("HLRQ_LIBC_RAND_R_RAND_R_01: the numbers of rand_r()",
               numbers);
    check_true("HLRQ_LIBC_RAND_R_RAND_R_01: rand_r() stores the state",
               states);
    check_true("HLRQ_LIBC_RAND_R_RAND_R_01: rand_r() from 0 to RAND_MAX",
               in_range);
    check_true("HLRQ_LIBC_RAND_R_RAND_R_02: the numbers of rand()", as_rand);

    /* b goes on alone, a with the calls for c and of rand() in between. */
    for (j = 0; j < 100; j++) {
        int r = rand_r(&a);

        (void) rand_r(&c);
        (void) rand();
        if (r != rand_r(&b)) {
            apart = FALSE;
        }
    }
    check_true("HLRQ_LIBC_RAND_R_RAND_R_01: a state for each sequence",
               apart && (a == b) && (a != c));
}

/*
 * MISRA C:2025 Rule 11.4 and Rule 11.5 deviation: the check reads the
 * address of the memory, through a pointer to char.
 */

/* Whether p is aligned to a multiple of align. */
static pok_bool_t aligned_to(const void *p, uintptr_t align)
{
    const char *bytes = p;

    return ((uintptr_t) bytes % align) == 0U;
}

/*
 * MISRA C:2025 Rule 21.3 deviation (this function): it checks libc's
 * malloc(), calloc(), realloc(), reallocarray(), aligned_alloc() and free().
 */

/* The allocation of memory, each check named after its HLR. */
static void test_malloc(void)
{
    static char *blocks[128];
    int saved_errno = errno;
    char *p;
    char *q;
    char *big;
    size_t count = 0U;
    size_t again = 0U;
    size_t i;
    pok_bool_t ok = TRUE;

    p = malloc(100U);
    check_true("HLRQ_LIBC_MALLOC_MALLOC_01: malloc() gives memory",
               p != NULL);
    check_true("HLRQ_LIBC_MALLOC_MALLOC_01: aligned to 16",
               aligned_to(p, 16U));
    for (i = 0U; i < 100U; i++) {
        p[i] = (char) i;
    }
    q = malloc(0U);
    check_true("HLRQ_LIBC_MALLOC_MALLOC_02: malloc(0) gives a block",
               (q != NULL) && (q != p));
    free(q);
    free(p);
    free(NULL);

    errno = 0;
    while ((count < 128U) && ok) {
        blocks[count] = malloc(1000U);
        if (blocks[count] == NULL) {
            ok = FALSE;
        } else {
            count++;
        }
    }
    check_true("HLRQ_LIBC_MALLOC_MALLOC_03: the heap runs out", !ok);
    check_int("HLRQ_LIBC_MALLOC_MALLOC_03: malloc() sets ENOMEM", errno,
              ENOMEM);
    for (i = 0U; i < count; i++) {
        free(blocks[i]);
    }
    ok = TRUE;
    while ((again < 128U) && ok) {
        blocks[again] = malloc(1000U);
        if (blocks[again] == NULL) {
            ok = FALSE;
        } else {
            again++;
        }
    }
    check_int("HLRQ_LIBC_MALLOC_FREE_01: free() gives the memory back",
              (int64_t) again, (int64_t) count);
    for (i = 0U; i < again; i++) {
        free(blocks[(again - 1U) - i]);
    }
    big = malloc(count * 1000U);
    check_true("HLRQ_LIBC_MALLOC_RELEASE_01: free blocks are merged",
               big != NULL);
    free(big);

    errno = 0;
    check_true("HLRQ_LIBC_MALLOC_MALLOC_03: malloc() of a too large size",
               malloc((size_t) 1U << 31) == NULL);
    check_int("HLRQ_LIBC_MALLOC_MALLOC_03: too large sets ENOMEM", errno,
              ENOMEM);

    p = calloc(10U, 30U);
    for (i = 0U; (p != NULL) && (i < 300U); i++) {
        if (p[i] != '\0') {
            p = NULL;
        }
    }
    check_true("HLRQ_LIBC_MALLOC_CALLOC_01: calloc() gives zeros", p != NULL);
    free(p);
    errno = 0;
    check_true("HLRQ_LIBC_MALLOC_CALLOC_03: calloc() overflow",
               calloc(SIZE_MAX / 2U, 3U) == NULL);
    check_int("HLRQ_LIBC_MALLOC_CALLOC_03: calloc() sets ENOMEM", errno,
              ENOMEM);

    p = realloc(NULL, 50U);
    check_true("HLRQ_LIBC_MALLOC_REALLOC_01: realloc(NULL) is malloc()",
               p != NULL);
    (void) strcpy(p, "abcdefghij");
    p = realloc(p, 4000U);
    check_true("HLRQ_LIBC_MALLOC_REALLOC_02: realloc() keeps the content",
               (p != NULL) && same(p, "abcdefghij"));
    q = realloc(p, 20U);
    check_true("HLRQ_LIBC_MALLOC_REALLOC_02: realloc() shrinks in place",
               (q == p) && same(q, "abcdefghij"));
    errno = 0;
    p = realloc(q, (size_t) 1U << 31);
    check_true("HLRQ_LIBC_MALLOC_REALLOC_04: realloc() too large",
               (p == NULL) && same(q, "abcdefghij"));
    check_int("HLRQ_LIBC_MALLOC_REALLOC_04: realloc() sets ENOMEM", errno,
              ENOMEM);
    errno = 0;
    p = reallocarray(q, SIZE_MAX / 2U, 3U);
    check_true("HLRQ_LIBC_MALLOC_REALLOCARRAY_02: reallocarray() overflow",
               (p == NULL) && same(q, "abcdefghij"));
    check_int("HLRQ_LIBC_MALLOC_REALLOCARRAY_02: sets ENOMEM", errno, ENOMEM);
    p = reallocarray(q, 10U, 100U);
    check_true("HLRQ_LIBC_MALLOC_REALLOCARRAY_01: reallocarray() resizes",
               (p != NULL) && same(p, "abcdefghij"));
    q = realloc(p, 0U);
    check_true("HLRQ_LIBC_MALLOC_REALLOC_03: realloc(p, 0) gives a block",
               q != NULL);
    free(q);

    p = aligned_alloc(256U, 100U);
    check_true("HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01: aligned to 256",
               (p != NULL) && aligned_to(p, 256U));
    q = aligned_alloc(8U, 10U);
    check_true("HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_01: small alignment",
               (q != NULL) && aligned_to(q, 16U));
    free(p);
    free(q);
    errno = 0;
    check_true("HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02: alignment 24",
               aligned_alloc(24U, 10U) == NULL);
    check_int("HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02: sets EINVAL", errno,
              EINVAL);
    errno = 0;
    check_true("HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02: alignment 0",
               aligned_alloc(0U, 10U) == NULL);
    check_int("HLRQ_LIBC_MALLOC_ALIGNED_ALLOC_02: alignment 0 EINVAL", errno,
              EINVAL);

    p = strdup("copy me");
    check_true("HLRQ_LIBC_STRDUP_STRDUP_01: strdup()",
               (p != NULL) && same(p, "copy me"));
    free(p);
    p = strndup("copy me", 4U);
    check_true("HLRQ_LIBC_STRDUP_STRNDUP_01: strndup() cuts the copy",
               (p != NULL) && same(p, "copy"));
    free(p);
    p = strndup("ab", 9U);
    check_true("HLRQ_LIBC_STRDUP_STRNDUP_01: strndup() of a short string",
               (p != NULL) && same(p, "ab"));
    free(p);

    /* The process ERRNO checks the errno of the main process. */
    errno = saved_errno;
}

/*
 * MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this function): it checks
 * how strtoimax() and strtoumax() set errno, setting errno before a call and
 * testing it after only where a check needs it.
 */

/* The functions and the macros of <inttypes.h>, named after their HLRs. */
static void test_inttypes(void)
{
    int saved_errno = errno;
    char buf[64];
    char *end = NULL;
    const char *s = " -0x7fffffffffffffff!";
    imaxdiv_t d;

    check_true("HLRQ_LIBC_ABS_IMAXABS_02: imaxabs() of a negative value",
               imaxabs(-7) == 7);
    check_true("HLRQ_LIBC_ABS_IMAXABS_03: imaxabs() of INTMAX_MIN",
               imaxabs(INTMAX_MIN) == INTMAX_MIN);
    d = imaxdiv(-7, 2);
    check_true("HLRQ_LIBC_DIV_IMAXDIV_01: imaxdiv(-7, 2)",
               (d.quot == -3) && (d.rem == -1));
    d = imaxdiv(5, 0);
    check_true("HLRQ_LIBC_DIV_IMAXDIV_02: imaxdiv() by 0",
               (d.quot == 0) && (d.rem == 5));
    d = imaxdiv(INTMAX_MIN, -1);
    check_true("HLRQ_LIBC_DIV_IMAXDIV_03: imaxdiv(INTMAX_MIN, -1)",
               (d.quot == INTMAX_MIN) && (d.rem == 0));

    errno = 0;
    check_true("HLRQ_LIBC_STRTOL_STRTOIMAX_01: strtoimax()",
               strtoimax(s, &end, 0) == -INTMAX_MAX);
    check_true("HLRQ_LIBC_STRTOL_STRTOIMAX_01: strtoimax() end",
               end == &s[20]);
    check_true("HLRQ_LIBC_STRTOL_STRTOIMAX_02: strtoimax() above",
               strtoimax("9223372036854775808", NULL, 10) == INTMAX_MAX);
    check_int("HLRQ_LIBC_STRTOL_STRTOIMAX_02: strtoimax() sets ERANGE",
              errno, ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOL_STRTOUMAX_02: strtoumax() of -1",
               strtoumax("-1", NULL, 10) == UINTMAX_MAX);
    check_true("HLRQ_LIBC_STRTOL_STRTOUMAX_03: strtoumax() above",
               strtoumax("0x10000000000000000", NULL, 16) == UINTMAX_MAX);
    check_int("HLRQ_LIBC_STRTOL_STRTOUMAX_03: strtoumax() sets ERANGE",
              errno, ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOL_STRTOUMAX_05: strtoumax() of base 40",
               strtoumax("1", NULL, 40) == 0U);
    check_int("HLRQ_LIBC_STRTOL_STRTOUMAX_05: strtoumax() sets EINVAL",
              errno, EINVAL);

    check_true("<inttypes.h>: PRId8, PRIu16, PRIx32, PRId64, PRIXMAX",
               same(PRId8, "d") && same(PRIu16, "u") && same(PRIx32, "x") &&
               same(PRId64, "ld") && same(PRIXMAX, "lX"));
    check_true("<inttypes.h>: SCNd8, SCNu16, SCNx32, SCNi64, SCNoPTR",
               same(SCNd8, "hhd") && same(SCNu16, "hu") && same(SCNx32, "x")
               && same(SCNi64, "li") && same(SCNoPTR, "lo"));
    (void) snprintf(buf, sizeof(buf), "%" PRId8 " %" PRIi16 " %" PRIu32
                    " %" PRIx64, (int8_t) -8, (int16_t) -16,
                    (uint32_t) 32U, (uint64_t) 0xabcdef0123ULL);
    check_str("<inttypes.h>: snprintf() with the exact-width macros", buf,
              "-8 -16 32 abcdef0123");
    (void) snprintf(buf, sizeof(buf), "%" PRIdLEAST8 " %" PRIuLEAST64
                    " %" PRIdFAST16 " %" PRIxFAST32 " %" PRIuFAST64,
                    (int_least8_t) -1, (uint_least64_t) 64U,
                    (int_fast16_t) -2, (uint_fast32_t) 255U,
                    (uint_fast64_t) 7U);
    check_str("<inttypes.h>: snprintf() with the least and fast macros", buf,
              "-1 64 -2 ff 7");
    (void) snprintf(buf, sizeof(buf), "%" PRIdMAX " %" PRIuMAX " %" PRIxPTR,
                    INTMAX_MIN, UINTMAX_MAX, (uintptr_t) 0x1000U);
    check_str("<inttypes.h>: snprintf() with the max and pointer macros", buf,
              "-9223372036854775808 18446744073709551615 1000");

    /* The process ERRNO checks the errno of the main process. */
    errno = saved_errno;
}

/*
 * MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this function): it checks
 * how strtod(), strtof() and strtold() set errno, setting errno before a
 * call and testing it after only where a check needs it.
 */

/* The checks of strtold() whose result depends on the long double format. */
static void test_strtold(void)
{
    static void *blocks[32];
    static const char *half = "1.000000000000000000054210108624275221700"
                              "3726400434970855712890625";
    static const char *above = "1.000000000000000000054210108624275221700"
                               "37264004349708557128906250000001";
    const char *s = "1.5";
    char *end = NULL;
    size_t count = 0U;
    size_t i;
    pok_bool_t ok = TRUE;

    /* 1 + 2^-64: a tie for x86_64 (to 1), exact on arm64. */
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_01: strtold() of a tie",
               strtold(half, NULL) == 0x1.0000000000000001p0L);
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_01: strtold() above a tie",
               strtold(above, NULL) ==
               0x1.00000000000000010000000000000000000001p0L);
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_01: strtold(\"0.1\")",
               strtold("0.1", NULL) == 0.1L);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_02: strtold() overflows",
               strtold("-1e4933", NULL) < -0x1p16383L);
    check_int("HLRQ_LIBC_STRTOD_STRTOLD_02: strtold() sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_03: strtold() underflows",
               strtold("1e-5000", NULL) == 0.0L);
    check_int("HLRQ_LIBC_STRTOD_STRTOLD_03: strtold() sets ERANGE", errno,
              ERANGE);

    errno = 0;
    while ((count < 32U) && ok) {
        blocks[count] = malloc(4000U);
        if (blocks[count] == NULL) {
            ok = FALSE;
        } else {
            count++;
        }
    }
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_07: strtold() without memory",
               strtold(s, &end) == 0.0L);
    check_int("HLRQ_LIBC_STRTOD_STRTOLD_07: strtold() sets ENOMEM", errno,
              ENOMEM);
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_07: strtold() end", end == s);
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_01: strtold() of hex without memory",
               strtold("0x1.8p0", NULL) == 1.5L);
    for (i = 0U; i < count; i++) {
        free(blocks[i]);
    }
}

/* strtod(), strtof(), strtold() and atof(), named after their HLRs. */
static void test_strtod(void)
{
    int saved_errno = errno;
    const char *s = "  -12.5e-1x";
    const char *t = "-InFiNiTyy";
    const char *u = "nan(n_1)z";
    const char *v = " +.e1";
    char *end = NULL;
    double d;

    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod()",
               strtod(s, &end) == -1.25);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() end", end == &s[10]);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod(\"0.1\")",
               strtod("0.1", NULL) == 0x1.999999999999ap-4);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() of a tie",
               strtod("9007199254740993", NULL) == 0x1p53);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() above a tie",
               strtod("9007199254740993.00000000000000000001", NULL) ==
               0x1.0000000000001p53);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() of hexadecimal",
               strtod("0X1.8P1", NULL) == 3.0);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() of an exact subnormal",
               strtod("0x1p-1074", NULL) == 0x1p-1074);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod(\"0x\") end",
               (strtod("0x", &end) == 0.0) && (end[0] == 'x'));
    check_int("HLRQ_LIBC_STRTOD_STRTOD_01: errno unchanged", errno, 0);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_02: strtod() overflows",
               strtod("1e309", NULL) > 0x1.fffffffffffffp1023);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_02: strtod() sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_02: strtod() rounds up to overflow",
               strtod("-0x1.fffffffffffff8p1023", NULL) <
               -0x1.fffffffffffffp1023);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_02: strtod() of hex sets ERANGE",
              errno, ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: strtod() underflows",
               strtod("4.9406564584124654e-324", NULL) == 0x1p-1074);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_03: strtod() sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: strtod() of a hard case",
               strtod("2.2250738585072011e-308", NULL) ==
               0x0.fffffffffffffp-1022);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_03: hard case sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: strtod() underflows to 0",
               strtod("1e-400", NULL) == 0.0);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_03: strtod() to 0 sets ERANGE",
              errno, ERANGE);
    errno = 0;
    d = strtod(t, &end);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_04: strtod() of -INFINITY",
               (d < -0x1.fffffffffffffp1023) && (end == &t[9]));
    check_true("HLRQ_LIBC_STRTOD_STRTOD_04: strtod(\"infinit\") end",
               (strtod("infinit", &end) > 0x1.fffffffffffffp1023) &&
               (end[0] == 'i'));
    d = strtod(u, &end);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_05: strtod() of a NaN",
               (d != d) && (end == &u[8]));
    d = strtod(v, &end);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_06: strtod() of no number",
               (d == 0.0) && (end == v));
    check_int("HLRQ_LIBC_STRTOD_STRTOD_06: errno unchanged", errno, 0);

    check_true("HLRQ_LIBC_STRTOD_STRTOF_01: strtof() of a tie",
               strtof("1.000000059604644775390625", NULL) == 1.0f);
    check_true("HLRQ_LIBC_STRTOD_STRTOF_01: strtof() above a tie",
               strtof("1.0000000596046447753906250001", NULL) ==
               0x1.000002p0f);
    check_true("HLRQ_LIBC_STRTOD_STRTOF_02: strtof() overflows",
               strtof("3.4028236e38", NULL) > 0x1.fffffep127f);
    check_int("HLRQ_LIBC_STRTOD_STRTOF_02: strtof() sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOF_03: strtof() underflows",
               strtof("1e-46", NULL) == 0.0f);
    check_int("HLRQ_LIBC_STRTOD_STRTOF_03: strtof() sets ERANGE", errno,
              ERANGE);
    check_true("HLRQ_LIBC_STRTOD_STRTOF_05: strtof() of a NaN",
               strtof("-NAN", NULL) != strtof("-NAN", NULL));

    test_strtold();

    errno = 0;
    check_true("HLRQ_LIBC_ATOI_ATOF_01: atof()",
               atof(" 2.5e1x") == 25.0);
    check_true("HLRQ_LIBC_ATOI_ATOF_02: atof() of no number",
               atof("e1") == 0.0);
    check_true("HLRQ_LIBC_ATOI_ATOF_01: atof() overflows",
               atof("1e400") > 0x1.fffffffffffffp1023);
    check_int("HLRQ_LIBC_ATOI_ATOF_03: atof() leaves errno", errno, 0);

    /* The process ERRNO checks the errno of the main process. */
    errno = saved_errno;
}

/*
 * MISRA C:2025 Rule 17.1 deviation: check_fmt() and check_fmt_error() pass
 * their arguments to vsnprintf(), as a list, to check the conversions.
 */
static void check_fmt(const char *name, const char *want, int want_ret,
                      const char *format, ...)
{
    char buf[512];
    va_list ap;
    int ret;

    va_start(ap, format);
    ret = vsnprintf(buf, sizeof(buf), format, ap);
    va_end(ap);
    if ((ret == want_ret) && same(buf, want)) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got \"%s\" %d, want \"%s\" %d)\n",
                      name, buf, ret, want, want_ret);
        fails++;
    }
}

/*
 * MISRA C:2025 Rule 22.8 and Rule 22.9 deviation: errno is set to 0 before
 * the conversion and tested after it, to check the error that it stores.
 */
static void check_fmt_error(const char *name, int want_errno,
                            const char *format, ...)
{
    char buf[64];
    va_list ap;
    int ret;

    errno = 0;
    va_start(ap, format);
    ret = vsnprintf(buf, sizeof(buf), format, ap);
    va_end(ap);
    if ((ret == -1) && (errno == want_errno)) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %d, errno %d)\n", name, ret,
                      errno);
        fails++;
    }
}

/* The integer, character, string, pointer and count conversions. */
static void test_printf_integers(void)
{
    int n_int = 0;
    signed char n_hh = 0;
    short n_h = 0;
    long n_l = 0;
    long long n_ll = 0;
    intmax_t n_j = 0;
    ptrdiff_t n_t = 0;
    char buf[16];

    check_fmt("HLRQ_LIBC_FORMAT_PUT_SIGNED_01: %d and %i",
              "0|-1|2147483647|-2147483648", 27, "%d|%i|%d|%d", 0, -1,
              2147483647, (int) INT32_MIN);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_SIGNED_01: hh, h, l, ll, j, z, t",
              "44|4464|-9223372036854775808|-1|-2|-3|-4", 40,
              "%hhd|%hd|%ld|%lld|%jd|%zd|%td", 300, 70000, LONG_MIN, -1LL,
              (intmax_t) -2, (ptrdiff_t) -3, (ptrdiff_t) -4);
    check_fmt("HLRQ_LIBC_FORMAT___LIBC_FORMAT_SIGN_01: flags + and space",
              "+5| 5|+5|-5", 11, "%+d|% d|%+ d|% d", 5, 5, 5, -5);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01: %u %o %x %X",
              "4000000000|777|beef|CAFE", 24, "%u|%o|%x|%X", 4000000000U,
              0777U, 0xbeefU, 0xcafeU);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01: hh, h, l, ll, j, z, t",
              "ff|ffff|18446744073709551615|1|2|3|4", 36,
              "%hhx|%hx|%lu|%llu|%ju|%zu|%tu", 0xfffU, 0xfffffU, ULONG_MAX,
              1ULL, (uintmax_t) 2U, (size_t) 3U, (size_t) 4U);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_UNSIGNED_01: the flag # of x and X",
              "0xff|0XFF|0", 11, "%#x|%#X|%#x", 255U, 255U, 0U);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_INTEGER_01: precision and zeros",
              "00042|   -00042|", 16, "%.5d|%9.5d|%.0d", 42, -42, 0);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_INTEGER_02: the flag # of o",
              "010|0|012|00012", 15, "%#o|%#.0o|%#o|%#.5o", 8U, 0U, 10U,
              10U);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_INTEGER_03: the padding",
              "[   42][42   ][00042][-0042][  042][0x00ff]", 43,
              "[%5d][%-5d][%05d][%05d][%05.3d][%#06x]", 42, 42, 42, -42, 42,
              255U);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_CHAR_02: %c", "[a][  b][c  ]", 13,
              "[%c][%3c][%-3c]", 'a', 'b', 'c');
    /* The argument of %lc, a wint_t, is an unsigned int on both targets. */
    check_fmt("HLRQ_LIBC_FORMAT_PUT_CHAR_02: %lc in the C locale",
              "A\xc8", 2, "%lc%lc", 0x41U, 200U);
    check_fmt_error("HLRQ_LIBC_FORMAT_PUT_CHAR_01: %lc of 256 sets EILSEQ",
                    EILSEQ, "%lc", 256U);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_STRING_01: %s and its precision",
              "[abc][   abc][abc   ][ab][]", 27, "[%s][%6s][%-6s][%.2s][%.0s]",
              "abc", "abc", "abc", "abc", "abc");
    check_fmt("HLRQ_LIBC_FORMAT_PUT_STRING_02: %s of NULL", "(null)", 6, "%s",
              (const char *) NULL);
    check_fmt("HLRQ_LIBC_FORMAT_PUT_WIDE_01: %ls", "[wide][   ab][ab]", 17,
              "[%ls][%5ls][%.2ls]", L"wide", L"ab", L"abcd");
    check_fmt("HLRQ_LIBC_FORMAT_PUT_WIDE_01: %ls stops at its precision", "a",
              1, "%.1ls", L"a\x100");
    check_fmt_error("HLRQ_LIBC_FORMAT_PUT_WIDE_02: %ls of 256 sets EILSEQ",
                    EILSEQ, "%ls", L"a\x100");
    check_fmt("HLRQ_LIBC_FORMAT_PUT_WIDE_03: %ls of NULL", "(null)", 6, "%ls",
              (const wchar_t *) NULL);
    /* MISRA C:2025 Rule 11.6 deviation: %p is checked with known
     * addresses. */
    check_fmt("HLRQ_LIBC_FORMAT_PUT_POINTER_01: %p", "[0x1234][0x0][  0xab]",
              21, "[%p][%p][%6p]", (void *) 0x1234, (void *) 0,
              (void *) 0xab);
    check_fmt("HLRQ_LIBC_FORMAT_STORE_COUNT_01: %n", "abcd", 4,
              "ab%ncd%hhn%hn%ln%lln%jn%tn", &n_int, &n_hh, &n_h, &n_l, &n_ll,
              &n_j, &n_t);
    check_true("HLRQ_LIBC_FORMAT_STORE_COUNT_01: the counts",
               (n_int == 2) && (n_hh == 4) && (n_h == 4) && (n_l == 4) &&
               (n_ll == 4) && (n_j == 4) && (n_t == 4));
    check_fmt("HLRQ_LIBC_FORMAT_CONVERT_SPEC_01: the width *",
              "[   7][7   ][7   ]", 18, "[%*d][%-*d][%*d]", 4, 7, 4, 7, -4,
              7);
    check_fmt("HLRQ_LIBC_FORMAT_CONVERT_SPEC_03: the precision *",
              "[007][7]", 8, "[%.*d][%.*d]", 3, 7, -1, 7);
    check_fmt_error("HLRQ_LIBC_FORMAT_CONVERT_SPEC_02: width * of INT_MIN",
                    EOVERFLOW, "%*d", INT_MIN, 7);
    check_fmt("HLRQ_LIBC_FORMAT_RUN_01: %% and ordinary bytes", "a%b", 3,
              "a%%b");
    check_fmt("HLRQ_LIBC_FORMAT_RUN_NUMBERED_01: numbered arguments",
              "b a|  7|7  |2.500", 17, "%2$s %1$s|%3$*4$d|%3$-*4$d|%5$.*6$f",
              "a", "b", 7, 3, 2.5, 3);
    check_fmt("HLRQ_LIBC_FORMAT_RUN_NUMBERED_01: an argument used twice",
              "17 17 12", 8, "%1$d %1$d %2$x", 17, 18U);
    check_fmt("HLRQ_LIBC_FORMAT_RUN_NUMBERED_01: 12 numbered arguments",
              "1 2 3 4 5 6 7 8 9 10 11 12", 26,
              "%1$d %2$d %3$d %4$d %5$d %6$d %7$d %8$d %9$d %10$d %11$d "
              "%12$d", 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: unknown conversion",
                    EINVAL, "%k", 1);
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: % at the end",
                    EINVAL, "abc%");
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: %5%", EINVAL, "%5%");
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: %Ld", EINVAL, "%Ld",
                    1);
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: %hs", EINVAL, "%hs",
                    "a");
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: numbered and not",
                    EINVAL, "%1$d %d", 1, 2);
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: argument 33",
                    EINVAL, "%33$d", 1);
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: argument 1 missing",
                    EINVAL, "%2$d", 1, 2);
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: two types",
                    EINVAL, "%1$d %1$s", 1);
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: * in numbered",
                    EINVAL, "%1$*d", 1, 2);
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_02: width too great",
                    EOVERFLOW, "%2147483648d", 1);
    check_fmt_error("HLRQ_LIBC_FORMAT___LIBC_FORMAT_03: output too long",
                    EOVERFLOW, "x%2147483647d", 1);
    (void) snprintf(buf, sizeof(buf), "%s", "zz");
    check_int("HLRQ_LIBC_SPRINTF_SNPRINTF_01: snprintf() of size 0",
              snprintf(buf, 0U, "%d", 12345), 5);
    check_str("HLRQ_LIBC_SPRINTF_SNPRINTF_01: nothing stored", buf, "zz");
    check_int("HLRQ_LIBC_SPRINTF_SNPRINTF_01: snprintf() of NULL",
              snprintf(NULL, 0U, "%d", 12345), 5);
    check_int("HLRQ_LIBC_SPRINTF_SNPRINTF_01: snprintf() cuts",
              snprintf(buf, 4U, "%s", "abcdef"), 6);
    check_str("HLRQ_LIBC_SPRINTF_SNPRINTF_01: the bytes kept", buf, "abc");
    check_int("HLRQ_LIBC_SPRINTF_SPRINTF_01: sprintf()",
              sprintf(buf, "%d-%s", 42, "x"), 4);
    check_str("HLRQ_LIBC_SPRINTF_SPRINTF_01: the bytes stored", buf, "42-x");
    check_int("HLRQ_LIBC_PRINTF_PRINTF_01: printf() of nothing", printf("%s",
              ""), 0);
}

/* The floating conversions. */
static void test_printf_floats(void)
{
    double inf = strtod("inf", NULL);
    double nan = strtod("nan", NULL);

    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01: %e",
              "1.250000e+00|-1.0e-300|0.000000e+00|-0e+00|1.E+10", 49,
              "%e|%.1e|%e|%.0e|%#.0E", 1.25, -1e-300, 0.0, -0.0, 1e10);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01: %f",
              "3.250000|-0.500000|0|2.|0.0010", 30, "%f|%f|%.0f|%#.0f|%.4f",
              3.25, -0.5, 0.4, 2.0, 0.001);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01: ties to even",
              "0|2|2|0.2|0.12|0.38", 19, "%.0f|%.0f|%.0f|%.1f|%.2f|%.2f", 0.5,
              1.5, 2.5, 0.25, 0.125, 0.375);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01: exact digits of 0.1",
              "0.1000000000000000055511151231257827021182", 42, "%.40f",
              0.1);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01: %g",
              "100000|1e+06|0.0001|1e-05|0.1|0.30000000000000004", 49,
              "%g|%g|%g|%g|%g|%.17g", 100000.0, 1000000.0, 0.0001, 0.00001,
              0.1, 0.1 + 0.2);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_03: the flag # of %g",
              "1.00000|1.|100.|1e+02", 21, "%#g|%#.1g|%#.3g|%.1g", 1.0, 1.0,
              100.0, 100.0);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_01: %a and %A",
              "0x1p+0|-0X1.8P+1|0x0p+0|0x1p-1074", 33, "%a|%A|%a|%a", 1.0,
              -3.0, 0.0, 0x1p-1074);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03: %a rounded to nearest even",
              "0x2p+0|0x1p+0|0x2.0p+0|0x1.0p+0|0x1.000p+0", 42,
              "%.0a|%.0a|%.1a|%.1a|%.3a", 1.5, 1.25, 1.96875, 1.03125, 1.0);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_01: infinities",
              "inf|-INF|  inf|+inf", 19, "%f|%E|%05g|%+a", inf, -inf, inf,
              inf);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_SPECIAL_02: NaNs", "nan|NAN", 7,
              "%f|%G", nan, nan);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_02: the padding",
              "[+00001.50e+00][1.50e+00     ][     1.50e+00]", 45,
              "[%+013.2e][%-13.2e][%13.2e]", 1.5, 1.5, 1.5);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_04: the padding of %a",
              "[-0x0001p+0][0x1p+0  ]", 22, "[%010a][%-8a]", -1.0, 1.0);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_05: DBL_MAX",
              "1.7976931348623157e+308", 23, "%.16e", DBL_MAX);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01: the least double",
              "4.9406564584124654417656879286822137236505980e-324", 50,
              "%.43e", 0x1p-1074);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT___LIBC_FORMAT_FLOAT_01: long double",
              "0x1.99ap-4|0.1|1.000e-4000|1.18973e+4932", 40,
              "%.3La|%Lg|%.3Le|%.5Le", 0.1L, 0.1L, 1e-4000L, LDBL_MAX);
#if __LDBL_MANT_DIG__ == 64
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01: 0.1L of x86_64",
              "1.000000000000000000013552527156e-01", 36, "%.30Le", 0.1L);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02: 0.1L and LDBL_MAX",
              "0x1.999999999999999ap-4|0x1.fffffffffffffffep+16383", 51,
              "%La|%La", 0.1L, LDBL_MAX);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01: 1e-4000L of x86_64",
              "9.999999999999999999872576603777e-4001", 38, "%.30Le",
              1e-4000L);
#else
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01: 0.1L of arm64",
              "1.000000000000000000000000000000e-01", 36, "%.30Le", 0.1L);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_02: 0.1L and LDBL_MAX",
              "0x1.999999999999999999999999999ap-4|"
              "0x1.ffffffffffffffffffffffffffffp+16383", 75, "%La|%La", 0.1L,
              LDBL_MAX);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01: 1e-4000L of arm64",
              "1.000000000000000000000000000000e-4000", 38, "%.30Le",
              1e-4000L);
#endif
}

/*
 * The digits of a long double far from 1 come from malloc(): without
 * memory, the conversion fails with ENOMEM, the others work.
 *
 * MISRA C:2025 Rule 21.3, Rule 22.8 and Rule 22.9 deviation (this
 * function): it fills the heap of the partition with malloc() and frees it
 * after; errno is set to 0 before the conversion and tested after it.
 */
static void test_printf_memory(void)
{
    static void *blocks[32];
    char buf[32];
    size_t count = 0U;
    size_t i;
    pok_bool_t ok = TRUE;
    int ret;

    while ((count < 32U) && ok) {
        blocks[count] = malloc(4000U);
        if (blocks[count] == NULL) {
            ok = FALSE;
        } else {
            count++;
        }
    }
    errno = 0;
    ret = snprintf(buf, sizeof(buf), "%Le", LDBL_MAX);
    check_true("HLRQ_LIBC_FORMAT___LIBC_FORMAT_05: no memory sets ENOMEM",
               (ret == -1) && (errno == ENOMEM));
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_DECIMAL_01: 1.5L without memory",
              "1.500000e+00", 12, "%Le", 1.5L);
    for (i = 0U; i < count; i++) {
        free(blocks[i]);
    }
}

/*
 * The functions of formatted output, named after their HLRs; errno is set
 * back to its value from before the checks, which the process ERRNO
 * checks.
 */
static void test_printf(void)
{
    int saved_errno = errno;

    test_printf_integers();
    test_printf_floats();
    test_printf_memory();
    errno = saved_errno;
}

/*
 * MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this function): it checks
 * how strtod() and the like set errno, setting errno before a call and
 * testing it after only where a check needs it.
 */

/*
 * The conversions in the four rounding directions: strtod(), strtof(),
 * strtold(), atof() and the floating conversions of snprintf(), named after
 * their HLRs. The direction is set back to FE_TONEAREST at the end, and errno
 * to its value from before the checks, which the process ERRNO checks.
 */
static void test_rounding(void)
{
    int saved_errno = errno;
    long double down;
    long double up;

    /* To nearest: as the other checks, and the overflow to an infinity. */
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() to nearest",
               strtod("0.1", NULL) == 0x1.999999999999ap-4);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: 1e-324 to nearest is 0",
               strtod("1e-324", NULL) == 0.0);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01: %.0f of a tiny value",
              "0|0.00", 6, "%.0f|%.2f", 0.0001, 0.0001);

    /* Upward. */
    check_int("fesetround(FE_UPWARD)", fesetround(FE_UPWARD), 0);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() upward",
               strtod("0.1", NULL) == 0x1.999999999999ap-4);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() of -0.1 upward",
               strtod("-0.1", NULL) == -0x1.9999999999999p-4);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() of a tie upward",
               strtod("0x1.00000000000008p0", NULL) == 0x1.0000000000001p0);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() of hex above 1 upward",
               strtod("0x1.000000000000001p0", NULL) ==
               0x1.0000000000001p0);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_01: errno unchanged", errno, 0);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: 1e-324 upward",
               strtod("1e-324", NULL) == 0x1p-1074);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_03: 1e-324 sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: 1e-400 upward",
               strtod("1e-400", NULL) == 0x1p-1074);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_03: 1e-400 sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: 0x1p-1100 upward",
               strtod("0x1p-1100", NULL) == 0x1p-1074);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_02: strtod() above DBL_MAX upward",
               strtod("1.7976931348623158e308", NULL) > DBL_MAX);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_02: above DBL_MAX sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_07: strtod(\"-1e309\") upward",
               strtod("-1e309", NULL) == -DBL_MAX);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_07: -1e309 sets ERANGE", errno,
              ERANGE);
    check_true("HLRQ_LIBC_STRTOD_STRTOF_01: strtof() upward",
               strtof("0.1", NULL) == 0x1.99999ap-4f);
    up = strtold("0.1", NULL);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01: %f upward",
              "1|-0|1|0.01|-0.00|0.3|10|1.0|0.5|0.000", 38,
              "%.0f|%.0f|%.0f|%.2f|%.2f|%.1f|%.0f|%.1f|%.1f|%.3f", 0.5, -0.5,
              0.001, 0.0001, -0.0001, 0.25, 9.5, 0.95, 0.5, 0.0);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01: %e upward",
              "1.01e+00|1e+01|-1.00e+00", 24, "%.2e|%.0e|%.2e", 1.005, 9.5,
              -1.005);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01: %g upward",
              "0.124|-0.123", 12, "%.3g|%.3g", 0.1234, -0.1234);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03: %a upward",
              "0x2p+0|0x2p+0|-0x1.0p+0|0x1.0p+0", 32, "%.0a|%.0a|%.1a|%.1a",
              1.5, 1.25, -1.03125, 1.0);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01: %Lf upward", "1", 1,
              "%.0Lf", 0.5L);

    /* Downward. */
    check_int("fesetround(FE_DOWNWARD)", fesetround(FE_DOWNWARD), 0);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() downward",
               strtod("0.1", NULL) == 0x1.9999999999999p-4);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() of -0.1 downward",
               strtod("-0.1", NULL) == -0x1.999999999999ap-4);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() of -tie downward",
               strtod("-0x1.00000000000008p0", NULL) == -0x1.0000000000001p0);
    check_true("HLRQ_LIBC_ATOI_ATOF_01: atof() downward",
               atof("0.1") == 0x1.9999999999999p-4);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: -1e-400 downward",
               strtod("-1e-400", NULL) == -0x1p-1074);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: 1e-400 downward",
               strtod("1e-400", NULL) == 0.0);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_07: strtod(\"1e309\") downward",
               strtod("1e309", NULL) == DBL_MAX);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_07: 1e309 sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_02: strtod(\"-1e309\") downward",
               strtod("-1e309", NULL) < -DBL_MAX);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_02: -1e309 sets ERANGE", errno,
              ERANGE);
    check_true("HLRQ_LIBC_STRTOD_STRTOF_01: strtof() downward",
               strtof("0.1", NULL) == 0x1.999998p-4f);
    down = strtold("0.1", NULL);
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_01: strtold() up and down",
               (up == 0.1L) && (down < up) && ((up - down) < 0x1p-60L));
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01: %f downward",
              "0|-1|0.2|-0.3|-0.01|9", 21, "%.0f|%.0f|%.1f|%.1f|%.2f|%.0f",
              0.5, -0.5, 0.25, -0.25, -0.0001, 9.9);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_GENERAL_01: %g downward",
              "0.123|-0.124", 12, "%.3g|%.3g", 0.1234, -0.1234);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03: %a downward",
              "0x1p+0|-0x1.1p+0", 16, "%.0a|%.1a", 1.5, -1.03125);

    /* Toward zero. */
    check_int("fesetround(FE_TOWARDZERO)", fesetround(FE_TOWARDZERO), 0);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: strtod() toward zero",
               (strtod("0.1", NULL) == 0x1.9999999999999p-4) &&
               (strtod("-0.1", NULL) == -0x1.9999999999999p-4));
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: just above DBL_MAX toward zero",
               strtod("1.7976931348623158e308", NULL) == DBL_MAX);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_01: no ERANGE below 2^1024", errno,
              0);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_03: 3e-324 toward zero",
               strtod("3e-324", NULL) == 0.0);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOD_07: strtod(\"-0x1p1024\") toward zero",
               strtod("-0x1p1024", NULL) == -DBL_MAX);
    check_int("HLRQ_LIBC_STRTOD_STRTOD_07: -0x1p1024 sets ERANGE", errno,
              ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOF_07: strtof(\"1e39\") toward zero",
               strtof("1e39", NULL) == FLT_MAX);
    check_int("HLRQ_LIBC_STRTOD_STRTOF_07: 1e39 sets ERANGE", errno, ERANGE);
    errno = 0;
    check_true("HLRQ_LIBC_STRTOD_STRTOLD_08: strtold(\"1e5000\") toward zero",
               strtold("1e5000", NULL) == LDBL_MAX);
    check_int("HLRQ_LIBC_STRTOD_STRTOLD_08: 1e5000 sets ERANGE", errno,
              ERANGE);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_04: INF stays an infinity",
               strtod("inf", NULL) > DBL_MAX);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_FIXED_01: %f toward zero",
              "0|-0|0.2|-0.2|9|-9", 18, "%.0f|%.0f|%.1f|%.1f|%.0f|%.0f", 0.5,
              -0.5, 0.25, -0.25, 9.9, -9.9);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_SCIENTIFIC_01: %e toward zero",
              "9e+00|-1.00e+00", 15, "%.0e|%.2e", 9.9, -1.009);
    check_fmt("HLRQ_LIBC_FORMAT_FLOAT_PUT_HEX_03: %a toward zero",
              "0x1p+0|-0x1p+0", 14, "%.0a|%.0a", 1.96875, -1.96875);

    check_int("fesetround(FE_TONEAREST)", fesetround(FE_TONEAREST), 0);
    check_true("HLRQ_LIBC_STRTOD_STRTOD_01: to nearest again",
               strtod("0x1.00000000000008p0", NULL) == 1.0);
    errno = saved_errno;
}

/*
 * Converts s with vsscanf(), with the arguments after the format.
 *
 * MISRA C:2025 Rule 17.1 deviation: scan_v() and check_scan_error() pass
 * their arguments to vsscanf(), as a list, to check it.
 */
static int scan_v(const char *s, const char *format, ...)
{
    va_list ap;
    int ret;

    va_start(ap, format);
    ret = vsscanf(s, format, ap);
    va_end(ap);
    return ret;
}

/*
 * Checks that the format is refused: EOF with errno EINVAL.
 *
 * MISRA C:2025 Rule 22.8 and Rule 22.9 deviation: errno is set to 0 before
 * the conversion and tested after it, to check the error that it stores.
 */
static void check_scan_error(const char *name, const char *input,
                             const char *format, ...)
{
    va_list ap;
    int ret;

    errno = 0;
    va_start(ap, format);
    ret = vsscanf(input, format, ap);
    va_end(ap);
    if ((ret == EOF) && (errno == EINVAL)) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %d, errno %d)\n", name, ret,
                      errno);
        fails++;
    }
}

/*
 * The integer conversions, %p, %n, the directives and the results.
 *
 * MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this function): errno is
 * set to 0 before a conversion that fails and tested after it.
 */
static void test_scanf_integers(void)
{
    const char *bad = "%y";
    int a = 0;
    int b = 0;
    int n = 0;
    unsigned int u1 = 0U;
    unsigned int u2 = 0U;
    unsigned int u3 = 0U;
    unsigned int u4 = 0U;
    signed char hh = 0;
    short h = 0;
    unsigned short uh = 0U;
    long long ll = 0;
    unsigned long long ull = 0U;
    intmax_t j = 0;
    size_t z = 0U;
    ptrdiff_t t = 0;
    void *p = NULL;
    char buf[32];
    int ret;

    ret = sscanf("  -42 17", "%d%d", &a, &b);
    check_true("HLRQ_LIBC_SSCANF_SSCANF_01: %d%d after white space",
               (ret == 2) && (a == -42) && (b == 17));
    ret = scan_v("5 -6", "%d %d", &a, &b);
    check_true("HLRQ_LIBC_SSCANF_VSSCANF_01: vsscanf() %d %d",
               (ret == 2) && (a == 5) && (b == -6));
    ret = sscanf("0x1f 017 9", "%i %i %i", &a, &b, &n);
    check_true("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_01: %i bases",
               (ret == 3) && (a == 31) && (b == 15) && (n == 9));
    ret = sscanf("17 42 ff 0XFF", "%o %u %x %X", &u1, &u2, &u3, &u4);
    check_true("HLRQ_LIBC_SCAN_SCAN_CONVERT_04: %o %u %x %X",
               (ret == 4) && (u1 == 15U) && (u2 == 42U) && (u3 == 255U) &&
               (u4 == 255U));
    ret = sscanf("300 -300", "%hhd %hd", &hh, &h);
    check_true("HLRQ_LIBC_SCAN_CLAMP_SIGNED_03: %hhd of 300 is SCHAR_MAX",
               (ret == 2) && (hh == SCHAR_MAX) && (h == -300));
    ret = sscanf("-300 -99999999999999999999", "%hhd %lld", &hh, &ll);
    check_true("HLRQ_LIBC_SCAN_CLAMP_SIGNED_02: below the least value",
               (ret == 2) && (hh == SCHAR_MIN) && (ll == LLONG_MIN));
    ret = sscanf("123 18 -5", "%jd %zu %td", &j, &z, &t);
    check_true("HLRQ_LIBC_SCAN_STORE_INTEGER_01: %jd %zu %td",
               (ret == 3) && (j == 123) && (z == 18U) && (t == -5));
    ret = sscanf("70000 -1", "%hu %u", &uh, &u1);
    check_true("HLRQ_LIBC_SCAN_CLAMP_UNSIGNED_01: USHRT_MAX, -1 is UINT_MAX",
               (ret == 2) && (uh == USHRT_MAX) && (u1 == UINT_MAX));
    ret = sscanf("99999999999999999999999", "%llu", &ull);
    check_true("HLRQ_LIBC_SCAN_CLAMP_UNSIGNED_02: overflow is ULLONG_MAX",
               (ret == 1) && (ull == ULLONG_MAX));
    ret = sscanf("12345", "%2d%d", &a, &b);
    check_true("HLRQ_LIBC_SCAN_CONVERT_INTEGER_01: field width",
               (ret == 2) && (a == 12) && (b == 345));
    ret = sscanf("1 2", "%*d %d", &a);
    check_true("HLRQ_LIBC_SCAN_SCAN_SPEC_ARGS_01: %*d takes no argument",
               (ret == 1) && (a == 2));
    a = 7;
    ret = sscanf("x", "%d", &a);
    check_true("HLRQ_LIBC_SCAN_CONVERT_INTEGER_02: not an integer",
               (ret == 0) && (a == 7));
    ret = sscanf("0xg", "%x", &u1);
    check_true("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_INTEGER_02: 0x alone",
               ret == 0);
    (void) snprintf(buf, sizeof(buf), "%p", (void *) &a);
    ret = sscanf(buf, "%p", &p);
    check_true("HLRQ_LIBC_SCAN_STORE_INTEGER_03: %p reads what %p writes",
               (ret == 1) && (p == (void *) &a));
    ret = sscanf("abc 12", "abc %d%n", &a, &n);
    check_true("HLRQ_LIBC_SCAN_STORE_READ_01: %n is not counted",
               (ret == 1) && (a == 12) && (n == 6));
    ret = sscanf("1 2", "%2$d %1$d", &a, &b);
    check_true("HLRQ_LIBC_SCAN_SCAN_RUN_NUMBERED_01: %2$d %1$d",
               (ret == 2) && (a == 2) && (b == 1));
    ret = sscanf("abc 5", "%2$31s %1$d", &a, buf);
    check_true("HLRQ_LIBC_SCAN_GET_POINTER_01: %2$31s %1$d",
               (ret == 2) && (a == 5) && same(buf, "abc"));
    ret = sscanf("a=5", "a=%d", &a);
    check_true("HLRQ_LIBC_SCAN_MATCH_BYTE_01: ordinary bytes",
               (ret == 1) && (a == 5));
    ret = sscanf("b=5", "a=%d", &a);
    check_int("HLRQ_LIBC_SCAN_MATCH_BYTE_02: another byte", ret, 0);
    ret = sscanf("a", "a=%d", &a);
    check_int("HLRQ_LIBC_SCAN_MATCH_BYTE_03: end of the input", ret, EOF);
    ret = sscanf("5 %", "%d%%", &a);
    check_true("HLRQ_LIBC_SCAN_SCAN_RUN_01: %% after white space",
               (ret == 1) && (a == 5));
    ret = sscanf("12 x", "%d %d", &a, &b);
    check_int("HLRQ_LIBC_SSCANF_SSCANF_02: matching failure", ret, 1);
    ret = sscanf("   ", "%d", &a);
    check_int("HLRQ_LIBC_SSCANF_SSCANF_03: input failure first", ret, EOF);
    ret = scan_v("", "%d", &a);
    check_int("HLRQ_LIBC_SSCANF_VSSCANF_03: empty input", ret, EOF);
    ret = sscanf("7", "%d %d", &a, &b);
    check_int("HLRQ_LIBC_SCAN___LIBC_SCAN_04: input ends after one", ret, 1);
    check_scan_error("HLRQ_LIBC_SSCANF_VSSCANF_05: %1$d %d", "1 2",
                     "%1$d %d", &a, &b);
    check_scan_error("HLRQ_LIBC_SCAN_SCAN_RECORD_03: %1$d %1$s", "1 2",
                     "%1$d %1$s", &a);
    check_scan_error("HLRQ_LIBC_SCAN_CHECK_FORMAT_02: %2$d without 1$", "1",
                     "%2$d", &a, &b);
    check_scan_error("HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02: width 0", "1",
                     "%0d", &a);
    check_scan_error("HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02: %*n", "1", "%*n");
    check_scan_error("HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02: %3n", "1", "%3n",
                     &n);
    check_scan_error("HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02: %99999$d", "1",
                     "%99999$d", &a);
    check_scan_error("HLRQ_LIBC_SCAN_PARSE_SCAN_SPEC_02: % at the end", "1",
                     "%");
    check_scan_error("HLRQ_LIBC_SCAN_PARSE_SET_02: %[ without ]", "a",
                     "%[abc", buf);
    check_scan_error("HLRQ_LIBC_SCAN_SCAN_TYPE_02: %hhf", "1", "%hhf", &a);
    check_scan_error("HLRQ_LIBC_SCAN_SCAN_TYPE_02: %md", "1", "%md", &a);
    check_scan_error("HLRQ_LIBC_SCAN_SCAN_TYPE_02: %y", "1", "%y", &a);
    errno = 0;
    ret = sscanf("1", bad, &a);
    check_true("HLRQ_LIBC_SSCANF_SSCANF_05: %y is refused",
               (ret == EOF) && (errno == EINVAL));
}

/*
 * The conversions %c, %s and %[, with l and m.
 *
 * MISRA C:2025 Rule 21.3 deviation (this function): it frees the arrays that
 * %ms, %3mc and %mls get from malloc().
 */
static void test_scanf_chars(void)
{
    char buf[16];
    char *m = NULL;
    wchar_t w[8];
    wchar_t *wm = NULL;
    int ret;

    ret = sscanf("  hello world", "%15s", buf);
    check_true("HLRQ_LIBC_SCAN_CHARS_LENGTH_02: %s up to white space",
               (ret == 1) && same(buf, "hello"));
    (void) memset(buf, (int) 'z', sizeof(buf));
    ret = sscanf("abcdef", "%3c", buf);
    check_true("HLRQ_LIBC_SCAN_CHARS_LENGTH_01: %3c, no null byte",
               (ret == 1) && (buf[0] == 'a') && (buf[2] == 'c') &&
               (buf[3] == 'z'));
    ret = sscanf(" x", "%c", buf);
    check_true("HLRQ_LIBC_SCAN_SCAN_CONVERT_01: %c reads white space",
               (ret == 1) && (buf[0] == ' '));
    ret = sscanf("ab", "%5c", buf);
    check_int("HLRQ_LIBC_SCAN_CONVERT_CHARS_01: %5c of 2 bytes", ret, 0);
    ret = sscanf("b", "%15[a]", buf);
    check_int("HLRQ_LIBC_SCAN_CONVERT_CHARS_01: empty %[", ret, 0);
    ret = sscanf("abcd", "%15[a-c]", buf);
    check_true("HLRQ_LIBC_SCAN_CHARS_LENGTH_03: %15[a-c]",
               (ret == 1) && same(buf, "abc"));
    ret = sscanf("ab,c", "%15[^,]", buf);
    check_true("HLRQ_LIBC_SCAN_MAKE_SET_02: %15[^,]",
               (ret == 1) && same(buf, "ab"));
    ret = sscanf("]x]y", "%15[]x]", buf);
    check_true("HLRQ_LIBC_SCAN_PARSE_SET_01: ] first in the scanlist",
               (ret == 1) && same(buf, "]x]"));
    ret = sscanf("^]_ab", "%15[]-a]", buf);
    check_true("HLRQ_LIBC_SCAN_MAKE_SET_01: the range ]-a",
               (ret == 1) && same(buf, "^]_a"));
    ret = sscanf("a-b", "%15[a-]", buf);
    check_true("HLRQ_LIBC_SCAN_MAKE_SET_01: - last is itself",
               (ret == 1) && same(buf, "a-"));
    ret = sscanf("zay", "%15[z-a]", buf);
    check_true("HLRQ_LIBC_SCAN_MAKE_SET_01: z-a is z and a",
               (ret == 1) && same(buf, "za"));
    ret = sscanf("skip me", "%*s %15s", buf);
    check_true("HLRQ_LIBC_SCAN_CONVERT_CHARS_02: %*s",
               (ret == 1) && same(buf, "me"));
    ret = sscanf("word", "%ms", &m);
    check_true("HLRQ_LIBC_SCAN_STORE_BYTES_02: %ms",
               (ret == 1) && (m != NULL) && same(m, "word"));
    free(m);
    m = NULL;
    ret = sscanf("abcd", "%3mc", &m);
    check_true("HLRQ_LIBC_SCAN_CONVERT_CHARS_03: %3mc",
               (ret == 1) && (m != NULL) && (m[0] == 'a') && (m[2] == 'c'));
    free(m);
    ret = sscanf("a\xe9", "%7ls", w);
    check_true("HLRQ_LIBC_SCAN_STORE_WIDE_01: %7ls, codes of the bytes",
               (ret == 1) && (w[0] == (wchar_t) 'a') &&
               (w[1] == (wchar_t) 0xe9) && (w[2] == (wchar_t) 0));
    ret = sscanf("xy", "%2lc", w);
    check_true("HLRQ_LIBC_SCAN_STORE_WIDE_01: %2lc",
               (ret == 1) && (w[0] == (wchar_t) 'x') &&
               (w[1] == (wchar_t) 'y'));
    /* clang doesn't know the conversion %mls of POSIX and would warn about it
     * in a call of sscanf(). It doesn't check the format of scan_v(). */
    ret = scan_v("wide", "%mls", &wm);
    check_true("HLRQ_LIBC_SCAN_STORE_WIDE_02: %mls",
               (ret == 1) && (wm != NULL) && (wm[0] == (wchar_t) 'w') &&
               (wm[3] == (wchar_t) 'e') && (wm[4] == (wchar_t) 0));
    free(wm);
}

/*
 * The floating conversions.
 *
 * MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this function): errno is
 * set to 0 before the conversion of a value too great and tested after it.
 */
static void test_scanf_floats(void)
{
    float f = 0.0F;
    double d = 0.0;
    double d2 = 0.0;
    long double ld = 0.0L;
    char c = '\0';
    int a = 0;
    int ret;

    ret = sscanf("1.5 -2.25e2 0x1p-2", "%f %lf %Lf", &f, &d, &ld);
    check_true("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01: %f %lf %Lf",
               (ret == 3) && (f == 1.5F) && (d == -225.0) && (ld == 0.25L));
    ret = sscanf("0x1.8p1 .5", "%lf %lf", &d, &d2);
    check_true("HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_01: hexadecimal, .5",
               (ret == 2) && (d == 3.0) && (d2 == 0.5));
    ret = sscanf("inf -INFINITY", "%lf %lf", &d, &d2);
    check_true("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01: inf, INFINITY",
               (ret == 2) && (d > DBL_MAX) && (d2 < -DBL_MAX));
    ret = sscanf("nan NaN(abc_1)", "%lf %lf", &d, &d2);
    check_true("HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_02: nan, NaN(abc_1)",
               (ret == 2) && (d != d) && (d2 != d2));
    ret = sscanf("infx", "%lf%c", &d, &c);
    check_true("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_01: inf then x",
               (ret == 2) && (d > DBL_MAX) && (c == 'x'));
    ret = sscanf("1e", "%lf", &d);
    check_int("HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02: 1e", ret, 0);
    ret = sscanf(".", "%lf", &d);
    check_int("HLRQ_LIBC_SCAN_NUMBER_FLOAT_LENGTH_02: a point alone", ret, 0);
    ret = sscanf("infin", "%lf", &d);
    check_int("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_04: infin", ret, 0);
    ret = sscanf("nan(", "%lf", &d);
    check_int("HLRQ_LIBC_SCAN_NUMBER_NAN_TAIL_03: nan(", ret, 0);
    ret = sscanf("x", "%lf", &d);
    check_int("HLRQ_LIBC_SCAN_CONVERT_FLOAT_03: not a number", ret, 0);
    ret = sscanf("1.2345", "%3lf%d", &d, &a);
    check_true("HLRQ_LIBC_SCAN_CONVERT_FLOAT_02: field width",
               (ret == 2) && (d == 1.2) && (a == 345));
    ret = sscanf("1 2", "%*f %lf", &d);
    check_true("HLRQ_LIBC_SCAN_CONVERT_FLOAT_01: %*f",
               (ret == 1) && (d == 2.0));
    errno = 0;
    ret = sscanf("1e999", "%lf", &d);
    check_true("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01: errno kept",
               (ret == 1) && (d > DBL_MAX) && (errno == 0));
}

/*
 * Without memory, the conversions with m, %Lf and a long item ended by its
 * field width fail with ENOMEM.
 *
 * MISRA C:2025 Rule 11.5, Rule 21.3, Rule 22.8 and Rule 22.9 deviation (this
 * function): it fills the heap of the partition with malloc(), keeping the
 * blocks on a list through their first bytes, and frees it after; errno is
 * set to 0 before each conversion and tested after it.
 */
static void test_scanf_memory(void)
{
    static char digits[81];
    void **list = NULL;
    void **block;
    size_t size = 4096U;
    size_t i;
    char *m = NULL;
    wchar_t *wm = NULL;
    long double ld = 0.0L;
    double d = 0.0;
    int a = 0;
    int ret;

    for (i = 0U; i < 80U; i++) {
        digits[i] = '1';
    }
    digits[80] = '\0';
    while (size >= sizeof(void *)) {
        block = malloc(size);
        if (block == NULL) {
            size /= 2U;
        } else {
            *block = list;
            list = block;
        }
    }
    errno = 0;
    ret = sscanf("word", "%ms", &m);
    check_true("HLRQ_LIBC_SCAN_STORE_BYTES_03: %ms without memory",
               (ret == EOF) && (errno == ENOMEM) && (m == NULL));
    errno = 0;
    ret = sscanf("1 word", "%d %ms", &a, &m);
    check_true("HLRQ_LIBC_SCAN___LIBC_SCAN_05: ENOMEM after a conversion",
               (ret == 1) && (errno == ENOMEM) && (a == 1));
    errno = 0;
    /* scan_v() instead of sscanf(): see test_scanf_chars(). */
    ret = scan_v("wide", "%mls", &wm);
    check_true("HLRQ_LIBC_SCAN_STORE_WIDE_03: %mls without memory",
               (ret == EOF) && (errno == ENOMEM) && (wm == NULL));
    errno = 0;
    ret = sscanf("2.5", "%Lf", &ld);
    check_true("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_03: %Lf",
               (ret == EOF) && (errno == ENOMEM));
    errno = 0;
    ret = sscanf(digits, "%70lf", &d);
    check_true("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_02: %70lf",
               (ret == EOF) && (errno == ENOMEM));
    errno = 0;
    ret = sscanf("abc", "%3mc", &m);
    check_true("HLRQ_LIBC_SSCANF_SSCANF_04: %3mc without memory",
               (ret == EOF) && (errno == ENOMEM));
    errno = 0;
    ret = scan_v("1.5", "%Lf", &ld);
    check_true("HLRQ_LIBC_SSCANF_VSSCANF_04: %Lf without memory",
               (ret == EOF) && (errno == ENOMEM));
    errno = 0;
    ret = sscanf("1.5", "%lf", &d);
    check_true("HLRQ_LIBC_SCAN_CONVERT_FLOAT_02: %lf without memory",
               (ret == 1) && (d == 1.5) && (errno == 0));
    while (list != NULL) {
        block = list;
        list = *block;
        free(block);
    }
    ret = sscanf(digits, "%70lf", &d);
    check_true("HLRQ_LIBC_SCAN_NUMBER___LIBC_SCAN_FLOAT_VALUE_01: %70lf",
               (ret == 1) && (d > 1.0e69) && (d < 1.2e69));
}

/*
 * The functions of formatted input, named after their HLRs; errno is set
 * back to its value from before the checks, which the process ERRNO
 * checks.
 */
static void test_scanf(void)
{
    int saved_errno = errno;

    test_scanf_integers();
    test_scanf_chars();
    test_scanf_floats();
    test_scanf_memory();
    errno = saved_errno;
}

/*
 * Writes to stdout with vprintf().
 *
 * MISRA C:2025 Rule 17.1 deviation: print_v() passes its arguments to
 * vprintf(), as a list, to check it.
 */
static int print_v(const char *format, ...)
{
    va_list ap;
    int ret;

    va_start(ap, format);
    ret = vprintf(format, ap);
    va_end(ap);
    return ret;
}

/*
 * The streams and the functions that write to them, named after their HLRs;
 * what they write to the console is on the lines that start with "stdio:".
 * stdout is made fully and line buffered with an array of the check, whose
 * bytes show what the stream holds, and unbuffered again.
 *
 * MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this function): errno is
 * set before the calls that fail and tested after them.
 */
static void test_stdio(void)
{
    static char buf[16];
    static char big[BUFSIZ];
    static const char data[] = "abcdef";
    int saved_errno = errno;
    int c1;
    int c2;
    int c3;
    int r1;
    int r2;
    int r3;
    pok_bool_t full;
    pok_bool_t line;
    pok_bool_t over;

    c1 = fputc('<', stdout);
    c2 = putc('>', stdout);
    c3 = fputc(0x13a, stdout);
    check_int("HLRQ_LIBC_PUTCHAR_PUTCHAR_01: putchar()", putchar('\n'), '\n');
    check_true("HLRQ_LIBC_FPUTC_FPUTC_01: fputc() and putc()",
               (c1 == (int) '<') && (c2 == (int) '>') && (c3 == 0x3a));
    check_int("HLRQ_LIBC_FPUTS_FPUTS_01: fputs()",
              fputs("stdio: fputs\n", stdout), 0);
    check_int("HLRQ_LIBC_PUTS_PUTS_01: puts()", puts("stdio: puts"), 0);
    check_int("HLRQ_LIBC_FWRITE_FWRITE_02: fwrite() of 3 objects",
              (int64_t) fwrite(data, 2U, 3U, stdout), 3);
    (void) putchar('\n');
    check_int("HLRQ_LIBC_FWRITE_FWRITE_01: fwrite() of no object",
              (int64_t) fwrite(data, 2U, 0U, stdout), 0);
    check_int("HLRQ_LIBC_PRINTF_FPRINTF_01: fprintf() to stdout",
              fprintf(stdout, "stdio: fprintf %d\n", 42), 18);
    check_int("HLRQ_LIBC_PRINTF_FPRINTF_01: fprintf() to stderr",
              fprintf(stderr, "stdio: stderr %s\n", "ok"), 17);
    check_int("HLRQ_LIBC_PRINTF_VPRINTF_01: vprintf()",
              print_v("stdio: vprintf %d %s\n", 42, "ok"), 21);
    check_int("HLRQ_LIBC_FERROR_FERROR_02: ferror(stdout) is 0",
              ferror(stdout), 0);
    errno = 0;
    check_int("HLRQ_LIBC_FPUTC_FPUTC_02: fputc() to stdin",
              fputc('x', stdin), EOF);
    check_int("HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_01: EBADF", errno, EBADF);
    check_int("HLRQ_LIBC_FERROR_FERROR_01: ferror(stdin) is set",
              ferror(stdin), 1);
    clearerr(stdin);
    check_int("HLRQ_LIBC_FERROR_CLEARERR_01: clearerr(stdin)",
              ferror(stdin), 0);
    check_int("HLRQ_LIBC_FERROR_FEOF_01: feof(stdin)", feof(stdin), 0);
    errno = 0;
    check_int("HLRQ_LIBC_PRINTF_VFPRINTF_03: fprintf() to stdin",
              fprintf(stdin, "x"), -1);
    check_int("HLRQ_LIBC_PRINTF_VFPRINTF_03: EBADF", errno, EBADF);
    check_int("HLRQ_LIBC_FPUTS_FPUTS_02: fputs() to stdin",
              fputs("x", stdin), EOF);
    check_int("HLRQ_LIBC_FWRITE_FWRITE_04: fwrite() to stdin",
              (int64_t) fwrite(data, 1U, 3U, stdin), 0);
    clearerr(stdin);
    check_int("HLRQ_LIBC_STREAM___LIBC_STREAM_WRITE_02: no byte to stdin",
              fputs("", stdin), 0);
    check_int("HLRQ_LIBC_FERROR_FERROR_02: that is no error", ferror(stdin), 0);
    check_int("HLRQ_LIBC_FFLUSH_FFLUSH_01: fflush(NULL)", fflush(NULL), 0);
    check_int("HLRQ_LIBC_FFLUSH_FFLUSH_02: fflush(stdin)",
              fflush(stdin), 0);

    /* This is an ARINC 653 partition: it has streams, but no descriptors. */
    check_int("HLRQ_LIBC_FGETC_FGETC_02: stdin is at its end", fgetc(stdin),
              EOF);
    check_int("HLRQ_LIBC_FERROR_FEOF_02: feof(stdin)", feof(stdin), 1);
    check_int("HLRQ_LIBC_FERROR_FERROR_02: that is no error", ferror(stdin), 0);
    clearerr(stdin);
    check_int("HLRQ_LIBC_FERROR_FEOF_01: feof(stdin)", feof(stdin), 0);
    check_true("HLRQ_LIBC_FGETS_FGETS_02: fgets()",
               fgets(buf, (int) sizeof(buf), stdin) == NULL);
    check_int("HLRQ_LIBC_FREAD_FREAD_03: fread()",
              (int64_t) fread(buf, 1U, sizeof(buf), stdin), 0);
    clearerr(stdin);
    errno = 0;
    check_int("HLRQ_LIBC_FGETC_FGETC_03: fgetc(stdout)", fgetc(stdout), EOF);
    check_int("HLRQ_LIBC_FGETC_FGETC_03: EBADF", errno, EBADF);
    clearerr(stdout);
    errno = 0;
    check_int("HLRQ_LIBC_FSEEK_FSEEK_01: fseek(stdout)",
              fseek(stdout, 0, SEEK_SET), -1);
    check_int("HLRQ_LIBC_FSEEK_FSEEKO_03: ESPIPE", errno, ESPIPE);
    errno = 0;
    check_int("HLRQ_LIBC_FTELL_FTELL_01: ftell(stdout)",
              (int64_t) ftell(stdout), -1);
    check_int("HLRQ_LIBC_FTELL_FTELLO_03: ESPIPE", errno, ESPIPE);

    r1 = setvbuf(stdout, buf, _IOFBF, sizeof(buf));
    (void) fputs("stdio: full", stdout);
    full = (buf[0] == 's') && (buf[7] == 'f');
    r2 = setvbuf(stdout, buf, _IOLBF, sizeof(buf));
    (void) fputs("\nstdio: line\n", stdout);
    (void) fputs("z", stdout);
    line = buf[0] == 'z';
    (void) fputs("\nstdio: 012345678XY", stdout);
    over = (buf[0] == 'X') && (buf[1] == 'Y');
    r3 = setvbuf(stdout, NULL, _IONBF, 0U);
    (void) putchar('\n');
    check_true("HLRQ_LIBC_SETVBUF_SETVBUF_02: setvbuf() modes",
               (r1 == 0) && (r2 == 0) && (r3 == 0));
    check_true("HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02: fully buffered",
               full);
    check_true("HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02: flushed at newline",
               line);
    check_true("HLRQ_LIBC_STREAM___LIBC_STREAM_PUT_02: flushed when full",
               over);
    errno = 0;
    check_int("HLRQ_LIBC_SETVBUF_SETVBUF_01: setvbuf() of a bad type",
              setvbuf(stdout, NULL, 7, 0U), -1);
    check_int("HLRQ_LIBC_SETVBUF_SETVBUF_01: EINVAL", errno, EINVAL);
    setbuf(stdout, big);
    (void) fputs("stdio: setbuf\n", stdout);
    full = (big[0] == 's') && (big[13] == '\n');
    setbuf(stdout, NULL);
    check_true("HLRQ_LIBC_SETVBUF_SETBUF_02: setbuf() of an array", full);
    errno = EBADF;
    perror("stdio: perror");
    perror(NULL);
    check_int("HLRQ_LIBC_PERROR_PERROR_01: perror() leaves errno", errno,
              EBADF);
    check_int("HLRQ_LIBC_FERROR_FERROR_02: ferror(stderr) is 0",
              ferror(stderr), 0);
    errno = saved_errno;
}

/* The reference classes of the C locale (ASCII), for the ctype checks. */
static pok_bool_t in_range(int c, int lo, int hi)
{
    return (c >= lo) && (c <= hi);
}

static pok_bool_t ref_upper(int c)
{
    return in_range(c, 0x41, 0x5a);
}

static pok_bool_t ref_lower(int c)
{
    return in_range(c, 0x61, 0x7a);
}

static pok_bool_t ref_alpha(int c)
{
    return ref_upper(c) || ref_lower(c);
}

static pok_bool_t ref_digit(int c)
{
    return in_range(c, 0x30, 0x39);
}

static pok_bool_t ref_alnum(int c)
{
    return ref_alpha(c) || ref_digit(c);
}

static pok_bool_t ref_blank(int c)
{
    return (c == 0x09) || (c == 0x20);
}

static pok_bool_t ref_cntrl(int c)
{
    return in_range(c, 0x00, 0x1f) || (c == 0x7f);
}

static pok_bool_t ref_graph(int c)
{
    return in_range(c, 0x21, 0x7e);
}

static pok_bool_t ref_print(int c)
{
    return in_range(c, 0x20, 0x7e);
}

static pok_bool_t ref_punct(int c)
{
    return ref_graph(c) && !ref_alnum(c);
}

static pok_bool_t ref_space(int c)
{
    return in_range(c, 0x09, 0x0d) || (c == 0x20);
}

static pok_bool_t ref_xdigit(int c)
{
    return ref_digit(c) || in_range(c, 0x41, 0x46) || in_range(c, 0x61, 0x66);
}

/* A classification function, its reference and the HLRs that it checks. */
struct ctype_case {
    const char *hlr_in;        /* the value 1 for the characters of the class */
    const char *hlr_out;       /* the value 0 for every other value */
    int (*fn)(int c);
    pok_bool_t (*want)(int c);
};

/* Arguments outside -1 to 255, which are in no class and keep their case. */
static const int ctype_outside[] = {
    -2, -128, 256, 1000, -2147483647 - 1, 2147483647
};

/* No wrong value found (the checks print the first wrong argument). */
#define CTYPE_NONE 99999

static void check_class(const struct ctype_case *k)
{
    int bad_in = CTYPE_NONE;
    int bad_out = CTYPE_NONE;
    int c;
    size_t i;

    for (c = -1; c <= 255; c++) {
        int got = k->fn(c);

        if (k->want(c)) {
            if ((got != 1) && (bad_in == CTYPE_NONE)) {
                bad_in = c;
            }
        } else {
            if ((got != 0) && (bad_out == CTYPE_NONE)) {
                bad_out = c;
            }
        }
    }
    for (i = 0U; i < (sizeof(ctype_outside) / sizeof(ctype_outside[0])); i++) {
        if ((k->fn(ctype_outside[i]) != 0) && (bad_out == CTYPE_NONE)) {
            bad_out = ctype_outside[i];
        }
    }
    check_int(k->hlr_in, bad_in, CTYPE_NONE);
    check_int(k->hlr_out, bad_out, CTYPE_NONE);
}

/* Checks tolower() or toupper() over -1 to 255 and outside. */
static void check_case(const char *hlr_in, const char *hlr_out,
                       int (*fn)(int c), int from, int delta)
{
    int bad_in = CTYPE_NONE;
    int bad_out = CTYPE_NONE;
    int c;
    size_t i;

    for (c = -1; c <= 255; c++) {
        if (in_range(c, from, from + 25)) {
            if ((fn(c) != (c + delta)) && (bad_in == CTYPE_NONE)) {
                bad_in = c;
            }
        } else {
            if ((fn(c) != c) && (bad_out == CTYPE_NONE)) {
                bad_out = c;
            }
        }
    }
    for (i = 0U; i < (sizeof(ctype_outside) / sizeof(ctype_outside[0])); i++) {
        if ((fn(ctype_outside[i]) != ctype_outside[i]) &&
            (bad_out == CTYPE_NONE)) {
            bad_out = ctype_outside[i];
        }
    }
    check_int(hlr_in, bad_in, CTYPE_NONE);
    check_int(hlr_out, bad_out, CTYPE_NONE);
}

static void test_ctype(void)
{
    static const struct ctype_case cases[] = {
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_01: isalnum() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_02: isalnum() 0 otherwise",
          isalnum, ref_alnum },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_01: isalpha() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_02: isalpha() 0 otherwise",
          isalpha, ref_alpha },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_01: isblank() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_02: isblank() 0 otherwise",
          isblank, ref_blank },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_01: iscntrl() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_02: iscntrl() 0 otherwise",
          iscntrl, ref_cntrl },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_01: isdigit() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_02: isdigit() 0 otherwise",
          isdigit, ref_digit },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_01: isgraph() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_02: isgraph() 0 otherwise",
          isgraph, ref_graph },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_01: islower() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_02: islower() 0 otherwise",
          islower, ref_lower },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_01: isprint() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_02: isprint() 0 otherwise",
          isprint, ref_print },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_01: ispunct() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_02: ispunct() 0 otherwise",
          ispunct, ref_punct },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_01: isspace() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_02: isspace() 0 otherwise",
          isspace, ref_space },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_01: isupper() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_02: isupper() 0 otherwise",
          isupper, ref_upper },
        { "HLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_01: isxdigit() 1 in class",
          "HLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_02: isxdigit() 0 otherwise",
          isxdigit, ref_xdigit },
    };
    size_t i;

    for (i = 0U; i < (sizeof(cases) / sizeof(cases[0])); i++) {
        check_class(&cases[i]);
    }
    check_int("HLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_02: DEL is not printable",
              isprint(0x7f), 0);
    check_int("HLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_02: DEL is not punctuation",
              ispunct(0x7f), 0);
    check_int("HLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_01: DEL is a control",
              iscntrl(0x7f), 1);
    check_case("HLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_01: tolower() of A to Z",
               "HLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_02: tolower() of the rest",
               tolower, 0x41, 32);
    check_case("HLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_01: toupper() of a to z",
               "HLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_02: toupper() of the rest",
               toupper, 0x61, -32);
}

/*
 * TRUE if tm holds the given date and time, its day of the week and of the
 * year, and the members of UTC (tm_isdst 0, tm_gmtoff 0, tm_zone "UTC").
 */
static pok_bool_t tm_is(const struct tm *tm, int year, int mon, int mday,
                        int hour, int min, int sec, int wday, int yday)
{
    return (tm->tm_year == year) && (tm->tm_mon == mon)
        && (tm->tm_mday == mday) && (tm->tm_hour == hour)
        && (tm->tm_min == min) && (tm->tm_sec == sec)
        && (tm->tm_wday == wday) && (tm->tm_yday == yday)
        && (tm->tm_isdst == 0) && (tm->tm_gmtoff == 0)
        && (tm->tm_zone != NULL) && same(tm->tm_zone, "UTC");
}

/* Sets tm to a broken-down time of the test, in UTC. */
static void tm_set(struct tm *tm, int year, int mon, int mday, int hour,
                   int min, int sec)
{
    tm->tm_year = year;
    tm->tm_mon = mon;
    tm->tm_mday = mday;
    tm->tm_hour = hour;
    tm->tm_min = min;
    tm->tm_sec = sec;
    tm->tm_wday = 0;
    tm->tm_yday = 0;
    tm->tm_isdst = 0;
    tm->tm_gmtoff = 0;
    tm->tm_zone = "UTC";
}

/* gmtime(), gmtime_r(), localtime(), localtime_r() and mktime(). */
static void test_time_broken_down(void)
{
    time_t t = 0;
    time_t leap = 951827696;                    /* 2000-02-29 12:34:56 UTC */
    time_t tmax = 67768036191676799;   /* 31 Dec of the year INT_MAX + 1900 */
    time_t tmin = -67768040609740800;  /* 1 Jan of the year INT_MIN + 1900 */
    struct tm tm;
    struct tm *r;

    r = gmtime_r(&t, &tm);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_R_01: gmtime_r() of the Epoch",
               (r == &tm) && tm_is(&tm, 70, 0, 1, 0, 0, 0, 4, 0));
    r = gmtime_r(&leap, &tm);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_R_01: gmtime_r() of a leap day",
               (r == &tm) && tm_is(&tm, 100, 1, 29, 12, 34, 56, 2, 59));
    t = -1;
    r = gmtime_r(&t, &tm);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_R_01: gmtime_r() before the Epoch",
               (r == &tm) && tm_is(&tm, 69, 11, 31, 23, 59, 59, 3, 364));
    t = -2203891200;                            /* 1900-03-01, not leap */
    (void) gmtime_r(&t, &tm);
    check_true("HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01: "
               "1 March 1900", tm_is(&tm, 0, 2, 1, 0, 0, 0, 4, 59));
    t = -62135596800;                           /* 0001-01-01 */
    (void) gmtime_r(&t, &tm);
    check_true("HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01: "
               "1 January of the year 1", tm_is(&tm, -1899, 0, 1, 0, 0, 0, 1,
                                                0));
    r = gmtime_r(&tmax, &tm);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_R_01: the last time that fits",
               (r == &tm) && tm_is(&tm, INT_MAX, 11, 31, 23, 59, 59, 3, 364));
    r = gmtime_r(&tmin, &tm);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_R_01: the first time that fits",
               (r == &tm) && tm_is(&tm, INT_MIN, 0, 1, 0, 0, 0, 4, 0));
    tm.tm_sec = 99;
    errno = 0;
    t = tmax + 1;
    r = gmtime_r(&t, &tm);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_R_02: gmtime_r() of a year after "
               "INT_MAX", (r == NULL) && (errno == EOVERFLOW)
               && (tm.tm_sec == 99));
    errno = 0;
    t = tmin - 1;
    r = gmtime_r(&t, &tm);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_R_02: gmtime_r() of a year before "
               "INT_MIN", (r == NULL) && (errno == EOVERFLOW)
               && (tm.tm_sec == 99));
    errno = 0;
    t = INT64_MAX;
    r = gmtime_r(&t, &tm);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_R_02: gmtime_r() of INT64_MAX",
               (r == NULL) && (errno == EOVERFLOW));

    r = gmtime(&leap);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_01: gmtime() of a leap day",
               (r != NULL) && tm_is(r, 100, 1, 29, 12, 34, 56, 2, 59));
    r = gmtime(&tmax);
    check_true("HLRQ_LIBC_GMTIME_GMTIME_01: gmtime() of the last time",
               (r != NULL) && tm_is(r, INT_MAX, 11, 31, 23, 59, 59, 3, 364));
    errno = 0;
    t = INT64_MIN;
    check_true("HLRQ_LIBC_GMTIME_GMTIME_02: gmtime() of INT64_MIN",
               (gmtime(&t) == NULL) && (errno == EOVERFLOW));

    r = localtime_r(&leap, &tm);
    check_true("HLRQ_LIBC_LOCALTIME_LOCALTIME_R_01: localtime_r() is UTC",
               (r == &tm) && tm_is(&tm, 100, 1, 29, 12, 34, 56, 2, 59));
    errno = 0;
    t = tmax + 1;
    check_true("HLRQ_LIBC_LOCALTIME_LOCALTIME_R_02: localtime_r() of a year "
               "after INT_MAX", (localtime_r(&t, &tm) == NULL)
               && (errno == EOVERFLOW));
    tzname[0] = NULL;
    tzname[1] = NULL;
    r = localtime(&leap);
    check_true("HLRQ_LIBC_LOCALTIME_LOCALTIME_01: localtime() is UTC",
               (r != NULL) && tm_is(r, 100, 1, 29, 12, 34, 56, 2, 59)
               && (tzname[0] != NULL) && same(tzname[0], "UTC")
               && (tzname[1] != NULL) && same(tzname[1], "UTC"));
    errno = 0;
    check_true("HLRQ_LIBC_LOCALTIME_LOCALTIME_02: localtime() of a year "
               "after INT_MAX", (localtime(&t) == NULL)
               && (errno == EOVERFLOW));

    tm_set(&tm, 100, 0, 32, 0, 0, 0);           /* 32 January 2000 */
    tm.tm_isdst = 1;
    tm.tm_zone = NULL;
    tzname[0] = NULL;
    check_int("HLRQ_LIBC_MKTIME_MKTIME_01: mktime() of 32 January",
              mktime(&tm), 949363200);
    check_true("HLRQ_LIBC_MKTIME_MKTIME_01: mktime() sets the members",
               tm_is(&tm, 100, 1, 1, 0, 0, 0, 2, 31) && (tzname[0] != NULL)
               && same(tzname[0], "UTC"));
    tm_set(&tm, 70, 0, 1, 0, 0, -1);            /* the second before 1970 */
    errno = 0;
    check_int("HLRQ_LIBC_MKTIME_MKTIME_01: mktime() of 1969-12-31 23:59:59",
              mktime(&tm), -1);
    check_true("HLRQ_LIBC_MKTIME_MKTIME_01: errno unchanged, members set",
               (errno == 0) && tm_is(&tm, 69, 11, 31, 23, 59, 59, 3, 364));
    tm_set(&tm, 69, 24, 1, 0, 0, 0);            /* month 24 of 1969 */
    check_int("HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01: month 24",
              mktime(&tm), 31536000);
    tm_set(&tm, 100, -1, 1, 0, 0, 0);           /* month -1 of 2000 */
    check_int("HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01: month -1",
              mktime(&tm), 944006400);
    tm_set(&tm, 100, 1, 29, 12, 34, 56);
    check_int("HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01: "
              "mktime() of a leap day", mktime(&tm), leap);
    tm_set(&tm, -1899, 0, 1, 0, 0, 0);
    check_int("HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01: "
              "1 January of the year 1", mktime(&tm), -62135596800);
    tm_set(&tm, INT_MAX, 11, 31, 23, 59, 59);
    check_int("HLRQ_LIBC_MKTIME_MKTIME_01: the last time that fits",
              mktime(&tm), tmax);
    tm_set(&tm, INT_MAX, 12, 1, 0, 0, 0);
    errno = 0;
    check_int("HLRQ_LIBC_MKTIME_MKTIME_02: mktime() of a year after INT_MAX",
              mktime(&tm), -1);
    check_true("HLRQ_LIBC_MKTIME_MKTIME_02: EOVERFLOW, members unchanged",
               (errno == EOVERFLOW) && (tm.tm_mon == 12) && (tm.tm_mday == 1)
               && (tm.tm_year == INT_MAX));
}

// The length of the string of asctime(), with its null byte.
#define TIME_STRING_BYTES 26

// Checks that asctime() refuses a value of a member of a time, which is right
// otherwise.
static void check_wrong_time(const char *name, struct tm *tm, int *member,
                             int value)
{
    const int before = *member;

    *member = value;
    errno = 0;
    check_true(name, (asctime(tm) == NULL) && (errno == EOVERFLOW));
    *member = before;
}

/* The limits of each member of a time for asctime(). */
static void test_time_limits(void)
{
    struct tm tm;

    tm_set(&tm, 100, 1, 29, 12, 34, 56);
    tm.tm_wday = 2;
    check_wrong_time("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the day -1",
                     &tm, &tm.tm_wday, -1);
    check_wrong_time("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the month -1",
                     &tm, &tm.tm_mon, -1);
    check_wrong_time("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the 32nd",
                     &tm, &tm.tm_mday, 32);
    check_wrong_time("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the hour -1",
                     &tm, &tm.tm_hour, -1);
    check_wrong_time("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the hour 24",
                     &tm, &tm.tm_hour, 24);
    check_wrong_time("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the minute "
                     "-1", &tm, &tm.tm_min, -1);
    check_wrong_time("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the minute "
                     "60", &tm, &tm.tm_min, 60);
    check_wrong_time("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the second "
                     "-1", &tm, &tm.tm_sec, -1);
    check_str("  asctime() of the time without a wrong member",
              asctime(&tm), "Tue Feb 29 12:34:56 2000\n");
}

/* asctime(), ctime(), asctime_r(), ctime_r() and difftime(). */
static void test_time_strings(void)
{
    time_t leap = 951827696;                    /* 2000-02-29 12:34:56 UTC */
    time_t t;
    struct tm tm;

    tm_set(&tm, 100, 1, 29, 12, 34, 56);
    tm.tm_wday = 2;
    check_str("HLRQ_LIBC_ASCTIME_ASCTIME_01: asctime() of a leap day",
              asctime(&tm), "Tue Feb 29 12:34:56 2000\n");
    tm_set(&tm, -900, 0, 1, 0, 0, 60);
    tm.tm_wday = 4;
    check_str("HLRQ_LIBC_ASCTIME_ASCTIME_01: asctime() of the year 1000",
              asctime(&tm), "Thu Jan  1 00:00:60 1000\n");
    tm_set(&tm, 8099, 11, 31, 23, 59, 59);
    tm.tm_wday = 5;
    check_str("HLRQ_LIBC_ASCTIME_ASCTIME_01: asctime() of the year 9999",
              asctime(&tm), "Fri Dec 31 23:59:59 9999\n");
    tm.tm_year = 8100;
    errno = 0;
    check_true("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the year 10000",
               (asctime(&tm) == NULL) && (errno == EOVERFLOW));
    tm.tm_year = -901;
    errno = 0;
    check_true("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the year 999",
               (asctime(&tm) == NULL) && (errno == EOVERFLOW));
    tm.tm_year = 100;
    tm.tm_mon = 12;
    errno = 0;
    check_true("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the month 12",
               (asctime(&tm) == NULL) && (errno == EOVERFLOW));
    tm.tm_mon = 0;
    tm.tm_wday = 7;
    errno = 0;
    check_true("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the day 7",
               (asctime(&tm) == NULL) && (errno == EOVERFLOW));
    tm.tm_wday = 0;
    tm.tm_mday = 0;
    errno = 0;
    check_true("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the 0th",
               (asctime(&tm) == NULL) && (errno == EOVERFLOW));
    tm.tm_mday = 1;
    tm.tm_sec = 61;
    errno = 0;
    check_true("HLRQ_LIBC_ASCTIME_ASCTIME_02: asctime() of the second 61",
               (asctime(&tm) == NULL) && (errno == EOVERFLOW));

    check_str("HLRQ_LIBC_CTIME_CTIME_01: ctime() of a leap day",
              ctime(&leap), "Tue Feb 29 12:34:56 2000\n");
    t = 253402300800;                           /* 10000-01-01 */
    errno = 0;
    check_true("HLRQ_LIBC_CTIME_CTIME_02: ctime() of the year 10000",
               (ctime(&t) == NULL) && (errno == EOVERFLOW));
    t = INT64_MAX;
    errno = 0;
    check_true("HLRQ_LIBC_CTIME_CTIME_02: ctime() of INT64_MAX",
               (ctime(&t) == NULL) && (errno == EOVERFLOW));

    // The array of the caller is the only one that they use.
    char own[TIME_STRING_BYTES + 1] = "";
    const char *library;

    own[TIME_STRING_BYTES] = '#';
    library = ctime(&leap);
    tm_set(&tm, 73, 8, 16, 1, 3, 52);
    tm.tm_wday = 0;
    check_true("HLRQ_LIBC_ASCTIME_R_ASCTIME_R_01: asctime_r() returns buf",
               asctime_r(&tm, own) == own);
    check_str("HLRQ_LIBC_ASCTIME_R_ASCTIME_R_01: asctime_r()", own,
              "Sun Sep 16 01:03:52 1973\n");
    check_str("HLRQ_LIBC_ASCTIME_R_ASCTIME_R_01: not in the array of ctime()",
              library, "Tue Feb 29 12:34:56 2000\n");
    check_int("HLRQ_LIBC_ASCTIME_R_ASCTIME_R_01: 26 bytes",
              own[TIME_STRING_BYTES], '#');
    tm.tm_hour = 24;
    errno = 0;
    check_true("HLRQ_LIBC_ASCTIME_R_ASCTIME_R_02: asctime_r() of the hour 24",
               (asctime_r(&tm, own) == NULL) && (errno == EOVERFLOW));
    check_str("  the array is as before", own, "Sun Sep 16 01:03:52 1973\n");
    check_true("HLRQ_LIBC_CTIME_R_CTIME_R_01: ctime_r() returns buf",
               ctime_r(&leap, own) == own);
    check_str("HLRQ_LIBC_CTIME_R_CTIME_R_01: ctime_r()", own,
              "Tue Feb 29 12:34:56 2000\n");
    t = 253402300800;                           /* 10000-01-01 */
    errno = 0;
    check_true("HLRQ_LIBC_CTIME_R_CTIME_R_02: ctime_r() of the year 10000",
               (ctime_r(&t, own) == NULL) && (errno == EOVERFLOW));
    t = INT64_MAX;
    errno = 0;
    check_true("HLRQ_LIBC_CTIME_R_CTIME_R_02: ctime_r() of INT64_MAX",
               (ctime_r(&t, own) == NULL) && (errno == EOVERFLOW));

    check_int("HLRQ_LIBC_DIFFTIME_DIFFTIME_01: difftime(10, 4)",
              (int64_t) difftime(10, 4), 6);
    check_int("HLRQ_LIBC_DIFFTIME_DIFFTIME_01: difftime(4, 10)",
              (int64_t) difftime(4, 10), -6);
}

/* Nanoseconds in a second and in a microsecond. */
#define NSECS_PER_SEC 1000000000
#define NSECS_PER_USEC 1000

/* The time of a clock in nanoseconds, or -1 after an error. */
static int64_t time_of_clock(clockid_t clock_id)
{
    struct timespec ts;
    int64_t time_ns = -1;

    if (clock_gettime(clock_id, &ts) == 0) {
        time_ns = ((int64_t) ts.tv_sec * NSECS_PER_SEC) + ts.tv_nsec;
    }
    return time_ns;
}

/* The clocks: time(), clock(), clock_gettime(), clock_getres(), tzset(). */
static void test_time_clocks(void)
{
    time_t now;
    time_t stored = 0;
    struct timespec ts;
    struct timespec mono0;
    struct timespec mono1;
    clock_t c0;
    clock_t c1;
    int64_t before;
    int64_t after;
    int32_t i;
    volatile int32_t spin = 0;
    int ret;
    int ret2;

    now = time(&stored);
    check_true("HLRQ_LIBC_TIME_TIME_01: time() returns and stores the time",
               (now == stored) && (now > 0));
    /* The real-time clock gives the calendar time, as time() does. */
    ret = clock_gettime(CLOCK_REALTIME, &ts);
    check_true("HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_01: CLOCK_REALTIME is "
               "the calendar time", (ret == 0) && (ts.tv_sec >= (now - 1))
               && (ts.tv_sec <= (now + 1)) && (ts.tv_nsec >= 0)
               && (ts.tv_nsec < 1000000000));
    /* The monotonic clock gives the time since the start, which grows. */
    ret = clock_gettime(CLOCK_MONOTONIC, &mono0);
    ret2 = clock_gettime(CLOCK_MONOTONIC, &mono1);
    check_true("HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_01: CLOCK_MONOTONIC is "
               "the time since the start",
               (ret == 0) && (ret2 == 0) && (mono0.tv_sec < 3600)
               && ((mono1.tv_sec > mono0.tv_sec)
                   || ((mono1.tv_sec == mono0.tv_sec)
                       && (mono1.tv_nsec >= mono0.tv_nsec))));
    errno = 0;
    check_int("HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_02: another clock",
              clock_gettime((clockid_t) 3, &ts), -1);
    check_int("HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_02: EINVAL", errno,
              EINVAL);

    ts.tv_sec = 5;
    ts.tv_nsec = 5;
    ret = clock_getres(CLOCK_REALTIME, &ts);
    check_true("HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01: CLOCK_REALTIME, 1 ns",
               (ret == 0) && (ts.tv_sec == 0) && (ts.tv_nsec == 1));
    ts.tv_nsec = 5;
    ret = clock_getres(CLOCK_MONOTONIC, &ts);
    check_true("HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01: CLOCK_MONOTONIC, "
               "1 ns", (ret == 0) && (ts.tv_sec == 0) && (ts.tv_nsec == 1));
    check_int("HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01: a null pointer",
              clock_getres(CLOCK_MONOTONIC, NULL), 0);
    errno = 0;
    ts.tv_nsec = 5;
    ret = clock_getres((clockid_t) 3, &ts);
    check_true("HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_02: another clock",
               (ret == -1) && (errno == EINVAL) && (ts.tv_nsec == 5));

    now = time(NULL);
    ret = timespec_get(&ts, TIME_UTC);
    check_true("HLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_01: TIME_UTC",
               (ret == TIME_UTC) && (ts.tv_sec >= (now - 1))
               && (ts.tv_sec <= (now + 1)));
    check_int("HLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_02: another base",
              timespec_get(&ts, 0), 0);

    /*
     * clock() gives the time of the clock of the processor time, cut to whole
     * microseconds. So it is called between two readings of this clock: how
     * long the calls take doesn't matter. (tests/threads checks what the clock
     * counts.)
     */
    before = time_of_clock(CLOCK_PROCESS_CPUTIME_ID);
    c0 = clock();
    after = time_of_clock(CLOCK_PROCESS_CPUTIME_ID);
    check_true("HLRQ_LIBC_CLOCK_CLOCK_01: clock() is the processor time in "
               "microseconds", (CLOCKS_PER_SEC == 1000000) && (before >= 0)
               && ((int64_t) c0 >= (before / NSECS_PER_USEC))
               && ((int64_t) c0 <= (after / NSECS_PER_USEC)));
    check_true("SRQ_LIBC_TIME_024: not more than the time since the start",
               after <= time_of_clock(CLOCK_MONOTONIC));
    for (i = 0; i < 100000; i++) {
        spin = spin + 1;
    }
    c1 = clock();
    check_true("HLRQ_LIBC_CLOCK_CLOCK_01: clock() goes on", c1 > c0);

    tzname[0] = NULL;
    tzname[1] = NULL;
    tzset();
    check_true("HLRQ_LIBC_TZSET_TZSET_01: tzname is UTC",
               (tzname[0] != NULL) && same(tzname[0], "UTC")
               && (tzname[1] != NULL) && same(tzname[1], "UTC"));
}

/* Checks the output of strftime() for a format. */
static void check_strftime(const char *name, const char *format,
                           const struct tm *tm, const char *want)
{
    char buf[64];
    size_t n;
    size_t len = 0U;

    while (want[len] != '\0') {
        len++;
    }
    n = strftime(buf, sizeof(buf), format, tm);
    if (n == len) {
        check_str(name, buf, want);
    } else {
        check_int(name, (int64_t) n, (int64_t) len);
    }
}

/* strftime() and its conversions. */
static void test_strftime(void)
{
    static char big[1100];
    struct tm tm;
    struct tm leap;
    time_t t;
    size_t n;

    t = 951827696;                              /* 2000-02-29 12:34:56 UTC */
    (void) gmtime_r(&t, &leap);
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_01: numbers and names",
                   "%Y-%m-%d %H:%M:%S %a %b %j %%", &leap,
                   "2000-02-29 12:34:56 Tue Feb 060 %");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_FORMAT_01: composite conversions",
                   "%F %T|%D|%e|%y|%C|%u|%w", &leap,
                   "2000-02-29 12:34:56|02/29/00|29|00|20|2|2");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_01: 12-hour clock, names",
                   "%I %p|%A %B|%h|%R", &leap,
                   "12 PM|Tuesday February|Feb|12:34");
    check_strftime("HLRQ_LIBC_STRFTIME_ISO_WEEK_01: ISO week",
                   "%G-W%V-%u|%U|%W", &leap, "2000-W09-2|09|09");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_01: %z %Z %n %t",
                   "%z|%Z|%n|%t", &leap, "+0000|UTC|\n|\t");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_05: %s",
                   "%s", &leap, "951827696");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_06: %z and %Z",
                   "%z|%Z", &leap, "+0000|UTC");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_02: %d is no "
                   "format", "%d", &leap, "29");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_01: %a", "%a", &leap,
                   "Tue");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_01: %A", "%A", &leap,
                   "Tuesday");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_01: %j", "%j", &leap,
                   "060");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_04: %Y with flags",
                   "%+4Y|%+5Y|%05Y|%6Y|%+Y", &leap,
                   "2000|+2000|02000|002000|2000");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_02: %C with flags",
                   "%C|%+C|%+3C|%04C", &leap, "20|20|+20|0020");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_03: %F with flags",
                   "%+F|%+10F|%+12F|%011F", &leap,
                   "2000-02-29|2000-02-29|+02000-02-29|02000-02-29");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_04: %G with flags",
                   "%+5G|%06G", &leap, "+2000|002000");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_FORMAT_01: E and O ignored",
                   "%EY|%Od|%OH|%Ec", &leap,
                   "2000|29|12|Tue Feb 29 12:34:56 2000");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_07: undefined conversion",
                   "%Q", &leap, "??");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_FORMAT_03: format ends after %",
                   "ab%", &leap, "ab");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_FORMAT_03: ends after the width",
                   "ab%+5", &leap, "ab");

    tm = leap;
    tm.tm_year = -1901;                         /* the year -1 */
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01: a negative year",
                   "%Y|%+5Y|%C|%y", &tm, "-1|-0001|00|99");
    tm.tm_year = 12345 - 1900;
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_01: the year 12345",
                   "%Y|%+Y|%C|%+C", &tm, "12345|+12345|123|+123");
    tm.tm_year = 99 - 1900;
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_DIGITS_01: the year 99",
                   "%Y|%C|%y", &tm, "99|00|99");

    tm = leap;
    tm.tm_gmtoff = 19800;
    tm.tm_zone = NULL;
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01: +5:30, no name",
                   "%z|%Z", &tm, "+0530|");
    tm.tm_gmtoff = -3600;
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_01: -1:00",
                   "%z", &tm, "-0100");
    tm.tm_isdst = -1;
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_02: tm_isdst -1",
                   "%z", &tm, "");

    tm = leap;
    tm.tm_hour = 0;
    tm.tm_mday = 3;
    tm.tm_yday = 0;
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_01: midnight, the 3rd",
                   "%I %p|%e|%j", &tm, "12 AM| 3|001");
    tm.tm_hour = 13;
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_CONVERT_01: 1 PM",
                   "%I %p", &tm, "01 PM");
    tm.tm_wday = 9;
    tm.tm_mon = -1;
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_PRINT_NAME_02: names out of "
                   "range", "%a|%b", &tm, "?|?");

    t = 1609632309;                     /* 2021-01-03 00:05:09 UTC, Sunday */
    (void) gmtime_r(&t, &tm);
    check_strftime("HLRQ_LIBC_STRFTIME_ISO_WEEK_01: ISO year before",
                   "%G-W%V-%u|%g|%U|%W|%e|%I %p", &tm,
                   "2020-W53-7|20|01|00| 3|12 AM");
    check_strftime("HLRQ_LIBC_STRFTIME_TIME_COMPOSITE_FORMAT_01: %c %r %x "
                   "%X", "%c|%r|%x|%X", &tm,
                   "Sun Jan  3 00:05:09 2021|12:05:09 AM|01/03/21|00:05:09");
    t = 1230595141;                     /* 2008-12-29 23:59:01 UTC, Monday */
    (void) gmtime_r(&t, &tm);
    check_strftime("HLRQ_LIBC_STRFTIME_ISO_WEEK_01: ISO year after",
                   "%G-W%V-%u|%g|%U|%W|%e|%I %p", &tm,
                   "2009-W01-1|09|52|52|29|11 PM");
    t = 1609372800;                             /* 2020-12-31, Thursday */
    (void) gmtime_r(&t, &tm);
    check_strftime("HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01: 53 weeks, "
                   "Thursday", "%G-W%V-%u", &tm, "2020-W53-4");
    t = 1104537600;                             /* 2005-01-01, Saturday */
    (void) gmtime_r(&t, &tm);
    check_strftime("HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_01: 53 weeks, leap "
                   "Wednesday", "%G-W%V-%u", &tm, "2004-W53-6");
    t = 1072915200;                             /* 2004-01-01, Thursday */
    (void) gmtime_r(&t, &tm);
    check_strftime("HLRQ_LIBC_STRFTIME_ISO_WEEK_01: week 1 of 53",
                   "%G-W%V-%u", &tm, "2004-W01-4");
    t = 1230595141;                     /* 2008-12-29, Monday: 2009-W01 */
    (void) gmtime_r(&t, &tm);
    check_strftime("HLRQ_LIBC_STRFTIME_ISO_WEEKS_IN_YEAR_02: 52 weeks in 2008",
                   "%V", &tm, "01");

    errno = 0;
    check_int("HLRQ_LIBC_STRFTIME_STRFTIME_02: too small",
              (int64_t) strftime(big, 4, "%Y-%m-%d", &leap), 0);
    check_int("HLRQ_LIBC_STRFTIME_STRFTIME_02: ERANGE", errno, ERANGE);
    errno = 0;
    check_int("HLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_02: text too long",
              (int64_t) strftime(big, 4, "abcdef", &leap), 0);
    check_int("HLRQ_LIBC_STRFTIME_STRFTIME_02: maxsize 0",
              (int64_t) strftime(big, 0, "", &leap), 0);
    check_int("HLRQ_LIBC_STRFTIME_TIME_PRINT_STRING_02: name too long",
              (int64_t) strftime(big, 5, "%A", &leap), 0);
    check_int("HLRQ_LIBC_STRFTIME_TIME_PRINT_NUMBER_02: number too long",
              (int64_t) strftime(big, 4, "%Y", &leap), 0);
    check_int("HLRQ_LIBC_STRFTIME_TIME_PRINT_CHAR_01: text that fits",
              (int64_t) strftime(big, 3, "ab", &leap), 2);
    check_int("HLRQ_LIBC_STRFTIME_TIME_FORMAT_02: no room after the text",
              (int64_t) strftime(big, 3, "ab%Y", &leap), 0);
    check_int("HLRQ_LIBC_STRFTIME_TIME_PRINT_YEAR_02: no room for the year",
              (int64_t) strftime(big, 5, "%+5Y", &leap), 0);
    check_int("HLRQ_LIBC_STRFTIME_TIME_PRINT_ZONE_03: no room for %z",
              (int64_t) strftime(big, 5, "%z", &leap), 0);
    errno = 0;
    check_int("HLRQ_LIBC_STRFTIME_STRFTIME_01: exact fit",
              (int64_t) strftime(big, 5, "%Y", &leap), 4);
    check_true("HLRQ_LIBC_STRFTIME_STRFTIME_01: errno unchanged",
               (errno == 0) && same(big, "2000"));
    check_int("HLRQ_LIBC_STRFTIME_STRFTIME_01: empty format",
              (int64_t) strftime(big, 1, "", &leap), 0);
    n = strftime(big, sizeof(big), "%+99999Y", &leap);
    check_true("HLRQ_LIBC_STRFTIME_TIME_FORMAT_01: width TIME_MAX_WIDTH",
               (n == 1000U) && (big[0] == '+') && (big[1] == '0')
               && same(&big[996], "2000"));
    tzname[0] = NULL;
    (void) strftime(big, sizeof(big), "%Y", &leap);
    check_true("HLRQ_LIBC_STRFTIME_STRFTIME_01: tzname set",
               (tzname[0] != NULL) && same(tzname[0], "UTC"));
}

static void test_time(void)
{
    test_time_broken_down();
    test_time_strings();
    test_time_limits();
    test_time_clocks();
    test_strftime();
    /* The process ERRNO checks the errno of main, ERANGE. */
    errno = ERANGE;
}

/* Whether setlocale(category, locale) returns the name "C". */
static pok_bool_t locale_gives_c(int category, const char *locale)
{
    const char *name = setlocale(category, locale);

    return (name != NULL) && same(name, "C");
}

static void test_setlocale(void)
{
    /* The categories of a locale. */
    static const int categories[] = {
        LC_ALL, LC_COLLATE, LC_CTYPE, LC_MESSAGES, LC_MONETARY, LC_NUMERIC,
        LC_TIME
    };
    const size_t count = sizeof(categories) / sizeof(categories[0]);
    /* Names of locales that don't exist. */
    static const char *const unknown[] = {
        "c", "posix", "C.UTF-8", "en_US", "POSIX ", " C", "CC"
    };
    pok_bool_t ok;
    pok_bool_t distinct = TRUE;
    size_t i;
    size_t j;

    for (i = 0U; i < count; i++) {
        for (j = i + 1U; j < count; j++) {
            if (categories[i] == categories[j]) {
                distinct = FALSE;
            }
        }
    }
    check_true("<locale.h>: the LC_ categories are distinct", distinct);

    ok = TRUE;
    for (i = 0U; i < count; i++) {
        ok = ok && locale_gives_c(categories[i], NULL);
    }
    check_true("HLRQ_LIBC_SETLOCALE_SETLOCALE_01: query of each category",
               ok);

    ok = TRUE;
    for (i = 0U; i < count; i++) {
        ok = ok && locale_gives_c(categories[i], "C")
             && locale_gives_c(categories[i], "POSIX")
             && locale_gives_c(categories[i], "");
    }
    check_true("HLRQ_LIBC_SETLOCALE_SETLOCALE_02: C, POSIX and \"\" "
               "select C", ok);
    check_true("HLRQ_LIBC_SETLOCALE_SETLOCALE_02: the name of a query "
               "restores the locale",
               locale_gives_c(LC_ALL, setlocale(LC_ALL, NULL)));

    check_true("HLRQ_LIBC_SETLOCALE_SETLOCALE_03: category -1",
               setlocale(-1, NULL) == NULL);
    check_true("HLRQ_LIBC_SETLOCALE_SETLOCALE_03: category after LC_ALL",
               setlocale(LC_ALL + 1, "C") == NULL);
    check_true("HLRQ_LIBC_SETLOCALE_SETLOCALE_03: category INT_MAX",
               setlocale(INT_MAX, "POSIX") == NULL);
    check_true("HLRQ_LIBC_SETLOCALE_SETLOCALE_03: category INT_MIN",
               setlocale(INT_MIN, "") == NULL);

    ok = TRUE;
    for (i = 0U; i < count; i++) {
        for (j = 0U; j < (sizeof(unknown) / sizeof(unknown[0])); j++) {
            ok = ok && (setlocale(categories[i], unknown[j]) == NULL);
        }
    }
    check_true("HLRQ_LIBC_SETLOCALE_SETLOCALE_04: unknown names", ok);
    check_true("HLRQ_LIBC_SETLOCALE_SETLOCALE_04: the locale stays C",
               locale_gives_c(LC_ALL, NULL)
               && locale_gives_c(LC_NUMERIC, NULL));
}

/* Whether a member of struct lconv is the empty string. */
static pok_bool_t lconv_empty(const char *s)
{
    return (s != NULL) && same(s, "");
}

static pok_bool_t lconv_numbers_unavailable(const struct lconv *lc)
{
    return (lc->int_frac_digits == CHAR_MAX)
           && (lc->frac_digits == CHAR_MAX)
           && (lc->p_cs_precedes == CHAR_MAX)
           && (lc->p_sep_by_space == CHAR_MAX)
           && (lc->n_cs_precedes == CHAR_MAX)
           && (lc->n_sep_by_space == CHAR_MAX)
           && (lc->p_sign_posn == CHAR_MAX)
           && (lc->n_sign_posn == CHAR_MAX)
           && (lc->int_p_cs_precedes == CHAR_MAX)
           && (lc->int_p_sep_by_space == CHAR_MAX)
           && (lc->int_n_cs_precedes == CHAR_MAX)
           && (lc->int_n_sep_by_space == CHAR_MAX)
           && (lc->int_p_sign_posn == CHAR_MAX)
           && (lc->int_n_sign_posn == CHAR_MAX);
}

static void test_localeconv(void)
{
    const struct lconv *lc = localeconv();
    pok_bool_t ok;

    check_true("HLRQ_LIBC_LOCALECONV_LOCALECONV_01: a structure",
               lc != NULL);
    if (lc != NULL) {
        check_str("HLRQ_LIBC_LOCALECONV_LOCALECONV_01: decimal_point",
                  lc->decimal_point, ".");
        check_true("HLRQ_LIBC_LOCALECONV_LOCALECONV_01: empty strings",
                   lconv_empty(lc->thousands_sep)
                   && lconv_empty(lc->grouping)
                   && lconv_empty(lc->int_curr_symbol)
                   && lconv_empty(lc->currency_symbol)
                   && lconv_empty(lc->mon_decimal_point)
                   && lconv_empty(lc->mon_thousands_sep)
                   && lconv_empty(lc->mon_grouping)
                   && lconv_empty(lc->positive_sign)
                   && lconv_empty(lc->negative_sign));
        check_true("HLRQ_LIBC_LOCALECONV_LOCALECONV_01: numbers CHAR_MAX",
                   lconv_numbers_unavailable(lc));
    }
    /* setlocale() may invalidate lc: the checks use a new structure. */
    ok = locale_gives_c(LC_ALL, "POSIX");
    lc = localeconv();
    check_true("HLRQ_LIBC_LOCALECONV_LOCALECONV_01: the same after "
               "setlocale()",
               ok && (lc != NULL) && (lc->decimal_point != NULL)
               && same(lc->decimal_point, ".")
               && lconv_empty(lc->currency_symbol)
               && lconv_numbers_unavailable(lc));
}

static void test_locale(void)
{
    test_setlocale();
    test_localeconv();
}

/* The HLRs of setjmp() and longjmp(), which each architecture has. */
#if defined(__aarch64__)
#define HLR_SETJMP_01 "HLRQ_LIBC_ARM64_SETJMP_01"
#define HLR_LONGJMP_01 "HLRQ_LIBC_ARM64_LONGJMP_01"
#define HLR_LONGJMP_02 "HLRQ_LIBC_ARM64_LONGJMP_02"
#else
#define HLR_SETJMP_01 "HLRQ_LIBC_X86_64_SETJMP_01"
#define HLR_LONGJMP_01 "HLRQ_LIBC_X86_64_LONGJMP_01"
#define HLR_LONGJMP_02 "HLRQ_LIBC_X86_64_LONGJMP_02"
#endif

/* The number of jumps of test_setjmp(). */
#define JUMPS 5

/* The value of a variable of test_setjmp() that no jump changes. */
#define JUMP_KEPT 12345

/* The jump buffer of the checks of setjmp() and longjmp(). */
static jmp_buf jump_env;

/* Calls longjmp() with jump_env and val. */
static void jump_back(int val)
{
    longjmp(jump_env, val);
}

/* Calls longjmp() through jump_back(), two calls below its caller. */
static void jump_from(int val)
{
    jump_back(val);
}

/*
 * MISRA C:2025 Rule 21.4 deviation (this function): it checks setjmp() and
 * longjmp().
 */
static void test_setjmp(void)
{
    /* The values given to longjmp(), and the values that setjmp() is to
     * return for them. */
    static const int vals[JUMPS] = { 7, 0, -1, INT_MIN, INT_MAX };
    static const int wants[JUMPS] = { 7, 1, -1, INT_MIN, INT_MAX };
    static const char *const names[JUMPS] = {
        HLR_LONGJMP_01 ": 7 from two calls below",
        HLR_LONGJMP_02 ": 0 gives 1",
        HLR_LONGJMP_01 ": -1",
        HLR_LONGJMP_01 ": INT_MIN",
        HLR_LONGJMP_01 ": INT_MAX from the same function",
    };
    /* Changed between setjmp() and longjmp(), so volatile. */
    volatile int32_t step = 0;
    /* Not changed after setjmp(): it keeps its value. */
    int32_t kept = JUMP_KEPT;
    int got;

    switch (setjmp(jump_env)) {
        case 0:
            got = 0;
            break;
        case 1:
            got = 1;
            break;
        case 7:
            got = 7;
            break;
        case -1:
            got = -1;
            break;
        case INT_MIN:
            got = INT_MIN;
            break;
        case INT_MAX:
            got = INT_MAX;
            break;
        default:
            got = -2;
            break;
    }
    if (step == 0) {
        check_int(HLR_SETJMP_01 ": 0 when called", got, 0);
    } else {
        check_int(names[step - 1], got, wants[step - 1]);
    }
    step++;
    if (step < JUMPS) {
        jump_from(vals[step - 1]);
    } else if (step == JUMPS) {
        longjmp(jump_env, vals[step - 1]);
    } else {
        check_int(HLR_LONGJMP_01 ": the jumps", step, JUMPS + 1);
        check_int(HLR_LONGJMP_01 ": a variable that is not changed",
                  kept, JUMP_KEPT);
    }
}

/*
 * The macros and types of the profile: <unistd.h>, <sys/types.h>,
 * <limits.h>, and the macros of the compilation environment.
 */
static void test_profile(void)
{
    static const char high_byte[] = "\xff";

    check_int("SRQ_LIBC_UNISTD_001: _POSIX_VERSION is 202405L",
              _POSIX_VERSION, 202405L);
    check_int("SRQ_LIBC_UNISTD_001: _POSIX_SUBPROFILE is 1",
              _POSIX_SUBPROFILE, 1);
    check_int("SRQ_LIBC_UNISTD_002: _POSIX_MONOTONIC_CLOCK is 202405L",
              _POSIX_MONOTONIC_CLOCK, 202405L);
    check_int("SRQ_LIBC_UNISTD_004: _POSIX_THREAD_PRIORITY_SCHEDULING",
              _POSIX_THREAD_PRIORITY_SCHEDULING, 202405L);
    check_int("SRQ_LIBC_UNISTD_011: _POSIX_CLOCK_SELECTION",
              _POSIX_CLOCK_SELECTION, 202405L);
    check_int("SRQ_LIBC_UNISTD_011: _POSIX_THREAD_ATTR_STACKADDR",
              _POSIX_THREAD_ATTR_STACKADDR, 202405L);
    check_int("SRQ_LIBC_UNISTD_011: _POSIX_THREAD_ATTR_STACKSIZE",
              _POSIX_THREAD_ATTR_STACKSIZE, 202405L);
    check_true("SRQ_LIBC_UNISTD_003: ssize_t is a 64-bit signed integer",
               (sizeof(ssize_t) == sizeof(int64_t)) && ((ssize_t) -1 < 0));
    check_true("SRQ_LIBC_UNISTD_003: time_t and clock_t have 64 bits",
               (sizeof(time_t) == sizeof(int64_t)) &&
               (sizeof(clock_t) == sizeof(int64_t)));
    check_true("SRQ_LIBC_UNISTD_003: clockid_t has 32 bits, size_t 64",
               (sizeof(clockid_t) == sizeof(int32_t)) &&
               (sizeof(size_t) == sizeof(uint64_t)));
    check_true("SRQ_LIBC_UNISTD_003: intptr_t holds a pointer",
               sizeof(intptr_t) == sizeof(void *));
    check_int("SRQ_LIBC_LIMITS_001: SSIZE_MAX is LLONG_MAX", SSIZE_MAX,
              LLONG_MAX);
    check_int("SRQ_LIBC_LIMITS_001: _POSIX_CLOCKRES_MIN is 20000000",
              _POSIX_CLOCKRES_MIN, 20000000);
    check_int("SRQ_LIBC_LIMITS_001: _POSIX_SSIZE_MAX is 32767",
              _POSIX_SSIZE_MAX, 32767);
    check_int("SRQ_LIBC_LIMITS_001: _POSIX_THREAD_THREADS_MAX is 64",
              _POSIX_THREAD_THREADS_MAX, 64);
    check_int("SRQ_LIBC_LIMITS_001: _POSIX_THREAD_KEYS_MAX is 128",
              _POSIX_THREAD_KEYS_MAX, 128);
    check_int("SRQ_LIBC_LIMITS_001: _POSIX_THREAD_DESTRUCTOR_ITERATIONS is 4",
              _POSIX_THREAD_DESTRUCTOR_ITERATIONS, 4);
    check_int("SRQ_LIBC_LIMITS_001: _POSIX_TZNAME_MAX is 6",
              _POSIX_TZNAME_MAX, 6);
    check_int("SRQ_LIBC_LIMITS_002: NL_ARGMAX is 32", NL_ARGMAX, 32);
    check_int("SRQ_LIBC_LIMITS_003: TZNAME_MAX is 6", TZNAME_MAX, 6);
    check_int("SRQ_LIBC_LIMITS_004: CHAR_MIN is -128", CHAR_MIN, -128);
    check_int("SRQ_LIBC_LIMITS_004: CHAR_MAX is 127", CHAR_MAX, 127);
    check_int("SRQ_LIBC_LIMITS_004: a char of 0xff is -1", *high_byte, -1);
#if defined(__STDC_NO_COMPLEX__) && defined(__STDC_NO_THREADS__)
    check_int("SRQ_LIBC_GEN_007: __STDC_NO_COMPLEX__ is 1",
              __STDC_NO_COMPLEX__, 1);
    check_int("SRQ_LIBC_GEN_007: __STDC_NO_THREADS__ is 1",
              __STDC_NO_THREADS__, 1);
#else
    check_true("SRQ_LIBC_GEN_007: __STDC_NO_COMPLEX__, __STDC_NO_THREADS__",
               FALSE);
#endif
}

static void test_strerror(void)
{
    char buf[64];
    int ret;

    check_str("HLRQ_LIBC_STRERROR_STRERROR_01: strerror(EDOM)",
              strerror(EDOM), "Argument outside the domain of the function");
    check_str("HLRQ_LIBC_STRERROR_STRERROR_01: strerror(EWOULDBLOCK)",
              strerror(EWOULDBLOCK), "Resource busy, try again later");
    check_str("HLRQ_LIBC_STRERROR_STRERROR_01: strerror(ENOTRECOVERABLE)",
              strerror(ENOTRECOVERABLE), "State cannot be recovered");
    check_str("HLRQ_LIBC_STRERROR_STRERROR_02: strerror(0)", strerror(0),
              "No error");
    check_str("HLRQ_LIBC_STRERROR_STRERROR_03: strerror(41), no message",
              strerror(41), "Unknown error 41");
    check_str("HLRQ_LIBC_STRERROR_STRERROR_03: strerror(132)", strerror(132),
              "Unknown error 132");
    check_str("HLRQ_LIBC_STRERROR_STRERROR_03: strerror(-5)", strerror(-5),
              "Unknown error -5");
    check_str("HLRQ_LIBC_STRERROR_STRERROR_03: strerror(INT_MIN)",
              strerror(-2147483647 - 1), "Unknown error -2147483648");
    check_str("HLRQ_LIBC_STRERROR_STRERROR_03: strerror(INT_MAX)",
              strerror(2147483647), "Unknown error 2147483647");

    ret = strerror_r(ENOENT, buf, sizeof(buf));
    check_int("HLRQ_LIBC_STRERROR_STRERROR_R_01: strerror_r(ENOENT) returns",
              ret, 0);
    check_str("HLRQ_LIBC_STRERROR_STRERROR_R_04: strerror_r(ENOENT)", buf,
              "File or directory not found");
    ret = strerror_r(EIO, buf, 23U);
    check_int("HLRQ_LIBC_STRERROR_STRERROR_R_01: strerror_r exact fit",
              ret, 0);
    check_str("HLRQ_LIBC_STRERROR_STRERROR_R_01: strerror_r exact fit text",
              buf, "Input or output failed");
    ret = strerror_r(EIO, buf, 22U);
    check_int("HLRQ_LIBC_STRERROR_STRERROR_R_02: strerror_r one byte short",
              ret, ERANGE);
    check_str("HLRQ_LIBC_STRERROR_STRERROR_R_02: strerror_r cut text", buf,
              "Input or output faile");
    ret = strerror_r(EIO, buf, 1U);
    check_int("HLRQ_LIBC_STRERROR_STRERROR_R_02: strerror_r size 1", ret,
              ERANGE);
    check_str("HLRQ_LIBC_STRERROR_STRERROR_R_02: strerror_r size 1 text", buf,
              "");
    buf[0] = 'x';
    buf[1] = '\0';
    ret = strerror_r(EIO, buf, 0U);
    check_int("HLRQ_LIBC_STRERROR_STRERROR_R_03: strerror_r size 0", ret,
              ERANGE);
    check_str("HLRQ_LIBC_STRERROR_STRERROR_R_03: strerror_r stores nothing",
              buf, "x");
    (void) strerror_r(0, buf, sizeof(buf));
    check_str("HLRQ_LIBC_STRERROR_STRERROR_R_05: strerror_r(0)", buf,
              "No error");
    (void) strerror_r(-1, buf, sizeof(buf));
    check_str("HLRQ_LIBC_STRERROR_STRERROR_R_06: strerror_r(-1)", buf,
              "Unknown error -1");
    ret = strerror_r(-1, buf, 10U);
    check_int("HLRQ_LIBC_STRERROR_STRERROR_R_02: strerror_r(-1) cut", ret,
              ERANGE);
    check_str("HLRQ_LIBC_STRERROR_STRERROR_R_02: strerror_r(-1) cut text",
              buf, "Unknown e");
}

static void test_errno(void)
{
    check_int("HLRQ_LIBC_ERRNO___ERRNO_INIT_01: errno of main is 0 at start",
              errno, 0);
    errno = ERANGE;
    check_int("HLRQ_LIBC_ERRNO___ERRNO_LOCATION_01: errno keeps a value",
              errno, ERANGE);
    main_errno = &errno;
    test_strerror();
    check_int("HLRQ_LIBC_STRERROR_STRERROR_01: errno unchanged by strerror",
              errno, ERANGE);
    check_true("errno numbers: EWOULDBLOCK is EAGAIN, EOPNOTSUPP is ENOTSUP",
               (EWOULDBLOCK == EAGAIN) && (EOPNOTSUPP == ENOTSUP));
    check_true("errno numbers: EDOM, EILSEQ, ERANGE differ and are positive",
               (EDOM > 0) && (EILSEQ > 0) && (ERANGE > 0) &&
               (EDOM != EILSEQ) && (EDOM != ERANGE) && (EILSEQ != ERANGE));
}

/* The number of application errors that the error handler has checked. */
static int32_t bad_pointers;

/*
 * The error handler: each error must be the application error of free() or
 * realloc() of memory that malloc() didn't give.
 */
static void error_handler(void)
{
    static const char expected[] =
        "free() or realloc() of memory that malloc() didn't give";
    const size_t length = sizeof(expected) - 1U;
    ERROR_STATUS_TYPE es;
    RETURN_CODE_TYPE ret = NO_ERROR;

    while (ret == NO_ERROR) {
        GET_ERROR_STATUS(&es, &ret);
        if (ret == NO_ERROR) {
            check_true("HLRQ_LIBC_MALLOC_BAD_POINTER_01: application error",
                       (es.ERROR_CODE == APPLICATION_ERROR) &&
                       (es.LENGTH == (MESSAGE_SIZE_TYPE) length) &&
                       same_bytes((const char *) es.MESSAGE, expected,
                                  length));
            bad_pointers++;
        }
    }
    STOP_SELF();
}

/*
 * The process ERRNO: its errno is not that of the main process. It also
 * frees memory that malloc() didn't give, which the error handler checks.
 */
static void errno_process(void)
{
    int local = 0;
    char *p;
    RETURN_CODE_TYPE ret;

    check_int("HLRQ_LIBC_ERRNO___ERRNO_INIT_01: errno of ERRNO is 0 at start",
              errno, 0);
    check_true("HLRQ_LIBC_ERRNO___ERRNO_LOCATION_01: ERRNO has its own errno",
               &errno != main_errno);
    errno = EDOM;
    check_int("HLRQ_LIBC_ERRNO___ERRNO_LOCATION_01: errno of ERRNO is set",
              errno, EDOM);
    check_int("HLRQ_LIBC_ERRNO___ERRNO_LOCATION_01: errno of main unchanged",
              *main_errno, ERANGE);
    p = malloc(16U);
    free(&local);
    check_int("HLRQ_LIBC_MALLOC_FREE_03: free() of a bad pointer reported",
              bad_pointers, 1);
    free(p);
    free(p);
    check_int("HLRQ_LIBC_MALLOC_FREE_03: free() twice reported",
              bad_pointers, 2);
    check_true("HLRQ_LIBC_MALLOC_REALLOC_05: realloc() of a bad pointer",
               realloc(&local, 32U) == NULL);
    check_int("HLRQ_LIBC_MALLOC_REALLOC_05: realloc() reported",
              bad_pointers, 3);
    TIMED_WAIT(DONE_WAIT, &ret);
    check_int("TIMED_WAIT() before the DONE line", ret, NO_ERROR);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

void main(void)
{
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = 8192,
        .BASE_PRIORITY = 10,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) errno_process,
        .NAME = "ERRNO",
    };

    test_errno();
    test_string();
    test_memory();
    test_string_hlr();
    test_stdlib();
    test_rand_r();
    test_malloc();
    test_inttypes();
    test_strtod();
    test_printf();
    test_rounding();
    test_scanf();
    test_stdio();
    test_ctype();
    test_time();
    test_locale();
    test_setjmp();
    test_profile();
    fails += lang_test();
    fails += mem_test();
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, 8192, &ret);
    check_int("CREATE_ERROR_HANDLER()", ret, NO_ERROR);
    CREATE_PROCESS(&attrs, &pid, &ret);
    check_int("CREATE_PROCESS(ERRNO)", ret, NO_ERROR);
    if (ret == NO_ERROR) {
        START(pid, &ret);
        check_int("START(ERRNO)", ret, NO_ERROR);
    }
    if (ret == NO_ERROR) {
        SET_PARTITION_MODE(NORMAL, &ret);
    }
    /* Reached only if the process ERRNO could not run. */
    check_true("process ERRNO runs in NORMAL mode", FALSE);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}
