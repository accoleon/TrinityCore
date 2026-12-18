#!/bin/bash
# usage: run-compare.sh [old rev] [new rev] - compares BotDungeonMgr.cpp at the old rev with the BotDungeonMgr*.cpp/.h at the new rev
OLD=${1:-7fd6b89252}; NEW=${2:-1218d715fc}
P=src/server/game/Bots
T=$(mktemp -d); N=$(mktemp -d)
git show $OLD:$P/BotDungeonMgr.cpp > $T/old.cpp
for f in $(git ls-tree --name-only $NEW $P/ | grep -E 'BotDungeonMgr[A-Za-z]*\.(cpp|h)$' | xargs -n1 basename); do git show $NEW:$P/$f > $N/$f; done
python3 "$(dirname "$0")/compare.py" $T/old.cpp $N
