.headers on
with r as (select e.guid g,min(e.id) id,min(e.t) t,b.name n from event e join bot b using(guid) where (b.name like 'Rf%' or b.name like 'Rb%') and type='revived' group by e.guid)
select n, r.id revived_id, max(e.t)-r.t window_ms, (select count(*) from event d where d.guid=r.g and d.type='died' and d.t<=r.t) deaths_before,
 sum(e.type='walk_reject') walk_reject, sum(e.type='walk_reject' and payload like '%above_ground%') above_ground,
 sum(e.type='blocked') blocked, sum(payload like '%hop_failed%') hop_failed, sum(e.type='bot_stopped') stopped, sum(e.type='died') died_again
 from event e join r on r.g=e.guid where e.id>=r.id and e.t<=r.t+120000 group by n;
with r as (select e.guid g,min(e.id) id,min(e.t) t,b.name n from event e join bot b using(guid) where b.name like 'Rf%' and type='revived' group by e.guid)
select n,e.id,e.t-r.t ms,e.feature||'.'||e.type ty,round(e.x,1) x,round(e.y,1) y,round(e.z,1) z,json_extract(payload,'$.outcome') outcome,json_extract(payload,'$.how') how,json_extract(payload,'$.result') result,json_extract(payload,'$.reason') reason from event e join r on r.g=e.guid where e.id>r.id and e.t<=r.t+120000 and (e.type in ('hop_done','trip_close','walk_reject','bot_stopped','died') or e.feature||e.type='flightleg' ) order by n,e.id;
