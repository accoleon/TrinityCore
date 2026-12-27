.mode list
.separator |
create temp table z as select k.run_id r,k.instance_id i,(select min(begin_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=k.run_id and c.instance_id=k.instance_id and entry=250478) t from keystone_run k;
create temp table w as select z.i,json_extract(payload,'$.result') res,(e.t-z.t)/1e3 s,json_extract(payload,'$.at_tank') at,json_extract(payload,'$.fighting') f,json_extract(payload,'$.soon') soon from event_row e join z on e.run_id=z.r and e.instance_id=z.i and e.type='burst_window' and e.t between z.t-10000 and z.t+90000;
create temp table c as select z.i,entry,(begin_ms-z.t)/1e3 b,(end_ms-z.t)/1e3 e,end_by from z join creature_combat c on c.run_id=r and c.instance_id=z.i join unit u on u.id=c.unit where begin_ms between z.t-60000 and z.t+200000;
.print inst|draw|windows
select z.i,(select printf('%.1f',min(b)) from c where c.i=z.i and entry in(241872,241874,241869,241911,241876) and b>-60),(select group_concat(printf('%s %.1f %d/%d+%d',res,s,at,f,soon),'; ') from w where w.i=z.i) from z;
.print inst|squall|avatar|rumbler|maulers|frost|next pack|sentinel
select z.i,(select printf('%.0f',max(e)) from c where i=z.i and entry=250478),(select printf('%.0f',max(e)) from c where i=z.i and entry=241869 and b<10),(select group_concat(printf('%.0f %s',e,end_by)) from c where i=z.i and entry=241911 and b<10),(select group_concat(printf('%.0f',e)) from c where i=z.i and entry=241872 and b<10),(select group_concat(printf('%.0f',e)) from c where i=z.i and entry=241874 and b<10),(select printf('%.0f',min(b)) from c where i=z.i and entry in(241872,241874) and b>30),(select printf('%.0f',min(b)) from c where i=z.i and entry=244100) from z;
.print aura applications of the rogue
select z.i,group_concat(printf('%.0f',(a.t-z.t)/1e3),' ') from z join member_aura a on a.instance_id=z.i and a.spell=185422 and a.t between z.t-20000 and z.t+100000 and what in (select min(what) from member_aura) group by 1;
.print dmg per member M in 0-10 and 10-25, draw
select b.class,round(sum(case when d.t<z.t then amount+ifnull(absorbed,0) end)/14e6,2) draw,round(sum(case when d.t between z.t and z.t+9999 then amount+ifnull(absorbed,0) end)/14e6,2) f10,round(sum(case when d.t between z.t+10000 and z.t+24999 then amount+ifnull(absorbed,0) end)/14e6,2) f25,round(sum(case when d.t between z.t+25000 and z.t+65000 then amount+ifnull(absorbed,0) end)/14e6,2) f65 from z join damage_done d on d.run_id=z.r and d.instance_id=z.i and d.t between z.t-20000 and z.t+65000 join bot b using(guid) group by 1;
