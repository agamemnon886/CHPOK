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
# The checks of the test of the GDB server. This script runs inside of GDB:
# smoke.gdb loads it, and then calls its functions one after the other, in the
# order in which they are here. Each check writes a line,
#
#   GDB-TEST <name>: PASS
#   GDB-TEST <name>: FAIL <what was there instead>
#
# and run_gdb_test.sh counts these lines.
#
# GDB brings the module gdb. The script uses these functions of it most:
#
#   gdb.execute('stepi')            runs a command of GDB
#   gdb.parse_and_eval('$pc')       computes an expression, like the command
#                                   print
#   gdb.selected_inferior()         what has stopped: GDB calls each program
#                                   that it debugs an inferior
#
# Modified by Kirill Brazhnikov, 2026-11-05: the register checks depend on
# the architecture (x86-64 or AArch64); check_kernel_hw() is new; the
# registers of another process of the stopped partition are checked.
#
# Modified by Kirill Brazhnikov, 2026-11-15: a comment names kernel/csps
# (it was kernel/arch).
#
# Modified by Kirill Brazhnikov, 2026-12-24: check_interrupt_step() is for a
# 'next' with a large count (smoke.gdb). connect() lets the system run until
# both partitions have created their processes, which slow code may not have
# done yet when GDB connects; check_connection() checks that GDB finds the
# sources.
#
# Modified by Kirill Brazhnikov, 2026-12-25: check_connection() looks for the
# sources of the kernel and of P1, whichever of them GDB has stopped in.
# interrupt_step() interrupts the 'next' of check_interrupt_step(), again if
# GDB itself has taken the Ctrl-C. check_breakpoints_both() ends in P1,
# whichever partition has stopped last. connect() connects again if GDB has got
# the first answer of the server twice.
# Run by another program than GDB, the script shows how to run it.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the debug information has /src for
# the top-level directory (it was /jetos); written anew in simple steps with
# comments, for readers who know C better than Python; check_load() is new:
# breakpoints while a partition is being loaded.
#
# Modified by Kirill Brazhnikov, 2026-12-27: the name of the workers has 30
# characters. check_kernel_memory() is new. The memory of the kernel has the
# output buffer of the console.

import os
import sys
import time

HELP = '''\
Usage: source smoke.py (a command of GDB, see tests/gdbserver/smoke.gdb)

The checks of the test of the GDB server. GDB runs them: they need the module
gdb of its Python.

How to run the test, from the top-level directory:

    make gdb-test                   # x86_64
    make BSP=arm64-qemu gdb-test    # arm64
'''

# Only GDB has the module gdb. Without it, the script shows its help.
try:
    import gdb
except ImportError:
    if '-h' in sys.argv or '--help' in sys.argv:
        sys.stdout.write(HELP)
        sys.exit(0)
    sys.stderr.write(HELP)
    sys.exit(2)

# The numbers of the inferiors: the kernel and the two partitions. The numbers
# of their processes are the same.
KERNEL = 1
P1 = 2
P2 = 3

# A worker process of each partition calls gdb_marker() every 100 ms. This is
# how many of these periods connect() waits at most until the partitions have
# created their processes, and check_breakpoints_both() until P1 stops.
MAX_PERIODS = 20

# The name of this process has 30 characters, the most that a name can have.
WORKER = 'worker_whose_name_has_30_chars'

# How often connect_to_server() connects at most, and what is in the error of
# GDB if it has got the answer to its first request, qSupported, twice.
MAX_CONNECTIONS = 3
ANSWERED_TWICE = '\'vMustReplyEmpty\': PacketSize='

# The number of the last Ctrl-C that the test asks run_gdb_test.sh for: the
# first is for a running system, the others are for interrupt_step(), until one
# reaches the server.
MAX_INTERRUPTS = 6

# The size of a page, in bytes.
PAGE_SIZE = 4096

# The value that the register checks write into a register.
TEST_VALUE = 0x1234567890

# check_time_stops() holds the system for so many seconds between two periods of
# P1. In the time of the system, these have to be less than so many nanoseconds
# apart. (Without the stop, they are 100 ms apart.)
HOLD_TIME = 3
MAX_DISTANCE = 2000000000

