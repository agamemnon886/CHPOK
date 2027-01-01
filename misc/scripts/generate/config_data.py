#******************************************************************
#
# Institute for System Programming of the Russian Academy of Sciences
# Copyright (C) 2016 ISPRAS
# Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
#
# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License
# as published by the Free Software Foundation, Version 3.
#
# This program is distributed in the hope # that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
#
# See the GNU General Public License version 3 for more details.
#
# Modified by Kirill Brazhnikov, 2026-10-31: partition, port and memory
# block names are matched case-insensitively, as ARINC 653 NAME_TYPE
# requires, so names differing only in case are reported as duplicates.
#
# Modified by Kirill Brazhnikov, 2026-11-01: added the number of ARINC 653
# mutexes of a partition and their memory.
#
# Modified by Kirill Brazhnikov, 2026-11-08: memory blocks that a partition
# maps at overlapping virtual addresses are reported as an error.
#
# Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
# binary operators.
#
# Modified by Kirill Brazhnikov, 2026-12-25: a memory block may be the memory of
# a device (is_device), at its physical address; it shows with -h and --help,
# and when it is run, what it is for.
#
# Modified by Kirill Brazhnikov, 2026-12-26: deployment.py uses it (its help
# says so); moved from misc/chpok_configuration.py, with a name that says what
# it has; written anew in simple steps with comments, for readers who know C
# better than Python. What no config.xml uses and what didn't work any more is
# removed: the network, channels to other computers, and functions that nothing
# called. The direction of sampling ports is checked, too. A port that no
# channel connects is a mistake, and also one that two channels connect: without
# a channel of its own it got the channel number 0, and with it the messages of
# other ports. The limits of the numbers of a port and of the number of
# processes, for config_reader.py.
#
# Modified by Kirill Brazhnikov, 2026-12-27: limits for the numbers of buffers,
# events, ..., partitions, slots and channels, for the memory of a partition,
# for the length of the schedule and for the addresses of the memory blocks. A
# partition can only name memory blocks that the project has, each only once,
# and a memory block has to be used by a partition. Before, such a mistake gave
# only a message of the compiler, or none. The direction of a port is one of the
# two words that the schema config.xsd has. count_tables() is for the check of
# the memory of the kernel. The comments use the present names of the libraries.
# A partition may be a POSIX partition, and it may give the sizes of the stack
# of its main process and of all its stacks.
#
# Modified by Kirill Brazhnikov, 2026-12-30: in a POSIX partition, main() runs
# in a thread, which has the main stack; the main process has one of its own.
#
# Modified by Kirill Brazhnikov, 2026-12-31: the time slices of the threads of a
# POSIX partition; the I/O ports and the named semaphores of a partition. the
# timers of a POSIX partition, and the thread of libc for them. Whether a
# partition may set the calendar time.
#
# Modified by Kirill Brazhnikov, 2027-01-01: A POSIX partition that may write to
# a memory block has a second view of it. The element <Sockets>. An error that
# the libraries of a partition report is one of the partition, if config.xml
# doesn't say something else. A module can have a name. The keys of the values
# that each thread has for itself. The message queues of a POSIX partition. The
# volumes, and the partitions that use them.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
#
# The configuration of a project as structures. config_reader.py fills them in
# from the files config.xml, and the templates in misc/templates make C code of
# them:
#
#   Configuration     a project, with everything below
#     Partition         a partition
#     Port              a port of a partition
#     Channel           connects two ports; each of its ends is a Connection
#     TimeSlot          a slot of the schedule
#     MemoryBlock       a memory block that partitions can share
#     BlockUse          a memory block that a partition uses
#     Volume            a volume with files
#     VolumeUse         a volume that a partition uses
#     IoRange           I/O ports that a partition may use
#     Space             the memory of a partition
#     ErrorTable        what the health monitor does after an error
#
# Each mistake in the configuration raises ConfigError with a text for the user.
#
# The templates use many of the names in this file. So look for a name in
# misc/templates too, before you change or remove it.

import os
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

HELP = '''\
Usage: misc/scripts/generate/deployment.py uses this file; it isn't run by
itself.

It has the configuration of a project as structures, from which the templates in
misc/templates make deployment.c.

How to build, from the top-level directory (make help shows the rest):

    make mutex
'''


# ----------------------------------------------------------------------------
# Constants
# ----------------------------------------------------------------------------

# All times are in nanoseconds. This is one millisecond, the shortest time that
# a slot of the schedule and the refresh period of a sampling port may have.
MILLISECOND = 1000 * 1000

# The memory is mapped in pages of this size, in bytes.
PAGE_SIZE = 4096

# The page tables have several levels. A table of the last one has the pages for
# 2 MiB of addresses, and a table of the level above it for 1 GiB.
LAST_TABLE = 2 * 1024 * 1024
UPPER_TABLE = 1024 * 1024 * 1024

# In the partitions, the memory blocks are between these two addresses. Below
# are the memory of the partition (x86_64) and the RAM, which the kernel sees
# there (arm64). The kernel has 32 bits for the address of a block, so it ends
# at 4 GiB, where the memory of the partition begins on arm64.
BLOCKS_START = 0x80000000
BLOCKS_END = 0x100000000

# How far behind its address a POSIX partition sees a memory block once more, to
# read it only: JET_MEMORY_BLOCK_READ_VIEW in
# jetos/kernel/include/core/memblocks_config.h.
READ_VIEW = 0x200000000

# The first numbers of the addresses of IPv4 that are for the partition itself
# (127.0.0.1), and for multicast groups. Those after them aren't used.
LOOPBACK = 127
FIRST_MULTICAST = 224
LAST_MULTICAST = 239

# The most partitions: SYSTEM_LIMIT_NUMBER_OF_PARTITIONS in
# jetos/kernel/include/system_limits.h.
MAX_PARTITIONS = 32

# The most slots of the schedule, and the most channels between ports of each
# kind: the kernel counts them in 8 bits (pok_module_sched_n,
# pok_channels_queuing_n and pok_channels_sampling_n).
MAX_SLOTS = 255
MAX_CHANNELS = 255

# The last I/O port of a processor of x86_64: the first one is 0.
LAST_IO_PORT = 0xffff

