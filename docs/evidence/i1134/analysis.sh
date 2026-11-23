D=${1:-/home/accoleon/wowmidnight/stacks/active/slice-i1134/logs/worldserver/bots-events.sqlite}
sqlite3 -readonly -header $D "
select 'silverlaine fights' k, json_extract(payload,'\$.group') grp, count(*) n from event where subsystem='Group' and feature='pull' and type='kill' and json_extract(payload,'\$.entry')=3887 group by 2;
select 'sl lost_sight rows' k, count(*) n, sum(json_extract(payload,'\$.victim_x') is null) no_xyz,
 sum(sqrt((json_extract(payload,'\$.victim_x')-x)*(json_extract(payload,'\$.victim_x')-x)+(json_extract(payload,'\$.victim_y')-y)*(json_extract(payload,'\$.victim_y')-y))<=10) within10
 from event where subsystem='Combat' and feature='spacing' and type='posture' and json_extract(payload,'\$.what')='dps_spot_none' and json_extract(payload,'\$.reason')='lost_sight' and json_extract(payload,'\$.victim')='Baron Silverlaine';
select 'all dps_spot_none lost_sight' k, json_extract(payload,'\$.victim') v, map, count(*) n, count(distinct guid) bots from event where subsystem='Combat' and feature='spacing' and type='posture' and json_extract(payload,'\$.what')='dps_spot_none' and json_extract(payload,'\$.reason')='lost_sight' group by 2,3;
select 'sight_hitsphere' k, json_extract(payload,'\$.victim') v, map, count(*) n, count(distinct guid) bots, round(min(json_extract(payload,'\$.victim_yd')),1) minyd, round(max(json_extract(payload,'\$.victim_yd')),1) maxyd from event where subsystem='Combat' and feature='spacing' and type='posture' and json_extract(payload,'\$.what')='sight_hitsphere' group by 2,3;
"
