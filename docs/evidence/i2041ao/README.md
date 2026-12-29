# The last level of "A Hunter at Heart" (40216) and the guard of "Stones of Dornogal" (78457)

`hunter-and-guard.stage` stages two bots with 40216's last counter at 47 of 70, and one bot at the guides' "Ask a guard" step.
Read `objective`, `turned_in` and `failed` in the slice's event database.

| case | before | with the changes |
|---|---|---|
| 40216 at 47 of 70 | no target and no movement, `objective_no_credit` after 240 s, 2 of 2 bots | 70 of 70 and turned in, 2 of 2 bots |
| 78457, first objective | the live bot walked between the guides' point and a guard 245 yd away, `walk_oscillation` | credited at the guides' point in under 2 minutes, 1 of 1 bot |