# The most I/O ports that a partition may use. At each switch between two
# partitions, the kernel takes the ports of the first one back and allows those
# of the second one, 8 at a time. So this number limits how late a slot starts.
MAX_IO_PORTS = 1024

# The longest schedule: 365 days. The kernel adds the lengths of the slots to
# the time since its start, in 64 bits. These have room for 292 years, so no sum
# is ever too large for them.
MAX_MAJOR_FRAME = 365 * 24 * 60 * 60 * 1000 * MILLISECOND

# The most bytes of a message of a port, and the most messages that a queueing
# port may hold; also of a message queue of POSIX, for which the kernel has no
# limits. They are SYSTEM_LIMIT_MESSAGE_SIZE and
# SYSTEM_LIMIT_NUMBER_OF_MESSAGES in jetos/kernel/include/system_limits.h.
MAX_MESSAGE_SIZE = 8192
MAX_NB_MESSAGE = 512

# The most <Receive> and the most <Join> of a partition: the kernel has a bit
# for each of them in a number of 32 bits (JET_SOCKET_PORTS_MAX in
# jetos/kernel/include/uapi/socket_types.h). The last port of a host.
MAX_SOCKET_PORTS = 32
LAST_PORT = 65535

# The size of the blocks in which a volume stores its files: JET_RAMFS_BLOCK in
# jetos/kernel/include/fs/ramfs.h.
VOLUME_BLOCK = 1024

# The most files and directories of a volume. The kernel has a table of their
# names, and looks through all of it for each name in a path. So this number
# limits how long that takes.
MAX_NB_FILE = 256

# The most processes of a partition, without its main process and its error
# handler: SYSTEM_LIMIT_NUMBER_OF_PROCESSES in
# jetos/libs/include/arinc653/types.h. The area that the kernel shares with a
# partition has room for so many (JET_KERNEL_SHARED_SIZE).
MAX_PROCESSES = 128

# The most buffers of a partition, and also the most blackboards, semaphores,
# events and mutexes: SYSTEM_LIMIT_NUMBER_OF_BUFFERS, ... in
# jetos/libs/include/arinc653/types.h. tests/objects has so many of each.
MAX_OBJECTS = 256

# The most bytes of memory that a partition can have in all, with its heap and
# its stacks: 1 GiB. It is POK_PARTITION_MEMORY_MAX_SIZE in
# jetos/kernel/include/asp/space.h.
MAX_PARTITION_MEMORY = 1024 * 1024 * 1024

# How long a time slice of a thread with the policy SCHED_RR is, in nanoseconds,
# if config.xml doesn't say anything else. The windows of the partitions are
# longer, so several threads get their turn in one window.
TIME_SLICE = MILLISECOND

# The shortest and the longest time slice: 100 microseconds and 1 second. With
# shorter ones, the kernel would need a good part of the processor time to
# switch between the threads. With longer ones, SCHED_RR would hardly differ
# from SCHED_FIFO.
MIN_TIME_SLICE = 100 * 1000
MAX_TIME_SLICE = 1000 * MILLISECOND

# The most keys for which each thread of a POSIX partition can have a value of
# its own: as many as POSIX guarantees an application (_POSIX_THREAD_KEYS_MAX).
# The values need 8 bytes for each thread and each key.
MAX_KEYS = 128

# How many bytes a partition has for the stack of each process, if its
# config.xml doesn't say anything else.
STACK_SIZE = 8 * 1024

# The least bytes for the stack on which main() runs. The first functions, which
# start the libraries and main(), need more than 3 KiB (make stack-report).
MIN_MAIN_STACK = 4 * 1024

# How many bytes the stack of the main process of a POSIX partition has. This
# process only starts the libraries and the thread that runs main(). With
# SANITIZE=1, it needs more than 6 KiB if an assertion fails there.
START_STACK = STACK_SIZE

# How many bytes libarinc653 needs in the heap of a partition for each buffer,
# blackboard, ... of ARINC 653. The messages in buffers and blackboards come on
# top of that: config.xml gives their size.
BUFFER_SIZE = 150
BLACKBOARD_SIZE = 100
SEMAPHORE_SIZE = 50
EVENT_SIZE = 50
MUTEX_SIZE = 64

# The heap and the stacks of a partition start at an address that this number
# divides. So many bytes are added to a heap that config.xml asks for.
HEAP_ALIGNMENT = 16

# The two kinds of ports.
QUEUEING = 'queueing'
SAMPLING = 'sampling'

# The states in which an error can happen, in the order of their numbers in the
# kernel. Their names there have POK_SYSTEM_STATE_ in front. The schema
# config.xsd has the same names (SystemState).
SYSTEM_STATES = [
    'INIT_PARTOS',
    'INIT_PARTUSER',
    'INTERRUPT_HANDLER',
    'OS_MOD',
    'OS_PART',
    'ERROR_HANDLER',
    'USER',
]

# The errors, in the order of their numbers in the kernel. Their names there
# have POK_ERROR_ID_ in front. The schema has the same names (ErrorId).
ERROR_IDS = [
    'MODPOSTPROCEVENT_ELIST',
    'ILLEGAL_REQUEST',
    'APPLICATION_ERROR',
    'PARTLOAD_ERROR',
    'NUMERIC_ERROR',
    'MEMORY_VIOLATION',
    'DEADLINE_MISSED',
    'HARDWARE_FAULT',
    'POWER_FAIL',
    'STACK_OVERFLOW',
    'PROCINIT_ERROR',
    'NOMEMORY_PROCDATA',
    'ASSERT',
    'CONFIG_ERROR',
    'CHECK_POOL',
    'UNHANDLED_INT',
]


# A mistake in the configuration. "raise ConfigError(text)" leaves all functions
# up to main() of deployment.py, which shows the text to the user.
class ConfigError(Exception):
    pass


# Returns the form of a name that is used to compare it with another one: with
# small letters. For ARINC 653, "Main" and "MAIN" are the same name. Only the
# letters A to Z change, as in strncasecmp() of the kernel and of libc.
def name_key(name):
    key = ''
    for character in name:
        if 'A' <= character <= 'Z':
            character = character.lower()
        key = key + character
    return key


