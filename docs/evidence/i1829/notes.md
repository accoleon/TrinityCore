# Kill the Queen (65834) step 114: trips and floor choices (slice i1829, bots-events.sqlite)

## trip table (Kalvin guid 94): id|trip_no|outcome|to_z|hop outcomes
```
1|1|island_recovery|644.57|failed
2|1|goal_change|553.07|trip_closed
3|2|island_recovery|644.57|failed
4|1|logout|553.07|trip_closed
5|1|teleported|748.48|
6|2|logout|748.48|trip_closed
7|1|goal_change|553.07|trip_closed
8|2|cleared|553.07|trip_closed
9|3|cleared|656.62|trip_closed
10|4|teleported|656.72|trip_closed
11|5|goal_change|655.65|trip_closed
12|6||553.07|
```
Trips 1 and 3: build 806ad41490 (before the fix). Trips 5-6: first fix build (no grid load). Trips 8 and 12: build with the fix (west start, turn-in start).

## hop_open and Guide.step.floor rows
```
967|hop_open|||644.5745849609375|given||
1530|floor|fallback-ground|644.5745849609375|||-2574|734.5216064453125
3101|floor|fallback-bot-sky|553.0733642578125|||-5064.775390625|988.230712890625
3146|hop_open|||553.0733642578125|given||
4433|floor|fallback-ground-sky|553.0733642578125|||-5592|503.77084350585938
4438|hop_open|||553.0733642578125|given||
```

## floors at (-5686.37, 351.58) seen from (-2574, 530, 734.5), event 1530
```
z 748.48 ui 1978^ mesh 0 path 132 len 10.9 end_off 98.8; z 644.57 ui 1978^ mesh 1 path 4 len 29.8 end_off 59.7; z 580.79 ui 1978^ mesh 1 path 4 len 25.2 end_off 102.0; z 577.46 ui 1978^ mesh 0 path 4 len 25.2 end_off 104.8; z 574.85 ui 1978^ mesh 0 path 4 len 25.2 end_off 107.0; z 553.07 ui 1978^ mesh 1 path 4 len 25.2 end_off 125.9
```

## fight (after travel): deaths to the queen, item spell never cast
```
3150|given_up|{"step":216,"quest":46,"reason":"no step of the current route names it, so the slot is dead weight (the log held 5 of 35 slots); swept on the bot's own clock (0 credited objective(s), 2 such quests: B
3151|given_up|{"step":216,"quest":83,"reason":"no step of the current route names it, so the slot is dead weight (the log held 5 of 35 slots); swept on the bot's own clock (0 credited objective(s), 2 such quests: B
3620|died|{"cause":"creature","env_type":0,"killer_entry":186064,"killer_guid":"Creature-0-1-2444-0-186064-0000000137","killer_name":"Shiverweb Queen","killer_level":41,"killer_raw_level":70,"killer_max_hp":103
3626|hold|{"step":216,"kind":"target_layer","held_ms":57427,"uncharged_ms":0,"step_uncharged_ms":0,"interact_charged_ms":0}
3943|died|{"cause":"creature","env_type":0,"killer_entry":186064,"killer_guid":"Creature-0-1-2444-0-186064-0000000137","killer_name":"Shiverweb Queen","killer_level":41,"killer_raw_level":70,"killer_max_hp":103
3948|given_up|{"step":216,"quest":65834,"reason":"objective_outmatched","then":"skip_quest","recorded":true,"detail":"died 2 time(s) to Shiverweb Queen (entry 186064), which kept 34% of its health; a solo fight aga
3980|given_up|{"step":224,"quest":65834,"reason":"the route gave up on it for this pass [objective_outmatched]","then":"abandoned"}
4000|hold|{"step":224,"kind":"target_layer","held_ms":252,"uncharged_ms":0,"step_uncharged_ms":0,"interact_charged_ms":0}
4280|died|{"cause":"creature","env_type":0,"killer_entry":186064,"killer_guid":"Creature-0-1-2444-0-186064-0000000137","killer_name":"Shiverweb Queen","killer_level":41,"killer_raw_level":70,"killer_max_hp":103
4285|hold|{"step":224,"kind":"target_layer","held_ms":19252,"uncharged_ms":0,"step_uncharged_ms":0,"interact_charged_ms":0}
4486|hold|{"step":216,"kind":"target_layer","held_ms":8039,"uncharged_ms":0,"step_uncharged_ms":0,"interact_charged_ms":0}
4812|died|{"cause":"creature","env_type":0,"killer_entry":186064,"killer_guid":"Creature-0-1-2444-0-186064-0000000137","killer_name":"Shiverweb Queen","killer_level":41,"killer_raw_level":70,"killer_max_hp":103
4817|hold|{"step":216,"kind":"target_layer","held_ms":60395,"uncharged_ms":0,"step_uncharged_ms":0,"interact_charged_ms":0}
```
