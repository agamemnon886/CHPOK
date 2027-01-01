# Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
# Tests the checks of the configuration: with a wrong config.xml, the build has
# to stop with the right message.
#
# This directory has a project without a mistake: config.xml, P1/config.xml and
# P2/config.xml. Each check changes something in it, writes the files into a
# directory of the build, and lets deployment.py make the deployment.c of the
# kernel from them, as the build does. If deployment.py takes the files, the
# compiler has to take deployment.c, too.
#
# Most checks change the text of one attribute: the table TEXTS has the texts
# that are possible, and those that aren't, with the message for them. The other
# checks are in the functions test_...().
#
# Each check writes a line, "TEST <name>: PASS" or "TEST <name>: FAIL (...)".
# The name begins with the requirement that is checked, if there is one
# (jetos/kernel/docs/SRQs/cfg.xml).
#
# The package lxml reads and writes the files. The script uses this part of it:
#
#   tree.iter('*')               all elements of a file
#   tree.findall(place)          the elements at a place, such as
#                                'Schedule/Slot[1]': the first <Slot> in
#                                <Schedule>
#   element.tag                  the name of an element
#   element.attrib               the table of its attributes
#   element.set(name, text)      gives an attribute another text
#   element.addnext(other)       puts another element behind this one
#   element.getparent()          the element that this one is in
#
# Modified by Kirill Brazhnikov, 2026-12-27: the memory of the kernel has the
# output buffer of the console.
#
# Modified by Kirill Brazhnikov, 2026-12-30: the attributes Environment,
# MainStack and Stacks; the entry of a partition.
#
# Modified by Kirill Brazhnikov, 2026-12-31: the attributes TimeSlice and
# SetCalendarTime; the elements IO_Ports, Named_Semaphores and Timers.
#
# Modified by Kirill Brazhnikov, 2027-01-01: the second view of a memory block.
# Its type IO. The hosts. The element Sockets. Who handles an error by default.
# The name of the module. The attribute Keys. The element Message_Queues. The
# volumes.

import contextlib
import copy
import io
import os
import re
import subprocess
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[0] = os.path.join(HERE, '..', '..', 'misc', 'scripts')
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

HELP = '''\
Usage: python3 tests/config/config_test.py --run DIRECTORY
       python3 tests/config/config_test.py -h | --help

Tests the checks of the configuration: with a wrong config.xml, the build has to
stop with the right message. The changed files are written into DIRECTORY.

It needs the packages of the build image, and the compiler with its options, so
make runs it. How to do that, from the top-level directory:

    make config-test                # the result of each check
    make config-test VERBOSE=0      # only the failed ones
'''

# This comes before the packages are loaded, which only the build image has.
if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)

from lxml import etree

from check_image import elfcheck
from common import elf_file
from generate import config_data
from generate import config_reader
from generate import deployment

# The files of the project.
CONFIG = 'config.xml'
P1 = 'P1/config.xml'
P2 = 'P2/config.xml'
FILES = [CONFIG, P1, P2]

# The places of some elements in these files.
FIRST_SLOT = 'Schedule/Slot[1]'
LAST_SLOT = 'Schedule/Slot[last()]'
CHANNEL = 'Connection_Table/Channel[1]'
SOURCE = CHANNEL + '/Source/Standard_Partition'
DESTINATION = CHANNEL + '/Destination/Standard_Partition'
RAM = 'Memory_Blocks/Memory_Block[@Name="RAM"]'
DEVICE = 'Memory_Blocks/Memory_Block[@Name="Device"]'
ERROR_LEVEL = 'System_HM_Table/System_State_Entry/Error_ID_Level'
ERROR_ACTION = 'Module_HM_Table/System_State_Entry/Error_ID_Action'
QUEUEING_PORT = 'ARINC653_Ports/Queueing_Port'
SAMPLING_PORT = 'ARINC653_Ports/Sampling_Port'
ERROR = 'HM_Table/Error'
USE_OF_RAM = 'Memory_Blocks/Memory_Block[@NameRef="RAM"]'
USE_OF_DEVICE = 'Memory_Blocks/Memory_Block[@NameRef="Device"]'
PORT_RANGE = 'IO_Ports/Port_Range'
SEMAPHORE = 'Named_Semaphores/Semaphore'
QUEUE = 'Message_Queues/Message_Queue'
RECEIVE = 'Sockets/Receive'
JOIN = 'Sockets/Join'
SEND = 'Sockets/Send'
# The volumes, in the project and in P1.
VOLUME = 'Volumes/Volume'
# The outermost element itself.
MODULE = '.'
# The host that is P1, and the multicast group.
HOST = 'Hosts/Host[1]'
GROUP = 'Hosts/Host[2]'

# How lxml writes xi: and xs: in the name of an element.
XI = '{http://www.w3.org/2001/XInclude}'
XS = '{http://www.w3.org/2001/XMLSchema}'

# The attributes that need not be there: the element and the attribute.
OPTIONAL = [
    ('chpok-configuration', 'Name'),
    ('Definition', 'Identifier'),
    ('Definition', 'System'),
    ('Definition', 'Environment'),
    ('Definition', 'SetCalendarTime'),
    ('Memory', 'Heap'),
    ('Memory', 'MainStack'),
    ('Memory', 'Stacks'),
    ('Threads', 'TimeSlice'),
    ('Threads', 'Keys'),
    ('Memory_Block', 'Type'),
    ('Memory_Block', 'UserAccess'),
    ('Queueing_Port', 'Protocol'),
    ('Volume', 'Alias'),
]

# The attributes whose text can be nearly anything: the names, a remark for
# readers, and the name of a file.
ANY_TEXT = ['Name', 'NameRef', 'PartitionName', 'PartitionNameRef', 'PortName',
            'Protocol', 'href']

# Whether the processor of the board has I/O ports: only x86_64 has them. make
# puts the name of the board into the environment.
HAS_IO_PORTS = os.environ.get('BSP', '').startswith('x86_64')

# The I/O ports of the devices that the kernel uses on x86_64-qemu, the first
# and the last one of each (BOARD_IO_PORTS_ARE_FREE() in <bsp/bsp.h>).
KERNEL_PORTS = [
    (0x20, 0x21), (0x40, 0x43), (0x61, 0x61), (0x64, 0x64), (0x70, 0x71),
    (0xa0, 0xa1), (0x2f8, 0x2ff), (0x3f8, 0x3ff),
]

# The RAM that the boards have behind the kernel, in bytes: 1008 MiB
# (BOARD_PARTITION_PHYS_START and BOARD_RAM_SIZE in <bsp/bsp.h>).
BOARD_RAM = 1008 * 1024 * 1024

# Three messages of the schema for a wrong text. The text takes the place of %s
# in a message.
NOT_A = '\'%s\' is not a'
TOO_SHORT = 'this underruns the allowed minimum length'
TOO_LONG = 'this exceeds the allowed maximum length of \'30\''

