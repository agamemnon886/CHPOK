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
# Modified by Kirill Brazhnikov, 2026-12-26: ported from misc/SConscript_base
# and misc/SConscript_partition, whose Python code made these files in SCons;
# moved from misc/deployment.py; the help shows the arguments of each command
# with it; the scripts are in directories by their purpose, and leave no
# compiled scripts (__pycache__) there.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
#
# Makes the files of a project that its configuration (config.xml) and the
# images of its partitions give. misc/make/project.mk calls it.

import os
import shutil
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

HELP = '''\
Usage: python3 misc/scripts/generate/deployment.py COMMAND
       python3 misc/scripts/generate/deployment.py -h | --help

Makes the files of a project that its configuration gives. The Makefiles of the
build (misc/make/project.mk) call it; it needs the packages of the build image.
The commands:

  kernel --arch=ARCH CONFIG OUTPUT DIR...
             deployment.c of the kernel, from the config.xml of the project; DIR
             are the directories of the partitions, which have to be those of
             config.xml, in the same order
  partition --arch=ARCH [--system] CONFIG OUTPUT
             deployment.c of a partition, from its own config.xml; --system: it
             is a system partition, which config.xml must also say
  gdb --arch=ARCH CONFIG OUTPUT PART.elf...
             GDB_commands: how GDB finds the partitions (see "Debugging" in
             README.md); PART.elf are the images of the partitions, in the order
             of config.xml
  archive SIZES.c ARCHIVE IMAGE...
             one file with the images of all partitions, and sizes.c with the
             size of each

ARCH is x86_64 or arm64. The first three also write OUTPUT.d, with the files
that OUTPUT is made of, for make.

How to build, from the top-level directory (make help shows the rest):

    make mutex
'''

if __name__ == '__main__':
    # Before the packages are imported, which only the build image has.
    if {'-h', '--help'}.intersection(sys.argv[1:]):
        print(HELP, end='')
        sys.exit(0)
    if len(sys.argv) == 1:
        print(HELP, end='', file=sys.stderr)
        sys.exit(2)

import jinja2
from lxml import etree

from generate import config_data
from generate import config_reader
from generate import template
from toolchain import toolchain

TEMPLATES = os.path.join(toolchain.ROOT, 'misc', 'templates')
# The scripts that these files depend on.
SCRIPTS = [os.path.abspath(module.__file__) for module in (
    sys.modules[__name__], config_reader, config_data, template)]

XINCLUDE = '{http://www.w3.org/2001/XInclude}include'

# The most bytes that the image of a partition may have.
MAX_PART_SIZE = 40 * 2 ** 20


class ConfigError(Exception):
    """A configuration that isn't what the Makefile says."""


def read_config(config):
    """The tree of a configuration with the files that it includes, and the
    names of all these files."""
    tree = etree.parse(config)
    files = [config] + [
        os.path.join(os.path.dirname(config), element.get('href'))
        for element in tree.iter(XINCLUDE)]
    tree.xinclude()
    return tree, files


def check_partitions(files, directories):
    """Raises ConfigError unless the partitions of a project (the files that its
    configuration includes) are in the directories that its Makefile names, in
    this order: the kernel starts the first image as the first partition of the
    configuration, and so on."""
    included = [os.path.relpath(os.path.dirname(f), os.path.dirname(files[0]))
                for f in files[1:]]
    if included != directories:
        raise ConfigError('the partitions are %s, but PARTITIONS in the '
                          'Makefile has %s (also the order has to be the same)'
                          % (' '.join(included), ' '.join(directories)))


def write(output, text, files, used):
    """Writes a file, and the rule for make with the files that it is made
    of. Each of them also gets a rule without a command: make then goes on if
    one is deleted."""
    names = files + sorted(used) + SCRIPTS
    with open(output, 'w', encoding='utf-8') as f:
        f.write(text)
    with open(output + '.d', 'w', encoding='utf-8') as f:
        f.write('%s: %s\n' % (output, ' '.join(names)))
        f.writelines('%s:\n' % name for name in names)