# The signal of the last stop, such as 'SIGINT'; None if it had no signal.
last_signal = None


# GDB calls this function each time the system stops.
def on_stop(event):
    # A function has to say so if it writes a variable of the file.
    global last_signal
    # Only a stop with a signal has this member. For another one, getattr()
    # returns None.
    last_signal = getattr(event, 'stop_signal', None)


gdb.events.stop.connect(on_stop)


# ----------------------------------------------------------------------------
# What all checks use
# ----------------------------------------------------------------------------

# Writes the result of a check.
#
#   name      its name
#   is_ok     whether it has passed
#   detail    what was there instead, for the message; '' if there is nothing
#             to say
def check(name, is_ok, detail):
    if is_ok:
        print('GDB-TEST %s: PASS' % name)
    else:
        print('GDB-TEST %s: FAIL %s' % (name, detail))


# Runs a command of GDB and returns the text that it writes.
def output_of(command):
    return gdb.execute(command, to_string=True)


# Returns the value of an expression, such as '$pc' or 'gdb_counter', as an
# integer.
def value_of(expression):
    return int(gdb.parse_and_eval(expression))


# Returns the number of the inferior that has stopped: KERNEL, P1 or P2.
def stopped_inferior():
    return gdb.selected_inferior().num


# Returns the name of the function in which the system has stopped, or None if
# GDB doesn't know it.
def stopped_function():
    function = gdb.selected_frame().function()
    if function is None:
        return None
    return function.name


# Returns the lines of a text that have a word in them.
def lines_with(text, word):
    found = []
    for line in text.splitlines():
        if word in line:
            found.append(line)
    return found


# Sets a breakpoint at gdb_marker() that stops only P1. The code of both
# partitions is at the same address: GDB finds the function in both of them, and
# the breakpoint has two locations. That of P2 is disabled.
#
#   returns    the address of the breakpoint
def break_in_p1():
    gdb.execute('break gdb_marker')
    breakpoint = gdb.breakpoints()[-1]
    address = None
    for location in breakpoint.locations:
        if P2 in location.thread_groups:
            location.enabled = False
        else:
            address = location.address
    return address


# ----------------------------------------------------------------------------
# The connection
# ----------------------------------------------------------------------------

# Connects GDB. QEMU starts the system only then, so on a busy machine the first
# answer can take long. After the remotetimeout of GDB_commands, GDB sends its
# first request again, the server answers both, and GDB takes the second answer
# for that to its next request and gives up. The system is up by then, so GDB
# connects again.
def connect_to_server():
    for n in range(1, MAX_CONNECTIONS + 1):
        try:
            gdb.execute('target extended-remote ' + os.environ['GDB_TARGET'])
            return
        except gdb.error as error:
            if ANSWERED_TWICE not in str(error) or n == MAX_CONNECTIONS:
                # The error goes on to smoke.gdb and ends the test.
                raise
            print('GDB connects again: %s' % error)


# Connects GDB and waits until both partitions have created their processes. The
# server answers as soon as the kernel polls it, which may be before that. So
# the system runs on, a period of a worker at a time.
def connect():
    connect_to_server()
    for period in range(MAX_PERIODS):
        threads = output_of('info threads')
        if 'P1.worker' in threads and 'P2.worker' in threads:
            break
        # A breakpoint for one stop.
        gdb.execute('tbreak gdb_marker')
        gdb.execute('continue')


# Returns whether GDB finds the source file of a function. The debug information
# has /src in the place of the top-level directory, and GDB_commands tells GDB
# where that is.
#
#   number      the inferior that has the function
#   function    its name
def source_found(number, function):
    for inferior in gdb.inferiors():
        if inferior.num != number:
            continue
        # The files with the code of this inferior.
        for file in inferior.progspace.objfiles():
            symbol = file.lookup_global_symbol(function)
            if symbol is not None:
                # The name in the debug information, and the one that GDB has
                # made of it.
                source = symbol.symtab
                return (source.filename.startswith('/src/')
                        and os.path.isfile(source.fullname()))
    return False


