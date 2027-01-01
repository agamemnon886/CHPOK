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

// The checks of select() with P2: main() waits, and no other thread of P1 runs,
// so that only P2 can wake it.

#include <stddef.h>
#include <string.h>
#include <sys/socket.h>
#include "helpers.h"

// How long P1 waits for an answer until it asks again.
#define PATIENCE_USECS 100000

static int answers;
static int commands;
static int data;

// Waits for a message of P2 or for room in its port, without a limit.
static int wait_for(fd_set *read, fd_set *write)
{
    return select(FD_SETSIZE, read, write, NULL, NULL);
}

static void command(const char *text)
{
    check(text, send_peer(commands, text), (int64_t) strlen(text));
}

// Asks P2 until it answers: it has to open its ports first.
static void find_partner(const char *name)
{
    int count = 0;

    while (count == 0) {
        struct timeval timeout = { .tv_sec = 0, .tv_usec = PATIENCE_USECS };
        fd_set read = set_of(answers, NONE);

        (void) send_peer(commands, "echo");
        count = select(FD_SETSIZE, &read, NULL, NULL, &timeout);
    }
    check(name, count, 1);
    while (state_of(answers) == (READABLE + WRITABLE)) {
        check_message("  the answer", answers, "echo");
    }
}

static void fill_data(int count)
{
    for (int i = 0; i < count; i++) {
        (void) send_peer(data, "data");
    }
    check("  the port of P2 is full", state_of(data), READABLE);
}

void test_partner(void)
{
    const int pair = open_socket(PORT_PAIR);
    const int single = open_socket(PORT_SINGLE);
    const int group = open_socket(PORT_GROUP);
    fd_set read;
    fd_set write;

    // All ports of P1 are used, so that these two have none.
    answers = open_socket(PORT_FOUR);
    commands = open_socket(0U);
    data = open_socket(0U);
    connect_to(commands, ADDRESS_TWO, PORT_COMMANDS);
    connect_to(data, ADDRESS_TWO, PORT_DATA);
    find_partner("SRQ_LIBC_SELECT_008: P2 answers");

    command("send");
    read = set_of(answers, pair);
    write = set_of(NONE, NONE);
    check("SRQ_LIBC_SELECT_008: a message of P2 ends the wait",
          wait_for(&read, &write), 1);
    check_set("  the socket is ready", &read, answers, NONE);
    check_message("  the message", answers, "late");

    fill_data(DATA_COUNT);
    command("take");
    read = set_of(answers, pair);
    write = set_of(data, NONE);
    check("SRQ_LIBC_SELECT_008: P2 takes a message", wait_for(&read, &write),
          1);
    check_set("  there is room", &write, data, NONE);
    check_set("  and no message", &read, NONE, NONE);

    fill_data(1);
    command("restart");
    read = set_of(answers, pair);
    write = set_of(data, NONE);
    check("SRQ_LIBC_SELECT_010: P2 starts again", wait_for(&read, &write), 1);
    check_set("  nobody has the port open", &write, data, NONE);
    find_partner("SRQ_LIBC_SELECT_008: P2 is there again");
    command("quit");
    close_socket(pair);
    close_socket(single);
    close_socket(group);
    close_socket(answers);
    close_socket(commands);
    close_socket(data);
}
