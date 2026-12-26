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
# The constructs of C that the code of JetOS and of the hypervisor doesn't use.
#
# Most of them promise the compiler something that nothing checks: that two
# pointers don't point to the same object (restrict), that a function doesn't
# return (_Noreturn), that a place isn't reached (__builtin_unreachable()), ...
# If the promise is broken, the behaviour of the program is undefined, and no
# warning, no trap and no test has to show it. The others change the options of
# misc/toolchain.py for a part of the code (pragmas) or hide which function is
# called (_Generic).
#
# misc/toolchain.py looks for them in every C file that is compiled into a
# library or an image, generated ones included, and in every header that the
# compiler has read for it, and stops the build. What the compiler itself
# reports isn't looked for here: arrays of variable length (-Wvla), __DATE__ and
# __TIME__ (-Wdate-time) and the attributes of C23 (-pedantic-errors).
#
# An object that is up to date isn't compiled again, so its sources aren't
# looked at either: after a change of the lists below, run make clean first.
#
# Modified by Kirill Brazhnikov, 2026-12-25: it shows with -h and --help, and
# when it is run, what it is for.
#
# Modified by Kirill Brazhnikov, 2026-12-26: problems_in() looks at one file:
# misc/toolchain.py knows from the compiler which files were read.
# licence_problems() finds a file that the hypervisor may not have.

import os
import re
import sys

HELP = '''\
Usage: misc/toolchain.py imports this module; it isn't run by itself.

It looks for the constructs of C that JetOS doesn't use, in every C file that
the build compiles and in its headers. See "Building" in README.md.

How to build, from the top-level directory (make help shows the rest):

    make mutex
'''

NO_RETURN = 'nothing notices a function that returns all the same'
ALIAS = 'nothing notices pointers to the same object'
ASSUMED = 'nothing notices an assumption that doesn\'t hold'
STACK = 'the use of the stack has no bound'
ATOMIC = 'an atomic operation, only for the places in EXCEPTIONS'

# The words of the code that stop the build, with the reason.
WORDS = {
    '_Noreturn': NO_RETURN,
    'noreturn': NO_RETURN,
    'restrict': ALIAS,
    '__restrict': ALIAS,
    '__restrict__': ALIAS,
    '__builtin_unreachable': ASSUMED,
    '__builtin_assume': ASSUMED,
    '__builtin_assume_aligned': ASSUMED,
    '__builtin_assume_separate_storage': ASSUMED,
    '__builtin_assume_dereferenceable': ASSUMED,
    '__assume': ASSUMED,
    'alloca': STACK,
    '__builtin_alloca': STACK,
    '__builtin_alloca_uninitialized': STACK,
    '__builtin_alloca_with_align': STACK,
    '__builtin_alloca_with_align_uninitialized': STACK,
    '_Atomic': ATOMIC,
    '_Generic': 'a review can\'t see which function is called',
    '_Pragma': 'it may change the options of the compiler',
}
WORD = re.compile(r'\b(?:%s|__(?:sync|atomic|c11_atomic|scoped_atomic)_\w+)\b'
                  % '|'.join(WORDS))

# The attributes that promise nothing about the behaviour of a function or the
# value of a pointer: any other one stops the build.
ATTRIBUTES = ('aligned', 'cold', 'format', 'noinline', 'packed', 'weak')
ATTRIBUTE = re.compile(r'\b__attribute(?:__)?\b')

# The pragmas that change nothing: the partitions are compiled with access to
# the floating-point environment.
PRAGMAS = ('STDC FENV_ACCESS ON',)
PRAGMA = re.compile(r'^[ \t]*#[ \t]*pragma[ \t]+([^\n]*)', re.M)

# int a[static 4]: the caller promises an array of at least 4 elements.
ARRAY_STATIC = re.compile(r'\[\s*(?:(?:const|volatile)\s+)*static\b')