def check_connection():
    processes = []
    for inferior in gdb.inferiors():
        processes.append(inferior.pid)
    processes.sort()
    check('attached to the kernel and both partitions',
          processes == [KERNEL, P1, P2], str(processes))
    threads = output_of('info threads')
    check('kernel threads listed', 'GDB.kernel_thread' in threads, threads)
    check('P1 processes listed', 'P1.worker' in threads, threads)
    check('P2 processes listed', 'P2.worker' in threads, threads)
    # Behind the name of a process, the server writes a space and its state.
    # The name comes from the partition without a 0 at its end, so a mistake
    # in the kernel would show what is behind it in the memory.
    check('P1: all 30 characters of a name, and no others',
          'P1.' + WORKER + ' ' in threads, threads)
    check('P2: all 30 characters of a name, and no others',
          'P2.' + WORKER + ' ' in threads, threads)
    check('the source of the kernel is found',
          source_found(KERNEL, 'pok_fatal'), '')
    check('the source of P1 is found', source_found(P1, 'gdb_marker'), '')


# ----------------------------------------------------------------------------
# Breakpoints while a partition is being loaded
# ----------------------------------------------------------------------------

# The kernel can need more than one time slot to load a partition, so GDB can
# stop the system in the middle of it. The server must not write into the code
# then: the code under a breakpoint would get lost. This check stops the system
# at the start and at the end of a load, with two hardware breakpoints in the
# kernel, and sets a breakpoint in between.
def check_load():
    # This breakpoint has to stay when P1 starts again. It is in both
    # partitions, but only P1 gets there: P2 has already run main().
    gdb.execute('break main')
    # The worker of P1 now starts the partition again.
    gdb.execute('inferior %d' % P1)
    gdb.execute('set var worker::gdb_restart = 1')

    # The thread of the GDB partition, for which stops in the kernel are
    # reported (check_kernel_hw()).
    gdb.execute('thread 1.2')
    gdb.execute('hbreak jet_loader_elf_load')
    gdb.execute('hbreak jet_gdb_space_loaded')
    gdb.execute('continue')
    function = stopped_function()
    check('load: stops before P1 is loaded', function == 'jet_loader_elf_load',
          str(function))

    # The memory still has the code from before, which is the same. So that a
    # mistake shows, zeros are written to the place of the breakpoint.
    gdb.execute('inferior %d' % P1)
    inferior = gdb.selected_inferior()
    address = break_in_p1()
    code = bytes(inferior.read_memory(address, 4))
    inferior.write_memory(address, bytes(4))
    gdb.execute('thread 1.2')
    gdb.execute('continue')
    function = stopped_function()
    check('load: stops after P1 is loaded', function == 'jet_gdb_space_loaded',
          str(function))

    # GDB has removed its breakpoints for this stop.
    gdb.execute('inferior %d' % P1)
    seen = bytes(inferior.read_memory(address, 4))
    check('load: the code is that of the image', seen == code,
          '%s, not %s' % (seen.hex(), code.hex()))

    # Now it sets them again. P1 starts.
    gdb.execute('thread 1.2')
    gdb.execute('continue')
    function = stopped_function()
    check('load: a breakpoint stays when P1 starts again',
          stopped_inferior() == P1 and function == 'main', str(function))
    gdb.execute('continue')
    function = stopped_function()
    check('load: the new breakpoint stops P1',
          stopped_inferior() == P1 and function == 'gdb_marker', str(function))

    # Without the instruction under the breakpoint, gdb_counter would get
    # another value.
    gdb.execute('delete')
    gdb.execute('finish')
    counter = value_of('gdb_counter')
    check('load: the code under the breakpoint runs', counter == 1,
          'the counter is %d' % counter)


# ----------------------------------------------------------------------------
# Breakpoints and steps in P1
# ----------------------------------------------------------------------------

