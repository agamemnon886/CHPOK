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
# Modified by Kirill Brazhnikov, 2026-12-26: render() replaces the functions for
# SCons (TemplateRender(), ...); deployment.py calls it; moved from
# misc/template_generation.py, with a shorter name. The functions for the
# declarations of the system calls are removed: the source tree has no generated
# files any more.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=


import sys
import os

HELP = '''\
Usage: misc/scripts/generate/deployment.py imports this module; it isn't run by
itself.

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

def render(template_dir, template, definitions, used=None):
    """The text that a template makes of the definitions, a dictionary. The
    names of all templates that it reads are added to the set used."""
    loader = TemplateLoader(template_dir, used=used)
    return jinja_env_global.overlay(loader=loader).get_template(
        template).render(definitions)
