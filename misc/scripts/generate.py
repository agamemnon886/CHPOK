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
# Modified by Kirill Brazhnikov, 2026-12-26: ported from kernel/SConscript,
# libpok/SConscript, libpok/libc/ctype/SConscript, syspart/components/SConscript
# and the SConscripts of the glue code of the syspart examples, whose Python
# code made these files in SCons. --check compares them with those in the source
# tree; moved from misc/generate.py; the directories of the new source tree.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
#
# Makes the generated files that are part of the source tree (GENERATED! or
# COPIED! in their first lines) from their sources and templates.

import collections
import glob
import os
import sys

HELP = '''\
Usage: python3 misc/scripts/generate.py --write
       python3 misc/scripts/generate.py --check
       python3 misc/scripts/generate.py -h | --help

The source tree has files that are generated: the declarations of the system
calls and the headers that libpok takes from the kernel, the tables of
<ctype.h>, and the code of the components of syspart. After a change of their
sources or of their templates (misc/templates), make them again:

    make regenerate          (--write) writes those that have changed
    make check-generated     (--check) only names them, with the exit status 1

It needs the packages of the build image (chpok-build), in which make runs it.
'''

if __name__ == '__main__':
    # Before the packages are imported, which only the build image has.
    if {'-h', '--help'}.intersection(sys.argv[1:]):
        print(HELP, end='')
        sys.exit(0)
    if sys.argv[1:] not in (['--write'], ['--check']):
        print(HELP, end='', file=sys.stderr)
        sys.exit(2)

import yaml

import template_generation

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))
TEMPLATES = os.path.join(ROOT, 'misc', 'templates')

# The headers of the kernel's interface for the partitions, and those of them
# that libpok has a copy of.
KERNEL_UAPI = 'jetos/kernel/include/uapi'
USER_UAPI = 'jetos/libs/include/uapi'
COPIED = ('error_arinc_types.h', 'kernel_shared_data.h', 'memblock_types.h',
          'msection.h', 'partition_arinc_types.h', 'partition_types.h',
          'port_types.h', 'syscall_types.h', 'thread_types.h', 'time.h',
          'types.h')
SYSCALLS = 'syscall_map_arinc.h'

CTYPE = 'jetos/libs/libc/ctype'
LOCALES = ('c',)

INTERFACES = 'jetos/syspart/include/interfaces'
COMPONENTS = 'jetos/syspart/components'
GLUE = 'jetos/examples/syspart-*/P*/components-glue/config.yaml'


def path_of(name):
    """The place of a file of the source tree."""
    return os.path.join(ROOT, name)


def read_yaml(name):
    """The contents of a YAML file of the source tree."""
    with open(path_of(name), encoding='utf-8') as f:
        return yaml.load(f, Loader=yaml.SafeLoader)


def generated(source, text):
    """The text of a generated file, with the title that names its source."""
    return template_generation.title_of(template_generation.generate_title_c,
                                        source) + text


def syscall_headers():
    """The declarations of the system calls for the kernel and for libpok, and
    the other headers that libpok has from the kernel."""
    source = '%s/%s.in' % (KERNEL_UAPI, SYSCALLS)
    for directory, template in ((KERNEL_UAPI, 'syscall_declarations_kernel'),
                                (USER_UAPI, 'syscall_declarations_user')):
        yield '%s/%s' % (directory, SYSCALLS), generated(
            source, template_generation.expand_syscalls(
                path_of(source), TEMPLATES, template))
    for header in COPIED:
        source = '%s/%s' % (KERNEL_UAPI, header)
        with open(path_of(source), encoding='utf-8') as f:
            yield '%s/%s' % (USER_UAPI, header), template_generation.title_of(
                template_generation.copy_title_c, source) + f.read()


