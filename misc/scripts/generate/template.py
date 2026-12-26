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
# files any more. Written anew in simple steps with comments, for readers who
# know C better than Python.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
#
# Fills in the templates of misc/templates, with the package Jinja. A template
# is the text of a C file or of GDB commands in which some places are left open:
#
#   {{ conf.major_frame }}               the value of an expression
#   {% for part in conf.partitions %}    a loop, up to {% endfor %}
#   {% if part.is_system %}              a condition, up to {% endif %}
#   {% include 'deployment_user_system' %}
#                                        another template
#   {# text #}                           a comment, which isn't in the result
#
# The names, such as conf, stand for the structures of config_data.py.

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
Usage: misc/scripts/generate/deployment.py uses this file; it isn't run by
itself.

It fills in the templates of misc/templates (Jinja), for example that of the
deployment.c of a project.

How to build, from the top-level directory (make help shows the rest):

    make mutex
'''

# If somebody starts this file, it only shows its help. This comes before Jinja
# is loaded, which a computer without the build image may not have.
if __name__ == '__main__':
    command_line.show_help(HELP)

import jinja2

# The first line of a generated C file, and that of a file with GDB commands.
C_TITLE = '/* GENERATED! DO NOT MODIFY! */\n'
GDB_TITLE = '# GENERATED! DO NOT MODIFY!\n'

# The names of all template files that load() has read.
files_read = []


# Reads a template. Jinja calls this function for the template that it fills in,
# and for each one that this template includes.
#
#   name       the name of the template: that of its file without .tpl
#   returns    its text; the name of its file, for the messages of Jinja; and
#              None in place of a function that could say whether the file has
#              changed since
def load(name):
    path = os.path.join(settings.ROOT, 'misc', 'templates', name + '.tpl')
    with open(path, encoding='utf-8') as file:
        text = file.read()
    if path not in files_read:
        files_read.append(path)
    return text, path, None


# Jinja with our settings.
ENVIRONMENT = jinja2.Environment(
    loader=jinja2.FunctionLoader(load),
    # A line that has only a {% ... %} is not in the result: neither the end of
    # the line ...
    trim_blocks=True,
    # ... nor the spaces before it.
    lstrip_blocks=True,
    # The line end at the end of a template is in the result.
    keep_trailing_newline=True)


# Fills in a template.
#
#   name           the name of the template
#   definitions    what the names in the template stand for: a table with a
#                  value for each name
#   returns        the text
def render(name, definitions):
    return ENVIRONMENT.get_template(name).render(definitions)
