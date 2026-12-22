#!/bin/bash
# rd.sh NAME RUN|max SFX,...: copies the slice's events once, makes the wave's pickle
cd /home/accoleon/wowmidnight-runtime/evidence/i1903jw/work; mkdir -p db
L=/home/accoleon/wowmidnight/stacks/active/i1903jw/logs/worldserver/bots-events.sqlite
rm -f db/jw.sqlite*; nice -n 19 sqlite3 -readonly $L "VACUUM INTO '$PWD/db/jw.sqlite'"
R=$2; [ $R = max ] && R=$(sqlite3 db/jw.sqlite "select max(run_id) from event"); echo run $R
./py mk.py $1.pkl db/jw.sqlite $R $3
