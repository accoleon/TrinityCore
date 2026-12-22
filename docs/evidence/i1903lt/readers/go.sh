#!/bin/bash
# go.sh LABEL: dummies for the eight copies, 60 s, then the start stamp in LABEL.start
cd /home/accoleon/wowmidnight; O=/home/accoleon/wowmidnight-runtime/evidence/i1903lt
for b in Kedrel Braev; do for c in a b; do for p in "a 1" "h 8"; do set -- $p; tools/observe/observe i1903lt console "bots dummies $b$1$c $2 225982 3 75 0" 2>&1 | tail -1 | cut -c1-140; done; done; done
date +%s%3N
