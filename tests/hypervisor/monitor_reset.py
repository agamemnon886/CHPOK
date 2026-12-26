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
# A part of the case reset of the hypervisor tests (run_hv_test.sh). It types
# reset in the monitor of a JetOS kernel that runs in a VM, and waits until the
# kernel has started again. QEMU connects the console of the VM with a TCP port
# of this computer. The steps are in STEPS below. Everything that the console
# shows is written into a file.
#
# Modified by Kirill Brazhnikov, 2026-12-25: -h and --help show how to run it,
# and so does a wrong number of arguments.
#
# Modified by Kirill Brazhnikov, 2026-12-26: written anew in simple steps with
# comments, for readers who know C better than Python.

import os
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
Usage: python3 tests/hypervisor/monitor_reset.py PORT LOG TIMEOUT
       python3 tests/hypervisor/monitor_reset.py -h | --help

Types reset in the monitor of a JetOS kernel that runs in a VM, and waits until
the kernel has started again. The exit status is 1 if it doesn't.

Arguments:
  PORT         the TCP port of this computer that QEMU gives the console of the
               VM
  LOG          the file that everything on the console is written to
  TIMEOUT      the seconds that all this may take
  -h, --help   show this help

The case reset of the hypervisor tests runs it. How to run that, from the
top-level directory, after make hv-test has built it:

    tests/hypervisor/run_hv_test.sh reset
'''

# What the kernel writes when it has started. b'...' are bytes: a connection
# doesn't transport texts.
STARTED = b'JET OS kernel initialized'

# The steps: what the script waits for, how often this has to be on the console
# since the beginning, and what it types then, or None.
STEPS = [
    (STARTED, 1, b'\n'),
    # The return key has opened the monitor, which shows its prompt.
    (b'K> ', 1, b'reset\n'),
    (b'Rebooting', 1, None),
    # The kernel has started for the second time.
    (STARTED, 2, None),
]

# Times in seconds.
RETRY_TIME = 0.2            # between two attempts to connect
CONNECT_TIME = 1.0          # for one of them
RECEIVE_TIME = 0.2          # as long as this, recv() waits for new bytes
TYPE_TIME = 0.5             # before something is typed


# Connects to the console. QEMU may not have started yet.
#
#   port        the TCP port
#   deadline    the time when the script gives up
#   returns     the connection (a socket), or None
def connect(port, deadline):
    while time.time() < deadline:
        try:
            return socket.create_connection(('127.0.0.1', port),
                                            timeout=CONNECT_TIME)
        except OSError:
            time.sleep(RETRY_TIME)
    return None


# The console of the VM.
class Console:
    def __init__(self, connection, log, deadline):
        self.connection = connection    # the socket
        self.log = log                  # the file for everything that it shows
        self.deadline = deadline        # the time when the script gives up
        self.received = b''             # everything that it has shown

    # Waits until the console has shown something.
    #
    #   expected    the bytes that it has to show
    #   times       how often, since the beginning
    #   returns     whether it has shown them; False if the time is over, or if
    #               QEMU has ended
    def wait_for(self, expected, times):
        while self.received.count(expected) < times:
            if time.time() >= self.deadline:
                return False
            try:
                data = self.connection.recv(4096)
            except socket.timeout:
                # Nothing new yet.
                continue
            if len(data) == 0:
                # QEMU has closed the connection.
                return False
            self.received += data
            self.log.write(data)
            # The file has it at once, not only at the end.
            self.log.flush()
        return True


# Runs the script, as HELP says.
#
#   port       the TCP port of the console
#   path       the name of the file for everything on the console
#   timeout    the seconds that all this may take
#   returns    the exit status: 0 if the kernel has started again, otherwise 1
def main(port, path, timeout):
    deadline = time.time() + timeout
    connection = connect(port, deadline)
    if connection is None:
        print('monitor_reset.py: no connection to port %d' % port)
        return 1
    connection.settimeout(RECEIVE_TIME)

    # The letter b stands for binary files, as in fopen() of C.
    with open(path, 'wb') as log:
        console = Console(connection, log, deadline)
        for expected, times, answer in STEPS:
            if not console.wait_for(expected, times):
                # decode() makes a text of bytes.
                print('monitor_reset.py: no "%s" (%d) on the console'
                      % (expected.decode(), times))
                return 1
            if answer is not None:
                time.sleep(TYPE_TIME)
                connection.sendall(answer)
    connection.close()
    return 0


if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    if len(sys.argv) != 4:
        sys.stderr.write(HELP)
        sys.exit(2)
    sys.exit(main(int(sys.argv[1]), sys.argv[2], float(sys.argv[3])))
