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
# What every script does with -h, --help and a call without arguments: it shows
# what it is for and how to run it.

import sys


# Ends the program with the help of a script, if the script was started with -h
# or --help, or without any argument. If not, the script goes on.
#
# sys.exit() ends the program, as exit() does in C. Its number tells the caller
# (the shell or make) how it went: 0 means well. A call without arguments is a
# mistake: the help then goes to the error output, and the number is 2.
#
#   text    the help of the script
def show_help_if_asked(text):
    # sys.argv is the argv of main() in C. Its first element is the name of the
    # script: the arguments are all those after it.
    arguments = sys.argv[1:]

    if '-h' in arguments or '--help' in arguments:
        sys.stdout.write(text)
        sys.exit(0)

    if len(arguments) == 0:
        sys.stderr.write(text)
        sys.exit(2)


# Ends the program with the help of a file that only has functions for other
# scripts, whatever arguments it was started with.
#
#   text    the help of the file
def show_help(text):
    show_help_if_asked(text)
    sys.stderr.write(text)
    sys.exit(2)


HELP = '''\
Usage: the other scripts of misc/scripts use this file; it isn't run by itself.

It shows the help of a script that is started with -h, with --help or without
arguments.
'''

# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    show_help(HELP)
