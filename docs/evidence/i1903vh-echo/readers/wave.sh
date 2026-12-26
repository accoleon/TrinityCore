#!/bin/bash
# wave.sh ROUND STAGEFILE KILLS: stages one round, samples the world update from the first second, and ends when that many keys ended
set -o pipefail
R=/home/accoleon/wowmidnight; W=/home/accoleon/wowmidnight-runtime/i1903vh-work; cd $R
echo "begin $1 $(date +%T)"
( while [ ! -e $W/wave$1.stop ]; do
    d=$(tools/observe/observe i1903vh console 'server info' 2>/dev/null | grep -oiE 'time diff: *[0-9]+' | grep -oE '[0-9]+$')
    echo "$(date +%s.%N | cut -c1-14) $d $(cut -d' ' -f1 /proc/loadavg)" >> $W/tick.txt; sleep 3; done ) 9>&- &
S=$!
timeout --kill-after=2 1200 tail -n0 -F $R/stacks/active/i1903vh/logs/worldserver/Server.log 9>&- 2>/dev/null > >(exec 9>&-; grep --line-buffered -E 'BOTPERF(_STALL)? (.* )?world_tick' | while read -r l; do echo "$(date +%s) $l"; done >> $W/perf.txt) &
P=$!
( while [ ! -e $W/wave$1.stop ]; do l=$(tools/observe/observe i1903vh console 'bots perf' 2>/dev/null | grep 'BOTPERF world_tick'); echo "$(date +%s) $l" >> $W/updates.txt; sleep 15; done ) 9>&- &
./stack.sh stage i1903vh "$2" 2>&1 | tail -4; echo "staged $(date +%T) exit $?"
tools/observe/observe i1903vh wait --log Server.log --grep "Mythic\+: saved 5 character_mythic_plus_run rows" --count "$3" --from now --timeout 900; echo "wait exit $? $(date +%T)"
touch $W/wave$1.stop; wait $S; kill $P