def check_breakpoints():
    break_in_p1()

    # The worker calls gdb_marker() in each period and then adds 1 to
    # gdb_counter.
    last_counter = None
    for i in range(3):
        gdb.execute('continue')
        inferior = stopped_inferior()
        check('breakpoint %d stops P1' % i, inferior == P1,
              'inferior %d' % inferior)
        function = stopped_function()
        check('breakpoint %d in gdb_marker' % i, function == 'gdb_marker',
              str(function))
        counter = value_of('gdb_counter')
        if last_counter is not None:
            check('breakpoint %d: next period' % i,
                  counter == last_counter + 1,
                  '%d after %d' % (counter, last_counter))
        last_counter = counter

    check('backtrace', 'worker' in output_of('bt'), '')

    # Another process of the partition which has stopped shows its own
    # registers: P1's main process waits in a system call.
    threads = output_of('info threads')
    main = lines_with(threads, 'P1.main')
    check('other thread of the stopped partition',
          len(main) == 1 and 'lja_do_syscall' in main[0], threads)

    old_pc = value_of('$pc')
    gdb.execute('stepi')
    check('stepi', value_of('$pc') != old_pc, '')
    gdb.execute('finish')
    function = stopped_function()
    check('finish returns to worker', function == 'worker', str(function))
    counter = value_of('gdb_counter')
    check('gdb_marker has written the counter', counter == last_counter + 1,
          '%d after %d' % (counter, last_counter))


# ----------------------------------------------------------------------------
# Registers and memory of P1
# ----------------------------------------------------------------------------

def check_registers():
    if gdb.selected_inferior().architecture().name() == 'aarch64':
        check_registers_aarch64()
    else:
        check_registers_x86_64()


# Checks that GDB gets a register, or that it doesn't. It shows a register that
# the server doesn't send as <unavailable>.
#
#   name           the name of the check
#   register       the register, such as '$xmm0'
#   is_expected    whether the server has to send it
def check_available(name, register, is_expected):
    is_there = 'unavailable' not in output_of('p ' + register)
    check(name, is_there == is_expected, '')


def check_registers_x86_64():
    check('rip is the PC', value_of('$rip') == value_of('$pc'), '')
    # The lowest two bits are 3 in the user mode.
    check('user code segment', value_of('$cs') & 3 == 3, '')
    # The registers that control the floating-point unit still have the values
    # with which the kernel starts a process. In mxcsr, 0xffbf are the bits that
    # every processor has.
    check('fctrl', value_of('$fctrl') == 0x37f, output_of('p/x $fctrl'))
    check('mxcsr', value_of('$mxcsr') & 0xffbf == 0x1f80,
          output_of('p/x $mxcsr'))
    check_available('xmm0 available', '$xmm0', True)
    check_available('st0 available', '$st0', True)
    check_available('ds is not available', '$ds', False)

    # Write a register and read it back.
    gdb.execute('set var $r12 = %#x' % TEST_VALUE)
    check('write r12', value_of('$r12') == TEST_VALUE, '')


def check_registers_aarch64():
    # The lowest five bits of cpsr are the exception level: 0 is the user mode.
    check('EL0', value_of('$cpsr') & 0x1f == 0, output_of('p/x $cpsr'))
    # The memory of the partitions starts at 0x100000000 (jetos/csps/arm64).
    sp = value_of('$sp')
    check('user stack', sp >> 32 == 1, '%#x' % sp)
    check_available('v0 available', '$v0', True)
    check_available('v31 available', '$v31', True)
    check_available('fpcr available', '$fpcr', True)
    check_available('fpsr available', '$fpsr', True)

    # Write a register and read it back. Then write the old value: the process
    # goes on with it.
    old_value = value_of('$x19')
    gdb.execute('set var $x19 = %#x' % TEST_VALUE)
    check('write x19', value_of('$x19') == TEST_VALUE, '')
    gdb.execute('set var $x19 = %d' % old_value)

    # A thread of the kernel has no floating-point registers.
    thread = gdb.selected_thread()
    gdb.execute('thread 1.2')
    check_available('kernel thread: no v0', '$v0', False)
    thread.switch()


# P1 prints this value at the end of the test, and run_gdb_test.sh looks for it.
def check_memory():
    gdb.execute('set var gdb_poke = 42')
    check('write memory', value_of('gdb_poke') == 42, '')


# ----------------------------------------------------------------------------
# Watchpoints and breakpoints in both partitions
# ----------------------------------------------------------------------------

