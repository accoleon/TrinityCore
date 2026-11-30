#!/usr/bin/env bash
# Create, stage, level 90 and spec the 45 bots (item 1244 create9.sh / level9.sh recipes).
D=$(dirname "$0"); C=$D/con.sh; . $D/parties9.sh
for b in $TANKS; do $C "bots create $b 1 1 0"; done
for b in $HEALS; do $C "bots create $b 1 2 1"; done
g=0; for b in $MAGES; do $C "bots create $b 1 8 $g"; g=$((1-g)); done
for b in $ALL9; do $C "bots mode $b staged" "bots goal $b none"; done
