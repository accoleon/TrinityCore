#!/bin/bash
# usage: measure.sh <side-label> <sqlite> <server.log> <enc ids comma> 
cd /home/accoleon/wowmidnight
L=$1; D=$2; S=$3; IDS=$4
for n in ${IDS//,/ }; do
  inst=$(sqlite3 -readonly $D "select instance_id from encounter where id=$n")
  echo "== $L enc $n (instance $inst)"
  grep -E 'kill time|^1297338|^1310371' /tmp/i1712ba/$L-pull$n.txt | sed -E 's/ +/ /g' | cut -c1-110
  grep -E "\[3421 t=[0-9.]+s i$inst\].*(1295107 Concentrated Spittle|1295115 Clotted Bolt|1289153 Stone Breaker on none)" $S | sed -E 's/.*\[3421/[3421/' | cut -c1-110
  python3 /tmp/i1712ba/venom_ticks.py $D $n | head -1
  sqlite3 -readonly $D "SELECT 'tank deluge splash hits', COUNT(*) FROM event v JOIN encounter_player p ON p.guid=v.guid AND p.encounter=$n JOIN encounter e ON e.id=$n AND v.t BETWEEN e.opened_ms AND e.ended_ms WHERE v.type='taken' AND json_extract(v.payload,'\$.spell')=1289994 AND p.role='tank'"
  sqlite3 -readonly $D "SELECT 'boss peels', COUNT(*) FROM event v JOIN encounter_player p ON p.guid=v.guid AND p.encounter=$n JOIN encounter e ON e.id=$n AND v.t BETWEEN e.opened_ms AND e.ended_ms WHERE v.type='cast' AND json_extract(v.payload,'\$.what')='peel' AND json_extract(v.payload,'\$.target_entry') IN (257361,257368)"
  sqlite3 -readonly $D "SELECT 'tank_swap', json_extract(v.payload,'\$.why'), json_extract(v.payload,'\$.from_stacks'), COUNT(*) FROM event v JOIN encounter_player p ON p.guid=v.guid AND p.encounter=$n JOIN encounter e ON e.id=$n AND v.t BETWEEN e.opened_ms AND e.ended_ms WHERE v.type='tank_swap' GROUP BY 2,3"
  sqlite3 -readonly $D "SELECT 'deluge-keyed soak walks (radius 16)', COUNT(*) FROM event v JOIN encounter_player p ON p.guid=v.guid AND p.encounter=$n JOIN encounter e ON e.id=$n AND v.t BETWEEN e.opened_ms AND e.ended_ms WHERE v.type='stand' AND json_extract(v.payload,'\$.kind') IN ('slam_soak','tank_soak') AND json_extract(v.payload,'\$.radius') > 10"
done
