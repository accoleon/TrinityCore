.separator ' | '
create temp table k as select m.guid g, r.started_ms s, r.run_id run from keystone_run r join keystone_member m on m.keystone_run=r.id where m.spec=261 and r.level=21;
create temp table c as select e.guid g, e.t-coalesce(json_extract(payload,'$.read_ms'),0) t, json_extract(payload,'$.spell') s, json_extract(payload,'$.power_before') en from event_row e join k on k.g=e.guid and k.run=e.run_id where feature='rotation' and type in ('cast_verified','cast_unverified') and e.t between k.s and k.s+:until*1000;
create index temp.ci on c(g,t);
create temp table a as select a.guid g, a.t, a.spell, a.what, a.stacks, a.duration_ms d, lead(a.t) over (partition by a.guid,a.spell order by a.t,a.id) nx from member_aura a join k on k.g=a.guid and k.run=a.run_id where a.spell in (185422,1269163,196911,121471,462128,1309274,11327,1784,115191) and a.t between k.s-60000 and k.s+:until*1000+5000;
create index temp.ai on a(g,spell,t);
create temp table st as select c.*, 
 coalesce((select what<>2 from a where a.g=c.g and a.spell=185422 and a.t<c.t-5 order by a.t desc limit 1),0) dance,
 coalesce((select what<>2 from a where a.g=c.g and a.spell=121471 and a.t<c.t-5 order by a.t desc limit 1),0) blades,
 coalesce((select what<>2 from a where a.g=c.g and a.spell=1269163 and a.t<c.t-5 order by a.t desc limit 1),0) aa,
 coalesce((select case what when 2 then 0 else stacks end from a where a.g=c.g and a.spell=196911 and a.t<c.t-5 order by a.t desc limit 1),0) tech,
 (select max(d.t) from c d where d.g=c.g and d.s=185313 and d.t<c.t) ld,
 (select count(distinct target) from damage_done x where x.guid=c.g and x.spell=c.s and x.t between c.t-60 and c.t+350) tg,
 case when s in (196819,441776,319175,280719) then 'F' when s in (53,185438,197835,426591) then 'B' else 'o' end kd
 from c where s in (196819,441776,319175,280719,53,185438,197835,426591,114014,1856,185313,121471);
create temp table f as select st.*, case when kd='F' and ld is not null then (select count(*) from st y where y.g=st.g and y.kd='F' and y.t>st.ld and y.t<=st.t) end rk from st;
select 'finishers a party', round(count(*)*1.0/(select count(*) from k),1),'in Dance',round(avg(dance),3),'supercharged (first two after a Dance)',round(avg(rk<=2),3),'supercharged with Ancient Arts',round(sum(rk<=2 and aa)*1.0/sum(rk<=2),3),'supercharged without it, 5 or more stored',sum(rk<=2 and not aa and tech>=5) from f where kd='F';
select 'the same without Secret Technique', sum(rk<=2),round(sum(rk<=2 and aa)*1.0/sum(rk<=2),3) from f where kd='F' and s<>280719;
select 'Shuriken Storm: casts, share on 0 to 2 targets, mean targets', count(*),round(avg(tg<=2),3),round(avg(tg),2) from f where s=197835;
select 'builders and finishers cast at 100 energy, at 90 or more', round(avg(en>=100),3),round(avg(en>=90),3) from f where kd<>'o' and en>=0;
create temp table gp as select g,t t1,lead(t) over (partition by g order by t) t2,lead(en) over (partition by g order by t) e2 from f where kd<>'o' or s=114014;
select 'seconds a party beyond 1.05 s between two attacks (gaps to 12 s), and those that end at 100 energy', round(sum(t2-t1-1050)/1000.0/(select count(*) from k),1), round(sum(case when e2>=100 then t2-t1-1050 end)/1000.0/(select count(*) from k),1) from gp where t2-t1 between 1300 and 12000;
select 'deaths in the window: all members, Rogues', count(*), coalesce(sum(m.spec=261),0) from event_row e join keystone_member m on m.guid=e.guid join keystone_run r on r.id=m.keystone_run and r.run_id=e.run_id where e.type='died' and e.t between r.started_ms and r.started_ms+:until*1000;
