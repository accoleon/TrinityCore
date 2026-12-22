# i1903fk: route pulls 13 and 14 carried into The Hoardmonger's pull at +24

Offline run: no party was staged. Every number about our party with the merged rules is a projection; the recorded pulls are of older builds.

## Result

- The carried kill order did not work with an encounter policy: the target lane added carried creatures only when the boss had none. Fixed for every boss.
- The references do not strike the carried creatures first. They strike the boss, and the pack dies to the cleave in the order of its health. The lane now does that.
- Decision (proposed): carry route pull 14 from +4 and 13 from +20, as the guide says. Do not add i1903ff's three creatures (11000553, 11000558, 11000566).
- Both carries depend on `slice/i1903fd` (Mother's Wrath 1238053 removed from the Territorial Matriarch). With it left on, the projected tank dies in about half of the +24 fights with 13+14.
- **The verdict on the three rests on the healer.** With the healing our healer gave in recorded pulls the tank dies in about 70%; with i1903fi's 245k a second free for the tank, in 2-15%.

## Decision per route pull and key level

Tank dead by 100 s, % (`project.txt`): our healer / the +24 reference's healing / our healer with Mother's Wrath left on. Seconds (`seconds.txt`): killing the pack
alone before the boss, less what it adds to the boss fight; walking and gathering are not counted.

| carried | +20 | +21 | +22 | +23 | +24 | saved at +24, s | decision |
|---|---|---|---|---|---|---|---|
| 14 | 0/0/0 | 0/0/0 | 0/0/1 | 0/0/3 | 0/0/9 | 26 | carry, from +4 |
| 13 | 0 | 0 | 0 | 0 | 0 | 38 | carry, from +20 |
| 13+14 | 0 | 0/0/2 | 0/0/8 | 1/0/22 | 8/0/47 | 50 | carry |
| 13 with the three | 0 | 0 | 0 | 2/0/4 | 15/1/18 | 61 | no |
| 13 with the three + 14 | 0/0/3 | 2/0/16 | 8/0/43 | 40/0/71 | 71/5/93 | 72 | no |

- The three save about 22 s more than 13+14 here; i1903ff counts 40-47 s with its walk and opening. The references at +21, +22, +23 and +25 leave them.
- `keys N` in the guide is a lower bound only. The three at +20 to +22 alone would need an upper bound in the grammar.
- Only the tank is projected. The other members are not (i1903fc's replay loses one by 237 s in 852 of 1000 fights without any pack).

### With i1903fi's healing (7a83c587669), `healing.txt`

This projection is its own (`project.py`): hits per second from the +24 reference, healing by missing health. It does not use `BotGatherProjection.h`, nor the old
seeds or spike test. Its healer gives a tank low on health 143k a second, below all three of i1903fi's values. With i1903fi's terms put in (+24, Mother's Wrath removed / kept):

| model | recorded pulls: 0 of 15, 0 of 12, 6 of 11 (55%) | 14 | 13+14 | with the three |
|---|---|---|---|---|
| mine, 143k | 1, 1, 44% | 0/8 | 8/50 | 70/93 |
| 204k | 0, 0, 19% | 0/1 | 0/8 | 7/38 |
| 245k, all for the tank | 0, 0, 16% | 0/0 | 0/4 | 2/17 |
| 245k, tank's own healing 9.5% of the damage dealt | 0, 0, 26% | 1/17 | 4/30 | 15/54 |
| the same, 100k of it needed by others | 3, 2, 51% | 11/55 | 31/73 | 64/91 |

- What changes: 13+14 stays carried, except in the last row (31%). The three change from clearly too much to possible.
- What does not: the models that give the tank 204k or more under-predict our recorded deaths (16-26% against 6 of 11, a small sample). So the three stay out until a
  run shows the healer's rate on a tank below half health. Recorded: 126-153k (`healrate.txt`); the reference 93-294k in few seconds.
- The rule for the early gather (below) uses damage only, so it does not change. `FitsBeside`, asked beside it, does change with i1903fi: it will allow more packs.

## Kill order

References, 0-100 s (`dealers.txt`, `damage100.txt`): the dealers name the boss in 80-100% of their casts; the rest are nearly all interrupts on the Earthwhisper Tender.
At +24: Curious Yearlings dead at 7-8 s, Tender 40 s, Thornclaw Gatherers 68-78 s, Territorial Matriarch 79 s.

| | before | now (`BotTargetPlan::UnitKind::Carried`) |
|---|---|---|
| boss with a policy | carried creatures unknown to the lane; a dealer struck what its own assist rule picked (`first10.txt`: Arms leaves the boss at 3 s) | boss |
| boss without a policy | carried creatures first, as priority adds | boss |
| encounter priority add alive | the add | the add |
| dealer cannot reach the boss | no order | the first carried creature it reaches, by `carry_kill` |
| no boss takes damage | no order | the carried creatures by `carry_kill` |
| carried caster standing over 10 yd out of the cleave | nobody | one melee kicker, not while a priority add lives |

- Interrupts: the kick lane already plans every fighting creature's casts, with or without a policy (`PlanKickOrders`). No change. The references kick the Tender 10-19 times a run, the tank most.
- Soak and shelter orders move members in other lanes and are untouched.
- Striking the carried creatures first would lengthen the boss fight by a projected 14 s (14), 24 s (13), 38 s (13+14).
- **Where it meets `slice/i1903eu`**: its most-health strike holds outside boss encounters (`PackFocusTank` returns null while one runs) and only for a dealer without an
  order. During the gather its rule governs, from the boss's pull this order does.

## The pack and the boss together

- Yes, the question must be asked with the boss in it. i1903ff's early gather asks if the party lives through the pack alone; nine creatures pass that, and die with the boss.
- `BotCarryRules::TankHolds`, asked in `Opens`: pack and boss together land at most half the tank's maximum health a second (`bot_gather_incoming`, before Stagger).
- 13+14 at +24: 0.46, gathered early. Nine creatures: 0.59 at +24, 0.54 at +23, refused; 0.49 at +22, accepted. A refusal writes one `carry` row `too_heavy`.
- A refusal only stops the gather while the gate lacks uses. After the gate opens the guide's line decides.
- Merge: it adds one accessor (`TankIncoming`) to `BotGatherCapacity`, which i1903fi rewrites: `git merge-tree` with 7a83c587669 conflicts in that .cpp and .h. Keep the accessor over the new `LookupIncoming`.

## Load, 0-100 s

+24 reference, M a second, landed before Stagger (`load.txt` has all five references, stuns and interrupts by 10 s):

| s | tank: boss + pack | tank lowest % | others: boss + pack | others lowest % | healing tank + others | carried alive |
|---|---|---|---|---|---|---|
| 0 | 0.45 + 0.46 | 44 | 0.25 + 0.10 | 22 | 1.14 + 0.21 | 8 |
| 10 | 0.71 + 0.52 | 40 | 0.52 + 0 | 52 | 1.45 + 0.61 | 6 |
| 20 | 0.06 + 0.36 | 68 | 0 + 0.10 | 71 | 0.51 + 0.16 | 6 |
| 30 | 0.24 + 0.67 | 59 | 0.33 + 0 | 28 | 1.03 + 0.33 | 6 |
| 40 | 0.40 + 0.34 | 47 | 0.03 + 0.10 | 82 | 0.88 + 0.13 | 6 |
| 50 | 0.34 + 0.56 | 32 | 0.75 + 0.08 | 18 | 1.05 + 0.59 | 6 |
| 60 | 0.41 + 0.63 | 10 | 0.14 + 0.02 | 27 | 1.38 + 0.40 | 6 |
| 70 | 0.27 + 0.05 | 65 | 0.15 + 0.03 | 38 | 0.49 + 0.08 | 4 |
| 80 | 0.29 + 0 | 48 | 0.26 + 0 | 37 | 0.26 + 0.32 | 1 |
| 90 | 0.25 + 0.05 | 33 | 0.56 + 0 | 25 | 0.46 + 0.43 | 1 |

- The pack is a load on the tank; on the others the boss is the load.
- Our recorded pulls with three or more carried (`tankbalance.txt`): 0.66M landed a second, tank dead before its healer in 6 of 11; with none or two, 0 of 35.
- Cause: the Matriarch's swings were 1.5-2.2M in ours, 0.92M in the reference. Two parts: her damage modifier, already lowered in the merged tree, and Mother's Wrath
  (+50% a stack at each Yearling's death), which four of the five references remove with Soothe or Paralysis. The removal is on `slice/i1903fd`, not here.

## The gather (`positions.txt`, `first10.txt`)

- +24 reference: Gatherers and Tender from (4308,-5171) at -35 s, Yearlings and Matriarch from (4270,-5162) at -31 s, two Gatherers at (4275,-5179) at -25 s. The pack waits
  at (4255,-5192), is 29-32 yd from the boss at 0 s and 1-8 yd at 5 s, 4 s before the first Ravenous Bellow (9 s).
- Ours, one pack recorded: 7-9 s from the first creature to the boss's pull; the tank stands 1-2 s later. `tank_at`'s first spot (4253,-5249) is about 12 yd further than where it
  stood. A pack 30 yd behind needs about 4-5 s, so it should be in before the Bellow. The gather of both packs and the new spot are not recorded.
- The boss's leaps at 20-25 s and 60 s leave the reference's pack 15-20 yd behind for about 5 s.
- **With a pack carried in there is no countdown and no pre-pull**: the phase needs a party out of combat (`PrePullHolds`), and i1903ef's openers follow its clock. The references have none
  either. Potion and cooldowns come at the pull through `boss_fight`; the references' majors are at 1-10 s.

## Damage by spec (`damage100.txt`), k a second

| | 0-10 s | 10-40 s | 40-70 s | 70-100 s |
|---|---|---|---|---|
| +24 reference: creatures alive with the boss | 8.5 | 7.0 | 6.4 | 2.6 |
| Arms, reference / ours | 852 / 243 | 796 / 454 | 617 / - | 509 / - |
| Feral | 1554 / 184 | 904 / 268 | 724 / 191 | 223 / - |
| Outlaw | 1359 / 190 | 803 / 228 | 667 / 209 | 348 / - |
| Brewmaster | 365 / 146 | 347 / 326 | 286 / 160 | 171 / 179 |
| ours: creatures alive with the boss | 3.7 | 3.1 | 1.0 | 0 |

- Ours are the pulls with three or more carried creatures, the median of members that lived the window; no Arms lived to 70 s.
- On the boss itself the gap is small: the reference Arms deals 28% of 852k = 239k to it at 0-10 s, ours alone on the boss 299k. What is missing is damage on the rest of the pack.
- Part of that is the creature count, part the first 10 s: our dealers reached the boss at 3-9 s. How much each gives was not separated.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903fk --force` | builds, boots, runs the tree |
| `tests/run-offline-tests.sh /build/i1903fk-tests` | 738091 assertions in 485 cases pass; new: `BotCarryRules.cpp`, one case in `BotTargetOrders.cpp` |
| `wow-sql-migration check` | `verdict: ok` |
| guide SQL `--check`, guide and encounters | both up to date with the diff here applied |
| `DBErrors.log` against the boot of the merge alone, GUIDs removed | no new line |
| `did not pass Validate` | 53, as before |
| `Missing name` | 0, with i1903ff's two keys in the slice's `bots.conf` |
| `bot-state-teardown.py --ref slice/i1903fk` | 0 findings |

`den-of-nalorakk.guide.diff` holds i1903fe's diff plus the new `carry_kill` text; it replaces that diff. `git apply --check` passes on the root repository.

## What it cannot show

- Whether our party lives. The model was fitted to 38 recorded pulls of older builds; only 11 had three or more carried.
- Whether the damage exponent holds: n^0.5 is assumed (`project.txt` also has n^0.4).
- Whether the dealers' cleave reaches the pack while the boss leaps.

## What one party run can check, +24

1. Tank alive at 100 s with 13+14 carried; its landed damage near 0.8M a second, not above 1.0M.
2. The Matriarch's swings near 0.9M, Mother's Wrath gone within about 3 s of a Yearling's death.
3. The healer's rate on the tank below half health: at 200k and more, take the three again.
4. Boss share of the dealers' damage 25-45% at 10-40 s; pack dead near 94 s.
5. Pack within 8 yd of the boss at 5 s.

    python3 ours.py ARCHIVE:RUN ; python3 tankbalance.py 60 REF.json ARCHIVE:RUN ; python3 healrate.py 60 REF.json ARCHIVE:RUN ; python3 damage100.py REF.json ARCHIVE:RUN
    sqlite3 -readonly ARCHIVE "SELECT t, payload FROM event WHERE feature='pull' AND type='carry'"

`REF.json` is written by `refwindow.py` from the local Warcraft Logs cache. The readers use `../i1903ev/hoardlib.py` and run from this directory.
