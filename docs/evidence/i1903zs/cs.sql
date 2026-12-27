.separator ' | '
create temp table w as select guid from bot where name like 'Seichelnim%';
create temp table cs as select guid,target,t from damage_done where spell=167105 and guid in (select guid from w);
create index temp.ci on cs(guid,target,t);
create temp table cst as select distinct guid,t from cs;
create index temp.cti on cst(guid,t);
create temp table h as select d.spell,d.amount,exists(select 1 from cs where cs.guid=d.guid and cs.target=d.target and cs.t between d.t-10000 and d.t-1) deb,exists(select 1 from cst where cst.guid=d.guid and cst.t between d.t-10000 and d.t-1) win from damage_done d where d.guid in (select guid from w) and d.spell in (50622,446005,845,7384,12294,260798,388539,445579,315961,1300660,1269383,262115) and not d.flags&2;
select spell,count(*),round(avg(deb),3) debuffed,round(avg(win),3) in_window,round(avg(case when deb then amount end)) with_deb,round(avg(case when not deb then amount end)) without from h group by 1;
.print bladestorm starts by age of last colossus smash
select case when a is null then 'none' when a<1500 then '<1.5' when a<4000 then '<4' when a<10000 then '<10' else '>10' end g,count(*) from (select b.t-(select max(t) from cst where cst.guid=b.guid and cst.t<=b.t+50) a from member_aura b where b.spell=446035 and b.what=0 and b.guid in (select guid from w)) group by 1;
.print rows on the target
select spell,what,count(*) from member_aura where spell in (208086,445836) group by 1,2;
