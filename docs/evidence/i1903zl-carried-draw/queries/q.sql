.separator ' | '
create temp table st(i,stand,kill,draw,pulled,dead);
.read ph.sql
create temp table sp as select e.instance_id i, min(t) t from event_row e where 0;
.print == second gather by member: M/s first blow to last kill, and total
create temp table dd as select st.i, b.class c, sum(d.amount) a, st.draw,st.stand,st.kill from damage_done d join bot b on b.guid=d.guid join keystone_run k on k.instance_id=d.instance_id join st on st.i=d.instance_id where st.kill is not null and d.t-k.started_ms between st.draw*1000 and st.kill*1000 group by 1,2;
select c,count(*),round(avg(a/(kill-draw)/1e6),3) mps,round(avg(a)/1e6,1) m from dd group by 1;
select 'party',count(*),round(avg(m),3),round(avg(l),1) from (select i,sum(a)/(kill-draw)/1e6 m,kill-draw l from dd group by i);
.print == first 30 s after the stand
select b.class c,round(sum(d.amount)/30.0/1e6/(select count(*) from st where kill is not null and stand is not null),3) from damage_done d join bot b on b.guid=d.guid join keystone_run k on k.instance_id=d.instance_id join st on st.i=d.instance_id where st.stand is not null and st.kill is not null and d.t-k.started_ms between st.stand*1000 and st.stand*1000+30000 group by 1;
.print == verified casts to the stand
select json_extract(e.payload,'$.spell') sp,st.i,group_concat(cast(round((e.t-k.started_ms)/1000.0-st.stand) as int),' ') from event_row e join keystone_run k on k.instance_id=e.instance_id join st on st.i=e.instance_id where stand is not null and e.type='cast_verified' and sp in (185313,121471,280719,107574,167105,114050,191634,443454) and (e.t-k.started_ms)/1000.0-st.stand between -75 and 65 group by 1,2;