# A watchpoint in P2: P1 has its gdb_counter at the same address, but must not
# stop.
def check_watchpoint():
    gdb.execute('delete')
    gdb.execute('inferior %d' % P2)
    output = output_of('watch gdb_counter')
    check('hardware watchpoint', 'Hardware watchpoint' in output, output)
    for i in range(2):
        old_counter = value_of('gdb_counter')
        gdb.execute('continue')
        inferior = stopped_inferior()
        check('watchpoint %d stops P2' % i, inferior == P2,
              'inferior %d' % inferior)
        counter = value_of('gdb_counter')
        check('watchpoint %d: new value' % i, counter == old_counter + 1,
              '%d after %d' % (counter, old_counter))
    gdb.execute('delete')


# Breakpoints in both partitions. Before the system goes on, GDB lets the
# stopped process make one step over its breakpoint. No other process may run
# during this step: it could reach the breakpoint of the other partition.
def check_breakpoints_both():
    gdb.execute('break gdb_marker')
    # A set has each partition only once.
    stopped = set()
    for i in range(6):
        gdb.execute('continue')
        stopped.add(stopped_inferior())
        function = stopped_function()
        check('breakpoint in both partitions %d' % i, function == 'gdb_marker',
              str(function))
    check('both partitions stop', stopped == {P1, P2}, str(stopped))

    # The next checks go on from the worker of P1. After a stop in P2, GDB would
    # take another thread of P1, maybe one without registers, from which it
    # can't continue.
    for period in range(MAX_PERIODS):
        if stopped_inferior() == P1:
            break
        gdb.execute('continue')
    gdb.execute('delete')


# The server writes its breakpoints into the code. GDB doesn't know which
# instructions were there: if it reads the code, the server has to give it the
# instructions of the program. Otherwise, GDB would take the breakpoint for one
# of the program itself, and skip it.
def check_breakpoint_hidden():
    gdb.execute('inferior %d' % P1)
    inferior = gdb.selected_inferior()
    address = value_of('&gdb_marker')
    code = bytes(inferior.read_memory(address, 4))
    # GDB usually removes its breakpoints when the system stops. Now it doesn't.
    gdb.execute('set breakpoint always-inserted on')
    gdb.execute('break *%#x' % address)
    seen = bytes(inferior.read_memory(address, 4))
    check('breakpoint hidden from memory reads', seen == code,
          '%s, not %s' % (seen.hex(), code.hex()))

    # The breakpoint stays if GDB writes to its place.
    inferior.write_memory(address, code)
    gdb.execute('continue')
    pc = value_of('$pc')
    check('breakpoint kept after a write', pc == address,
          '%#x, not %#x' % (pc, address))
    check('breakpoint after a write stops P1', stopped_inferior() == P1, '')
    gdb.execute('delete')
    gdb.execute('set breakpoint always-inserted off')


# ----------------------------------------------------------------------------
# The kernel
# ----------------------------------------------------------------------------

# Returns the name of the source in which the system has stopped, or None if GDB
# doesn't know it.
def stopped_source():
    place = gdb.selected_frame().find_sal()
    if place.symtab is None:
        return None
    return place.symtab.filename


# Hardware breakpoints and watchpoints work in the kernel too: the debug
# registers of the processor have them, whatever runs. GDB gets the stop for the
# thread of the partition that is running.
def check_kernel_hw():
    # The thread of the GDB partition. 1.1 is that of the Monitor: it has no
    # registers, and GDB can't go on from such a thread.
    gdb.execute('thread 1.2')
    output = output_of('hbreak jet_on_tick')
    check('hardware breakpoint in the kernel', 'Hardware assisted' in output,
          output)
    for i in range(2):
        gdb.execute('continue')
        function = stopped_function()
        check('kernel hbreak %d stops in jet_on_tick' % i,
              function == 'jet_on_tick', str(function))
    gdb.execute('delete')

    # The scheduler writes this variable each time it changes the partition.
    output = output_of('watch current_partition')
    check('hardware watchpoint in the kernel', 'Hardware watchpoint' in output,
          output)
    for i in range(2):
        old_partition = value_of('current_partition')
        gdb.execute('continue')
        partition = value_of('current_partition')
        source = stopped_source()
        check('kernel watchpoint %d: value changed' % i,
              partition != old_partition,
              '%#x, was %#x' % (partition, old_partition))
        check('kernel watchpoint %d stops in the kernel' % i,
              source is not None and '/kernel/' in source, str(source))
    gdb.execute('delete')


