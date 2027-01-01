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
# Modified by Kirill Brazhnikov, 2026-10-31: parses the optional
# System_HM_Table and Module_HM_Table (ARINC 653 Part 1), so the system
# integrator can choose error levels and module recovery actions.
#
# Modified by Kirill Brazhnikov, 2026-10-31: the partition identifier is
# taken from the Identifier attribute of <Definition> (it was ignored and
# partitions were numbered from 0).
#
# Modified by Kirill Brazhnikov, 2026-11-01: parses the optional
# <ARINC653_Mutexes Count="..."/> (number of ARINC 653 mutexes, 0 if
# absent).
#
# Modified by Kirill Brazhnikov, 2026-12-25: parses the optional attribute Type
# of a memory block: INPUT_OUTPUT is the memory of a device; it shows with -h
# and --help, and when it is run, what it is for.
#
# Modified by Kirill Brazhnikov, 2026-12-26: deployment.py uses it (its help
# says so); moved from misc/arinc653_xml_conf.py, with a name that says what it
# does; written anew in simple steps with comments, for readers who know C
# better than Python. Each mistake in a config.xml has a message that names the
# element. The network, which no config.xml uses, is removed. The size of a
# message and the number of messages of a port, and the number of processes of a
# partition, have to be within their limits.
#
# Modified by Kirill Brazhnikov, 2026-12-27: limits for the other numbers of a
# partition, too. -1 buffers were a huge number for libarinc653: the objects of
# the partition then shared memory, and nothing noticed it. The schema
# config.xsd checks the form of a config.xml, so this file doesn't check it any
# more. A slot has the attributes of a partition only if it is one, and a
# partition names a memory block only once. The attribute KernelAccess of a
# memory block, which had no effect, is removed. The identifier of a partition
# is at most 255: for a larger one, there was only a message of the compiler.
# Three new attributes: Environment of <Definition>, MainStack and Stacks of
# <Memory>.
#
# Modified by Kirill Brazhnikov, 2026-12-30: the stacks of a POSIX partition
# also need room for the one on which it starts.
#
# Modified by Kirill Brazhnikov, 2026-12-31: the attribute TimeSlice of
# <Threads>; the elements <IO_Ports> and <Named_Semaphores>. The element
# <Timers>. The attribute SetCalendarTime.
#
# Modified by Kirill Brazhnikov, 2027-01-01: the type INPUT_OUTPUT of a memory
# block has the name IO. The element <Hosts>. The element <Sockets>. The name of
# a module. The attribute Keys of <Threads>. The element <Message_Queues>. The
# elements <Volumes>.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
#
# Reads the configuration of a project, config.xml, into the structures of
# config_data.py.
#
# A config.xml consists of elements. An element has attributes, and there can be
# other elements in it. These are the elements that this file reads, and the
# functions that do it:
#
#   <Partitions>
#     <Partition>                                     read_partition()
#       <Definition Name= Identifier= System= Environment= />
#       <Memory Bytes= Heap= MainStack= Stacks= />
#       <Threads Count= TimeSlice= Keys= />
#       <ARINC653_Buffers Count= Data_Size= />, ...
#       <Named_Semaphores>                            read_named_semaphores()
#       <Message_Queues>                              read_message_queues()
#       <Timers Count= />
#       <ARINC653_Ports>                              read_ports()
#       <HM_Table>                                    read_partition_errors()
#       <Memory_Blocks>
#       <IO_Ports>                                    read_io_ports()
#       <Sockets>                                     read_sockets()
#       <Volumes>                                     read_volume_uses()
#   <Schedule>                                        read_schedule()
#     <Slot Type= Duration= ... />
#   <Connection_Table>                                read_channels()
#     <Channel>
#   <Memory_Blocks>                                   read_memory_block()
#     <Memory_Block Name= Size= ... />
#   <Hosts>                                           read_hosts()
#     <Host Name= Address= PartitionNameRef= />
#   <Volumes>                                         read_volume()
#     <Volume Name= Size= MaxNbFile= />
#   <System_HM_Table>                                 read_error_levels()
#   <Module_HM_Table>                                 read_error_actions()
#
# The package lxml has read the text of the file before. It gives for each
# element:
#
#   element.tag              its name
#   element.find(name)       the first element with this name in it, or None
#   element.findall(name)    all of them
#   element.get(name)        the text of an attribute, or None
#
# Before this file gets the elements, deployment.py has checked them with the
# schema config.xsd. So here it is sure that each element has the elements and
# the attributes that it needs, and no others, and that their texts have the
# right form. This file and config_data.py check what a schema can't: the limits
# of the numbers, and whether the names in different places fit together.

