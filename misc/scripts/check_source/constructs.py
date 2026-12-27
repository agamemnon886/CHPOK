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
# Looks for constructs of C that the code of JetOS and of the hypervisor may not
# use. The build runs this check for every C file that is compiled into a
# library or an image, and for every header that such a file includes. If it
# finds a forbidden construct, the build stops.
#
# Why they are forbidden: most of them promise the compiler something that
# nothing checks. For example, "restrict" promises that two pointers never point
# to the same object, and "_Noreturn" that a function never returns. If the
# promise is broken, the behaviour of the program is undefined, and no warning,
# no trap and no test has to show it. The others change the options of the
# compiler for a part of the code (#pragma) or hide which function is called
# (_Generic).
#
# The compiler itself reports arrays of variable length (-Wvla), __DATE__ and
# __TIME__ (-Wdate-time) and the attributes of C23 (-pedantic-errors), so this
# file doesn't look for them.
#
# problems_in() checks one file, in these steps:
#
#   join_lines()                  makes one line of the lines that end with a
#                                 backslash
#   hide_comments_and_strings()   replaces them by spaces: a forbidden word does
#                                 no harm there
#   find_words()                  looks for the words of the table WORDS
#   find_static_arrays()          ... for int a[static 4]
#   find_pragmas()                ... for #pragma
#   find_inline()                 ... for inline without static
#   find_attributes()             ... for __attribute__((...))
#
# and makes a message of each construct that EXCEPTIONS doesn't allow there.
#
# licence_problems() is a check of its own: no file of the hypervisor may be
# under the GPL.
#
# check() does both for all files that some objects are made of: files_of()
# reads their names from the files .d, which the compiler writes next to the
# objects.
#
# Modified by Kirill Brazhnikov, 2026-12-25: it shows with -h and --help, and
# when it is run, what it is for.
#
# Modified by Kirill Brazhnikov, 2026-12-26: problems_in() looks at one file:
# toolchain.py knows from the compiler which files were read. licence_problems()
# finds a file that the hypervisor may not have; moved from misc/constructs.py;
# the comments name the files by their new places; written anew in simple steps
# with comments, for readers who know C better than Python; it leaves no
# compiled scripts (__pycache__) in the source tree; tests/libc/P1/src/main.c
# needs no exception any more.
#
# Modified by Kirill Brazhnikov, 2026-12-27: it can be started as a command,
# with the files .d of some objects: check() and files_of() were in
# toolchain.py.

import os
import re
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
Usage: python3 misc/scripts/check_source/constructs.py [--hypervisor] FILE.d...
       python3 misc/scripts/check_source/constructs.py -h | --help

Looks for the constructs of C that JetOS doesn't use, in the sources and headers
of some objects, as the build does for every library and every image. See
"Building" in README.md.

  FILE.d         names the source and the headers of an object. The compiler
                 writes this file next to the object
  --hypervisor   the objects belong to the hypervisor: none of the files may be
                 under the GPL
  -h, --help     show this help

How to run it, from the top-level directory, for an object of make mutex:

    python3 misc/scripts/check_source/constructs.py \\
        build/x86_64-qemu/jetos/kernel/core/thread.d

