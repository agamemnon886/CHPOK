#!/bin/sh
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
# Runs one test from tests/ in QEMU and checks its output (see
# tests/README). The test must be built first (make tests or
# make run-<name>; make run does both).
#
# Usage: tests/run_test.sh <name> [<board>]
#   <board>   x86_64-qemu (default) or arm64-qemu
#   TIMEOUT   seconds to wait for the test to finish (default 60)
#   VERBOSE   1: show the output of the test while it runs (default 0)
#   COVERAGE  1: the test was built with COVERAGE=1: wait for the counters
#             that the kernel prints after the test (jetos/kernel/coverage)
#   SANITIZE  1: the test was built with SANITIZE=1
#   OUT       the directory of the build, if not build/<board> (see board.sh)
#
# The test passes if every partition prints its "DONE: 0 failure(s)" line
# and no line contains ": FAIL" (a failed check). Exit status: 0 passed,
# 1 failed, 2 error.
#
# Modified by Kirill Brazhnikov, 2026-12-13: a failed check is a line with
# ": FAIL", no longer any line with FAIL: the names of the checks of
# __assert_fail() (HLRQ_LIBC_ASSERT___ASSERT_FAIL_..) contain FAIL.
#
# Modified by Kirill Brazhnikov, 2026-12-25: with COVERAGE=1, the test ends with
# the counters that the kernel prints.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the image and the log are in build/
# (OUT, SANITIZE); how QEMU runs the board is in the bsp.mk of the board
# (board.sh); the comments name the files by their new places.
#
# Modified by Kirill Brazhnikov, 2026-12-27: a test is a directory whose
# Makefile has PARTITIONS: tests/hypervisor has a Makefile, too. A test can have
# a console of its own, console.py, and options for QEMU, qemu_options. The last
# line of a partition has to be complete.
#
# Modified by Kirill Brazhnikov, 2026-12-31: a test may have a partition that is
# only built for one board (tests/isolation). The last line of a partition
# counts once, also if the partition starts again and prints it again.
#
# Modified by Kirill Brazhnikov, 2027-01-01: a test can end with a message of
# the kernel, last_message: it shuts down the module. The kernel has to write
# the name of a module that has one.

set -u

