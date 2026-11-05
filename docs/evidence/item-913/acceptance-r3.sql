-- Item 913 rev 3 (rebased onto bots 28e9880377, Bot.Steer.WalkValidator default 2): sqlite3 -readonly -header -column <bots-events.sqlite> < acceptance-r3.sql
-- guid 33 = Tsteer. Fixed walk 8868..9328 (tip 57d881e74b); build A walk 9554..10418 (645f9717b3 = tip + temporary revert of 8f0fbea0a1);
-- control (fly, then steer while airborne) result = last moveto result; fly start = 14.. window below.
.print '== results'
select id, json_extract(payload,'$.outcome') outcome, json_extract(payload,'$.walk') walk, json_extract(payload,'$.steer') steer,
  json_extract(payload,'$.legs') legs, json_extract(payload,'$.legs_81') l81, json_extract(payload,'$.legs_81_dry') l81dry,
  json_extract(payload,'$.below_ground') bg, json_extract(payload,'$.below_ground_81') bg81
from event where guid=33 and feature='moveto' and type='result' and id in (9328,10418,14852) or (guid=33 and feature='moveto' and type='result' and id>14502);
.print '== clause 1 (build A 9554..10418): path-81 legs, can_fly=1 flying=0, and the validator verdict on each'
select id, json_extract(payload,'$.leg') leg, json_extract(payload,'$.path_type') pt, json_extract(payload,'$.can_fly') can_fly,
  json_extract(payload,'$.flying') flying, json_extract(payload,'$.in_water') in_water, json_extract(payload,'$.walk') walk, round(z,1) z
from event where guid=33 and feature='steer' and type='leg' and id between 9554 and 10418 and json_extract(payload,'$.path_type')=81;
.print '== clause 1: below_ground hits on path-81 legs (build A)'
select count(*) n from event where guid=33 and feature='moveto' and type='hit' and id between 9554 and 10418
  and json_extract(payload,'$.kind')='below_ground' and json_extract(payload,'$.path_type')=81;
.print '== clause 1: validator verdicts on the build-A walk legs and the tries it refused'
select json_extract(payload,'$.walk') walk, count(*) n, sum(json_extract(payload,'$.walk_rejected')) rejected from event
where guid=33 and feature='steer' and type='leg' and id between 9554 and 10418 group by 1;
select id, json_extract(payload,'$.walk_tries') tries from event where guid=33 and feature='steer' and type='leg' and id between 9554 and 10418 and json_extract(payload,'$.walk_tries')<>'';
.print '== clause 2 (fixed walk 8868..9328): legs, path-81 legs with flying=0 and in_water=0, below_ground on path-81, walk_rejected'
select count(*) legs, sum(json_extract(payload,'$.path_type')=81) p81, sum(json_extract(payload,'$.path_type')=81 and json_extract(payload,'$.flying')=0 and json_extract(payload,'$.in_water')=0) p81_dry,
  sum(json_extract(payload,'$.walk_rejected')) walk_rejected from event where guid=33 and feature='steer' and type='leg' and id between 8868 and 9328;
select count(*) bg_on_81 from event where guid=33 and feature='moveto' and type='hit' and id between 8868 and 9328 and json_extract(payload,'$.kind')='below_ground' and json_extract(payload,'$.path_type')=81;
.print '== clause 2 (reported): hits by kind/path_type'
select json_extract(payload,'$.kind') kind, json_extract(payload,'$.path_type') pt, count(*) n from event where guid=33 and feature='moveto' and type='hit' and id between 8868 and 9328 group by 1,2;
.print '== clause 3 (control, steer legs after the last fly start): path-81 legs with flying=1'
select id, json_extract(payload,'$.path_type') pt, json_extract(payload,'$.flying') flying, json_extract(payload,'$.can_fly') can_fly, round(z,1) z
from event where guid=33 and feature='steer' and type='leg' and id>14502;
