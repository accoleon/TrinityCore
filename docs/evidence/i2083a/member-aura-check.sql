.mode list
select 'rows by what', what, count(*) from member_aura a join bot b using(guid) where run_id=3 and b.name like '%ca' group by 2;
select 'span s', (max(t)-min(t))/1000.0, count(*) from member_aura a join bot b using(guid) where run_id=3 and b.name like '%ca';
select 'encounters open', count(*) from encounter where run_id=3;
select 'tank', spell, sum(what in (0,3)) begins, sum(what=1) stacks, sum(what=2) ends, max(stacks) from member_aura a join bot b using(guid) where run_id=3 and b.name='Kedrelca' group by 2 having spell in (188290,391459,273947,81256,195181,77535,55233,48707);
-- never two starts of one aura without an end between, per caster
select 'double starts', count(*) from (select what, lag(what) over (partition by guid,spell,caster order by id) p from member_aura where run_id=3 and guid in (select guid from bot where name like '%ca')) where what=0 and p in (0,1,3);
select 'ends without a start', count(*) from (select what, lag(what) over (partition by guid,spell,caster order by id) p from member_aura where run_id=3 and guid in (select guid from bot where name like '%ca')) where what=2 and (p is null or p=2);
with hit as (select d.id,d.t,d.guid,d.amount from damage_done d join bot b using(guid) where d.run_id=3 and b.name='Kedrelca' and d.spell=49998)
select 'Death Strike', hit.id, hit.amount, (select group_concat(spell||'x'||stacks) from (select spell,caster,stacks,what,row_number() over (partition by spell,caster order by id desc) n from member_aura a where a.run_id=3 and a.guid=hit.guid and a.id<hit.id) where n=1 and what<>2 and spell in (188290,391459,273947,81256,195181,55233)) from hit limit 14;
select 'bytes', name, sum(pgsize) from dbstat where name like 'member_aura%' group by 2;
