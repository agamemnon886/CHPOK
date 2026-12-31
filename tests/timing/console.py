#!/usr/bin/env python3
#
# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
#
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
#
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
# "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
# LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
# A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
# HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
# SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
# LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
# DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
# THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
# (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#
# Modified by Kirill Brazhnikov, 2026-12-31: the script no longer copies the
# whole text for each piece that it reads.
#
# The console of the test tests/timing: a serial line that is as slow as a real
# one. The serial ports of QEMU take every character at once, so a kernel that
# waits for its serial port waits for nothing there, and no test would see it.
#
# QEMU connects the serial port with a socket, a kind of pipe between two
# programs. This script reads from it no faster than a line of 38400 baud
# transports. When the buffers in between are full, the serial port of QEMU
# isn't ready for the next character, as on a real board.
#
# It also checks the text: nothing that P2 has written may be missing or have
# something else in between, and the kernel has to say how many of its own
# characters it has lost.

import os
import re
import socket
import sys
import time

# The directory misc/scripts: the line "from common import ..." below looks
# there for the other script, as #include does with the option -I of a C
# compiler.
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[0] = os.path.join(HERE, '..', '..', 'misc', 'scripts')
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

HELP = '''\
Usage: python3 tests/timing/console.py SOCKET LOG PARTITIONS BOARD
       python3 tests/timing/console.py -h | --help

Reads the console of a system in QEMU as slowly as a serial line of 38400 baud,
writes what it reads into a file, and adds the results of its checks of the text
(TEST ...: PASS or FAIL). It ends when QEMU ends.

Arguments:
  SOCKET       the name of the socket, which this script creates and QEMU
               connects with its serial port
  LOG          the file that everything on the console is written to
  PARTITIONS   the number of the partitions: when each has printed its last line
               (DONE:), the script reads as fast as it can, since the counters
               of COVERAGE=1 that follow are long
  BOARD        the board: only x86_64-qemu gets a slow console. The serial port
               of arm64-qemu stops the whole virtual processor until the
               console has taken a character, whatever the kernel does
  -h, --help   show this help

tests/run_test.sh runs it for tests/timing. To run the test, from the top-level
directory:

    make run-timing
'''

# A line of 38400 baud: a character has 10 bits, with its start and stop bits.
BYTES_PER_SECOND = 38400 / 10

# So many bytes are read at a time, as many as the serial port of a PC keeps.
PIECE = 16

# The boards whose console can be slow (see BOARD in HELP).
SLOW_BOARDS = ['x86_64-qemu']

# The last line of each partition has this text.
LAST_LINE = b'DONE:'

# A line that P2 writes: 64 characters with the line feed. The parentheses are
# around its number.
# Example: "load 000017 ..................................................."
LOAD_LINE = re.compile(rb'load (\d{6}) \.{51}')

# The beginning of such a line, also of one that isn't complete.
# Example: "load 0"
LOAD_BEGIN = re.compile(rb'load \d')

# What P2 writes after the lines of the kernel.
# Example: "P2: the kernel has written 5312 lines"
KERNEL_END = re.compile(rb'P2: the kernel has written (\d+) lines\n')

# A line of the kernel, for each wrong system call of P2.
KERNEL_LINE = b'Tried to use syscall 1000\n'

# What the kernel writes instead of characters that it has lost.
# Example: "[KERNEL] 1530 characters of the kernel are lost\n"
LOST = re.compile(rb'\[KERNEL\] (\d+) characters of the kernel are lost\n')


# Makes the line with the result of a check.
#
#   name       what is checked
#   message    what is wrong, or an empty text
def result_line(name, message):
    if message == '':
        line = 'TEST console: %s: PASS\n' % name
    else:
        line = 'TEST console: %s: FAIL (%s)\n' % (name, message)
    # encode() makes bytes of a text.
    return line.encode()