# Returns the first number from a value on that another number divides. The
# operator // of Python is the division of integers, / in C.
def round_up(value, unit):
    return (value + unit - 1) // unit * unit


# Checks that there aren't too many of something.
#
#   what       what it is, for the message
#   count      how many there are
#   largest    how many there can be
def check_count(what, count, largest):
    if count > largest:
        raise ConfigError('there can be %d %s, not %d' % (largest, what, count))


# ----------------------------------------------------------------------------
# The parts of a configuration
# ----------------------------------------------------------------------------

# What the health monitor does after an error. The system has one table, and
# each partition has another one. Both are searched for the state in which the
# error happened, and for the error.
class ErrorTable:
    # default_action is the action after an error that config.xml doesn't name.
    def __init__(self, default_action):
        self.default_action = default_action

        # levels[state][error] says who handles the error. In the table of the
        # system, 0 is the system and 1 is the partition. In the table of a
        # partition, 0 is the partition and 1 is the process. An error that has
        # no entry has the level 0.
        self.levels = {}

        # actions[state][error] is the action after the error, such as 'IDLE'.
        self.actions = {}

        # Only in the table of a partition: user_level_codes[error] has the code
        # that the error handler of the partition gets, and its description.
        self.user_level_codes = {}

        # In the beginning, no state has an entry.
        for state in SYSTEM_STATES:
            self.levels[state] = {}
            self.actions[state] = {}

    # For the template: the levels of an error in all states as one number. Its
    # bit 0 is the level in the first one of SYSTEM_STATES, its bit 1 the level
    # in the second one, and so on.
    def level_selector_total(self, error):
        total = 0
        bit = 1
        for state in SYSTEM_STATES:
            # get() returns None if the error has no entry.
            if self.levels[state].get(error) == 1:
                total = total + bit
            bit = bit * 2
        return total

    # For the template: the action after an error in a state.
    def get_action(self, state, error):
        # get() returns its second argument if the error has no entry.
        return self.actions[state].get(error, self.default_action)


# A port of a partition.
class Port:
    # kind is QUEUEING or SAMPLING, direction is 'SOURCE' or 'DESTINATION'.
    def __init__(self, kind, name, direction, max_message_size):
        self.kind = kind
        self.name = name
        # The most bytes that a message may have.
        self.max_message_size = max_message_size
        # The most messages that a queueing port can hold.
        self.max_nb_message = 1
        # Its partition. Partition.add_port() sets it.
        self.partition = None
        # The number of its channel among those of its kind, or None as long as
        # no channel connects it. Configuration.add_channel() sets it.
        self.channel_id = None

        # Does the partition send messages through it, or receive them?
        self.sends = direction == 'SOURCE'

    # For the template: whether the partition sends messages through it.
    def is_src(self):
        return self.sends


# One end of a channel: a port.
class Connection:
    def __init__(self, port):
        self.port = port

    # For the template: a port of a partition in this system. There is no other
    # kind of connection.
    def get_kind_constant(self):
        return 'Local'


# Connects a port that sends messages with one that receives them.
class Channel:
    def __init__(self, source, destination):
        if source.kind != destination.kind:
            raise ConfigError('a channel connects the %s port %s with the %s '
                              'port %s: they have to be of the same kind'
                              % (source.kind, source.name, destination.kind,
                                 destination.name))
        if not source.sends:
            raise ConfigError('port %s is the source of a channel, but its '
                              'direction is DESTINATION' % source.name)
        if destination.sends:
            raise ConfigError('port %s is the destination of a channel, but '
                              'its direction is SOURCE' % destination.name)
        if source.max_message_size > destination.max_message_size:
            raise ConfigError('port %s sends messages of up to %d bytes, but '
                              'port %s receives only up to %d'
                              % (source.name, source.max_message_size,
                                 destination.name,
                                 destination.max_message_size))

        self.src = Connection(source)
        self.dst = Connection(destination)
        self.max_message_size = source.max_message_size
        # Only for queueing ports: the most messages at each of its ends.
        self.max_nb_message_send = source.max_nb_message
        self.max_nb_message_receive = destination.max_nb_message


# A memory block that a partition uses.
class BlockUse:
    def __init__(self, name, access):
        # Its name, as the config.xml of the partition writes it.
        self.name = name
        # The access that the partition has to it, such as 'READ_ONLY'.
        self.access = access


# A range of I/O ports that a partition may use: from first to last.
class IoRange:
    def __init__(self, first, last):
        self.first = first
        self.last = last

    # Returns how many ports it has.
    def get_count(self):
        return self.last - self.first + 1

    # Whether it has a port that another range has, too.
    def overlaps(self, other):
        return self.first <= other.last and other.first <= self.last


# A port at which a partition receives messages with the sockets of POSIX
# (<Receive>). The kernel has the memory for its messages from the start.
class SocketPort:
    def __init__(self, partition, number):
        self.partition = partition
        self.number = number
        self.max_message_size = 0
        self.max_nb_message = 0
        # Its place in the list of its partition.
        self.index = 0


# A port of a host to which a partition may send (<Send>).
class SocketTarget:
    def __init__(self, host_name, number):
        self.host_name = host_name
        self.number = number
        # check_sockets() finds these two: the Host, and the SocketReceivers.
        self.host = None
        self.receivers = []


# A port that gets the messages for a SocketTarget.
class SocketReceiver:
    # port is a SocketPort. group is the place of the multicast group in the
    # list of its partition, or None if the target is the partition itself.
    def __init__(self, port, group):
        self.port = port
        self.group = group


# A message queue that a partition may create with mq_open() (<Message_Queue>).
# libc has the memory for its messages from the start.
class MessageQueue:
    def __init__(self, name, max_message_size, max_nb_message):
        self.name = name
        self.max_message_size = max_message_size
        self.max_nb_message = max_nb_message


# A volume with files (<Volume> of the project). It is in RAM.
class Volume:
    def __init__(self, name, size, max_nb_file):
        self.name = name
        # How many bytes there are for the contents of its files.
        self.size = size
        # The most files and directories that it can have.
        self.max_nb_file = max_nb_file
        # Its place in Configuration.volumes: 0 for the first one.
        self.index = 0

    # For the template: how many blocks it has.
    def get_blocks(self):
        return self.size // VOLUME_BLOCK