# The texts of attributes. Each line has:
#
#   the requirement
#   the file, the place of the element in it, and the attribute
#   the texts that are possible
#   the texts that aren't
#   a part of the message for these
TEXTS = [
    # How to write a number, a size, an address, a time, and yes or no.
    ('SRQ_JET_CFG_018', P1, 'Threads', 'Count',
     ['0', '10'], ['', '-1', '1.5', '1K'], NOT_A),
    ('SRQ_JET_CFG_018', P1, 'Memory', 'Bytes',
     ['307200', '300K', '1M'], ['', '-1', '1.5K', '1G', '300 K', '300k'],
     NOT_A),
    ('SRQ_JET_CFG_018', CONFIG, RAM, 'VirtualAddress',
     ['3758096384', '0xE0000000'], ['', '-4096', '0xg', '010', '4K'], NOT_A),
    ('SRQ_JET_CFG_018', CONFIG, FIRST_SLOT, 'Duration',
     ['1s', '50ms', '50000000ns', '50000000'],
     ['', '-1ms', '50us', '50 ms', '1.5s'], NOT_A),
    ('SRQ_JET_CFG_018', CONFIG, FIRST_SLOT, 'PeriodicProcessingStart',
     ['true', '1'], ['yes', 'True'], NOT_A),
    # The words.
    ('SRQ_JET_CFG_018', P2, 'Definition', 'Environment',
     ['ARINC653', 'POSIX'], ['', 'Posix', 'ARINC 653'], NOT_A),
    ('SRQ_JET_CFG_018', CONFIG, LAST_SLOT, 'Type',
     ['Spare', 'Monitor', 'GDB'], ['spare', 'Idle'], NOT_A),
    ('SRQ_JET_CFG_018', CONFIG, RAM, 'Type', ['DATA'], ['RAM'], NOT_A),
    ('SRQ_JET_CFG_018', CONFIG, DEVICE, 'Type', ['IO'], ['INPUT_OUTPUT', 'io'],
     NOT_A),
    ('SRQ_JET_CFG_018', CONFIG, 'System_HM_Table/*', 'SystemState',
     ['OS_MOD'], ['User'], NOT_A),
    # The hosts.
    ('SRQ_JET_CFG_031', CONFIG, HOST, 'Name',
     ['a', '9a', 'A-1.b', 'n' * 255],
     ['', '-a', 'a-', '.a', 'a.', 'a_b', 'a b', 'n' * 256], NOT_A),
    ('SRQ_JET_CFG_031', CONFIG, HOST, 'Name', [], ['10', '10.0.0.2'],
     'host %s: the name has only digits'),
    ('SRQ_JET_CFG_031', CONFIG, HOST, 'Name', [], ['GROUP-1.all'],
     'two hosts have the name group-1.all'),
    ('SRQ_JET_CFG_031', CONFIG, HOST, 'Address',
     ['1.0.0.0', '126.255.255.255', '128.0.0.1', '223.255.255.255'],
     ['', '10.0.0', '10.0.0.0.1', '10.0.0.256', '010.0.0.1', '10.0.0.1 ',
      '1000.0.0.1'],
     NOT_A),
    ('SRQ_JET_CFG_031', CONFIG, HOST, 'Address', [],
     ['0.0.0.1', '127.0.0.1', '224.0.0.2', '255.255.255.255'],
     'a partition can\'t have the address %s'),
    ('SRQ_JET_CFG_031', CONFIG, GROUP, 'Address',
     ['224.0.0.0', '239.255.255.255'],
     ['10.0.0.2', '223.255.255.255', '240.0.0.0'],
     'from 224.0.0.0 to 239.255.255.255, not %s'),
    ('SRQ_JET_CFG_031', CONFIG, HOST, 'PartitionNameRef', ['p1'],
     ['P3'], 'host first: there is no partition "%s"'),
    ('SRQ_JET_CFG_032', CONFIG, HOST, 'PartitionNameRef', [],
     ['P2'], 'partition P1: it has <Sockets>, but no <Host>'),
    # The sockets. The names of hosts are checked where the hosts are.
    ('SRQ_JET_CFG_032', P1, JOIN, 'HostNameRef', ['GROUP-1.all'], ['a_b'],
     NOT_A),
    ('SRQ_JET_CFG_032', P1, JOIN, 'HostNameRef', [], ['group'],
     'partition P1: <Join>: there is no host "%s"'),
    ('SRQ_JET_CFG_032', P1, JOIN, 'HostNameRef', [], ['first'],
     '<Join>: the host %s is a partition, not a multicast group'),
    ('SRQ_JET_CFG_032', P1, SEND, 'HostNameRef', ['Group-1.all', 'first'],
     ['a_b'], NOT_A),
    ('SRQ_JET_CFG_032', P1, SEND, 'HostNameRef', [], ['group'],
     '<Send> to the port 5000 of the host %s: there is no such host'),
    ('SRQ_JET_CFG_018', CONFIG, ERROR_LEVEL, 'ErrorIdentifier',
     ['ASSERT'], ['Assert'], NOT_A),
    ('SRQ_JET_CFG_018', CONFIG, ERROR_LEVEL, 'ErrorLevel',
     ['MODULE', 'PARTITION', 'PROCESS'], ['SYSTEM'], NOT_A),
    ('SRQ_JET_CFG_018', CONFIG, ERROR_ACTION, 'Action',
     ['IGNORE', 'SHUTDOWN', 'RESET'], ['IDLE'], NOT_A),
    ('SRQ_JET_CFG_018', P1, QUEUEING_PORT, 'Direction',
     ['SOURCE'], ['OUT', 'Source'], NOT_A),
    ('SRQ_JET_CFG_018', P1, ERROR, 'ErrorCode',
     ['STACK_OVERFLOW'], ['STACK_OVERFLOW '], NOT_A),
    ('SRQ_JET_CFG_018', P1, ERROR, 'Level',
     ['PROCESS', 'PARTITION'], ['MODULE'], NOT_A),
    ('SRQ_JET_CFG_018', P1, ERROR, 'Action',
     ['IGNORE', 'IDLE', 'COLD_START', 'WARM_START'], ['SHUTDOWN'], NOT_A),
    ('SRQ_JET_CFG_018', P1, ERROR, 'Code',
     ['POK_ERROR_KIND_STACK_OVERFLOW'], ['STACK_OVERFLOW'], NOT_A),
    ('SRQ_JET_CFG_018', P1, USE_OF_RAM, 'UserAccess',
     ['NO_ACCESS', 'READ_ONLY', 'READ_WRITE'], ['WRITE'], NOT_A),

    # The names.
    ('SRQ_JET_CFG_020', CONFIG, MODULE, 'Name', ['n' * 30, 'A 1/b'], [],
     NOT_A),
    ('SRQ_JET_CFG_020', CONFIG, MODULE, 'Name', [], [''], TOO_SHORT),
    ('SRQ_JET_CFG_020', CONFIG, MODULE, 'Name', [], ['n' * 31], TOO_LONG),
    ('SRQ_JET_CFG_020', P1, 'Definition', 'Name', [], [''], TOO_SHORT),
    ('SRQ_JET_CFG_020', P1, 'Definition', 'Name', [], ['a"', 'a\\'], NOT_A),
    ('SRQ_JET_CFG_020', P1, 'Definition', 'Name', [], ['n' * 31], TOO_LONG),
    ('SRQ_JET_CFG_020', P1, QUEUEING_PORT, 'Name', [], ['n' * 31], TOO_LONG),
    ('SRQ_JET_CFG_020', P1, SAMPLING_PORT, 'Name', [], ['n' * 31], TOO_LONG),
    ('SRQ_JET_CFG_020', P1, USE_OF_RAM, 'NameRef', [], ['n' * 31], TOO_LONG),
    ('SRQ_JET_CFG_020', CONFIG, RAM, 'Name', [], ['n' * 31], TOO_LONG),
    ('SRQ_JET_CFG_020', CONFIG, FIRST_SLOT, 'PartitionNameRef',
     [], ['n' * 31], TOO_LONG),
    ('SRQ_JET_CFG_020', CONFIG, SOURCE, 'PartitionName',
     [], ['n' * 31], TOO_LONG),
    ('SRQ_JET_CFG_020', CONFIG, SOURCE, 'PortName', [], ['n' * 31], TOO_LONG),
    # A name that refers to something. Capital and small letters are the same.
    ('SRQ_JET_CFG_004', CONFIG, FIRST_SLOT, 'PartitionNameRef',
     ['p1'], [], ''),
    ('SRQ_JET_CFG_019', CONFIG, FIRST_SLOT, 'PartitionNameRef',
     [], ['P3'], '<Slot>: no partition has the name "%s"'),
    ('SRQ_JET_CFG_004', CONFIG, SOURCE, 'PartitionName', ['p1'], [], ''),
    ('SRQ_JET_CFG_019', CONFIG, SOURCE, 'PartitionName',
     [], ['P3'], '<Channel>: no partition has the name "%s"'),
    ('SRQ_JET_CFG_004', CONFIG, SOURCE, 'PortName', ['q_out'], [], ''),
    ('SRQ_JET_CFG_019', CONFIG, SOURCE, 'PortName',
     [], ['Q3'], 'the partition P1 has no port "%s"'),
    ('SRQ_JET_CFG_004', P1, USE_OF_RAM, 'NameRef', ['ram'], [], ''),
    ('SRQ_JET_CFG_019', P1, USE_OF_RAM, 'NameRef',
     [], ['ROM'], 'partition P1: there is no memory block "%s"'),
    # A name that is there twice.
    ('SRQ_JET_CFG_003', P2, 'Definition', 'Name',
     [], ['P1', 'p1'], 'two partitions have the name %s'),
    ('SRQ_JET_CFG_003', P1, SAMPLING_PORT, 'Name',
     [], ['Q_OUT', 'q_out'], 'partition P1 has two ports with the name %s'),
    ('SRQ_JET_CFG_003', CONFIG, DEVICE, 'Name',
     [], ['RAM', 'ram'], 'two memory blocks have the name %s'),
    ('SRQ_JET_CFG_019', P1, USE_OF_DEVICE, 'NameRef',
     [], ['RAM', 'ram'], 'partition P1 names the memory block %s twice'),

    # The partitions and the schedule.
    ('SRQ_JET_CFG_021', P2, 'Definition', 'Identifier',
     ['0', '255'], ['256'], 'the Identifier is from 0 to 255, not %s'),
    ('SRQ_JET_CFG_021', P2, 'Definition', 'Identifier',
     [], ['1'], 'the partitions P1 and P2 have the same Identifier, %s'),
    ('SRQ_JET_CFG_003', P1, 'Threads', 'Count',
     ['128'], ['129'], 'the Count of <Threads> is from 0 to 128, not %s'),
    ('SRQ_JET_CFG_003', CONFIG, FIRST_SLOT, 'PeriodicProcessingStart', [],
     ['false', '0'], 'partition P1 has no slot with PeriodicProcessingStart='),
    ('SRQ_JET_CFG_008', CONFIG, LAST_SLOT, 'Duration',
     ['1000000ns'], ['999999ns'], 'has 999999 ns: the least is 1 ms'),
    # The other slots have 120 ms: this one makes them 365 days, or 1 ns more.
    ('SRQ_JET_CFG_013', CONFIG, LAST_SLOT, 'Duration', ['31535999880000000ns'],
     ['31535999880000001ns'], 'together, more than 365 days'),
    ('SRQ_JET_CFG_018', CONFIG, LAST_SLOT, 'PartitionNameRef',
     [], ['P1'], 'PartitionNameRef, which is only for the type Partition'),
    ('SRQ_JET_CFG_018', CONFIG, LAST_SLOT, 'PeriodicProcessingStart', [],
     ['true'], 'PeriodicProcessingStart, which is only for the type Partition'),

    # The ports. The messages of the project have up to 64 bytes.
    ('SRQ_JET_CFG_003', P1, QUEUEING_PORT, 'MaxMessageSize',
     ['1'], ['0', '8193'], 'is from 1 to 8192, not %s'),
    ('SRQ_JET_CFG_003', P1, SAMPLING_PORT, 'MaxMessageSize',
     ['1'], ['0', '8193'], 'is from 1 to 8192, not %s'),
    ('SRQ_JET_CFG_003', P2, QUEUEING_PORT, 'MaxMessageSize',
     ['8192'], ['63'], 'port Q_IN receives only up to %s'),
    ('SRQ_JET_CFG_003', P2, SAMPLING_PORT, 'MaxMessageSize',
     ['8192'], ['63'], 'port S_IN receives only up to %s'),
    ('SRQ_JET_CFG_003', P1, QUEUEING_PORT, 'MaxNbMessage',
     ['1', '512'], ['0', '513'], 'is from 1 to 512, not %s'),
    # The sockets. Nobody receives what P1 sends to another port.
    ('SRQ_JET_CFG_032', P1, RECEIVE, 'MaxMessageSize',
     ['1', '8192', '8K'], ['0', '8193'], 'is from 1 to 8192, not %s'),
    ('SRQ_JET_CFG_032', P1, RECEIVE, 'MaxNbMessage',
     ['1', '512'], ['0', '513'], 'is from 1 to 512, not %s'),
    ('SRQ_JET_CFG_032', P1, RECEIVE, 'Port', [], ['0', '65536'],
     'the Port of <Receive> is from 1 to 65535, not %s'),
    ('SRQ_JET_CFG_032', P1, SEND, 'Port', [], ['0', '65536'],
     'the Port of <Send> is from 1 to 65535, not %s'),
    ('SRQ_JET_CFG_032', P1, SEND, 'Port', ['5000'], ['4999', '5001', '65535'],
     'to the port %s of the host group-1.all: no partition receives messages '
     'there'),
    ('', P1, SAMPLING_PORT, 'Refresh',
     ['1000000ns'], ['999999ns'], 'port S_OUT: Refresh is at least 1 ms'),
    ('', P1, QUEUEING_PORT, 'Direction', [], ['DESTINATION'],
     'port Q_OUT is the source of a channel, but its direction is %s'),
    ('', P2, QUEUEING_PORT, 'Direction', [], ['SOURCE'],
     'port Q_IN is the destination of a channel, but its direction is %s'),
    ('', CONFIG, DESTINATION, 'PortName',
     [], ['S_IN'], 'they have to be of the same kind'),

    # The objects of ARINC 653.
    ('SRQ_JET_CFG_014', P1, 'ARINC653_Buffers', 'Count',
     ['0', '256'], ['257'], 'is from 0 to 256, not %s'),
    ('SRQ_JET_CFG_014', P1, 'ARINC653_Blackboards', 'Count',
     ['0', '256'], ['257'], 'is from 0 to 256, not %s'),
    ('SRQ_JET_CFG_014', P1, 'ARINC653_Events', 'Count',
     ['0', '256'], ['257'], 'is from 0 to 256, not %s'),
    ('SRQ_JET_CFG_014', P1, 'ARINC653_Semaphores', 'Count',
     ['0', '256'], ['257'], 'is from 0 to 256, not %s'),
    ('SRQ_JET_CFG_014', P1, 'ARINC653_Mutexes', 'Count',
     ['0', '256'], ['257'], 'is from 0 to 256, not %s'),

    # The time slices of the threads of P1, a POSIX partition.
    ('SRQ_JET_CFG_025', P1, 'Threads', 'TimeSlice',
     ['100000', '100000ns', '2ms', '1s'], ['99999', '1000000001', '0'],
     'is from 100000 to 1000000000, not %s'),
    ('SRQ_JET_CFG_018', P1, 'Threads', 'TimeSlice',
     ['1ms'], ['', '-1ms', '200us', '1 ms', '0.5s'], NOT_A),

    # The keys of the values that each thread of P1 has for itself.
    ('SRQ_JET_CFG_035', P1, 'Threads', 'Keys', ['0', '128'], ['129'],
     'is from 0 to 128, not %s'),
    ('SRQ_JET_CFG_018', P1, 'Threads', 'Keys', ['1'], ['', '-1', '1K', 'one'],
     NOT_A),

    # The named semaphores of P1. test_named_semaphores() checks how many there
    # can be. The second one has another name than all these.
    ('SRQ_JET_CFG_028', P1, SEMAPHORE + '[1]', 'Name',
     ['/a', '/_', '/A.b_c-9', '/done-2.x', '/' + 'n' * 254],
     ['', '/', 'ready', '//ready', '/a/b', '/a b', '/a"', '/' + 'n' * 255],
     NOT_A),

    # The message queues of P1. test_message_queues() checks how many there can
    # be. The second one has another name than all these.
    ('SRQ_JET_CFG_036', P1, QUEUE + '[1]', 'Name',
     ['/a', '/A.b_c-9', '/queue-2.x', '/' + 'n' * 254],
     ['', '/', 'queue', '//queue', '/a/b', '/' + 'n' * 255], NOT_A),
    ('SRQ_JET_CFG_036', P1, QUEUE + '[1]', 'MaxMessageSize',
     ['1', '8192', '8K'], ['0', '8193'],
     'partition P1: the MaxMessageSize of the <Message_Queue> /queue is from 1 '
     'to 8192, not %s'),
    ('SRQ_JET_CFG_036', P1, QUEUE + '[1]', 'MaxNbMessage',
     ['1', '512'], ['0', '513'],
     'partition P1: the MaxNbMessage of the <Message_Queue> /queue is from 1 '
     'to 512, not %s'),

    # The timers of P1. test_timers() checks what it gets for them.
    ('SRQ_JET_CFG_029', P1, 'Timers', 'Count',
     ['0', '256'], ['257'], 'is from 0 to 256, not %s'),

    # The memory of a partition: up to 1 GiB, also with its heap and stacks.
    ('SRQ_JET_CFG_015', P1, 'Memory', 'Bytes',
     ['1'], ['0', '1073741825'], 'is from 1 to 1073741824, not %s'),
    ('SRQ_JET_CFG_015', P1, 'Memory', 'Heap',
     ['0'], ['1073741825'], 'is from 0 to 1073741824, not %s'),
    ('SRQ_JET_CFG_015', P1, 'ARINC653_Buffers', 'Data_Size',
     ['0'], ['1073741825'], 'is from 0 to 1073741824, not %s'),
    ('SRQ_JET_CFG_015', P1, 'ARINC653_Blackboards', 'Data_Size',
     ['0'], ['1073741825'], 'is from 0 to 1073741824, not %s'),
    ('SRQ_JET_CFG_015', P1, 'Memory', 'MainStack',
     [], ['1073741825'], 'is from 4096 to 1073741824, not %s'),
    ('SRQ_JET_CFG_015', P1, 'Memory', 'Stacks',
     [], ['1073741825'], 'is from 24576 to 1073741824, not %s'),
    ('SRQ_JET_CFG_015', P1, 'Memory', 'Stacks',
     [], ['1024M'], 'bytes together, more than 1073741824'),
    # The stacks. All stacks of P1 have 40 KiB together: 8 KiB for its main(),
    # 8 KiB on which it starts, since it is a POSIX partition, and 8 KiB for the
    # thread of libc that waits for its timers.
    ('SRQ_JET_CFG_023', P1, 'Memory', 'MainStack',
     ['4096', '24K'], ['4095'], 'is from 4096 to 1073741824, not %s'),
    ('SRQ_JET_CFG_023', P1, 'Memory', 'MainStack',
     [], ['24577'], 'the Stacks of <Memory> is from 40961 to 1073741824'),
    ('SRQ_JET_CFG_023', P1, 'Memory', 'Stacks',
     ['24576'], ['24575'], 'is from 24576 to 1073741824, not %s'),
    ('SRQ_JET_CFG_015', P1, 'Memory', 'Bytes',
     [], ['1024M'], 'have 1073852416 bytes together, more than 1073741824'),

    # The memory blocks. The block RAM has the two pages from 0xe0000000 on.
    ('SRQ_JET_CFG_003', CONFIG, DEVICE, 'VirtualAddress',
     ['0xe0002000'], ['0xe0001000'], 'overlap in: P1'),
    ('SRQ_JET_CFG_016', CONFIG, RAM, 'VirtualAddress',
     ['0x80000000', '0xffffe000'], ['0x7ffff000', '0xfffff000'],
     'it can be from 0x80000000 to 0xffffffff in the partitions'),
    ('SRQ_JET_CFG_016', CONFIG, RAM, 'VirtualAddress',
     [], ['0xe0000800'], 'its VirtualAddress is a multiple of 4096'),
    ('SRQ_JET_CFG_016', CONFIG, RAM, 'Size',
     ['1'], ['0', '0x80000001'], 'its size is 1 byte to 2 GiB'),
    # The device is at 0xfed00000.
    ('SRQ_JET_CFG_016', CONFIG, DEVICE, 'Size',
     ['0x1300000'], ['0x1300001'], 'has to be below 4 GiB'),
    ('SRQ_JET_CFG_016', CONFIG, DEVICE, 'PhysicalAddress',
     [], ['0xfed00800'], 'PhysicalAddress of a device is a multiple of 4096'),

    # The I/O ports. test_io_ports() checks more of them.
    ('SRQ_JET_CFG_018', P1, PORT_RANGE, 'First',
     ['960', '0x3C0'], ['', '-1', '0x', '3c0', '0x3c0-0x3c1'], NOT_A),

    # The volumes. test_volumes() checks more of them.
    ('SRQ_JET_CFG_037', CONFIG, VOLUME + '[1]', 'Name', ['maps-2.X'],
     ['', '-a', '.a', '..', 'a b', 'a/b', 'n' * 31], NOT_A),
    ('SRQ_JET_CFG_037', CONFIG, VOLUME + '[2]', 'Name',
     [], ['Maps-2.x', 'MAPS-2.X'], 'two volumes have the name %s'),
    ('SRQ_JET_CFG_037', CONFIG, VOLUME + '[1]', 'Size',
     ['1K', '1024', '64M'], ['0', '1', '1023', '1025'],
     'volume Maps-2.x: its Size is a multiple of 1024 bytes, not %s'),
    ('SRQ_JET_CFG_018', CONFIG, VOLUME + '[1]', 'Size',
     [], ['', '-1024', '1.5K', '1 K'], NOT_A),
    ('SRQ_JET_CFG_037', CONFIG, VOLUME + '[1]', 'MaxNbFile',
     ['1', '256'], ['0', '257'], 'the MaxNbFile is from 1 to 256, not %s'),
    ('SRQ_JET_CFG_038', P1, VOLUME + '[1]', 'NameRef',
     ['MAPS-2.X'], ['maps'], 'partition P1: there is no volume "%s"'),
    ('SRQ_JET_CFG_038', P1, VOLUME + '[2]', 'NameRef',
     [], ['Maps-2.x', 'MAPS-2.X'], 'partition P1 names the volume %s twice'),
    ('SRQ_JET_CFG_038', P1, VOLUME + '[1]', 'UserAccess', [], ['READ_ONLY'],
     'volume Maps-2.x: no partition may write to it'),
    ('SRQ_JET_CFG_018', P1, VOLUME + '[1]', 'UserAccess',
     [], ['WRITE', 'NO_ACCESS'], NOT_A),
    ('SRQ_JET_CFG_039', P1, VOLUME + '[1]', 'Alias',
     ['a', '_', '9.b-C_d', 'n' * 30],
     ['', '-a', '.', '..', 'a b', 'a/b', '/a', 'n' * 31], NOT_A),
    ('SRQ_JET_CFG_039', P1, VOLUME + '[1]', 'Alias', [], ['log_1', 'LOG_1'],
     'partition P1 has two volumes with the name '),
    ('SRQ_JET_CFG_039', P1, VOLUME + '[1]', 'Alias', [], ['RAM', 'device'],
     'a memory block and a volume have the same name there, %s'),

    # A file that isn't there.
    ('', CONFIG, 'Partitions/*[2]', 'href', [], ['P3.xml'], 'P3.xml'),
]

