attach 'file:/home/accoleon/wowmidnight-runtime/cache/telemetry-zst/951262ccf81add31/bots-events.sqlite?mode=ro' as o;
drop table if exists oc; drop table if exists oh;
create table oc as select json_extract(payload,'$.instance_id') i,json_extract(payload,'$.caster_entry') entry,json_extract(payload,'$.caster_guid') unit,json_extract(payload,'$.spell') ability,t/1000.0 t,type from o.event_row where feature='timeline' and type in ('enemy_cast_begin','enemy_cast','enemy_cast_end');
create table oh as select c.instance_id i,u.entry entry,u.low unit,min(c.begin_ms)/1000.0 t0,max(c.end_ms)/1000.0 t1 from o.creature_combat c join o.unit u on u.id=c.unit group by 1,2,3;
