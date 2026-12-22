#!/bin/bash
# wave.sh OUTDIR SUFFIX...: stages one party a suffix (y*: +20, z*: +24 by the second argument list) and turns the carry off for each as its run begins
cd /home/accoleon/wowmidnight; O=$1; shift; D=stacks/active/i1903jh/tree/docs/evidence/i1903ea; mkdir -p $O
con(){ tools/observe/observe i1903jh console "$1" 2>&1; }
SUF=("$@")
sender(){
 declare -A C; for p in "${SUF[@]}"; do C[$p]=1; done
 for i in $(seq 1 400); do
  [ ${#C[@]} = 0 ] && break
  for p in "${!C[@]}"; do r=$(con "bots dungeon carry Viadok$p off" | grep -o "Carry of.*"); [ -n "$r" ] && { echo "$(date +%s.%1N) $p round $i: $r"; unset "C[$p]"; }; done
  sleep 1
 done; echo "$(date +%s) left carry: ${!C[*]}"; }
sender > $O/bounds.log 2>&1 &
S=$!
for s in "${SUF[@]}"; do case ${s:0:1} in [a-m]) l=20;; *) l=24;; esac
 for try in 1 2 3; do nice -n 10 ./stack.sh stage i1903jh $D/den-key$l.stage --suffix $s > $O/$s.log 2>&1 && { echo "$(date +%s) $s staged"; break; } || echo "$(date +%s) $s try $try exit $?"
  grep -q "Stage 'den-key$l-$s.stage' done" stacks/active/i1903jh/logs/worldserver/Bots.log && break; sleep 3; done
done
wait $S; echo end