# The kernel takes all memory from its heap when it starts. deployment.c has
# worked out for the configuration how much this is, and the build has checked
# that so much is there. Here is what the kernel has really taken.
def check_kernel_memory():
    # The thread of the GDB partition, as in check_kernel_hw().
    gdb.execute('thread 1.2')
    # The heap begins with the first page behind the image of the kernel. The
    # function that gives memory has its end in a static variable.
    start = value_of('(unsigned long) &__pok_end') + PAGE_SIZE - 1
    start = start // PAGE_SIZE * PAGE_SIZE
    end = value_of('(unsigned long) ja_mem_alloc_aligned::heap_end')
    needed = (value_of('jet_kernel_memory.tables')
              + value_of('jet_kernel_memory.stacks')
              + value_of('jet_kernel_memory.messages')
              + value_of('jet_kernel_memory.console'))
    is_ok = end - start == needed
    if gdb.lookup_global_symbol('__wrap_pok_sched_start') is not None:
        # COVERAGE=1: the sums of the counters need more memory.
        is_ok = end - start > needed
    check('the kernel has taken the memory that deployment.c says', is_ok,
          '%d bytes, not %d' % (end - start, needed))


# The time of the system doesn't run while GDB holds the system.
def check_time_stops():
    break_in_p1()
    gdb.execute('continue')
    # The worker writes the time into gdb_time before it calls gdb_marker().
    before = value_of('gdb_time')
    time.sleep(HOLD_TIME)
    gdb.execute('continue')
    after = value_of('gdb_time')
    check('system time stopped while held',
          stopped_inferior() == P1 and after - before < MAX_DISTANCE,
          '%d ms between two periods' % ((after - before) // 1000000))
    gdb.execute('delete')


# ----------------------------------------------------------------------------
# Ctrl-C
# ----------------------------------------------------------------------------

# run_gdb_test.sh has sent Ctrl-C to GDB while the system was running. The
# system stops in the thread of the GDB partition, which has the server.
def check_interrupt():
    check('interrupt: SIGINT', last_signal == 'SIGINT', str(last_signal))
    inferior = stopped_inferior()
    check('interrupt stops in the GDB partition', inferior == KERNEL,
          'inferior %d' % inferior)
    threads = output_of('info threads')
    # A * marks the selected thread in the list.
    selected = []
    for line in threads.splitlines():
        if line.startswith('*'):
            selected.append(line)
    check('interrupt: GDB thread',
          len(selected) == 1 and 'GDB.kernel_thread' in selected[0], threads)


# Lets the function that the polling loop of the GDB partition has called run to
# its end, if the system has stopped in one. The server uses those functions
# too, so a 'next' there would put a breakpoint into the code of the server,
# which is fatal (README.md).
def back_to_polling_loop():
    # GDB may have been interrupted while it read the stack, and would go on
    # with the part that it had read.
    gdb.invalidate_cached_frames()
    # Go from the innermost function outwards, up to the polling loop. called is
    # the function that this loop has called.
    called = None
    frame = gdb.newest_frame()
    while frame is not None and frame.name() != 'pok_gdb_thread':
        called = frame
        frame = frame.older()
    if called is not None:
        called.select()
        gdb.execute('finish')


# Runs a 'next' with a large count in the polling loop of the GDB partition,
# which doesn't end by itself; run_gdb_test.sh sends Ctrl-C after each line
# GDB-TEST-INTERRUPT <n>. If it comes while GDB itself works between two steps,
# GDB ends the command (Quit) and doesn't tell the server: then the 'next' is
# run and interrupted again.
def interrupt_step():
    for n in range(2, MAX_INTERRUPTS + 1):
        gdb.write('GDB-TEST-INTERRUPT %d\n' % n)
        # The output goes to a file, and run_gdb_test.sh waits for this line.
        gdb.flush()
        try:
            gdb.execute('next 1000000')
            return
        except KeyboardInterrupt:
            back_to_polling_loop()


# Ctrl-C, which has come while the system was stopped between the steps, has to
# stop the 'next' of interrupt_step().
def check_interrupt_step():
    check('interrupt during next: SIGINT', last_signal == 'SIGINT',
          str(last_signal))
    check('interrupt during next: GDB partition',
          stopped_inferior() == KERNEL, '')
