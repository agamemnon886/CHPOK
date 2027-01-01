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
	The worker: a thread that calls the kernel for main(), which has a
	higher priority and can come in between.

	MISRA C:2025 Rule 11.5 deviation (this file): the standard gives a
	thread its argument as a pointer to void.

	MISRA C:2025 Rule 21.10 deviation (this file): the test uses the times
	of <time.h>.
*/

#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stddef.h>
#include <string.h>
#include <time.h>
#include <core/syscall.h>
#include "../../messages.h"
#include "helpers.h"

// The priority of the worker, and that of main().
#define LOW 100
#define HIGH 119
// A thread needs more than 8 KiB with SANITIZE=1.
#define STACK_BYTES 16384U

work_t work;
uint8_t worker_bytes[SIZE];

static sem_t work_is_there;
static sem_t work_is_done;
static pthread_t worker;

static void open_again(void)
{
    jet_file_status_t status;

    for (;;) {
        if (try_open(DATA, DEEP_PATH, JET_FILE_READ, 0U, &status) == 0) {
            (void) jet_file_close(status.id);
        }
    }
}

void take_turns(bool is_wanted)
{
    struct sched_param param = { .sched_priority = LOW };
    int policy = SCHED_RR;

    if (!is_wanted) {
        policy = SCHED_FIFO;
        if (pthread_equal(pthread_self(), worker) == 0) {
            param.sched_priority = HIGH;
        }
    }
    (void) pthread_setschedparam(pthread_self(), policy, &param);
}

static void write_again(void)
{
    work.refused = 0;
    work.wrong = 0;
    take_turns(true);
    while (!work.is_stopped) {
        jet_file_part_t part = work.part;
        const int32_t ret = jet_file_write(work.id, worker_bytes, &part);

        if (ret == EBUSY) {
            work.refused++;
        } else if ((ret != 0) || (part.size != work.part.size)) {
            work.wrong++;
        } else {
            // All is written.
        }
    }
    take_turns(false);
}

static void *do_work(void *argument)
{
    jet_file_status_t status = { .id = NO_FILE };
    jet_file_entry_t entry;

    (void) argument;
    for (;;) {
        (void) sem_wait(&work_is_there);
        work.is_running = true;
        switch (work.what) {
        case WORK_READ:
            work.ret = jet_file_read(work.id, worker_bytes, &work.part);
            break;
        case WORK_WRITE:
            work.ret = jet_file_write(work.id, worker_bytes, &work.part);
            break;
        case WORK_RESIZE:
            work.ret = jet_file_resize(work.id, work.part.offset);
            break;
        case WORK_OPEN:
            work.ret = try_open(DATA, LONG_NAME, NEW, FILE_MODE, &status);
            work.id = status.id;
            break;
        case WORK_LINK:
            work.ret = link_file(DATA, "file", LONG_NAME);
            break;
        case WORK_RENAME:
            work.ret = rename_file(DATA, "file", LONG_NAME);
            break;
        case WORK_FIND:
            work.ret = find(DATA, LONG_NAME, &status);
            break;
        case WORK_LIST:
            do {
                entry.next = 0U;
                work.ret = jet_file_read_directory(work.id, &entry);
            } while ((work.ret == 0) && (strcmp(entry.name, "x") == 0));
            break;
        case WORK_WRITE_AGAIN:
            write_again();
            break;
        default:
            open_again();
            break;
        }
        work.is_running = false;
        (void) sem_post(&work_is_done);
    }

    return NULL;
}

void create_worker(void)
{
    struct sched_param param = { .sched_priority = LOW };
    pthread_attr_t attributes;

    (void) sem_init(&work_is_there, 0, 0U);
    (void) sem_init(&work_is_done, 0, 0U);
    (void) pthread_attr_init(&attributes);
    (void) pthread_attr_setinheritsched(&attributes, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedpolicy(&attributes, SCHED_FIFO);
    (void) pthread_attr_setschedparam(&attributes, &param);
    (void) pthread_attr_setstacksize(&attributes, STACK_BYTES);
    check("  the worker is created",
          pthread_create(&worker, &attributes, &do_work, NULL), 0);
}

void start_work(work_e what, uint32_t id, uint64_t offset, size_t size,
                long delay)
{
    const struct timespec interval = { .tv_sec = 0, .tv_nsec = delay };

    work.what = what;
    work.id = id;
    work.part.offset = offset;
    work.part.size = size;
    work.is_stopped = false;
    (void) sem_post(&work_is_there);
    (void) nanosleep(&interval, NULL);
}

void await_work(void)
{
    (void) sem_wait(&work_is_done);
}
