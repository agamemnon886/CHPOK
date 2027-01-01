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
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: what the checks of mq_close()
 * and mq_unlink() need.
 */

/*
	What the files of the test of message queues share.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this header): the test
	uses the signals of <signal.h> and the times of <time.h>.
*/

#ifndef QUEUES_H
#define QUEUES_H

#include <fcntl.h>
#include <mqueue.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define MILLISECOND 1000000LL
#define SECOND (1000 * MILLISECOND)
// The schedule, as in config.xml: the window of P1, and all.
#define P1_WINDOW (20 * MILLISECOND)
#define MAJOR_FRAME (25 * MILLISECOND)

// The priorities of the threads: main() has 119. With LOW and LOWER they run
// when main() waits, and with HIGH as soon as main() makes them ready.
#define LOWER 90
#define LOW 100
#define MIDDLE 110
#define HIGH 125

// The message queues, as in config.xml, and their numbers in queues[].
#define COMMANDS 0
#define SINGLE 1
#define EVENTS 2
#define LONG 3
#define DEEP 4
#define READ 5
#define WRITE 6
// Two descriptors for the checks of mq_close().
#define ONE 7
#define OTHER 8
#define QUEUES 9
// How many messages /commands can hold, and how long they are.
#define COMMANDS_COUNT 3
#define COMMANDS_SIZE 16U
// How many messages /temporary can hold.
#define TEMPORARY_COUNT 2
// No attributes for mq_open(), whose variable argument is such a pointer.
#define NO_ATTRIBUTES ((struct mq_attr *) NULL)
// The permissions: to receive and to send.
#define MODE (S_IRUSR | S_IWUSR)

/*
	How many moments the checks of what happens at the same time try, and
	how far they are apart, in nanoseconds: see
	tests/signals/P1/src/service.c. Together, they are longer than what a
	thread needs for one function.
*/
#define MOMENTS 256
#define MOMENT 853

// A signal whose action has no flag: what it interrupts fails. And one with the
// flag SA_RESTART: what it interrupts goes on.
#define FAILS SIGUSR1
#define RESTARTS SIGUSR2

// What an output of a function has before the call.
#define UNCHANGED (-7)
// The steps of a thread, its message, and the log of all, as texts.
#define STEPS_BYTES 16
#define TEXT_BYTES 17
#define LOG_BYTES 200

/*
	A thread that main() lets do something. It does the steps of a text, one
	after the other, and writes each one into the log, with its letter
	before it and the name of an error behind it ("Ar:EINTR"), or the
	message that it has received with its priority ("Ar=text/2"):

	  0 to 9  chooses the message queue for the next steps; not in the log
	  s       mq_send(), with its text and its priority
	  t       mq_timedsend(), with the time limit
	  r       mq_receive()
	  q       mq_timedreceive(), with the time limit
	  m       mq_notify(), with the event; not in the log
	  u       doesn't block FAILS and RESTARTS any more; not in the log
	  n       only shows that the thread runs
*/
typedef struct {
    pthread_t id;
    char letter;
    char steps[STEPS_BYTES];
    char text[TEXT_BYTES];
    unsigned int priority;
    struct timespec limit;
    struct sigevent event;
    // What the last mq_notify() has returned.
    volatile int result;
    // How often a function that sends or receives a message has returned.
    volatile int32_t returns;
} worker_t;

// The descriptors of the message queues, for both directions.
extern mqd_t queues[QUEUES];
extern int32_t fails;

// Checks a number, and prints the result.
void check(const char *name, int64_t got, int64_t want);

// Checks that a function has failed with an error, and clears errno.
void check_error(const char *name, int64_t result, int error);

// Checks the log of all threads, and empties it.
void check_log(const char *name, const char *want);

// Empties the log.
void empty_log(void);

// Writes a text into the log.
void note(const char *text);

// Creates the threads A to D. They wait.
void create_workers(void);

// Returns the thread with a letter, 'A' to 'D'.
worker_t *worker_of(char letter);

// Lets a thread, which waits, do steps with a priority.
void start(char letter, int priority, const char *steps);

// The same, for a thread that sends a text with a priority of the message.
void start_send(char letter, int priority, const char *steps, const char *text,
                unsigned int msg_prio);

// Lets the threads of lower priorities run for a whole schedule.
void settle(void);

// Returns the time of CLOCK_REALTIME in nanoseconds, and a time some
// nanoseconds after it.
int64_t now(void);
struct timespec in(int64_t delay);

// Runs until a time has passed, without waiting.
void compute_until(int64_t moment);

// Returns a set with one signal.
sigset_t set_of(int signo);

// Sends a signal to the partition.
void send_signal(int signo);

// Sends a text to a message queue, without the 0 at its end.
int send_text(int32_t queue, const char *text, unsigned int msg_prio);

// Receives a message from a message queue and checks it.
void check_message(const char *name, int32_t queue, const char *text,
                   unsigned int msg_prio);

// Whether two messages of a length are the same.
bool is_same(const char *a, const char *b, size_t length);

// Checks how many messages a message queue has.
void check_count(const char *name, int32_t queue, int64_t want);

// The checks of mq_open() and of the attributes.
void test_open(void);

// The checks of messages, without waiting.
void test_messages(void);

// The checks of threads that wait.
void test_waiting(void);

// The checks of waits that a signal interrupts.
void test_signals(void);

// The checks of mq_notify().
void test_notify(void);

// The checks of mq_close() and mq_unlink().
void test_close(void);

// The checks of the number of descriptors: none is left then.
void test_descriptors(void);

#endif // QUEUES_H
