# i1903gr: the keystone's enemy forces as an order (Den of Nalorakk, map 2825)

`BotForcesOrders` reads have, need, the living creatures of the route's pulls and what a boss gives, once a second. Short of the need it adds the
cheapest pack off the route; with more than the need it leaves out a pull not yet started that nothing else needs. `Bot.Dungeon.KeystoneForces` 0 turns it off.

| file | what |
|---|---|
| `fetch.py`, `plan.cpp`, `spawns.tsv`, `route-before.txt` | the server's rules (`BotForcesRules.h`) on both routes with each route pull missing in turn; outputs `fetch-24.txt`, `fetch-20.txt`, `fetch-24-creature.txt` (one creature a pull) |
| `refs.py`, `refs.txt` | the references' forces at each boss and the creatures they leave standing |
| `saves.py`, `saves.txt` | what the three left-out packs took of the +20 parties of party run 1 |
| `den-key5-short.stage`, `staged-rows.txt` | one party, +5, route loaded without its pull 4 (three rows taken out of the route SQL for that boot only) |
| `den-of-nalorakk.guide.diff.txt` | the guide's text change |
| `i1903gr.check`, `i1903gr.check.txt` | the checks of the final boot |

The offline costs are estimates: fight seconds from the gather projection on learned values of earlier +24 parties, walks from a 1 yd navmesh grid at 7 yd/s.
The offline runs only fetch; they do not replay the rule that leaves pulls out. On the staged party that rule ran on creatures the party killed beside its route.
In the Heart of Rage (route pulls 23 to 28) no pack stands off the route, so a miss there is not made up.
