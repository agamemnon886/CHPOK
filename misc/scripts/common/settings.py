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
# What several scripts have to know about the source tree.

import os
import sys

# The directory misc/scripts: the lines "from ... import ..." below look there
# for the other scripts, as #include does with the option -I of a C compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

HELP = '''\
Usage: the other scripts of misc/scripts use this file; it isn't run by itself.

It has what several scripts have to know about the source tree.
'''

# The top-level directory of the source tree. This file is in the directory
# misc/scripts/common there: each dirname() takes away the last part of a name.
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__)))))

# The name that stands for ROOT in the objects: in the names of the files that
# __FILE__ gives, and in the debug information. So the objects don't depend on
# the place of the source tree. GDB gets the real name from the GDB_commands of
# the build (set substitute-path).
MAPPED_ROOT = '/src'


# These lines run only if somebody starts this file, not if another script uses
# it.
if __name__ == '__main__':
    command_line.show_help(HELP)
