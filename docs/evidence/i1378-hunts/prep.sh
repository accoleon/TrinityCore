#!/bin/bash
# prep.sh <slice> <stagefile> <char> <quest> <zone>: stage, seed, launch, enter the world, start the recording, then send the
# character to the Hunt Table: the hunt's offer and the goal come after the record start, so the take opens at the table.
set -e
cd /home/accoleon/wowmidnight
S=$1 STAGE=$2 CHAR=$3 QUEST=$4 ZONE=$5
con() { tools/observe/observe "$S" console "$1" | tail -1; }
./client.sh $S close --wait 60 >/dev/null 2>&1 || true
tools/observe/observe $S wait --db "SELECT COUNT(*)=0 FROM characters WHERE account=1 AND online=1" --timeout 120 | tail -1
./stack.sh stage $S "$STAGE" > /tmp/stage-$S.out 2>&1 || true
# the reputation line counts as failed although the rank is set (read back below)
grep -q "^Stage .* done: " /tmp/stage-$S.out && ! grep -E "^L[0-9]+ fail" /tmp/stage-$S.out | grep -v " reputation " || { tail -20 /tmp/stage-$S.out; exit 1; }
tail -3 /tmp/stage-$S.out
con "prey info $CHAR" | grep -v "rank 0" || { echo "rank 0: no portal"; exit 1; }
./client.sh $S ui-seed --view close "$CHAR" 2>&1 | tail -3
C=stacks/active/$S/client/_retail_/Interface/AddOns/Blizzard_SharedXMLBase/Flags.lua
grep -q "local WTH_PICK_NAME = " "$C" 2>/dev/null || ./client.sh $S addon install --secure 2>&1 | tail -3
./client.sh $S launch --no-harness --character "$CHAR" --wait 400 2>&1 | tail -3
./client.sh $S screen --wait-for character-list --timeout 180 2>&1 | tail -2
./client.sh $S enter-world --wait 180 2>&1 | tail -3 ; [ ${PIPESTATUS[0]} = 0 ] || exit 1
./client.sh $S screen --wait-for in-world --timeout 300 2>&1 | tail -1
con "bots self on $CHAR"
./client.sh $S record start --codec hevc --fps 60 2>&1 | tail -3
# the server recomputes its offers once a minute, which ends the staged one
for try in 1 2 3; do
    con "prey offer $QUEST $ZONE"
    con "bots goal $CHAR prey"
    tools/observe/observe $S wait --log Server.log --grep "Prey hunt: $CHAR accepted quest $QUEST" --from boot --timeout 30 && exit 0
done
echo "the hunt was not taken"; exit 1