def make_kernel(arch, config, output, directories):
    """kernel: deployment.c of the kernel."""
    tree, files = read_config(config)
    check_partitions(files, directories)
    conf = config_reader.ArincConfigParser(arch).parse(tree)
    used = set()
    text = template.render(TEMPLATES, 'deployment_kernel', {'conf': conf}, used)
    write(output, template.generate_title_c_no_track + text, files, used)


def make_partition(arch, system, config, output):
    """partition: deployment.c of a partition."""
    tree, files = read_config(config)
    conf = config_data.Configuration(arch)
    config_reader.ArincConfigParser(arch).parse_partition(conf, tree)
    part = conf.partitions[0]
    if part.is_system and not system:
        raise ConfigError('a system partition (System="true"), which '
                          'SYSTEM_PARTITIONS in the Makefile doesn\'t name')
    if system and not part.is_system:
        raise ConfigError('SYSTEM_PARTITIONS in the Makefile names a partition '
                          'that isn\'t one (System="true")')
    used = set()
    text = template.render(TEMPLATES, 'deployment_user', {'part': part}, used)
    write(output, text, files, used)


def make_gdb_commands(arch, config, output, images):
    """gdb: the commands of GDB for a project."""
    tree, files = read_config(config)
    conf = config_reader.ArincConfigParser(arch).parse(tree)
    if len(images) != len(conf.partitions):
        raise ConfigError('%d partitions, but %d images'
                          % (len(conf.partitions), len(images)))
    used = set()
    text = template.render(TEMPLATES, 'GDB_commands', {
        'conf': conf,
        'partition_build_dirs': [os.path.join(os.path.dirname(image), '')
                                 for image in images],
        # The names of the sources in the debug information.
        'mapped_root': toolchain.MAPPED_ROOT,
        'root': toolchain.ROOT}, used)
    write(output, template.generate_title_python_no_track + text, files, used)


def make_archive(sizes, archive, images):
    """archive: the images of all partitions, one after another, and the C file
    with their sizes."""
    lengths = [os.path.getsize(image) for image in images]
    for image, length in zip(images, lengths):
        if length > MAX_PART_SIZE:
            raise ConfigError('%s has %d bytes, more than %d'
                              % (image, length, MAX_PART_SIZE))
    with open(archive, 'wb') as whole:
        for image in images:
            with open(image, 'rb') as f:
                shutil.copyfileobj(f, whole)
    with open(sizes, 'w', encoding='utf-8') as f:
        f.write('#include <types.h>\nsize_t pok_elf_sizes[] = {\n%s\n};\n'
                % ',\n'.join(str(length) for length in lengths))


def main(arguments):
    """Makes a file, as HELP says."""
    command, words = arguments[0], arguments[1:]
    options = [w for w in words if w.startswith('--')]
    files = [w for w in words if not w.startswith('--')]
    arch = next((o[len('--arch='):] for o in options
                 if o.startswith('--arch=')), None)
    known = ['--arch=%s' % arch] + ['--system'] * (command == 'partition')
    try:
        if command == 'archive' and not options and len(files) > 2:
            make_archive(files[0], files[1], files[2:])
        elif arch not in toolchain.TARGET or set(options) - set(known):
            print(HELP, end='', file=sys.stderr)
            return 2
        elif command == 'kernel' and len(files) > 2:
            make_kernel(arch, files[0], files[1], files[2:])
        elif command == 'partition' and len(files) == 2:
            make_partition(arch, '--system' in options, *files)
        elif command == 'gdb' and len(files) > 2:
            make_gdb_commands(arch, files[0], files[1], files[2:])
        else:
            print(HELP, end='', file=sys.stderr)
            return 2
    except KeyError as e:
        print('deployment: %s: the attribute %s is missing' % (files[0], e),
              file=sys.stderr)
        return 1
    except (ConfigError, OSError, RuntimeError, TypeError, ValueError,
            etree.LxmlError, jinja2.TemplateError) as e:
        print('deployment: %s: %s' % (files[0], e), file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
