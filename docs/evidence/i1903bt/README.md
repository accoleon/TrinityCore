# i1903bt: route pull 10 stand, gather kicks, Roll charges, Spirit of Hunger patrol, at +24 (item 1903)

Base: bots 15a32b478ca (i1903bp on bots), linear. Staging: `den-key24.stage` / `den-key2.stage` (copies of `../i1903bp/`),
fresh bot names per wave (`--suffix a..r`, one letter per copy, never reused in this slice's database), no GM command.

Readers: `stand_table.py DB RUN SUFFIX...` (this set); `../i1903bp/gather_timeline.py`; `../i1903bm/gather_damage.py`.

| wave | run_id | build | +24 parties | +2 |
|---|---|---|---|---|
| 1 | 2 | 913fdde32d6 (stand at the last pack, gather fight margin 2 yd, Roll charges kept, tank kick step-in 5 yd) | a-h | i |
| 2 | 3 | 2e1ad705778 (+ the next leg goes round the drawn creatures ahead) | j-q | r |

## Changes

1. `BotPullApproachOrders::Advance` + `BotDungeonMgr::ChainStandAt`: after the last leg (or the `tank_health`/`timeout`
   stop) the tank stands where it is; the members' wait point moves to the newest clear trail point 8 yd behind it (row
   `pull.chain result=stand members_yd`). A carry gather still walks to its boss. NOTE: the coordinator's correction says the
   reference stand is the party's spot, not the last pack; see Open.
2. Gather leg re-check while the drawn creatures fight: threat margin 2 yd (was 7) past the aggro radius
   (`GATHER_FIGHT_MARGIN_YD`); the reference's Ring of Peace at (4171.5, -5086.8) lies 0.7 yd from the Spirit of Hunger
   11000565 course (4167,-5071)-(4194,-5151).
3. `AddDrawnAhead`: that re-check also goes round drawn creatures more than 10 yd ahead (within 60 degrees of the heading;
   6 yd + reach); a drawn creature is not a roamer (no hold/defer for it).
4. `UseWalkAbility` (why `gather`, out of combat): a charged row is spent only while it banks more than 2 charges
   (`kept_for_gather`); the reference rolls once before the tag (110.71 s) and twice in the gather.
5. `KickReachOf` / `EvaluateKicker`: a party tank may step in for a melee kick within 5 yd (was never); the planner's
   `out_of_reach(3..5)` Spear Hand Strike passes in i1903bp's w/y gathers.

## Check (`wave1-stand.txt`, `wave2-stand.txt`)

| | gather s | moves before draw / in gather | swings (landed) | defers | tank hp at stand | arrival spread s (first-last) | Earth Bolt cast/kicked/removed | tank after stand |
|---|---|---|---|---|---|---|---|---|
| reference | 8.2 (tag->stand) | Roll, Tiger's Lust / Roll x2, Ring | 0 | 0 | 48% | 0-3.1 (3 packs) | 1 / 1 / 0 | survives |
| i1903bp waves 3-4 (9) | 20.1 median | TL + 3-4 Roll / - | 9 median | 6 of 10 | 51% median | packs together | 0.3-1.0M | dies 3.4 s median |
| wave 1 (6 at stand) | 15.7-25.2 | TL,Roll / Roll x2-3 | 5-11 | 3 of 7 | 28-90% (median 40) | 0.4-1.6 .. 0.6-12.7 | 5-11 / 1-4 / 0-0.91M | a 1.6, b 14.9, c 14.7, d 5.8, e 1.0 s; g alive |
| wave 2 (6 at stand) | 9.4-25.4 | TL,Roll / Roll x2-3 | 2-14 | 2 of 6 (k no_floor, m Spirit) | 35-100% (median 59) | 0.0-3.5 .. 0.9-14.8 | 1-12 / 1-4 / 0-1.58M | j 14.8, k 19.3, l 23.6, m 7.8, o 6.3, p 6.4 s |
| pooled 12 | 21.9 median | | 7 median | 5 of 13 (3 Spirit of Hunger) | 44% median | | removed 0.6M median | dies 7.8 s median, worst 1.0 s (1 survives) |

Route pull 10 outcome: the +24 tank survives the stand in g only; f, h, n, q wiped before route pull 10. No +24 party
reaches The Hoardmonger (reference 270 s). +2 regression: i (wave 1) alive through route pull 10; r (wave 2) The Hoardmonger
pulled 477 s, kill 34.8 s, 0 deaths (i1903bp 499-574 s, 32.7-35.0 s).

Gather damage (`wave*-gather-damage.txt`): Thornclaw Gatherer melee 0.4-1.0M, Stagger 0.3-0.5M, Earth Bolt 0.1-0.7M per
party. The `tank_health` stop ends 8 of 12 gathers (35-45%). In wave 1 a the tank walks west through route pull 10's
drawn pack after drawing it from the east at 31.5 yd (hits at (4201,-5061), the pack's own spot); the reference tags it
from the south (4192,-5085) and walks past on the south side.

Stand sustain (stand's first 10 s): healer Surging Totem in 7 of 12, Riptide in 10 of 12, Earth Shield never cast there
(it is pre-applied); the tank's Fortifying Brew in 1 of 12 (the `melee_attackers_within(8) >= 5` gate), Celestial Infusion
in 2.

## Reference video, route pull 10 (healer, file 109-130 s = key 1:32-1:53)

- 109 (1:32): the healer at the route pull 9 fight in the stream (Keen-Eyed Strikers, Matriarch).
- 118 (1:41): still in the stream fight, Healing Wave, a bear (Feral) beside it.
- 121 (1:44): the same spot, Keen-Eyed Striker/Matriarch on the party.
- 124 (1:47 = fight 122.5 s, the log's stand): the healer on the rock above the stream, healing (29.7k on a member).
- 127 (1:50): the healer in Ghost Wolf runs up the stream toward the party, which fights a pack on the bank ahead
  (chat "fk me").
- 130 (1:53): the healer at the bank's grass with Thornclaw Gatherer, Curious Yearlings, Earthwhisper Tender round it.
For this pull the healer comes to the fight (it was left at route pull 9), not the fight to the healer; the first gather
(key 0:10-0:29, the coordinator's reading) was not re-read here.

Offerings: implemented - world state 28803 per instance (`2026_11_25_19_world_den_of_nalorakk_offerings_world_state.sql`),
`npc_den_of_nalorakk_offering` on Berry Bush 244941/245750, Barrel of Apples 245716, Salmon Pool 245638/245698
(`2026_11_25_14_..._traversal.sql`). "An eagle descends down to nearby berries" is in no `creature_text` row.

## Open

- The stand spot (coordinator's correction): a planned members' stand, members tagging packs in parallel, the healer's
  control totem on the arriving pack and the tank walking back to the stand are not built.
- The tank's health in the gather (median 44% at the stand; the `tank_health` stop in 8 of 12): Gatherer melee and Stagger.
- Earth Bolt in the gather: kicked 1-4 of 5-12 casts per party.