# How many checks have passed, and how many have failed.
passed = 0
failed = 0


# ----------------------------------------------------------------------------
# What all checks use
# ----------------------------------------------------------------------------

# Checks a message, and writes the result.
#
#   name       the name of the check
#   message    a part of the message that has to come, or '' for none
#   result     the message that has come, or ''
def check(name, message, result):
    # A function has to say so if it writes a variable of the file.
    global passed, failed
    if message == '':
        is_ok = result == ''
    else:
        is_ok = message in result

    if is_ok:
        passed = passed + 1
        if os.environ.get('VERBOSE') == '1':
            print('TEST %s: PASS' % name)
    else:
        failed = failed + 1
        if result == '':
            result = 'no message'
        print('TEST %s: FAIL (%s)' % (name, result.strip()))


# Runs deployment.py.
#
#   arguments    its arguments
#   returns      the message with which it stops the build, or ''
def run_deployment(arguments):
    # main() writes the message to the error output, which is a text in the
    # memory for so long.
    message = io.StringIO()
    with contextlib.redirect_stderr(message):
        try:
            status = deployment.main(arguments)
        except Exception as error:
            # No configuration may lead to an error of Python.
            return 'deployment.py ends with %r' % error
    if status == 0:
        return ''
    return message.getvalue()


# Compiles a C file, without making an object.
#
#   file         its name
#   component    the variable with the options of its component, such as
#                JETOS_CFLAGS: the top-level Makefile puts them all into the
#                environment
#   returns      the message of the compiler, or ''
def compile_file(file, component):
    options = os.environ['COMMON_CFLAGS'] + ' ' + os.environ[component]
    result = subprocess.run([os.environ['CC']] + options.split()
                            + ['-fsyntax-only', file],
                            stderr=subprocess.PIPE, encoding='utf-8')
    if result.returncode == 0:
        return ''
    return result.stderr


# The project, in which a check changes something.
class Project:
    # Reads the files of this directory.
    def __init__(self):
        # trees[file] has the elements of a file.
        self.trees = {}
        for file in FILES:
            self.trees[file] = etree.parse(os.path.join(HERE, file))
        if not HAS_IO_PORTS:
            self.remove(P1, 'IO_Ports')
        # PARTITIONS in the Makefile.
        self.partitions = ['P1', 'P2']

    # Returns the elements at a place in a file. There has to be one: if not,
    # the test itself has a mistake.
    def find(self, file, place):
        elements = self.trees[file].findall(place)
        if len(elements) == 0:
            sys.exit('config_test.py: %s has no %s' % (file, place))
        return elements

    # Gives an attribute another text, in all elements at a place.
    def set(self, file, place, attribute, text):
        for element in self.find(file, place):
            element.set(attribute, text)

    # Removes the elements at a place.
    def remove(self, file, place):
        for element in self.find(file, place):
            element.getparent().remove(element)

    # Makes P1 an ARINC 653 partition, without what only a POSIX partition can
    # have. The attribute Environment is up to the caller.
    def remove_posix(self):
        del self.find(P1, 'Threads')[0].attrib['TimeSlice']
        del self.find(P1, 'Threads')[0].attrib['Keys']
        self.remove(P1, 'Named_Semaphores')
        self.remove(P1, 'Message_Queues')
        self.remove(P1, 'Timers')
        self.remove(P1, 'Sockets')
        # Somebody has to use each volume.
        self.remove(P1, 'Volumes')
        self.remove(CONFIG, 'Volumes')

    # Puts a copy of the first element at a place behind it, and returns it.
    def double(self, file, place):
        element = self.trees[file].find(place)
        twin = copy.deepcopy(element)
        # The copy also has the white space that is behind the element. With it,
        # the space would get longer and longer.
        twin.tail = None
        element.addnext(twin)
        return twin

    # Writes the files into the current directory.
    def write(self):
        for file in self.trees:
            directory = os.path.dirname(file)
            if directory != '':
                os.makedirs(directory, exist_ok=True)
            self.trees[file].write(file)

    # Checks what the build says about the project.
    #
    #   name       the name of the check
    #   message    a part of the message that has to come, or '' if the
    #              configuration is right
    def check(self, name, message):
        self.write()
        result = run_deployment(['kernel', CONFIG, 'deployment.c']
                                + self.partitions)
        if result == '':
            result = compile_file('deployment.c', 'JETOS_CFLAGS')
        check(name, message, result)


# ----------------------------------------------------------------------------
# One element or one attribute
# ----------------------------------------------------------------------------

# Checks the table TEXTS.
def test_texts():
    for (requirement, file, place, attribute, right_texts, wrong_texts,
         message) in TEXTS:
        if place == PORT_RANGE and not HAS_IO_PORTS:
            continue
        for text in right_texts + wrong_texts:
            name = '%s %s="%s"' % (place, attribute, text)
            if requirement != '':
                name = requirement + ': ' + name
            expected = ''
            if text in wrong_texts:
                expected = message.replace('%s', text)
            project = Project()
            project.set(file, place, attribute, text)
            project.check(name, expected)


