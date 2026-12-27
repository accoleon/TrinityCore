.separator ' | '
create temp table iv as select k.i,w.guid,w.name,a.t t0,(select min(b.t) from member_aura b where b.guid=a.guid and b.t>a.t and b.spell=386208 and b.what=2) t1,(a.t-k.t0)/1000.0 s
 from member_aura a join w on w.guid=a.guid join k on k.i=a.instance_id where a.spell=386208 and a.what=0 and a.t<k.t0+480000;
.print n total_s_per_key
select count(*),round(sum(t1-t0)/1000.0/(select count(*) from k),1) from iv;
create temp table iv2 as select iv.*,(t1-t0)/1000.0 d,
 (select count(*) from damage_done x where x.guid=iv.guid and x.t between t0-3000 and t0 ) hits_before,
 (select count(*) from damage_done x where x.guid=iv.guid and x.t between t0 and t1 ) hits_in,
 (select coalesce(sum(100.0*x.health_removed/x.max_hp),0) from damage_taken x where x.guid=iv.guid and x.t between t0 and t0+3000) in3,
 (select coalesce(sum(100.0*x.health_removed/x.max_hp),0) from damage_taken x where x.guid=iv.guid and x.t between t0 and t1) inall,
 (select coalesce(sum(100.0*x.health_removed/x.max_hp),0) from damage_taken x where x.guid=iv.guid and x.t between t0-3000 and t0) before3,
 (select 100.0*x.hp/x.max_hp from damage_taken x where x.guid=iv.guid and x.t<=t0 order by x.t desc limit 1) hp
 from iv;
.print fighting before? n total_s/key mean_dur in3 inall
select hits_before>0 f,count(*),round(sum(d)/(select count(*) from k),1),round(avg(d),1),round(avg(in3),1),round(avg(inall),1),round(avg(before3),1) from iv2 group by 1;
select name,round(s,1),round(d,1),hits_before,hits_in,round(before3),round(in3),round(inall),round(hp) from iv2 where name like '%aa' or name like '%af' order by name,s;
