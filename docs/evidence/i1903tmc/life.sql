-- the share of dealers' samples aimed at each kind of creature while a tomb stands, by set; and how long a no-strike wave's members stay
.mode list
.separator " | "
with tomb as (select c.instance_id i, c.begin_ms b, c.end_ms e from creature_combat c join unit u on u.id=c.unit where u.entry=246591 and c.end_ms is not null),
 sec as (select distinct s.guid g, s.t t, s.target tg, s.flags f from tomb join member_sample s on s.instance_id=tomb.i and s.t between tomb.b and tomb.e
   join keystone_member k on k.guid=s.guid and k.role='dps')
select coalesce(u.name,'none'), count(*), round(100.0*count(*)/(select count(*) from sec),1)||' %' from sec left join unit u on u.id=sec.tg group by 1 order by 2 desc limit 8;