# An inline function that isn't static may be called in another definition than
# the one that is read.
INLINE = re.compile(r'\b(?:inline|__inline|__inline__)\b')
STATIC = re.compile(r'\bstatic\b')
# What a declaration comes after (or a line of the preprocessor that the word
# is in), and what its specifiers come before.
BEFORE = re.compile(r'[;{}]|^[ \t]*#(?:[^\n]*\n)?', re.M)
AFTER = re.compile(r'[({;]|$')

# Where a construct is allowed all the same: the file, by its name in the source
# tree, and the constructs, by their word or by the start of the pragma.
EXCEPTIONS = {
    # The header of the C library, for applications that want it, and its test.
    'posix/include/stdnoreturn.h': ('_Noreturn', 'noreturn'),
    'tests/libc/P1/src/lang_test.c': ('noreturn',),
    # The lock of the RTC between two CPUs.
    'hypervisor/bsps/x86_64-qemu/vrtc.c': ('__atomic_test_and_set',
                                           '__atomic_clear'),
    # The barrier between the writes to the ring that the device reads.
    'syspart/components/virtio/virtio_network.c': ('__sync_synchronize',),
    # Two calls of sscanf() test a conversion that clang doesn't know.
    'tests/libc/P1/src/main.c': ('clang diagnostic',),
}

# The lines that a backslash at their end continues.
CONTINUED = re.compile(r'^(?:[^\n]*\\\n)+[^\n]*', re.M)
COMMENT = r'/\*.*?\*/|//[^\n]*'
TEXT = r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\''
HIDDEN = re.compile('(%s)|%s' % (COMMENT, TEXT), re.S)
INCLUDE = re.compile(
    r'^[ \t]*#[ \t]*include[ \t]*(?:"([^"\n]*)"|<([^>\n]*)>|(.*))', re.M)


def blank(text):
    """The text with only its line ends, so that the lines keep their
    numbers."""
    return re.sub(r'[^\n]', ' ', text)


def join(lines):
    """Continued lines as one line, as the compiler reads them, and empty lines
    after it for those that are missing."""
    return lines.replace('\\\n', ' ') + '\n' * lines.count('\\\n')


def specifiers_at(code, start, end):
    """The part of a declaration (or of the definition of a macro) around the
    word from start to end, up to what is declared."""
    first = 0
    for before in BEFORE.finditer(code, 0, start):
        first = before.end()
    line = code.rfind('\n', 0, start) + 1
    if code[line:start].lstrip().startswith('#'):
        first = line
    return code[first:AFTER.search(code, end).start()]


def problems_of(code):
    """The constructs of a file, as (position, construct, reason)."""
    for found in WORD.finditer(code):
        yield found.start(), found.group(), WORDS.get(found.group(), ATOMIC)
    for found in ARRAY_STATIC.finditer(code):
        yield (found.start(), '[static',
               'nothing notices an array with fewer elements')
    for found in PRAGMA.finditer(code):
        pragma = ' '.join(found.group(1).split())
        if pragma not in PRAGMAS:
            yield (found.start(), pragma,
                   'a pragma may change the options of the compiler')
    for found in INLINE.finditer(code):
        if not STATIC.search(specifiers_at(code, *found.span())):
            yield (found.start(), found.group(),
                   'an inline function has to be static')
    for found in ATTRIBUTE.finditer(code):
        for attribute in attributes_at(code, found.end()):
            if attribute not in ATTRIBUTES:
                yield (found.start(), '__attribute__((%s))' % attribute,
                       'not one of the attributes that promise nothing')


def attributes_at(code, position):
    """The names of the attributes in the two pairs of parentheses at a
    position, without their arguments and the underscores around them."""
    depth, names = 0, ''
    for c in code[position:]:
        if c == ')':
            depth -= 1
        if depth == 2 and c not in '()':
            names += c
        if c == '(':
            depth += 1
        elif depth == 0 and not c.isspace():
            break
    return [n.strip().strip('_') for n in names.split(',') if n.strip()]