import os
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from generate import config_data
from generate.config_data import ConfigError

HELP = '''\
Usage: misc/scripts/generate/deployment.py uses this file; it isn't run by
itself.

It reads the configuration of a project and of its partitions (config.xml).

How to build, from the top-level directory (make help shows the rest):

    make mutex
'''

# The largest identifier of a partition: the kernel has 8 bits for it
# (pok_partition_id_t).
MAX_IDENTIFIER = 255

# The kernel sees the memory of devices only below this address: 4 GiB.
DEVICE_MEMORY_END = 4 * 1024 * 1024 * 1024

# The codes that the error handler of a partition can get, with the description
# that comes with them. Their names in config.xml and in the kernel have
# POK_ERROR_KIND_ in front.
ERROR_CODES = {
    'ILLEGAL_REQUEST': 'Illegal Request',
    'APPLICATION_ERROR': 'Application Error',
    'NUMERIC_ERROR': 'Numeric Error',
    'MEMORY_VIOLATION': 'Memory Violation',
    'DEADLINE_MISSED': 'Deadline Missed',
    'HARDWARE_FAULT': 'Hardware Fault',
    'POWER_FAIL': 'Power Fail',
    'STACK_OVERFLOW': 'Stack Overflow',
    'PARTITION_CONFIGURATION': 'Config Error',
}


# ----------------------------------------------------------------------------
# Reading attributes
# ----------------------------------------------------------------------------

# Returns the value of an attribute that is a number, such as Count="4".
def number(element, name):
    return int(element.get(name))


# Returns the value of an attribute that is an address or the size of a memory
# block. It may be a hexadecimal number, such as Size="0x1000".
def address(element, name):
    # With the 0, int() also knows numbers that start with 0x.
    return int(element.get(name), 0)


# Returns the value of an attribute that is a size, in bytes. The text may end
# with K for 1024 bytes or with M for 1024 * 1024 bytes, such as Bytes="300K".
def size(element, name):
    text = element.get(name)
    unit = 1
    if text.endswith('K'):
        unit = 1024
    elif text.endswith('M'):
        unit = 1024 * 1024
    if unit != 1:
        # The text without its last letter.
        text = text[:-1]
    return int(text) * unit


# Returns the value of an attribute that is a time, in nanoseconds. The text may
# end with s, ms or ns, such as Duration="50ms". Without a unit, it has
# nanoseconds.
def time(element, name):
    text = element.get(name)
    # "ms" and "ns" also end with "s", so they come first.
    if text.endswith('ns'):
        digits = text[:-2]
        unit = 1
    elif text.endswith('ms'):
        digits = text[:-2]
        unit = config_data.MILLISECOND
    elif text.endswith('s'):
        digits = text[:-1]
        unit = 1000 * config_data.MILLISECOND
    else:
        digits = text
        unit = 1
    return int(digits) * unit


# Returns the value of an attribute that is true or false. Without the
# attribute, it is false.
def boolean(element, name):
    return element.get(name) in ('true', '1')


# Returns the value of an attribute that is one of the names in a list of
# config_data.py. The schema has the same names. This check is for the case that
# somebody adds one only there: the templates would leave out what belongs to
# it, without a message.
#
#   names    the list, ERROR_IDS or SYSTEM_STATES
def name_of_list(element, name, names):
    text = element.get(name)
    if text not in names:
        raise ConfigError('<%s>: config.xsd has the %s "%s", but '
                          'config_data.py doesn\'t' % (element.tag, name, text))
    return text


# Checks that a number is in its range.
#
#   what        what the number is, for the message
#   value       the number
#   smallest    the smallest number that is allowed
#   largest     the largest one
def check_limits(what, value, smallest, largest):
    if value < smallest or value > largest:
        raise ConfigError('%s is from %d to %d, not %d'
                          % (what, smallest, largest, value))


