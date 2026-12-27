#!/bin/bash
# set.sh SLICE OUT : boot the slice with the preloaded sampler, one measured set of 250 s, containers down
set -o pipefail
S=$1; W=/home/accoleon/wowmidnight-runtime/i1914m-work; OUT=$W/$2; mkdir -p "$OUT"; cd /home/accoleon/wowmidnight
L=stacks/active/$S/logs/worldserver
trap './stack.sh down $S >> "$OUT/stack.log" 2>&1' EXIT
./stack.sh up $S > "$OUT/stack.log" 2>&1 || exit 1
docker cp $W/prof/sampler.so wow-$S-worldserver:/usr/local/lib/sampler.so
echo /usr/local/lib/sampler.so > $W/prof/ld.so.preload; docker cp $W/prof/ld.so.preload wow-$S-worldserver:/etc/ld.so.preload
rm -f $L/prof.*
docker restart wow-$S-worldserver >> "$OUT/stack.log" 2>&1
tools/observe/observe $S wait --log Server.log --grep 'World initialized|ready\.\.\.' --from boot --timeout 400 >> "$OUT/stack.log" 2>&1 || exit 1
grep -E '^(MapUpdate|Load.Locales)' stacks/active/$S/configs/worldserver.conf > "$OUT/conf.txt"; grep -E '^Bot.(Perf|AI.Interval)' stacks/active/$S/configs/bots.d/bots.conf >> "$OUT/conf.txt"
docker exec wow-$S-worldserver /usr/local/bin/worldserver --version | tee "$OUT/version.txt"; date | tee -a "$OUT/version.txt"; uptime | tee -a "$OUT/version.txt"
rm -f "$OUT/cpu.txt.stop" "$OUT/host.txt.stop"
python3 $W/tools/cpu.py wow-$S-worldserver "$OUT/cpu.txt" & python3 $W/tools/host.py "$OUT/host.txt" &
( until grep -aqs " staging " "$OUT/play.log"; do sleep 1; [ -e "$OUT/cpu.txt.stop" ] && exit; done; echo 450 > $L/prof.start ) &
tools/mplus-run/mplus-run play $S --dungeon den-of-nalorakk --stage $W/set.stage --until 250 --load-max 150 --out "$OUT/set" 2>&1 | tee "$OUT/play.log"; X=$?
touch "$OUT/cpu.txt.stop" "$OUT/host.txt.stop"
for i in $(seq 120); do [ -e $L/prof.done ] && break; sleep 2; done
cp $L/prof.maps $L/prof.done $L/prof.threads "$OUT/"; mv $L/prof.raw "$OUT/"
cp stacks/active/$S/deploy/worldserver "$OUT/"; zstd -dqf "$OUT/set/bots-events.sqlite.zst" -o "$OUT/ev.sqlite"; uptime | tee -a "$OUT/version.txt"
wait; echo "set exit $X"; exit $X
