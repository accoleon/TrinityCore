.headers on
.mode column
select 'mechanic_skip' src, json_extract(e.payload,'$.quest') quest, count(*) n, count(distinct b.name) bots from event e join bot b on b.guid=e.guid where substr(b.name,1,3) in ('Zhz','Zhr','Ziz','Zir') and e.type='mechanic_skip' group by 2;
select e.subsystem||'.'||e.feature||'.'||e.type ev, json_extract(e.payload,'$.kind') kind, json_extract(e.payload,'$.quest') quest, json_extract(e.payload,'$.entry') entry, json_extract(e.payload,'$.outcome') outcome, count(*) n, max(json_extract(e.payload,'$.total_to')-json_extract(e.payload,'$.total_from')) credit from event e join bot b on b.guid=e.guid where substr(b.name,1,3) in ('Zhz','Zhr','Ziz','Zir') and json_extract(e.payload,'$.kind') in ('interacting','spawnless_objective','bound_step') group by 1,2,3,4,5;
