#!/bin/bash
# samples the world update time about every 6 s, and the perf window every minute, until the stop file exists (at most about 55 min)
cd /home/accoleon/wowmidnight; O=/tmp/i1903jx-r12; last=0
for i in $(seq 1 480); do
 [ -e $O/stop ] && break
 v=$(tools/observe/observe i1903jx console "server info" 2>&1 | grep -o "Update time diff: [0-9]*" | grep -o "[0-9]*$")
 echo "$(date +%s) ${v:-none} $(cut -d' ' -f1 /proc/loadavg)"
 n=$(date +%s); if [ $((n-last)) -ge 60 ]; then last=$n; tools/observe/observe i1903jx console ".bots perf" 2>&1 | grep BOTPERF | sed "s/^/$n /" >> $O/perf.txt; fi
 tools/observe/observe i1903jx wait --for 5 >/dev/null 2>&1
done
