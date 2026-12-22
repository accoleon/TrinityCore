#!/bin/bash
# party run driver, one party after another, carry off for each, the world update time every 5 s: the Brewmaster group on the named route at +20 (pa-pd) and
# +24 (qa-qd) and on the guide's own route at +24 (oa-od), the Blood group at +20 with the route chosen by its tank (na, nb). wave.sh [suffix ...]
cd /home/accoleon/wowmidnight; O=/home/accoleon/wowmidnight-runtime/evidence/i1903ky/work; D=/home/accoleon/wowmidnight/stacks/active/i1903ky/tree/docs/evidence/i1903ky
con(){ tools/observe/observe i1903ky console "$1" 2>&1; }
[ $# = 0 ] && set -- pa qa oa na pb qb ob nb pc qc oc pd qd od
for i in $(seq 1 60); do l=$(con "bots perf" | grep -E 'BOTPERF world_tick '); m=$(echo "$l" | grep -o 'max_us=[0-9]*' | cut -d= -f2); echo "$(date +%s) max_us=$m diff: $(con 'server info' | grep -o 'Update time diff: [0-9]*')"; [ -n "$m" ] && [ $m -lt 200000 ] && break; tools/observe/observe i1903ky wait --for 10 >/dev/null 2>&1; done > $O/before.txt
head_of(){ [ ${1:0:1} = n ] && echo Kedrel$1 || echo Viadok$1; }
file_of(){ case $1 in p*) echo den-key20-blood;; q*) echo den-key24-blood;; o*) echo den-key24-default;; n*) echo den-meta-key20;; esac; }
sender(){
 declare -A C; for p in "$@"; do C[$p]=1; done
 for i in $(seq 1 900); do
  [ ${#C[@]} = 0 ] && break
  for p in "${!C[@]}"; do r=$(con "bots dungeon carry $(head_of $p) off" | grep -o "Carry of.*"); [ -n "$r" ] && { echo "$(date +%s.%1N) $p round $i: $r"; unset "C[$p]"; }; done
  sleep 1
 done; echo "$(date +%s) left: ${!C[*]}"; }
ticker(){ last=0; for i in $(seq 1 700); do [ -e $O/stop ] && break
 echo "$(date +%s) $(con 'server info' | grep -o 'Update time diff: [0-9]*' | grep -o '[0-9]*$') $(cut -d' ' -f1 /proc/loadavg)" >> $O/tick.txt
 n=$(date +%s); if [ $((n-last)) -ge 60 ]; then last=$n; con "bots perf" | grep BOTPERF | sed "s/^/$n /" >> $O/perf.txt; fi
 tools/observe/observe i1903ky wait --for 5 >/dev/null 2>&1; done; }
rm -f $O/stop
sender "$@" > $O/bounds.txt 2>&1 & S=$!
ticker > /dev/null 2>&1 & echo "ticker $!" > $O/ticker.pid
for s in "$@"; do f=$(file_of $s)
 for try in 1 2 3; do nice -n 10 ./stack.sh stage i1903ky $D/$f.stage --suffix $s > $O/stage/$s.log 2>&1 && { echo "$(date +%s) $s staged"; break; } || echo "$(date +%s) $s try $try exit $?"
  grep -q "Stage '$f-$s.stage' done" stacks/active/i1903ky/logs/worldserver/Bots.log && break; sleep 3; done
done
wait $S; echo end
