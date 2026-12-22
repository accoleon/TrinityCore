#!/bin/bash
# solos.sh SLICE ROUNDS SECONDS SMALL BOT... - each round gives every bot one large training dummy and SMALL small ones, up for the whole round
cd /home/accoleon/wowmidnight; S=$1; N=$2; E=$3; M=$4; shift 4
for ((i=0;i<N;i++)); do
 for b in "$@"; do tools/observe/observe $S console "bots dummies $b 1 225982 3 $E 5 400" >/dev/null; [ $M -gt 0 ] && tools/observe/observe $S console "bots dummies $b $M 225982 3 $E 5 15" >/dev/null; done
 echo "round $i x$((M+1)) given $(date +%s)"; tools/observe/observe $S wait --for $((E+15)) >/dev/null; done
