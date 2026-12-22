#!/bin/bash
n=$(echo "$1" | sed 's#^\./##; s#/#_#; s#.sqlite.zst##'); d=/home/accoleon/wowmidnight-runtime/scratch-i1903ij
zstd -dq -f "/home/accoleon/wowmidnight-runtime/evidence/$1" -o $d/db/$n.sqlite && python3 $d/py/p12.py "$n" $d/db/$n.sqlite 2>&1; rm -f $d/db/$n.sqlite*
