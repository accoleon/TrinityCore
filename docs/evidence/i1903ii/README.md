# Gathers: the creatures met against the creatures planned

Den of Nalorakk. Recorded gathers of party runs 4 and 5 and of i1903hs, hr, hn, hl, hc, hu, hx, ib, ie, ia; then one wave of six parties (`pa pb pc` +20, `qa qb qc` +24) on 7f186bd8bdb,
`Bot.Dungeon.GatherLearn = 0`. Seconds count from the key's `running` row.

## What came unplanned

| gather | creature | how it came | could the plan know | on the i1903hx distance |
|---|---|---|---|---|
| first | Spirit of Hunger 11000504 | waypoint patrol, its path crosses the stand; 50 of 59 gathers of 7 or 10 | yes: named in `patrols`, not counted in the size | left |
| first | Thornclaw Gatherer 11000508, Earthwhisper Tender 11000528 | stand 18-30 yd from the stand; woken by a step of the tank (`stand_step`, hazard step) or a member's area damage | no: a walk | left |
| second | Spirit of Hunger 11000565 | waypoint patrol on no route pull; it meets the members on their walk to the stand | yes: only the last pack's place was tested, or a free spot near it ended the test | left |
| second | Standing Spirit of Hunger 11000518 | noticed a member: `BotWayOrders` held 6 s, `gave_up`, and `UpdateCasterEscort` walked on past it; a `trail` point 18 yd from it; `BotBoonOrders` | no: a walk | left, fewer |

No creature called by the Berry Bush and no leftover was among them in these two gathers.

## What changed

- `BotPatrolRules::Comes`: the chance that a patrol meets the party's walk over the packs or its stand, over five paces of the tank. `WakeChance`: a creature beside the stand, with those it calls.
- `BotPatrolOrders::Joiners` returns both with their chance. `ProjectExpected` weighs who comes; `Choose` decides on that chance. `FitsCalled` counts the joiners the gather still expects.
- The chance of a death: the square of the health share lost (others 0.24, tank 0.096), a quarter of it while the haste runs. Fitted to 344 gathers, 58 with a death.

## Two Spirits

The row of the Spirit is right with one and with two alive; no correction for it. The second gather's stand is what differs: with 0, 1 or 2 Spirits its members lose about 1.0 times
the projected share (0.6 to 0.95 elsewhere) and the party deals about 0.83 of the projected damage. **That is not corrected, and the chance stays too low there.** In the recorded second gathers of
hx, ib and ie 13 of 25 had a death at a projected chance of the creatures met of 14 to 41 % (`replay.txt`).

## The wave (`wave.txt`, `unplanned.txt`)

| party | first planned / met | second planned / met | chance planned / met | second gather |
|---|---|---|---|---|
| pa +20 | 15 / 15 | 14 / 13 | 20 / 12 % | killed 266 s |
| pb +20 | 15 / 17 | 13 / 14 | 14 / 24 % | wiped 221 s, the tank first |
| pc +20 | 15 / 15 | 14 / 14 | 23 / 29 % | killed 291 s |
| qa +24 | 10 / 12 | 10 / 7, then 3 beside 6 / 10 | 12 / 4 %, 8 / 16 % | killed 326 s |
| qb +24 | 10 / 12 | 11 / 11 | 18 / 19 % | wiped 300 s, the tank first |
| qc +24 | 10 / 12 | 11 / not read | 15 % | one dead 258 s; **still fighting at 326 s when the bots were deleted** |

The first gathers had no death. Their patrol came in 6 of 6 (counted 100 %), the second's in 5 of 7 (the counted chances add up to 4.6). The Gatherer and the Tender came in 4 of 6 and were counted in none.

Readers run from a work directory with the unpacked archives; `extract.py` writes it, `lib.py` names it.
