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
# Makes the files of a hypervisor that its configuration, config.xml, gives.
# misc/make/RULES.hypervisor calls it. The steps:
#
#   1. configuration.py reads config.xml into structures, and checks it
#   2. vm_image.py finds out what is loaded of the image of each VM
#   3. device_tree.py makes the description of the hardware of each VM, only on
#      arm64
#   4. this file writes the results:
#
#        hv_config.c    the table of the VMs, from the template hv_config.c.tpl
#        imageN.bin     what is loaded into the memory of VM number N
#        dtbN.bin       its device tree
#        hv_images.S    puts these files into the image of the hypervisor
#        qemu.sh        runs the hypervisor in QEMU
#        generated.d    tells make what all this is made of
#
# A VM names the project of its image (Project) or an image (Image), in which
# {bsp} stands for the board. So one configuration can serve both boards.
#
# Modified by Kirill Brazhnikov, 2026-11-08: --bsp selects the architecture
# (x86_64-qemu or arm64-qemu); {bsp} in an image path is replaced by it. arm64:
# the images' ELF segments are loaded, each VM gets a device tree (dtbN.bin),
# COM1-COM16 are the host's PL011s and PCI 16550s, and qemu.sh runs
# qemu-system-aarch64.
#
# Modified by Kirill Brazhnikov, 2026-12-25: -h and --help show how to run it,
# also without the packages that it imports; so does a call without arguments.
# On x86_64, qemu.sh runs all CPUs in one thread of QEMU: with a thread for
# each CPU, QEMU can lose the nested paging of the VM on CPU 0.
#
# Modified by Kirill Brazhnikov, 2026-12-26: a VM names the project of its
# image, which is in the directory of the build (--build); writes generated.d;
# --projects takes several configurations and names the projects from the
# top-level directory; moved from hypervisor/hvconfig.py; its schema and its
# template are next to it; the generated files name the configuration from the
# top-level directory; written anew in simple steps with comments, for readers
# who know C better than Python, in four files; --projects names the
# configuration that has the mistake, not always the last one.
#
# Modified by Kirill Brazhnikov, 2026-12-27: the comments name the rules by
# their new name.

import os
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
Usage: python3 hypervisor/scripts/hvconfig.py [--bsp BSP] [--build DIR]
               CONFIG.xml DIR
       python3 hypervisor/scripts/hvconfig.py --projects CONFIG.xml...
       python3 hypervisor/scripts/hvconfig.py -h | --help

Checks a configuration of the hypervisor and the images of its VMs, and writes
what the build needs of them into DIR: hv_config.c, hv_images.S, the images and
qemu.sh, which runs the hypervisor.

Options:
  --bsp BSP    the board: x86_64-qemu (the default) or arm64-qemu
  --build DIR  what make has built for the board (build/BSP), with the images of
               the projects that the configuration names
  --projects   only print the projects that build the images
  -h, --help   show this help

make hv runs it. How to run it by hand, from the top-level directory, in the
build image (chpok-build), which has the packages that it needs:

    docker run --rm --user $(id -u):$(id -g) -v "$PWD:$PWD" -w "$PWD" \\
        chpok-build python3 hypervisor/scripts/hvconfig.py --projects \\
        hypervisor/examples/hv-two-vms/config.xml
