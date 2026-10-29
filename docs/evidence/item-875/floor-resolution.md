# item 875 floor-resolution samples (slice-875)
Step-6 resolved coordinate (TMP log, removed): step 2 group, ui 124 xy 2433.9,-5546.9 ref 420.6 -> floor 420.6 (old probe 287.1 for the step 5 point 2428.9,-5546.6)
Dkfloor/Dkfloorb: 12619 rewarded, step 12 reached, min z in map 609 395.9 (one steer.fall at 2406.6,-5628.3, drop 24.8, router dst z 420.48)
Dhfloor/Dhfloorb: Mardum step 2 (kill 98482 at 999.3,3044.6) route_stop hop_failed after steer.fall to z -220/-262

## Run 2 (base floor unless near bot above it; fall probe +2 yd)
Fall probe confirmed: (2406.9,-5627.9,420.7) old(bz) 399.3 new(bz+2) 420.7; Mardum (1073.8,3109.7,13.9) old -270.4 new 14.3. No fall at either site.
Acherus FAILS: step 4 (2486.6,-5565.9) base 241.4 (old terrain-level probe) is used when the bot is >40 yd away -> bot pathed to z 241.4, dropped from the ramp to z 237.6; step 6 then resolved base 283.9/287.1 for a bot at 284 -> objective_no_credit x2 on both bots.
Mardum step 2 resolves -10.7 for bots above and below (bot z -262 -> -10.7); bots skipped step 2 but stuck/hop_failed at step 3 (kill, same target 999.3,3044.6).