if [ $# -lt 1 ] || [ $# -gt 2 ]; then
    echo "usage: $0 <name> [<board>]" >&2
    exit 2
fi

name=$1
bsp=${2:-x86_64-qemu}
timeout=${TIMEOUT:-60}
verbose=${VERBOSE:-0}
coverage=${COVERAGE:-0}
root=$(cd "$(dirname "$0")/.." && pwd)
. "$root/tests/board.sh"
dir=$root/tests/$name
elf=$out/tests/$name/pok.elf
log=$out/tests/$name/test.log

if ! grep -q '^PARTITIONS' "$dir/Makefile" 2> /dev/null; then
    echo "$0: no test tests/$name" >&2
    exit 2
fi
if [ ! -f "$elf" ]; then
    echo "$0: $elf not found; build it with: make BSP=$bsp run-$name" >&2
    exit 2
fi

# One "DONE:" line per partition: the directories with a config.xml that are
# built for this board.
expected=0
for config in "$dir"/*/config.xml; do
    partition=$(basename "$(dirname "$config")")
    if [ -f "$out/tests/$name/$partition/part.elf" ]; then
        expected=$((expected + 1))
    fi
done

# How many partitions have printed their last line, the pattern $1. One that
# starts again may print it again: this doesn't count.
count_done() {
    grep -ao "P[0-9]* $1" "$log" | sort -u | wc -l
}

# With COVERAGE=1: whether the kernel has printed all counters.
has_counters() {
    [ "$coverage" != 1 ] || grep -aq '@cov end' "$log"
}

# The last line of the test, if the kernel prints it after those of the
# partitions. With COVERAGE=1, the test ends before: the kernel prints its
# counters as long as it still runs.
last_message=
if [ -f "$dir/last_message" ] && [ "$coverage" != 1 ]; then
    last_message=$(grep -v '^#' "$dir/last_message")
fi

# The name of the module, if its configuration gives it one: then the kernel
# writes it when it starts, and otherwise it writes none.
module=$(sed -n 's/^<chpok-configuration Name="\([^"]*\)".*/\1/p' \
    "$dir/config.xml" 2> /dev/null)

has_right_name() {
    if [ -z "$module" ]; then
        ! grep -aq '^\[KERNEL\] Module name:' "$log"
    else
        tr -d '\r' < "$log" | grep -aqx "\[KERNEL\] Module name: $module"
    fi
}

# Whether nothing follows the last message, if the test has one.
has_ended() {
    [ -z "$last_message" ] \
        || [ "$(tail -n 1 "$log" | tr -d '\r')" = "$last_message" ]
}

# In verbose mode, print the complete lines added to the log since the
# last call, without carriage returns, terminal escape sequences (the
# x86_64 BIOS clears the screen) and the lines with the counters.
shown=0
show_new_lines() {
    [ "$verbose" = 1 ] || return 0
    total=$(wc -l < "$log" | tr -d ' ')
    [ "$total" -gt "$shown" ] || return 0
    sed -n "$((shown + 1)),${total}p" "$log" \
        | LC_ALL=C awk '/@cov/ { next }
              { gsub(/\033\[[0-9;?]*[A-Za-z]|\033c|\r/, "")
                print "    " $0 }'
    shown=$total
}

[ "$verbose" = 1 ] && echo "== running tests/$name on $bsp"

# The lines of the last run mustn't be taken for this one's.
: > "$log"
# Options for QEMU that the test needs, without the lines of comment.
options=
if [ -f "$dir/qemu_options" ]; then
    options=$(grep -v '^#' "$dir/qemu_options")
fi
console_pid=
if [ -f "$dir/console.py" ]; then
    # The test has a console of its own, which writes the log. It ends when QEMU
    # does. QEMU can connect as soon as the socket is there.
    socket=$out/tests/$name/console.sock
    rm -f "$socket"
    python3 "$dir/console.py" "$socket" "$log" "$expected" "$bsp" &
    console_pid=$!
    while [ ! -S "$socket" ] && kill -0 $console_pid 2> /dev/null; do
        sleep 0.2
    done
    $qemu $options -display none -monitor none -kernel "$elf" \
        -chardev "socket,id=console,path=$socket" -serial chardev:console \
        >> "$log" 2>&1 < /dev/null &
else
    $qemu $options -nographic -kernel "$elf" > "$log" 2>&1 < /dev/null &
fi
qemu_pid=$!

# QEMU ignores SIGALRM, so wait here and kill it when the test is done,
# when QEMU stops by itself, or after the time-out. Polled 5 times a
# second.
ticks=0
while { [ "$(count_done "$last_line")" -lt "$expected" ] \
        || ! has_counters || ! has_ended; } \
    && [ "$ticks" -lt $((timeout * 5)) ] && kill -0 $qemu_pid 2> /dev/null; do
    sleep 0.2
    ticks=$((ticks + 1))
    show_new_lines
done
# What still runs after the last message has half a second to show it. QEMU
# writes a line, too, when it is stopped.
[ -z "$last_message" ] || sleep 0.5
ended=0
has_ended || ended=1
kill $qemu_pid 2> /dev/null
wait $qemu_pid 2> /dev/null
if [ -n "$console_pid" ]; then
    # It still waits if QEMU has never connected.
    kill $console_pid 2> /dev/null
    wait $console_pid 2> /dev/null
    rm -f "$socket"
fi
show_new_lines

passed=$(grep -ac 'TEST .*: PASS' "$log")
failed=$(grep -ac ': FAIL' "$log")
done_all=$(count_done "$last_line")
done_ok=$(count_done 'DONE: 0 failure(s)')
result="tests/$name on $bsp"

if [ "$failed" -eq 0 ] && [ "$done_ok" -ge "$expected" ] && has_counters \
    && [ "$ended" -eq 0 ] && has_right_name; then
    echo "PASS $result: $passed checks"
    exit 0
fi

echo "FAIL $result: $passed checks passed, $failed failed"
tr -d '\r' < "$log" | grep -a ': FAIL' | sed 's/^/    /'
if [ "$done_all" -lt "$expected" ]; then
    echo "    only $done_all of $expected partition(s) finished within ${timeout} s"
fi
has_counters || echo "    the kernel hasn't printed the counters (COVERAGE=1)"
[ "$ended" -eq 0 ] || echo "    the last line isn't \"$last_message\""
has_right_name || echo "    the name of the module isn't \"$module\""
echo "    full output: $log"
exit 1
