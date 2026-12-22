#!/bin/bash
# wave.sh LETTER [route]: stages six +24 parties (suffixes LETTERa..LETTERf) from den-key24.stage; `route`: each takes the route's gathers whole. Run from the repository root.
set -euo pipefail
E=$PWD/stacks/active/i1903je/tree/docs/evidence/i1903je
for s in a b c d e f; do
    ./stack.sh stage i1903je "$E/den-key24.stage" --suffix "$1$s" | tail -1
    [ "${2:-}" = route ] && tools/observe/observe i1903je console "bots dungeon gathers Viadok$1$s route" | tail -1
    date +%T
done
