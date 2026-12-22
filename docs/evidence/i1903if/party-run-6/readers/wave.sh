#!/bin/bash
# party run 6 driver: stage twelve parties one after another; a sender turns the carry off for each (no gather bound)
cd /home/accoleon/wowmidnight; O=/tmp/i1903if-work; D=stacks/active/i1903if/tree/docs/evidence/i1903if
con(){ tools/observe/observe i1903if console "$1" 2>&1; }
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
 for try in 1 2 3; do nice -n 10 ./stack.sh stage i1903if $D/den-key$l.stage --suffix $s > $O/stage/$s.log 2>&1 && { echo "$(date +%s) $s staged"; break; } || echo "$(date +%s) $s try $try exit $?"
  grep -q "Stage 'den-key$l-$s.stage' done" stacks/active/i1903if/logs/worldserver/Bots.log && break; sleep 3; done
done
wait $S; echo end
