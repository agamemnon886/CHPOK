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
# Makes the device tree of a VM on arm64: the description of its hardware. The
# hypervisor puts it at the start of the memory of the VM, where JetOS finds it.
# It describes the devices of the board "virt" of QEMU that a VM sees
# ("What a VM sees" in README.md). As a text, that of a VM with 64 MiB is:
#
#   / {
#       #address-cells = <2>;
#       #size-cells = <2>;
#       compatible = "linux,dummy-virt";
#       model = "JetOS hypervisor VM";
#       interrupt-parent = <1>;
#       chosen {
#           stdout-path = "/pl011@9000000";
#       };
#       memory@40000000 {
#           device_type = "memory";
#           reg = <0x0 0x40000000 0x0 0x4000000>;
#       };
#       ...
#   };
#
# "memory@40000000" is a node, and "reg" is one of its properties. JetOS gets
# the tree in the binary form (the Devicetree Specification calls it a flattened
# devicetree), in which all numbers are big-endian. It has these parts:
#
#   the header         10 numbers: the places and the sizes of the other parts
#   reserved memory    a list that is empty here
#   the structure      the nodes with their properties, one after the other
#   the names          the names of the properties: each is there only once, and
#                      the structure has its place in this part
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in hvconfig.py; written
# anew in simple steps with comments, for readers who know C better than Python.

import os
import struct
import sys

# The directories misc/scripts and hypervisor/scripts: the lines "import ..."
# below look there for the other scripts, as #include does with the option -I of
# a C compiler.
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[0] = os.path.join(HERE, '..', '..', 'misc', 'scripts')
sys.path.insert(1, HERE)
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

HELP = '''\
Usage: hypervisor/scripts/hvconfig.py uses this file; it isn't run by itself.

It makes the device tree of a VM on arm64, the description of its hardware.

How to build the hypervisor of an example, from the top-level directory:

    make BSP=arm64-qemu hv
'''

# If somebody starts this file, it only shows its help. This comes before
# vm_image.py is loaded, which needs a package of the build image.
if __name__ == '__main__':
    command_line.show_help(HELP)

from configuration import ConfigError
from vm_image import ARM64_DTB_SPACE, ARM64_MEMORY

# ----------------------------------------------------------------------------
# The format
# ----------------------------------------------------------------------------

# The header: 10 numbers of 32 bits. They are described in complete().
HEADER = struct.Struct('>10I')
MAGIC = 0xd00dfeed              # its first number
VERSION = 17                    # the version of the format, and the oldest one
COMPATIBLE_VERSION = 16         # that a program has to know to read it

# The end of the list of reserved memory: an address and a size that are both 0.
NO_RESERVED_MEMORY = bytes(16)

# The number in front of each part of the structure.
BEGIN_NODE = 1
END_NODE = 2
PROPERTY = 3
END = 9


# Returns a number as it is in the tree: 4 bytes, the highest one first.
def number_bytes(number):
    return number.to_bytes(4, 'big')


# A device tree that is being made.
class DeviceTree:
    def __init__(self):
        # The structure and the names: arrays of bytes that can grow.
        self.structure = bytearray()
        self.names = bytearray()
        self.places = {}        # a table: where a name starts in self.names

    # Adds some bytes to the structure, and zeros up to a multiple of 4.
    def add(self, data):
        self.structure.extend(data)
        while len(self.structure) % 4 != 0:
            self.structure.append(0)

    # Begins a node. Its properties and the nodes in it come next, and then
    # end().
    def begin(self, name):
        self.add(number_bytes(BEGIN_NODE))
        # encode() makes bytes of a text. It ends with a zero byte, as in C.
        self.add(name.encode() + b'\0')

    # Ends a node.
    def end(self):
        self.add(number_bytes(END_NODE))

    # Adds a property to the node.
    #
    #   name     its name, such as "reg"
    #   value    its value as bytes
    def add_property(self, name, value):
        if name not in self.places:
            self.places[name] = len(self.names)
            self.names.extend(name.encode() + b'\0')
        self.add(number_bytes(PROPERTY))
        self.add(number_bytes(len(value)))
        self.add(number_bytes(self.places[name]))
        self.add(value)

    # Adds a property whose value is a list of numbers.
    def numbers(self, name, numbers):
        value = bytearray()
        for number in numbers:
            value.extend(number_bytes(number))
        self.add_property(name, value)

    # Adds a property whose value is a list of texts, often only one.
    def texts(self, name, texts):
        value = bytearray()
        for text in texts:
            value.extend(text.encode() + b'\0')
        self.add_property(name, value)

    # Adds a property without a value: that it is there says it all.
    def mark(self, name):
        self.add_property(name, b'')

    # Returns the complete tree as bytes, after the last node has ended.
    def complete(self):
        self.add(number_bytes(END))
        # Where the parts are: one behind the other.
        reserved = HEADER.size
        structure = reserved + len(NO_RESERVED_MEMORY)
        names = structure + len(self.structure)
        size = names + len(self.names)
        header = HEADER.pack(MAGIC, size, structure, names, reserved, VERSION,
                             COMPATIBLE_VERSION,
                             0,         # the CPU that starts
                             len(self.names), len(self.structure))
        return bytes(header + NO_RESERVED_MEMORY + self.structure + self.names)


