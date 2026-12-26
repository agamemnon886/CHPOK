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
# Runs the tools of LLVM for the Makefiles (misc/make), with the options that
# options.py has for each component. The Makefiles run every tool through this
# script, and only through it. These are its commands, and the functions that do
# them:
#
#   cc         compile_file()     clang compiles a file
#   ar         make_library()     llvm-ar makes a library
#   link       link_image()       ld.lld links an image
#   strip      strip_image()      llvm-objcopy copies an image without its
#                                 symbols
#   embed      embed_archive()    llvm-objcopy adds the images of the partitions
#                                 to an object
#   version    check_version()    checks the version of clang and ld.lld
#
# A Makefile gives the component, what names files, and macros (-I, -D,
# -include, -o, the sources). Any other option in a Makefile stops the build.
#
# ar and link also start the two checks that can stop a build: constructs.py
# searches the sources, and elfcheck.py checks the machine code of an image.
#
# Modified by Kirill Brazhnikov, 2026-12-25: every option is given by its name
# (C17, the layout of data, the generated code, ...), and the sources by their
# absolute names. Every C file is checked for the constructs that JetOS doesn't
# use (misc/constructs.py), and the machine code of an image after its link
# (misc/elfcheck.py); it shows with -h and --help, and when it is run, what it
# is for; coverage=1 measures the coverage of the product's code, not of the
# tests' (the component partition), and links tests/coverage/coverage.c, which
# prints the counters, into the image of the kernel. A function that needs too
# much of its stack is an error (FRAME_LIMIT).
#
# Modified by Kirill Brazhnikov, 2026-12-26: the script runs the tools for the
# Makefiles (cc, ar, link, strip, embed); it adds the options itself instead of
# checking those of a command. The macros of each component are here too
# (MACROS). The compiler writes down the headers of each file (HEADERS). The
# image of the kernel and that of the hypervisor have the whole of their
# libraries, and no symbol may be in two libraries; moved from
# misc/toolchain.py; the debug information has /src for the top-level directory
# (it was /jetos); the scripts are in directories by their purpose, and leave no
# compiled scripts (__pycache__) there; the name of the top-level directory is
# in common/settings.py, and the options are in options.py; written anew in
# simple steps with comments, for readers who know C better than Python.

import os
import re
import shlex
import subprocess
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line
from common import settings
from toolchain import options

HELP = '''\
Usage: python3 misc/scripts/toolchain/toolchain.py --arch=ARCH
               [--sanitize | --coverage] COMMAND
       python3 misc/scripts/toolchain/toolchain.py version
       python3 misc/scripts/toolchain/toolchain.py -h | --help

Runs a tool of LLVM with the options that options.py has for each component. The
Makefiles of the build (misc/make) call it for every file; it isn't needed by
hand. See "Building" in README.md.

ARCH is x86_64 or arm64; --sanitize and --coverage are the builds of SANITIZE=1
and COVERAGE=1. COMPONENT is one of: kernel, hypervisor, user (libpok, syspart),
partition, coverage. The commands:

  cc COMPONENT [-I DIR] [-D MACRO] [-include HEADER] -o OBJECT SOURCE
             compiles a C or assembly file, and writes the names of its headers
             into the file .d next to the object
  ar COMPONENT LIBRARY OBJECT...
             makes a static library
  link COMPONENT -T SCRIPT -o IMAGE [--whole-archive LIBRARY...
             --no-whole-archive] FILE...
             links an image and checks its machine code (elfcheck.py)
  strip IMAGE OUTPUT
             copies an image without its symbols and its debug information
  embed ARCHIVE OBJECT
             adds the archive of the partitions to an object
  version    stops unless clang and ld.lld are those of LLVM %s

ar and link first look for constructs that the code doesn't use, in the sources
of the objects and in their headers (constructs.py). With V=1 in the
environment, every command of a tool is shown.

How to build, from the top-level directory (make help shows the rest):

    make mutex
    make V=1 mutex
''' % options.LLVM_VERSION

# What the tools see of the environment. With all of it, the compiler would take
# more directories of headers from there (CPATH, C_INCLUDE_PATH).
ENVIRONMENT = ['PATH', 'HOME', 'TMPDIR']

# The two options of the linker that a Makefile gives. The libraries between
# them are linked with all their objects, also those that nothing refers to.
WHOLE_ARCHIVE = ['--whole-archive', '--no-whole-archive']

