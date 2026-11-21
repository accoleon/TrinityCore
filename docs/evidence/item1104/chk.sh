#!/bin/bash
# chk.sh <map> <x y z> ; teleports the first online bot there, waits for it, prints bot name
cd /home/accoleon/wowmidnight; O(){ tools/observe/observe slice-i1104 "$@"; }
map=$1; shift
bot=Halsey
O console "bots teleport $bot $1 $2 $3 $map" >/dev/null 2>&1
for i in $(seq 1 15); do
  p=$(O console "bots position $bot" 2>&1 | head -1)
  echo "$p" | grep -q "online at .* map $map," && { echo $bot; exit 0; }
done
echo FAIL "$p" >&2; exit 1