'''

# This comes before the packages are loaded, which only the build image has.
if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)

try:
    import jinja2
    import configuration
    import device_tree
    import vm_image
except ImportError as error:
    sys.exit('hvconfig.py: %s (see --help)' % error)

from configuration import ARM64, LARGE_PAGE, MIB, GIB, ConfigError

# The template of hv_config.c.
TEMPLATE = 'hv_config.c.tpl'

# The files that this script consists of. If one of them changes, make makes the
# results anew.
SCRIPTS = [
    os.path.abspath(__file__),
    os.path.abspath(configuration.__file__),
    os.path.abspath(vm_image.__file__),
    os.path.abspath(device_tree.__file__),
    os.path.abspath(elf_file.__file__),
    os.path.abspath(settings.__file__),
    configuration.SCHEMA,
    os.path.join(HERE, TEMPLATE),
]

# The memory of the computer in QEMU: memory_size() adds up what is needed. The
# hypervisor is loaded above the first MiB.
HV_START = 1 * MIB
HV_SIZE = 4 * MIB               # its code and its data, without the images
RESERVE = 16 * MIB
MEMORY_STEP = 16 * MIB          # the sum is rounded up to a multiple of this
# On a PC, the fourth GiB isn't memory: it has the addresses of the devices.
MAX_MEMORY = 3 * GIB

# The first TCP port of this computer for the GDB servers of the VMs.
GDB_TCP_PORT = 8100

# The third serial port on arm64 is in this slot of the PCI bus, the next one in
# the next slot, and so on (hypervisor/bsps/arm64-qemu/src/pci.c).
FIRST_PCI_SLOT = 0x10

# hv_images.S: its start, and what it has for each file. format() puts the
# values in the place of the names in braces.
IMAGES_START = '''\
/*
 * GENERATED! DO NOT MODIFY!
 *
 * Loadable bytes of the VM images (hvconfig.py, from
 * {config}).
 */

  .section .rodata.images, "a"
'''
IMAGES_FILE = '''
  .balign 16
  .globl {name}
{name}:
  .incbin "{path}"
{name}_end:
  .balign 8
  .globl {name}_size
{name}_size:
  .quad {name}_end - {name}