# Checks that the lines of P2 are complete, and that none is missing.
#
#   text       everything on the console
#   returns    what is wrong, or an empty text
def check_load(text):
    number = 0
    for line in text.split(b'\n'):
        if LOAD_BEGIN.search(line) is None:
            continue
        number = number + 1
        match = LOAD_LINE.fullmatch(line)
        if match is None:
            return 'the line %d is "%s"' % (number, line.decode('latin-1'))
        if int(match.group(1)) != number:
            return 'the line %d is missing' % number
    if number == 0:
        return 'P2 has written nothing'
    return ''


# Checks that the characters of the kernel which are on the console, and those
# which the kernel says are lost, are as many as it has written.
#
#   text       everything on the console
#   returns    what is wrong, or an empty text
def check_kernel(text):
    end = KERNEL_END.search(text)
    if end is None:
        return 'P2 has not said what the kernel has written'
    written = int(end.group(1)) * len(KERNEL_LINE)

    lost = 0
    for match in LOST.finditer(text):
        lost = lost + int(match.group(1))

    # Only complete lines: the kernel loses a line as a whole.
    shown = text.count(KERNEL_LINE) * len(KERNEL_LINE)
    if shown + lost != written:
        return ('%d characters written, but %d shown in complete lines and %d '
                'lost' % (written, shown, lost))
    return ''


# Creates the socket and waits until QEMU connects.
#
#   name       the name of the socket
#   returns    the connection
def wait_for_qemu(name):
    # The socket of the last run is still there.
    if os.path.exists(name):
        os.remove(name)
    listener = socket.socket(socket.AF_UNIX)
    listener.bind(name)
    listener.listen(1)
    connection, address = listener.accept()
    listener.close()
    return connection


# Copies the console into the file until QEMU ends. The results of the checks
# come before the last line of the last partition: with that line, the test is
# over for run_test.sh.
#
#   connection    the connection with QEMU
#   log           the file
#   partitions    the number of the partitions
#   is_slow       whether the console is slow
def copy_console(connection, log, partitions, is_slow):
    # Everything on the console, without returns (\r). A bytearray grows at its
    # end, like a buffer with realloc(). "text + data" would copy the whole text
    # for each piece, and on arm64, P2 writes 800 KB in all.
    text = bytearray()
    line = b''              # the line that isn't complete yet
    lines_done = 0          # how many partitions have written their last line
    # The time at which the serial line is ready for the next piece.
    ready = time.monotonic()

    while True:
        data = connection.recv(PIECE)
        if len(data) == 0:
            # QEMU has closed the connection.
            log.write(line)
            return

        if lines_done < partitions:
            text.extend(data.replace(b'\r', b''))
        line = line + data
        if b'\n' in line:
            # Everything up to the last line feed goes into the file.
            end = line.rindex(b'\n') + 1
            if LAST_LINE in line[:end] and lines_done < partitions:
                lines_done = lines_done + line[:end].count(LAST_LINE)
                if lines_done >= partitions:
                    log.write(result_line('the lines of P2 are complete',
                                          check_load(text)))
                    log.write(result_line('no character of the kernel is '
                                          'missing', check_kernel(text)))
            log.write(line[:end])
            log.flush()
            line = line[end:]

        if is_slow and lines_done < partitions:
            # A line that had nothing to transport doesn't make up for it.
            now = time.monotonic()
            if ready < now:
                ready = now
            ready = ready + len(data) / BYTES_PER_SECOND
            time.sleep(ready - now)


# Runs the script.
#
#   name          the name of the socket
#   path          the name of the file
#   partitions    the number of the partitions
#   board         the name of the board
def main(name, path, partitions, board):
    connection = wait_for_qemu(name)
    # The letter b stands for binary files, as in fopen() of C, and the letter a
    # for adding to the file.
    with open(path, 'ab') as log:
        try:
            copy_console(connection, log, partitions, board in SLOW_BOARDS)
        except ConnectionResetError:
            # QEMU was ended while it was writing.
            pass
    connection.close()
    os.remove(name)


if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    if len(sys.argv) != 5:
        sys.stderr.write(HELP)
        sys.exit(2)
    main(sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4])
