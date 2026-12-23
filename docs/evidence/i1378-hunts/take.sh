#!/bin/bash
# take.sh <slice> <normal|hard|nightmare> <char> <quest> <zone> <label>: one take from the Hunt Table to the taken reward in the Sanctum.
# normal: Huntmagef 91116 1; hard: Huntmonkb 91244 1; nightmare: Huntpalb 91237 2. Then fin.py <slice> <char> <label>.
cd /home/accoleon/wowmidnight
S=$1
bash stacks/active/$S/tree/docs/evidence/i1378-hunts/prep.sh $S stacks/active/$S/tree/docs/evidence/i1378-hunts/prey-hunt-$2.stage $3 $4 $5 || { echo PREP FAILED; exit 1; }
for i in 1 2 3; do      # one wait lasts 9 minutes at most
    tools/observe/observe $S wait --log Server.log --grep "Prey hunt: $3 (turned in|dropped|no longer)" --from boot --timeout 540 2>&1 | tail -2
    [ ${PIPESTATUS[0]} = 0 ] && break
done
# the character stays before the table and takes no other hunt while the chat and the toasts of the reward show
tools/observe/observe $S console "bots goal $3 none" | tail -1
sleep 20
./client.sh $S record stop --name $6 2>&1 | head -4
./client.sh $S exec cat /tmp/rec.start
