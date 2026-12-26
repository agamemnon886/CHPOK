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
# Modified by Kirill Brazhnikov, 2026-12-26: misc/deployment.py imports it (its
# help says so); moved from misc/arinc653_xml_conf.py; the comments name the
# files by their new places.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

import sys

HELP = '''\
Usage: misc/scripts/deployment.py imports this module; it isn't run by itself.

It reads the configuration of a project and of its partitions (config.xml).

How to build, from the top-level directory (make help shows the rest):

    make mutex
'''

# This module isn't run: whoever does it sees what it is for, also without the
# packages that it imports.
if __name__ == '__main__':
    asked = bool({'-h', '--help'}.intersection(sys.argv))
    print(HELP, end='', file=sys.stdout if asked else sys.stderr)
    sys.exit(0 if asked else 2)

import ipaddr
import chpok_configuration

def parse_bool(s):
    # this follows xsd:boolean
    if s in ("true", "1"):
        return True
    if s in ("false", "0"):
        return False

    raise ValueError(s)

def parse_bytes(s):
    multiplier = 1
    if s.endswith("K"):
        multiplier = 2 ** 10
        s = s[:-1]
    elif s.endswith("M"):
        multiplier = 2 ** 20
        s = s[:-1]

    return int(s) * multiplier

def parse_time(s):
    # note: CHPOK uses ms internally

    if s.endswith("ns"):
        ns = int(s[:-2])
        # see the end of the function
    elif s.endswith("ms"):
        ns = int(s[:-2]) * (10 ** 6)
    elif s.endswith("s"):
        ns = int(s[:-1]) * (10 ** 9)
    else:
        # assume nanoseconds
        ns = int(s)

    return ns

