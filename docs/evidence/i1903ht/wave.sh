#!/bin/bash
# wave.sh LETTER: stages six +24 parties (suffixes LETTERa..LETTERf) from den-key24.stage, each bounded at 11 creatures a gather. Run from the repository root.
set -euo pipefail
E=$PWD/stacks/active/i1903ht/tree/docs/evidence/i1903ht
for s in a b c d e f; do
    ./stack.sh stage i1903ht "$E/den-key24.stage" --suffix "$1$s" | tail -1
    tools/observe/observe i1903ht console "bots dungeon gathermax Viadok$1$s 11" | tail -1
    date +%T
done