# The section of the kernel's image that holds the images of the partitions
# (kernel.lds), and its flags: without them, the linker would leave it out of
# the image.
ARCHIVE_SECTION = '.archive2'
ARCHIVE_FLAGS = ARCHIVE_SECTION + '=alloc,load,contents,data'


# A command that a Makefile may not give. "raise UseError(text)" leaves all
# functions up to main(), which shows the text.
class UseError(Exception):
    pass


# Sources or an image that aren't as they should be. It works like UseError.
class CheckError(Exception):
    pass


# What the options before the command say.
class Build:
    def __init__(self):
        # x86_64 or arm64; None if the option --arch is missing.
        self.arch = None
        # Whether this is the build of SANITIZE=1.
        self.sanitize = False
        # Whether this is the build of COVERAGE=1.
        self.coverage = False


# ----------------------------------------------------------------------------
# Running a tool
# ----------------------------------------------------------------------------

# Returns the name of a file as it is seen from the top-level directory.
def relative(path):
    return os.path.relpath(path, settings.ROOT)


# Removes a file before it is made again. If that fails, nobody takes its last
# version for the new one.
def remove(path):
    if os.path.exists(path):
        os.remove(path)


# Makes the directory of a file, unless it exists.
def make_directory_of(path):
    os.makedirs(os.path.dirname(path), exist_ok=True)


# Runs a tool in the top-level directory. If it fails, this script ends.
#
#   what       a short word for the user, such as CC
#   name       the file that the user sees after this word
#   command    the words of the command: the tool, then its arguments
def run(what, name, command):
    # With V=1, the user sees the command itself.
    if os.environ.get('V') == '1':
        words = []
        for word in command:
            # quote() puts a word into quotation marks if the shell needs them.
            words.append(shlex.quote(word))
        text = ' '.join(words)
    else:
        text = '  %-7s %s' % (what, relative(name))
    # flush: the text is shown before the messages of the tool.
    print(text, flush=True)

    environment = {}
    for variable in ENVIRONMENT:
        if variable in os.environ:
            environment[variable] = os.environ[variable]

    result = subprocess.run(command, cwd=settings.ROOT, env=environment)
    if result.returncode != 0:
        # The tool has said why.
        sys.exit(1)


# Returns the version that a tool says it has.
#
#   tool       its name
#   pattern    a regular expression for its version
#   returns    the version, or None if the tool says something else; and the
#              first line of what it says
def version_of(tool, pattern):
    try:
        result = subprocess.run([tool, '--version'], check=True,
                                stdout=subprocess.PIPE)
    except (OSError, subprocess.CalledProcessError) as error:
        sys.exit('toolchain: %s cannot be run: %s' % (tool, error))
    # The output is a series of bytes; decode() makes text of it.
    text = result.stdout.decode()
    first_line = text.split('\n')[0]

    found = re.search(pattern, text)
    if found is None:
        return None, first_line
    # What the part of the pattern in parentheses has found.
    return found.group(1), first_line


# The command "version": stops the build unless the compiler and the linker are
# those of LLVM_VERSION.
def check_version():
    patterns = {
        # Example: clang version 23.1.8 (https://github.com/llvm/...)
        'clang': r'clang version (\S+)',
        # Example: LLD 23.1.8 (compatible with GNU linkers)
        'ld.lld': r'LLD (\S+)',
    }
    for tool in patterns:
        version, first_line = version_of(tool, patterns[tool])
        if version != options.LLVM_VERSION:
            sys.exit('toolchain: %s is not of LLVM %s, which JetOS is built '
                     'with: %s' % (tool, options.LLVM_VERSION, first_line))


# ----------------------------------------------------------------------------
# Reading a command
# ----------------------------------------------------------------------------

# Splits the words of a command into the values of its options and its files.
#
#   words      the words, such as -I DIR1 -IDIR2 -o x.o x.c
#   allowed    the options that this command may have, such as '-I' and '-o'
#   returns    a table with the list of the values of each option, here '-I'
#              with DIR1 and DIR2, and '-o' with x.o; and the list of the files,
#              here x.c
def read_words(words, allowed):
    values = {}
    for option in allowed:
        values[option] = []
    files = []

    i = 0
    while i < len(words):
        word = words[i]
        i = i + 1
        # The first two characters, such as -I.
        start = word[:2]
        if word in allowed:
            # Its value is the next word.
            if i == len(words):
                raise UseError('%s has no value' % word)
            values[word].append(words[i])
            i = i + 1
        elif start in allowed:
            # Its value is the rest of the word.
            values[start].append(word[2:])
        elif word.startswith('-'):
            raise UseError('a Makefile may not give the option %s: the options '
                           'are in misc/scripts/toolchain' % word)
        else:
            files.append(word)
    return values, files


