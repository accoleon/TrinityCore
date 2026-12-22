#!/bin/bash
# wave.sh LETTER: six +24 parties of den-key24.stage, suffixes <LETTER>a..<LETTER>f. Run from the repository root.
set -euo pipefail
S=$PWD/stacks/active/i1903ki/tree/docs/evidence/i1903ea/den-key24.stage
for s in a b c d e f; do
    nice -n 10 ./stack.sh stage i1903ki "$S" --suffix "$1$s" 2>&1 | tail -1
done
