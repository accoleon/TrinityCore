#!/bin/bash
# wave.sh LETTERS [route]: stages six +24 parties a letter (suffixes xa..xf) from den-key24.stage; `route`: each takes the route's gathers whole. Run from the repository root.
set -euo pipefail
S=${STAGE:-$PWD/stacks/active/i1903jo/tree/docs/evidence/i1903ea/den-key24.stage}
for ((i = 0; i < ${#1}; ++i)); do
    for s in a b c d e f; do
        ./stack.sh stage i1903jo "$S" --suffix "${1:i:1}$s" | tail -1
        [ "${2:-}" = route ] && tools/observe/observe i1903jo console "bots dungeon gathers Viadok${1:i:1}$s route" | tail -1
        date +%T
    done
done