# Returns the place of an element for people, such as Partition/Threads.
def place_of(element):
    place = element.tag.replace(XI, 'xi:')
    while element.getparent() is not None:
        element = element.getparent()
        place = element.tag + '/' + place
    return place


# Finds each kind of element, and each attribute of it, in the project.
#
#   returns    a table: places['Partition/Threads', 'Count'] is the first place
#              with this attribute, a file and the number of the element in it,
#              and places['Partition/Threads', ''] is the same for the element
def find_all():
    places = {}
    for file in FILES:
        i = 0
        for element in Project().trees[file].iter('*'):
            for attribute in [''] + list(element.attrib):
                if (place_of(element), attribute) not in places:
                    places[place_of(element), attribute] = (file, i)
            i = i + 1
    return places


# Checks every element with a letter too many in its name. Checks every
# attribute with a letter too many in its name, without it, and with a text that
# makes no sense.
def test_names():
    places = find_all()
    for place, attribute in places:
        file, i = places[place, attribute]
        # The name of the element is behind the last /.
        name = place.split('/')[-1]
        # Each change needs a project of its own, with the element in it.
        projects = []
        elements = []
        for n in range(3):
            projects.append(Project())
            elements.append(list(projects[n].trees[file].iter('*'))[i])

        if attribute == '':
            message = 'Element \'%sx\': This element is not expected' % name
            if name == place:
                message = 'the outermost element of %s is <%sx>' % (file, name)
            elif name == 'xi:include':
                message = '<Partitions> can only have elements such as'
            elements[0].tag = elements[0].tag + 'x'
            projects[0].check('SRQ_JET_CFG_018: %sx' % place, message)
            continue

        unknown = 'The attribute \'%sx\' is not allowed' % attribute
        missing = 'The attribute \'%s\' is required but missing' % attribute
        if attribute == 'href':
            # The only attribute that the schema doesn't check.
            unknown = '<Partitions> can only have elements such as'
            missing = unknown
        elif (name, attribute) == ('Host', 'PartitionNameRef'):
            missing = 'a host without PartitionNameRef is a multicast group'
        elif attribute in ('PartitionNameRef', 'PeriodicProcessingStart'):
            # Only the slot of a partition needs them.
            missing = '<Slot Type="Partition"> has no attribute ' + attribute
        elif attribute == 'Environment':
            # Then P1 is an ARINC 653 partition with timers.
            missing = 'only a POSIX partition can have <Timers>'
        elif (name, attribute) in OPTIONAL:
            missing = ''
        place = 'SRQ_JET_CFG_018: ' + place
        elements[0].set(attribute + 'x', elements[0].attrib.pop(attribute))
        projects[0].check('%s with %sx' % (place, attribute), unknown)
        elements[1].attrib.pop(attribute)
        projects[1].check('%s without %s' % (place, attribute), missing)
        if attribute not in ANY_TEXT:
            elements[2].set(attribute, '?')
            projects[2].check('%s with %s="?"' % (place, attribute),
                              NOT_A % '?')


# Checks the number of elements: some have to be there, and some can be there
# only once.
def test_missing_and_double():
    for file, place in (
            (CONFIG, 'Partitions'), (CONFIG, 'Partitions/*'),
            (CONFIG, 'Schedule'), (CONFIG, 'Schedule/*'), (CONFIG, SOURCE),
            (CONFIG, CHANNEL + '/Source'), (CONFIG, CHANNEL + '/Destination'),
            (P1, 'Definition'), (P1, 'Memory'), (P1, 'Threads'),
            (P1, 'ARINC653_Buffers'), (P1, 'ARINC653_Blackboards'),
            (P1, 'ARINC653_Events'), (P1, 'ARINC653_Semaphores'),
            (P1, 'ARINC653_Ports')):
        project = Project()
        project.remove(file, place)
        project.check('SRQ_JET_CFG_018: no ' + place, 'Expected is')

    for file in (CONFIG, P1):
        for element in Project().trees[file].findall('*'):
            project = Project()
            project.double(file, element.tag)
            project.check('SRQ_JET_CFG_018: two ' + element.tag,
                          'Element \'%s\': This element is not expected'
                          % element.tag)

    # These elements need not be there, and can be empty.
    for name, inner in (('no tables', ''), ('empty tables', '/*'),
                        ('empty entries of tables', '/*/*')):
        project = Project()
        project.remove(CONFIG, 'System_HM_Table' + inner)
        project.remove(CONFIG, 'Module_HM_Table' + inner)
        if inner != '/*/*':
            project.remove(CONFIG, 'Connection_Table' + inner)
            project.remove(CONFIG, 'Memory_Blocks' + inner)
            project.remove(CONFIG, 'Hosts' + inner)
            # A partition with sockets has to be a host.
            project.remove(P1, 'Sockets/*')
            if inner == '':
                project.remove(P1, 'Sockets')
            project.remove(CONFIG, 'Volumes' + inner)
            project.remove(P1, 'Volumes' + inner)
            project.remove(P1, 'Memory_Blocks' + inner)
            if HAS_IO_PORTS:
                project.remove(P1, 'IO_Ports' + inner)
            project.remove(P1, 'Named_Semaphores' + inner)
            project.remove(P1, 'Message_Queues' + inner)
            if inner == '':
                project.remove(P1, 'Timers')
            project.remove(P1, 'HM_Table' + inner)
            project.remove(P1, 'ARINC653_Ports/*')
            project.remove(P2, 'ARINC653_Ports/*')
        project.check('SRQ_JET_CFG_018: ' + name, '')

    # A table has one entry for each state, each error and each name.
    for file, place in (
            (P1, ERROR), (P1, SEMAPHORE), (CONFIG, ERROR_LEVEL),
            (CONFIG, ERROR_ACTION),
            (CONFIG, 'System_HM_Table/*'), (CONFIG, 'Module_HM_Table/*')):
        project = Project()
        project.double(file, place)
        project.check('SRQ_JET_CFG_018: two ' + place, 'Duplicate key-sequence')


# ----------------------------------------------------------------------------
# What has to fit together
# ----------------------------------------------------------------------------

# Checks what has to fit together in the whole project, for example that each
# port has a channel. The names that refer to something are in TEXTS.
def test_project():
    Project().check('the project as it is', '')

    # All names of P1 with as many characters as possible.
    project = Project()
    for file, place, attribute in (
            (P1, 'Definition', 'Name'), (P1, QUEUEING_PORT, 'Name'),
            (P1, USE_OF_RAM, 'NameRef'), (CONFIG, RAM, 'Name'),
            (CONFIG, FIRST_SLOT, 'PartitionNameRef'),
            (CONFIG, HOST, 'PartitionNameRef'),
            (CONFIG, 'Connection_Table/*/Source/*', 'PartitionName'),
            (CONFIG, SOURCE, 'PortName')):
        project.set(file, place, attribute, 'n' * 30)
    project.check('SRQ_JET_CFG_020: names of 30 characters', '')

    for place, message in (
            (LAST_SLOT, 'the first slot of the schedule has to be that of a'),
            ('Schedule/Slot[2]', '')):
        project = Project()
        slot = project.find(CONFIG, place)[0]
        slot.getparent().insert(0, slot)
        project.check('SRQ_JET_CFG_003: %s comes first' % place, message)

    project = Project()
    project.remove(CONFIG, CHANNEL)
    project.check('SRQ_JET_CFG_003: a port without a channel',
                  'partition P1: no <Channel> connects the port Q_OUT')
    project = Project()
    project.double(CONFIG, CHANNEL)
    project.check('SRQ_JET_CFG_003: a port with two channels',
                  'partition P1: two channels connect the port Q_OUT')
    project = Project()
    project.remove(P1, USE_OF_RAM)
    project.check('SRQ_JET_CFG_019: a memory block that nobody uses',
                  'memory block RAM: no partition uses it')


# Checks the largest numbers of partitions, slots and channels. The others are
# copies of those that the project has.
def test_numbers():
    for number, message in ((32, ''), (33, 'can be 32 partitions, not 33')):
        project = Project()
        # The new partitions are copies of P2, so it can't have ports.
        project.remove(CONFIG, 'Connection_Table/*')
        project.remove(P1, 'ARINC653_Ports/*')
        project.remove(P2, 'ARINC653_Ports/*')
        for i in range(3, number + 1):
            name = 'P%d' % i
            file = name + '/config.xml'
            project.partitions.append(name)
            project.double(CONFIG, 'Partitions/*[last()]').set('href', file)
            project.double(CONFIG, FIRST_SLOT).set('PartitionNameRef', name)
            project.trees[file] = copy.deepcopy(project.trees[P2])
            project.set(file, 'Definition', 'Name', name)
            project.set(file, 'Definition', 'Identifier', str(i))
        project.check('SRQ_JET_CFG_013: %d partitions' % number, message)

    for number, message in ((255, ''), (256, 'can be 255 slots, not 256')):
        project = Project()
        # The project has 5.
        for i in range(5, number):
            project.double(CONFIG, FIRST_SLOT)
        project.check('SRQ_JET_CFG_013: %d slots' % number, message)

    for kind in (QUEUEING_PORT, SAMPLING_PORT):
        for number, message in ((255, ''),
                                (256, 'can be 255 channels between ')):
            project = Project()
            # The project has one. The others are between new ports of P1.
            for i in range(1, number):
                channel = project.double(CONFIG, CHANNEL)
                for end, direction in (('Source', 'SOURCE'),
                                       ('Destination', 'DESTINATION')):
                    name = '%s%d' % (end, i)
                    port = project.double(P1, kind)
                    port.set('Name', name)
                    port.set('Direction', direction)
                    item = channel.find(end + '/Standard_Partition')
                    item.set('PartitionName', 'P1')
                    item.set('PortName', name)
            project.check('SRQ_JET_CFG_013: %d channels, %s' % (number, kind),
                          message)


