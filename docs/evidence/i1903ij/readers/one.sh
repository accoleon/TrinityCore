#!/bin/bash
# one.sh path.zst : unpack, extract, remove the unpacked copy
n=$(echo "$1" | sed 's#^\./##; s#/#_#; s#.sqlite.zst##'); d=/home/accoleon/wowmidnight-runtime/scratch-i1903ij
zstd -dq -f "/home/accoleon/wowmidnight-runtime/evidence/$1" -o $d/db/$n.sqlite && python3 $d/py/extract.py "$n" $d/db/$n.sqlite $d/out/$n.win.sqlite 2>&1 | tail -3; rm -f $d/db/$n.sqlite*
