-- casts of the Elemental Shaman by spell in the newest run
select json_extract(payload,'$.spell') spell, count(*) from event where run_id=(select max(run_id) from event) and type='cast_verified' and guid=(select guid from bot where name like 'Gouglor%') group by 1 order by 2 desc;
