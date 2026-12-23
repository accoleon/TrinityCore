-- Each BotTargetMgr exclusion of the final build and the rule that made it: `engages` counts the engages the bot
-- itself started on a creature in the 8 s before. None = the unhit rule (`ms` runs from the pick); one = the no-path
-- total across fights.
select u.id, u.guid, json_extract(u.payload,'$.spawn') spawn, json_extract(u.payload,'$.ms') ms,
 u.t-(select max(d.t) from event d where d.guid=u.guid and d.type='decision' and d.id<u.id) since_decision_ms,
 (select count(*) from event e where e.guid=u.guid and e.type='engage' and e.id<u.id and e.t>u.t-8000
   and json_extract(e.payload,'$.started_by')='bot') engages
from event u where u.guid>96 and u.id>4390 and u.type='unreachable' and json_extract(u.payload,'$.spawn') is not null;
