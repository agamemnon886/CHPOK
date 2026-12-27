# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# What the scripts that run the tests (run_test.sh, gdbserver/run_gdb_test.sh,
# hypervisor/run_hv_test.sh) need to know of the board and of the build. They
# read this file with "." after they have set
#   root   the top-level directory
#   bsp    the board
# It sets
#   qemu   how QEMU runs an image on the board (QEMU in the board's bsp.mk)
#   out    where make has built for it: OUT, which make gives, or else
#          build/<board>, with SANITIZE=1 build/<board>-sanitize and with
#          COVERAGE=1 build/<board>-coverage
#   last_line
#          the last line of each partition of a test, for grep. The line has to
#          be complete: the kernel gives the console a text in pieces, and QEMU
#          must not be ended between two of them
# and has the function wait_for_port.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the directories of the new source
# tree; wait_for_port.
#
# Modified by Kirill Brazhnikov, 2026-12-27: last_line.

qemu=$(sed -n 's/^QEMU := //p' "$root/jetos/bsps/$bsp/bsp.mk" 2> /dev/null)
if [ -z "$qemu" ]; then
    echo "$0: unknown board $bsp; use one of:" \
        "$(cd "$root/jetos/bsps" && echo *-*)" >&2
    exit 2
fi
if ! command -v "${qemu%% *}" > /dev/null; then
    echo "$0: ${qemu%% *} not found" >&2
    exit 2
fi

suffix=
[ "${SANITIZE:-0}" != 1 ] || suffix=-sanitize
[ "${COVERAGE:-0}" != 1 ] || suffix=-coverage
out=${OUT:-$root/build/$bsp$suffix}

last_line='DONE: .*failure(s)'

# Wait (polled 5 times a second, for at most $timeout seconds) until QEMU, the
# process $1 with its messages in the file $2, says that it waits for a
# connection on TCP port $3. If something else has the port, for example the
# test of the other board, QEMU ends instead, and a client would connect to that
# one: the function shows what QEMU says and returns 1.
wait_for_port() {
    ticks=0
    while ! grep -aq 'waiting for connection' "$2" 2> /dev/null; do
        if ! kill -0 "$1" 2> /dev/null \
            || [ "$ticks" -ge $((timeout * 5)) ]; then
            echo "$0: QEMU doesn't wait on TCP port $3; is it in use?" >&2
            sed 's/^/    /' "$2" >&2
            kill "$1" 2> /dev/null
            return 1
        fi
        sleep 0.2
        ticks=$((ticks + 1))
    done
}
