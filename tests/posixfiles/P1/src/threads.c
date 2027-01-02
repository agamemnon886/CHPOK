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
	Threads that use files at the same time, and a function that handles a
	signal and uses them, too.

	main() has a higher priority than the two other threads. They do
	something with a file that takes long, and main() wakes up in the middle
	of it.

	MISRA C:2025 Rule 11.5 deviation (this file): the standard gives a
	thread its argument as a pointer to void.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): the test
	uses the signals of <signal.h> and the times of <time.h>.
*/

#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <sys/stat.h>
#include "../../checks.h"
#include "tests.h"

// The priorities of the other threads: that of main() is 119.
#define LOW 100
#define MIDDLE 110
// A thread needs more than 8 KiB with SANITIZE=1.
#define STACK_BYTES 16384U
#define SECOND 1000000000LL

// The size of what takes long.
#define LENGTH (64 * BLOCK)
// What several threads read and write in turn: numbers, each several times.
#define RECORDS 200U
#define RECORD_SIZE 16U
#define NUMBERS (RECORD_SIZE / sizeof(uint32_t))

// Directories in each other, so that a file is found late.
#define DEEP_PATH "/work/d/d/d/d/d/d/d/d/d/d/d/d/d/d/d/d/d/d/d/d"
#define DEEP 20
// A directory that two threads use at the same time.
#define DIRECTORY DEEP_PATH "/x"
#define OTHER_NAME DEEP_PATH "/y"
// The parts of the time of a call in which main() comes in between.
#define PARTS 16
// How often a time is measured. Only one of these can have the window of P2 in
// it, so the shortest one is right.
#define MEASUREMENTS 3

typedef enum {
    WORK_READ, // One read() of LENGTH bytes.
    WORK_SEEK, // An lseek() that only tells the offset.
    WORK_WRITE, // One write() of LENGTH bytes.
    WORK_OPEN, // An open() of a file with a long path.
    WORK_CHDIR, // Makes DIRECTORY the working directory.
    WORK_RENAME, // Gives it another name.
    WORK_RMDIR, // Removes it.
    WORK_TAKE, // Reads records until there are none left.
    WORK_PUT // Writes records until there are enough.
} work_e;

// A thread, and what it does.
typedef struct {
    work_e what;
    int fildes;
    int64_t result; // What the function has returned, or the error number.
    volatile bool is_running;
    sem_t begins;
    sem_t is_done;
} worker_t;

static worker_t low;
static worker_t middle;
static uint8_t out[LENGTH];
static uint8_t in[LENGTH];
static uint8_t other_in[LENGTH];

// How often each record was read or written, and how many of them by whom.
static uint32_t seen[RECORDS];
static uint32_t next_record;

// What the function that handles the signal has done.
static volatile sig_atomic_t signals;
static int signal_fildes;
static int64_t signal_result;

static int64_t now(void)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(CLOCK_MONOTONIC, &value);
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

static void sleep_for(int64_t nsecs)
{
    const struct timespec interval = { .tv_sec = 0, .tv_nsec = (long) nsecs };

    (void) nanosleep(&interval, NULL);
}

// The result of a function, or its error number with a minus.
static int64_t result_of(int64_t result)
{
    int64_t value = result;

    if (result == -1) {
        value = -(int64_t) errno;
    }

    return value;
}

/*
	Reads the next record from the descriptor that all threads use. Returns
	whether there was one.
*/
static bool take_record(int fildes)
{
    uint32_t record[NUMBERS];
    const ssize_t size = read(fildes, record, sizeof(record));

    if ((size == (ssize_t) sizeof(record)) && (record[0] < RECORDS) &&
        (record[0] == record[NUMBERS - 1U])) {
        seen[record[0]]++;
    }

    return size > 0;
}

// Writes the next record. Returns whether more are wanted.
static bool put_record(int fildes)
{
    uint32_t record[NUMBERS];
    const uint32_t number = next_record;

    next_record++;
    for (size_t i = 0U; i < NUMBERS; i++) {
        record[i] = number;
    }
    if (number < RECORDS) {
        (void) write(fildes, record, sizeof(record));
    }

    return number < RECORDS;
}

