-- per set: the forecast at the wave's start and how early the dealers that stay leave Pulverize
.mode list
.separator " | "
select 'waves in a strike', count(*), 'forecast under 7000 ms', sum(ms<7000), 'under 4600 ms', sum(ms<4600) from (select json_extract(payload,'$.strike_ms') ms from event_row where type='root_wave' and json_extract(payload,'$.in_strike')>0 and json_extract(payload,'$.strike_ms')>=0);
select 'root ender', json_extract(payload,'$.name'), 'casts', count(*) from event_row where type='root_free' group by 2 order by 4 desc;
select 'kept off a tomb', json_extract(payload,'$.why'), count(*) from event_row where type='kill_first_kept_off' and json_extract(payload,'$.entry')=246591 group by 2 order by 3 desc;
