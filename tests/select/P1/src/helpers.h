/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 */

/*
	What the files of the test of select() share.

	MISRA C:2025 Rule 21.10 deviation (this header): the test uses the times
	of <time.h>.
*/

#ifndef HELPERS_H
#define HELPERS_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/select.h>
#include <sys/types.h>
#include "../../addresses.h"

#define MICROSECOND 1000LL
#define MILLISECOND (1000 * MICROSECOND)
#define SECOND (1000 * MILLISECOND)
// The schedule, as in config.xml: the window of P1, and all.
#define P1_WINDOW (20 * MILLISECOND)
#define MAJOR_FRAME (25 * MILLISECOND)

// The priorities of the threads: main() has 119. With LOW, they run when main()
// waits, and with HIGH as soon as main() makes them ready.
#define LOW 100
#define HIGH 125

// No descriptor: for a set that has fewer ones.
#define NONE (-1)
// No time limit for start().
#define NO_LIMIT (-1)
// What an output of a function has before the call.
#define UNCHANGED (-7)
// The state of a socket: see state_of().
#define READABLE 1
#define WRITABLE 2

// A signal whose action has no flag: what it interrupts fails. And one with the
// flag SA_RESTART: what it interrupts goes on.
#define FAILS SIGUSR1
#define RESTARTS SIGUSR2

// The functions that wait for a socket.
typedef enum {
    CALL_SELECT,
    CALL_RECV,
    CALL_SEND
} call_e;

// A thread that calls one of them, and what it gives it.
typedef struct {
    pthread_t id;
    // When the thread calls it: a time of now(), or 0 for at once.
    int64_t moment;
    call_e function;
    // The socket for recv() and send().
    int fildes;
    // The rest is for select().
    fd_set read;
    fd_set write;
    fd_set error;
    // Without this, it gives select() NULL.
    bool has_timeout;
    struct timeval timeout;
    // Whether FAILS and RESTARTS can interrupt it.
    bool has_signals;
    // What the function has returned, and the error, or 0.
    volatile int result;
    volatile int error_number;
    // Whether FAILS was pending then. It shouldn't: the thread handles it.
    volatile bool is_pending;
    // Whether it has returned, and when.
    volatile int32_t returns;
    volatile int64_t end;
} caller_t;

extern int32_t fails;
extern caller_t callers[2];

// Checks a number, and prints the result.
void check(const char *name, int64_t got, int64_t want);

// Checks that a function has failed with an error, and clears errno.
void check_error(const char *name, int64_t result, int error);

// Returns the time of CLOCK_MONOTONIC in nanoseconds.
int64_t now(void);

// Lets the threads of lower priorities run for a whole schedule.
void settle(void);

// Runs until a time has passed, without waiting.
void compute_until(int64_t moment);

// Waits until a time has passed. Signals don't interrupt it.
void wait_until(int64_t moment);

// Runs until a window of P1 begins.
void wait_for_window(void);

// Returns a set with up to two descriptors.
fd_set set_of(int first, int second);

// Checks that a set has only these descriptors.
void check_set(const char *name, const fd_set *set, int first, int second);

/*
	Calls select() for a descriptor without waiting. Returns READABLE,
	WRITABLE, the sum of them or 0, or -1 if select() fails.
*/
int state_of(int fildes);

// Opens a socket with a port of P1, or without one if it is 0.
int open_socket(uint32_t port);

// Gives it a peer.
void connect_to(int fildes, uint32_t address, uint32_t port);

// Takes its peer away.
void disconnect(int fildes);

void close_socket(int fildes);

// Sends a text from a socket to a port of P1.
ssize_t send_to(int fildes, uint32_t port, const char *text);

// Sends a text from a socket to its peer.
ssize_t send_peer(int fildes, const char *text);

// Receives a message, and checks it.
void check_message(const char *name, int fildes, const char *text);

// Creates the two threads. They wait.
void create_callers(void);

/*
	Lets a thread, which waits, call its function with a priority: select()
	for the descriptors that are to be ready for reading and for writing.
	timeout is in nanoseconds, or NO_LIMIT.
*/
void start(caller_t *caller, int priority, fd_set read, fd_set write,
           int64_t timeout);

// Checks that it still waits.
void check_waits(const char *name, const caller_t *caller);

// Checks what the function has returned to it, and with an error its number.
void check_result(const char *name, const caller_t *caller, int result,
                  int error);

// The checks of the sets.
void test_sets(void);

// The checks of select() without waiting.
void test_ready(void);

// The checks of threads that wait in select().
void test_waiting(void);

// The checks with P2.
void test_partner(void);

#endif // HELPERS_H
