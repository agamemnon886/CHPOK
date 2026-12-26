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
# Reads a configuration of the hypervisor, config.xml, into structures, and
# checks it. The schema config.xsd says what a configuration consists of. This
# file checks what a schema can't: whether two VMs have the same name, whether
# the board has the serial ports and enough CPUs, and how much memory a VM has.
#
# Each mistake raises ConfigError with a text for the user.
#
# Modified by Kirill Brazhnikov, 2026-12-26: this was in hvconfig.py; written
# anew in simple steps with comments, for readers who know C better than Python.

import os
import re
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
from common import elf_file
from common import settings

HELP = '''\
Usage: hypervisor/scripts/hvconfig.py uses this file; it isn't run by itself.

It reads a configuration of the hypervisor (config.xml) and checks it.

How to build the hypervisor of an example, from the top-level directory:

    make hv
'''

# If somebody starts this file, it only shows its help. This comes before lxml
# is loaded, which only the build image has.
if __name__ == '__main__':
    command_line.show_help(HELP)

from lxml import etree

# The schema of config.xml.
SCHEMA = os.path.join(HERE, 'config.xsd')

KIB = 1024
MIB = 1024 * KIB
GIB = 1024 * MIB

# The most VMs (HV_MAX_VMS in hypervisor/include/hv/config.h).
MAX_VMS = 8
# The memory of a VM consists of large pages, and it isn't larger than this.
LARGE_PAGE = 2 * MIB
MAX_VM_MEMORY = 1 * GIB

# A size, such as "64MiB": the number, and the first letter of the unit. Without
# a unit, it is a number of bytes.
SIZE = re.compile(r'([0-9]+) *([KMG]?)')
UNITS = {'': 1, 'K': KIB, 'M': MIB, 'G': GIB}


# A mistake in the configuration or in an image. "raise ConfigError(text)"
# leaves all functions up to main() of hvconfig.py, which shows the text.
class ConfigError(Exception):
    pass


# ----------------------------------------------------------------------------
# The boards
# ----------------------------------------------------------------------------

# The two architectures.
X86_64 = 'x86_64'
ARM64 = 'arm64'


# A board for which the hypervisor can be built.
class Board:
    # nb_ports is the number of its serial ports.
    def __init__(self, name, arch, machine, nb_ports, max_cpus):
        self.name = name                # the name of its BSP
        self.arch = arch                # X86_64 or ARM64
        self.machine = machine          # the processor, as an ELF file names it
        # The most CPUs of all VMs together: each has a CPU of the board for
        # itself (HV_MAX_CPUS in arch/config.h).
        self.max_cpus = max_cpus
        # The names of its serial ports: "COM1", "COM2", ...
        self.ports = []
        for i in range(1, nb_ports + 1):
            self.ports.append('COM%d' % i)


BOARDS = {
    # COM1 to COM4 are the serial ports of a PC.
    'x86_64-qemu': Board('x86_64-qemu', X86_64, elf_file.EM_X86_64, 4, 16),
    # COM1 and COM2 are the two PL011 of the board, the others 16550 on the PCI
    # bus. Its interrupt controller, the GICv2, has at most 8 CPUs.
    'arm64-qemu': Board('arm64-qemu', ARM64, elf_file.EM_AARCH64, 16, 8),
}


# ----------------------------------------------------------------------------
# The configuration
# ----------------------------------------------------------------------------

# A virtual machine. The template hv_config.c.tpl uses the names of its members.
class VM:
    def __init__(self, index, name):
        self.index = index          # its number: 0 for the first one
        self.name = name
        # The directory of the project that builds its image, or None if
        # config.xml names the image itself.
        self.project = None
        self.image = ''             # the file with its image
        self.memory = 0             # the size of its memory, in bytes
        self.cpus = 1               # the number of its CPUs
        # The serial ports of the board that its console and its GDB server use,
        # such as "COM2". None: it has no console, or no GDB server.
        self.console = None
        self.gdb = None

        # vm_image.py fills in what is loaded into its memory: the bytes, the
        # address of the first one, the end of the zeros behind them, and the
        # address where the VM starts to run.
        self.data = b''
        self.load_addr = 0
        self.bss_end = 0
        self.entry = 0
        # Only on arm64: its device tree (device_tree.py).
        self.dtb = None


# A configuration.
class Configuration:
    def __init__(self, path, board):
        self.path = path            # the full name of config.xml
        self.board = board          # the board that it is built for
        # The serial port with the messages of the hypervisor itself, or None.
        self.console = None
        self.vms = []


