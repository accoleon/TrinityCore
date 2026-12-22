#!/bin/bash
# wave.sh WHERE SUFFIX...: stages one party a suffix (first letter a..m +20, n..z +24), one after another; the carry is turned off for each.
# WHERE: hoardmonger = put where The Hoardmonger died once its keystone runs; start = the whole key
cd /home/accoleon/wowmidnight; W=$1; shift
S=i1903ix; E=stacks/active/$S/tree/docs/evidence; O=/home/accoleon/wowmidnight-runtime/evidence/$S/work/stage; mkdir -p $O; L=stacks/active/$S/logs/worldserver/bots-events.sqlite; T=$(date +%s)000
con(){ tools/observe/observe $S console "$1" 2>&1; }
for s in "$@"; do f=$E/i1903ho/den-key20.stage; [[ $s > n ]] && f=$E/i1903ea/den-key24.stage
 n=$(basename $f .stage)
 for try in 1 2 3; do nice -n 10 ./stack.sh stage $S $f --suffix $s > $O/$s.txt 2>&1 && { echo "$(date +%s) $s staged"; break; } || echo "$(date +%s) $s try $try exit $?"
  grep -q "Stage '$n-$s.stage' done" stacks/active/$S/logs/worldserver/Bots.log && break; sleep 3; done
 ( for i in $(seq 1 60); do r=$(con "bots dungeon carry Viadok$s off" | grep -o "Carry of.*"); [ -n "$r" ] && { echo "$(date +%s) $s $r"; break; }; sleep 2; done
 if [ $W = hoardmonger ]; then
  for i in $(seq 1 180); do [ -n "$(sqlite3 -cmd '.timeout 5000' "file:$L?mode=ro" "select 1 from event where type='keystone' and t>$T and payload like '%\"result\":\"running\"%\"holder\":\"Kukokarn$s\"%' limit 1")" ] && break; sleep 3; done
  for i in $(seq 1 90); do r=$(con "bots afterboss Viadok$s 3207" | tr '\n' ' '); case "$r" in *"afterboss Viadok$s: "*FAILED*|"") sleep 3;; *"afterboss Viadok$s: "*) echo "$(date +%s) $s $r"; break;; *) sleep 3;; esac; done; fi ) &
done
wait; echo end
