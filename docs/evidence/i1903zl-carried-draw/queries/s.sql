.separator ' | '
create temp table h as select cc.instance_id i,(cc.begin_ms-k.started_ms)/1000.0 b,(cc.end_ms-k.started_ms)/1000.0 e,cc.end_by eb,u.low low,u.name n from creature_combat cc join keystone_run k on k.instance_id=cc.instance_id join unit u on u.id=cc.unit where u.entry=241812;
.print == boss pulled, ended
select i,round(min(b)),round(max(e)),group_concat(eb) from h where b<450 and e<560 group by i;
