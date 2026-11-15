#!/bin/bash
# Item 1059 run 2 acceptance over the slice's bots-events.sqlite (times PST). Same tower box as acceptance.sh:
# interior x [-11170,-11116], y [516,572], z [35,98] (run 1's wmoscan, padded 2 yd); roof z > 80 in x [-11174,-11112], y [514,580].
DB=${1:?events db}
q(){ sqlite3 -readonly -separator ' | ' "$DB" "$1"; }
IN="x between -11170 and -11116 and y between 516 and 572 and z between 35 and 98"
ARMS="select 'run3 fixes' build,'A (stage 52 at Kearnen)' arm,'Halsey' bot,'2026-11-15 13:50:22' t0,'2026-11-15 14:00:00' t1
 union all select 'run3 fixes','A2 (-10900,560,32.9) stage 53','Fanley','2026-11-15 13:50:22','2026-11-15 14:00:00'"
pst="datetime(e.t/1000,'unixepoch','-8 hours')"
EX="coalesce(json_extract(payload,'\$.end_x'),json_extract(payload,'\$.to_x'))"; EY="coalesce(json_extract(payload,'\$.end_y'),json_extract(payload,'\$.to_y'))"; EZ="coalesce(json_extract(payload,'\$.end_z'),json_extract(payload,'\$.to_z'))"
echo "== per arm: mounts inside | flight launches inside | flight ends inside box | flight ends on roof | row-111 trip to_z | dismounts above z 39 near the tower | credit | turn-in | step_kills_bot | walk_in begin/passed | deepest under inside (yd)"
q "with arms as ($ARMS), ev as (select a.build, a.arm, a.bot, e.* from arms a join bot b on b.name=a.bot join event e on e.guid=b.guid and $pst between a.t0 and a.t1)
select build, arm, bot,
 sum(type='mount' and feature='executor' and json_extract(payload,'\$.mounted')=1 and $IN),
 sum(feature='flight' and json_extract(payload,'\$.result')='launched' and $IN),
 sum(feature='flight' and json_extract(payload,'\$.result')='launched' and $EX between -11170 and -11116 and $EY between 516 and 572 and $EZ between 35 and 98),
 sum(feature='flight' and json_extract(payload,'\$.result')='launched' and $EX between -11174 and -11112 and $EY between 514 and 580 and $EZ > 80),
 coalesce(group_concat(distinct case when type='trip_open' and abs(json_extract(payload,'\$.to_x')+11128.04)<0.1 and abs(json_extract(payload,'\$.to_y')-568.07)<0.1 then printf('%.2f',json_extract(payload,'\$.to_z')) end),'-'),
 sum(type='dismount' and x between -11180 and -11100 and y between 510 and 600 and z > 39),
 sum(type='objectives_done' and json_extract(payload,'\$.quest')=26290),
 sum(type='turned_in' and json_extract(payload,'\$.quest')=26290),
 sum(payload like '%step_kills_bot%'),
 sum(feature='step' and type='walk_in' and json_extract(payload,'\$.phase')='begin')||'/'||sum(feature='step' and type='walk_in' and json_extract(payload,'\$.phase')='passed'),
 printf('%.2f', max(case when type='under' and json_extract(payload,'\$.at_x') between -11170 and -11116 and json_extract(payload,'\$.at_y') between 516 and 572 and json_extract(payload,'\$.at_z') between 35 and 98 and json_extract(payload,'\$.moving')=1 then json_extract(payload,'\$.depth') else 0 end))
from ev group by build, arm, bot order by min(t)"
echo
echo "== per arm: mount / dismount / flight / walk_in / death events (PST)"
q "with arms as ($ARMS) select a.arm, $pst, e.subsystem||'.'||e.feature||'.'||e.type, printf('(%.1f, %.1f, %.2f)', e.x, e.y, e.z),
 case when e.feature='flight' then json_extract(e.payload,'\$.result')||' to ('||printf('%.1f, %.1f, %.1f', json_extract(e.payload,'\$.to_x'),json_extract(e.payload,'\$.to_y'),json_extract(e.payload,'\$.to_z'))||')'||coalesce(' end ('||printf('%.2f, %.2f, %.2f', json_extract(e.payload,'\$.end_x'),json_extract(e.payload,'\$.end_y'),json_extract(e.payload,'\$.end_z'))||') cut: '||json_extract(e.payload,'\$.cut'),'')||coalesce(' why: '||json_extract(e.payload,'\$.why'),'')
      when e.type='mount' then json_extract(e.payload,'\$.summary') when e.type='walk_in' then json_extract(e.payload,'\$.phase')||' row '||json_extract(e.payload,'\$.row')
      when e.feature='death' then coalesce(json_extract(e.payload,'\$.how')||' '||printf('%.1f yd', json_extract(e.payload,'\$.offset_yd')),'')||' step '||coalesce(json_extract(e.payload,'\$.step'),'') else coalesce('spell '||json_extract(e.payload,'\$.spell'),'') end
 from arms a join bot b on b.name=a.bot join event e on e.guid=b.guid and $pst between a.t0 and a.t1
 where (e.feature='executor' and e.type in ('mount','dismount')) or e.feature='flight' or e.type='walk_in' or (e.feature='death' and e.type in ('died','revived')) order by e.t"
