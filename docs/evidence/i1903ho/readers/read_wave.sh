#!/bin/bash
# writes one wave's outputs: read_wave.sh <label> <env file> [names json]
W=/home/accoleon/wowmidnight-runtime/evidence/i1903ho/work; cd $W/readers; export SETS="$(cat $2)"; [ -n "$3" ] && export NAMES=$3
O=$W/out/$1; r() { nice -n 19 python3 "$@"; }
r wave1903hg.py > $O-parties.txt; r deaths.py | cut -c1-420 > $O-deaths.txt; r ../pulv_tank.py > $O-pulverize-tank.txt; r ../tanktomb.py | cut -c1-420 > $O-tank-tombs.txt
r ../lock.py | cut -c1-900 > $O-tank-last-seconds.txt; r ../runback.py > $O-runback.txt; r ../p21.py | cut -c1-300 > $O-pull21.txt; r ../gap.py > $O-gap.txt
