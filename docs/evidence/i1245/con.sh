#!/usr/bin/env bash
# One worldserver console command per argument, in order, against slice-i1245.
cd /home/accoleon/wowmidnight || exit 1
for c in "$@"; do
  echo "> $c"
  tools/observe/observe slice-i1245 console "$c" 2>&1 | tail -n 3
done
