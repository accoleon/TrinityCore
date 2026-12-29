# The boss of "The Corruptor" (39384) and the talks of "Stones of Dornogal" (78457)

`cavern-and-talks.stage` stages a bot beside the boss without the cavern's entry credit, one at the cavern's mouth, and one at
the first talk of 78457. Read `objective`, `turned_in` and `failed` in the slice's event database.

| case | before (live bots) | with the changes (staged bots) |
|---|---|---|
| 39384 from inside the cavern | the boss killed at 24 respawns without credit | credited by the first kill, turned in |
| 39384 from the mouth, the boss just killed by another bot | no kill in 450 s, step failed, 4 bots | killed after the respawn, turned in 5 min 24 s after the start |
| 78457, five talks | flights between the row's NPC and Auditor Balwurz, step failed | five talks and the turn-in in under 90 s |