# Checks the sockets: who may receive, join and send. Here P2 is a host, too,
# which receives messages at the port 6000.
def test_sockets():
    def new_project():
        project = Project()
        project.set(P2, 'Definition', 'Environment', 'POSIX')
        etree.SubElement(project.find(CONFIG, 'Hosts')[0], 'Host',
                         Name='second', Address='10.0.0.2',
                         PartitionNameRef='P2')
        sockets = etree.SubElement(project.trees[P2].getroot(), 'Sockets')
        etree.SubElement(sockets, 'Receive', Port='6000', MaxMessageSize='3',
                         MaxNbMessage='2')
        return project

    def send(project, name, port):
        etree.SubElement(project.find(P1, 'Sockets')[0], 'Send',
                         HostNameRef=name, Port=port)

    # What the kernel gets to know of them.
    project = new_project()
    send(project, 'SECOND', '6000')
    project.check('SRQ_JET_CFG_032: P1 may send to P2', '')
    with open('deployment.c', encoding='utf-8') as file:
        text = ' '.join(file.read().split())
    for line in (
            '{ .number = 5000U, .max_message_size = 64U, .max_nb_message = 4U, '
            '}', '{ .number = 6000U, .max_message_size = 3U, .max_nb_message = '
            '2U, }',
            '{ .port = &socket_ports_0[ 0], .group = 1U << 0, }',
            '{ .port = &socket_ports_1[ 0], .group = 0U, }',
            '.address = 0xe0000001U, .port = 5000U, .receivers = '
            'socket_receivers_0_0, .nreceivers = 1U,',
            '.address = 0x0a000002U, .port = 6000U, .receivers = '
            'socket_receivers_0_1, .nreceivers = 1U,',
            '.socket_address = 0x0a000001U, .socket_ports = socket_ports_0, '
            '.nsocket_ports = 1U, .socket_targets = socket_targets_0, '
            '.nsocket_targets = 2U, .socket_groups = socket_groups_0, '
            '.nsocket_groups = 1U,',
            '.socket_address = 0x0a000002U, .socket_ports = socket_ports_1, '
            '.nsocket_ports = 1U,',
            'JET_SOCKET_PORT_MEMORY(64U, 4U)',
            'JET_SOCKET_PORT_MEMORY(3U, 2U)',
            # A queuing port, a port of a socket, the room in the ports of
            # others, and two for the timer.
            '.partition_event_max = 5,'):
        result = ''
        if line not in text:
            result = 'deployment.c has not ' + line
        check('SRQ_JET_CFG_032: ' + line, '', result)

    # Mistakes that TEXTS can't have.
    for name, port, message in (
            ('first', '6000', 'port 6000 of the host first: no partition'),
            ('second', '5000', 'port 5000 of the host second: no partition'),
            ('group-1.all', '6000', 'host group-1.all: no partition'),
            ('Group-1.ALL', '5000', 'P1 has two <Send> with the host '
                                    'Group-1.ALL and the port 5000')):
        project = new_project()
        send(project, name, port)
        project.check('SRQ_JET_CFG_032: P1 may send to %s, %s' % (name, port),
                      message)
    for place, message in (
            (RECEIVE, 'P1 has two <Receive> with the port 5000'),
            (JOIN, 'P1 has two <Join> with the host group-1.all')):
        project = new_project()
        project.double(P1, place)
        project.check('SRQ_JET_CFG_032: twice ' + place, message)
    for size, message in (('64', ''), ('65', 'different values of '
                                             'MaxMessageSize')):
        project = new_project()
        sockets = project.find(P2, 'Sockets')[0]
        etree.SubElement(sockets, 'Receive', Port='5000', MaxMessageSize=size,
                         MaxNbMessage='1')
        etree.SubElement(sockets, 'Join', HostNameRef='group-1.all')
        project.check('SRQ_JET_CFG_032: two members with 64 and %s bytes'
                      % size, message)
    project = new_project()
    project.remove(CONFIG, 'Hosts/Host[last()]')
    project.check('SRQ_JET_CFG_032: P2 is no host',
                  'P2: it has <Sockets>, but no <Host> gives it an address')
    project = new_project()
    del project.find(P2, 'Definition')[0].attrib['Environment']
    project.check('SRQ_JET_CFG_032: P2 is no POSIX partition',
                  'only a POSIX partition can have <Sockets>')

    # As many as possible, and one more.
    for count, message in ((32, ''), (33, 'there can be 32 <Receive> in the '
                                          'partition P1, not 33')):
        project = new_project()
        for i in range(1, count):
            project.double(P1, RECEIVE).set('Port', str(5000 + i))
        project.check('SRQ_JET_CFG_032: %d ports' % count, message)
    for count, message in ((32, ''), (33, 'there can be 32 <Join> in the '
                                          'partition P1, not 33')):
        project = new_project()
        for i in range(1, count):
            etree.SubElement(project.find(CONFIG, 'Hosts')[0], 'Host',
                             Name='g%d' % i, Address='224.0.1.%d' % i)
            project.double(P1, JOIN).set('HostNameRef', 'g%d' % i)
        project.check('SRQ_JET_CFG_032: %d groups' % count, message)


# Checks the volumes: which partitions may use them, and what the kernel gets.
def test_volumes():
    # Makes P2 a POSIX partition that uses the volume Maps-2.x.
    def new_project(access):
        project = Project()
        project.set(P2, 'Definition', 'Environment', 'POSIX')
        volumes = etree.SubElement(project.trees[P2].getroot(), 'Volumes')
        etree.SubElement(volumes, 'Volume', NameRef='Maps-2.x',
                         UserAccess=access)
        return project

    for access, message in (
            ('READ_ONLY', ''),
            ('READ_WRITE', 'volume Maps-2.x: only one partition may write to '
                           'it, not P1 and P2')):
        new_project(access).check('SRQ_JET_CFG_038: P2 uses a volume of P1, '
                                  + access, message)
    project = new_project('READ_ONLY')
    del project.find(P2, 'Definition')[0].attrib['Environment']
    project.check('SRQ_JET_CFG_038: a volume in an ARINC 653 partition',
                  'partition P2: only a POSIX partition can have <Volumes>')
    project = Project()
    project.remove(P1, VOLUME + '[2]')
    project.check('SRQ_JET_CFG_038: a volume that nobody uses',
                  'volume log_1: no partition uses it')

    # As many as possible, and one more. P1 uses them all.
    for count, message in ((256, ''), (257, 'there can be 256 volumes, not')):
        project = Project()
        for i in range(2, count):
            project.double(CONFIG, VOLUME).set('Name', 'v%d' % i)
            twin = project.double(P1, VOLUME)
            twin.set('NameRef', 'v%d' % i)
            twin.set('Alias', 'v%d' % i)
        project.check('SRQ_JET_CFG_037: %d volumes' % count, message)

    # The tables in deployment.c: one place more for the root directory, and the
    # blocks of 1 KiB.
    project = new_project('READ_ONLY')
    project.check('SRQ_JET_FILE_001: the volumes of P1 and P2', '')
    with open('deployment.c', encoding='utf-8') as file:
        text = ' '.join(file.read().split())
    for line in (
            'static jet_ramfs_file_t volume_files_0[9];',
            'static jet_ramfs_name_t volume_names_0[8];',
            'static uint32_t volume_next_0[64];',
            '.files = volume_files_0, .nfiles = 9U, .names = volume_names_0, '
            '.nnames = 8U, .next = volume_next_0, .nblocks = 64U,',
            'static jet_ramfs_file_t volume_files_1[2];',
            'static jet_ramfs_name_t volume_names_1[1];',
            'static uint32_t volume_next_1[4];',
            '{ .system = &jet_ramfs, .state = &volume_state_0, '
            '.size = 65536U, },',
            '{ .system = &jet_ramfs, .state = &volume_state_1, '
            '.size = 4096U, },',
            'const uint32_t jet_volumes_n = 2U;',
            'volume_uses_0[] = { { .volume = &jet_volumes[0], // Maps-2.x '
            '.name = "maps", .may_write = TRUE, }, { .volume = &jet_volumes[1],'
            ' // log_1 .name = "log_1", .may_write = TRUE, }, };',
            'volume_uses_1[] = { { .volume = &jet_volumes[0], // Maps-2.x '
            '.name = "Maps-2.x", .may_write = FALSE, }, };',
            '.volumes = volume_uses_0, .nvolumes = 2U, '
            '.open_files = open_files_0, .nopen_files = JET_FILES_OPEN_MAX,',
            '.volumes = volume_uses_1, .nvolumes = 1U, '
            '.open_files = open_files_1, .nopen_files = JET_FILES_OPEN_MAX,'):
        result = ''
        if text.count(line) != 1:
            result = 'deployment.c has not once ' + line
        check('SRQ_JET_FILE_001: ' + line, '', result)

    project = Project()
    project.remove(CONFIG, 'Volumes')
    project.remove(P1, 'Volumes')
    project.check('SRQ_JET_FILE_001: no volumes', '')
    with open('deployment.c', encoding='utf-8') as file:
        text = file.read()
    result = ''
    if 'jet_volumes_n = 0U;' not in text or '.volumes =' in text:
        result = 'deployment.c has volumes'
    check('SRQ_JET_FILE_001: deployment.c without volumes', '', result)


# Checks that the memory fits into the RAM of the board, to the byte.
def test_ram():
    # The deployment.c of the project has the number of bytes that it needs, in
    # the line "_Static_assert(724992ULL". The block RAM, which has 0x2000
    # bytes, gets all that is left. So large, it has to begin at 2 GiB.
    Project().check('the project as it is', '')
    with open('deployment.c', encoding='utf-8') as file:
        needed = re.search(r'_Static_assert\((\d+)ULL', file.read()).group(1)
    size = BOARD_RAM - int(needed) + 0x2000
    for more, message in ((0, ''), (1, 'need more RAM than the board has')):
        project = Project()
        project.set(CONFIG, RAM, 'VirtualAddress', '0x80000000')
        project.set(CONFIG, RAM, 'Size', str(size + more))
        project.check('SRQ_JET_CFG_015: all RAM of the board and %d bytes'
                      % more, message)
    # Or the first volume, which has 64 KiB, gets it.
    size = BOARD_RAM - int(needed) + 0x10000
    for more, message in ((0, ''), (1024, 'need more RAM than the board has')):
        project = Project()
        project.set(CONFIG, VOLUME + '[1]', 'Size', str(size + more))
        project.check('SRQ_JET_CFG_015: a volume with all RAM and %d bytes'
                      % more, message)


# Checks what the kernel gets for the environment and the stacks of P1, which
# may create 2 processes.
def test_environment_and_stacks():
    # Each line has the attributes Environment, MainStack and Stacks (None: P1
    # doesn't have it), and what deployment.c has to have for them: is_posix,
    # the number of processes, the size of the stack of the main process, and
    # that of all stacks. The kernel gives each stack a multiple of 16 bytes. A
    # POSIX partition has one more process, which runs main() on MainStack.
    for environment, main_stack, stacks, expected in (
            (None, None, None, ('FALSE', 4, 8192, 4 * 8192)),
            ('ARINC653', None, None, ('FALSE', 4, 8192, 4 * 8192)),
            ('POSIX', None, None, ('TRUE', 5, 8192, 5 * 8192)),
            (None, '16K', None, ('FALSE', 4, 16384, 16384 + 3 * 8192)),
            ('POSIX', '16K', None, ('TRUE', 5, 8192, 16384 + 4 * 8192)),
            (None, '4100', None, ('FALSE', 4, 4100, 4112 + 3 * 8192)),
            (None, None, '64K', ('FALSE', 4, 8192, 65536)),
            (None, '4100', '4100', ('FALSE', 4, 4100, 4112)),
            ('POSIX', '4100', '12292', ('TRUE', 5, 8192, 4112 + 8192))):
        project = Project()
        for place, attribute, text in (
                ('Definition', 'Environment', environment),
                ('Memory', 'MainStack', main_stack),
                ('Memory', 'Stacks', stacks)):
            if text is None:
                del project.find(P1, place)[0].attrib[attribute]
            else:
                project.set(P1, place, attribute, text)
        if environment != 'POSIX':
            project.remove_posix()
        else:
            # test_timers() looks at the thread for them.
            project.remove(P1, 'Timers')
        project.write()
        result = run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2'])
        with open('deployment.c', encoding='utf-8') as file:
            text = file.read()
        # search() finds the first partition, which is P1.
        patterns = (r'\.is_posix = (\w+)', r'\.nthreads = (\d+)',
                    r'\.main_user_stack_size = (\d+)',
                    r'\.size_stack = (\d+)')
        for i in range(len(patterns)):
            found = re.search(patterns[i], text)
            if found.group(1) != str(expected[i]):
                result = result + found.group(0) + ' '
        check('SRQ_JET_CFG_001: Environment %s, MainStack %s, Stacks %s'
              % (environment, main_stack, stacks), '', result)


# Checks whether the kernel lets P1 set the calendar time. P2 has no such
# attribute.
def test_calendar_time():
    for text, expected in (
            ('true', 'TRUE'), ('false', 'FALSE'), (None, 'FALSE')):
        project = Project()
        if text is None:
            del project.find(P1, 'Definition')[0].attrib['SetCalendarTime']
        else:
            project.set(P1, 'Definition', 'SetCalendarTime', text)
        project.write()
        result = run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2'])
        with open('deployment.c', encoding='utf-8') as file:
            found = re.findall(r'\.sets_calendar_time = (\w+)', file.read())
        if found != [expected, 'FALSE']:
            result = result + str(found)
        check('SRQ_JET_CFG_030: SetCalendarTime %s' % text, '', result)


