-- params :ENC; echo guids from encounter_target
with e as (select opened_ms o from encounter where id=:ENC),
p as (select guid from encounter_player where encounter=:ENC and role!='healer' and role!='tank'),
ech as (select printf('%010X', target_guid) h from encounter_target where encounter=:ENC and entry=263050),
d as (select ev.t, ev.guid, substr(json_extract(payload,'$.target_guid'),-10) g, json_extract(payload,'$.killed') k from event ev
      where ev.subsystem='Combat' and ev.feature='damage' and ev.type in ('done','white') and ev.guid in (select guid from p)
      and json_extract(payload,'$.target')='Echo of Jawae' and ev.t between (select o from e) and (select o from e)+240000),
deaths as (select g, max(t) td from d group by g),
first as (select g, td from deaths order by td limit 1),
second as (select g from deaths where g != (select g from first))
select :ENC enc,
  round(((select td from first)-(select o from e))/1000.0,1) e1_dead_s,
  round(((select max(td) from deaths)-(select o from e))/1000.0,1) e2_dead_s,
  (select count(distinct guid) from d where g=(select g from second) and t < (select td from first)) dealers_on_e2_before,
  (select group_concat(gap) from (select round((min(t)-(select td from first))/1000.0,1) gap from d where g=(select g from second) and t>(select td from first) group by guid order by gap)) gaps_s;
