#******************************************************************
#
# Institute for System Programming of the Russian Academy of Sciences
# Copyright (C) 2016 ISPRAS
# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
# the partition then shared memory, and nothing noticed it.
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
#       <Definition Name= Identifier= System= />
#       <Memory Bytes= Heap= />
#       <Threads Count= />
#       <ARINC653_Buffers Count= Data_Size= />, ...
#       <ARINC653_Ports>                              read_ports()
#       <HM_Table>                                    read_partition_errors()
#       <Memory_Blocks>
#   <Schedule>                                        read_schedule()
#     <Slot Type= Duration= ... />
#   <Connection_Table>                                read_channels()
#     <Channel>
#   <Memory_Blocks>                                   read_memory_block()
#     <Memory_Block Name= Size= ... />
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

# The largest identifier of a partition: IDENTIFIER_TYPE has 32 bits.
MAX_IDENTIFIER = 0x7fffffff

# The kernel sees the memory of devices only below this address: 4 GiB.
DEVICE_MEMORY_END = 4 * 1024 * 1024 * 1024

# The codes that the error handler of a partition can get, with the description
# that comes with them. Their names in the kernel have POK_ERROR_KIND_ in front.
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
# Reading elements and attributes
# ----------------------------------------------------------------------------

# Returns the element with a name in another element, which has to have it.
def child(element, name):
    found = element.find(name)
    if found is None:
        raise ConfigError('<%s> has no <%s>' % (element.tag, name))
    return found


# Returns the text of an attribute that an element has to have.
def attribute(element, name):
    text = element.get(name)
    if text is None:
        raise ConfigError('<%s> has no attribute %s' % (element.tag, name))
    return text


# Makes a mistake of the text of an attribute, for "raise".
#
#   expected    what the attribute should be, for the message
def wrong_text(element, name, expected):
    return ConfigError('<%s>: %s is %s, not "%s"'
                       % (element.tag, name, expected, element.get(name)))


# Returns the value of an attribute that is one of some words.
def word(element, name, words):
    text = attribute(element, name)
    if text not in words:
        raise wrong_text(element, name, ' or '.join(words))
    return text


# Returns the value of an attribute that is a number, such as Count="4".
def number(element, name):
    text = attribute(element, name)
    try:
        return int(text)
    except ValueError:
        raise wrong_text(element, name, 'a number')


# Returns the value of an attribute that is an address or the size of a memory
# block. It may be a hexadecimal number, such as Size="0x1000".
def address(element, name):
    text = attribute(element, name)
    try:
        # With the 0, int() also knows numbers that start with 0x.
        value = int(text, 0)
    except ValueError:
        value = -1
    if value < 0:
        raise wrong_text(element, name, 'a number such as 4096 or 0x1000')
    return value


# Returns the value of an attribute that is a size, in bytes. The text may end
# with K for 1024 bytes or with M for 1024 * 1024 bytes, such as Bytes="300K".
def size(element, name):
    text = attribute(element, name)
    unit = 1
    if text.endswith('K'):
        unit = 1024
    elif text.endswith('M'):
        unit = 1024 * 1024
    if unit != 1:
        # The text without its last letter.
        text = text[:-1]
    try:
        return int(text) * unit
    except ValueError:
        raise wrong_text(element, name, 'a size such as 100, 300K or 1M')


# Returns the value of an attribute that is a time, in nanoseconds. The text may
# end with s, ms or ns, such as Duration="50ms". Without a unit, it has
# nanoseconds.
def time(element, name):
    text = attribute(element, name)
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
    try:
        return int(digits) * unit
    except ValueError:
        raise wrong_text(element, name, 'a time such as 1s, 50ms or 100ns')