# Checks the name of the module: the kernel gets it, or an empty one.
def test_module_name():
    for name in ('Module 1', None):
        project = Project()
        expected = ''
        if name is None:
            del project.find(CONFIG, MODULE)[0].attrib['Name']
        else:
            expected = name
        project.write()
        result = run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2'])
        line = ('const char jet_module_name[MAX_NAME_LENGTH + 1] = "%s";'
                % expected)
        with open('deployment.c', encoding='utf-8') as file:
            if line not in file.read():
                result = result + 'deployment.c has not ' + line
        check('SRQ_JET_CFG_034: the name of the module: %s' % name, '', result)


# Checks who handles the errors: the kernel gets a number for each of them, in
# which a bit stands for each state of the system. The bit is 1 if the partition
# handles the error, and 0 if it is one of the module.
def test_error_levels():
    for name, state, error, error_state_bits in (
            # Nothing in config.xml: the states ERROR_HANDLER and USER, and for
            # an APPLICATION_ERROR also OS_PART.
            ('by default', None, None, 0x70),
            ('APPLICATION_ERROR of the libraries', 'OS_PART',
             'APPLICATION_ERROR', 0x60),
            ('APPLICATION_ERROR of a process', 'USER', 'APPLICATION_ERROR',
             0x30)):
        project = Project()
        if state is None:
            project.remove(CONFIG, 'System_HM_Table')
        else:
            project.set(CONFIG, 'System_HM_Table/*', 'SystemState', state)
            project.set(CONFIG, ERROR_LEVEL, 'ErrorIdentifier', error)
        project.write()
        result = run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2'])
        with open('deployment.c', encoding='utf-8') as file:
            # The table begins with its name and ends with the next "};".
            table = file.read().split('pok_hm_module_selector = {')[1]
        table = table.split('};')[0]
        for identifier in config_data.ERROR_IDS:
            expected = 0x60
            if identifier == 'APPLICATION_ERROR':
                expected = error_state_bits
            line = '%d, /* POK_ERROR_ID_%s */' % (expected, identifier)
            if line not in table:
                result = result + 'deployment.c has not ' + line + ' '
        check('SRQ_JET_CFG_033: %s' % name, '', result)


# Checks the length of the time slices that the kernel gets for P1.
def test_time_slice():
    for environment, time_slice, expected in (
            ('POSIX', None, '1000000'), ('POSIX', '250000ns', '250000'),
            ('POSIX', '20ms', '20000000'), ('ARINC653', None, '0')):
        project = Project()
        project.set(P1, 'Definition', 'Environment', environment)
        if environment != 'POSIX':
            project.remove_posix()
        elif time_slice is None:
            del project.find(P1, 'Threads')[0].attrib['TimeSlice']
        else:
            project.set(P1, 'Threads', 'TimeSlice', time_slice)
        project.write()
        result = run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2'])
        with open('deployment.c', encoding='utf-8') as file:
            found = re.search(r'\.time_slice = (\d+)', file.read())
        # search() finds the first partition, which is P1.
        if found.group(1) != expected:
            result = result + found.group(0)
        check('SRQ_JET_CFG_024: Environment %s, TimeSlice %s'
              % (environment, time_slice), '', result)

    project = Project()
    project.set(P1, 'Definition', 'Environment', 'ARINC653')
    project.remove(P1, 'Timers')
    project.check('SRQ_JET_CFG_025: a TimeSlice in an ARINC 653 partition',
                  'only a POSIX partition can have the TimeSlice of <Threads>')


# Checks the memory for the values that each thread of P1 has for itself. P1 has
# 6 processes: its 2 threads, main(), the one of the timers, the main process
# and the error handler.
def test_keys():
    for keys, elements in ((None, 1), ('0', 1), ('1', 1), ('7', 7)):
        project = Project()
        number = '0'
        if keys is None:
            del project.find(P1, 'Threads')[0].attrib['Keys']
        else:
            project.set(P1, 'Threads', 'Keys', keys)
            number = keys
        project.write()
        result = run_deployment(['partition', P1, 'partition.c'])
        if result == '':
            result = compile_file('partition.c', 'PARTITION_CFLAGS')
        with open('partition.c', encoding='utf-8') as file:
            # The array of the values has two lines.
            text = ' '.join(file.read().split())
        for line in ('posix_config_destructors[%d];' % elements,
                     'posix_config_keys_n = %sU;' % number,
                     'void *posix_config_values[ 6 * %d];' % elements):
            if text.count(line) != 1:
                result = result + 'partition.c has not once: ' + line
        check('SRQ_LIBC_PTHREAD_060: Keys %s' % keys, '', result)

    project = Project()
    project.set(P1, 'Definition', 'Environment', 'ARINC653')
    del project.find(P1, 'Threads')[0].attrib['TimeSlice']
    project.remove(P1, 'Timers')
    project.check('SRQ_JET_CFG_035: Keys in an ARINC 653 partition',
                  'only a POSIX partition can have the Keys of <Threads>')


# Gives P1 other named semaphores.
def set_semaphores(project, names):
    element = project.find(P1, 'Named_Semaphores')[0]
    for item in element.findall('Semaphore'):
        element.remove(item)
    for name in names:
        etree.SubElement(element, 'Semaphore', {'Name': name})


# Checks how many named semaphores a partition can have, and what it gets for
# them.
def test_named_semaphores():
    names = []
    for i in range(257):
        names.append('/s%d' % i)
    for count, message in (
            (256, ''),
            (257, 'partition P1: the number of <Semaphore> in '
                  '<Named_Semaphores> is from 0 to 256, not 257')):
        project = Project()
        set_semaphores(project, names[:count])
        project.check('SRQ_JET_CFG_028: %d named semaphores' % count, message)

    project = Project()
    project.set(P1, 'Definition', 'Environment', 'ARINC653')
    del project.find(P1, 'Threads')[0].attrib['TimeSlice']
    del project.find(P1, 'Threads')[0].attrib['Keys']
    project.remove(P1, 'Timers')
    project.check('SRQ_JET_CFG_028: named semaphores in an ARINC 653 partition',
                  'only a POSIX partition can have <Named_Semaphores>')

    # The array in the deployment.c of the partition. Capital and small letters
    # are different.
    for names, expected in (
            (['/a', '/A'],
             ['.name = "/a"', '.name = "/A"', 'semaphores_n = 2U;']),
            (['/a'], ['.name = "/a"', 'semaphores_n = 1U;']),
            ([], ['.name = NULL', 'semaphores_n = 0U;'])):
        project = Project()
        set_semaphores(project, names)
        project.write()
        result = run_deployment(['partition', P1, 'partition.c'])
        if result == '':
            result = compile_file('partition.c', 'PARTITION_CFLAGS')
        with open('partition.c', encoding='utf-8') as file:
            text = file.read()
        # The message queues have names, too.
        begin = text.find('posix_config_semaphores[]')
        text = text[begin:text.find(';', text.find('semaphores_n', begin)) + 1]
        found = text.count('.name = "/') + text.count('.name = NULL')
        if found != max(len(names), 1):
            result = result + 'the number of the names is wrong '
        for line in expected:
            if text.count(line) != 1:
                result = result + 'partition.c has not once: ' + line
        check('SRQ_LIBC_SEM_005: the semaphores ' + ' '.join(names), '',
              result)


# Gives P1 other message queues: names is a list of their names.
def set_queues(project, names):
    element = project.find(P1, 'Message_Queues')[0]
    for item in element.findall('Message_Queue'):
        element.remove(item)
    for name in names:
        etree.SubElement(element, 'Message_Queue',
                         {'Name': name, 'MaxMessageSize': '3',
                          'MaxNbMessage': '5'})


# Checks how many message queues a partition can have, and what it gets for
# them.
def test_message_queues():
    names = []
    for i in range(257):
        names.append('/q%d' % i)
    for count, message in (
            (256, ''),
            (257, 'partition P1: the number of <Message_Queue> in '
                  '<Message_Queues> is from 0 to 256, not 257')):
        project = Project()
        set_queues(project, names[:count])
        project.check('SRQ_JET_CFG_036: %d message queues' % count, message)

    project = Project()
    project.set(P1, 'Definition', 'Environment', 'ARINC653')
    del project.find(P1, 'Threads')[0].attrib['TimeSlice']
    del project.find(P1, 'Threads')[0].attrib['Keys']
    project.remove(P1, 'Timers')
    project.remove(P1, 'Named_Semaphores')
    project.check('SRQ_JET_CFG_036: message queues in an ARINC 653 partition',
                  'only a POSIX partition can have <Message_Queues>')

    # The deployment.c of the partition, which has 3 timers and the one of
    # alarm(): the signals of the message queues have the numbers after them.
    for names, expected in (
            (['/a', '/A'],
             ['static char queue_data_1[ 5 * 3];',
              'static __libc_queue_place_t queue_places_1[5];',
              '{ .name = "/a", .size_limit = 3U, .count_limit = 5U, '
              '.data = queue_data_1, .places = queue_places_1, '
              '.info = { .__source = 5U } },',
              'static char queue_data_2[ 5 * 3];',
              '{ .name = "/A", .size_limit = 3U, .count_limit = 5U, '
              '.data = queue_data_2, .places = queue_places_2, '
              '.info = { .__source = 6U } },',
              'posix_config_queues_n = 2U;',
              'posix_config_signals[ SIGQUEUE_MAX + 4 + 2];']),
            ([], ['posix_config_queues[] = { { .name = NULL } };',
                  'posix_config_queues_n = 0U;',
                  'posix_config_signals[ SIGQUEUE_MAX + 4 + 0];'])):
        project = Project()
        set_queues(project, names)
        project.write()
        result = run_deployment(['partition', P1, 'partition.c'])
        if result == '':
            result = compile_file('partition.c', 'PARTITION_CFLAGS')
        with open('partition.c', encoding='utf-8') as file:
            text = ' '.join(file.read().split())
        if text.count('.size_limit') != len(names):
            result = result + 'the number of the message queues is wrong '
        for line in expected:
            if text.count(line) != 1:
                result = result + 'partition.c has not once: ' + line
        check('SRQ_LIBC_MQ_003: the message queues ' + ' '.join(names), '',
              result)


# Checks what a partition gets for its timers: the array with one more for
# alarm(), room for their signals, and a process with a stack for the thread of
# libc.
def test_timers():
    # The number in config.xml, and then that of the elements of the array, that
    # of the timers and that of the processes of P1, which has 2 threads.
    for count, elements, timers, processes in (
            ('3', 4, 4, 6), ('0', 1, 1, 6), (None, 1, 0, 5)):
        project = Project()
        if count is None:
            project.remove(P1, 'Timers')
        else:
            project.set(P1, 'Timers', 'Count', count)
        # Then the generator works out the memory for the stacks: 8 KiB for each
        # process, also for the main process and the error handler.
        del project.find(P1, 'Memory')[0].attrib['Stacks']
        project.write()
        result = run_deployment(['partition', P1, 'partition.c'])
        if result == '':
            result = compile_file('partition.c', 'PARTITION_CFLAGS')
        with open('partition.c', encoding='utf-8') as file:
            # The array of the signals has more than one line. P1 also has 2
            # message queues.
            text = ' '.join(file.read().split())
        for line in ('posix_config_timers[%d];' % elements,
                     'posix_config_timers_n = %dU;' % timers,
                     'posix_config_signals[ SIGQUEUE_MAX + %d + 2];' % timers):
            if text.count(line) != 1:
                result = result + 'partition.c has not once: ' + line
        if ('posix_config_alarm' in text) != (count is not None):
            result = result + 'posix_config_alarm is wrong '
        check('SRQ_LIBC_TIMER_004: Timers %s' % count, '', result)

        result = run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2'])
        with open('deployment.c', encoding='utf-8') as file:
            text = file.read()
        for pattern, expected in ((r'\.nthreads = (\d+)', processes),
                                  (r'\.size_stack = (\d+)', processes * 8192)):
            found = re.search(pattern, text)
            if found.group(1) != str(expected):
                result = result + found.group(0) + ' '
        check('SRQ_LIBC_TIMER_016: Timers %s' % count, '', result)

    # P1 has 8 KiB for its main() and 8 KiB on which it starts.
    for timers, least in ((True, 24576), (False, 16384)):
        for size in (least, least - 1):
            project = Project()
            if not timers:
                project.remove(P1, 'Timers')
            project.set(P1, 'Memory', 'Stacks', str(size))
            message = ''
            if size < least:
                message = 'is from %d to 1073741824, not %d' % (least, size)
            project.check('SRQ_JET_CFG_023: %d bytes of stacks, timers: %s'
                          % (size, timers), message)

    project = Project()
    project.set(P1, 'Definition', 'Environment', 'ARINC653')
    project.check('SRQ_JET_CFG_029: timers in an ARINC 653 partition',
                  'only a POSIX partition can have <Timers>')


