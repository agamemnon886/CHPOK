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
# title_of() work without SCons, for misc/deployment.py and misc/generate.py.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=


import sys
import os
import re
import subprocess
import shutil

HELP = '''\
Usage: misc/deployment.py and misc/generate.py import this module; it isn't run
by itself.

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

# Helper: prints error message with appropriate prefix.
def print_error(message):
    print("Error: %s\n" % message)

def format_title(title, target, source, env):
    """
    Format title according to rules below. Returns result of formatting.

    1. Each '%source%' keyword in pattern is replaced with path to the
        first of source file. That path is relative to one given by
        'SOURCE_BASE_DIR' variable. If absent, path relative to current
        directory is calculated.
    """
    if title.find('%source%'):
        source_base_dir = env.get('SOURCE_BASE_DIR')
        if source_base_dir is None:
            source_base_dir = env.Dir('.').abspath
        source_path = os.path.relpath(source[0].srcnode().abspath, source_base_dir)
        title = title.replace('%source%', source_path)

    return title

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


def CopyWithTitle(target, source, env):
    """
    Copy source file into target with appended title.
    Intended to be used as 'action' parameter of SCons '.Command'.

    Title should be given by 'COPY_TITLE' environment variable. It is
    formatted according to format_title() description.
    """

    title = env.get('COPY_TITLE')
    if title is None:
        print_error("AddTitle: 'COPY_TITLE' variable is not set")
        return 1

    title = format_title(title, target, source, env)

    try:
        with open(target[0].abspath, 'w') as dest_file:
            dest_file.write(title)
            with open(source[0].path, 'r') as src_file:
                shutil.copyfileobj(src_file, dest_file)
    except Exception as e:
        print_error("Failed to copy file: %s" % str(e))


class ParseContext:
    def __init__(self, filename):
        self.filename = filename
        self.lineno = 0

    def next_line(self):
        self.lineno += 1

    def parse_error(self, message):
        print_error("%s, line %d: %s" % (self.filename, self.lineno, message))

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


# Create source file by rendering template.
#
# Callback for Command(action).
#
# Required environment variables:
#
# 'TEMPLATE_DIR' - directory from which templates will be used,
# 'TEMPLATE_MAIN' - main template for render (one per-target)
# 'TEMPLATE_CREATE_DEFINITIONS_FUNC' - function, which accepts our 'source'
#     and 'env' parameters and return definitions, which will be rendered.
#
# Optional environment variables:
#
# 'GENERATE_TITLE' - if set, it is used as title for prepend rendering
#     content. The title is formatted according to format_title() description.
# 'NO_DEPS' - if set, per-target `.dep` file won't be created. This file
#      contains dependency list of all templates used when generate particular file.
#      Without this file only dependency from main template file is tracked.
def template_render_action(target, source, env):
    template_dir = env['TEMPLATE_DIR']
    if template_dir is None:
        raise RuntimeError('TEMPLATE_DIR is not specified for renderer')
    
    template_main = env['TEMPLATE_MAIN']
    if template_main is None:
        raise RuntimeError('TEMPLATE_MAIN is not specified for renderer')
    
    template_create_definitions_func = env['TEMPLATE_CREATE_DEFINITIONS_FUNC']
    if template_create_definitions_func is None:
        raise RuntimeError('TEMPLATE_CREATE_DEFINITIONS_FUNC is not specified for renderer')

    no_deps = env.get('NO_DEPS')
    
    # Create some tree from the source files in memory
    tree = template_create_definitions_func(source, env)
    
    used_list = None
    if not no_deps:
        used_list = set()
    # Create jinja environment with specific template loader.
    loader = TemplateLoader(template_dir, used = used_list)
    jinja_env = jinja_env_global.overlay(loader = loader)
    
    for target_single, template_main_single in zip(target, template_main):
        try:
            # Choose template for instantiate
            template = jinja_env.get_template(template_main_single)

            # Render template into stream...
            stream = template.stream(tree)
            # ..and dump stream itself into file.
            with open(target_single.path, "w") as f:
                generate_title = env.get('GENERATE_TITLE')
                if generate_title is not None:
                    f.write(format_title(generate_title, target, source, env))
                stream.dump(f)

            if not no_deps:
                deps_file_path = target_single.path + '.deps'
                with open(deps_file_path, "w") as deps_file:
                    for f in used_list:
                        deps_file.write("%s: %s\n" % (target_single.abspath, f))
        except jinja2.TemplateError as e:
            print("Error while rendering templates: " + str(e))
            return 1
        except RuntimeError as e:
            print("Error while interpret template data: " + str(e))
            return 1

# Pseudo builder(method).
#
# Generate 'target' file(s) using jinja2 template rendering.
#
# Function 'create_definitions_func' should accept 'source' and 'env'
# parameters and return map(dict) of definitions, which will be rendered.
#
# 'template_main' is a list of per-target template names for render.
#
# 'template_dir' is a (single) directory, when templates should be located.
# File '{template_dir}/{template_name}.tpl' correcponds to template
# '{template_name}'.
#
# In case of single target, both 'target' and 'template_main' may be single
# objects, not a list.
#
# All other dictionary arguments are assigned to the environment.
#
# Optional environment variables which affects behaviour:
#
# 'GENERATE_TITLE' - if set, it is used as title for prepend rendering
#     content. The title is formatted according to format_title() description.
# 'NO_DEPS' - if set, per-target `.dep` file won't be created. This file
#      contains dependency list of all templates used when generate particular file.
#      Without this file only dependency from main template file is tracked.
#
# Use env.AddMethod() for add this builder it into the environment.
def TemplateRender(env, target, source, create_definitions_func,
    template_main, template_dir, **kargs):

    if type(target) is not list:
        target = [target]

    if type(template_main) is not list:
        template_main = [template_main]

    if len(target) != len(template_main):
        raise RuntimeError("'target' and 'template_main' lists have different lengths.")

    t = env.Command(target,
                source,
                template_render_action,
                TEMPLATE_DIR = template_dir,
                TEMPLATE_MAIN = template_main,
                TEMPLATE_CREATE_DEFINITIONS_FUNC = create_definitions_func,
                **kargs
                )

    for target_single, template_main_single in zip(t, template_main):
        if env.get('NO_DEPS') or kargs.get('NO_DEPS'):
            main_template_file = os.path.join(template_dir, template_main_single + '.tpl')
            env.Depends(target_single, main_template_file)
        else:
            env.SideEffect(target_single.abspath + '.deps', t)
            env.ParseDepends(target_single.abspath + '.deps')

    return t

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

class ParseError(RuntimeError):
    def __init__(self, args,):
        RuntimeError.__init__(self, args)

class ParseContextSyscallDeclaration(ParseContext):
    def __init__(self, filename):
        ParseContext.__init__(self, filename)
        self.syscall_lineno = None

    def syscall_start(self):
        self.syscall_lineno = self.lineno

    def print_syscall_parse_error(self, message):
        print_error("Failed to parse syscall at %d: %s" % (self.syscall_lineno, message))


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


# Build source file from another by expanding SYSCALL_DECLARE definitions.
# Expansion is performed using jinja2 templates.
#
# Callback for Command(action).
#
# Required environment variables:
#
# 'TEMPLATE_DIR' - directory from which templates will be used,
# 'TEMPLATE_MAIN' - main template for render
#
# If 'GENERATE_TITLE' variable is set, it is used as title
# for prepend rendering content. The title is formatted according to
# format_title() description.
def syscall_build_action(target, source, env):
    template_dir = env.get('TEMPLATE_DIR')
    if template_dir is None:
        print_error("TEMPLATE_DIR is not specified for template renderer")
        return 1

    template_main = env.get('TEMPLATE_MAIN')
    if template_main is None:
        print_error("TEMPLATE_MAIN is not specified for renderer\n")
        return 1

    # Create jinja environment with specific template loader.
    loader = TemplateLoader(template_dir)

    jinja_env = jinja_env_global.overlay(loader = loader)

    try:
        template = jinja_env.get_template(template_main)
    except jinja2.TemplateError as e:
        print_error("Failed to load main template: %s\n" % str(e))
        return 1
    # Parse input and produce output
    input_path = source[0].path
    input_f = open(input_path, "r")
    if not input_f:
        print_error("Cannot open file %s for read syscalls\n" % input_path)
        return 1
    output_path = target[0].abspath
    output_f = open(output_path, "w")
    if not output_f:
        print_error("Cannot open file %s for write syscalls\n" % output_path)
        return 1

    generate_title = env.get('GENERATE_TITLE')
    if generate_title is not None:
        output_f.write(format_title(generate_title, target, source, env))


    syscall_start_re = re.compile("^SYSCALL_DECLARE\\(")
    syscall_end_re = re.compile("[)]")
    syscall_delim_re = re.compile("\s*,\s*")
    syscall_token_spaces = re.compile("\s+")

    syscall_string = None

    pc = ParseContextSyscallDeclaration(input_path)

    # Read input file line by line and produce output.
    for line in input_f:
        pc.next_line()
        if syscall_string is None:
            if line.startswith("//!"):
                continue
            if not syscall_start_re.match(line):
                output_f.write(line)
                continue
            syscall_string = syscall_start_re.sub("", line)
            pc.syscall_start()
        else:
            syscall_string += line

        if not syscall_end_re.search(syscall_string):
            continue

        syscall_string = syscall_end_re.sub("", syscall_string)

        # Original tokens, "as is"
        tokens_orig = syscall_delim_re.split(syscall_string)
        # Tokens with minimal spaces.
        tokens = [syscall_token_spaces.sub(" ", t.strip()) for t in tokens_orig]

        if len(tokens) < 2:
            pc.print_syscall_parse_error("Too few tokens for syscall")
            return 1

        sd = SyscallDeclaration(tokens[0], tokens[1])

        args_tokens = tokens[2:]

        if len(args_tokens) > SYSCALL_MAX_ARG_NUMBER * 2:
            pc.print_syscall_parse_error("Too many arguments for system call. Should be at most " + str(MAX_ARG_NUMBER))
            return 1

        if len(args_tokens) % 2 == 1:
            pc.print_syscall_parse_error("Missed argument name after last type")
            return 1

        for pair in zip(*[iter(args_tokens)] * 2):
            is_pointer = 0
            if pair[0].find("*") != -1:
                is_pointer = 1
            sd.args.append(SyscallArg(pair[0], pair[1], is_pointer))

        try:
            output_f.write(template.render(sd = sd))
        except jinja2.TemplateError as e:
            print_error("Failed to render syscall definition at %s: %s" % (pc.syscall_lineno, str(e)))
            return 1

        syscall_string = None

    if syscall_string is not None:
        print_error("Unterminated syscall definition")
        return 1

# Pseudo builder(method).
#
# Build 'target' from 'source' file by expanding SYSCALL_DECLARE definitions.
# Expansion is performed using jinja2 templates.
#
# 'template_main' is a template for render.
#
# 'template_dir' is a (single) directory, when templates should be located.
# File '{template_dir}/{template_name}.tpl' correcponds to template
# '{template_name}'.
#
# All other dictionary arguments are assigned to the environment.
#
# If 'GENERATE_TITLE' variable is set, it is used as title
# for prepend rendering content. The title is formatted according to
# format_title() description.
#
# Use env.AddMethod() for add this builder into the environment
def BuildSyscallDefinition(env, target, source, template_main,
    template_dir, **kargs):

    if type(target) is list:
        target = target[0]

    t = env.Command(target,
                source,
                syscall_build_action,
                TEMPLATE_DIR = template_dir,
                TEMPLATE_MAIN = template_main,
                **kargs
                )

    env.Depends(t, template_dir + '/' + template_main + '.tpl')

    return t
