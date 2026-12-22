#!/bin/bash
# rd.sh LETTER RUN|max [SFX,...]: copy the slice's events, make the wave's pickle, run the readers
cd ~/wowmidnight-runtime/evidence/i1903je/work
L=/home/accoleon/wowmidnight/stacks/active/i1903je/logs/worldserver/bots-events.sqlite
rm -f db/je.sqlite*; nice -n 19 sqlite3 -readonly $L "VACUUM INTO '$PWD/db/je.sqlite'"
R=$2; [ $R = max ] && R=$(sqlite3 db/je.sqlite "select max(run_id) from event"); echo run $R
S=${3:-$1a,$1b,$1c,$1d,$1e,$1f}
./py mk.py $1.pkl db/je.sqlite $R $S
./py arrive.py $1.pkl; ./py hl.py $1.pkl > hl-$1.txt 2>&1; ./py gaps.py db/je.sqlite $R $1.pkl > gaps-$1.txt 2>&1; ./py deaths.py $1.pkl > deaths-$1.txt 2>&1
for r in tank unstruck healer; do ./py rd/$r.py ref.pkl $1.pkl > $r-$1.txt 2>&1; done