# ----------------------------------------------------------------------------
# The tree of a VM
# ----------------------------------------------------------------------------

# The addresses of the devices.
GIC_DISTRIBUTOR = 0x08000000    # the interrupt controller: its two parts
GIC_CPU_INTERFACE = 0x08010000
CONSOLE = 0x09000000            # the serial port of the console (a PL011)
CLOCK = 0x09010000              # the clock (a PL031)
GDB_PORT = 0x09040000           # the serial port of the GDB server
# The sizes of their registers.
DEVICE_SIZE = 0x1000
GIC_CPU_SIZE = 0x2000

# A number that stands for the interrupt controller: other nodes name it so.
GIC = 1

# How a node names an interrupt of a CPU: with three numbers, of which the first
# one is 1 and the second one says which interrupt. This is the third one: it
# goes to CPU 0 (0x100), and the signal stays high until it is handled (4).
LEVEL_HIGH = 0x104

# The interrupts of the four timers of a CPU: the secure one, the non-secure
# one, the virtual one, which JetOS uses, and that of the hypervisor.
TIMERS = [13, 14, 11, 10]


# Returns the value of the property "reg" for some memory: its address and its
# size, each as two numbers of 32 bits, first the upper half.
def memory_range(address, size):
    return [address >> 32, address & 0xffffffff, size >> 32, size & 0xffffffff]


# Returns the device tree of a VM, as bytes.
#
#   vm    the VM (class VM in configuration.py)
def tree_of(vm):
    tree = DeviceTree()
    # The outermost node has no name.
    tree.begin('')
    # In the nodes below, an address and a size have two numbers each.
    tree.numbers('#address-cells', [2])
    tree.numbers('#size-cells', [2])
    tree.texts('compatible', ['linux,dummy-virt'])
    tree.texts('model', ['JetOS hypervisor VM'])
    tree.numbers('interrupt-parent', [GIC])

    tree.begin('chosen')
    tree.texts('stdout-path', ['/pl011@%x' % CONSOLE])
    tree.end()

    tree.begin('memory@%x' % ARM64_MEMORY)
    tree.texts('device_type', ['memory'])
    tree.numbers('reg', memory_range(ARM64_MEMORY, vm.memory))
    tree.end()

    # One CPU, whatever the configuration says: JetOS uses only one.
    tree.begin('cpus')
    tree.numbers('#address-cells', [1])
    tree.numbers('#size-cells', [0])
    tree.begin('cpu@0')
    tree.texts('device_type', ['cpu'])
    tree.texts('compatible', ['arm,cortex-a53'])
    tree.numbers('reg', [0])
    tree.texts('enable-method', ['psci'])
    tree.end()
    tree.end()

    # PSCI: the calls with which a system starts CPUs and resets the board. A
    # VM makes them with the instruction HVC, which leads to the hypervisor.
    tree.begin('psci')
    tree.texts('compatible', ['arm,psci-1.0', 'arm,psci-0.2'])
    tree.texts('method', ['hvc'])
    tree.end()

    tree.begin('intc@%x' % GIC_DISTRIBUTOR)
    tree.texts('compatible', ['arm,cortex-a15-gic'])
    tree.numbers('#interrupt-cells', [3])
    tree.mark('interrupt-controller')
    tree.numbers('reg', memory_range(GIC_DISTRIBUTOR, DEVICE_SIZE)
                 + memory_range(GIC_CPU_INTERFACE, GIC_CPU_SIZE))
    tree.numbers('phandle', [GIC])
    tree.end()

    tree.begin('timer')
    tree.texts('compatible', ['arm,armv8-timer'])
    interrupts = []
    for timer in TIMERS:
        interrupts.extend([1, timer, LEVEL_HIGH])
    tree.numbers('interrupts', interrupts)
    tree.mark('always-on')
    tree.end()

    # The second serial port is only there if the VM has a GDB server.
    serial_ports = [CONSOLE]
    if vm.gdb is not None:
        serial_ports.append(GDB_PORT)
    for address in serial_ports:
        tree.begin('pl011@%x' % address)
        tree.texts('compatible', ['arm,pl011', 'arm,primecell'])
        tree.numbers('reg', memory_range(address, DEVICE_SIZE))
        tree.end()

    tree.begin('pl031@%x' % CLOCK)
    tree.texts('compatible', ['arm,pl031', 'arm,primecell'])
    tree.numbers('reg', memory_range(CLOCK, DEVICE_SIZE))
    tree.end()

    tree.end()
    data = tree.complete()
    if len(data) > ARM64_DTB_SPACE:
        raise ConfigError('VM %s: the device tree is too large' % vm.name)
    return data