# A volume that a partition uses (<Volume> of the partition).
class VolumeUse:
    def __init__(self, volume_name, alias, may_write):
        # Its name in the project, as the config.xml of the partition writes it.
        self.volume_name = volume_name
        # The name that it has in the partition: that of a directory in /.
        self.alias = alias
        # Whether the partition may change it, and not only read it.
        self.may_write = may_write
        # check_volumes() finds the Volume with the name.
        self.volume = None


# A partition.
class Partition:
    def __init__(self, name, identifier, index):
        self.name = name
        # The number that GET_PARTITION_STATUS returns for it.
        self.part_id = identifier
        # Its place in Configuration.partitions: 0 for the first one.
        self.part_index = index
        # Whether it is a system partition, which uses jetos/syspart.
        self.is_system = False
        # Whether it is a POSIX partition, which may create processes, ports and
        # its error handler in the mode NORMAL, too.
        self.is_posix = False
        # Whether it may set the calendar time, which all partitions share.
        self.sets_calendar_time = False

        # The most processes that it creates, without its main process and its
        # error handler.
        self.num_threads = 0
        # How long a time slice of its threads is, in nanoseconds, if it is a
        # POSIX partition.
        self.time_slice = TIME_SLICE
        # The most keys that it creates with pthread_key_create(), if it is a
        # POSIX partition.
        self.num_keys = 0
        # The size of the heap that it asks for, in bytes.
        self.heap = 0
        # The size of the stack on which its main() runs, in bytes.
        self.main_stack = STACK_SIZE
        # The size of the memory for all its stacks, in bytes, or None if
        # config.xml doesn't give it.
        self.stacks = None

        # The most buffers, blackboards, ... of ARINC 653 that it creates.
        self.num_arinc653_buffers = 0
        self.num_arinc653_blackboards = 0
        self.num_arinc653_semaphores = 0
        self.num_arinc653_events = 0
        self.num_arinc653_mutexes = 0
        # The names of the semaphores that it may create with sem_open(), if it
        # is a POSIX partition.
        self.named_semaphores = []
        # The message queues that it may create with mq_open(), each as a
        # MessageQueue, if it is a POSIX partition.
        self.message_queues = []
        # The most timers that it creates with timer_create(), if it is a POSIX
        # partition; None if it has no <Timers> and so can't use alarm() either.
        self.num_timers = None
        # How many bytes the messages in all its buffers need, and those in all
        # its blackboards.
        self.buffer_data_size = 0
        self.blackboard_data_size = 0

        self.ports_queueing = []
        self.ports_sampling = []

        # The memory blocks that it uses, each as a BlockUse.
        self.block_uses = []

        # The I/O ports that it may use, each range as an IoRange.
        self.io_ranges = []

        # The volumes that it uses, each as a VolumeUse.
        self.volume_uses = []

        # The sockets of POSIX: the ports at which it receives messages, those
        # to which it may send, and the names of the multicast groups that it
        # may join. check_sockets() finds the hosts with these names.
        self.socket_ports = []
        self.socket_targets = []
        self.socket_group_names = []
        self.socket_groups = []

        # What it does after an error that config.xml doesn't name: it stops
        # (goes into the mode IDLE).
        self.hm_table = ErrorTable('IDLE')

        # config.xml can't give a period and a duration yet. If they are None,
        # the template takes the length of the schedule and total_time.
        self.period = None
        self.duration = None

        # Configuration.add_time_slot() sets these two: the length of all its
        # slots together, and whether its periodic processes can start in one.
        self.total_time = 0
        self.has_periodic_processing_start = False

    # Returns the port with a name, or None if there is none.
    def find_port(self, name):
        for port in self.ports_queueing + self.ports_sampling:
            if name_key(port.name) == name_key(name):
                return port
        return None

    # Adds a port.
    def add_port(self, port):
        if self.find_port(port.name) is not None:
            raise ConfigError('partition %s has two ports with the name %s '
                              '(capital and small letters are the same)'
                              % (self.name, port.name))
        port.partition = self
        if port.kind == QUEUEING:
            self.ports_queueing.append(port)
        else:
            self.ports_sampling.append(port)

    # Returns its SocketPort with a number, or None if there is none.
    def find_socket_port(self, number):
        for port in self.socket_ports:
            if port.number == number:
                return port
        return None

    # Adds a port at which it receives messages.
    def add_socket_port(self, port):
        if self.find_socket_port(port.number) is not None:
            raise ConfigError('partition %s has two <Receive> with the port %d'
                              % (self.name, port.number))
        port.index = len(self.socket_ports)
        self.socket_ports.append(port)
        check_count('<Receive> in the partition ' + self.name,
                    len(self.socket_ports), MAX_SOCKET_PORTS)

    # Adds a port of a host to which it may send.
    def add_socket_target(self, target):
        for other in self.socket_targets:
            if (name_key(other.host_name) == name_key(target.host_name)
                    and other.number == target.number):
                raise ConfigError('partition %s has two <Send> with the host '
                                  '%s and the port %d'
                                  % (self.name, target.host_name,
                                     target.number))
        self.socket_targets.append(target)
        check_count('<Send> in the partition ' + self.name,
                    len(self.socket_targets), MAX_OBJECTS)

    # Adds the name of a multicast group that it may join.
    def add_socket_group(self, name):
        for other in self.socket_group_names:
            if name_key(other) == name_key(name):
                raise ConfigError('partition %s has two <Join> with the host %s'
                                  % (self.name, name))
        self.socket_group_names.append(name)
        check_count('<Join> in the partition ' + self.name,
                    len(self.socket_group_names), MAX_SOCKET_PORTS)

    # Whether its config.xml has something in <Sockets>.
    def has_sockets(self):
        return (len(self.socket_ports) > 0 or len(self.socket_targets) > 0
                or len(self.socket_group_names) > 0)

    # For the template: how many events of other partitions can wait for it. One
    # for each port at which a process can wait, one for the ports of others
    # that have room again, and two for its timer.
    def get_event_slots(self):
        slots = len(self.ports_queueing) + len(self.socket_ports) + 2
        if self.has_sockets():
            slots = slots + 1
        return slots

    # Returns the BlockUse with a name, or None if it doesn't use this block.
    def find_block_use(self, name):
        for use in self.block_uses:
            if name_key(use.name) == name_key(name):
                return use
        return None

    # Adds a memory block that it uses.
    def add_block_use(self, name, access):
        if self.find_block_use(name) is not None:
            raise ConfigError('partition %s names the memory block %s twice '
                              '(capital and small letters are the same)'
                              % (self.name, name))
        self.block_uses.append(BlockUse(name, access))

    # Adds a volume that it uses.
    def add_volume_use(self, use):
        for other in self.volume_uses:
            if name_key(other.volume_name) == name_key(use.volume_name):
                raise ConfigError('partition %s names the volume %s twice '
                                  '(capital and small letters are the same)'
                                  % (self.name, use.volume_name))
            if name_key(other.alias) == name_key(use.alias):
                raise ConfigError('partition %s has two volumes with the name '
                                  '%s (capital and small letters are the same)'
                                  % (self.name, use.alias))
        self.volume_uses.append(use)

    # For the template: the number of its processes, with its main process and
    # its error handler, and in a POSIX partition with the thread that runs
    # main() and the one of libc.
    def get_needed_threads(self):
        needed = 1 + 1 + self.num_threads + self.get_service_threads()
        if self.is_posix:
            needed = needed + 1
        return needed

    # Returns how many threads libc creates for itself: one, if the partition
    # has timers, which waits for their expiration.
    def get_service_threads(self):
        if self.num_timers is None:
            return 0
        return 1

    # For the template: the number of its timers, with the one for alarm().
    def get_needed_timers(self):
        if self.num_timers is None:
            return 0
        return self.num_timers + 1

    # Returns how long the time slices of its threads are, in nanoseconds. In an
    # ARINC 653 partition, there are none: 0.
    def get_time_slice(self):
        if self.is_posix:
            return self.time_slice
        return 0

    # For the templates: the size of the stack of its main process, in bytes.
    # In an ARINC 653 partition, main() runs on this stack.
    def get_start_stack(self):
        if self.is_posix:
            return START_STACK
        return self.main_stack

    # Returns how many bytes of stacks it needs until main() runs. The thread of
    # libc is created before.
    def get_first_stacks(self):
        if self.is_posix:
            return (START_STACK + self.main_stack
                    + self.get_service_threads() * STACK_SIZE)
        return self.main_stack

    # For the template: the size of its heap in bytes. libarinc653 takes the
    # memory for buffers, blackboards, ... from the heap too.
    def get_heap_size(self):
        size = self.buffer_data_size + self.blackboard_data_size
        size = size + self.num_arinc653_buffers * BUFFER_SIZE
        size = size + self.num_arinc653_blackboards * BLACKBOARD_SIZE
        size = size + self.num_arinc653_semaphores * SEMAPHORE_SIZE
        size = size + self.num_arinc653_events * EVENT_SIZE
        size = size + self.num_arinc653_mutexes * MUTEX_SIZE
        if self.heap > 0:
            size = size + self.heap + HEAP_ALIGNMENT
        return size


