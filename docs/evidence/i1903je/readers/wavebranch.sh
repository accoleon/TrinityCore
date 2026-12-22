#!/bin/bash
# puts the wave branch (head + the two wave commits) in the tree and builds it
set -e
cd /home/accoleon/wowmidnight/stacks/active/i1903je/tree
git checkout -q -B slice/i1903je-wave-a slice/i1903je; git cherry-pick 72641bd8bdc e3ad68a0312 >/dev/null; git log --oneline -1
cd /home/accoleon/wowmidnight; nice -n 10 ./dev-loop.sh --stack i1903je 2>&1 | rg "error|revision|ready|FAILED" | tail -12
