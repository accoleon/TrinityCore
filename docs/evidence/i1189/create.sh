#!/usr/bin/env bash
# Create, stage, level 90 and spec the 45 bots (item 1235 create9.sh / level9.sh).
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for b in $TANKS; do $C "bots create $b 1 1 0"; done
for b in $HEALS; do $C "bots create $b 1 10 1"; done
g=0; for b in $MAGES; do $C "bots create $b 1 8 $g"; g=$((1-g)); done
for b in $ALL; do $C "bots mode $b staged" "bots goal $b none"; done
for b in $ALL; do $C "character level $b 90"; done
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1189 wait --for 5 >/dev/null; cd - >/dev/null
for b in $TANKS; do $C "bots spec $b 73"; done
for b in $HEALS; do $C "bots spec $b 270"; done
for b in $MAGES; do $C "bots spec $b 64"; done
