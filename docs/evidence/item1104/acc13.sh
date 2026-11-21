#!/bin/bash
cd /home/accoleon/wowmidnight; O(){ tools/observe/observe slice-i1104 "$@"; }
out=/tmp/acc13.$1.txt; : > $out
/tmp/chk.sh 1 -10938.6 -1340.3 29.3 >/dev/null 2>&1 || echo TELEPORT FAIL >> $out
for k in walk trace; do echo "A1 $k: $(O console "bots walkcheck Halsey -10938.6 -1340.3 29.3 -10939.5 -1349.0 34.6 $k" 2>&1 | grep ^walkcheck)" >> $out; done
echo "A1 trace payload: $(sqlite3 -readonly stacks/active/slice-i1104/logs/worldserver/bots-events.sqlite "select json_extract(payload,'\$.trace') from event where type='walk_check' order by id desc limit 1")" >> $out
/tmp/chk.sh 1 -10921 -1341 3.0 >/dev/null 2>&1
echo "A3 shore: $(O console "bots walkcheck Halsey -10921 -1341 3.0 -10927 -1341 0.0 walk" 2>&1 | grep ^walkcheck)" >> $out
echo "A3 deep: $(O console "bots walkcheck Halsey -10930 -1341 0.0 -10940 -1341 0.0 walk" 2>&1 | grep ^walkcheck)" >> $out
echo DONE >> $out