# Returns the value of an attribute that is true or false.
def boolean(element, name):
    text = attribute(element, name)
    if text in ('true', '1'):
        return True
    if text in ('false', '0'):
        return False
    raise wrong_text(element, name, 'true or false')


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
        definition = child(element, 'Definition')
        if definition.get('Identifier') is None:
            identifiers.append(None)
            continue
        identifier = number(definition, 'Identifier')
        if identifier < 0 or identifier > MAX_IDENTIFIER:
            raise ConfigError('partition %s: the Identifier %d is out of range'
                              % (definition.get('Name'), identifier))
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
    definition = child(element, 'Definition')
    name = attribute(definition, 'Name')
    memory = child(element, 'Memory')
    partition = conf.add_partition(name, identifier,
                                   read_memory(name, memory, 'Bytes', 1))

    # Two attributes that need not be there.
    if definition.get('System') is not None:
        partition.is_system = boolean(definition, 'System')
    if memory.get('Heap') is not None:
        partition.heap = read_memory(name, memory, 'Heap', 0)

    partition.num_threads = read_count(name, child(element, 'Threads'),
                                       config_data.MAX_PROCESSES)

    # The objects of ARINC 653.
    buffers = child(element, 'ARINC653_Buffers')
    partition.num_arinc653_buffers = read_count(
        name, buffers, config_data.MAX_OBJECTS)
    partition.buffer_data_size = read_memory(name, buffers, 'Data_Size', 0)
    blackboards = child(element, 'ARINC653_Blackboards')
    partition.num_arinc653_blackboards = read_count(
        name, blackboards, config_data.MAX_OBJECTS)
    partition.blackboard_data_size = read_memory(name, blackboards,
                                                 'Data_Size', 0)
    partition.num_arinc653_events = read_count(
        name, child(element, 'ARINC653_Events'), config_data.MAX_OBJECTS)
    partition.num_arinc653_semaphores = read_count(
        name, child(element, 'ARINC653_Semaphores'), config_data.MAX_OBJECTS)
    # Older configurations don't have this one: then there are no mutexes.
    mutexes = element.find('ARINC653_Mutexes')
    if mutexes is not None:
        partition.num_arinc653_mutexes = read_count(name, mutexes,
                                                    config_data.MAX_OBJECTS)

    read_ports(partition, child(element, 'ARINC653_Ports'))

    errors = element.find('HM_Table')
    if errors is not None:
        read_partition_errors(partition.hm_table, errors)

    # The memory blocks that it uses. They are described in the config.xml of
    # the project; here is only the access that the partition has to them.
    blocks = element.find('Memory_Blocks')
    if blocks is not None:
        for block in blocks.findall('Memory_Block'):
            key = config_data.name_key(attribute(block, 'NameRef'))
            partition.block_access[key] = block.get('UserAccess', 'READ_ONLY')
    return partition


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
        port = config_data.Port(config_data.QUEUEING, attribute(item, 'Name'),
                                attribute(item, 'Direction'),
                                size(item, 'MaxMessageSize'))
        port.max_nb_message = number(item, 'MaxNbMessage')
        partition.add_port(port)
        check_port(port, 'MaxMessageSize', port.max_message_size,
                   config_data.MAX_MESSAGE_SIZE)
        check_port(port, 'MaxNbMessage', port.max_nb_message,
                   config_data.MAX_NB_MESSAGE)

    for item in element.findall('Sampling_Port'):
        port = config_data.Port(config_data.SAMPLING, attribute(item, 'Name'),
                                attribute(item, 'Direction'),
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
        error = attribute(item, 'ErrorCode')
        if attribute(item, 'Level') == 'PROCESS':
            table.levels['USER'][error] = 1
        table.actions['USER'][error] = attribute(item, 'Action')

        code = attribute(item, 'Code').replace('POK_ERROR_KIND_', '')
        if code not in ERROR_CODES:
            raise wrong_text(item, 'Code', 'one of ' + ', '.join(ERROR_CODES))
        table.user_level_codes[error] = (code, ERROR_CODES[code])


# ----------------------------------------------------------------------------
# The system as a whole
# ----------------------------------------------------------------------------

# Reads <Schedule>: the slots, which are run through again and again.
def read_schedule(conf, element):
    for item in element.findall('Slot'):
        kind = word(item, 'Type', ['Partition', 'Monitor', 'GDB', 'Spare'])
        slot = config_data.TimeSlot(kind, time(item, 'Duration'))
        if kind == 'Partition':
            name = attribute(item, 'PartitionNameRef')
            slot.partition = conf.find_partition(name)
            if slot.partition is None:
                raise ConfigError('<Slot>: no partition has the name %s' % name)
            slot.periodic_processing_start = boolean(item,
                                                     'PeriodicProcessingStart')
        conf.add_time_slot(slot)


# Reads <Connection_Table>: the channels between the ports of partitions.
def read_channels(conf, element):
    for item in element.findall('Channel'):
        source = read_port_of_channel(conf, child(item, 'Source'))
        destination = read_port_of_channel(conf, child(item, 'Destination'))
        conf.add_channel(source, destination)


# Reads the <Source> or the <Destination> of a channel and returns its port.
def read_port_of_channel(conf, element):
    # Channels to other computers (<UDP>) aren't possible.
    item = child(element, 'Standard_Partition')
    partition_name = attribute(item, 'PartitionName')
    port_name = attribute(item, 'PortName')
    partition = conf.find_partition(partition_name)
    if partition is None:
        raise ConfigError('<Channel>: no partition has the name %s'
                          % partition_name)
    port = partition.find_port(port_name)
    if port is None:
        raise ConfigError('<Channel>: the partition %s has no port %s'
                          % (partition_name, port_name))
    return port


# Reads a <Memory_Block> of the project.
def read_memory_block(conf, element):
    block = config_data.MemoryBlock(attribute(element, 'Name'),
                                    address(element, 'Size'))
    block.virt_addr = address(element, 'VirtualAddress')
    block.phys_addr = address(element, 'PhysicalAddress')

    # DATA is normal memory, INPUT_OUTPUT the memory of a device.
    if element.get('Type') is not None:
        kind = word(element, 'Type', ['DATA', 'INPUT_OUTPUT'])
        block.is_device = kind == 'INPUT_OUTPUT'
    if block.is_device:
        if block.phys_addr + block.actual_size > DEVICE_MEMORY_END:
            raise ConfigError('memory block %s: the memory of a device has to '
                              'be below 4 GiB' % block.name)
    block.check_addresses()

    conf.add_memory_block(block)
    # The access of the kernel itself.
    access = element.get('KernelAccess', 'NONE')
    if access != 'NONE':
        block.access[0] = access


# Reads <System_HM_Table>, which says who handles an error: the system itself
# (MODULE) or the partition. PARTITION and PROCESS mean the same here: the
# <HM_Table> of the partition chooses between the two.
def read_error_levels(table, element):
    for state_element in element.findall('System_State_Entry'):
        state = word(state_element, 'SystemState', config_data.SYSTEM_STATES)
        for item in state_element.findall('Error_ID_Level'):
            error = word(item, 'ErrorIdentifier', config_data.ERROR_IDS)
            level = word(item, 'ErrorLevel', ['MODULE', 'PARTITION', 'PROCESS'])
            if level == 'MODULE':
                table.levels[state][error] = 0
            else:
                table.levels[state][error] = 1


# Reads <Module_HM_Table>, which says what the system does after an error that
# it handles itself: IGNORE, SHUTDOWN (it stops) or RESET (it starts anew, and
# the partitions get the start condition HM_MODULE_RESTART).
def read_error_actions(table, element):
    if element.get('ModuleCallback') is not None:
        raise ConfigError('<Module_HM_Table>: ModuleCallback isn\'t possible')
    for state_element in element.findall('System_State_Entry'):
        state = word(state_element, 'SystemState', config_data.SYSTEM_STATES)
        for item in state_element.findall('Error_ID_Action'):
            error = word(item, 'ErrorIdentifier', config_data.ERROR_IDS)
            table.actions[state][error] = word(
                item, 'Action', ['IGNORE', 'SHUTDOWN', 'RESET'])


# ----------------------------------------------------------------------------
# What deployment.py calls
# ----------------------------------------------------------------------------

# Reads the config.xml of a project.
#
#   root       its outermost element
#   returns    the configuration
def read_project(root):
    if root.find('Network') is not None:
        raise ConfigError('<Network>: the kernel has no network. A system '
                          'partition can have one (jetos/syspart)')

    conf = config_data.Configuration()
    elements = child(root, 'Partitions').findall('Partition')
    identifiers = read_identifiers(elements)
    for i in range(len(elements)):
        read_partition(conf, elements[i], identifiers[i])

    # These elements need the partitions, so they come after them.
    read_schedule(conf, child(root, 'Schedule'))
    channels = root.find('Connection_Table')
    if channels is not None:
        read_channels(conf, channels)
    blocks = root.find('Memory_Blocks')
    if blocks is not None:
        for element in blocks.findall('Memory_Block'):
            read_memory_block(conf, element)

    levels = root.find('System_HM_Table')
    if levels is not None:
        read_error_levels(conf.module_hm_table, levels)
    actions = root.find('Module_HM_Table')
    if actions is not None:
        read_error_actions(conf.module_hm_table, actions)

    conf.check()
    return conf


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
