#!/bin/bash
# all.sh DB RUN OUTDIR: the reader outputs of one wave.
D=$1; R=$2; O=$3; H=$(cd "$(dirname "$0")" && pwd); I=$H/../../i1903iy/readers; P=/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos; export PYTHONDONTWRITEBYTECODE=1; mkdir -p "$O"
IDS=$(sqlite3 "$D" "select group_concat(id) from encounter where run_id=$R and name='Sentinel of Winter' and opened_ms<ended_ms-30000")
nice -n 19 python3 $I/counts.py "$D" $R > $O/counts.txt
nice -n 19 python3 $I/deaths.py "$D" $R "Sentinel of Winter" | cut -c1-600 > $O/deaths.txt
nice -n 19 python3 $I/abilities.py $P "$D" $R > $O/abilities.txt
nice -n 19 python3 $I/cores.py $P "$D" $R > $O/cores.txt
nice -n 19 python3 $H/storm.py "$D" $R $IDS > $O/storm.txt
nice -n 19 python3 $H/place.py "$D" $R $IDS > $O/place.txt
nice -n 19 python3 $H/torment.py $P "$D" $R $IDS > $O/torment.txt
nice -n 19 python3 $H/phases.py $P/pos_24.json "$D" $R $IDS > $O/phases.txt
nice -n 19 python3 $H/mana.py $P/pos_24.json "$D" $R $IDS > $O/mana.txt
nice -n 19 python3 $H/healing.py $P/pos_24.json "$D" $R $IDS > $O/healing.txt
python3 $H/dps.py "$D" "Sentinel of Winter" > $O/dps.txt
