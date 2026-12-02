-- chase approach rows by result / reason (run_id 3)
select json_extract(payload,'$.result') result, json_extract(payload,'$.why') why, json_extract(payload,'$.target_guid') target_guid, json_extract(payload,'$.target_moved') target_moved, count(*) from event where run_id=3 and feature='navlink' and type='approach' and json_extract(payload,'$.reason')='chase' group by 1,2,3,4;
select count(*) unstick_teleport from event where run_id=3 and payload like '%unstick%' and payload like '%teleport%';
select count(*) chase_short_legs_near_link10 from event where run_id=3 and type='leg' and payload like '%chase_short%' and abs(x+120.35)<8 and abs(y-2174.59)<8;
