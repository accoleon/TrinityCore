#!/bin/bash
# Item 1059 acceptance over the slice's bots-events.sqlite (times PST).
# Tower interior box: the WMO 155 interior groups 3427/3429/3430/3432 from `.bots wmoscan 0 -11200 480 -11060 620 2`
# (x -11168..-11118, y 518..570, z 35.96..97.57), padded 2 yd: x [-11170,-11116], y [516,572], z [35,98].
# Roof: z > 80 inside the footprint x [-11174,-11112], y [514,580] (exterior shell 3431).
DB=${1:?events db}
q(){ sqlite3 -readonly -separator ' | ' "$DB" "$1"; }
IN="x between -11170 and -11116 and y between 516 and 572 and z between 35 and 98"
ARMS="select 'baseline f6568eb1d2' build,'B' arm,'Fanley' bot,'2026-11-15 11:58:03' t0,'2026-11-15 12:01:42' t1
 union all select 'baseline f6568eb1d2','A (staging raced a step-135 leg; stopped)','Halsey','2026-11-15 11:58:02','2026-11-15 11:58:48'
 union all select 'baseline f6568eb1d2','A (resumed, raced a step-130 leg)','Halsey','2026-11-15 12:02:29','2026-11-15 12:04:30'
 union all select 'baseline f6568eb1d2','C','Fanley','2026-11-15 12:02:32','2026-11-15 12:04:30'
 union all select 'fix1 c8b56e6b4d','A','Halsey','2026-11-15 12:10:46','2026-11-15 12:12:52'
 union all select 'fix1 c8b56e6b4d','B (left in combat, restart)','Fanley','2026-11-15 12:10:50','2026-11-15 12:14:30'
 union all select 'fix2 418ae9062a','B','Fanley','2026-11-15 12:15:37','2026-11-15 12:17:36'
 union all select 'fix2 418ae9062a','C','Halsey','2026-11-15 12:15:40','2026-11-15 12:17:35'
 union all select 'final 65a8262413','B','Fanley','2026-11-15 12:19:30','2026-11-15 12:21:34'
 union all select 'final 65a8262413','A','Halsey','2026-11-15 12:19:33','2026-11-15 12:21:35'
 union all select 'final 65a8262413','C','Fanley','2026-11-15 12:23:06','2026-11-15 12:26:30'"
pst="datetime(e.t/1000,'unixepoch','-8 hours')"
echo "== per arm: mounts inside | flight launches inside | flight ends inside | flight ends on roof | credit | turn-in | step_kills_bot | deepest under (pre-move) inside | deepest left inside"
q "with arms as ($ARMS), ev as (select a.build, a.arm, a.bot, e.* from arms a join bot b on b.name=a.bot join event e on e.guid=b.guid and $pst between a.t0 and a.t1)
select build, arm, bot,
 sum(type='mount' and feature='executor' and json_extract(payload,'\$.mounted')=1 and $IN),
 sum(feature='flight' and json_extract(payload,'\$.result')='launched' and $IN),
 sum(feature='flight' and json_extract(payload,'\$.result')='launched' and (coalesce(json_extract(payload,'\$.end_x'),json_extract(payload,'\$.to_x')) between -11170 and -11116 and coalesce(json_extract(payload,'\$.end_y'),json_extract(payload,'\$.to_y')) between 516 and 572 and coalesce(json_extract(payload,'\$.end_z'),json_extract(payload,'\$.to_z')) between 35 and 98)),
 sum(feature='flight' and json_extract(payload,'\$.result')='launched' and coalesce(json_extract(payload,'\$.end_x'),json_extract(payload,'\$.to_x')) between -11174 and -11112 and coalesce(json_extract(payload,'\$.end_y'),json_extract(payload,'\$.to_y')) between 514 and 580 and coalesce(json_extract(payload,'\$.end_z'),json_extract(payload,'\$.to_z')) > 80),
 sum(type='objectives_done' and json_extract(payload,'\$.quest')=26290),
 sum(type='turned_in' and json_extract(payload,'\$.quest')=26290),
 sum(payload like '%step_kills_bot%'),
 printf('%.2f', max(case when type='under' and json_extract(payload,'\$.at_x') between -11170 and -11116 and json_extract(payload,'\$.at_y') between 516 and 572 and json_extract(payload,'\$.at_z') between 35 and 98 then json_extract(payload,'\$.depth') else 0 end)),
 printf('%.2f', max(case when type='under' and json_extract(payload,'\$.at_x') between -11170 and -11116 and json_extract(payload,'\$.at_y') between 516 and 572 and json_extract(payload,'\$.at_z') between 35 and 98 then coalesce(json_extract(payload,'\$.left'), json_extract(payload,'\$.depth')) else 0 end))
from ev group by build, arm, bot order by min(t)"
echo
echo "== per arm: mount / dismount / flight-leg events (PST)"
q "with arms as ($ARMS) select a.build, a.arm, $pst, e.subsystem||'.'||e.feature||'.'||e.type, printf('(%.1f, %.1f, %.2f)', e.x, e.y, e.z),
 case when e.feature='flight' then json_extract(e.payload,'\$.result')||' to ('||printf('%.1f, %.1f, %.1f', json_extract(e.payload,'\$.to_x'),json_extract(e.payload,'\$.to_y'),json_extract(e.payload,'\$.to_z'))||')'||coalesce(' end ('||printf('%.1f, %.1f, %.1f', json_extract(e.payload,'\$.end_x'),json_extract(e.payload,'\$.end_y'),json_extract(e.payload,'\$.end_z'))||')','')||coalesce(' why: '||json_extract(e.payload,'\$.why'),'')
      when e.type='mount' then json_extract(e.payload,'\$.summary') else coalesce('spell '||json_extract(e.payload,'\$.spell'),'') end
 from arms a join bot b on b.name=a.bot join event e on e.guid=b.guid and $pst between a.t0 and a.t1
 where (e.feature='executor' and e.type in ('mount','dismount')) or e.feature='flight' order by a.build, e.t"
echo
echo "== surface windows inside the tower, per build: windows, ticks under (>=0.1 yd), ticks put on the surface, deepest left"
q "with arms as ($ARMS) select a.build, count(*), sum(json_extract(e.payload,'\$.samples')), sum(coalesce(json_extract(e.payload,'\$.snapped'),0)), printf('%.2f', max(coalesce(json_extract(e.payload,'\$.left'), json_extract(e.payload,'\$.depth')))), sum(json_extract(e.payload,'\$.outdoors_core')=1)
 from arms a join bot b on b.name=a.bot join event e on e.guid=b.guid and $pst between a.t0 and a.t1
 where e.type='under' and json_extract(e.payload,'\$.at_x') between -11170 and -11116 and json_extract(e.payload,'\$.at_y') between 516 and 572 and json_extract(e.payload,'\$.at_z') between 35 and 98 group by a.build order by min(e.t)"
