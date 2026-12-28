create temp table s as select guid,t/1000 sec,count(distinct target) n from damage_done where run_id=3 and guid in (105,125,145,165) group by 1,2;
create temp table a as select guid,t,what from member_aura where run_id=3 and spell=13877 and guid in (105,125,145,165); create index temp.ai on a(guid,t);
.print seconds by own creatures struck: n, share with Blade Flurry up
select case when n>=8 then '8+' when n>=5 then '5-7' when n>=2 then '2-4' else '1' end k,count(*),round(avg(coalesce((select what<>2 from a where a.guid=s.guid and a.t<=s.sec*1000+500 order by a.t desc limit 1),0)),2) from s group by 1;
