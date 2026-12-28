create table if not exists u2 as select u.*,
 exists(select 1 from event_row e where e.guid=u.guid and e.t between t0-100 and u.t and e.type='assist' and payload like '%wait point%') wp,
 exists(select 1 from event_row e where e.guid=u.guid and e.t between t0-100 and u.t and e.type in ('died','resurrection_answer')) dead,
 exists(select 1 from event_row e where e.guid=u.guid and e.t between t0-100 and u.t and e.type='assist' and payload like '%"drop"%') dr
 from u;
.print class: wp, dead, other drop
select sp,case when unv then 'unv' when dis then 'dis' when gd then 'gd' when oor then 'oor' when thr then 'thr' when pw<350 and sp='Arms' or pw<45 and sp='Feral' then 'nopower' else 'none' end k,wp,dead,dr,count(*),sum(t-t0-1400)/1000 s from u2 group by 1,2,3,4,5 having s>8 order by 1,2,7 desc;
