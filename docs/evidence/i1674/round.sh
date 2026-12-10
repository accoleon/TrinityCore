#!/bin/bash
# round.sh <tag> <suffix>: stage 25 new + 3 existing, print staged/auto counts
cd /home/accoleon/wowmidnight
E=stacks/active/i1674/tree/docs/evidence/i1674
python3 $E/gen-stage.py $2 25 Exa,Exb,Exc > $E/$1-$2.stage
./stack.sh stage i1674 $E/$1-$2.stage 2>&1 | tail -2
tools/observe/observe i1674 db "SELECT mode, COUNT(*) FROM character_bot_roster r JOIN characters c ON c.guid=r.guid WHERE c.name LIKE 'Rq$2%' OR c.name LIKE 'Ex_' GROUP BY mode"