# ----------------------------------------------------------------------------
# Partitions
# ----------------------------------------------------------------------------

# Finds the identifiers of partitions, which GET_PARTITION_STATUS returns. A
# partition without the attribute Identifier gets the smallest number from 1 on
# that no other partition has.
#
#   elements    the elements <Partition>
#   returns     the list of their identifiers, in the same order
def read_identifiers(elements):
    # First the partitions that have the attribute; None stands for the others.
    identifiers = []
    for element in elements:
        definition = element.find('Definition')
        if definition.get('Identifier') is None:
            identifiers.append(None)
            continue
        identifier = number(definition, 'Identifier')
        check_limits('partition %s: the Identifier' % definition.get('Name'),
                     identifier, 0, MAX_IDENTIFIER)
        identifiers.append(identifier)

    # Then the others.
    for i in range(len(identifiers)):
        if identifiers[i] is None:
            identifier = 1
            while identifier in identifiers:
                identifier = identifier + 1
            identifiers[i] = identifier
    return identifiers


# Returns the Count of an element of a partition: how many processes, buffers,
# ... it creates at most.
#
#   partition    the name of the partition, for the message
#   element      the element, such as <ARINC653_Buffers>
#   largest      the largest number that is allowed
def read_count(partition, element, largest):
    count = number(element, 'Count')
    check_limits('partition %s: the Count of <%s>' % (partition, element.tag),
                 count, 0, largest)
    return count


# Returns how many bytes of memory a partition gets for something.
#
#   partition    the name of the partition, for the message
#   element      the element, such as <Memory>
#   name         its attribute with the size
#   smallest     the smallest size that is allowed
def read_memory(partition, element, name, smallest):
    length = size(element, name)
    check_limits('partition %s: the %s of <%s>'
                 % (partition, name, element.tag),
                 length, smallest, config_data.MAX_PARTITION_MEMORY)
    return length


