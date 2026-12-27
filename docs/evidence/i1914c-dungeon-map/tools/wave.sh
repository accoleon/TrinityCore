#!/bin/bash
# wave.sh SLICE OUT [mplus-run options]: a measured set of 250 s with the preloaded sampler over its first 420 s of keys and each thread's processor time a second
set -o pipefail
# no compile of this run beside the wave: its builders stand still until the end
for b in wow-i1914c-builder wow-i1914d-builder; do docker pause $b; done; trap 'for b in wow-i1914c-builder wow-i1914d-builder; do docker unpause $b; done' EXIT
W=/home/accoleon/wowmidnight-runtime/i1914c-work; S=$1; OUT=$2; shift 2; mkdir -p "$OUT"; cd /home/accoleon/wowmidnight
L=stacks/active/$S/logs/worldserver
rm -f "$OUT/cpu.txt.stop" $L/prof.*; python3 $W/prof/cpu.py wow-$S-worldserver "$OUT/cpu.txt" & 
( until grep -aqs " staging " "$OUT/play.log"; do sleep 1; [ -e "$OUT/cpu.txt.stop" ] && exit; done; echo ${PROF_S:-340} > $L/prof.start ) &
STAGE=${STAGE:-stacks/active/i1914c/tree/docs/evidence/i1914c-dungeon-map/set.stage}
tools/mplus-run/mplus-run play "$S" --dungeon den-of-nalorakk --stage "$STAGE" --until 250 --load-max 90 --out "$OUT/set" "$@" 2>&1 | tee "$OUT/play.log"; X=$?
touch "$OUT/cpu.txt.stop"; for i in $(seq 60); do [ -e $L/prof.done ] && break; sleep 2; done; cp $L/prof.maps $L/prof.done $L/prof.threads "$OUT/" 2>/dev/null; mv $L/prof.raw "$OUT/" 2>/dev/null
echo "wave exit $X"; exit $X
