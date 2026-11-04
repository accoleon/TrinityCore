-- Item 913 rev-2 acceptance, run with: sqlite3 -readonly -header -column <bots-events.sqlite> < acceptance-r2.sql
-- Runs (guid 33 = Tsteer), result events: fixed walk 6637, 6813 (before the fall fix), 7094 (after it);
-- control (steer) 8032; build A walk 8466 (window 8096..8466).
.print '== results'
select id, json_extract(payload,'$.outcome') outcome, json_extract(payload,'$.walk') walk, json_extract(payload,'$.steer') steer,
  json_extract(payload,'$.legs') legs, json_extract(payload,'$.legs_81') l81, json_extract(payload,'$.legs_81_ground') l81g,
  json_extract(payload,'$.legs_81_dry') l81dry, json_extract(payload,'$.below_ground') bg, json_extract(payload,'$.below_ground_81') bg81,
  json_extract(payload,'$.water') water, json_extract(payload,'$.overhang') oh, json_extract(payload,'$.solid_hit') sh, json_extract(payload,'$.cast_ticks') cast
from event where guid=33 and feature='moveto' and type='result' and id in (6637,6813,7094,8032,8466);
.print '== clause 1 (build A, 8096..8466): path-81 legs, can_fly=1 flying=0 in_water=0'
select id, json_extract(payload,'$.leg') leg, json_extract(payload,'$.path_type') pt, json_extract(payload,'$.can_fly') can_fly,
  json_extract(payload,'$.flying') flying, json_extract(payload,'$.in_water') in_water, round(z,1) z, round(json_extract(payload,'$.leg_z'),1) leg_z
from event where guid=33 and feature='steer' and type='leg' and id between 8096 and 8466 and json_extract(payload,'$.path_type')=81;
.print '== clause 1: below_ground hits on path-81 legs (build A)'
select count(*) n, min(id), max(id) from event where guid=33 and feature='moveto' and type='hit' and id between 8096 and 8466
  and json_extract(payload,'$.kind')='below_ground' and json_extract(payload,'$.path_type')=81;
.print '== clause 2 (fixed walks 6424..7094): path-81 legs with flying=0 and in_water=0'
select count(*) n from event where guid=33 and feature='steer' and type='leg' and id between 6424 and 7094
  and json_extract(payload,'$.path_type')=81 and json_extract(payload,'$.flying')=0 and json_extract(payload,'$.in_water')=0;
.print '== clause 2: below_ground hits on path-81 legs (fixed walks)'
select count(*) n from event where guid=33 and feature='moveto' and type='hit' and id between 6424 and 7094
  and json_extract(payload,'$.kind')='below_ground' and json_extract(payload,'$.path_type')=81;
.print '== clause 2 (reported, not gated): hits on navmesh legs, fixed walks, by result window'
select case when id<=6637 then 6637 when id<=6813 then 6813 else 7094 end result, json_extract(payload,'$.path_type') pt,
  json_extract(payload,'$.kind') kind, json_extract(payload,'$.in_water') in_water, count(*) n
from event where guid=33 and feature='moveto' and type='hit' and id between 6424 and 7094 group by 1,2,3,4;
.print '== clause 3 (control 7994..8032): steer legs while flying'
select id, json_extract(payload,'$.leg') leg, json_extract(payload,'$.path_type') pt, json_extract(payload,'$.flying') flying,
  json_extract(payload,'$.in_water') in_water, json_extract(payload,'$.far') far, round(x,1) x, round(y,1) y, round(z,1) z, round(json_extract(payload,'$.leg_z'),1) leg_z
from event where guid=33 and feature='steer' and type in ('leg') and id between 7994 and 8032;
select id, json_extract(payload,'$.tries') tries, json_extract(payload,'$.flying') flying, round(z,1) z from event where guid=33 and feature='steer' and type='blocked' and id between 7994 and 8032;
.print '== step 3: the fall at the lake and the leg after it (fixed build before the fall fix; build-A-era 4203/4205 is in the archived final.sqlite)'
select id, type, round(x,1) x, round(y,1) y, round(z,1) z, json_extract(payload,'$.drop') drop_, round(json_extract(payload,'$.ground_z'),1) ground_z,
  json_extract(payload,'$.leg') leg, json_extract(payload,'$.path_type') pt, json_extract(payload,'$.in_water') in_water, round(json_extract(payload,'$.leg_z'),1) leg_z
from event where guid=33 and feature='steer' and type in ('fall','leg') and id in (6577,6578,6773,6774,7044);
select id, json_extract(payload,'$.kind') kind, round(z,1) z, round(json_extract(payload,'$.ground_z'),1) ground_z, round(json_extract(payload,'$.floor_z'),1) floor_z,
  json_extract(payload,'$.path_type') pt, json_extract(payload,'$.in_water') in_water
from event where guid=33 and feature='moveto' and type='hit' and id between 6579 and 6598;
.print '== step 3 after the fall fix (7036..7094): falls'
select count(*) n from event where guid=33 and feature='steer' and type='fall' and id between 7036 and 7094;
