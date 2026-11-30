#!/usr/bin/env bash
# usage: watch.sh name T0ms : teleport the rider back when guide step 100 has opened
cd /home/accoleon/wowmidnight
db=stacks/active/slice-i1015/logs/worldserver/bots-events.sqlite
q="select count(*) from event e join bot b on b.guid=e.guid where b.name='$1' and e.t>$2 and e.subsystem='Guide' and e.feature='step' and e.type='open' and json_extract(e.payload,'\$.step')=100"
until [ "$(sqlite3 -readonly $db "$q")" -ge 1 ]; do sleep 1; done
tools/observe/observe slice-i1015 console "bots teleport $1 -1737.7 1655.1 20.6 654" | tail -1
