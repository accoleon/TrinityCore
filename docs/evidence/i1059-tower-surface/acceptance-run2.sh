#!/bin/bash
# Item 1059 run 2 acceptance over the slice's bots-events.sqlite (times PST). Same tower box as acceptance.sh:
# interior x [-11170,-11116], y [516,572], z [35,98] (run 1's wmoscan, padded 2 yd); roof z > 80 in x [-11174,-11112], y [514,580].
DB=${1:?events db}
q(){ sqlite3 -readonly -separator ' | ' "$DB" "$1"; }
IN="x between -11170 and -11116 and y between 516 and 572 and z between 35 and 98"
ARMS="select 'run2 854aa0f411' build,'A (stage 52 at Kearnen)' arm,'Halsey' bot,'2026-11-15 12:50:36' t0,'2026-11-15 12:52:50' t1
 union all select 'run2 854aa0f411','A2-camp (Riverpaw camp, died 12:51:39)','Fanley','2026-11-15 12:50:39','2026-11-15 12:54:57'
 union all select 'run2 ee251bed49','A2 (-10900,560) mount cast broken by the walk','Fanley','2026-11-15 12:55:02','2026-11-15 12:57:43'
 union all select 'run2 0325481cfa','A (stage 52 at Kearnen)','Halsey','2026-11-15 12:58:44','2026-11-15 13:00:52'
 union all select 'run2 0325481cfa','A2 (-10900,560,32.9) stage 53','Fanley','2026-11-15 12:58:47','2026-11-15 13:00:53'
 union all select 'run2 0325481cfa','D try1 (credit before death)','Halsey','2026-11-15 13:01:09','2026-11-15 13:02:50'
 union all select 'run2 0325481cfa','D (died on stairs z 56, revived inside)','Halsey','2026-11-15 13:02:59','2026-11-15 13:05:40'
 union all select 'run2 0325481cfa','D2 (staged row 114 from Kearnen)','Halsey','2026-11-15 13:05:51','2026-11-15 13:08:10'
 union all select 'run2 0325481cfa','D3 try1 (credit before death)','Halsey','2026-11-15 13:08:36','2026-11-15 13:11:00'
 union all select 'run2 0325481cfa','D3 (died by the door, revived outside)','Halsey','2026-11-15 13:11:12','2026-11-15 13:13:40'
 union all select 'final 1ac809a65a','A (stage 52 at Kearnen)','Halsey','2026-11-15 13:16:58','2026-11-15 13:19:06'
 union all select 'final 1ac809a65a','A2 (-10900,560,32.9) stage 53','Fanley','2026-11-15 13:17:01','2026-11-15 13:19:06'"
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
echo
echo "== Travel.surface.under inside the tower while walking, per build: windows, ticks under (>=0.1 yd), deepest (yd); run 1 rows for comparison"
echo "   columns: build | windows | ticks under | deepest | deepest within the client's 1.0 yd step-up (a: the spline under a tread) | windows deeper than 1.0 yd (b: the surface found is the flight above) | windows 0.2-1.0 yd"
q "select case when e.t < strftime('%s','2026-11-15 20:28:00')*1000 then 'run1 (all builds)' when e.t < strftime('%s','2026-11-15 20:58:30')*1000 then 'run2 854aa0f411/ee251bed49' when e.t < strftime('%s','2026-11-15 21:16:40')*1000 then 'run2 0325481cfa' else 'final 1ac809a65a' end, count(*), sum(json_extract(e.payload,'\$.samples')), printf('%.2f', max(json_extract(e.payload,'\$.depth'))),
 printf('%.2f', max(case when json_extract(e.payload,'\$.depth') <= 1.0 then json_extract(e.payload,'\$.depth') else 0 end)), sum(json_extract(e.payload,'\$.depth') > 1.0), sum(json_extract(e.payload,'\$.depth') > 0.2 and json_extract(e.payload,'\$.depth') <= 1.0)
 from event e where e.type='under' and json_extract(e.payload,'\$.moving')=1 and json_extract(e.payload,'\$.at_x') between -11170 and -11116 and json_extract(e.payload,'\$.at_y') between 516 and 572 and json_extract(e.payload,'\$.at_z') between 35 and 98 group by 1 order by min(e.t)"
echo
echo "== walking legs on the final build: surface_leg kind, legs, points added"
q "select json_extract(payload,'\$.surface_leg'), count(*), sum(json_extract(payload,'\$.surface_added')) from event where feature='steer' and type='leg' and t >= strftime('%s','2026-11-15 21:16:40')*1000 group by 1"
echo
echo "== regression sample: 10 min of Westfall per bot after the last turn-in (run 1: final build 12:21:35-12:27:00 PST, 5.4 min; run 2: 13:14:40-13:24:40 PST); counts and per bot-minute"
for w in "run1|2026-11-15 20:21:35|2026-11-15 20:27:00|5.42" "run2 final 1ac809a65a|2026-11-15 21:19:05|2026-11-15 21:29:05|10"; do IFS='|' read -r n t0 t1 m <<<"$w"
 q "select '$n', b.name, sum(e.type='walk_reject'), sum(e.type='hop_failed'), sum(e.feature='steer' and e.type='blocked'), sum(e.type='under'), printf('%.2f', (sum(e.type='walk_reject')+0.0)/$m), printf('%.2f', (sum(e.type='hop_failed')+0.0)/$m), printf('%.2f', (sum(e.feature='steer' and e.type='blocked')+0.0)/$m), printf('%.2f', (sum(e.type='under')+0.0)/$m)
  from event e join bot b on b.guid=e.guid where b.name in ('Halsey','Fanley') and e.t between strftime('%s','$t0')*1000 and strftime('%s','$t1')*1000 group by b.name"; done
