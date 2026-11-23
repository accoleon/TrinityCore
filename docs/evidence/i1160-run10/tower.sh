#!/bin/sh
# Item 1065's acceptance on this build: a bot walking Mortwake's Tower's stairs both ways stays within 0.2 yd of the tread
# it stands on, no walk_reject, the surface_path cost reported. The same tower box and rows as
# docs/evidence/i1065-ground-snap/q.sh, over a time window. Usage: tower.sh <events.sqlite> <t_from_ms> <t_to_ms>
D=$1; T0=$2; T1=$3
W="t>$T0 and t<=$T1"
BOX="x between -11165 and -11120 and y between 530 and 575"
U="subsystem='Travel' and feature='surface' and type='under'"
q() { sqlite3 -readonly -header "$D" "$1"; }
echo "== the walk: steer moveto rows and the z range walked in the tower box"
q "select t, round(x,1) x, round(y,1) y, round(z,1) z, json_extract(payload,'\$.x') to_x, json_extract(payload,'\$.y') to_y, json_extract(payload,'\$.z') to_z, json_extract(payload,'\$.mode') mode from event where subsystem='Travel' and feature='steer' and type='moveto' and $W"
q "select count(*) rows, round(min(z),2) min_z, round(max(z),2) max_z from event where $W and $BOX"
echo "== surface.under in the tower box (walk window)"
q "select count(*) n, round(max(json_extract(payload,'\$.depth')),2) max_depth, round(max(json_extract(payload,'\$.above')),2) max_above, sum(json_extract(payload,'\$.depth')>0.2) depth_gt02, sum(json_extract(payload,'\$.above')>0.2) above_gt02 from event where $U and $W and $BOX"
echo "== surface.walk in the tower box (walk window): max_above per live-spline second"
q "select count(*) rows, sum(json_extract(payload,'\$.samples')) samples, round(max(json_extract(payload,'\$.max_above')),2) max_above, sum(json_extract(payload,'\$.max_above')>0.2) rows_above_gt02, sum(json_extract(payload,'\$.fly_spline')) fly_spline_samples from event where subsystem='Travel' and feature='surface' and type='walk' and $W and $BOX"
echo "== steer legs in the box by surface_leg (walk window)"
q "select json_extract(payload,'\$.surface_leg') surface_leg, count(*) n from event where subsystem='Travel' and feature='steer' and type='leg' and $W and $BOX group by 1"
echo "== walk_reject (walk window, anywhere), per bot"
q "select b.name, count(*) walk_reject, round(min(e.x),1) x, round(min(e.y),1) y from event e join bot b using(guid) where subsystem='Travel' and feature='steer' and type='walk_reject' and $W group by b.name"
echo "== Movement.z.jump in the box (walk window)"
q "select count(*) n, round(max(abs(json_extract(payload,'\$.dz'))),2) max_abs_dz from event where subsystem='Movement' and feature='z' and type='jump' and $W and $BOX"
echo "== perf (walk window): ground_snap, surface_path, keep_on_surface"
q "select json_extract(payload,'\$.timer') timer, count(*) windows, sum(json_extract(payload,'\$.calls')) calls, sum(json_extract(payload,'\$.acted')) acted, round(sum(json_extract(payload,'\$.total_us'))*1.0/sum(json_extract(payload,'\$.calls')),2) mean_us, max(json_extract(payload,'\$.p99_us')) p99_us, max(json_extract(payload,'\$.max_us')) max_us from event where subsystem='Debug' and feature='perf' and type='window' and $W and json_extract(payload,'\$.timer') in ('ground_snap','surface_path','keep_on_surface') group by 1"