Exit status: 0 if all is well, 1 if the code has such a construct or a file has
the GPL (the messages say where), 2 if nothing was checked.
'''


# ----------------------------------------------------------------------------
# What is forbidden, and what is allowed
# ----------------------------------------------------------------------------

# The reasons that the messages give.
NO_RETURN = 'nothing notices a function that returns all the same'
ALIAS = 'nothing notices pointers to the same object'
ASSUMED = 'nothing notices an assumption that doesn\'t hold'
STACK = 'the use of the stack has no bound'
ATOMIC = 'an atomic operation, only for the places in EXCEPTIONS'

# The forbidden words. The table gives the reason for each word.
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

# The atomic operations of the compiler are forbidden too. Their names start
# with one of these, for example __sync_synchronize() or __atomic_load_n().
ATOMIC_STARTS = ('__sync_', '__atomic_', '__c11_atomic_', '__scoped_atomic_')

# The attributes that are allowed: they promise nothing about the behaviour of a
# function or the value of a pointer. Any other attribute stops the build.
ATTRIBUTES = ('aligned', 'cold', 'format', 'noinline', 'packed', 'weak')

# The pragmas that are allowed. This one changes nothing: the partitions are
# compiled with access to the floating-point environment anyway.
PRAGMAS = ('STDC FENV_ACCESS ON',)

# The files that may have a construct all the same. The table gives, for the
# name of a file in the source tree, how the allowed constructs start.
EXCEPTIONS = {
    # The header of the C library, for applications that want it, and its test.
    'jetos/libs/include/posix/stdnoreturn.h': ('_Noreturn', 'noreturn'),
    'tests/libc/P1/src/lang_test.c': ('noreturn',),
    # The lock of the RTC between two CPUs.
    'hypervisor/bsps/x86_64-qemu/src/vrtc.c': ('__atomic_test_and_set',
                                               '__atomic_clear'),
    # The barrier between the writes to the ring that the device reads.
    'jetos/syspart/components/virtio/virtio_network.c': ('__sync_synchronize',),
}

# The licence that no file of the hypervisor may have: it holds only files with
# the BSD-2-Clause licence or that of POK (README.md, "Source tree").
GPL = 'GNU General Public License'


# ----------------------------------------------------------------------------
# What a text is searched for
# ----------------------------------------------------------------------------
#
# These are regular expressions: patterns that a text is searched for.
# misc/scripts/README explains their signs.

# A word: letters, digits and the character _.
# Example: __builtin_assume
WORD = re.compile(r'\w+')

# The start of a comment or of a string: one of  /*  //  "  '
START = re.compile(r'/\*|//|"|\'')

# "static" in the brackets of an array.
# Examples: [static 4]  [const static 4]
STATIC_ARRAY = re.compile(r'\[\s*((const|volatile)\s+)*static\b')

# A line with a pragma. The last part in parentheses is the text after the word
# "pragma".
# Example: #pragma STDC FENV_ACCESS ON
PRAGMA = re.compile(r'^[ \t]*#[ \t]*pragma[ \t]+([^\n]*)', re.MULTILINE)

# A piece of the code with at most one declaration: a line of the preprocessor
# from its # on, or else the code up to the next ; or { or } or #.
# Examples: #include <stdint.h>  static inline int next(int x)
PIECE = re.compile(r'#[^\n]*|[^;{}#]+')

# The word that makes a function inline, in its three forms.
INLINE = re.compile(r'\b(inline|__inline|__inline__)\b')

# The word that an inline function has to have too.
STATIC = re.compile(r'\bstatic\b')

# The word before the attributes of a declaration, in its two forms.
# Example: __attribute__ in  __attribute__((aligned(8)))
ATTRIBUTE = re.compile(r'\b(__attribute__|__attribute)\b')


# ----------------------------------------------------------------------------
# Preparing the text of a file
# ----------------------------------------------------------------------------

# Joins each line that ends with a backslash with the next line, as the compiler
# does. For each line that is lost by this, an empty line is added, so that all
# lines after it keep their numbers.
#
#   text      the text of a file
#   returns   the text with the joined lines; its last line is always complete
def join_lines(text):
    # The parts of the new text. They are put together at the end.
    parts = []
    # How many lines have been lost since the last line without a backslash.
    lost = 0
    for line in text.split('\n'):
        if line.endswith('\\'):
            # line[:-1] is the line without its last character, the backslash.
            parts.append(line[:-1] + ' ')
            lost = lost + 1
        else:
            parts.append(line + '\n')
            # An empty line for each one that was lost.
            parts.append('\n' * lost)
            lost = 0
    return ''.join(parts)


# Makes spaces of a text. Only the ends of its lines stay, so that the lines
# after it keep their numbers.
def blank(text):
    # [^\n] is every character but the end of a line.
    return re.sub(r'[^\n]', ' ', text)


# Finds the end of a string or of a character constant.
#
#   text      the text of a file
#   start     the place of the first quote, " or '
#   returns   the place after the last quote; or 0 if the line ends before it:
#             then the first one is only an apostrophe, as in "#error don't"
def end_of_string(text, start):
    # The string ends with the same character that it starts with.
    quote = text[start]
    position = start + 1
    while text[position] != quote:
        if text[position] == '\n':
            return 0
        if text[position] == '\\':
            # A backslash and the character after it belong together: the
            # quote in \" doesn't end the string.
            position = position + 2
        else:
            position = position + 1
    return position + 1


# Replaces the comments, and what stands in strings, by spaces.
#
#   text      the text of a file, as join_lines() returns it
#   returns   the code; every character has the same place as in the text
def hide_comments_and_strings(text):
    # The parts of the new text. They are put together at the end.
    parts = []
    # Everything before this place is done.
    position = 0
    while True:
        # Look for the next comment or string.
        found = START.search(text, position)
        if found is None:
            # There is none any more: the rest is code.
            parts.append(text[position:])
            return ''.join(parts)

        # The code before it stays as it is.
        start = found.start()
        parts.append(text[position:start])

        if found.group() == '/*':
            # A comment: it goes on up to the next */ (there is one, or the
            # compiler would have stopped the build before).
            position = text.index('*/', start + 2) + 2
            parts.append(blank(text[start:position]))
        elif found.group() == '//':
            # A comment: it goes on up to the end of the line.
            position = text.index('\n', start)
            parts.append(blank(text[start:position]))
        else:
            position = end_of_string(text, start)
            if position == 0:
                # Only an apostrophe: it stays, and the code goes on after it.
                position = start + 1
                parts.append(text[start])
            else:
                # A string: its two quotes stay, what is between them goes.
                inside = text[start + 1:position - 1]
                parts.append('"' + blank(inside) + '"')


# ----------------------------------------------------------------------------
# Looking for the constructs
# ----------------------------------------------------------------------------
#
# Each function find_...() looks for one kind of construct in the code of a
# file, and adds a Problem to the list "problems" for each one that it finds.
#
# PATTERN.finditer(code) finds one place after the other. For each of them,
# found.start() is the place, and found.group() the text that was found there.

# A construct that was found, like a struct in C.
class Problem:
    def __init__(self, position, construct, reason):
        self.position = position        # its place in the code
        self.construct = construct      # its word, as the message shows it
        self.reason = reason            # why the code may not use it


# Looks for the forbidden words.
def find_words(code, problems):
    for found in WORD.finditer(code):
        word = found.group()
        if word in WORDS:
            # A word of the table, which also has the reason.
            problems.append(Problem(found.start(), word, WORDS[word]))
        elif word.startswith(ATOMIC_STARTS):
            # An atomic operation: its name starts with one of these texts.
            problems.append(Problem(found.start(), word, ATOMIC))


# Looks for a parameter like int a[static 4]: it promises that the caller always
# gives an array with at least 4 elements.
def find_static_arrays(code, problems):
    for found in STATIC_ARRAY.finditer(code):
        problems.append(Problem(found.start(), '[static',
                                'nothing notices an array with fewer elements'))


# Looks for pragmas that aren't in PRAGMAS.
def find_pragmas(code, problems):
    for found in PRAGMA.finditer(code):
        # group(1) is the part of the pattern in parentheses: the text after the
        # word "pragma". split() and join() leave one space between two words.
        pragma = ' '.join(found.group(1).split())
        if pragma not in PRAGMAS:
            problems.append(Problem(found.start(), pragma,
                                    'a pragma may change the options of the '
                                    'compiler'))


# Looks for inline functions that aren't static: a call of such a function may
# run another definition than the one that is read.
def find_inline(code, problems):
    # Take one declaration after the other.
    for piece in PIECE.finditer(code):
        text = piece.group()
        for found in INLINE.finditer(text):
            # "static" may stand before "inline" or after it, but before the
            # parameters of the function: look for it up to the next "(".
            end = text.find('(', found.end())
            if end == -1:
                # There is none: look for it in the whole piece.
                end = len(text)
            if STATIC.search(text, 0, end) is None:
                problems.append(Problem(piece.start() + found.start(),
                                        found.group(),
                                        'an inline function has to be static'))


# Looks for attributes that aren't in ATTRIBUTES.
def find_attributes(code, problems):
    for found in ATTRIBUTE.finditer(code):
        # The names stand after the word: __attribute__((aligned(8), packed))
        for name in attribute_names(code, found.end()):
            if name not in ATTRIBUTES:
                problems.append(Problem(found.start(),
                                        '__attribute__((' + name + '))',
                                        'not one of the attributes that '
                                        'promise nothing'))


# Finds the names of the attributes in __attribute__((...)).
# Example: "((aligned(8), __packed__))" gives the list "aligned", "packed".
#
#   code      the code of a file
#   start     the place after the word __attribute__
#   returns   the list of the names
def attribute_names(code, start):
    # How many parentheses are open at the current character. The names stand
    # where two are open; their arguments, as in aligned(8), are deeper.
    depth = 0
    # What stands directly between the two pairs of parentheses.
    inside = ''
    for character in code[start:]:
        if character == '(':
            depth = depth + 1
        elif character == ')':
            depth = depth - 1
        elif depth == 2:
            inside = inside + character

        # No parenthesis is open any more: the attribute ends here.
        if depth == 0 and not character.isspace():
            break

    # Split the text at its commas. Each part is a name.
    names = []
    for part in inside.split(','):
        # Take away the spaces around it.
        name = part.strip()
        if name != '':
            # Take away the underscores around it: __packed__ is packed.
            names.append(name.strip('_'))
    return names


# ----------------------------------------------------------------------------
# Checking a file
# ----------------------------------------------------------------------------

# Says whether a file may have a construct all the same.
#
#   name        the name of the file in the source tree
#   construct   the construct, as in Problem
#   returns     True if EXCEPTIONS allows it
def is_allowed(name, construct):
    if name not in EXCEPTIONS:
        return False
    # The construct has to start with one of the texts that the table gives.
    return construct.startswith(EXCEPTIONS[name])


# What the problems are sorted by: their place in the code, and at the same
# place the text of the construct. The function sort() calls it for each
# problem (qsort() of C has a function that compares two elements instead).
def order_of(problem):
    return (problem.position, problem.construct)


# Reads a text file. A byte that isn't valid UTF-8 doesn't matter here: it
# becomes the character for an unknown one.
def read_file(path):
    with open(path, encoding='utf-8', errors='replace') as file:
        return file.read()


# Looks for forbidden constructs in a C file or a header.
#
#   path      the name of the file
#   root      the top-level directory of the source tree
#   returns   the messages, one for each construct; an empty list if all is well
def problems_in(path, root):
    # Read the file, and leave only its code.
    text = join_lines(read_file(path))
    code = hide_comments_and_strings(text)

    # Look for the constructs, one kind after the other.
    problems = []
    find_words(code, problems)
    find_static_arrays(code, problems)
    find_pragmas(code, problems)
    find_inline(code, problems)
    find_attributes(code, problems)
    problems.sort(key=order_of)

    # The name of the file in the source tree, such as jetos/kernel/core/cons.c.
    name = os.path.relpath(path, root)

    # Make a message of each one.
    messages = []
    for problem in problems:
        if not is_allowed(name, problem.construct):
            # Count the ends of lines before it: line 1 has none.
            line = code.count('\n', 0, problem.position) + 1
            messages.append('%s:%d: %s: %s' % (name, line, problem.construct,
                                               problem.reason))
    return messages


# Looks for the GPL in a file of the hypervisor.
#
#   path      the name of the file
#   root      the top-level directory of the source tree
#   returns   a list with one message if the file has the GPL, or an empty list
def licence_problems(path, root):
    text = read_file(path)

    # The name of the licence may go on in the next line of a comment. So take
    # away the signs that a line of a comment can start with, ...
    for sign in '*#;/':
        text = text.replace(sign, ' ')
    # ... and leave exactly one space between two words.
    text = ' '.join(text.split())

    if GPL in text:
        return [os.path.relpath(path, root) +
                ': a file of the GPL in the hypervisor']
    return []


# ----------------------------------------------------------------------------
# Checking the files that objects are made of
# ----------------------------------------------------------------------------

# Returns the names of the files that an object is made of: its source and the
# headers. The compiler has written them into the file .d next to the object, as
# a rule for make:
#
#   x.o: x.c a.h \
#     b.h
#
# (Rules without a command for each header follow.)
#
#   path      the name of the file .d
#   returns   the list of the names
def files_of(path):
    with open(path, encoding='utf-8') as file:
        text = file.read()
    # A line that ends with a backslash goes on in the next one.
    text = text.replace('\\\n', ' ')
    rule = text.split('\n')[0]
    # What is after the first colon. split() without an argument splits a text
    # at its spaces.
    names = rule.split(':', 1)[1]
    return names.split()


# Checks all files that some objects are made of.
#
#   paths        the names of the files .d of the objects
#   hypervisor   whether the objects belong to the hypervisor
#   returns      the messages: an empty list if all is well
def check(paths, hypervisor):
    # Several objects include the same header: a set has it only once.
    names = set()
    for path in paths:
        names.update(files_of(path))

    messages = []
    for name in sorted(names):
        if name.endswith('.c') or name.endswith('.h'):
            messages.extend(problems_in(name, settings.ROOT))
    if hypervisor:
        for name in sorted(names):
            messages.extend(licence_problems(name, settings.ROOT))
    return messages


# ----------------------------------------------------------------------------
# The start
# ----------------------------------------------------------------------------

# Checks the files of some objects, as HELP says.
#
#   arguments    the words after the name of the script
#   returns      the exit status
def main(arguments):
    hypervisor = False
    paths = []
    problem = None
    for argument in arguments:
        if argument == '--hypervisor':
            hypervisor = True
        elif argument.startswith('-'):
            problem = 'unknown option %s' % argument
        else:
            paths.append(argument)

    if problem is None and len(paths) == 0:
        problem = 'no file .d: which objects?'
    if problem is not None:
        sys.stderr.write('constructs: %s (see '
                         'misc/scripts/check_source/constructs.py --help)\n'
                         % problem)
        return 2

    try:
        messages = check(paths, hypervisor)
    except OSError as error:
        # A file can't be read.
        sys.stderr.write('constructs: %s\n' % error)
        return 2
    if len(messages) > 0:
        sys.stderr.write('constructs that the code doesn\'t use '
                         '(misc/scripts/check_source/constructs.py):\n')
        for message in messages:
            sys.stderr.write(message + '\n')
        return 1
    return 0


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    sys.exit(main(sys.argv[1:]))
