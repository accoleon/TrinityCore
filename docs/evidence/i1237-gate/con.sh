#!/usr/bin/env bash
# One worldserver console command per argument, in order, against i1237.
cd /home/accoleon/wowmidnight || exit 1
for c in "$@"; do
  echo "> $c"
  tools/observe/observe i1237 console "$c" 2>&1 | tail -n 3
done