class Locale:
    """The classes of the characters of a locale and their conversions, from
    ctype_<locale>.yaml: the tables of <ctype.h>."""

    # The bits of a class: those of ctype_internal.h.
    CTB_ALNUM = 1
    CTB_UPPER_OR_SPACE = 2
    CTB_LOWER_OR_PUNCT = 4
    CTB_ALPHA_OR_BLANK = 8
    CTB_DIGIT_OR_CNTRL = 16
    CTB_PRINT = 32
    CTB_GRAPH = 64
    CTB_XDIGIT = 128

    def __init__(self, definitions):
        self.defs = definitions
        self.name = definitions['name']
        self.c_name = self.name.replace('-', '_')

    def test_char(self, c, test):
        """Whether a character passes a test: [first, last] is a range, {NOT:
        test} and {AND: [test, ...]} are operations, a word is the name of a
        class, and a letter is the character itself."""
        if isinstance(test, list):
            return ord(test[0]) <= c <= ord(test[1])
        if isinstance(test, dict):
            (operation, operand), = test.items()
            if operation == 'NOT':
                return not self.test_char(c, operand)
            if operation == 'AND':
                return all(self.test_char(c, t) for t in operand)
            raise ValueError('unknown operation: %s' % operation)
        if len(test) > 1:
            return self.char_has_class(c, test)
        return c == ord(test)

    def char_has_class(self, c, name):
        """Whether a character is in a class."""
        return any(self.test_char(c, test) for test in self.defs.get(name, ()))

    def get_mask(self, c):
        """The bits of all classes of a character. Some bits have two meanings,
        for letters and digits and for the other characters."""
        mask = 0
        if self.char_has_class(c, 'alpha'):
            mask |= self.CTB_ALNUM | self.CTB_ALPHA_OR_BLANK
        elif self.char_has_class(c, 'digit'):
            mask |= self.CTB_ALNUM | self.CTB_DIGIT_OR_CNTRL
        if mask:
            if self.char_has_class(c, 'lower'):
                mask |= self.CTB_LOWER_OR_PUNCT
            if self.char_has_class(c, 'upper'):
                mask |= self.CTB_UPPER_OR_SPACE
        else:
            if self.char_has_class(c, 'space'):
                mask |= self.CTB_UPPER_OR_SPACE
                if self.char_has_class(c, 'blank'):
                    mask |= self.CTB_ALPHA_OR_BLANK
            if self.char_has_class(c, 'cntrl'):
                mask |= self.CTB_DIGIT_OR_CNTRL
            if self.char_has_class(c, 'punct'):
                mask |= self.CTB_LOWER_OR_PUNCT
        for name, bit in (('print', self.CTB_PRINT), ('graph', self.CTB_GRAPH),
                          ('xdigit', self.CTB_XDIGIT)):
            if self.char_has_class(c, name):
                mask |= bit
        return mask

    def to_table(self, c, name):
        """A character after a conversion: [first, last, the first one of the
        result]."""
        for first, last, result in self.defs.get(name, ()):
            if ord(first) <= c <= ord(last):
                return ord(result) + c - ord(first)
        return c

    def tolower(self, c):
        """The lower-case letter of a character."""
        return self.to_table(c, 'tolower')

    def toupper(self, c):
        """The upper-case letter of a character."""
        return self.to_table(c, 'toupper')


def ctype_tables():
    """The tables of <ctype.h>, for each locale a C file and its header."""
    for locale in LOCALES:
        source = '%s/ctype_%s.yaml' % (CTYPE, locale)
        name = 'ctype_tables_%s' % locale
        definitions = {'locale': Locale(read_yaml(source)),
                       'header': name + '.h'}
        for suffix, template in (('.c', 'ctype_tables_c'),
                                 ('.h', 'ctype_tables_h')):
            yield '%s/%s%s' % (CTYPE, name, suffix), generated(
                source, template_generation.render(
                    path_of(CTYPE + '/templates'), template, definitions))


def names_of(pattern):
    """The files of the source tree that a pattern stands for, in the order of
    their names."""
    return sorted(os.path.relpath(p, ROOT) for p in glob.glob(path_of(pattern)))


def syspart_components():
    """The interfaces of the components of syspart, and the code that all
    components have."""
    interfaces = {}
    for source in names_of(INTERFACES + '/*.yaml'):
        for interface in read_yaml(source):
            interfaces[interface['name']] = interface
            yield '%s/%s_gen.h' % (INTERFACES, interface['name']), generated(
                source, template_generation.render(
                    TEMPLATES, 'interfaces.h', {'interface': interface}))
    for source in names_of(COMPONENTS + '/*/config.yaml'):
        for component in read_yaml(source):
            for suffix in ('c', 'h'):
                yield '%s/%s_gen.%s' % (os.path.dirname(source),
                                        component['name'], suffix), generated(
                    source, template_generation.render(
                        TEMPLATES, 'component.' + suffix,
                        {'component': component, 'interfaces': interfaces}))


def port_arrays(links):
    """The greatest index of each port that is an array, by the instance and by
    the port."""
    found = collections.defaultdict(dict)
    for link in links:
        if 'array_index' in link['from']:
            ports = found[link['from']['instance']]
            port = link['from']['port']
            ports[port] = max(ports.get(port, 0),
                              int(link['from']['array_index']))
    return found


def glue_code():
    """The code that joins the components of a system partition. Its title names
    the source from the directory of the example."""
    for source in names_of(GLUE):
        config = read_yaml(source)
        yield os.path.dirname(source) + '/glue_main_gen.c', generated(
            source.split('/', 2)[2],
            template_generation.render(TEMPLATES, 'glue.c', {
                'components': config['components'],
                'links': config['links'],
                'port_array_dict': port_arrays(config['links'])}))


def main(arguments):
    """Writes or checks the files, as HELP says."""
    changed, count = [], 0
    for files in (syscall_headers, ctype_tables, syspart_components,
                  glue_code):
        for name, text in files():
            count += 1
            path, old = path_of(name), None
            if os.path.isfile(path):
                with open(path, encoding='utf-8') as f:
                    old = f.read()
            if text != old:
                changed.append(name)
                if arguments == ['--write']:
                    with open(path, 'w', encoding='utf-8') as f:
                        f.write(text)
    if arguments == ['--write']:
        print('%d generated files, %d of them written%s'
              % (count, len(changed), ''.join('\n  ' + n for n in changed)))
        return 0
    if changed:
        print('generate: %d of %d generated files aren\'t what their sources '
              'and templates give\n(run make regenerate, and change the '
              'sources, not these files):%s'
              % (len(changed), count, ''.join('\n  ' + n for n in changed)),
              file=sys.stderr)
        return 1
    print('%d generated files are up to date' % count)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
