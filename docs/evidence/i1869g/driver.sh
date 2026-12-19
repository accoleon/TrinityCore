#!/bin/bash
# usage: driver.sh <T0 epoch>. Stages steps 1..8 at 5 min spacing from T0 (as i1869d's driver.sh, plus step 1 here).
# Steps 5+ run only while the previous step's measured window (+2..+5 min) had a fastdiff p95 <= 50 ms.
cd /home/accoleon/wowmidnight
E=/home/accoleon/wowmidnight-runtime/evidence/i1869g
D=stacks/active/i1869g/tree/docs/evidence/i1869g
T0=$1
L=(x a b c d e f g h)
for n in ${STEPS:-1 2 3 4 5 6 7 8}; do
  at=$((T0 + (n-1)*300))
  now=$(date +%s); [ $at -gt $now ] && sleep $((at-now))
  if [ $n -ge 5 ] && [ "$n" != "${NOCHECK:-0}" ]; then
    a=$(( (T0 + (n-2)*300 + 120) * 1000 )); b=$(( (T0 + (n-2)*300 + 300) * 1000 ))
    p=$(awk -v a=$a -v b=$b '$1>=a && $1<b{print $2}' $E/fastdiff.tsv | sort -n | awk '{x[NR]=$1} END{if(NR) print x[int(NR*0.95+0.999)]; else print 0}')
    echo "step $n at $(date +%T): prev window p95 diff $p" >> $E/driver.log
    if [ "$p" -gt 50 ]; then echo "stop: p95 $p > 50" >> $E/driver.log; exit 0; fi
  fi
  ./tools/observe/observe i1869g console 'server info' | grep -E 'Online players' >> $E/driver.log
  bash $D/retire.sh i1869g >> $E/driver.log 2>&1
  l=${L[$n]}
  ./stack.sh stage i1869g $D/questers.stage --suffix k$l --timeout 300 2>&1 | tail -1 >> $E/driver.log
  ./stack.sh stage i1869g $D/den7.stage --suffix p$l --timeout 300 2>&1 | tail -1 >> $E/driver.log
  ./stack.sh stage i1869g $D/den7.stage --suffix t$l --timeout 300 2>&1 | tail -1 >> $E/driver.log
  ./stack.sh stage i1869g $D/raids-3470-3421.stage --suffix v$l --timeout 300 2>&1 | tail -1 >> $E/driver.log
  echo "step $n staged $(date +%T)" >> $E/driver.log
done
