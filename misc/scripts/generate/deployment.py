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
# Modified by Kirill Brazhnikov, 2026-12-26: ported from misc/SConscript_base
# and misc/SConscript_partition, whose Python code made these files in SCons;
# moved from misc/deployment.py; the help shows the arguments of each command
# with it; the scripts are in directories by their purpose, and leave no
# compiled scripts (__pycache__) there; written anew in simple steps with
# comments, for readers who know C better than Python. The option --arch, which
# made no difference, is removed.
#
# Modified by Kirill Brazhnikov, 2026-12-27: the comments name the rules by
# their new names. The command archive also gets the configuration: the image of
# each partition has to fit into its memory. Each config.xml is checked with the
# schema config.xsd: a name with a typing mistake was ignored. The limit of
# 40 MiB for the image of a partition is removed: elfcheck.py checks the memory
# of the kernel, which has all images.
#
# Modified by Kirill Brazhnikov, 2026-12-30: the command partition also writes
# the file entry: a POSIX partition starts at another function.
#
# Modified by Kirill Brazhnikov, 2027-01-01: A partition gets the hosts of the
# project.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
#
# Makes the files of a project that its configuration, config.xml, gives.
# misc/make/RULES.project and RULES.partition call it with one of these
# commands:
#
#   kernel       make_kernel()          deployment.c of the kernel
#   partition    make_partition()       deployment.c of a partition, and the
#                                       option of the linker with its entry
#   gdb          make_gdb_commands()    GDB_commands
#   archive      make_archive()         partitions.bin and sizes.c
#
# The first three work in the same steps:
#
#   1. read_config() reads the text of config.xml and checks its form with the
#      schema config.xsd
#   2. config_reader.py makes the structures of config_data.py from it
#   3. template.py fills in a template with them
#   4. write_files() writes the result

import os
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from common import settings

HELP = '''\
Usage: python3 misc/scripts/generate/deployment.py COMMAND
       python3 misc/scripts/generate/deployment.py -h | --help

Makes the files of a project that its configuration gives. The rules of the
build (misc/make/RULES.project) call it; it needs the packages of the build
image. The commands:

  kernel CONFIG OUTPUT DIR...
             deployment.c of the kernel, from the config.xml of the project; DIR
             are the directories of the partitions, which have to be those of
             config.xml, in the same order
  partition [--system] CONFIG OUTPUT [PROJECT]
             deployment.c of a partition, from its own config.xml, and next to
             it the file entry: the option of the linker with the function at
             which the partition starts; --system: it is a system partition,
             which config.xml must also say; PROJECT is the config.xml of the
             project, for the hosts (without it, there are none)
  gdb CONFIG OUTPUT PART.elf...
             GDB_commands: how GDB finds the partitions (see "Debugging" in
             README.md); PART.elf are the images of the partitions, in the order
             of config.xml
  archive CONFIG SIZES.c ARCHIVE IMAGE...
             one file with the images of all partitions, in the order of
             config.xml, and sizes.c with the size of each; an image has to fit
             into the memory that its partition has in config.xml

Each also writes OUTPUT.d (SIZES.c.d), with the files that OUTPUT is made of,
for make.

How to build, from the top-level directory (make help shows the rest):

    make mutex
'''

# This comes before the packages are loaded, which only the build image has.
if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)

import jinja2
from lxml import etree

from common import elf_file
from generate import config_data
from generate import config_reader
from generate import template
from generate.config_data import ConfigError

# The schema: which elements and attributes a config.xml can have.
SCHEMA = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'config.xsd')

# The files that this script consists of. If one of them changes, make makes the
# results anew.
SCRIPTS = [
    os.path.abspath(__file__),
    os.path.abspath(config_reader.__file__),
    os.path.abspath(config_data.__file__),
    os.path.abspath(template.__file__),
    os.path.abspath(settings.__file__),
    os.path.abspath(elf_file.__file__),
    SCHEMA,
]

# The functions at which a partition starts, by its environment: in jetos/libs,
# libcore/main.c and libc/pthread/pthread_main.c.
ARINC653_ENTRY = 'pok_partition_start'
POSIX_ENTRY = '__libc_posix_start'

# The outermost element of the config.xml of a project, and of a partition.
PROJECT = 'chpok-configuration'
PARTITION = 'Partition'

# The element <xi:include href="P1/config.xml"/>, which stands for the contents
# of another file. lxml writes the namespace "xi" with its full name.
INCLUDE = '{http://www.w3.org/2001/XInclude}include'