# Gives a partition other I/O ports: puts the element <IO_Ports> with a list of
# ranges, each a first and a last port, into its file.
def set_io_ports(project, file, ranges):
    partition = project.trees[file].getroot()
    for element in partition.findall('IO_Ports'):
        partition.remove(element)
    ports = etree.SubElement(partition, 'IO_Ports')
    for first, last in ranges:
        etree.SubElement(ports, 'Port_Range', First='0x%x' % first,
                         Last='0x%x' % last)


# Checks the I/O ports of the partitions.
def test_io_ports():
    if not HAS_IO_PORTS:
        project = Project()
        set_io_ports(project, P1, [(0x1000, 0x1000)])
        project.check('SRQ_JET_CFG_027: I/O ports of a processor without them',
                      'this processor has no I/O ports')
        return

    # The numbers, and how many there are. Each line has the ranges of P1, those
    # of P2, and the message.
    for ranges1, ranges2, message in (
            ([(0x1000, 0x13ff)], [], ''),
            ([(0x1000, 0x1400)], [],
             'there can be 1024 I/O ports in the partition P1, not 1025'),
            ([(0x1000, 0x11ff), (0x2000, 0x21ff)], [], ''),
            ([(0x1000, 0x11ff), (0x2000, 0x2200)], [],
             'there can be 1024 I/O ports in the partition P1, not 1025'),
            ([(0x1000, 0x13ff)], [(0x2000, 0x23ff)], ''),
            ([(0, 0), (0xffff, 0xffff)], [], ''),
            ([(0xffff, 0x10000)], [],
             'the Last of <Port_Range> is from 65535 to 65535, not 65536'),
            ([(0x10000, 0x10000)], [],
             'the First of <Port_Range> is from 0 to 65535, not 65536'),
            ([(0x3c1, 0x3c0)], [],
             'the Last of <Port_Range> is from 961 to 65535, not 960'),
            # A port has one owner.
            ([(0x1000, 0x100f), (0x1010, 0x1010)], [], ''),
            ([(0x1000, 0x1010), (0x1010, 0x1010)], [],
             'the I/O ports 0x1000 to 0x1010 of the partition P1 and 0x1010 to '
             '0x1010 of the partition P1 overlap'),
            ([(0x1000, 0x100f)], [(0x1010, 0x101f), (0xfff, 0xfff)], ''),
            ([(0x1000, 0x100f)], [(0xf00, 0x1000)], 'overlap'),
            ([(0x1000, 0x100f)], [(0x100f, 0x1100)], 'overlap'),
            ([(0x1004, 0x1007)], [(0x1000, 0x100f)], 'overlap')):
        project = Project()
        set_io_ports(project, P1, ranges1)
        set_io_ports(project, P2, ranges2)
        text = ''
        for first, last in ranges1 + ranges2:
            text = text + ' 0x%x-0x%x' % (first, last)
        project.check('SRQ_JET_CFG_027: the I/O ports' + text, message)

    # No port of the kernel: the first and the last one of each device, and the
    # ports next to them, which a partition can have.
    for first, last in KERNEL_PORTS:
        for ranges, is_free in (
                ([(first - 1, first - 1), (last + 1, last + 1)], True),
                ([(first, first)], False), ([(last, last)], False),
                ([(first - 1, last + 1)], False)):
            message = ''
            if not is_free:
                message = 'the kernel uses some of the I/O ports'
            project = Project()
            set_io_ports(project, P1, ranges)
            project.check('SRQ_JET_CFG_027: the ports 0x%x to 0x%x next to '
                          'those of the kernel, 0x%x to 0x%x'
                          % (ranges[0][0], ranges[-1][1], first, last),
                          message)

    # What the kernel gets for them.
    project = Project()
    set_io_ports(project, P1, [])
    set_io_ports(project, P2, [(0x378, 0x37a), (0xcf8, 0xcff)])
    project.write()
    result = run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2'])
    with open('deployment.c', encoding='utf-8') as file:
        text = file.read()
    for line in ('{ .first = 0x378U, .last = 0x37aU }',
                 '{ .first = 0xcf8U, .last = 0xcffU }',
                 '{ .ranges = NULL, .n = 0U }',
                 '{ .ranges = io_ranges_1,\n      .n = 2U }'):
        if text.count(line) != 1:
            result = result + 'deployment.c has not once: ' + line
    check('SRQ_JET_CFG_026: the I/O ports in deployment.c', '', result)


# Checks what a partition gets for its environment: the function at which it
# starts, and in a POSIX partition the size of the stack of main() and a table
# for its threads.
def test_entry():
    for environment, entry, expected in (
            ('ARINC653', '-e pok_partition_start\n', None),
            ('POSIX', '-e __libc_posix_start\n', ('16384', '6'))):
        project = Project()
        project.set(P1, 'Definition', 'Environment', environment)
        project.set(P1, 'Memory', 'MainStack', '16K')
        if environment != 'POSIX':
            project.remove_posix()
        project.write()
        result = run_deployment(['partition', P1, 'partition.c'])
        if result == '':
            result = compile_file('partition.c', 'PARTITION_CFLAGS')
        with open('entry', encoding='utf-8') as file:
            text = file.read()
        if text != entry:
            result = result + 'the file entry has ' + text
        with open('partition.c', encoding='utf-8') as file:
            text = file.read()
        found = re.search(r'posix_config_main_stack = (\d+);.*'
                          r'posix_config_threads\[(\d+)\]', text, re.DOTALL)
        # groups() has both numbers.
        numbers = None
        if found is not None:
            numbers = found.groups()
        if numbers != expected:
            result = result + 'the threads: %s' % str(numbers)
        check('the entry of a partition for ' + environment, '', result)


# Checks which partitions get a second view of a memory block, where they can
# only read it: POSIX partitions that may write to it, but not for the memory of
# a device. P2, a partition of ARINC 653, may write to both blocks here.
def test_views():
    for environment, block, access, expected in (
            ('POSIX', USE_OF_RAM, 'READ_WRITE', ['1']),
            ('POSIX', USE_OF_RAM, 'READ_ONLY', []),
            ('ARINC653', USE_OF_RAM, 'READ_WRITE', []),
            ('POSIX', USE_OF_DEVICE, 'READ_WRITE', ['1'])):
        project = Project()
        if environment == 'ARINC653':
            # Such a partition can't have what is only for POSIX.
            project.remove_posix()
        project.set(P1, 'Definition', 'Environment', environment)
        project.set(P1, block, 'UserAccess', access)
        project.write()
        result = run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2'])
        with open('deployment.c', encoding='utf-8') as file:
            views = re.findall(r'\.pid_to_view = \{([^}]*)\}', file.read())
        # The numbers of the partitions with a view, of all blocks.
        found = re.findall(r'\[(\d+)\] = TRUE', ' '.join(views))
        if found != expected:
            result = result + str(found)
        check('SRQ_JET_MEM_031: the view of P1, %s, %s, %s'
              % (environment, block, access), '', result)