# Reads a <Partition> and adds the partition to a configuration.
def read_partition(conf, element, identifier):
    definition = element.find('Definition')
    name = definition.get('Name')
    memory = element.find('Memory')
    partition = conf.add_partition(name, identifier,
                                   read_memory(name, memory, 'Bytes', 1))

    # Attributes that need not be there.
    partition.is_system = boolean(definition, 'System')
    partition.is_posix = definition.get('Environment') == 'POSIX'
    partition.sets_calendar_time = boolean(definition, 'SetCalendarTime')
    if memory.get('Heap') is not None:
        partition.heap = read_memory(name, memory, 'Heap', 0)
    if memory.get('MainStack') is not None:
        partition.main_stack = read_memory(name, memory, 'MainStack',
                                           config_data.MIN_MAIN_STACK)
    # The timers of POSIX. The thread of libc that waits for them needs a stack.
    timers = element.find('Timers')
    if timers is not None:
        # An ARINC 653 partition can't use the timers of POSIX.
        if not partition.is_posix:
            raise ConfigError('partition %s: only a POSIX partition can have '
                              '<Timers>' % name)
        partition.num_timers = read_count(name, timers,
                                          config_data.MAX_OBJECTS)

    # Without the first stacks, the partition couldn't start.
    if memory.get('Stacks') is not None:
        partition.stacks = read_memory(name, memory, 'Stacks',
                                       partition.get_first_stacks())

    threads = element.find('Threads')
    partition.num_threads = read_count(name, threads,
                                       config_data.MAX_PROCESSES)
    if threads.get('TimeSlice') is not None:
        # Nothing in an ARINC 653 partition would have such time slices.
        if not partition.is_posix:
            raise ConfigError('partition %s: only a POSIX partition can have '
                              'the TimeSlice of <Threads>' % name)
        partition.time_slice = time(threads, 'TimeSlice')
        check_limits('partition %s: the TimeSlice of <Threads>' % name,
                     partition.time_slice, config_data.MIN_TIME_SLICE,
                     config_data.MAX_TIME_SLICE)
    if threads.get('Keys') is not None:
        # Only the library of a POSIX partition has such keys.
        if not partition.is_posix:
            raise ConfigError('partition %s: only a POSIX partition can have '
                              'the Keys of <Threads>' % name)
        partition.num_keys = number(threads, 'Keys')
        check_limits('partition %s: the Keys of <Threads>' % name,
                     partition.num_keys, 0, config_data.MAX_KEYS)

    # The objects of ARINC 653.
    buffers = element.find('ARINC653_Buffers')
    partition.num_arinc653_buffers = read_count(
        name, buffers, config_data.MAX_OBJECTS)
    partition.buffer_data_size = read_memory(name, buffers, 'Data_Size', 0)
    blackboards = element.find('ARINC653_Blackboards')
    partition.num_arinc653_blackboards = read_count(
        name, blackboards, config_data.MAX_OBJECTS)
    partition.blackboard_data_size = read_memory(name, blackboards,
                                                 'Data_Size', 0)
    partition.num_arinc653_events = read_count(
        name, element.find('ARINC653_Events'), config_data.MAX_OBJECTS)
    partition.num_arinc653_semaphores = read_count(
        name, element.find('ARINC653_Semaphores'), config_data.MAX_OBJECTS)
    # Older configurations don't have this one: then there are no mutexes.
    mutexes = element.find('ARINC653_Mutexes')
    if mutexes is not None:
        partition.num_arinc653_mutexes = read_count(name, mutexes,
                                                    config_data.MAX_OBJECTS)

    semaphores = element.find('Named_Semaphores')
    if semaphores is not None:
        read_named_semaphores(partition, semaphores)

    queues = element.find('Message_Queues')
    if queues is not None:
        read_message_queues(partition, queues)

    read_ports(partition, element.find('ARINC653_Ports'))

    errors = element.find('HM_Table')
    if errors is not None:
        read_partition_errors(partition.hm_table, errors)

    # The memory blocks that it uses. They are described in the config.xml of
    # the project; here is only the access that the partition has to them.
    blocks = element.find('Memory_Blocks')
    if blocks is not None:
        for block in blocks.findall('Memory_Block'):
            partition.add_block_use(block.get('NameRef'),
                                    block.get('UserAccess', 'READ_ONLY'))

    ports = element.find('IO_Ports')
    if ports is not None:
        read_io_ports(partition, ports)

    sockets = element.find('Sockets')
    if sockets is not None:
        read_sockets(partition, sockets)

    volumes = element.find('Volumes')
    if volumes is not None:
        read_volume_uses(partition, volumes)
    return partition


# Reads <Named_Semaphores>: the semaphores that a partition may create with
# sem_open(). The schema has checked that no name is there twice.
def read_named_semaphores(partition, element):
    # An ARINC 653 partition can't use sem_open().
    if not partition.is_posix:
        raise ConfigError('partition %s: only a POSIX partition can have '
                          '<Named_Semaphores>' % partition.name)
    for item in element.findall('Semaphore'):
        partition.named_semaphores.append(item.get('Name'))
    check_limits('partition %s: the number of <Semaphore> in '
                 '<Named_Semaphores>' % partition.name,
                 len(partition.named_semaphores), 0, config_data.MAX_OBJECTS)


# Reads <Message_Queues>: the message queues that a partition may create with
# mq_open(). The schema has checked that no name is there twice.
def read_message_queues(partition, element):
    # An ARINC 653 partition can't use mq_open().
    if not partition.is_posix:
        raise ConfigError('partition %s: only a POSIX partition can have '
                          '<Message_Queues>' % partition.name)
    for item in element.findall('Message_Queue'):
        name = item.get('Name')
        where = ('partition %s: the %%s of the <Message_Queue> %s'
                 % (partition.name, name))
        max_message_size = size(item, 'MaxMessageSize')
        check_limits(where % 'MaxMessageSize', max_message_size, 1,
                     config_data.MAX_MESSAGE_SIZE)
        max_nb_message = number(item, 'MaxNbMessage')
        check_limits(where % 'MaxNbMessage', max_nb_message, 1,
                     config_data.MAX_NB_MESSAGE)
        partition.message_queues.append(
            config_data.MessageQueue(name, max_message_size, max_nb_message))
    check_limits('partition %s: the number of <Message_Queue> in '
                 '<Message_Queues>' % partition.name,
                 len(partition.message_queues), 0, config_data.MAX_OBJECTS)


