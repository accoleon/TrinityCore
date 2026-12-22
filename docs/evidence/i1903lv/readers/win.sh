#!/bin/bash
# win.sh LABEL: one 60 s window on 1 (a,b) and 8 (c,d) dummies, then one 60 s window against six Thornclaw Gatherers
cd /home/accoleon/wowmidnight; O=tools/observe/observe; L=$1; S=/home/accoleon/wowmidnight-runtime/tmp-lv/win-$L.txt
echo "dummies $(date +%s%3N)" > $S
for x in a:1 b:1 c:8 d:8; do $O i1903lv console "bots dummies Brelgeif${x%:*} ${x#*:} 225982 3 64"; done
$O i1903lv wait --for 60 | tail -1; echo "dummies-end $(date +%s%3N)" >> $S
$O i1903lv wait --for 25 | tail -1
echo "group $(date +%s%3N)" >> $S
for x in a b c d; do $O i1903lv console "bots dummies Brelgeif$x 6 241813 3 64 100"; done
$O i1903lv wait --for 60 | tail -1; echo "group-end $(date +%s%3N)" >> $S; cat $S