# Checks the hosts: what deployment.c of a partition has of them, and the
# mistakes that TEXTS can't have.
def test_hosts():
    # P1 is a host, and P2, a system partition, is none. Without the config.xml
    # of the project, or without <Hosts>, there are no hosts.
    first = '"first", .address = 0x0a000001U'
    group = '"group-1.all", .address = 0xe0000001U'
    for name, file, hosts, last, lines in (
            ('P1', [P1], True, [CONFIG],
             [first, group, 'hosts_n = 2U;', 'host_name[] = "first";',
              'posix_config_address = 0x0a000001U;']),
            ('P2', ['--system', P2], True, [CONFIG],
             [first, group, 'hosts_n = 2U;', 'host_name[] = "P2";',
              'posix_config_address = 0U;']),
            ('P1 without hosts', [P1], False, [CONFIG],
             ['hosts_n = 0U;', 'host_name[] = "P1";',
              'posix_config_address = 0U;']),
            ('P1 without its project', [P1], True, [],
             ['hosts_n = 0U;', 'host_name[] = "P1";',
              'posix_config_address = 0U;'])):
        project = Project()
        project.set(P2, 'Definition', 'Environment', 'POSIX')
        if not hosts:
            project.remove(CONFIG, 'Hosts')
        project.write()
        result = run_deployment(['partition'] + file + ['partition.c'] + last)
        if result == '':
            result = compile_file('partition.c', 'PARTITION_CFLAGS')
        with open('partition.c', encoding='utf-8') as partition:
            text = partition.read()
        for line in lines:
            if text.count(line) != 1:
                result = result + 'partition.c has not once: ' + line
        check('SRQ_LIBC_NET_007: the hosts of ' + name, '', result)

    # A second host with the same address, or for the same partition.
    for address, partition, message in (
            ('10.0.0.1', 'P2', 'the hosts first and second have the same '
                               'address'),
            ('10.0.0.2', 'p1', 'the hosts first and second are the same '
                               'partition'),
            ('10.0.0.2', 'P2', '')):
        project = Project()
        etree.SubElement(project.find(CONFIG, 'Hosts')[0], 'Host',
                         Name='second', Address=address,
                         PartitionNameRef=partition)
        project.check('SRQ_JET_CFG_031: a second host, %s, %s'
                      % (address, partition), message)

    # As many hosts as possible, and one more.
    for count, message in ((256, ''), (257, 'there can be 256 hosts, not')):
        project = Project()
        for i in range(2, count):
            etree.SubElement(project.find(CONFIG, 'Hosts')[0], 'Host',
                             Name='g%d' % i,
                             Address='224.0.%d.%d' % (i // 256, i % 256))
        project.check('SRQ_JET_CFG_031: %d hosts' % count, message)


# Checks what the kernel takes from its own memory for the configuration.
def test_kernel_memory():
    # The number of page tables for the pages of the partitions, which is in
    # deployment.c: one for each 2 MiB and one for each 1 GiB of addresses that
    # a partition uses. P1 has two for its own memory, and so has P2. The two
    # pages of the block RAM are in one of these areas or in two; the block
    # Device is at 0xe1000000. If P1 may write to the block, it sees it a second
    # time, which needs as many tables again.
    for address, access, number in (
            ('0xe0000000', 'READ_ONLY', 7), ('0xe0000000', 'READ_WRITE', 9),
            ('0xe01ff000', 'READ_ONLY', 8), ('0xe01ff000', 'READ_WRITE', 11),
            ('0xbffff000', 'READ_ONLY', 9), ('0xbffff000', 'READ_WRITE', 13),
            ('0x80000000', 'READ_ONLY', 8), ('0x80000000', 'READ_WRITE', 10)):
        project = Project()
        project.set(CONFIG, RAM, 'VirtualAddress', address)
        project.set(P1, USE_OF_RAM, 'UserAccess', access)
        project.write()
        result = run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2'])
        with open('deployment.c', encoding='utf-8') as file:
            found = re.search(r'JA_SPACES_MEMORY\(2U,\s*(\d+)U\)', file.read())
        if found.group(1) != str(number):
            result = result + found.group(0)
        check('SRQ_JET_CFG_022: %d page tables with a block at %s, %s'
              % (number, address, access), '', result)

    # The heap of the kernel begins with a new page. This is the last possible
    # one. If the kernel ends one byte behind its start, the heap begins with
    # the next page, which is too late.
    tables, stacks, messages, console, end = elfcheck.read_kernel_memory(
        link_kernel(0))
    heap = tables + stacks + messages + console
    last = (end - heap) // config_data.PAGE_SIZE * config_data.PAGE_SIZE
    missing = last + config_data.PAGE_SIZE + heap - end
    for more, message in ((0, ''), (1, '%d bytes too few' % missing)):
        result = elfcheck.check_memory(link_kernel(last + more))
        check('SRQ_JET_CFG_022: a kernel with the last possible size and %d '
              'bytes' % more, message, ''.join(result))


# Makes an image of a kernel that has only the deployment.c, for elfcheck.py.
# It isn't called pok.elf: make stack-report would take it for one of the build.
#
#   end        the address where this kernel ends
#   returns    the image (class Elf)
def link_kernel(end):
    options = os.environ['COMMON_CFLAGS'] + ' ' + os.environ['JETOS_CFLAGS']
    subprocess.run([os.environ['CC']] + options.split()
                   + ['-c', '-o', 'deployment.o', 'deployment.c'], check=True)
    subprocess.run([os.environ['LD'], '-e', '0', '-o', 'kernel.elf',
                    '--unresolved-symbols=ignore-all', '--defsym=__pok_begin=0',
                    '--defsym=__pok_end=%d' % end, 'deployment.o'], check=True)
    return elf_file.read_elf_file('kernel.elf')


# Writes an image: an ELF file with nothing but a segment of zeros.
#
#   name       the name of the file
#   needed     how many bytes of memory the segment has
#   returns    how many bytes the file has
def write_image(name, needed):
    # The address of a partition: 1 GiB.
    address = 1024 * 1024 * 1024
    segment = elf_file.ELF_HEADER.size
    section = segment + elf_file.PROGRAM_HEADER.size
    header = elf_file.ELF_HEADER.pack(
        elf_file.ELF64_LITTLE_ENDIAN, elf_file.ET_EXEC, elf_file.EM_X86_64, 1,
        address, segment, section, 0, elf_file.ELF_HEADER.size,
        elf_file.PROGRAM_HEADER.size, 1, elf_file.SECTION_HEADER.size, 0, 0)
    # The segment has no bytes in the file.
    program_header = elf_file.PROGRAM_HEADER.pack(
        elf_file.PT_LOAD, 0, 0, address, address, 0, needed, 0)
    # An ELF file always has the section number 0, which is empty.
    data = header + program_header + bytes(elf_file.SECTION_HEADER.size)
    with open(name, 'wb') as file:
        file.write(data)
    return len(data)


# Checks the command "archive", which puts the images of the partitions into one
# file. The memory of P1 has to be large enough for its image, and for the file:
# the kernel copies all of it.
def test_images():
    length = write_image('P2.elf', 1)
    archive = ['archive', CONFIG, 'sizes.c', 'partitions.bin']
    for memory, needed, message in (
            (5000, 5000, ''),
            (4999, 5000, 'its image needs 5000 bytes of memory, but the Bytes '
                         'of <Memory> are 4999'),
            (length, 1, ''),
            (length - 1, 1, 'its image needs %d bytes' % length)):
        project = Project()
        project.set(P1, 'Memory', 'Bytes', str(memory))
        project.write()
        write_image('P1.elf', needed)
        check('SRQ_JET_CFG_017: %d bytes for an image of %d and a file of %d'
              % (memory, needed, length), message,
              run_deployment(archive + ['P1.elf', 'P2.elf']))

    # This command and "gdb" need an image for each partition.
    gdb = ['gdb', CONFIG, 'GDB_commands']
    for command in (archive, gdb):
        check('%s with one image' % command[0], '2 partitions, but 1 images',
              run_deployment(command + ['P1.elf']))
    check('gdb with two images', '', run_deployment(gdb + ['P1.elf', 'P2.elf']))


# ----------------------------------------------------------------------------
# What is in more than one place
# ----------------------------------------------------------------------------

# Checks the names that the schema and the scripts have, and the numbers that
# the scripts and the C code have.
def test_lists():
    schema = etree.parse(deployment.SCHEMA)
    codes = []
    for code in config_reader.ERROR_CODES:
        codes.append('POK_ERROR_KIND_' + code)
    for name, in_scripts in (('ErrorId', config_data.ERROR_IDS),
                             ('SystemState', config_data.SYSTEM_STATES),
                             ('ErrorKind', codes)):
        in_schema = []
        for item in schema.findall('%ssimpleType[@name="%s"]/*/%senumeration'
                                   % (XS, name, XS)):
            in_schema.append(item.get('value'))
        result = ''
        if sorted(in_schema) != sorted(in_scripts):
            result = 'the schema has ' + ' '.join(in_schema)
        check('the words of %s in the schema' % name, '', result)

    # Such a difference also stops the build, if a config.xml has the name. Here
    # is a schema with a new one.
    for item in schema.findall('%ssimpleType[@name="ErrorId"]/*' % XS):
        etree.SubElement(item, XS + 'enumeration', {'value': 'NEW'})
    schema.write('config.xsd')
    right_schema = deployment.SCHEMA
    deployment.SCHEMA = 'config.xsd'
    project = Project()
    project.set(P1, ERROR, 'ErrorCode', 'NEW')
    project.check('an error that only the schema has',
                  'config.xsd has the ErrorCode "NEW", but config_data.py')
    deployment.SCHEMA = right_schema

    # The project has to have everything that the schema has. If not,
    # test_names() leaves something out.
    in_project = set()
    for place, attribute in find_all():
        in_project.add(place.split('/')[-1])
        in_project.add(attribute)
    if not HAS_IO_PORTS:
        # Project() has removed them.
        in_project.update(['IO_Ports', 'Port_Range', 'First', 'Last'])
    missing = []
    for item in schema.iter(XS + 'element', XS + 'attribute'):
        if item.get('name') not in in_project:
            missing.append(item.get('name'))
    check('the project has everything that the schema has', '',
          ' '.join(missing))

    # The largest number of a counter.
    largest = '(1ULL << (8U * sizeof(%s))) - 1U'
    numbers = [
        ('SYSTEM_LIMIT_NUMBER_OF_PARTITIONS', config_data.MAX_PARTITIONS),
        (largest % 'pok_partition_id_t', config_reader.MAX_IDENTIFIER),
        (largest % 'pok_module_sched_n', config_data.MAX_SLOTS),
        (largest % 'pok_channels_queuing_n', config_data.MAX_CHANNELS),
        (largest % 'pok_channels_sampling_n', config_data.MAX_CHANNELS),
        ('SYSTEM_LIMIT_MESSAGE_SIZE', config_data.MAX_MESSAGE_SIZE),
        ('SYSTEM_LIMIT_NUMBER_OF_MESSAGES', config_data.MAX_NB_MESSAGE),
        ('JET_SOCKET_PORTS_MAX', config_data.MAX_SOCKET_PORTS),
        ('POK_PARTITION_MEMORY_MAX_SIZE', config_data.MAX_PARTITION_MEMORY),
        ('PAGE_SIZE', config_data.PAGE_SIZE),
    ]
    # The kernel gets a table with a place for each state and each error.
    for i in range(len(config_data.SYSTEM_STATES)):
        numbers.append(('POK_SYSTEM_STATE_' + config_data.SYSTEM_STATES[i], i))
    for i in range(len(config_data.ERROR_IDS)):
        numbers.append(('POK_ERROR_ID_' + config_data.ERROR_IDS[i], i))
    compare_numbers('the kernel', 'JETOS_CFLAGS',
                    ['config.h', 'types.h', 'system_limits.h', 'core/error.h',
                     'core/port.h', 'core/sched.h', 'core/socket.h',
                     'asp/space.h'], numbers)

    numbers = [('SYSTEM_LIMIT_NUMBER_OF_PROCESSES', config_data.MAX_PROCESSES)]
    for name in ('BUFFERS', 'BLACKBOARDS', 'SEMAPHORES', 'EVENTS', 'MUTEXES'):
        numbers.append(('SYSTEM_LIMIT_NUMBER_OF_' + name,
                        config_data.MAX_OBJECTS))
    compare_numbers('the libraries', 'PARTITION_CFLAGS', ['arinc653/types.h'],
                    numbers)


# Checks that some expressions of C have the same numbers as the scripts: the
# compiler compares them.
#
#   where        where the expressions are from, for the name of the check
#   component    the variable with the options of the compiler
#   headers      the headers that they need
#   numbers      pairs: the expression, and the number of the scripts
def compare_numbers(where, component, headers, numbers):
    with open('numbers.c', 'w', encoding='utf-8') as file:
        for header in headers:
            file.write('#include <%s>\n' % header)
        for expression, number in numbers:
            file.write('_Static_assert((%s) == %d, "%s");\n'
                       % (expression, number, expression))
    check('the numbers of ' + where, '', compile_file('numbers.c', component))


# Checks what the Makefile says about the partitions, and the place of a mistake
# in a message.
def test_files():
    for partitions in (['P2', 'P1'], ['P1'], ['P1', 'P2', 'P3']):
        names = ' '.join(partitions)
        project = Project()
        project.partitions = partitions
        project.check('PARTITIONS := ' + names,
                      'but PARTITIONS in the Makefile has ' + names)

    # The command "partition" makes the deployment.c of a partition. The option
    # says that SYSTEM_PARTITIONS has it: this is right for P2.
    Project().write()
    for arguments, message in (
            ([P1], ''), (['--system', P2], ''),
            (['--system', P1], 'names a partition that isn\'t one'),
            ([P2], 'which SYSTEM_PARTITIONS in the Makefile doesn\'t name')):
        result = run_deployment(['partition'] + arguments + ['partition.c'])
        if result == '':
            result = compile_file('partition.c', 'PARTITION_CFLAGS')
        check('partition ' + ' '.join(arguments), message, result)

    # A mistake in line 14 of the file of P1, and the file without all lines
    # from line 21 on.
    with open(os.path.join(HERE, P1), encoding='utf-8') as file:
        text = file.read()
    for name, changed, message in (
            ('a mistake in line 14', text.replace('Heap=', 'Hepa='),
             P1 + ':14: Element \'Memory\', attribute \'Hepa\': The attribute'),
            ('a file that breaks off', '\n'.join(text.split('\n')[:20]),
             'this isn\'t XML:\n%s:20: ' % P1)):
        with open(P1, 'w', encoding='utf-8') as file:
            file.write(changed)
        check(name + ', in the project', message,
              run_deployment(['kernel', CONFIG, 'deployment.c', 'P1', 'P2']))
        check(name + ', in the partition', message,
              run_deployment(['partition', P1, 'partition.c']))


# Runs all checks.
#
#   directory    where the changed files are written
#   returns      the exit status: 0 if all checks have passed, otherwise 1
def main(directory):
    os.makedirs(directory, exist_ok=True)
    os.chdir(directory)
    test_project()
    test_texts()
    test_names()
    test_missing_and_double()
    test_numbers()
    test_ram()
    test_environment_and_stacks()
    test_calendar_time()
    test_module_name()
    test_error_levels()
    test_time_slice()
    test_keys()
    test_named_semaphores()
    test_message_queues()
    test_timers()
    test_io_ports()
    test_entry()
    test_views()
    test_hosts()
    test_sockets()
    test_volumes()
    test_kernel_memory()
    test_images()
    test_lists()
    test_files()

    if failed > 0:
        print('FAIL tests/config: %d checks passed, %d failed'
              % (passed, failed))
        return 1
    print('PASS tests/config: %d checks' % passed)
    return 0


if __name__ == '__main__':
    if len(sys.argv) != 3 or sys.argv[1] != '--run':
        sys.stderr.write(HELP)
        sys.exit(2)
    if 'COMMON_CFLAGS' not in os.environ:
        sys.exit('config_test.py: the options of the compiler are missing: '
                 'start it with "make config-test"')
    sys.exit(main(sys.argv[2]))
