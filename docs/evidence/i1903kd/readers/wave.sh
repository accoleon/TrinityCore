#!/bin/bash
# wave.sh SUFFIX...: stages one party a suffix (first letter a..m +20, n..z +24), one after another, carry off; once its keystone runs it is put where the
# Sentinel of Winter died (`.bots afterboss <tank> 3208`), its key timer set to the reference's 1143 s, and its status read
cd /home/accoleon/wowmidnight; S=i1903kd; E=stacks/active/$S/tree/docs/evidence; O=/home/accoleon/wowmidnight-runtime/evidence/$S/work/stage; mkdir -p $O; L=stacks/active/$S/logs/worldserver/bots-events.sqlite; T=$(date +%s)000
con(){ tools/observe/observe $S console "$1" 2>&1; }
for s in "$@"; do f=$E/i1903ho/den-key20.stage; [[ $s > n ]] && f=$E/i1903ea/den-key24.stage
 n=$(basename $f .stage)
 for try in 1 2 3; do nice -n 10 ./stack.sh stage $S $f --suffix $s > $O/$s.txt 2>&1 && { echo "$(date +%s) $s staged"; break; } || echo "$(date +%s) $s try $try exit $?"
  grep -q "Stage '$n-$s.stage' done" stacks/active/$S/logs/worldserver/Bots.log && break; sleep 3; done
 ( for i in $(seq 1 60); do r=$(con "bots dungeon carry Viadok$s off" | grep -o "Carry of.*"); [ -n "$r" ] && { echo "$(date +%s) $s $r"; break; }; sleep 2; done
  for i in $(seq 1 180); do [ -n "$(sqlite3 -cmd '.timeout 5000' "file:$L?mode=ro" "select 1 from event where type='keystone' and t>$T and payload like '%\"result\":\"running\"%\"holder\":\"Kukokarn$s\"%' limit 1")" ] && break; sleep 3; done
  for i in $(seq 1 90); do r=$(con "bots afterboss Viadok$s 3208" | tr '\n' ' '); case "$r" in *"afterboss Viadok$s: "*FAILED*|"") sleep 3;; *"afterboss Viadok$s: "*) echo "$(date +%s) $s $r"; break;; *) sleep 3;; esac; done
  # a brazier teleport under way at the placement takes a member away again: one off the boss's floor 4 and 9 s later is put back
  for i in 1 2; do sleep 4; for b in Viadok Kukokarn Tuflashor Tretrarrei Saedraglia; do con "bots position $b$s" | grep -oE "online at \([0-9.]+" | tr -d "(" | awk '$3<4470{print "far"}' | grep -q far && { echo "$(date +%s) $s $b away"; con "bots teleport $b$s 4587.1 -5213.5 52.2 2825" >/dev/null; }; done; done
  con "mythicplus timer 1143 Viadok$s" | grep -o "Mythic+ timer.*"; con "mythicplus status Viadok$s" | grep -o "enemy forces.*" ) &
done
wait; echo end