# The memory of a partition.
class Space:
    def __init__(self, size, partition):
        # How many bytes its code and its variables need. The stacks and the
        # heap have memory of their own.
        self.size = size
        self.part = partition

    # For the template: the size of its stacks in bytes. Without a size in
    # config.xml, the error handler, each of the processes of <Threads> and the
    # thread of libc have STACK_SIZE bytes. The kernel rounds each stack up to a
    # multiple of HEAP_ALIGNMENT, so the memory for them is one, too: then the
    # first stacks that fit in here also fit in the kernel.
    def get_stack_size(self):
        size = self.part.stacks
        if size is None:
            others = 1 + self.part.num_threads
            size = self.part.get_first_stacks() + others * STACK_SIZE
        return round_up(size, HEAP_ALIGNMENT)

    # Returns how many bytes of memory the kernel takes for the partition. It
    # puts the heap behind the variables and the stacks behind the heap, and
    # gives it whole pages: this is what ja_space_init() works out, too.
    def get_total_size(self):
        size = self.size
        if self.part.get_heap_size() > 0:
            size = round_up(size, HEAP_ALIGNMENT) + self.part.get_heap_size()
        size = round_up(size, HEAP_ALIGNMENT) + self.get_stack_size()
        return round_up(size, PAGE_SIZE)


# A slot of the schedule.
class TimeSlot:
    # kind is 'Partition', 'Monitor', 'GDB' or 'Spare' (nothing runs).
    def __init__(self, kind, duration):
        if duration < MILLISECOND:
            raise ConfigError('a slot of the schedule has %d ns: the least is '
                              '1 ms' % duration)
        self.kind = kind
        # Its length in nanoseconds.
        self.duration = duration
        # Only for the kind 'Partition': the partition that runs, and whether
        # its periodic processes can start at the beginning of the slot.
        self.partition = None
        self.periodic_processing_start = False

    # For the template: the name of its kind in the kernel, for example
    # POK_SLOT_PARTITION.
    def get_kind_constant(self):
        return 'POK_SLOT_' + self.kind.upper()


