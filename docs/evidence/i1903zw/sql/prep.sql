.separator ' | '
create temp table k as select instance_id i, min(started_ms) t0 from keystone_run where run_id=3 group by 1;
create temp table w as select guid,name from bot where name like 'Seichelnim%';
