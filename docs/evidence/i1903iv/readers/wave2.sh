#!/bin/bash
# stages eight parties one after another; a sender turns the carry off for each
cd /home/accoleon/wowmidnight; O=/tmp/i1903iv; D=stacks/active/i1903iv/tree/docs/evidence/i1903ea
con(){ tools/observe/observe i1903iv console "$1" 2>&1; }
sender(){
 declare -A C=([xe]=1 [xf]=1 [xg]=1 [xh]=1 [ye]=1 [yf]=1 [yg]=1 [yh]=1)
 for i in $(seq 1 500); do
  [ ${#C[@]} = 0 ] && break
  for p in "${!C[@]}"; do r=$(con "bots dungeon carry Viadok$p off" | grep -o "Carry of.*"); [ -n "$r" ] && { echo "$(date +%s.%1N) $p round $i: $r"; unset "C[$p]"; }; done
  sleep 1
 done; echo "$(date +%s) left carry: ${!C[*]}"; }
sender > $O/bounds.txt 2>&1 &
S=$!
for s in ye xe yf xf yg xg yh xh; do l=20; [ ${s:0:1} = y ] && l=24
 for try in 1 2 3; do nice -n 10 ./stack.sh stage i1903iv $D/den-key$l.stage --suffix $s > $O/stage/$s.txt 2>&1 && { echo "$(date +%s) $s staged"; break; } || echo "$(date +%s) $s try $try exit $?"
  grep -q "Stage 'den-key$l-$s.stage' done" stacks/active/i1903iv/logs/worldserver/Bots.log && break; sleep 3; done
done
wait $S; echo end
