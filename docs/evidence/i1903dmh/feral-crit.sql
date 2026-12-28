create temp table w as select guid,t,crit_pct/1000.0 c,crit_rating r,cast(substr(auras,instr(auras,'1310414:')+8,6) as real) a, instr(auras,'1310414:')>0 has, (select stacks from member_aura m where m.guid=d.guid and m.spell=1310414 and m.t<=d.t order by m.t desc limit 1) st, outcome from damage_white d where run_id=3 and guid in (104,124,144,164);
.print amount per stack, n
select has, round(a/st,1), count(*) from w where st>0 group by 1,2 order by 3 desc limit 6;
.print stacks bucket: mean amount, rating, chance, seen crit
select has*(st/4*4),round(avg(a)),round(avg(r)),round(avg(c),1),round(100.0*avg(outcome like '%crit%'),1),count(*) from w group by 1;
.print mean over all white: chance and seen
select round(avg(c),2),round(100.0*avg(outcome like '%crit%'),2),count(*) from w;