# Splits the words of a command into the component, which is the first one, and
# the list of the other ones.
def read_component(words):
    if len(words) == 0 or words[0] not in options.COMPONENTS:
        raise UseError('one of the components %s is expected'
                       % ', '.join(sorted(options.COMPONENTS)))
    return words[0], words[1:]


# ----------------------------------------------------------------------------
# Compiling
# ----------------------------------------------------------------------------

# The command "cc": compiles a C or assembly file.
def compile_file(build, words):
    component, words = read_component(words)
    values, files = read_words(words, ['-I', '-D', '-include', '-o'])
    if len(files) != 1 or len(values['-o']) != 1:
        raise UseError('one source and one object are expected')
    source = files[0]
    output = values['-o'][0]
    if not source.startswith(settings.ROOT + '/'):
        raise UseError('%s is not the absolute name of a file of %s'
                       % (source, settings.ROOT))

    # The options and the macros that don't come from the Makefile.
    if source.endswith('.c'):
        what = 'CC'
        flags = options.c_options(component, build.arch, build.sanitize,
                                  build.coverage)
        macros = options.macros(component, build.sanitize, build.coverage)
    elif source.endswith('.S'):
        what = 'AS'
        flags = options.assembly_options(build.arch)
        macros = []
    else:
        raise UseError('%s is not a C or assembly file' % source)

    command = ['clang', '-c'] + flags + options.HEADERS
    for macro in macros + values['-D']:
        command.append('-D' + macro)
    for directory in values['-I']:
        command.append('-I' + directory)
    for header in values['-include']:
        command = command + ['-include', header]
    command = command + ['-o', output, source]

    make_directory_of(output)
    remove(output)
    run(what, source, command)


# ----------------------------------------------------------------------------
# Libraries and images
# ----------------------------------------------------------------------------

# Returns the names of the files that an object is made of: its source and the
# headers. The compiler has written them into the file .d next to the object, as
# a rule for make:
#
#   x.o: x.c a.h \
#     b.h
#
# (Rules without a command for each header follow.)
def files_of(name):
    # splitext() splits the name before its last point: "x" and ".o".
    path = os.path.splitext(name)[0] + '.d'
    with open(path, encoding='utf-8') as file:
        text = file.read()
    # A line that ends with a backslash goes on in the next one.
    text = text.replace('\\\n', ' ')
    rule = text.split('\n')[0]
    # What is after the first colon. split() without an argument splits a text
    # at its spaces.
    names = rule.split(':', 1)[1]
    return names.split()


# Checks the files that some objects are made of. CheckError if one of them has
# a construct that the code doesn't use or, in the hypervisor, a licence that it
# may not have.
def check_files(component, objects):
    # Only this function needs constructs.py. To load it takes time, and "cc"
    # runs for every single file.
    from check_source import constructs

    # Several objects include the same header: a set has it only once.
    names = set()
    for name in objects:
        names.update(files_of(name))

    problems = []
    for name in sorted(names):
        if name.endswith('.c') or name.endswith('.h'):
            problems.extend(constructs.problems_in(name, settings.ROOT))
    if component == 'hypervisor':
        for name in sorted(names):
            problems.extend(constructs.licence_problems(name, settings.ROOT))
    if len(problems) > 0:
        raise CheckError('constructs that the code doesn\'t use '
                         '(misc/scripts/check_source/constructs.py):\n' +
                         '\n'.join(problems))


# The command "ar": makes a static library.
def make_library(build, words):
    component, words = read_component(words)
    files = read_words(words, [])[1]
    if len(files) < 2:
        raise UseError('a library and its objects are expected')
    library = files[0]
    objects = files[1:]

    # In a library, objects have only their names, without the directory.
    names = []
    twice = set()
    for path in objects:
        name = os.path.basename(path)
        if name in names:
            twice.add(name)
        names.append(name)
    if len(twice) > 0:
        raise UseError('two objects of %s have the same name: %s'
                       % (os.path.basename(library), ', '.join(sorted(twice))))

    # llvm-ar would keep the objects of the last version that the library no
    # longer has.
    remove(library)
    check_files(component, objects)
    make_directory_of(library)
    run('AR', library, ['llvm-ar', 'rcs', library] + objects)


