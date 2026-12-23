#!/bin/bash
# take.sh <which> <char> <label>
cd /home/accoleon/wowmidnight
L=stacks/active/i1378v/logs/worldserver/Server.log
bash /tmp/prep.sh stacks/active/i1378v/tree/docs/evidence/i1378-hunts/prey-hunt-$1.stage $2 || { echo PREP FAILED; exit 1; }
tools/observe/observe i1378v wait --log Server.log --grep "Prey hunt: $2 (turned in|lost the fight|no longer)|Prey hunt: $2 .*state is reset" --from boot --timeout 540 2>&1 | tail -2
sleep 8
./client.sh i1378v record stop --name $3 2>&1 | head -4
./client.sh i1378v exec cat /tmp/rec.start
