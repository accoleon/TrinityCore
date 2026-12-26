#!/bin/bash
# seq.sh "ROUND KIND SECONDS [BOSS]" ...: rounds one after the other, each with its own place among the waves
cd /home/accoleon/wowmidnight-runtime/i1903vt-work
for x in "$@"; do set -- $x; python3 r/stage.py $1 $2 $1.stage; ../wave-slot.sh r/wave.sh $1 $PWD/$1.stage $3 $4 > $1.log 2>&1; done
