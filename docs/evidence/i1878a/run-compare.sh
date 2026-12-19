#!/bin/bash
# usage: run-compare.sh <old rev> <new rev> <BotAI|BotMgr> - compares the old <Name>.cpp with the new <Name>*.cpp/.h unit by unit
OLD=$1; NEW=$2; PFX=$3
P=src/server/game/Bots
T=$(mktemp -d); N=$(mktemp -d)
git show $OLD:$P/$PFX.cpp > $T/old.cpp
for f in $(git ls-tree --name-only $NEW $P/ | grep -E "$PFX[A-Za-z]*\.(cpp|h)\$" | grep -v TargetOrders | xargs -n1 basename); do git show $NEW:$P/$f > $N/$f; done
python3 "$(dirname "$0")/compare.py" $T/old.cpp $N $PFX ${PFX}Detail
