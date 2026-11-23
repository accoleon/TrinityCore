#!/bin/bash
# counts.sh DB FROM_MS TO_MS LABEL : item 1160 trace 9 lift counts over one staging window
DB=$1; A=$2; B=$3; L=$4
echo "== $L window [$A, $B] ms"
sqlite3 -readonly -separator '|' "$DB" "
select 'bots fighting Frantic Geist within 8 yd of (-213.4,2136.5)', count(distinct guid) from event where t between $A and $B and map=33 and type='posture' and json_extract(payload,'\$.target')='Frantic Geist' and (x+213.4)*(x+213.4)+(y-2136.5)*(y-2136.5) < 64;
select 'island rows (x -219..-208, y 2133..2139, z > 93): rows, bots', count(*), count(distinct guid) from event where t between $A and $B and map=33 and z>93 and x between -219 and -208 and y between 2133 and 2139;
select 'raised hall rows (x -225..-200, y 2128..2148, z > 92.5, not the ramp x > -206): rows, bots', count(*), count(distinct guid) from event where t between $A and $B and map=33 and z>92.5 and x between -225 and -206 and y between 2128 and 2148;
select 'Movement.snap.lift rows (snapped >= spline + 1)', count(*) from event where t between $A and $B and map=33 and feature='snap';
select 'snap step-ups (snapped > current + 0.8)', count(*) from event where t between $A and $B and map=33 and feature='snap' and json_extract(payload,'\$.snapped_z') > json_extract(payload,'\$.current_z') + 0.8;
select 'snap climbs above the spline > 2.5 yd while rising', count(*), count(distinct guid) from event where t between $A and $B and map=33 and feature='snap' and json_extract(payload,'\$.lift') > 2.5 and json_extract(payload,'\$.snapped_z') > json_extract(payload,'\$.current_z') + 0.3;
select 'bot chase paths above the mover (Movement.chase.lift mover=bot, max_z > oz + 1.5) in the hall', count(*) from event where t between $A and $B and map=33 and feature='chase' and json_extract(payload,'\$.mover')='bot' and json_extract(payload,'\$.max_z') > json_extract(payload,'\$.oz') + 1.5 and x between -225 and -200 and y between 2128 and 2148;
select 'step_back points above z0 + 1.5', count(*) from event where t between $A and $B and map=33 and type='step_back' and json_extract(payload,'\$.dest_z') > json_extract(payload,'\$.z0') + 1.5;
select 'step_back rows', count(*) from event where t between $A and $B and map=33 and type='step_back';
"
