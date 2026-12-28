-- the gates that refuse the Arms Warrior and the Elemental Shaman in the gaps of 1.8 s and more between two casts, with damage dealt in the 3 s round it
create temp table c as select guid,t,json_extract(payload,'$.spell') s from event_row where guid in (99,119,139,159,100,120,140,160) and feature='rotation' and type='cast_verified';
create temp table g as select guid,t0,t from (select guid,t,lag(t) over (partition by guid order by t) t0 from c) where t-t0 between 2300 and 15000;
.print gaps: class, n, seconds
select (guid%20=0) ele, count(*), sum(t-t0)/1000 from g group by 1;
.print gates in the gaps
select (g.guid%20=0) ele, json_extract(e.payload,'$.gate') gate, json_extract(e.payload,'$.spell') sp, count(distinct g.t0) n from g join event_row e on e.guid=g.guid and e.t between g.t0+1000 and g.t and e.feature='rotation' and e.type='cast' and json_extract(e.payload,'$.what')='not_cast' group by 1,2,3 having n>=8 order by 1,4 desc;
.print the spell cast before the gap
select (g.guid%20=0) ele, c.s, count(*), sum(g.t-g.t0)/1000 from g join c on c.guid=g.guid and c.t=g.t0 group by 1,2 order by 1,4 desc limit 40;
