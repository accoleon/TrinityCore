.separator ' | '
create temp table w as select guid from bot where name like 'Seichelnim%';
create temp table v as select guid,t,json_extract(payload,'$.power_before')/10.0 p,json_extract(payload,'$.spell') s from event_row where feature='rotation' and type='cast_verified' and guid in (select guid from w);
create index temp.vi on v(guid,t);
create temp table b as select guid,t,p,(select t from v x where x.guid=v.guid and x.t>v.t+3000 and x.t<v.t+7000 order by t limit 1) t2,(select p from v x where x.guid=v.guid and x.t>v.t+3000 and x.t<v.t+7000 order by t limit 1) p2 from v where s in (446035,227847) and p<60;
select count(*) bladestorms_begun_below_60_rage,round(avg(p),1) rage_before,round(avg(p2),1) rage_after,round(avg((select count(*) from damage_white d where d.guid=b.guid and d.t between b.t and b.t2 and source_ok)),2) from (select *,1 source_ok from b) b where p2 is not null;
select 'In For The Kill applications',count(*) from member_aura where spell=248622 and guid in (select guid from w);
