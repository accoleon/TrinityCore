#!/bin/bash
cd /home/accoleon/wowmidnight; O(){ tools/observe/observe slice-i1104 "$@"; }
DB=stacks/active/slice-i1104/logs/worldserver/bots-events.sqlite
Q(){ sqlite3 -readonly $DB "$1"; }
out=/tmp/rows.held.$1.txt; : > $out
O console 'bots login Halsey' >/dev/null 2>&1; O wait --online Halsey --timeout 60 >/dev/null 2>&1
O console 'bots goal Halsey none' 2>&1 | tail -1 >> $out
chk(){ lab=$1; map=$2; shift 2; kind=$7
  for try in $(seq 1 25); do
    O console "bots place Halsey $map $1 $2 $3" >/dev/null 2>&1
    placeid=$(Q "select coalesce(max(id),0) from event")
    O wait --for 6 >/dev/null 2>&1
    p=$(O console 'bots position Halsey' 2>&1 | head -1)
    ev=$(Q "select count(*) from event where id>$placeid and subsystem='Travel' and feature in ('executor','plan') and guid is not null")
    lastm=$(Q "select type from event where type in ('mount','dismount') order by id desc limit 1")
    echo "$p" | grep -q "online at .* map $map," && [ "$ev" = 0 ] && [ "$lastm" != mount ] && break
  done
  mid=$(Q "select coalesce(max(id),0) from event")
  r=$(O console "bots walkcheck Halsey $1 $2 $3 $4 $5 $6 $kind" 2>&1 | grep ^walkcheck)
  O wait --for 1 >/dev/null 2>&1
  echo "$lab [place event id $placeid, tries $try, Travel.executor/plan events after place: $ev, last mount/dismount event: ${lastm:-none}] $p" >> $out
  echo "$lab: $r" >> $out
  echo "$lab walk_check event id: $(Q "select group_concat(id) from event where id>$mid and type='walk_check'"); max event id before the check: $mid" >> $out
}
while IFS=$'\t' read id map fx fy fz tx ty tz bi kind; do
  case $id in 3|4|9) ;; *) continue;; esac
  k=walk; [ "$kind" = drop ] && k=drop
  chk "row $id fwd" $map $fx $fy $fz $tx $ty $tz $k
  [ "$id" != 9 ] && chk "row $id rev" $map $tx $ty $tz $fx $fy $fz walk
done < /tmp/links.txt
chk "A1 walk" 1 -10938.6 -1340.3 29.3 -10939.5 -1349.0 34.6 walk
echo DONE >> $out