'''


# What a serial port of the board is used for.
class PortUse:
    def __init__(self, text, connection):
        self.text = text                    # what for, for the reader
        # Where QEMU connects it to, as its option -serial says it.
        self.connection = connection


# Returns the memory that the computer needs, in bytes: for the VMs, and for the
# hypervisor with their images.
def memory_size(config):
    size = HV_START + HV_SIZE + RESERVE
    # The memory of the VMs starts at a multiple of this.
    size += LARGE_PAGE
    for vm in config.vms:
        size += vm.memory + len(vm.data)
        if vm.dtb is not None:
            size += len(vm.dtb)
    # Round up.
    return (size + MEMORY_STEP - 1) // MEMORY_STEP * MEMORY_STEP


# ----------------------------------------------------------------------------
# qemu.sh
# ----------------------------------------------------------------------------

# Finds out what each serial port is used for.
#
#   returns    a table: for each port that is used, such as "COM1", its use
#              (class PortUse)
def port_uses(config):
    uses = {}
    if config.console is not None:
        uses[config.console] = PortUse('the hypervisor console', 'stdio')
    gdb_servers = 0
    for vm in config.vms:
        if vm.console is not None:
            uses[vm.console] = PortUse('the console of ' + vm.name,
                                       'file:$dir/%s.log' % vm.name)
        if vm.gdb is not None:
            uses[vm.gdb] = PortUse(
                'the GDB server of ' + vm.name,
                'tcp:127.0.0.1:$((GDB_PORT + %d)),server=on,wait=off'
                % gdb_servers)
            gdb_servers += 1
    return uses


# Returns the command that runs QEMU, without its options for the serial ports.
def qemu_command(config):
    cpus = 0
    for vm in config.vms:
        cpus += vm.cpus
    memory = memory_size(config) // MIB

    if config.board.arch == ARM64:
        return ('exec ${QEMU:-qemu-system-aarch64} '
                '-machine virt,virtualization=on,gic-version=2 \\\n'
                '    -cpu cortex-a53 -smp %d -m %d -display none '
                '-nodefaults \\\n' % (cpus, memory))

    # One thread for all CPUs: in QEMU's TCG (seen in 11.1.0), an fxrstor on any
    # CPU also writes the flags of CPU 0 (cpu_clear_ignne()), without a lock. In
    # another thread, it can undo what a vmrun of CPU 0 writes there at this
    # moment: its VM then runs without nested paging and stops with a triple
    # fault.
    return ('exec ${QEMU:-qemu-system-x86_64} -machine pc '
            '-cpu qemu64,+svm,+npt \\\n'
            '    -accel "${HV_ACCEL:-tcg,thread=single}" \\\n'
            '    -smp %d -m %d -display none -vga none -nodefaults \\\n'
            % (cpus, memory))


# Returns the text of qemu.sh. Whoever runs it can connect each serial port to
# something else: with HV_COM1, HV_COM2, ... as for the option -serial of QEMU.
def qemu_script(config):
    board = config.board
    uses = port_uses(config)

    # The serial ports that QEMU gets: it gives them to the computer in the
    # order of its options, so none can be left out before the last one that is
    # used. On arm64, the first two are a part of the board.
    nb_ports = 1
    if board.arch == ARM64:
        nb_ports = 2
    for port in uses:
        nb_ports = max(nb_ports, board.ports.index(port) + 1)

    comments = ''               # a line about each port
    options = ''                # the options of QEMU for them
    for i in range(nb_ports):
        port = board.ports[i]
        use = PortUse('unused', 'null')
        if port in uses:
            use = uses[port]
        comments += '# %s: %s (default %s)\n' % (port, use.text, use.connection)
        options += '    -serial "${HV_%s:-%s}"' % (port, use.connection)
        if board.arch == ARM64 and i >= 2:
            options += (' -device pci-serial,chardev=serial%d,addr=0x%x'
                        % (i, FIRST_PCI_SLOT + i - 2))
        options += ' \\\n'

    text = ('#!/bin/sh\n'
            '#\n'
            '# GENERATED! DO NOT MODIFY!\n'
            '#\n'
            '# Runs the hypervisor of %s (%s) in QEMU\n'
            '# (hvconfig.py). Serial ports, in COM order:\n'
            % (short_name(config.path), board.name))
    text += comments
    text += ('# HV_COM1..HV_COM%d replace a port\'s QEMU -serial value;\n'
             '# GDB_PORT is the first GDB server\'s TCP port. Further\n'
             '# arguments are passed to QEMU.\n' % nb_ports)
    if board.arch != ARM64:
        text += '# HV_ACCEL replaces the QEMU -accel value.\n'
    text += ('\n'
             'dir=$(cd "$(dirname "$0")" && pwd)\n'
             'GDB_PORT=${GDB_PORT:-%d}\n'
             '\n' % GDB_TCP_PORT)
    text += qemu_command(config)
    text += options
    text += '    -kernel "$dir/hv.elf" "$@"\n'
    return text


# ----------------------------------------------------------------------------
# The files
# ----------------------------------------------------------------------------

# Returns the name of a file as it is from the top-level directory.
def short_name(path):
    return os.path.relpath(path, settings.ROOT)


# Writes a file, but only if its contents change. If not, it keeps its time, and
# make doesn't compile it again.
#
#   data    its contents, as bytes
def write_if_changed(path, data):
    if os.path.exists(path):
        # The letter b stands for binary files, as in fopen() of C.
        with open(path, 'rb') as file:
            if file.read() == data:
                return
    with open(path, 'wb') as file:
        file.write(data)


# Returns the text of hv_config.c.
def table_of_vms(config):
    # The package Jinja fills in the template. Such an environment knows where
    # the templates are, and how to read them.
    environment = jinja2.Environment(loader=jinja2.FileSystemLoader(HERE),
                                     keep_trailing_newline=True)
    template = environment.get_template(TEMPLATE)
    # The template uses these names.
    return template.render(config=config, source=short_name(config.path))


# Writes all files.
#
#   config       the configuration, for which all is known now
#   directory    where they go
def write_files(config, directory):
    os.makedirs(directory, exist_ok=True)

    images = IMAGES_START.format(config=short_name(config.path))
    for vm in config.vms:
        path = os.path.join(directory, 'image%d.bin' % vm.index)
        write_if_changed(path, vm.data)
        images += IMAGES_FILE.format(name='hv_image_%d' % vm.index, path=path)
        if vm.dtb is not None:
            path = os.path.join(directory, 'dtb%d.bin' % vm.index)
            write_if_changed(path, vm.dtb)
            images += IMAGES_FILE.format(name='hv_dtb_%d' % vm.index, path=path)
    # encode() makes bytes of a text.
    write_if_changed(os.path.join(directory, 'hv_images.S'), images.encode())
    write_if_changed(os.path.join(directory, 'hv_config.c'),
                     table_of_vms(config).encode())

    script = os.path.join(directory, 'qemu.sh')
    write_if_changed(script, qemu_script(config).encode())
    # rwxr-xr-x: everybody may run it.
    os.chmod(script, 0o755)

    # The rule for make. The files above change only if their contents do, so
    # one more file, generated, has the time of the last run (RULES.hypervisor).
    names = [config.path] + SCRIPTS
    for vm in config.vms:
        names.append(vm.image)
    target = os.path.join(directory, 'generated')
    rule = target + ': ' + ' '.join(names) + '\n'
    # A rule without a command for each name: make then goes on if one of these
    # files doesn't exist any more.
    for name in names:
        rule += name + ':\n'
    write_if_changed(target + '.d', rule.encode())


# ----------------------------------------------------------------------------
# The main program
# ----------------------------------------------------------------------------

# Makes the files of a configuration.
#
#   path         the name of config.xml
#   bsp          the name of the board
#   build        the directory of what make has built for the board
#   directory    where the files go
def make_files(path, bsp, build, directory):
    config = configuration.read_configuration(path, bsp, build)
    configuration.check_names(config)
    configuration.check_ports(config)
    configuration.check_cpus(config)
    for vm in config.vms:
        configuration.check_memory(vm)
        vm_image.load_image(vm, config.board)
        if config.board.arch == ARM64:
            vm.dtb = device_tree.tree_of(vm)
    if memory_size(config) > MAX_MEMORY:
        raise ConfigError('the VMs need more than 3 GiB of RAM')
    write_files(config, directory)


# Returns the projects that build the images of a configuration, with their
# names from the top-level directory.
#
#   path    the name of config.xml
def projects_of(path):
    projects = []
    # The projects are the same for each board.
    for vm in configuration.read_configuration(path, 'x86_64-qemu', '').vms:
        if vm.project is not None:
            projects.append(short_name(vm.project))
    return projects


# Runs the script, as HELP says.
#
#   arguments    the words after the name of the script
#   returns      the exit status: 0 if all is well, 1 after a mistake in the
#                configuration, 2 if the arguments are wrong
def main(arguments):
    # The options with a value.
    bsp = 'x86_64-qemu'
    build = ''
    while len(arguments) >= 2 and arguments[0] in ('--bsp', '--build'):
        if arguments[0] == '--bsp':
            bsp = arguments[1]
        else:
            build = arguments[1]
        arguments = arguments[2:]

    # The names of the configurations. path is the one that is read now, for the
    # message below.
    only_projects = len(arguments) >= 2 and arguments[0] == '--projects'
    if only_projects:
        paths = arguments[1:]
    elif len(arguments) == 2 and not arguments[0].startswith('-'):
        paths = arguments[:1]
    else:
        sys.stderr.write(HELP)
        return 2

    projects = set()
    for path in paths:
        try:
            if only_projects:
                projects.update(projects_of(path))
            else:
                make_files(path, bsp, build, arguments[1])
        except (ConfigError, OSError, jinja2.TemplateError) as error:
            sys.stderr.write('hvconfig.py: %s: %s\n' % (path, error))
            return 1
    if only_projects:
        print(' '.join(sorted(projects)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
