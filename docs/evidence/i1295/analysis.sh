#!/bin/sh
# usage: analysis.sh <bots-events.sqlite> <t0_ms> <t1_ms> [Server.log]
# Item 1295 layout: guid 93+5p = tank (warrior), +1 healer (priest), +2 Affliction 265, +3 Demonology 266, +4 Destruction 267 of party p.
# Per-party damage per in-combat second for the warlocks (pooled median and worst per spec), Demonology per-spell damage share,
# deaths and wipes, Demonbolt 264178 / Power Siphon 264130 cast rows per Demonology bot; with the Server.log, the Demonic Core
# 264173 rolls (spells.warlock debug line) per bot and source - grants against rolls.
D=$1; T0=$2; T1=$3; LOG=$4
Q="sqlite3 -readonly -header -column $D"
G0=93; G1=117
# the finder's parties: instance id and its members at run.enter
$Q "select json_extract(payload,'\$.instance_id') instance, group_concat(distinct guid) guids from event where t between $T0 and $T1 and feature='run' and type='enter' and guid between $G0 and $G1 group by 1"
echo
$Q "with w as (select * from event where t between $T0 and $T1 and guid between $G0 and $G1),
dmg as (select guid, sum(json_extract(payload,'\$.amount')) d from w where feature='damage' and type='done' group by guid),
cmb as (select guid, sum(json_extract(payload,'\$.ms'))/1000.0 s from w where feature='rotation' and type='fight_end' group by guid)
select (guid-$G0)/5 party, case (guid-$G0)%5 when 2 then 265 when 3 then 266 when 4 then 267 end spec, guid, dmg.d damage, round(cmb.s,0) combat_s, round(dmg.d/cmb.s,0) dps
from dmg join cmb using(guid) where (guid-$G0)%5>=2 order by spec, party"
echo
# pooled median (middle of 5) and worst per spec
$Q "with w as (select * from event where t between $T0 and $T1 and guid between $G0 and $G1),
dmg as (select guid, sum(json_extract(payload,'\$.amount')) d from w where feature='damage' and type='done' group by guid),
cmb as (select guid, sum(json_extract(payload,'\$.ms'))/1000.0 s from w where feature='rotation' and type='fight_end' group by guid),
r as (select case (guid-$G0)%5 when 2 then 265 when 3 then 266 when 4 then 267 end spec, dmg.d/cmb.s dps from dmg join cmb using(guid) where (guid-$G0)%5>=2),
o as (select spec, dps, row_number() over (partition by spec order by dps) rn, count(*) over (partition by spec) n from r)
select spec, n bots, round(max(case when rn=(n+1)/2 then dps end),0) median, round(min(dps),0) worst from o group by spec order by spec"
echo
$Q "with w as (select * from event where t between $T0 and $T1 and guid between $G0 and $G1 and (guid-$G0)%5=3 and feature='damage' and type='done')
select json_extract(payload,'\$.spell') spell, coalesce(json_extract(payload,'\$.source'),'(self)') source_name, json_extract(payload,'\$.source_entry') source_entry, count(*) hits, sum(json_extract(payload,'\$.amount')) damage,
round(100.0*sum(json_extract(payload,'\$.amount'))/(select sum(json_extract(payload,'\$.amount')) from w),1) pct
from w group by 1, case when source_entry in (55659,98035) then source_entry else source_name end order by damage desc limit 12"
echo
$Q "select feature, type, count(*) n from event where t between $T0 and $T1 and guid between $G0 and $G1 and ((feature='death' and type='died') or (feature='wipe' and type='wipe' and json_extract(payload,'\$.result')='detected')) group by 1,2"
echo
$Q "select guid, json_extract(payload,'\$.spell') spell, type, count(*) n from event where t between $T0 and $T1 and guid between $G0 and $G1 and (guid-$G0)%5=3 and feature='rotation' and type in ('cast_verified','cast_unverified') and json_extract(payload,'\$.spell') in (264178,264130,686,104316,105174) group by 1,2,3 order by 1,2,3"
if [ -n "$LOG" ]; then
  echo
  echo "Demonic Core 264173 rolls (the whole Server.log given: this boot): owner (guid), source, rolls, granted"
  grep -o "Demonic Core 264173: owner '[A-Za-z]*' ([0-9]*) source [a-z_]* guardian [0-9]* chance [0-9]* granted [01]" "$LOG" |
    awk '{g=$5" "$6; s=$8; n[g" "s]++; if ($NF==1) k[g" "s]++} END {for (x in n) printf "%s %d %d\n", x, n[x], k[x]+0}' | sort
fi
