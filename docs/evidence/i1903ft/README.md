# The Feral Druid on The Hoardmonger 241812 at +24 (offline)

No party was staged. Base: 52afad5978f with i1903fj 9d1274804d3 and i1903fm 46e33e1dc0b merged. "Lost" = replays of 1000 in which one of the four members
other than the tank dies before the kill, three seeds of 1000 (`replay.txt`; seeds differ by up to 65).

## Result

| our schedule at the boss health curve of | i1903fj's rules, corrected model | the Feral's plan alone | every member's plan (this branch) | first deaths Resto / Feral / Arms / Outlaw, before | after |
|---|---|---|---|---|---|
| 26582959 +24, 237 s | 361 | 310 | **239** | 132 / 162 / 66 / 7 | 90 / 104 / 44 / 7 |
| 27596246 +25, 264 s | 359 | 347 | 327 | 132 / 148 / 75 / 6 | 124 / 134 / 65 / 8 |
| 27681167 +23, 207 s | 216 | 148 | 103 | 67 / 100 / 49 / 0 | 50 / 27 / 25 / 0 |
| 27700909 +22, 194 s | 221 | 135 | 159 | 45 / 131 / 42 / 3 | 75 / 40 / 42 / 3 |
| 22980036 +21, 204 s | 209 | 139 | 104 | 64 / 103 / 43 / 0 | 48 / 28 / 28 / 0 |

- **It is still not a safe kill**: 239 of 1000 lose a member at the +24 curve.
- **On one curve deaths move to the healer**: at 194 s its first deaths rise from 45 to 75, and the Feral's plan alone would be better there (135 against 159). On the four others no member's rise by more than 2.
- **The rule was chosen on these five curves** (about 40 placements tried); none is held out, so the gains are likely somewhat too large.
- i1903fj's 441 is not the "before": the model was wrong for the Feral (section 2).

## 1. Why the Feral

**In the recorded pulls it was not the Feral.** `deaths.py` over 106 wipes (i1903dh, dj, dm; i1903dg and i1903dn hold no pull of this boss, and i1903du read dh, dj and dm):

| | Arms | Outlaw | Resto | Feral |
|---|---|---|---|---|
| first of the four to die | 54 | 23 | 12 | 10 |
| damage a second up to then | 102k | 49k | 73k | 75k |
| maximum health, median | 1099k | 1051k | 1146k | 1198k |
| own effective healing a second | 21k | 7k | 54k | 35k |

- Two server errors, both corrected since by `2026_12_21_17_world_talent_procs_limited_to_their_source.sql`, protected that Feral: Ursine Vigor stood in Cat Form (15% more health: 1198k against the
  reference's 1041k; today's Feral has 946k without Ancestral Vigor, the reference 947k) and Strike for the Heart 458724 healed it at every attack (19k of its 35k/s). The recorded rate is therefore no forecast for the Feral of today.
- Its ten first deaths: Spoiled Supplies 6, Ravenous Bellow 2, slam 1, Toxic Spores 1. In the last 10 s Spoiled Supplies took 109% of its health. Barkskin and Survival Instincts were on cooldown in all ten: both had gone at the first bellow.

**In the replay** 234 of i1903fj's 441 lost fights lose the Feral *first*; its 356 also counts Ferals that died after the healer. By event, corrected model, before the change (`causes.txt`):

| dies first, of 1000 | a Spoiled Supplies channel | a bellow |
|---|---|---|
| Feral | 129 | 30 |
| Resto | 92 | 40 |
| Arms | 48 | 16 |
| Outlaw | 0 | 5 |

- **Cause: the throws, not the bellows.** One channel is three throws in 4.4 s, each at three of five members: one member takes two or three of them in 65% of the channels. A throw takes 630k from the Feral, so two are 1260k against 1041k.
- **Cause: the plan spent the wrong defensive there.** Bear Form, which has no cooldown, answers a bellow; Barkskin went to bellows 1, 3 and 5 and was not back for the throws 24 s later.
- Why not the others: the Outlaw's Feint (15 s) stands in every channel and every bellow; the Arms reflects one throw and has Defensive Stance at bellows. The Feral has the largest share of each hit left (0.83 to 0.86; the others 0.75 to 0.82) and the least health.
- Mushrooms: before i1903fj the Feral took 34% of those the four took, the largest share.

## 2. The model's errors for the Feral, corrected (`steps.txt`)

| | i1903fj's replay | log of 26582959 and spell data |
|---|---|---|
| Barkskin | 20% less damage | 30% (Oakskin 449191): 0.57 to 0.62 of a hit lands against 0.83 to 0.88 |
| Survival Instincts | 50% | 60% (Oakskin): 0.35 |
| Matted Fur 385786 | left out | 169 to 204k absorbed at each of the four uses |
| Bear Form | 40% more health for 2.5 s | 44% (with Ursine Vigor), in Cat Form 38% to 4 s and 20% to 8 s after the shift (Wildshape Mastery) |
| Frenzied Regeneration | 775k | four ticks of 10.6% of maximum health, about 620k in Bear Form; 10% more maximum health meanwhile (Fount of Strength) |
| Well-Honed Instincts, Verdant Heart | left out | Frenzied Regeneration under 40% once in 120 s; 20% more healing received |
| the others: Stance Mastery, Wind Barrier, Soulcoiler Ritual Vessel (our healer carries it) | left out | 121 to 128k of a bellow; 69k in 30 s; 398k a member, half of each hit |
| our healing table | with 458724's healing | rebuilt without it (`ours-table.txt`): 7 to 14k/s less at each health level |

