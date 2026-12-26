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
# Modified by Kirill Brazhnikov, 2026-12-24: BuildAsmOffsets() and its functions
# are removed: nothing used them, and they read the assembly output of GCC. One
# space on each side of the binary operators.
#
# Modified by Kirill Brazhnikov, 2026-12-25: it shows with -h and --help, and
# when it is run, what it is for.
#
# Modified by Kirill Brazhnikov, 2026-12-26: render(), expand_syscalls() and
# title_of() replace the functions for SCons (TemplateRender(), ...);
# misc/deployment.py and misc/generate.py call them; moved from
# misc/template_generation.py; the comments name the files by their new places.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=


import sys
import os

HELP = '''\
Usage: misc/scripts/deployment.py and misc/scripts/generate.py import this
module; it isn't run by itself.

It makes files from the templates in misc/templates (Jinja), for example the
deployment.c of a project.

How to build, from the top-level directory (make help shows the rest):

    make mutex
'''

# This module isn't run: whoever does it sees what it is for, also without the
# packages that it imports.
if __name__ == '__main__':
    asked = bool({'-h', '--help'}.intersection(sys.argv))
    print(HELP, end='', file=sys.stdout if asked else sys.stderr)
    sys.exit(0 if asked else 2)

import jinja2

copy_title_c = """/*
 * COPIED! DO NOT MODIFY!
 *
 * Instead of modifying this file, modify original one (%source%).
 */
"""

generate_title_c = """/*
 * GENERATED! DO NOT MODIFY!
 *
 * Instead of modifying this file, modify the one it generated from (%source%).
 */
"""

generate_title_c_no_track = '/* GENERATED! DO NOT MODIFY! */\n'
generate_title_python_no_track = '# GENERATED! DO NOT MODIFY!\n'


class TemplateLoader(jinja2.BaseLoader):
    """ Template loader wich locates templates in the 'path/%name%.tpl'.
    """
    def __init__(self, path, debug=False, used=None):
        self.path = path.rstrip("/")
        self.debug = debug
        self.used = used
    
    def get_source(self, environment, template):
        filename = os.path.join(self.path, template + '.tpl')
        if not os.path.exists(filename):
            if self.debug:
                source = '{TODO:' + template + '}' 
                return source, None, lambda: True
            else:
                raise jinja2.TemplateNotFound(template,
                    message = "Couldn't find template '" + template + "' under '" + self.path + "'")
        mtime = os.path.getmtime(filename)
        with open(filename, 'rb') as f:
            source = f.read().decode('utf-8')
        # Update list of used templates.
        if self.used is not None:
            self.used.add(filename)
        return source, filename, lambda: mtime == os.path.getmtime(filename)

jinja_env_global = jinja2.Environment(
    trim_blocks=True,
    lstrip_blocks=True, # This requires jinja2 >= 2.7
    keep_trailing_newline=True # This requires jinja2 >= 2.7
)

def title_of(title, source):
    """A title of a generated file, with the name of its source."""
    return title.replace('%source%', source)


def render(template_dir, template, definitions, used=None):
    """The text that a template makes of the definitions, a dictionary. The
    names of all templates that it reads are added to the set used."""
    loader = TemplateLoader(template_dir, used=used)
    return jinja_env_global.overlay(loader=loader).get_template(
        template).render(definitions)


######################### Build system calls definitions ###############

# Maximum number of arguments for system call
SYSCALL_MAX_ARG_NUMBER = 5

class SyscallArg:
    """ Argument for system call """
    def __init__(self, arg_type, arg_name, is_pointer):
        self.arg_type = arg_type
        self.name = arg_name
        self.is_pointer = is_pointer

class SyscallDeclaration:
    """ Declaration of single system call """
    def __init__(self, syscall_id, syscall_func):
        self.syscall_id = syscall_id
        self.func = syscall_func
        self.args = []

def expand_syscalls(source, template_dir, template):
    """The text of a file with each SYSCALL_DECLARE(identifier, function, type,
    name, ...) replaced by what the template makes of it. Lines that start with
    //! are left out."""
    loader = TemplateLoader(template_dir)
    template = jinja_env_global.overlay(loader=loader).get_template(template)
    with open(source, encoding='utf-8') as f:
        lines = f.read().split('\n')
    text, declaration, start = [], None, 0
    for number, line in enumerate(lines, 1):
        if declaration is None:
            if line.startswith('//!'):
                continue
            if not line.startswith('SYSCALL_DECLARE('):
                text.append(line + '\n')
                continue
            declaration, start = line[len('SYSCALL_DECLARE('):], number
        else:
            declaration += '\n' + line
        if ')' not in declaration:
            continue
        words = [' '.join(word.split())
                 for word in declaration.replace(')', '').split(',')]
        if len(words) < 2 or len(words) % 2 == 1:
            raise ValueError('%s, line %d: a system call is declared with its '
                             'identifier, its function, and the type and the '
                             'name of each argument' % (source, start))
        if len(words) > 2 + 2 * SYSCALL_MAX_ARG_NUMBER:
            raise ValueError('%s, line %d: a system call has at most %d '
                             'arguments' % (source, start,
                                            SYSCALL_MAX_ARG_NUMBER))
        call = SyscallDeclaration(words[0], words[1])
        for kind, name in zip(words[2::2], words[3::2]):
            call.args.append(SyscallArg(kind, name, int('*' in kind)))
        text.append(template.render(sd=call))
        declaration = None
    if declaration is not None:
        raise ValueError('%s, line %d: the declaration of a system call has no '
                         'end' % (source, start))
    # The text after the last line end is no line.
    return ''.join(text)[:-1]