# Returns the size that a text stands for, in bytes: 67108864 for "64MiB". The
# schema has already checked the form of the text.
def size_of(text):
    found = SIZE.match(text)
    return int(found.group(1)) * UNITS[found.group(2)]


# Returns the serial port that an element names, or None if there is no such
# element.
#
#   element    such as <Console Port="COM1"/>
def port_of(element):
    if element is None:
        return None
    return element.get('Port').upper()


# Reads a VM.
#
#   index      its number
#   element    the element <VM ...> in config.xml
#   config     the configuration (class Configuration)
#   build      the directory of what make has built for the board
#   returns    the VM (class VM)
def read_vm(index, element, config, build):
    vm = VM(index, element.get('Name'))
    vm.memory = size_of(element.get('Memory'))
    # get() returns its second argument if there is no such attribute.
    vm.cpus = int(element.get('CPUs', '1'))
    vm.console = port_of(element.find('Console'))
    vm.gdb = port_of(element.find('Gdb'))

    # Both names are relative to the directory of config.xml.
    directory = os.path.dirname(config.path)
    project = element.get('Project')
    image = element.get('Image')
    if project is not None and image is None:
        # normpath() makes "/a/x" of "/a/b/../x".
        vm.project = os.path.normpath(os.path.join(directory, project))
        # make builds each project in a directory with the same name.
        vm.image = os.path.join(
            build, os.path.relpath(vm.project, settings.ROOT), 'pok.elf')
    elif image is not None and project is None:
        # One configuration can serve both boards: {bsp} stands for the name.
        image = image.replace('{bsp}', config.board.name)
        vm.image = os.path.normpath(os.path.join(directory, image))
    else:
        raise ConfigError('VM %s has either a Project or an Image' % vm.name)
    return vm


# Reads a configuration.
#
#   path       the name of the file
#   bsp        the name of the board
#   build      the directory of what make has built for the board
#   returns    the configuration (class Configuration)
def read_configuration(path, bsp, build):
    if bsp not in BOARDS:
        raise ConfigError('unknown BSP %s (x86_64-qemu or arm64-qemu)' % bsp)
    config = Configuration(os.path.abspath(path), BOARDS[bsp])

    try:
        schema = etree.XMLSchema(etree.parse(SCHEMA))
        tree = etree.parse(config.path)
    except (OSError, etree.XMLSyntaxError) as error:
        raise ConfigError(str(error))
    if not schema.validate(tree):
        messages = []
        for error in schema.error_log:
            messages.append(str(error))
        raise ConfigError('\n'.join(messages))

    root = tree.getroot()
    config.console = port_of(root.find('Console'))
    for element in root.findall('VM'):
        config.vms.append(read_vm(len(config.vms), element, config, build))
    return config


# ----------------------------------------------------------------------------
# The checks
# ----------------------------------------------------------------------------

# Checks that the names of the VMs are different. "vm1" and "VM1" are the same
# name.
def check_names(config):
    if len(config.vms) > MAX_VMS:
        raise ConfigError('at most %d VMs' % MAX_VMS)
    names = set()
    for vm in config.vms:
        name = vm.name.lower()
        if name in names:
            raise ConfigError('VM name %s is used twice' % vm.name)
        names.add(name)


# Checks that the board has the serial ports, and that each one has only one
# use.
def check_ports(config):
    # Everything that can use a port: the port or None, and what it is for.
    uses = [(config.console, 'the hypervisor console')]
    for vm in config.vms:
        uses.append((vm.console, 'the console of VM ' + vm.name))
        uses.append((vm.gdb, 'the GDB port of VM ' + vm.name))

    board = config.board
    use_of = {}                 # a table: what each port is used for
    for port, use in uses:
        if port is None:
            continue
        if port not in board.ports:
            raise ConfigError('%s (%s): %s has %s to %s'
                              % (port, use, board.name, board.ports[0],
                                 board.ports[-1]))
        if port in use_of:
            raise ConfigError('%s is used by %s and by %s'
                              % (port, use_of[port], use))
        use_of[port] = use


# Checks that the board has enough CPUs.
def check_cpus(config):
    cpus = 0
    for vm in config.vms:
        cpus += vm.cpus
    if cpus > config.board.max_cpus:
        raise ConfigError('the VMs have %d CPUs, at most %d are supported'
                          % (cpus, config.board.max_cpus))


# Checks the size of the memory of a VM.
def check_memory(vm):
    if vm.memory == 0 or vm.memory % LARGE_PAGE != 0:
        raise ConfigError('VM %s: Memory must be a multiple of 2 MiB' % vm.name)
    if vm.memory > MAX_VM_MEMORY:
        raise ConfigError('VM %s: Memory is at most 1 GiB' % vm.name)
