#!/usr/bin/env bash
# Per (caster_entry, spell) casts seen by the bots' timeline (state added), count and mean interval, map 2825.
DB=/home/accoleon/wowmidnight/stacks/active/slice-i1224/logs/worldserver/bots-events.sqlite
sqlite3 -readonly "$DB" "
with e as (select json_extract(payload,'\$.caster_entry') ce, json_extract(payload,'\$.caster') cn, json_extract(payload,'\$.caster_guid') cg, json_extract(payload,'\$.spell') sp, json_extract(payload,'\$.spell_name') sn, t from event where feature='timeline' and type='entry' and json_extract(payload,'\$.state')='added')
select ce,cn,sp,sn,count(*),count(distinct cg),min(t),max(t) from e where ce>=241000 group by ce,sp order by ce,sp;"