441 becomes 307 with the talents and 361 with the healing table: the second correction goes against us. The reference's own check stays at 110 (its damage events are already after these effects); with its targets drawn again 438 becomes 308.
Barkskin with Matted Fur, Survival Instincts, Bear Form, Wildshape Mastery all work on this server (`feral-defensives.txt`, one Feral alone: 944,680 to 1,357,989 health in Bear Form, 1,171,400 in Cat Form after it).

## 3. The reference Ferals (`ref_feral.py`, `ref-feral.txt`)

The cache holds one Feral at +21 to +25 (26582959, +24); 27351116 (+17) and 22770889 (+7) are the only others.

| +24 | casts, at what health | saved |
|---|---|---|
| The Hoardmonger | Barkskin 0.8 s before bellow 1, then **at two throw channels** (119 s, 199 s, both at 100%) | about 600k at the bellow, 350k and 180k at the channels, Matted Fur included in none |
| | Survival Instincts 0.4 s before bellow 2 | about 1210k in 6 s |
| | Bear Form 0.7 to 1.8 s before bellows 3 to 6 and at one throw channel (74%); Frenzied Regeneration 1 s after four of the five | 416k more health at the hit; about 600k healed |
| Sentinel of Winter | Barkskin at Glacial Torment (66%) and twice in Frozen Tempest | 415 to 475k in 6 s |
| Nalorakk | Bear Form 0.9 to 1.4 s before every Echoing Maul but one, where Survival Instincts stood; Barkskin 2 s before three of the Overwhelming Onslaughts | 310 to 375k each |

At no boss did the +24 Feral use Ironfur, Renewal, a healing potion or a Healthstone; it cast Regrowth once. The +7 Feral casts Regrowth 16 times. Movement out of areas was not measured.

## 4. Changes

- **`BotDefensivePlan::PlanFight`** (every member but the tank): bursts of throws at random members, which nothing without a cooldown answers, get the member's own defensives over the whole expected fight. The defensive that is back
  soonest is placed first, from the last burst backwards, one a burst: as often as the fight holds and, of the ways to do it, the latest. At 237 s: Barkskin at channels 2, 4, 6, Survival Instincts at 5, Die by the Sword and Astral Shift at 3 and 6.
- **`KeptForFight`**: a defensive that would not be back for its burst answers no other hit, by order or by row, unless the member stands at 25% or less, or at half or less with a projection under 25%.
- **Bursts** come from the script: two or more declared casts (`ScriptedCastTimeline`) at two or more random players within 5 s. The new field `Every` gives their repeat, the boss's health loss the end of the fight. Only bursts whose every throw
  would take the member's whole health are planned. Today only The Hoardmonger declares one.
- `264_restoration.dsl`: the party row of Astral Shift reads `defensive_held`. `103_feral.dsl`: Frenzied Regeneration in Bear Form at 40% health instead of 70%, everywhere: spent after a bellow it is not back for the throws (285 lost against 239).
- Tried without a rule: bellows first (283 against 215 at 237 s, 500 a seed), Survival Instincts at bellow 2 (306 against 268), Astral Shift at the last bellows (mean of the curves 200 against 178).

## 5. What is left at 237 s

| with this branch and | lost |
|---|---|
| nothing else | 239 |
| no Toxic Spores and no Bonespikes on the four | 75 |
| the reference's healing | 112 |
| the instant heals of i1903fj not counted (they are an estimate) | 362 |
| i1903fo's Frenzied Regeneration in Cat Form at half health | 248, within the seeds' spread |

The rows overlap and do not add up. **The largest is damage from areas and mushrooms**: who takes a mushroom by what it can bear is not changed here beyond i1903fj's tank rule. Stacking or spreading with the raid cooldowns was not examined.

## What it cannot show

The planner's rules are tested alone (`tests/game/BotResourceOrders.cpp`); the controller that feeds them was built and booted, never run in a fight. The replay knows when the boss dies, the planner estimates it from 15 s on. The tank, movement and
reach are not in the replay. The timeline's projection counts every expected throw; whether it releases a kept defensive too early shows only in a fight.

## For the later party run

`DB` = the run's event archive, `RUN` its id.

| number | command | before | expected |
|---|---|---|---|
| defensives at the first throw | `sqlite3 DB "select t,guid,json_extract(payload,'$.spell'),json_extract(payload,'$.land_in_ms') from event where feature='rotation' and type='defensive_order' and run_id=RUN"` | none | 22812 about 1.5 s before every other channel, 118038 and 108271 at every third |
| who dies first, defensives ready | `deaths.py DB:RUN` | Barkskin on cooldown in 10 of 10 | Barkskin or Survival Instincts used in the last 10 s or due at the next channel |
| Barkskin at a bellow | the same rows, against the bellow times in `Server.log` | bellows 1, 3, 5 | none; Bear Form 5487 0 to 1.4 s before each |
| the Feral's maximum health | `deaths.py DB:RUN` | 1198k | about 1041k with Ancestral Vigor |

## Checks

`checks.txt`. `kills.json` and `heal.json` as in `../i1903fj/README.md`; `ours.pkl` from its `ours_healing.py`; `run.py` writes `replay.txt`.
