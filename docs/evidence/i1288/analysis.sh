D=$1
sqlite3 -readonly -header -column $D "
with w as (select guid, ((guid-84)/5) party, ((guid-84)%5) pos from (select distinct guid from event where guid between 84 and 108)),
dmg as (select guid, sum(json_extract(payload,'\$.amount')) d from event where feature='damage' and type='done' and guid between 84 and 108 group by guid),
cmb as (select guid, sum(json_extract(payload,'\$.ms'))/1000.0 s from event where feature='rotation' and type='fight_end' and guid between 84 and 108 group by guid)
select w.party, case w.pos when 2 then 265 when 3 then 266 when 4 then 267 end spec, w.guid, dmg.d, round(cmb.s,0) combat_s, round(dmg.d/cmb.s,0) dps from w join dmg using(guid) join cmb using(guid) where w.pos>=2 order by spec, party"
echo; sqlite3 -readonly -header -column $D "select ((guid-84)%5) pos, json_extract(payload,'\$.spell') spell, type, count(*) n from event where subsystem='Combat' and feature='rotation' and type in ('cast_verified','cast_unverified','cast') and guid between 86 and 108 and ((guid-84)%5)>=2 group by 1,2,3 order by 1,4 desc" | head -80
