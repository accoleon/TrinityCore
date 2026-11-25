#!/usr/bin/env bash
# One worldserver console command per argument, in order, against slice-i1048 (item 1219's con.sh).
cd /home/accoleon/wowmidnight || exit 1
for c in "$@"; do
  echo "> $c"
  tools/observe/observe slice-i1048 console "$c" 2>&1 | tail -n 3
done