// Does something with the directory that two threads use.
static int64_t use_directory(work_e what)
{
    int64_t result;

    switch (what) {
    case WORK_CHDIR:
        result = result_of(chdir(DIRECTORY));
        break;
    case WORK_RENAME:
        result = result_of(rename(DIRECTORY, OTHER_NAME));
        break;
    default:
        result = result_of(rmdir(DIRECTORY));
        break;
    }

    return result;
}

static int64_t do_work(const worker_t *worker)
{
    int64_t result = 0;

    switch (worker->what) {
    case WORK_READ:
        result = result_of(read(worker->fildes, other_in, LENGTH));
        break;
    case WORK_SEEK:
        result = result_of(lseek(worker->fildes, 0, SEEK_CUR));
        break;
    case WORK_WRITE:
        result = result_of(write(worker->fildes, out, LENGTH));
        break;
    case WORK_OPEN:
        result = result_of(open(DEEP_PATH "/f", O_RDONLY));
        break;
    case WORK_CHDIR:
    case WORK_RENAME:
    case WORK_RMDIR:
        result = use_directory(worker->what);
        break;
    case WORK_TAKE:
        while (take_record(worker->fildes)) {
            result++;
        }
        break;
    default:
        while (put_record(worker->fildes)) {
            result++;
        }
        break;
    }

    return result;
}

static void *run(void *argument)
{
    worker_t *worker = argument;

    for (;;) {
        (void) sem_wait(&worker->begins);
        worker->result = do_work(worker);
        worker->is_running = false;
        (void) sem_post(&worker->is_done);
    }

    return NULL;
}

