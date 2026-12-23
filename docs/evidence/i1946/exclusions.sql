-- Each BotTargetMgr exclusion (the unreachable row with closest_yd): the no-path (path_type 8) chase rows of
-- that spawn seen by the same bot and by any bot, and the engages of that creature by the bot afterwards.
with g as (select distinct json_extract(payload,'$.spawn_id') spawn, substr(json_extract(payload,'$.unit'),-10) guid
           from event where type='unreachable' and json_extract(payload,'$.spawn_id') is not null
           union select json_extract(payload,'$.spawn'), substr(json_extract(payload,'$.guid'),-10) from event
           where subsystem='Guide' and type='skip_unreachable'),
x as (select id,t,guid,json_extract(payload,'$.spawn') spawn, json_extract(payload,'$.ms') ms from event
      where subsystem='Combat' and type='unreachable' and json_extract(payload,'$.closest_yd') is not null)
select x.id, time(x.t/1000,'unixepoch','localtime') pdt_or_pst, b.name, x.spawn, x.ms,
 (select group_concat(e.id) from event e where e.guid=x.guid and e.type='unreachable' and json_extract(e.payload,'$.spawn_id')=x.spawn and json_extract(e.payload,'$.path_type')=8 and e.id<x.id) own_chase_rows,
 (select min(e.id) from event e where e.type='unreachable' and json_extract(e.payload,'$.spawn_id')=x.spawn and json_extract(e.payload,'$.path_type')=8 and e.id<x.id) any_chase_row,
 (select group_concat(e.id) from event e, g where g.spawn=x.spawn and e.guid=x.guid and e.type='engage' and e.id>x.id and substr(json_extract(e.payload,'$.guid'),-10)=g.guid) engages_after
from x join bot b on b.guid=x.guid where b.name in ('Skyone','Skytwo') order by x.id;
