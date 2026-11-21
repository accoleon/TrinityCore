# i1086-above-navmesh - a bot stranded above the navmesh over Mortwake's Tower (Westfall step 115)

Slice `slice-i1086`. Jayson (guid 18, Human Monk 30), Chromie Time set to 5 (cata, as on live; terrain map 0).

- Spot (-11106.6, 551.8, 57.3): open air. `.bots position`: ground vmap 33.66 / no-vmap 33.66 / from top 33.66,
  floor below 33.66, headroom 1, outdoors 1, wmo group -1; nearest poly (-11106.6, 551.8, 33.9) 23.4 yd away
  (box 3 yd); no poly within 5 yd. No gameobject or phase covers it.
- `.bots underworld` (offline, parked there): `Jayson guid 18 offline above map 0 (-11106.6 551.8 57.30) ground_z 33.66
  floor_below 33.66 nearest_poly_dist 23.4 (poly z 33.87)`.
- Login recovery rows: events 2606 and 4325 (`kind above trigger login method nearest_poly to -11106.6,551.8,33.9`).
- Step 115 / 116 done on this slice before the fix (events 1293, 1295, 1297: the fall-first rule dropped the bot,
  quest 26290 incomplete, disguise 79528 up). After the fix with quest 26290 complete (as on live) the bot dies
  to Mercenary 42656 at the step (events 3462, 4191, 4949): the self_buff_keepup of item 58112 stops at
  quest_status 1.

`events.txt` is the events-DB extract; `above.check` re-runs the log checks.

Bots.log line: the build with the TC_LOG_INFO line (second commit) was exercised once; that login (event 6115) found
Jayson dead from Mercenary 42656 (event 5986 before the logout), so the probe skipped (`dead`), event 6116 revived him
in place and the fall-first rule dropped him (event 6124). `above.check` line 1 is therefore FAIL on this boot.
