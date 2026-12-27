# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# GDB session of the GDB server test (see run_gdb_test.sh): connects to
# the GDB server at $GDB_TARGET, runs the checks of smoke.py, interrupts
# the system twice, or more often if GDB itself takes the second
# interrupt (run_gdb_test.sh sends SIGINT to GDB after each line
# GDB-TEST-INTERRUPT <n>) and detaches.
#
# Modified by Kirill Brazhnikov, 2026-11-05: the board is given in
# $GDB_BSP (x86_64-qemu or arm64-qemu); the kernel's hardware breakpoints
# and watchpoints are checked.
#
# Modified by Kirill Brazhnikov, 2026-12-24: the 'next' that is interrupted
# has a count: clang gives every line of the polling loop code of its own, so
# that a single one ends.
#
# Modified by Kirill Brazhnikov, 2026-12-25: that 'next' is in smoke.py
# (interrupt_step()), which runs it again if GDB itself has taken the Ctrl-C.
#
# Modified by Kirill Brazhnikov, 2026-12-26: $GDB_COMMANDS, the script that make
# has written for GDB, is given instead of the board; breakpoints while a
# partition is being loaded are checked.

set pagination off
set confirm off
python
import os
gdb.execute("source " + os.environ["GDB_COMMANDS"])
end
source smoke.py

python connect()
python check_connection()
python check_load()
python check_breakpoints()
python check_registers()
python check_memory()
python check_watchpoint()
python check_breakpoints_both()
python check_breakpoint_hidden()
python check_kernel_hw()
python check_kernel_memory()
python check_time_stops()

# The output goes to a file: flush it, run_gdb_test.sh waits for the line.
python gdb.write("GDB-TEST-INTERRUPT 1\n"); gdb.flush()
continue
python check_interrupt()

# Into the polling loop of the GDB partition: the last 'next', of very many
# steps, doesn't end by itself.
next
next
next
python interrupt_step()
python check_interrupt_step()

# GDB still takes the interrupted 'next' for in progress, and would
# restart it on detach: resume to a breakpoint first.
tbreak gdb_marker
continue

detach inferiors 2 3
inferior 1
detach
echo GDB-TEST-END\n