static void create_worker(worker_t *worker, int priority)
{
    const struct sched_param param = { .sched_priority = priority };
    pthread_attr_t attributes;
    pthread_t thread;

    (void) sem_init(&worker->begins, 0, 0U);
    (void) sem_init(&worker->is_done, 0, 0U);
    (void) pthread_attr_init(&attributes);
    (void) pthread_attr_setinheritsched(&attributes, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedpolicy(&attributes, SCHED_FIFO);
    (void) pthread_attr_setschedparam(&attributes, &param);
    (void) pthread_attr_setstacksize(&attributes, STACK_BYTES);
    check("  a thread is created",
          pthread_create(&thread, &attributes, &run, worker), 0);
}

// Lets a thread begin, and sleeps for a part of the time that it needs.
static void start_work(worker_t *worker, work_e what, int fildes,
                       int64_t delay)
{
    worker->what = what;
    worker->fildes = fildes;
    worker->is_running = true;
    (void) sem_post(&worker->begins);
    sleep_for(delay);
}

static int64_t await_work(worker_t *worker)
{
    (void) sem_wait(&worker->is_done);
    return worker->result;
}

// The smaller one of two times.
static int64_t shorter_of(int64_t a, int64_t b)
{
    int64_t result = a;

    if (b < a) {
        result = b;
    }

    return result;
}

// How long a read() of LENGTH bytes takes.
static int64_t time_of_read(int fildes)
{
    int64_t duration = SECOND;

    for (int i = 0; i < MEASUREMENTS; i++) {
        int64_t before;

        (void) lseek(fildes, 0, SEEK_SET);
        before = now();
        (void) read(fildes, in, LENGTH);
        duration = shorter_of(duration, now() - before);
    }

    return duration;
}

// A long read delays nobody who uses another file.
static void test_long_read(int fildes, int64_t duration)
{
    const int other = open("/work/other", O_RDWR | O_CREAT, S_IRWXU);
    int64_t needed = SECOND;
    bool was_running = true;
    char byte = 'x';

    for (int i = 0; i < MEASUREMENTS; i++) {
        int64_t before;

        (void) lseek(fildes, 0, SEEK_SET);
        start_work(&low, WORK_READ, fildes, duration / 2);
        before = now();
        (void) write(other, &byte, 1U);
        (void) lseek(other, 0, SEEK_SET);
        (void) read(other, &byte, 1U);
        needed = shorter_of(needed, now() - before);
        was_running = was_running && low.is_running;
        check("SRQ_LIBC_FILE_031: a long read()", await_work(&low), LENGTH);
        check("  what it has read", memcmp(other_in, out, LENGTH), 0);
    }
    check_true("  main() came in the middle of it", was_running);
    check_true("  and didn't wait for its end", needed < (duration / 3));
    (void) close(other);
}

// Two threads that use one descriptor: one comes after the other.
static void test_one_descriptor(int fildes, int64_t duration)
{
    int64_t offset;
    int64_t result;
    int64_t rest;

    (void) lseek(fildes, 0, SEEK_SET);
    start_work(&low, WORK_READ, fildes, duration / 2);
    offset = lseek(fildes, 0, SEEK_CUR);
    check("SRQ_LIBC_FILE_031: a long read()", await_work(&low), LENGTH);
    check("  lseek() in the middle of it finds the end", offset, LENGTH);

    // Another one waits for the descriptor when main() closes it.
    (void) lseek(fildes, 0, SEEK_SET);
    (void) memset(other_in, 1, LENGTH);
    start_work(&low, WORK_READ, fildes, duration / 4);
    start_work(&middle, WORK_SEEK, fildes, duration / 4);
    result = error_of(close(fildes));
    // By now, also the end of the file has to be there.
    rest = memcmp(&other_in[LENGTH - BLOCK], &out[LENGTH - BLOCK], BLOCK);
    check("  close() in the middle of a read()", result, 0);
    check("  it waits for the end of the read()", rest, 0);
    check("  all of it is read", await_work(&low), LENGTH);
    check("  who has waited finds no file", await_work(&middle), -EBADF);
}

// Changes of one volume by two threads: no one is refused.
static void test_writes(int64_t duration)
{
    const int fildes = open("/work/f", O_RDWR);
    const int other = open("/work/other", O_RDWR);
    int64_t results[3];

    start_work(&low, WORK_WRITE, fildes, duration / 2);
    results[0] = result_of(write(other, &out[1], LENGTH - 1));
    check("SRQ_LIBC_FILE_031: a write() in the middle of another one",
          results[0], LENGTH - 1);
    check("  the other one", await_work(&low), LENGTH);
    (void) lseek(fildes, 0, SEEK_SET);
    (void) read(fildes, in, LENGTH);
    check("  what the other one has written", memcmp(in, out, LENGTH), 0);
    (void) lseek(other, 0, SEEK_SET);
    (void) read(other, in, LENGTH);
    check("  what the first one has written", memcmp(in, &out[1], LENGTH - 1),
          0);

    (void) lseek(fildes, 0, SEEK_SET);
    start_work(&low, WORK_WRITE, fildes, duration / 2);
    results[1] = error_of(ftruncate(other, BLOCK));
    check("  ftruncate() in the middle of a write()", results[1], 0);
    check("  the write()", await_work(&low), LENGTH);

    (void) lseek(fildes, 0, SEEK_SET);
    start_work(&low, WORK_WRITE, fildes, duration / 2);
    results[2] = try_open("/work/other", O_WRONLY | O_TRUNC, 0U);
    check("  open() with O_TRUNC in the middle of a write()", results[2], 0);
    check("  the write()", await_work(&low), LENGTH);
    (void) close(fildes);
    (void) close(other);
}

// Creates the directories of DEEP_PATH and the file in the last one, or removes
// them. Returns the number of errors.
static int64_t make_deep(void)
{
    char path[sizeof(DEEP_PATH) + 2U] = "/work";
    int64_t wrong = 0;

    for (int i = 0; i < DEEP; i++) {
        (void) strcat(path, "/d");
        if (mkdir(path, S_IRWXU) != 0) {
            wrong++;
        }
    }
    if (close(creat(DEEP_PATH "/f", S_IRUSR)) != 0) {
        wrong++;
    }

    return wrong;
}

static int64_t remove_deep(void)
{
    char path[sizeof(DEEP_PATH) + 2U] = DEEP_PATH;
    int64_t wrong = 0;

    if (unlink(DEEP_PATH "/f") != 0) {
        wrong++;
    }
    for (int i = 0; i < DEEP; i++) {
        if (rmdir(path) != 0) {
            wrong++;
        }
        *strrchr(path, '/') = '\0';
    }

    return wrong;
}

// How long a thread needs to open the file.
static int64_t time_of_open(void)
{
    int64_t duration = SECOND;

    for (int i = 0; i < MEASUREMENTS; i++) {
        const int64_t before = now();
        const int fildes = open(DEEP_PATH "/f", O_RDONLY);

        duration = shorter_of(duration, now() - before);
        (void) close(fildes);
    }

    return duration;
}

// A descriptor for which a thread is just opening a file.
static void test_open_at_once(void)
{
    const int lowest = open("/work/f", O_RDONLY);
    struct stat status;
    int64_t duration;
    int64_t wrong = 0;
    int reserved = 0;

    (void) close(lowest);
    check("  20 directories in each other", make_deep(), 0);
    duration = time_of_open();
    for (int i = 1; i < PARTS; i++) {
        int mine;

        start_work(&low, WORK_OPEN, 0, (duration * i) / PARTS);
        mine = open("/work/f", O_RDONLY);
        if (mine != lowest) {
            // The other thread has the lowest one, but it isn't open yet.
            reserved++;
            if ((error_of(fstat(lowest, &status)) != EBADF) ||
                (error_of(close(lowest)) != EBADF) || !low.is_running) {
                wrong++;
            }
        }
        if (await_work(&low) == mine) {
            wrong++;
        }
        (void) close((int) low.result);
        (void) close(mine);
    }
    check("SRQ_LIBC_FILE_031: two calls of open() get two descriptors", wrong,
          0);
    check_true("  some of them at the same time", reserved > 0);
    check("  the directories are removed", remove_deep(), 0);
}

// All directories of a path are removed while a thread is on its way.
static void test_vanishing_path(void)
{
    int64_t duration;
    int64_t wrong = make_deep();
    int found = 0;
    int missing = 0;

    duration = time_of_open();
    for (int i = 1; i < PARTS; i++) {
        start_work(&low, WORK_OPEN, 0, (duration * i) / PARTS);
        wrong += remove_deep();
        if (await_work(&low) >= 0) {
            found++;
            (void) close((int) low.result);
        } else if (low.result == -ENOENT) {
            missing++;
        } else {
            wrong++;
        }
        wrong += make_deep();
    }
    check("SRQ_LIBC_FILE_031: a path whose directories vanish", wrong, 0);
    check("  the file is opened, or it isn't there", (int64_t) found + missing,
          PARTS - 1);
    check_true("  it was sometimes too late", missing > 0);
    check("  the directories are removed", remove_deep(), 0);
}

// The time that something with the directory takes, which exists again then.
static int64_t time_of_use(work_e what)
{
    int64_t duration = SECOND;

    for (int i = 0; i < MEASUREMENTS; i++) {
        int64_t before;

        (void) mkdir(DIRECTORY, S_IRWXU);
        before = now();
        (void) use_directory(what);
        duration = shorter_of(duration, now() - before);
        (void) chdir("/");
        (void) rmdir(OTHER_NAME);
    }

    return duration;
}

/*
	A thread does one thing with a directory, and main() comes in the middle
	of it with another one. One of both is chdir(): either the directory is
	the working directory then, and is still there, or it is gone before.
*/
static void test_directory_of_two(const char *name, work_e its, work_e mine)
{
    const int64_t duration = time_of_use(its);
    int64_t wrong = 0;

    for (int i = 1; i < PARTS; i++) {
        int64_t moved;
        int64_t removed;

        (void) mkdir(DIRECTORY, S_IRWXU);
        start_work(&low, its, 0, (duration * i) / PARTS);
        moved = use_directory(mine);
        removed = await_work(&low);
        if (its == WORK_CHDIR) {
            removed = moved;
            moved = low.result;
        }
        if (moved == 0) {
            if ((removed != -EBUSY) || (access(".", F_OK) != 0)) {
                wrong++;
            }
        } else if ((moved != -ENOENT) || (removed != 0)) {
            wrong++;
        } else {
            // chdir() has come too late.
        }
        (void) chdir("/");
        (void) rmdir(DIRECTORY);
        (void) rmdir(OTHER_NAME);
    }
    check(name, wrong, 0);
}

static void test_working_directory(void)
{
    check("  20 directories in each other", make_deep(), 0);
    test_directory_of_two("SRQ_LIBC_FILE_031: chdir() during a rename()",
                          WORK_RENAME, WORK_CHDIR);
    test_directory_of_two("  during an rmdir()", WORK_RMDIR, WORK_CHDIR);
    test_directory_of_two("  a rename() during a chdir()", WORK_CHDIR,
                          WORK_RENAME);
    test_directory_of_two("  an rmdir() during it", WORK_CHDIR, WORK_RMDIR);
    check("  the directories are removed", remove_deep(), 0);
}

static int64_t count_wrong(void)
{
    int64_t wrong = 0;

    for (uint32_t i = 0U; i < RECORDS; i++) {
        if (seen[i] != 1U) {
            wrong++;
        }
    }

    return wrong;
}

// Two threads write records through one descriptor, and then read them.
static void test_records(int64_t duration)
{
    // The other thread writes or reads some in this time, and is in the middle
    // of one at the end.
    const int64_t interval = duration / 4;
    const int fildes = open("/work/records", O_RDWR | O_CREAT, S_IRWXU);
    struct stat status;
    int64_t mine = 0;

    next_record = 0U;
    start_work(&low, WORK_PUT, fildes, interval);
    while (put_record(fildes)) {
        mine++;
        sleep_for(interval);
    }
    check("SRQ_LIBC_FILE_031: the records of two threads",
          await_work(&low) + mine, RECORDS);
    check_true("  both have written some", (mine > 1) && (low.result > 1));
    (void) fstat(fildes, &status);
    check("  none is lost", status.st_size, RECORDS * RECORD_SIZE);

    (void) memset(seen, 0, sizeof(seen));
    (void) lseek(fildes, 0, SEEK_SET);
    mine = 0;
    start_work(&low, WORK_TAKE, fildes, interval);
    while (take_record(fildes)) {
        mine++;
        sleep_for(interval);
    }
    check("  two threads read them", await_work(&low) + mine, RECORDS);
    check_true("  both have read some", (mine > 1) && (low.result > 1));
    check("  each one was read once, and is complete", count_wrong(), 0);
    (void) close(fildes);
    (void) unlink("/work/records");
}

static void handle_signal(int number)
{
    (void) number;
    signals++;
    signal_result = write(signal_fildes, "signal", 6U);
}

// A signal in the middle of a write(): the function that handles it writes,
// too.
static void test_signal(int64_t duration)
{
    const struct sigaction action = { .sa_handler = &handle_signal };
    const struct itimerspec delay = {
        .it_value = { .tv_sec = 0, .tv_nsec = (long) (duration / 2) }
    };
    struct sigevent event = { .sigev_notify = SIGEV_SIGNAL };
    const int fildes = open("/work/f", O_RDWR);
    timer_t timer;

    event.sigev_signo = SIGUSR1;
    signal_fildes = open("/work/other", O_RDWR | O_TRUNC);
    (void) sigaction(SIGUSR1, &action, NULL);
    check("  a timer", timer_create(CLOCK_MONOTONIC, &event, &timer), 0);
    (void) timer_settime(timer, 0, &delay, NULL);
    check("SRQ_LIBC_FILE_031: a write() with a signal in the middle",
          write(fildes, out, LENGTH), LENGTH);
    check("  the signal has come", signals, 1);
    check("  its function has written, too", signal_result, 6);
    check_contents("  this is there", "/work/other", "signal");
    (void) timer_delete(timer);
    (void) close(signal_fildes);
    (void) close(fildes);
}

void test_threads(void)
{
    sigset_t all;
    sigset_t none;
    int64_t duration;
    int fildes;

    for (size_t i = 0U; i < (size_t) LENGTH; i++) {
        out[i] = (uint8_t) (i ^ (i >> 8U));
    }
    // Only main() handles signals: the others begin with its mask.
    (void) sigfillset(&all);
    (void) pthread_sigmask(SIG_SETMASK, &all, &none);
    create_worker(&low, LOW);
    create_worker(&middle, MIDDLE);
    (void) pthread_sigmask(SIG_SETMASK, &none, NULL);

    fildes = open("/work/f", O_RDWR | O_CREAT, S_IRWXU);
    check("  a long write()", write(fildes, out, LENGTH), LENGTH);
    duration = time_of_read(fildes);
    (void) printf("a read() of %d bytes takes %lld ns\n", LENGTH,
                  (long long) duration);
    test_long_read(fildes, duration);
    test_one_descriptor(fildes, duration);
    test_writes(duration);
    test_records(duration);
    test_open_at_once();
    test_vanishing_path();
    test_working_directory();
    test_signal(duration);
    check("  all files are removed",
          error_of(unlink("/work/f")) + error_of(unlink("/work/other")), 0);
}
