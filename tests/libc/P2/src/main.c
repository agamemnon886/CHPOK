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
 * Modified by Kirill Brazhnikov, 2026-12-24: the entry points of processes and
 * the error handler are converted to SYSTEM_ADDRESS_TYPE with a cast.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * libc test, partition P2.
 *
 * Checks assert() and abort() of libc. The main process checks that assert()
 * with NDEBUG doesn't evaluate its expression, that it does without NDEBUG, and
 * static_assert; it gives stderr a buffer of the test (setvbuf(), fully
 * buffered), starts the processes ABORT and ALIVE and sets the partition to
 * NORMAL mode. ABORT calls assert() with an expression that is false:
 * __assert_fail() writes the message into the buffer of stderr and calls
 * abort(), which reports the application error
 * "Aborted". The error handler checks the error and the message, prints
 * "P2 DONE: <n> failure(s)" and stops itself: the health monitor lets
 * ABORT go on, so abort() sets the partition to IDLE mode. ALIVE waits
 * 100 ms and reports a failure if it runs again, as does ABORT if abort()
 * returns; P1 prints its DONE line 500 ms after its start in NORMAL mode,
 * so that these lines would come before the end of the test.
 * Checks named after a requirement (HLRQ_... or SRQ_...) verify it.
 */

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <assert.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/error.h>
#include <arinc653/time.h>

/* The time that ALIVE waits: 100 ms, in nanoseconds. */
#define ALIVE_WAIT 100000000

static int32_t fails;

/* The number of times count_call() was called. */
static int32_t calls;

/* The buffer of stderr, which receives the message of assert(). */
static char err_buf[BUFSIZ];

/* The line of the assert() of the process ABORT. */
static int assert_line;

/* The process ID of ABORT. */
static PROCESS_ID_TYPE abort_pid;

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

/* Whether the n bytes at a and b are equal. */
static pok_bool_t same_bytes(const char *a, const char *b, size_t n)
{
    size_t i = 0U;

    while ((i < n) && (a[i] == b[i])) {
        i++;
    }
    return i == n;
}

/* Counts its calls and returns their number. */
static int32_t count_call(void)
{
    calls++;
    return calls;
}

static_assert(sizeof(int32_t) == 4U, "int32_t has 4 bytes");

/*
 * MISRA C:2025 Rule 20.1 and Rule 20.5 deviation: <assert.h> is included
 * again after NDEBUG is defined, and again after it is undefined, to check
 * that assert() follows NDEBUG as it is where the header is included.
 */
#define NDEBUG
#include <assert.h>

static void test_assert_ndebug(void)
{
    assert(count_call() == 100);
    check_int("SRQ_LIBC_ASSERT_001: with NDEBUG, assert() evaluates nothing",
              calls, 0);
}

#undef NDEBUG
#include <assert.h>

static void test_assert_true(void)
{
    assert(count_call() == 1);
    check_int("SRQ_LIBC_ASSERT_001: assert() evaluates its expression once",
              calls, 1);
}

/*
 * The error handler: the only error is the application error "Aborted" of
 * the process ABORT, after the message of assert() in the buffer of stderr.
 */
static void error_handler(void)
{
    static const char aborted[] = "Aborted";
    const size_t length = sizeof(aborted) - 1U;
    /* The number of errors that the error handler has received. */
    int32_t errors = 0;
    char want[BUFSIZ];
    ERROR_STATUS_TYPE es;
    RETURN_CODE_TYPE ret = NO_ERROR;
    int len;

    len = snprintf(want, sizeof(want),
                   "Assertion failed: (count_call() == 0), function "
                   "abort_process, file %s, line %d.\n",
                   __FILE__, assert_line);
    check_true("HLRQ_LIBC_ASSERT___ASSERT_FAIL_01: the message on stderr",
               (len > 0) && same_bytes(err_buf, want, (size_t) len) &&
               (err_buf[len] == '\0'));
    while (ret == NO_ERROR) {
        GET_ERROR_STATUS(&es, &ret);
        if (ret == NO_ERROR) {
            check_true("HLRQ_LIBC_ABORT_ABORT_01: application error Aborted",
                       (es.ERROR_CODE == APPLICATION_ERROR) &&
                       (es.LENGTH == (MESSAGE_SIZE_TYPE) length) &&
                       same_bytes((const char *) es.MESSAGE, aborted,
                                  length));
            check_true("HLRQ_LIBC_ASSERT___ASSERT_FAIL_02: of ABORT",
                       es.FAILED_PROCESS_ID == abort_pid);
            errors++;
        }
    }
    check_int("HLRQ_LIBC_ABORT_ABORT_01: one error", errors, 1);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    /* ABORT goes on: abort() sets the partition to IDLE mode. */
    STOP_SELF();
}

/* The process ABORT: an assertion that is false. */
static void abort_process(void)
{
    assert_line = __LINE__ + 1;
    assert(count_call() == 0);
    check_true("HLRQ_LIBC_ABORT_ABORT_03: abort() doesn't return", FALSE);
    STOP_SELF();
}

/* The process ALIVE: it must not run again once the partition is IDLE. */
static void alive_process(void)
{
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(ALIVE_WAIT, &ret);
    check_true("HLRQ_LIBC_ABORT_ABORT_02: the partition is IDLE", FALSE);
    STOP_SELF();
}

/* Creates and starts a process; returns its ID. */
static PROCESS_ID_TYPE start_process(const char *name, void (*entry)(void),
                                     PRIORITY_TYPE priority)
{
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = 8192,
        .BASE_PRIORITY = priority,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) entry,
    };

    (void) snprintf(attrs.NAME, sizeof(attrs.NAME), "%s", name);
    CREATE_PROCESS(&attrs, &pid, &ret);
    check_int("CREATE_PROCESS()", ret, NO_ERROR);
    START(pid, &ret);
    check_int("START()", ret, NO_ERROR);
    return pid;
}

void main(void)
{
    RETURN_CODE_TYPE ret;

    test_assert_ndebug();
    test_assert_true();
    check_int("setvbuf(stderr, buffer of the test, _IOFBF)",
              setvbuf(stderr, err_buf, _IOFBF, sizeof(err_buf)), 0);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, 8192, &ret);
    check_int("CREATE_ERROR_HANDLER()", ret, NO_ERROR);
    abort_pid = start_process("ABORT", abort_process, 10);
    (void) start_process("ALIVE", alive_process, 20);
    SET_PARTITION_MODE(NORMAL, &ret);
    /* Reached only if the partition could not go to NORMAL mode. */
    check_true("SET_PARTITION_MODE(NORMAL)", FALSE);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}
