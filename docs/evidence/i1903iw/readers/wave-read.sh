#!/bin/bash
# wave-read.sh LETTER RUN [SFX,...]: copy the slice's events, make the wave's pickle and run the readers
cd ~/wowmidnight-runtime/evidence/i1903iw/work
L=/home/accoleon/wowmidnight/stacks/active/i1903iw/logs/worldserver/bots-events.sqlite
rm -f db/iw.sqlite*; nice -n 19 sqlite3 -readonly $L "VACUUM INTO '$PWD/db/iw.sqlite'"
S=${3:-$1a,$1b,$1c,$1d,$1e,$1f}
./py mk.py $1.pkl db/iw.sqlite $2 $S
for r in tank unstruck swings healer; do ./py rd/$r.py ref.pkl $1.pkl > $r-$1.txt 2>&1; done
./py rd/draw.py $1.pkl > draw-$1.txt; ./py rd/firstwake.py x 0 $1.pkl > wake-$1.txt
./py rd/effigy.py $1.pkl > effigy-$1.txt 2>&1