# Reads <Volumes> of a partition: the volumes that it uses, and what it may do
# with them. They are described in the config.xml of the project.
def read_volume_uses(partition, element):
    # An ARINC 653 partition has no functions for files yet.
    if not partition.is_posix:
        raise ConfigError('partition %s: only a POSIX partition can have '
                          '<Volumes>' % partition.name)
    for item in element.findall('Volume'):
        name = item.get('NameRef')
        partition.add_volume_use(config_data.VolumeUse(
            name, item.get('Alias', name),
            item.get('UserAccess') == 'READ_WRITE'))


# Reads <IO_Ports>: the ranges of I/O ports that a partition may use.
def read_io_ports(partition, element):
    for item in element.findall('Port_Range'):
        first = address(item, 'First')
        check_limits('partition %s: the First of <Port_Range>' % partition.name,
                     first, 0, config_data.LAST_IO_PORT)
        last = address(item, 'Last')
        check_limits('partition %s: the Last of <Port_Range>' % partition.name,
                     last, first, config_data.LAST_IO_PORT)
        partition.io_ranges.append(config_data.IoRange(first, last))


# Reads the attribute Port of an element in <Sockets>: a port of a host.
def read_port_number(partition, item):
    value = number(item, 'Port')
    check_limits('partition %s: the Port of <%s>' % (partition.name, item.tag),
                 value, 1, config_data.LAST_PORT)
    return value


# Checks that a number of a <Receive> is from 1 to a largest one: see
# check_port().
def check_receive(port, name, value, largest):
    check_limits('partition %s: the %s of the <Receive> with the port %d'
                 % (port.partition.name, name, port.number), value, 1, largest)


# Reads <Sockets>: the ports at which a partition receives messages, those to
# which it may send, and the multicast groups that it may join. config_data.py
# looks for the hosts when all partitions are known.
def read_sockets(partition, element):
    # An ARINC 653 partition can't use sockets.
    if not partition.is_posix:
        raise ConfigError('partition %s: only a POSIX partition can have '
                          '<Sockets>' % partition.name)
    for item in element.findall('Receive'):
        port = config_data.SocketPort(partition,
                                      read_port_number(partition, item))
        port.max_message_size = size(item, 'MaxMessageSize')
        check_receive(port, 'MaxMessageSize', port.max_message_size,
                      config_data.MAX_MESSAGE_SIZE)
        port.max_nb_message = number(item, 'MaxNbMessage')
        check_receive(port, 'MaxNbMessage', port.max_nb_message,
                      config_data.MAX_NB_MESSAGE)
        partition.add_socket_port(port)
    for item in element.findall('Join'):
        partition.add_socket_group(item.get('HostNameRef'))
    for item in element.findall('Send'):
        partition.add_socket_target(
            config_data.SocketTarget(item.get('HostNameRef'),
                                     read_port_number(partition, item)))


# Checks that a number of a port is from 1 to a largest one. The kernel relies
# on it: with messages of 0 bytes, the first partition that received one would
# stop the whole system, and a port for 0 messages would block its channel. The
# kernel counts messages and bytes in 16 bits, so they may not be too large.
#
#   port       the port, for the message
#   name       the attribute in config.xml that has the number
#   value      the number
#   largest    the largest number that is allowed
def check_port(port, name, value, largest):
    check_limits('partition %s: the %s of the port %s'
                 % (port.partition.name, name, port.name), value, 1, largest)


# Reads <ARINC653_Ports>: the ports of a partition. (The ports of some system
# partitions also have an attribute Protocol. It is only a remark for readers.)
def read_ports(partition, element):
    for item in element.findall('Queueing_Port'):
        port = config_data.Port(config_data.QUEUEING, item.get('Name'),
                                item.get('Direction'),
                                size(item, 'MaxMessageSize'))
        port.max_nb_message = number(item, 'MaxNbMessage')
        partition.add_port(port)
        check_port(port, 'MaxMessageSize', port.max_message_size,
                   config_data.MAX_MESSAGE_SIZE)
        check_port(port, 'MaxNbMessage', port.max_nb_message,
                   config_data.MAX_NB_MESSAGE)

    for item in element.findall('Sampling_Port'):
        port = config_data.Port(config_data.SAMPLING, item.get('Name'),
                                item.get('Direction'),
                                size(item, 'MaxMessageSize'))
        # The partition itself gives the refresh period to the kernel, when it
        # creates the port. Here it is only checked.
        if time(item, 'Refresh') < config_data.MILLISECOND:
            raise ConfigError('port %s: Refresh is at least 1 ms' % port.name)
        partition.add_port(port)
        check_port(port, 'MaxMessageSize', port.max_message_size,
                   config_data.MAX_MESSAGE_SIZE)


