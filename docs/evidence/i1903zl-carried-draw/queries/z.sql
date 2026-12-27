.separator ' | '
create temp table ev as select e.instance_id i, (e.t-k.started_ms)/100/10.0 s, substr(json_extract(e.payload,'$.bot'),1,9) n, e.feature f,e.type ty, e.payload p, b.name bn from event_row e join keystone_run k on k.instance_id=e.instance_id left join bot b on b.guid=e.guid where e.t-k.started_ms between 180000 and 330000;
.print == how the last urn's orders ended
select i,s,n,json_extract(p,'$.state'),json_extract(p,'$.reason'),json_extract(p,'$.age_ms') from ev where ty='order' and json_extract(p,'$.kind')='gate' and json_extract(p,'$.spawn')=12190013 and i in (1,7,8,9,11) and json_extract(p,'$.state')<>'accepted' order by i,s;
.print == ended unfired per set
select json_extract(p,'$.state') st,json_extract(p,'$.reason') r,count(*),count(distinct i) from ev where ty='order' and json_extract(p,'$.kind')='gate' and st in ('cancelled','expired','refused','missed','replaced') group by 1,2;
.print == the holder's rows after
select i,s,f,ty,substr(p,55,150) from ev where ((i=1 and bn like 'Flarn%' and s between 238 and 267) or (i=8 and bn like 'Flarn%' and s between 268 and 292)) and f in ('gate','follow','avoid','steer','owner','step','pull') and ty in ('follow','stop','hold','use','turned_back','hazard','claim','refused') order by i,s limit 40;
