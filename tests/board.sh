# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
# Distributed under the 2-clause BSD license (see the top-level Makefile).
#
# What the scripts that run the tests (run_test.sh, gdbserver/run_gdb_test.sh,
# hypervisor/run_hv_test.sh) need to know of the board and of the build. They
# read this file with "." after they have set
#   root   the top-level directory
#   bsp    the board
# It sets
#   qemu   how QEMU runs an image on the board (QEMU in the board's bsp.mk)
#   out    where make has built for it: OUT, which make gives, or else
#          build/<board>, with SANITIZE=1 build/<board>-sanitize and with
#          COVERAGE=1 build/<board>-coverage
#
# Modified by Kirill Brazhnikov, 2026-12-26: the directories of the new source
# tree.

qemu=$(sed -n 's/^QEMU := //p' "$root/jetos/bsps/$bsp/bsp.mk" 2> /dev/null)
if [ -z "$qemu" ]; then
    echo "$0: unknown board $bsp; use one of:" \
        "$(cd "$root/jetos/bsps" && echo *-*)" >&2
    exit 2
fi
if ! command -v "${qemu%% *}" > /dev/null; then
    echo "$0: ${qemu%% *} not found" >&2
    exit 2
fi

suffix=
[ "${SANITIZE:-0}" != 1 ] || suffix=-sanitize
[ "${COVERAGE:-0}" != 1 ] || suffix=-coverage
out=${OUT:-$root/build/$bsp$suffix}
