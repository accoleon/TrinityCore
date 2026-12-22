#!/bin/bash
# Stages the wave's six +24 parties a to f, run from the repository root.
set -uo pipefail
S=$PWD/stacks/active/i1903ja/tree/docs/evidence/i1903ea/den-key24.stage
for x in ja jb jc jd je jf; do
    nice -n 10 ./stack.sh stage i1903ja "$S" --suffix "$x" 2>&1 | tail -1
    echo "$(date +%s) $x staged rc=${PIPESTATUS[0]}"
done