# Reads the <HM_Table> of a partition: what it does after an error in one of its
# processes. An <Error> has these attributes:
#
#   ErrorCode    the error, such as NUMERIC_ERROR
#   Level        PROCESS: the error handler of the partition gets the error
#                PARTITION: the partition does what Action says
#   Action       IGNORE, IDLE, COLD_START or WARM_START. With the level PROCESS,
#                it counts if there is no error handler, or if the partition
#                isn't in the mode NORMAL
#   Code         the code that the error handler gets for the error
def read_partition_errors(table, element):
    for item in element.findall('Error'):
        error = name_of_list(item, 'ErrorCode', config_data.ERROR_IDS)
        if item.get('Level') == 'PROCESS':
            table.levels['USER'][error] = 1
        table.actions['USER'][error] = item.get('Action')

        code = item.get('Code').replace('POK_ERROR_KIND_', '')
        table.user_level_codes[error] = (code, ERROR_CODES[code])


# ----------------------------------------------------------------------------
# The system as a whole
# ----------------------------------------------------------------------------

# Checks that a slot has the two attributes of the slot of a partition if it is
# one, and only then. A schema can't check what depends on another attribute.
def check_slot(element):
    kind = element.get('Type')
    for name in ('PartitionNameRef', 'PeriodicProcessingStart'):
        if kind == 'Partition' and element.get(name) is None:
            raise ConfigError('<Slot Type="Partition"> has no attribute %s'
                              % name)
        if kind != 'Partition' and element.get(name) is not None:
            raise ConfigError('<Slot Type="%s"> has the attribute %s, which is '
                              'only for the type Partition' % (kind, name))


# Reads <Schedule>: the slots, which are run through again and again.
def read_schedule(conf, element):
    for item in element.findall('Slot'):
        check_slot(item)
        kind = item.get('Type')
        slot = config_data.TimeSlot(kind, time(item, 'Duration'))
        if kind == 'Partition':
            name = item.get('PartitionNameRef')
            slot.partition = conf.find_partition(name)
            if slot.partition is None:
                raise ConfigError('<Slot>: no partition has the name "%s"'
                                  % name)
            slot.periodic_processing_start = boolean(item,
                                                     'PeriodicProcessingStart')
        conf.add_time_slot(slot)


# Reads <Connection_Table>: the channels between the ports of partitions.
def read_channels(conf, element):
    for item in element.findall('Channel'):
        source = read_port_of_channel(conf, item.find('Source'))
        destination = read_port_of_channel(conf, item.find('Destination'))
        conf.add_channel(source, destination)


# Reads the <Source> or the <Destination> of a channel and returns its port.
def read_port_of_channel(conf, element):
    item = element.find('Standard_Partition')
    partition_name = item.get('PartitionName')
    port_name = item.get('PortName')
    partition = conf.find_partition(partition_name)
    if partition is None:
        raise ConfigError('<Channel>: no partition has the name "%s"'
                          % partition_name)
    port = partition.find_port(port_name)
    if port is None:
        raise ConfigError('<Channel>: the partition %s has no port "%s"'
                          % (partition_name, port_name))
    return port


# Reads a <Memory_Block> of the project.
def read_memory_block(conf, element):
    block = config_data.MemoryBlock(element.get('Name'),
                                    address(element, 'Size'))
    block.virt_addr = address(element, 'VirtualAddress')
    block.phys_addr = address(element, 'PhysicalAddress')

    # DATA, also without the attribute, is normal memory, IO the memory of a
    # device.
    block.is_device = element.get('Type') == 'IO'
    if block.is_device:
        if block.phys_addr + block.actual_size > DEVICE_MEMORY_END:
            raise ConfigError('memory block %s: the memory of a device has to '
                              'be below 4 GiB' % block.name)
    block.check_addresses()
    conf.add_memory_block(block)


