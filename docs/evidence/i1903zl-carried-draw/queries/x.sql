.separator ' | '
select k.instance_id, (select round(min(cc.begin_ms-k.started_ms)/1000.0,1) from creature_combat cc join unit u on u.id=cc.unit where cc.instance_id=k.instance_id and u.entry in (241808,241813,241814) and cc.begin_x between 4240 and 4330 and cc.begin_y between -5195 and -5135 and cc.begin_ms-k.started_ms>180000),
(select round((min(cc.begin_ms)-k.started_ms)/1000.0,1) from creature_combat cc join unit u on u.id=cc.unit where cc.instance_id=k.instance_id and u.entry=241812),
(select count(*) from event_row e where e.instance_id=k.instance_id and e.type='use_end' and json_extract(e.payload,'$.use_entry') in (245638,245698) and json_extract(e.payload,'$.result')='missed' and e.t-k.started_ms between 180000 and 400000),
(select max(round((e.t-k.started_ms)/1000.0,1)) from event_row e where e.instance_id=k.instance_id and e.type='use_end' and json_extract(e.payload,'$.use_entry') in (245638,245698) and json_extract(e.payload,'$.result')='landed'and e.t-k.started_ms < 400000)
from keystone_run k order by 1;