# Reads one file and checks its form with the schema.
#
#   name         the name of the file
#   outermost    the name that its outermost element has to have. The schema
#                doesn't check it, because it is for both kinds of files
#   returns      its elements, as lxml has them
def read_file(name, outermost):
    try:
        tree = etree.parse(name)
    except etree.XMLSyntaxError as error:
        raise ConfigError('this isn\'t XML:\n%s:%d: %s'
                          % (name, error.lineno, error.msg))
    if tree.getroot().tag != outermost:
        raise ConfigError('the outermost element of %s is <%s>, not <%s>'
                          % (name, tree.getroot().tag, outermost))

    schema = etree.XMLSchema(etree.parse(SCHEMA))
    if not schema.validate(tree):
        text = 'misc/scripts/generate/config.xsd doesn\'t allow this:'
        for mistake in schema.error_log:
            text = text + '\n%s:%d: %s' % (name, mistake.line, mistake.message)
        raise ConfigError(text)
    return tree


# Reads a config.xml with the files that it includes. Each file is checked by
# itself, so that a message has the name of the file with the mistake, and the
# number of the line there.
#
#   config       the name of the file
#   outermost    the name of its outermost element: PROJECT or PARTITION
#   returns      this element, and the names of all files: first config, then
#                those that it includes
def read_config(config, outermost):
    tree = read_file(config, outermost)
    files = [config]
    # The config.xml of a partition has no <Partitions>, so it includes nothing.
    for element in tree.iterfind('Partitions/*'):
        if element.tag != INCLUDE or element.get('href') is None:
            raise ConfigError('<Partitions> can only have elements such as '
                              '<xi:include href="P1/config.xml"/>:\n%s:%d: <%s>'
                              % (config, element.sourceline, element.tag))
        # The name is relative to the directory of config.xml.
        name = os.path.join(os.path.dirname(config), element.get('href'))
        read_file(name, PARTITION)
        files.append(name)
    # Put the contents of these files in the place of the elements.
    tree.xinclude()
    return tree.getroot(), files


# Checks that config.xml has the partitions that the Makefile names, in the same
# order: the kernel starts the first image as the first partition of config.xml,
# and so on.
#
#   files          the names of the files that read_config() has read
#   directories    the directories of the partitions, from the Makefile
def check_partitions(files, directories):
    included = []
    # files[1:] is the list without its first element, config.xml itself.
    for file in files[1:]:
        # The directory of the file, seen from the one of config.xml.
        included.append(os.path.relpath(os.path.dirname(file),
                                        os.path.dirname(files[0])))
    if included != directories:
        raise ConfigError('the partitions are %s, but PARTITIONS in the '
                          'Makefile has %s (also the order has to be the same)'
                          % (' '.join(included), ' '.join(directories)))


# Writes a file, and another one (.d) that tells make what it depends on.
#
#   output    the name of the file
#   text      its contents
#   files     the names of the configuration files that it is made of
def write_files(output, text, files):
    with open(output, 'w', encoding='utf-8') as file:
        file.write(text)

    names = files + sorted(template.files_read) + SCRIPTS
    with open(output + '.d', 'w', encoding='utf-8') as file:
        # The rule "output: name name ..."
        file.write(output + ': ' + ' '.join(names) + '\n')
        # A rule without a command for each name: make then goes on if one of
        # these files doesn't exist any more.
        for name in names:
            file.write(name + ':\n')


# The command "kernel": makes the deployment.c of the kernel.
def make_kernel(config, output, directories):
    root, files = read_config(config, PROJECT)
    check_partitions(files, directories)
    conf = config_reader.read_project(root)
    text = template.render('deployment_kernel', {'conf': conf})
    write_files(output, template.C_TITLE + text, files)


# The command "partition": makes the deployment.c of a partition, and the file
# entry in the same directory, which the linker reads as an option.
#
#   system     whether the Makefile says that it is a system partition
#   project    the config.xml of the project, or None
def make_partition(config, output, system, project):
    root, files = read_config(config, PARTITION)
    partition = config_reader.read_single_partition(root)
    if partition.is_system and not system:
        raise ConfigError('a system partition (System="true"), which '
                          'SYSTEM_PARTITIONS in the Makefile doesn\'t name')
    if system and not partition.is_system:
        raise ConfigError('SYSTEM_PARTITIONS in the Makefile names a partition '
                          'that isn\'t one (System="true")')
    # The hosts are in the config.xml of the project, as all partitions have the
    # same ones. The other partitions aren't read.
    conf = config_data.Configuration()
    if project is not None:
        config_reader.read_hosts(conf, read_file(project, PROJECT).getroot())
        files.append(project)
    text = template.render('deployment_user', {
        'part': partition,
        'hosts': conf.hosts,
        'own_host': conf.find_host_of(partition)})
    write_files(output, text, files)

    entry = ARINC653_ENTRY
    if partition.is_posix:
        entry = POSIX_ENTRY
    name = os.path.join(os.path.dirname(output), 'entry')
    with open(name, 'w', encoding='utf-8') as file:
        file.write('-e ' + entry + '\n')


