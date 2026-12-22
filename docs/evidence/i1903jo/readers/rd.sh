#!/bin/bash
# rd.sh NAME RUN|max SFX,...: copies the slice's events once, makes the wave's pickle
cd ~/wowmidnight-runtime/evidence/i1903jo/work; mkdir -p db
L=/home/accoleon/wowmidnight/stacks/active/i1903jo/logs/worldserver/bots-events.sqlite
rm -f db/jo.sqlite*; nice -n 19 sqlite3 -readonly $L "VACUUM INTO '$PWD/db/jo.sqlite'"
R=$2; [ $R = max ] && R=$(sqlite3 db/jo.sqlite "select max(run_id) from event"); echo run $R
./py mk.py $1.pkl db/jo.sqlite $R $3