def problems_in(path, root):
    """The messages about the constructs of a C file or of a header of the
    source tree root."""
    with open(path, encoding='utf-8', errors='replace') as f:
        text = CONTINUED.sub(lambda m: join(m.group()), f.read())
    # Without the comments and without what is in the strings.
    code = HIDDEN.sub(lambda m: blank(m.group()) if m.group(1)
                      else '"%s"' % blank(m.group()[2:]), text)
    name = os.path.relpath(path, root)
    return ['%s:%d: %s: %s' % (name, code.count('\n', 0, at) + 1, construct,
                               reason)
            for at, construct, reason in sorted(problems_of(code))
            if not construct.startswith(tuple(EXCEPTIONS.get(name, ())))]


# The licence that no file of the hypervisor may have: it holds only files with
# the BSD-2-Clause licence or that of POK (README.md, "Source tree").
GPL = 'GNU General Public License'
# What is between two words of a comment, also at the end of a line.
BETWEEN_WORDS = re.compile(r'[\s*#;/]+')


def licence_problems(path, root):
    """The message about a file with the GPL, if it is one."""
    with open(path, encoding='utf-8', errors='replace') as f:
        if GPL in BETWEEN_WORDS.sub(' ', f.read()):
            return ['%s: a file of the GPL in the hypervisor'
                    % os.path.relpath(path, root)]
    return []


class Sources:
    """The files of the source tree root that the build has read so far: each
    is looked at once."""

    def __init__(self, root):
        self.root = root
        self.files = {}
        self.found = {}

    def read(self, path):
        """The headers that a file includes, as (name, whether in quotes), and
        the messages about its constructs."""
        if path not in self.files:
            with open(path, encoding='utf-8', errors='replace') as f:
                text = CONTINUED.sub(lambda m: join(m.group()), f.read())
            # Without the comments; the strings stay for the names of headers.
            text = HIDDEN.sub(lambda m: blank(m.group()) if m.group(1)
                              else m.group(), text)
            code = HIDDEN.sub(lambda m: '"%s"' % blank(m.group()[2:]), text)
            name = os.path.relpath(path, self.root)
            problems = [(at, construct, reason)
                        for at, construct, reason in problems_of(code)
                        if not construct.startswith(
                            tuple(EXCEPTIONS.get(name, ())))]
            includes = []
            for m in INCLUDE.finditer(text):
                if m.group(3) is None:
                    includes.append((m.group(1) or m.group(2),
                                     m.group(1) is not None))
                else:
                    problems.append((m.start(), '#include ' + m.group(3),
                                     'the name of the header can\'t be read'))
            self.files[path] = includes, [
                '%s:%d: %s: %s' % (name, text.count('\n', 0, at) + 1,
                                   construct, reason)
                for at, construct, reason in sorted(problems)]
        return self.files[path]

    def find(self, name, directories):
        """The file that the name of a header stands for, or None: a header
        that only another configuration has."""
        key = name, directories
        if key not in self.found:
            paths = (os.path.join(d, name) for d in directories)
            self.found[key] = next((os.path.normpath(p) for p in paths
                                    if os.path.isfile(p)), None)
        return self.found[key]

    def check(self, source, directories, headers=()):
        """The messages about a C file that is compiled with the directories
        of headers (-I) and the headers before the source (-include), and
        about every header that it includes."""
        directories = tuple(os.path.abspath(d) for d in directories)
        # The compiler reports a file that is missing.
        waiting = [os.path.abspath(f) for f in (source,) + tuple(headers)
                   if os.path.isfile(f)]
        seen, messages = set(waiting), []
        while waiting:
            path = waiting.pop()
            includes, found = self.read(path)
            messages += found
            for name, quoted in includes:
                here = (os.path.dirname(path),) if quoted else ()
                header = self.find(name, here + directories)
                if header is not None and header not in seen:
                    seen.add(header)
                    waiting.append(header)
        return messages


# This module isn't run: whoever does it sees what it is for.
if __name__ == '__main__':
    asked = bool({'-h', '--help'}.intersection(sys.argv))
    print(HELP, end='', file=sys.stdout if asked else sys.stderr)
    sys.exit(0 if asked else 2)