# The command "gdb": makes the commands of GDB for a project.
#
#   images    the images of the partitions, in the order of config.xml
def make_gdb_commands(config, output, images):
    root, files = read_config(config, PROJECT)
    conf = config_reader.read_project(root)
    if len(images) != len(conf.partitions):
        raise ConfigError('%d partitions, but %d images'
                          % (len(conf.partitions), len(images)))

    # The directory of each image, with a / at its end.
    directories = []
    for image in images:
        directories.append(os.path.dirname(image) + '/')

    text = template.render('GDB_commands', {
        'conf': conf,
        'partition_build_dirs': directories,
        # The top-level directory: its name in the debug information, and its
        # real name.
        'mapped_root': settings.MAPPED_ROOT,
        'root': settings.ROOT})
    write_files(output, template.GDB_TITLE + text, files)


# Returns how many bytes the memory of a partition needs for its image. The
# kernel would only notice when it loads the partition that they are too few
# (jet_loader_elf_load()).
#
#   image     the name of the image
#   length    the size of this file
def needed_memory(image, length):
    elf = elf_file.read_elf_file(image)
    # The memory of a partition begins at a multiple of 1 GiB
    # (POK_PARTITION_MEMORY_BASE), and the code is at its beginning. The
    # operator // of Python is the division of integers, / in C.
    unit = config_data.MAX_PARTITION_MEMORY
    needed = elf.loaded_end - elf.entry // unit * unit
    # The kernel also refuses a file that is larger than the memory. With
    # COVERAGE=1, the file has much that isn't loaded.
    if length > needed:
        needed = length
    return needed


# The command "archive": puts the images of all partitions into one file, one
# after the other, and makes a C file with their sizes.
#
#   config     the name of the configuration
#   sizes      the name of the C file
#   archive    the name of the file with all images
#   images     the images of the partitions, in the order of config.xml
def make_archive(config, sizes, archive, images):
    root, files = read_config(config, PROJECT)
    conf = config_reader.read_project(root)
    if len(images) != len(conf.partitions):
        raise ConfigError('%d partitions, but %d images'
                          % (len(conf.partitions), len(images)))

    lengths = []
    for i in range(len(images)):
        length = os.path.getsize(images[i])
        needed = needed_memory(images[i], length)
        space = conf.spaces[i]
        if needed > space.size:
            raise ConfigError('partition %s: its image needs %d bytes of '
                              'memory, but the Bytes of <Memory> are %d'
                              % (space.part.name, needed, space.size))
        lengths.append(str(length))

    # The letter b stands for binary files, as in fopen() of C.
    with open(archive, 'wb') as output:
        for image in images:
            with open(image, 'rb') as file:
                output.write(file.read())

    text = '#include <types.h>\n'
    text = text + 'size_t pok_elf_sizes[] = {\n'
    text = text + ',\n'.join(lengths) + '\n'
    text = text + '};\n'
    write_files(sizes, text, files)


# Runs a command.
#
#   arguments    the words after the name of the script
#   returns      the exit status: 0 if all is well, 1 after a mistake in the
#                configuration, 2 if the command is wrong
def main(arguments):
    command = arguments[0]
    names = arguments[1:]

    # The only option: "partition --system ...".
    system = False
    if command == 'partition' and '--system' in names:
        system = True
        names.remove('--system')

    try:
        if command == 'kernel' and len(names) >= 3:
            make_kernel(names[0], names[1], names[2:])
        elif command == 'partition' and len(names) == 2:
            make_partition(names[0], names[1], system, None)
        elif command == 'partition' and len(names) == 3:
            make_partition(names[0], names[1], system, names[2])
        elif command == 'gdb' and len(names) >= 3:
            make_gdb_commands(names[0], names[1], names[2:])
        elif command == 'archive' and len(names) >= 4:
            make_archive(names[0], names[1], names[2], names[3:])
        else:
            sys.stderr.write(HELP)
            return 2
    except (ConfigError, OSError, etree.LxmlError, jinja2.TemplateError,
            elf_file.ImageError) as error:
        # A mistake in config.xml, a file that can't be read or written, text
        # that isn't XML, a mistake in a template, or an image that isn't one.
        sys.stderr.write('deployment: %s: %s\n' % (names[0], error))
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