# A memory block that partitions can share.
class MemoryBlock:
    def __init__(self, name, size):
        if size < 1 or size > BLOCKS_END - BLOCKS_START:
            raise ConfigError('memory block %s: its size is 1 byte to 2 GiB, '
                              'not %d bytes' % (name, size))
        self.name = name
        self.actual_size = size
        # The address at which the partitions see it.
        self.virt_addr = 0
        # Whether it is the memory of a device. Then phys_addr is the address of
        # the device. The kernel itself finds a place for the other blocks.
        self.is_device = False
        self.phys_addr = 0
        # access[n] is the access of the partition number n, counted from 1, for
        # example 'READ_WRITE'. A partition that doesn't use it has no entry.
        self.access = {}
        # The numbers of the partitions that also have a view of it which they
        # can only read: mmap() of POSIX needs it for PROT_READ. They are the
        # POSIX partitions that can write to it.
        self.views = []

    # The address of its first page: the kernel can only map whole pages.
    def first_page(self):
        return self.virt_addr // PAGE_SIZE * PAGE_SIZE

    # The address after its last page.
    def end_of_pages(self):
        return round_up(self.virt_addr + self.actual_size, PAGE_SIZE)

    # Checks its addresses, which are known now. The kernel would only refuse
    # wrong ones when it starts.
    def check_addresses(self):
        # The operator % is the remainder of the division, as in C.
        if self.virt_addr % PAGE_SIZE != 0:
            raise ConfigError('memory block %s: its VirtualAddress is a '
                              'multiple of %d, not 0x%x'
                              % (self.name, PAGE_SIZE, self.virt_addr))
        if self.virt_addr < BLOCKS_START or self.end_of_pages() > BLOCKS_END:
            raise ConfigError('memory block %s: it can be from 0x%x to 0x%x in '
                              'the partitions, not from 0x%x to 0x%x'
                              % (self.name, BLOCKS_START, BLOCKS_END - 1,
                                 self.virt_addr, self.end_of_pages() - 1))
        if self.is_device and self.phys_addr % PAGE_SIZE != 0:
            raise ConfigError('memory block %s: the PhysicalAddress of a '
                              'device is a multiple of %d, not 0x%x'
                              % (self.name, PAGE_SIZE, self.phys_addr))

    # Whether the partition number n (see access) sees it.
    def is_seen_by(self, n):
        return n in self.access and self.access[n] != 'NO_ACCESS'


# A host: a name and an address of IPv4 for the sockets of POSIX. It is a
# partition, or a multicast group, to which several partitions can belong.
class Host:
    # address is a text with four numbers, which config.xsd has checked.
    # partition_name is the name of the partition, or None.
    def __init__(self, name, address, partition_name):
        self.name = name
        self.partition_name = partition_name
        # The address as a number: the first number of the text is the highest
        # byte.
        self.address = 0
        for number in address.split('.'):
            # str(int("010")) is "10": another program could take such a number
            # for an octal one.
            if int(number) > 255 or str(int(number)) != number:
                raise ConfigError('host %s: \'%s\' is not an address of IPv4: '
                                  'its numbers are from 0 to 255, without '
                                  'zeros before them' % (name, address))
            self.address = self.address * 256 + int(number)

        # Nobody could tell such a name from an address.
        if name.replace('.', '').isdigit():
            raise ConfigError('host %s: the name has only digits' % name)
        # The first number tells what an address is for.
        first = self.address // 0x1000000
        if partition_name is None:
            if first < FIRST_MULTICAST or first > LAST_MULTICAST:
                raise ConfigError('host %s: a host without PartitionNameRef is '
                                  'a multicast group, whose address is from '
                                  '224.0.0.0 to 239.255.255.255, not %s'
                                  % (name, address))
        elif first == 0 or first == LOOPBACK or first >= FIRST_MULTICAST:
            raise ConfigError('host %s: a partition can\'t have the address %s'
                              % (name, address))


# ----------------------------------------------------------------------------
# The configuration of a project
# ----------------------------------------------------------------------------

