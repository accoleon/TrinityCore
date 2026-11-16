#!/bin/bash
# Item 1066 acceptance over the slice's bots-events.sqlite (times PST). One row per pass: a bot's 26290 credit
# (Guide.quest.objectives_done, step 114) to its 26290 turn-in; the pass's steps 53-55 window opens at its last
# step 111 open (the ride to the door) before the credit.
DB=${1:?events db}
SINCE=${2:-2026-11-16 00:39:12}   # UTC: the first boot of the fixed build with the walk_line event (943757b2fd)
q(){ sqlite3 -readonly -separator ' | ' "$DB" "$1"; }
pst(){ echo "strftime('%H:%M:%f', $1/1000.0, 'unixepoch', '-8 hours')"; }
P="with credit as (select e.guid, e.t from event e where e.type='objectives_done' and json_extract(e.payload,'\$.quest')=26290 and e.t >= strftime('%s','$SINCE')*1000),
 pass as (select c.guid, b.name, c.t credit_t,
   (select max(t) from event o where o.guid=c.guid and o.type='open' and o.feature='step' and json_extract(o.payload,'\$.step')=111 and o.t<c.t) start_t,
   (select min(t) from event o where o.guid=c.guid and o.type='turned_in' and json_extract(o.payload,'\$.quest')=26290 and o.t>c.t) end_t,
   (select min(t) from event o where o.guid=c.guid and o.type='open' and o.feature='step' and json_extract(o.payload,'\$.step')=117 and o.t>c.t
     and o.t <= (select min(t) from event o2 where o2.guid=c.guid and o2.type='turned_in' and json_extract(o2.payload,'\$.quest')=26290 and o2.t>c.t)) s117_t
  from credit c join bot b on b.guid=c.guid)"
echo "== per pass: bot | credit | step 117 open | indoor mount refusal | mount on the doorstep (retry, pos) | ms after the refusal | walk_line hostiles at launch (who) | flight launched (dist) | landed | 42656 engage on step 117 | deaths by 42656 in steps 53-55 | turned in 26290 to"
q "$P select name, $(pst credit_t), $(pst s117_t),
 (select $(pst 'min(t)') from event e where e.guid=pass.guid and e.type='mount' and e.feature='executor' and json_extract(payload,'\$.indoors')=1 and t between s117_t and end_t),
 (select $(pst t)||' '||json_extract(payload,'\$.retry')||' mounted='||json_extract(payload,'\$.mounted')||printf(' (%.1f, %.1f, %.1f)',x,y,z) from event e where e.guid=pass.guid and e.type='mount' and e.feature='executor' and json_extract(payload,'\$.mounted')=1 and t between s117_t and end_t order by t limit 1),
 (select min(t) from event e where e.guid=pass.guid and e.type='mount' and e.feature='executor' and json_extract(payload,'\$.mounted')=1 and t between s117_t and end_t)
  - (select max(t) from event e where e.guid=pass.guid and e.type='mount' and e.feature='executor' and json_extract(payload,'\$.indoors')=1 and t between s117_t and end_t),
 coalesce((select json_extract(payload,'\$.walk_hostiles')||' ('||json_extract(payload,'\$.walk_hostiles_who')||')' from event e where e.guid=pass.guid and e.feature='flight' and json_extract(payload,'\$.result')='launched' and t between s117_t and end_t order by t limit 1),
   'none launched; last walk_line: '||(select json_extract(payload,'\$.hostiles')||' hostiles' from event e where e.guid=pass.guid and e.type='walk_line' and t between s117_t and end_t order by t limit 1)),
 coalesce((select $(pst t)||printf(' %.0f yd to (%.1f, %.1f)', json_extract(payload,'\$.dist'), json_extract(payload,'\$.to_x'), json_extract(payload,'\$.to_y')) from event e where e.guid=pass.guid and e.feature='flight' and json_extract(payload,'\$.result')='launched' and t between s117_t and end_t order by t limit 1),'-'),
 coalesce((select $(pst t) from event e where e.guid=pass.guid and e.feature='flight' and json_extract(payload,'\$.result')='landed' and t between s117_t and end_t order by t limit 1),'-'),
 (select count(*) from event e where e.guid=pass.guid and e.type='engage' and json_extract(payload,'\$.entry')=42656 and t between s117_t and end_t),
 (select count(*) from event e where e.guid=pass.guid and e.type='died' and json_extract(payload,'\$.killer_entry')=42656 and t between start_t and end_t),
 (select json_extract(payload,'\$.entry') from event e where e.guid=pass.guid and e.type='turned_in' and t=end_t)
 from pass order by credit_t"
echo
echo "== per pass: 42656 engages and every death in steps 53-55 (step 111 open .. turn-in)"
q "$P select name, $(pst e.t), e.subsystem||'.'||e.feature||'.'||e.type, printf('(%.1f, %.1f, %.1f)', e.x, e.y, e.z), coalesce(json_extract(e.payload,'\$.started_by'), json_extract(e.payload,'\$.killer_entry')) from pass join event e on e.guid=pass.guid and e.t between pass.start_t and pass.end_t
 where (e.type='engage' and json_extract(e.payload,'\$.entry')=42656) or e.type='died' order by e.t"
echo
echo "== regression: every flight launched under 150 yd, and why (walk_hostiles); short mounted legs checked with no hostile on the line and not flown"
q "select count(*), sum(json_extract(payload,'\$.walk_hostiles') > 0) from event where feature='flight' and type='leg' and json_extract(payload,'\$.result')='launched' and json_extract(payload,'\$.dist') < 150"
q "select b.name, $(pst e.t), printf('%.0f yd to (%.1f, %.1f)', json_extract(payload,'\$.dist'), json_extract(payload,'\$.to_x'), json_extract(payload,'\$.to_y')), json_extract(payload,'\$.walk_hostiles_who') from event e join bot b using(guid) where feature='flight' and type='leg' and json_extract(payload,'\$.result')='launched' and json_extract(payload,'\$.dist') < 150 order by t"
echo "-- walk_line checks with hostiles=0 (distinct targets) and launches within 2 s after one, per bot"
q "select b.name, count(*), count(distinct printf('%.0f,%.0f', json_extract(payload,'\$.to_x'), json_extract(payload,'\$.to_y'))),
 (select count(*) from event f where f.guid=e.guid and f.feature='flight' and json_extract(f.payload,'\$.result')='launched' and exists (select 1 from event w where w.guid=f.guid and w.type='walk_line' and json_extract(w.payload,'\$.hostiles')=0 and w.t between f.t-2000 and f.t and abs(json_extract(w.payload,'\$.to_x')-json_extract(f.payload,'\$.to_x'))<1 and abs(json_extract(w.payload,'\$.to_y')-json_extract(f.payload,'\$.to_y'))<1))
 from event e join bot b using(guid) where e.type='walk_line' and json_extract(payload,'\$.hostiles')=0 group by b.name"
