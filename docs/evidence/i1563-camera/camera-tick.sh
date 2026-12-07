#!/bin/bash
# One camera tick: wait, then re-appear + re-follow the puller when the run holds on its human leash or follow ended.
cd /home/accoleon/wowmidnight
G=${1:-Party-0-000000000002}; T=${2:-Vpdkrunf}; W=${3:-60}
f=stacks/active/i1563-1080/logs/worldserver/bots-events.sqlite
tools/observe/observe i1563-1080 wait --for $W >/dev/null
last=$(sqlite3 -readonly $f "SELECT json_extract(payload,'$.result') FROM event WHERE subsystem='Group' AND feature='lead' AND type='anchor' AND json_extract(payload,'$.group')='$G' ORDER BY id DESC LIMIT 1")
fe=$(tools/observe/observe i1563-1080 wth eval Rayna "local l='' for _,x in ipairs(WF.e) do if x:find('AUTOFOLLOW') then l=x end end return {e=l}" | tail -1)
echo "$(date +%T) anchor=$last follow=$fe"
if [ "$last" = suspended ] || echo "$fe" | grep -q AUTOFOLLOW_END; then
  ./client.sh i1563-1080 type ".appear $T" | tail -1
  ./client.sh i1563-1080 type "/follow $T" | tail -1
  echo "re-established"
fi
tools/observe/observe i1563-1080 console "bots dungeon status" 2>&1 | grep "$G" | cut -c90-200
sqlite3 -readonly $f "SELECT strftime('%H:%M:%f',t/1000.0,'unixepoch','localtime'), feature, type, substr(payload,1,160) FROM event WHERE t > strftime('%s','2026-12-07 22:32:00')*1000 AND ((feature='pull' AND type='kill' AND json_extract(payload,'$.name') IN ('Hogger','Lord Overheat','Randolph Moloch','Kyrakka') AND json_extract(payload,'$.group')='Party-0-000000000003') OR (feature='run' AND type='end' AND json_extract(payload,'$.group')='Party-0-000000000003') OR (feature='lead' AND type='drive' AND json_extract(payload,'$.result')='finder_complete')) ORDER BY id DESC LIMIT 4"
