#!/bin/bash
# wave.sh LEVEL LETTERS [route]: stages six keys of LEVEL (20|24) a letter (suffixes xa..xf) one after another; `route`: each takes the route's gathers whole
# (a wave branch's switch). The carry stays on, the code default. Run from the repository root.
set -euo pipefail
S=$PWD/stacks/active/i1903jw/tree/docs/evidence/i1903ea/den-key$1.stage
for ((i = 0; i < ${#2}; ++i)); do
    for s in a b c d e f; do
        nice -n 10 ./stack.sh stage i1903jw "$S" --suffix "${2:i:1}$s" 2>&1 | tail -1
        [ "${3:-}" = route ] && tools/observe/observe i1903jw console "bots dungeon gathers Viadok${2:i:1}$s route" | tail -1
        date +%T
    done
done