class Configuration:
    def __init__(self):
        # For the template, which can't use the constants of this file.
        self.system_states_all = SYSTEM_STATES
        self.error_ids_all = ERROR_IDS

        # The name of the module. It is empty if config.xml doesn't give it one.
        self.name = ''

        # The partitions, and the memory of each one, in the same order.
        self.partitions = []
        self.spaces = []
        # The schedule, and its length in nanoseconds (the major time frame).
        self.slots = []
        self.major_frame = 0
        # The channels: Port.channel_id is a place in one of these lists.
        self.channels_queueing = []
        self.channels_sampling = []
        self.memory_blocks = []
        self.volumes = []
        # The hosts for the sockets.
        self.hosts = []

        # What the system does after an error that config.xml doesn't name: it
        # stops. But the errors in a process and in an error handler are left to
        # the partition (level 1), unless config.xml says something else. So is
        # the error that the libraries of a partition report when one of their
        # checks fails: otherwise, a partition could stop the system with it.
        self.module_hm_table = ErrorTable('SHUTDOWN')
        for state in ('ERROR_HANDLER', 'USER'):
            for error in ERROR_IDS:
                self.module_hm_table.levels[state][error] = 1
        self.module_hm_table.levels['OS_PART']['APPLICATION_ERROR'] = 1

    # Returns the partition with a name, or None if there is none.
    def find_partition(self, name):
        for partition in self.partitions:
            if name_key(partition.name) == name_key(name):
                return partition
        return None

    # Adds a partition.
    #
    #   name          its name
    #   identifier    the number that GET_PARTITION_STATUS returns for it
    #   size          the size of its memory in bytes
    #   returns       the new partition
    def add_partition(self, name, identifier, size):
        if self.find_partition(name) is not None:
            raise ConfigError('two partitions have the name %s (capital and '
                              'small letters are the same)' % name)
        for other in self.partitions:
            if other.part_id == identifier:
                raise ConfigError('the partitions %s and %s have the same '
                                  'Identifier, %d'
                                  % (other.name, name, identifier))
        partition = Partition(name, identifier, len(self.partitions))
        self.partitions.append(partition)
        self.spaces.append(Space(size, partition))
        return partition

    # Adds a slot at the end of the schedule.
    def add_time_slot(self, slot):
        self.slots.append(slot)
        self.major_frame = self.major_frame + slot.duration
        if slot.partition is not None:
            partition = slot.partition
            partition.total_time = partition.total_time + slot.duration
            if slot.periodic_processing_start:
                partition.has_periodic_processing_start = True

    # Adds a channel from one port to another one. A port is the end of exactly
    # one channel: a second one is refused here, and check() looks for ports
    # that have none.
    def add_channel(self, source, destination):
        channel = Channel(source, destination)
        for port in (source, destination):
            if port.channel_id is not None:
                raise ConfigError('partition %s: two channels connect the port '
                                  '%s' % (port.partition.name, port.name))
        if source.kind == QUEUEING:
            channels = self.channels_queueing
        else:
            channels = self.channels_sampling
        # Its number is its place in the list.
        source.channel_id = len(channels)
        destination.channel_id = len(channels)
        channels.append(channel)

    # Returns the memory block with a name, or None if there is none.
    def find_memory_block(self, name):
        for block in self.memory_blocks:
            if name_key(block.name) == name_key(name):
                return block
        return None

    # Adds a memory block, with the access that the partitions have to it.
    def add_memory_block(self, block):
        if self.find_memory_block(block.name) is not None:
            raise ConfigError('two memory blocks have the name %s (capital and '
                              'small letters are the same)' % block.name)
        for partition in self.partitions:
            use = partition.find_block_use(block.name)
            if use is not None:
                block.access[partition.part_index + 1] = use.access
                if (partition.is_posix and not block.is_device
                        and use.access == 'READ_WRITE'):
                    block.views.append(partition.part_index + 1)
        self.memory_blocks.append(block)

    # Returns the volume with a name, or None if there is none.
    def find_volume(self, name):
        for volume in self.volumes:
            if name_key(volume.name) == name_key(name):
                return volume
        return None

    # Adds a volume.
    def add_volume(self, volume):
        if self.find_volume(volume.name) is not None:
            raise ConfigError('two volumes have the name %s (capital and small '
                              'letters are the same)' % volume.name)
        volume.index = len(self.volumes)
        self.volumes.append(volume)
        check_count('volumes', len(self.volumes), MAX_OBJECTS)

    # Adds a host. Each name, each address and each partition is only in one of
    # them.
    def add_host(self, host):
        for other in self.hosts:
            if name_key(other.name) == name_key(host.name):
                raise ConfigError('two hosts have the name %s (capital and '
                                  'small letters are the same)' % host.name)
            if other.address == host.address:
                raise ConfigError('the hosts %s and %s have the same address'
                                  % (other.name, host.name))
            if (host.partition_name is not None
                    and other.partition_name is not None
                    and name_key(other.partition_name)
                    == name_key(host.partition_name)):
                raise ConfigError('the hosts %s and %s are the same partition'
                                  % (other.name, host.name))
        self.hosts.append(host)
        check_count('hosts', len(self.hosts), MAX_OBJECTS)

    # Returns the host that a partition is, or None.
    def find_host_of(self, partition):
        for host in self.hosts:
            if (host.partition_name is not None
                    and name_key(host.partition_name)
                    == name_key(partition.name)):
                return host
        return None

    # Returns the host with a name, or None if there is none.
    def find_host(self, name):
        for host in self.hosts:
            if name_key(host.name) == name_key(name):
                return host
        return None

    # For the template: how many bytes of RAM the partitions, the memory blocks
    # and the volumes need. The memory of a device isn't RAM.
    def get_needed_ram(self):
        needed = 0
        for space in self.spaces:
            needed = needed + space.get_total_size()
        for block in self.memory_blocks:
            if not block.is_device:
                needed = needed + round_up(block.actual_size, PAGE_SIZE)
        for volume in self.volumes:
            needed = needed + volume.size
        return needed

    # For the template: how many page tables of the two last levels the kernel
    # needs. It makes one when a partition has a page in the addresses that the
    # table is for (map_user_page() in space.c). Each partition has its own.
    def count_tables(self):
        count = 0
        for space in self.spaces:
            # Where the partition has pages: its own memory, whose first address
            # is a multiple of 1 GiB, and the memory blocks. The number of the
            # tables is the same if its memory is taken to begin at 0.
            areas = [(0, space.get_total_size())]
            for block in self.memory_blocks:
                if block.is_seen_by(space.part.part_index + 1):
                    areas.append((block.first_page(), block.end_of_pages()))
                if space.part.part_index + 1 in block.views:
                    areas.append((READ_VIEW + block.first_page(),
                                  READ_VIEW + block.end_of_pages()))

            for length in (LAST_TABLE, UPPER_TABLE):
                # The numbers of the tables: two areas can be in the same one,
                # which a set() has only once.
                tables = set()
                for start, end in areas:
                    for number in range(start // length,
                                        (end - 1) // length + 1):
                        tables.add(number)
                count = count + len(tables)
        return count

    # For the template: the most ports of the sockets, or multicast groups, that
    # a partition has.
    def get_most_socket_ports(self):
        most = 0
        for partition in self.partitions:
            most = max(most, len(partition.socket_ports),
                       len(partition.socket_groups))
        return most

    # For the template: whether a partition may use I/O ports.
    def has_io_ports(self):
        for partition in self.partitions:
            if len(partition.io_ranges) > 0:
                return True
        return False

    # Checks what can only be checked when the configuration is complete.
    def check(self):
        check_count('partitions', len(self.partitions), MAX_PARTITIONS)
        check_count('slots', len(self.slots), MAX_SLOTS)
        check_count('channels between queueing ports',
                    len(self.channels_queueing), MAX_CHANNELS)
        check_count('channels between sampling ports',
                    len(self.channels_sampling), MAX_CHANNELS)
        if self.major_frame > MAX_MAJOR_FRAME:
            raise ConfigError('the slots of the schedule take %d s together, '
                              'more than 365 days'
                              % (self.major_frame // (1000 * MILLISECOND)))
        for space in self.spaces:
            if space.get_total_size() > MAX_PARTITION_MEMORY:
                raise ConfigError('partition %s: its memory, its heap and its '
                                  'stacks have %d bytes together, more than %d'
                                  % (space.part.name, space.get_total_size(),
                                     MAX_PARTITION_MEMORY))

        if len(self.slots) == 0 or self.slots[0].kind != 'Partition':
            raise ConfigError('the first slot of the schedule has to be that '
                              'of a partition')
        for partition in self.partitions:
            if not partition.has_periodic_processing_start:
                raise ConfigError('partition %s has no slot with '
                                  'PeriodicProcessingStart="true"'
                                  % partition.name)

        # The kernel finds in the channel of a port how long its messages may be
        # and where they go. So a port needs one, also if the partition doesn't
        # use it.
        for partition in self.partitions:
            for port in partition.ports_queueing + partition.ports_sampling:
                if port.channel_id is None:
                    raise ConfigError('partition %s: no <Channel> connects the '
                                      'port %s' % (partition.name, port.name))

        # A memory block that nobody uses is probably one with a wrong name in
        # the config.xml of a partition.
        for partition in self.partitions:
            for use in partition.block_uses:
                if self.find_memory_block(use.name) is None:
                    raise ConfigError('partition %s: there is no memory block '
                                      '"%s"' % (partition.name, use.name))
        for block in self.memory_blocks:
            if len(block.access) == 0:
                raise ConfigError('memory block %s: no partition uses it'
                                  % block.name)

        for host in self.hosts:
            if (host.partition_name is not None
                    and self.find_partition(host.partition_name) is None):
                raise ConfigError('host %s: there is no partition "%s"'
                                  % (host.name, host.partition_name))

        for partition in self.partitions:
            if partition.has_sockets():
                self.check_groups(partition)
        for partition in self.partitions:
            for target in partition.socket_targets:
                self.find_receivers(partition, target)

        # Compare each memory block with all blocks after it.
        for i in range(len(self.memory_blocks)):
            for j in range(i + 1, len(self.memory_blocks)):
                self.check_two_blocks(self.memory_blocks[i],
                                      self.memory_blocks[j])

        self.check_io_ports()
        for partition in self.partitions:
            self.check_volume_uses(partition)
        for volume in self.volumes:
            self.check_volume(volume)

    # Finds the volumes that a partition uses. In the partition, each one is a
    # directory in /. There are also the names of its shared memory objects,
    # which are memory blocks, so no volume can have such a name.
    def check_volume_uses(self, partition):
        for use in partition.volume_uses:
            use.volume = self.find_volume(use.volume_name)
            if use.volume is None:
                raise ConfigError('partition %s: there is no volume "%s"'
                                  % (partition.name, use.volume_name))
            if partition.find_block_use(use.alias) is not None:
                raise ConfigError('partition %s: a memory block and a volume '
                                  'have the same name there, %s'
                                  % (partition.name, use.alias))

    # Checks which partitions use a volume. Only one may change it: this is a
    # rule of ARINC 653 and of FACE. Without one, it would always be empty.
    def check_volume(self, volume):
        users = 0
        writers = []
        for partition in self.partitions:
            for use in partition.volume_uses:
                if use.volume is volume:
                    users = users + 1
                    if use.may_write:
                        writers.append(partition.name)
        if users == 0:
            raise ConfigError('volume %s: no partition uses it' % volume.name)
        if len(writers) == 0:
            raise ConfigError('volume %s: no partition may write to it, so it '
                              'would always be empty' % volume.name)
        if len(writers) > 1:
            raise ConfigError('volume %s: only one partition may write to it, '
                              'not %s' % (volume.name, ' and '.join(writers)))

    # Checks that a partition with <Sockets> has an address, and finds the
    # multicast groups that it may join.
    def check_groups(self, partition):
        if self.find_host_of(partition) is None:
            raise ConfigError('partition %s: it has <Sockets>, but no <Host> '
                              'gives it an address' % partition.name)
        for name in partition.socket_group_names:
            host = self.find_host(name)
            if host is None:
                raise ConfigError('partition %s: <Join>: there is no host "%s"'
                                  % (partition.name, name))
            if host.partition_name is not None:
                raise ConfigError('partition %s: <Join>: the host %s is a '
                                  'partition, not a multicast group'
                                  % (partition.name, host.name))
            partition.socket_groups.append(host)

    # Finds the ports that get what a partition sends to a target. A message
    # that nobody could ever get is a mistake in the configuration.
    def find_receivers(self, partition, target):
        where = ('partition %s: <Send> to the port %d of the host %s'
                 % (partition.name, target.number, target.host_name))
        target.host = self.find_host(target.host_name)
        if target.host is None:
            raise ConfigError(where + ': there is no such host')

        for other in self.partitions:
            port = other.find_socket_port(target.number)
            if port is None:
                continue
            if target.host in other.socket_groups:
                group = other.socket_groups.index(target.host)
                target.receivers.append(SocketReceiver(port, group))
            elif self.find_host_of(other) is target.host:
                target.receivers.append(SocketReceiver(port, None))

        if len(target.receivers) == 0:
            raise ConfigError(where + ': no partition receives messages there')
        # The sender gets one answer, whether its message is too long.
        for receiver in target.receivers:
            if (receiver.port.max_message_size
                    != target.receivers[0].port.max_message_size):
                raise ConfigError(where + ': the members of the group have '
                                  'different values of MaxMessageSize')

    # Checks the I/O ports of the partitions: that none has too many, and that
    # each port is in one range only. A device has several ports that belong
    # together, so two partitions that share it would disturb each other. That
    # the kernel uses none of them is checked in the C code, which knows the
    # board.
    def check_io_ports(self):
        # The ranges of all partitions; names[i] has the one with ranges[i].
        ranges = []
        names = []
        for partition in self.partitions:
            count = 0
            for io_range in partition.io_ranges:
                count = count + io_range.get_count()
                ranges.append(io_range)
                names.append(partition.name)
            check_count('I/O ports in the partition ' + partition.name, count,
                        MAX_IO_PORTS)

        # Compare each range with all ranges after it.
        for i in range(len(ranges)):
            for j in range(i + 1, len(ranges)):
                if ranges[i].overlaps(ranges[j]):
                    raise ConfigError(
                        'the I/O ports 0x%x to 0x%x of the partition %s and '
                        '0x%x to 0x%x of the partition %s overlap'
                        % (ranges[i].first, ranges[i].last, names[i],
                           ranges[j].first, ranges[j].last, names[j]))

    # Checks that no partition sees two memory blocks at the same addresses. The
    # kernel maps one block after the other, page by page: the second one would
    # take the place of the first one, and nothing would notice it.
    def check_two_blocks(self, first, second):
        # Is one of them completely before the other one?
        if first.end_of_pages() <= second.first_page():
            return
        if second.end_of_pages() <= first.first_page():
            return

        # They overlap. That matters only if a partition sees both.
        names = []
        for partition in self.partitions:
            n = partition.part_index + 1
            if first.is_seen_by(n) and second.is_seen_by(n):
                names.append(partition.name)
        if len(names) > 0:
            raise ConfigError(
                'the memory blocks %s (0x%x to 0x%x) and %s (0x%x to 0x%x) '
                'overlap in: %s'
                % (first.name, first.first_page(), first.end_of_pages(),
                   second.name, second.first_page(), second.end_of_pages(),
                   ', '.join(names)))


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
