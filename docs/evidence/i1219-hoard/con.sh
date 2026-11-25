#!/usr/bin/env bash
# One worldserver console command per argument, in order, against i1219-hoard (item 1118's con.sh).
cd /home/accoleon/wowmidnight || exit 1
for c in "$@"; do
  echo "> $c"
  tools/observe/observe i1219-hoard console "$c" 2>&1 | tail -n 3
done