# Reads a <Volume> of the project.
def read_volume(conf, element):
    name = element.get('Name')
    length = size(element, 'Size')
    if length == 0 or length % config_data.VOLUME_BLOCK != 0:
        raise ConfigError('volume %s: its Size is a multiple of %d bytes, not '
                          '%d' % (name, config_data.VOLUME_BLOCK, length))
    max_nb_file = number(element, 'MaxNbFile')
    check_limits('volume %s: the MaxNbFile' % name, max_nb_file, 1,
                 config_data.MAX_NB_FILE)
    conf.add_volume(config_data.Volume(name, length, max_nb_file))


# Reads <System_HM_Table>, which says who handles an error: the system itself
# (MODULE) or the partition. PARTITION and PROCESS mean the same here: the
# <HM_Table> of the partition chooses between the two.
def read_error_levels(table, element):
    for state_element in element.findall('System_State_Entry'):
        state = name_of_list(state_element, 'SystemState',
                             config_data.SYSTEM_STATES)
        for item in state_element.findall('Error_ID_Level'):
            error = name_of_list(item, 'ErrorIdentifier', config_data.ERROR_IDS)
            if item.get('ErrorLevel') == 'MODULE':
                table.levels[state][error] = 0
            else:
                table.levels[state][error] = 1


# Reads <Module_HM_Table>, which says what the system does after an error that
# it handles itself: IGNORE, SHUTDOWN (it stops) or RESET (it starts anew, and
# the partitions get the start condition HM_MODULE_RESTART).
def read_error_actions(table, element):
    for state_element in element.findall('System_State_Entry'):
        state = name_of_list(state_element, 'SystemState',
                             config_data.SYSTEM_STATES)
        for item in state_element.findall('Error_ID_Action'):
            error = name_of_list(item, 'ErrorIdentifier', config_data.ERROR_IDS)
            table.actions[state][error] = item.get('Action')


# ----------------------------------------------------------------------------
# What deployment.py calls
# ----------------------------------------------------------------------------

# Reads the config.xml of a project.
#
#   root       its outermost element
#   returns    the configuration
def read_project(root):
    conf = config_data.Configuration()
    if root.get('Name') is not None:
        conf.name = root.get('Name')
    elements = root.find('Partitions').findall('Partition')
    identifiers = read_identifiers(elements)
    for i in range(len(elements)):
        read_partition(conf, elements[i], identifiers[i])

    # These elements need the partitions, so they come after them.
    read_schedule(conf, root.find('Schedule'))
    channels = root.find('Connection_Table')
    if channels is not None:
        read_channels(conf, channels)
    blocks = root.find('Memory_Blocks')
    if blocks is not None:
        for element in blocks.findall('Memory_Block'):
            read_memory_block(conf, element)
    read_hosts(conf, root)
    volumes = root.find('Volumes')
    if volumes is not None:
        for element in volumes.findall('Volume'):
            read_volume(conf, element)

    levels = root.find('System_HM_Table')
    if levels is not None:
        read_error_levels(conf.module_hm_table, levels)
    actions = root.find('Module_HM_Table')
    if actions is not None:
        read_error_actions(conf.module_hm_table, actions)

    conf.check()
    return conf


# Reads the element <Hosts> of a project, if it has one. That the partitions
# exist is checked later, when all of them are known.
#
#   conf    the configuration that gets the hosts
#   root    the outermost element of the config.xml of the project
def read_hosts(conf, root):
    hosts = root.find('Hosts')
    if hosts is not None:
        for element in hosts.findall('Host'):
            conf.add_host(config_data.Host(element.get('Name'),
                                           element.get('Address'),
                                           element.get('PartitionNameRef')))


# Reads the config.xml of one partition, without those of the other ones.
#
#   root       its outermost element, <Partition>
#   returns    the partition
def read_single_partition(root):
    conf = config_data.Configuration()
    identifiers = read_identifiers([root])
    return read_partition(conf, root, identifiers[0])


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
