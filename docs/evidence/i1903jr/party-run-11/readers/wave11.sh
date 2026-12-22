#!/bin/bash
# party run 11 driver: stage twelve parties one after another; a sender turns the carry off for each
cd /home/accoleon/wowmidnight; O=/tmp/i1903jr-r11; D=stacks/active/i1903jr/tree/docs/evidence/i1903ea
con(){ tools/observe/observe i1903jr console "$1" 2>&1; }
# the keystones start once the longest world update of the perf window is below 200 ms
for i in $(seq 1 60); do l=$(con "bots perf" | grep -E 'BOTPERF world_tick '); m=$(echo "$l" | grep -o 'max_us=[0-9]*' | cut -d= -f2); echo "$(date +%s) max_us=$m"; [ -n "$m" ] && [ $m -lt 200000 ] && break; tools/observe/observe i1903jr wait --for 10 >/dev/null 2>&1; done > $O/before.txt
sender(){
 declare -A C=([va]=1 [vb]=1 [vc]=1 [vd]=1 [ve]=1 [vf]=1 [wa]=1 [wb]=1 [wc]=1 [wd]=1 [we]=1 [wf]=1)
 for i in $(seq 1 600); do
  [ ${#C[@]} = 0 ] && break
  for p in "${!C[@]}"; do r=$(con "bots dungeon carry Viadok$p off" | grep -o "Carry of.*"); [ -n "$r" ] && { echo "$(date +%s.%1N) $p round $i: $r"; unset "C[$p]"; }; done
  sleep 1
 done; echo "$(date +%s) left carry: ${!C[*]}"; }
sender > $O/bounds.log 2>&1 &
S=$!
for s in wa va wd vd wb vb we ve wc vc wf vf; do l=20; [ ${s:0:1} = w ] && l=24
 for try in 1 2 3; do nice -n 10 ./stack.sh stage i1903jr $D/den-key$l.stage --suffix $s > $O/stage/$s.log 2>&1 && { echo "$(date +%s) $s staged"; break; } || echo "$(date +%s) $s try $try exit $?"
  grep -q "Stage 'den-key$l-$s.stage' done" stacks/active/i1903jr/logs/worldserver/Bots.log && break; sleep 3; done
done
wait $S; echo end
