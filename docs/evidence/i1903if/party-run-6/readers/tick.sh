#!/bin/bash
# samples the world update time about every 6 s until the stop file exists (at most about 55 min)
cd /home/accoleon/wowmidnight
for i in $(seq 1 480); do
 [ -e /tmp/i1903if-work/stop ] && break
 v=$(tools/observe/observe i1903if console "server info" 2>&1 | grep -o "Update time diff: [0-9]*" | grep -o "[0-9]*$")
 echo "$(date +%s) ${v:-none} $(cut -d' ' -f1 /proc/loadavg)"
 tools/observe/observe i1903if wait --for 5 >/dev/null 2>&1
done
