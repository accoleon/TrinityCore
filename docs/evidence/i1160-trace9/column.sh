#!/bin/bash
# column.sh SLICE X Y : the vmap surfaces at (X, Y) from z 101 down to 84 (walkprobe from just under each hit)
S=$1; X=$2; Y=$3; T=98.0; out=""
for i in $(seq 1 8); do
  h=$(/home/accoleon/wowmidnight/tools/observe/observe $S console "bots walkprobe Doortest $X $Y $T" | grep -o 'vmap=[-0-9.inf]*' | head -1 | cut -d= -f2)
  [[ -z "$h" || "$h" == "-inf" ]] && break
  out="$out $h"
  awk -v h="$h" 'BEGIN{exit !(h<86)}' && break
  T=$(awk -v h="$h" 'BEGIN{printf "%.2f", h-0.05}')
done
echo "$X $Y$out"
