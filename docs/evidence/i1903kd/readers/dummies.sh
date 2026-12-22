#!/bin/bash
# dummies.sh SLICE ROUNDS SECONDS BOT... - each round gives every bot one large and three small training dummies (the shape of Loa Speaker Nanea with her
# totems), the large one alive for the whole round; the next round starts when the dummies have gone and the bots have rested 15 s
cd /home/accoleon/wowmidnight; S=$1; N=$2; E=$3; shift 3
for ((i=0;i<N;i++)); do
 for b in "$@"; do tools/observe/observe $S console "bots dummies $b 1 225982 3 $E 10 400" | grep -c health | sed "s/^/round $i $b large /"; tools/observe/observe $S console "bots dummies $b 3 225982 3 $E 10 6" | grep -c health | sed "s/^/round $i $b small /"; done
 tools/observe/observe $S wait --for $((E+15)) >/dev/null; done; date +%s
