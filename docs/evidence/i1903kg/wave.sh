#!/bin/bash
# wave.sh LETTERS: stages six +24 keys a letter (suffixes xa..xf) one after another, each party taking the route's gathers whole
# (a wave branch's switch). Run from the repository root.
set -euo pipefail
S=$PWD/stacks/active/i1903kg/tree/docs/evidence/i1903ea/den-key24.stage
for ((i = 0; i < ${#1}; ++i)); do
    for s in a b c d e f; do
        nice -n 10 ./stack.sh stage i1903kg "$S" --suffix "${1:i:1}$s" 2>&1 | tail -1
        tools/observe/observe i1903kg console "bots dungeon gathers Viadok${1:i:1}$s route" | tail -1
        date +%T
    done
done
