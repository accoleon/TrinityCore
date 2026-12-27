.separator ' '
.timeout 60000
create temp table rg as select distinct guid from keystone_member where spec=261;
create temp table c as select guid g,t,json_extract(payload,'$.spell') s,json_extract(payload,'$.power_before') e from event_row where guid in rg and feature='rotation' and type in ('cast_verified','cast_unverified');
create index temp.ci on c(g,s,t);
select 'blades',count(*) from c where s=121471;
with b as (select g,t from c where s=121471),
 d as (select b.*,(select min(abs(x.t-b.t)) from c x where x.g=b.g and x.s=185313 and x.t between b.t-9000 and b.t+16000) dance,
 (select min(x.t-b.t) from c x where x.g=b.g and x.s=185313 and x.t between b.t+3000 and b.t+16000) dance2,
 (select max(x.t-b.t) from c x where x.g=b.g and x.s=426591 and x.t between b.t-9000 and b.t+16000) gb,
 (select min(x.t-b.t) from c x where x.g=b.g and x.s=280719 and x.t between b.t-1000 and b.t+16000) st,
 (select min(x.t-b.t) from member_aura x where x.guid=b.g and x.spell=1297761 and x.what=0 and x.t between b.t-9000 and b.t+16000) tr from b)
select 'median-ish',avg(dance),sum(dance is null),sum(dance>1500),avg(dance2),sum(dance2 is null),avg(gb),sum(gb is null),sum(gb>1500),avg(st),sum(st is null),sum(st>3000),sum(st>6000),avg(tr),sum(tr is null),sum(tr>1500) from d;
select 'energy at finishers/builders', s, count(*), round(avg(e),1), sum(e>=95) from c where s in (196819,441776,319175,280719,185438,197835,53) group by s;
select 'gates', json_extract(payload,'$.gate') g, json_extract(payload,'$.spell') s, count(*) n from event_row where guid in rg and feature='rotation' and type='cast' and json_extract(payload,'$.what')='not_cast' group by 2,3 having n>40 order by n desc limit 50;
select 'dance: ms since the cast before, to the cast after', avg(p), sum(p<900), avg(n), count(*) from (select (select min(d.t-x.t) from c x where x.g=d.g and x.t<=d.t and x.t>d.t-5000 and x.s in (426591,197835,53,185438,196819,441776,319175,280719)) p,(select min(x.t-d.t) from c x where x.g=d.g and x.t>=d.t and x.t<d.t+8000 and x.s in (426591,197835,53,185438,196819,441776,319175,280719)) n from c d where d.s=185313);