# The command "link": links an image and checks its machine code.
def link_image(build, words):
    # As in check_files(): only this function needs elfcheck.py.
    from check_image import elfcheck

    component, words = read_component(words)
    # The words without the two of WHOLE_ARCHIVE.
    others = []
    for word in words:
        if word not in WHOLE_ARCHIVE:
            others.append(word)
    values, files = read_words(others, ['-T', '-o'])
    if (len(values['-T']) != 1 or len(values['-o']) != 1
            or len(files) == 0):
        raise UseError('a linker script, an image and its files are expected')
    script = values['-T'][0]
    image = values['-o'][0]
    remove(image)
    remove(image + '.map')

    objects = []
    libraries = []
    for name in files:
        if name.endswith('.o'):
            objects.append(name)
        elif name.endswith('.a'):
            libraries.append(name)
    # The objects in the libraries were checked when the library was made.
    check_files(component, objects)
    twice = elfcheck.defined_twice(libraries)
    if len(twice) > 0:
        raise CheckError('symbols that are defined twice in the libraries:\n' +
                         '\n'.join(twice))

    # The linker gets the names as they are seen from the top-level directory.
    # The map of the image then doesn't depend on the place of the source tree.
    counted = build.coverage and component == 'kernel'
    command = ['ld.lld'] + options.link_options(
        build.arch, counted, relative(script), relative(image))
    command = command + ['-o', relative(image)]
    # The files and the options of WHOLE_ARCHIVE, in the order of the Makefile.
    for word in words:
        if word in WHOLE_ARCHIVE:
            command.append(word)
        elif word in files:
            command.append(relative(word))
    make_directory_of(image)
    run('LD', image, command)
    check_image(build, component, image)


# Checks the machine code of an image that has just been linked.
def check_image(build, component, image):
    from check_image import elfcheck

    # Whether there are counters in the image. That of the hypervisor has none.
    counted = build.coverage and component != 'hypervisor'
    # elfcheck.py finds the files that the image is made of from here.
    os.chdir(settings.ROOT)
    try:
        problems = elfcheck.check(relative(image), settings.ROOT,
                                  settings.MAPPED_ROOT, options.LLVM_VERSION,
                                  build.sanitize, counted)
    except elfcheck.ImageError as error:
        problems = [str(error)]
    if len(problems) > 0:
        raise CheckError('the machine code of %s isn\'t the expected one '
                         '(misc/scripts/check_image/elfcheck.py):\n%s'
                         % (relative(image), '\n'.join(problems)))


# The command "strip": copies an image without what isn't loaded.
def strip_image(words):
    files = read_words(words, [])[1]
    if len(files) != 2:
        raise UseError('an image and an output are expected')
    image = files[0]
    output = files[1]
    remove(output)
    run('STRIP', output, ['llvm-objcopy', '--strip-all', image, output])


# The command "embed": adds the archive of the partitions to an object, as a
# section of its own.
def embed_archive(words):
    files = read_words(words, [])[1]
    if len(files) != 2:
        raise UseError('an archive and an object are expected')
    archive = files[0]
    output = files[1]
    run('EMBED', output, [
        'llvm-objcopy',
        '--add-section', ARCHIVE_SECTION + '=' + archive,
        '--set-section-flags', ARCHIVE_FLAGS,
        output])


# ----------------------------------------------------------------------------
# The start
# ----------------------------------------------------------------------------

# Runs a command.
#
#   arguments    the words after the name of the script
#   returns      the exit status: 0 if all is well, 1 if the command is wrong or
#                if a check has found something, 2 if there is no such command
def main(arguments):
    if arguments == ['version']:
        check_version()
        return 0

    # The options before the command.
    build = Build()
    known = True
    while len(arguments) > 0 and arguments[0].startswith('--'):
        option = arguments[0]
        # The list without its first element.
        arguments = arguments[1:]
        if option == '--sanitize':
            build.sanitize = True
        elif option == '--coverage':
            build.coverage = True
        elif option.startswith('--arch='):
            build.arch = option[len('--arch='):]
        else:
            known = False
    if (not known or build.arch not in options.TARGET
            or len(arguments) == 0):
        sys.stderr.write(HELP)
        return 2

    command = arguments[0]
    words = arguments[1:]
    try:
        if command == 'cc':
            compile_file(build, words)
        elif command == 'ar':
            make_library(build, words)
        elif command == 'link':
            link_image(build, words)
        elif command == 'strip':
            strip_image(words)
        elif command == 'embed':
            embed_archive(words)
        else:
            sys.stderr.write(HELP)
            return 2
    except (UseError, CheckError, OSError) as error:
        sys.stderr.write('toolchain: %s\n' % error)
        return 1
    return 0


if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    sys.exit(main(sys.argv[1:]))