class ArincConfigParser:
    # Static map: error code (without prefix) -> error description
    error_description_table = {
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

    def __init__(self, arch):
        self.arch = arch

    def parse_layout(self, root):
        """
        Minimal parsing for extract layout of the module.

        Return list of 'part_layout' objects.
        """
        partitions_layout = []

        for part_root in root.find("Partitions").findall("Partition"):
            part_name = part_root.find("Definition").attrib["Name"]
            part_is_system = False
            if "System" in part_root.find("Definition").attrib:
                part_is_system = parse_bool(part_root.find("Definition").attrib["System"])

            part_layout = chpok_configuration.PartitionLayout(part_name, part_is_system)
            partitions_layout.append(part_layout)

        return partitions_layout

    def parse(self, root):
        """
        Returns chpok_configuration.Configuration object.
        """

        conf = chpok_configuration.Configuration(self.arch)

        part_roots = root.find("Partitions").findall("Partition")
        part_ids = self.parse_partition_ids(part_roots)
        for part_root, part_id in zip(part_roots, part_ids):
            self.parse_partition(conf, part_root, part_id)

        self.parse_schedule(conf, root.find("Schedule"))

        connection_table = root.find("Connection_Table")
        if connection_table is not None:
            self.parse_channels(conf, connection_table)

        conf.network = self.parse_network(root.find("Network"))

        mem_blocks = root.find("Memory_Blocks")
        if mem_blocks is not None:
            for mem_block_root in mem_blocks.findall("Memory_Block"):
                self.parse_memory_block(conf, mem_block_root)

        # Default module HM table: errors in the error handler and in
        # processes are partition level, errors in other states are module
        # level and shut the module down. Each state gets its own dict, so
        # System_HM_Table can change one state without affecting another.
        for s in ['ERROR_HANDLER', 'USER']:
            conf.module_hm_table.level_selector[s] = {
                error_id: 1 for error_id in conf.error_ids_all }

        self.parse_system_hm(conf, root.find("System_HM_Table"))
        self.parse_module_hm(conf, root.find("Module_HM_Table"))

        conf.validate()

        return conf

    def parse_partition_ids(self, part_roots):
        """
        Partition identifiers (reported by GET_PARTITION_STATUS): the
        Identifier attribute of <Definition>, or, if it is absent, the
        lowest identifier from 1 that no other partition uses.
        """
        given = []
        for part_root in part_roots:
            definition = part_root.find("Definition")
            ident = definition.attrib.get("Identifier")
            if ident is not None:
                ident = int(ident)
                if ident < 0 or ident > 0x7fffffff:
                    raise ValueError("Partition '%s': Identifier %d is out of range"
                        % (definition.attrib["Name"], ident))
            given.append(ident)

        used = set(i for i in given if i is not None)
        ids = []
        next_id = 1
        for ident in given:
            if ident is None:
                while next_id in used:
                    next_id += 1
                ident = next_id
                used.add(ident)
            ids.append(ident)
        return ids

    def parse_partition(self, conf, part_root, part_id=None):
        # A single partition parsed on its own (for its user-space
        # deployment) has no other partitions to take identifiers from.
        if part_id is None:
            part_id = self.parse_partition_ids([part_root])[0]

        part_name = part_root.find("Definition").attrib["Name"]

        memory_size = parse_bytes(part_root.find("Memory").attrib["Bytes"])
        heap_size = parse_bytes(part_root.find("Memory").attrib.get('Heap', default='0'))

        # FIXME support partition period, which is simply a fixed attribute
        #       with no real meaning (except it can be introspected)
        # Two partitions with the same Identifier are rejected here.
        part = conf.add_partition(part_name, memory_size, part_id)

        part.is_system = False
        if "System" in part_root.find("Definition").attrib:
            part.is_system = parse_bool(part_root.find("Definition").attrib["System"])

        # FIXME support partition period, which is simply a fixed attribute
        #       with no real meaning (except it can be introspected)

        part.heap = heap_size

        part.num_threads = int(part_root.find("Threads").attrib["Count"])

        part.num_arinc653_buffers = int(part_root.find("ARINC653_Buffers").attrib["Count"])
        part.num_arinc653_blackboards = int(part_root.find("ARINC653_Blackboards").attrib["Count"])
        part.num_arinc653_events = int(part_root.find("ARINC653_Events").attrib["Count"])
        part.num_arinc653_semaphores = int(part_root.find("ARINC653_Semaphores").attrib["Count"])
        mutexes = part_root.find("ARINC653_Mutexes")
        if mutexes is not None:
            part.num_arinc653_mutexes = int(mutexes.attrib["Count"])

        part.buffer_data_size = parse_bytes(part_root.find("ARINC653_Buffers").attrib["Data_Size"])
        part.blackboard_data_size = parse_bytes(part_root.find("ARINC653_Blackboards").attrib["Data_Size"])

        self.parse_ports(part, part_root.find("ARINC653_Ports"))

        self.parse_hm(part.hm_table, part_root.find("HM_Table"))

        self.parse_partition_memory_blocks(part, part_root.find("Memory_Blocks"))

    def parse_schedule(self, conf, slot_root):
        for x in slot_root.findall("Slot"):
            slot_type = x.attrib["Type"]

            slot_duration = parse_time(x.attrib["Duration"])
            slot = None

            if slot_type == "Spare":
                slot = chpok_configuration.TimeSlotSpare(slot_duration)
            elif slot_type == "Partition":
                slot_partition = conf.get_partition_by_name(x.attrib["PartitionNameRef"])
                slot_periodic_processing_start = parse_bool(x.attrib["PeriodicProcessingStart"])

                slot = chpok_configuration.TimeSlotPartition(slot_duration,
                    slot_partition, slot_periodic_processing_start)
            elif slot_type == "Network":
                slot = chpok_configuration.TimeSlotNetwork(slot_duration)
            elif slot_type == "Monitor":
                slot = chpok_configuration.TimeSlotMonitor(slot_duration)
            elif slot_type == "GDB":
                slot = chpok_configuration.TimeSlotGDB(slot_duration)
            else:
                raise ValueError("unknown slot type %r" % slot_type)

            conf.add_time_slot(slot)

    def parse_ports(self, part, ports_root):
        for qp in ports_root.findall("Queueing_Port"):
            port_name = qp.attrib["Name"]
            port_direction = qp.attrib["Direction"]
            port_max_message_size = parse_bytes(qp.attrib["MaxMessageSize"])
            port_max_nb_messages = int(qp.attrib["MaxNbMessage"])

            port = chpok_configuration.QueueingPort(port_name, port_direction,
                port_max_message_size, port_max_nb_messages)

            if "Protocol" in qp.attrib:
                port.protocol = qp.attrib["Protocol"]
            else:
                port.protocol = None

            part.add_port_queueing(port)

        for sp in ports_root.findall("Sampling_Port"):
            port_name = sp.attrib["Name"]
            port_direction = sp.attrib["Direction"]
            port_max_message_size = parse_bytes(sp.attrib["MaxMessageSize"])
            port_refresh = parse_time(sp.attrib["Refresh"])

            port = chpok_configuration.SamplingPort(port_name, port_direction,
                port_max_message_size, port_refresh)

            if "Protocol" in sp.attrib:
                port.protocol = sp.attrib["Protocol"]
            else:
                port.protocol = None

            part.add_port_sampling(port)

    def parse_channels(self, conf, channels_root):
        for ch in channels_root.findall("Channel"):

            src = self.parse_connection(conf, ch.find("Source")[0])
            dst = self.parse_connection(conf, ch.find("Destination")[0])

            conf.add_channel(src, dst)

    def parse_connection(self, conf, connection_root):
        if connection_root.tag == "Standard_Partition":
            connection_port = conf.get_port_by_partition_and_name(
                connection_root.attrib["PartitionName"],
                connection_root.attrib["PortName"])

            return chpok_configuration.LocalConnection(connection_port)

        elif connection_root.tag == "UDP":
            res = chpok_configuration.UDPConnection()

            #print('ipaddr: ', root.attrib['IP'])
            res.host = ipaddr.IPAddress(root.attrib["IP"])
            res.port = int(root.attrib["Port"])

            return res
        else:
            raise RuntimeError("unknown connection tag name %r" % connection_root.tag)

    def parse_network(self, root):
        if root is None:
            return None

        res = chpok_configuration.NetworkConfiguration()

        res.ip = ipaddr.IPAddress(root.attrib["IP"])

        #if "MAC" in root.attrib:
        #    res.mac = bytes(int(x, 16) for x in root.attrib["MAC"].split(":"))
        #else:
        #    res.mac = None

        return res

    def parse_partition_memory_blocks(self, part, memory_blocks):
        if memory_blocks is None:
            return
        for mem_block in memory_blocks.findall("Memory_Block"):
            self.parse_partition_memory_block(part, mem_block)

    def parse_partition_memory_block(self, part, mroot):
        name = mroot.attrib["NameRef"]
        if "UserAccess" in mroot.attrib:
            user_access = mroot.attrib["UserAccess"]
        else:
            user_access = None
        part.add_mem_block(name, user_access)


    def parse_memory_block(self, conf, mroot):
        name = mroot.attrib["Name"]
        size = int(mroot.attrib["Size"], 0)

        mblock = conf.add_memory_block(name, size)

        mblock.virt_addr = int(mroot.attrib["VirtualAddress"], 0)
        mblock.phys_addr = int(mroot.attrib["PhysicalAddress"], 0)

        # The types of ARINC 653 (Memory_Requirements) that a block can have.
        mblock_type = mroot.attrib.get("Type", "DATA")
        if mblock_type not in ("DATA", "INPUT_OUTPUT"):
            raise RuntimeError(
                "Memory block %s: Type should be DATA (RAM, the default) or "
                "INPUT_OUTPUT (the memory of a device), not %s"
                % (name, mblock_type))
        mblock.is_device = mblock_type == "INPUT_OUTPUT"
        if mblock.is_device and mblock.phys_addr + size > 2 ** 32:
            raise RuntimeError(
                "Memory block %s: the memory of a device should be below 4 GiB"
                % name)

        if "CachePolicy" in mroot.attrib:
            mblock.cache_policy = mroot.attrib["CachePolicy"]

        if "KernelAccess" in mroot.attrib:
            mblock.set_kernel_access(mroot.attrib["KernelAccess"])

        print("found memblock", mblock)

    # SystemState and ErrorIdentifier in System_HM_Table and Module_HM_Table
    # are implementation-defined in ARINC 653; JetOS uses its own names
    # without the POK_SYSTEM_STATE_ / POK_ERROR_ID_ prefix, e.g.
    # SystemState="USER", ErrorIdentifier="MEMORY_VIOLATION".
    def parse_hm_system_state(self, conf, state_root):
        state = state_root.attrib["SystemState"]
        if state not in conf.system_states_all:
            raise ValueError("Unknown SystemState '%s', expected one of: %s"
                % (state, ", ".join(conf.system_states_all)))
        return state

    def parse_hm_error_id(self, conf, entry_root):
        error_id = entry_root.attrib["ErrorIdentifier"]
        if error_id not in conf.error_ids_all:
            raise ValueError("Unknown ErrorIdentifier '%s', expected one of: %s"
                % (error_id, ", ".join(conf.error_ids_all)))
        return error_id

    def parse_system_hm(self, conf, root):
        """
        Optional System_HM_Table: the level of each error in each system
        state. ErrorLevel MODULE makes the error a module level error
        (handled by Module_HM_Table); PARTITION and PROCESS leave it to the
        partition, whose HM_Table chooses between the two.
        """
        if root is None:
            return

        level_selector = conf.module_hm_table.level_selector

        for state_root in root.findall("System_State_Entry"):
            state = self.parse_hm_system_state(conf, state_root)
            levels = level_selector.setdefault(state, {})

            for x in state_root.findall("Error_ID_Level"):
                error_id = self.parse_hm_error_id(conf, x)
                level = x.attrib["ErrorLevel"]
                if level == "MODULE":
                    levels[error_id] = 0
                elif level in ("PARTITION", "PROCESS"):
                    levels[error_id] = 1
                else:
                    raise ValueError("Unknown ErrorLevel '%s' (expected MODULE, PARTITION or PROCESS)" % level)

    def parse_module_hm(self, conf, root):
        """
        Optional Module_HM_Table: recovery action for each module level
        error in each system state: IGNORE, SHUTDOWN (stop the module) or
        RESET (restart the module; partitions then report start condition
        HM_MODULE_RESTART). Unlisted errors keep the default, SHUTDOWN.
        """
        if root is None:
            return

        if "ModuleCallback" in root.attrib:
            raise ValueError("Module_HM_Table: ModuleCallback (HM callback) is not supported")

        actions = conf.module_hm_table.actions

        for state_root in root.findall("System_State_Entry"):
            state = self.parse_hm_system_state(conf, state_root)
            state_actions = actions.setdefault(state, {})

            for x in state_root.findall("Error_ID_Action"):
                error_id = self.parse_hm_error_id(conf, x)
                action = x.attrib["Action"]
                if action not in ("IGNORE", "SHUTDOWN", "RESET"):
                    raise ValueError("Unknown module Action '%s' (expected IGNORE, SHUTDOWN or RESET)" % action)
                state_actions[error_id] = action

    def parse_hm(self, table, root):
        if root is None:
            return

        table.level_selector['USER'] = {}
        table.actions['USER'] = {}

        for x in root.findall("Error"):
            # Assume "ErrorCode" to be error id
            error_id = x.attrib["ErrorCode"]

            if x.attrib["Level"] == 'PROCESS':
                table.level_selector['USER'][error_id] = 1

            table.actions['USER'][error_id] = x.attrib['Action']

            error_code = x.attrib["Code"].replace('POK_ERROR_KIND_', '')
            error_description = self.error_description_table[error_code]

            table.user_level_codes[error_id] = (error_code, error_description)
