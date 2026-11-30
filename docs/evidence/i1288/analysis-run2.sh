#!/bin/sh
# usage: analysis-run2.sh <bots-events.sqlite> <t0_ms> <t1_ms>
# Per-party damage per in-combat second for the warlocks (guid 84+5p: +2 Affliction 265, +3 Demonology 266, +4 Destruction 267),
# Demonology per-spell damage share, deaths and wipes, summon pet casts by Demonology, summon life spans.
D=$1; T0=$2; T1=$3
Q="sqlite3 -readonly -header -column $D"
$Q "with w as (select * from event where t between $T0 and $T1 and guid between 84 and 108),
dmg as (select guid, sum(json_extract(payload,'\$.amount')) d from w where feature='damage' and type='done' group by guid),
cmb as (select guid, sum(json_extract(payload,'\$.ms'))/1000.0 s from w where feature='rotation' and type='fight_end' group by guid)
select (guid-84)/5 party, case (guid-84)%5 when 2 then 265 when 3 then 266 when 4 then 267 end spec, guid, dmg.d damage, round(cmb.s,0) combat_s, round(dmg.d/cmb.s,0) dps
from dmg join cmb using(guid) where (guid-84)%5>=2 order by spec, party"
echo
$Q "with w as (select * from event where t between $T0 and $T1 and guid between 84 and 108 and (guid-84)%5=3 and feature='damage' and type='done')
select json_extract(payload,'\$.spell') spell, coalesce(json_extract(payload,'\$.source'),'(self)') source_name, json_extract(payload,'\$.source_entry') source_entry, count(*) hits, sum(json_extract(payload,'\$.amount')) damage,
round(100.0*sum(json_extract(payload,'\$.amount'))/(select sum(json_extract(payload,'\$.amount')) from w),1) pct
from w group by 1, case when source_entry in (55659,98035) then source_entry else source_name end order by damage desc"
echo
$Q "select feature, type, count(*) n from event where t between $T0 and $T1 and guid between 84 and 108 and ((feature='death' and type='died') or (feature='wipe' and type='wipe' and json_extract(payload,'\$.result')='detected')) group by 1,2"
echo
$Q "select guid, json_extract(payload,'\$.spell') spell, type, count(*) n from event where t between $T0 and $T1 and guid between 84 and 108 and (guid-84)%5=3 and feature='rotation' and type in ('cast_verified','cast_unverified') and json_extract(payload,'\$.spell') in (688,697,712,691,30146,105174,104316) group by 1,2,3 order by 1,2"
echo
# summon life: per cast of Call Dreadstalkers (summon duration 12 s) / Hand of Gul'dan (Wild Imp 40 s, or until its energy is spent),
# the last hit of that summon entry credited to the caster before the next cast of the same spell (or 60 s; a bot's last cast
# in the window has no next cast and is left out); the cast row is
# written up to ~1 s after the summon's first hit, so each window is shifted back 1 s; a cast_unverified row whose why is
# 'the core applied nothing measurable' (the dummy hit a full-health target) is a cast that summoned
$Q "with c as (select guid, t, json_extract(payload,'\$.spell') spell, lead(t) over (partition by guid, json_extract(payload,'\$.spell') order by t) nt
  from event where t between $T0 and $T1 and guid between 84 and 108 and (guid-84)%5=3 and feature='rotation' and (type='cast_verified' or (type='cast_unverified' and json_extract(payload,'\$.why') like 'the core applied nothing%')) and json_extract(payload,'\$.spell') in (104316,105174)),
h as (select guid, t, json_extract(payload,'\$.source_entry') e from event where t between $T0 and $T1+60000 and feature='damage' and type='done' and json_extract(payload,'\$.source_entry') in (55659,98035)),
s as (select c.spell, c.guid, c.t, (select max(h.t) from h where h.guid=c.guid and h.e=case c.spell when 104316 then 98035 else 55659 end and h.t>c.t-1000 and h.t<min(coalesce(c.nt, c.t+60000), c.t+60000)-1000) last_hit from c where c.nt is not null)
select spell, count(*) casts, count(last_hit) with_hits, round(min((last_hit-t)/1000.0),1) min_s, round(avg((last_hit-t)/1000.0),1) avg_s, round(max((last_hit-t)/1000.0),1) max_s from s group by spell"
