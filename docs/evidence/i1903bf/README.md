# i1903bf: The Hoardmonger pulled with live route trash, Spoiled Supplies, pile vs slam order (item 1903)

Base: slice/i1903bc (rebased onto bots fdb60ba509b, linear). Staging: `../i1903ai/den-key2.stage` (+2), `../i1903ai/den-key24.stage`
(+24), `den-key5.stage` and `den-key15.stage` (den-key2.stage with `keystone 586 5` / `586 15`), concurrent party copies per
build (`--suffix`). Raw windows: `RAW-WINDOWS.md`. Readers: `ref_target_share.py` (party damage per enemy and per player over a
window), `ref_spoiled.py` (Spoiled Supplies hits per cast and tick), `ref_order.py` (pile runs against slams over the 24 pooled
fights of `docs/reference/mplus/den-of-nalorakk/`).

## 1. Reference

- **Who the +24 damages with the boss** (`ref-target-share-24.txt`, 260-400 s): the trash takes 60-77 % of the party's damage
  until 340 s (Thornclaw Gatherers 41-55 %, Earthwhisper Tender 10-13 %, Territorial Matriarch 11-14 %, Curious Yearlings dead by
  278 s), The Hoardmonger 23-34 %; from 350 s the Tender (32-37 %) and the boss (63-69 %). Every player splits 30-44 % boss /
  56-70 % trash: the trash is the focus, the boss takes the cleave. The Tender (a caster) dies last.
- **When the carried pack is hit**: the +24 pulls route 13 and 14 at 235-239 s and the party's first damage on them lands at
  262 s, 8 s before the boss pull (270 s); +4 and +5 hit the Matriarch pack 2-4 s before the boss (`../i1903bc/ref-positions-2-5.txt`).
  The pack is dragged to the room unhurt.
- **Spoiled Supplies** (`ref-spoiled.txt`, 11 casts in 5 fights): 9 hits per cast (8 at +24, one player dead or immune per tick),
  at 1.3-1.5, 2.0-2.4, 3.5-3.7, 3.9-4.5, 5.7-5.9 and 6.1-7.1 s after the cast: two players on the odd aura ticks (1100 ms period,
  6 ticks, SpellEffect EffectMiscValue 6600), one on the even ticks. No Rotten Mushroom summon is logged.
- **Pile vs slam** (`ref-order.txt`, 72 health crossings in 24 fights +2..+25): the pile run comes first whenever no slam is
  casting (63), 1.3-2.8 s after the crossing; a crossing during a slam cast (8) or at its start (1) waits for the slam and the
  pile follows 2.2-5.5 s after the crossing. The slam keeps its 40 s cycle. Our script already does this: the slam leap and cast
  return before the pile check, and the pile check runs before the event queue (no change).

## 2. Design

- Guide word: `route DIFFICULTY PULL spawn S[,S...] into BOSS [keys MIN[-MAX]] | label`. `into` names the next `kill` (refused
  otherwise); `keys` holds the carry to those keystone levels. Den: route 13 `into 241812 keys 15` (Tender + 2 Gatherers: the
  +24 carries them, +4/+5 do not; 15 is the midpoint of the nearest levels without and with them), route 14 `into 241812 keys 4`
  (Matriarch + 2 Yearlings: +4, +5, +24). Compiled to `bot_dungeon_route_pull.into_boss/key_min/key_max` (columns added when
  missing). Root patch `root-guide-compiler.patch` (guide, README, compiler, 6 new tests; 125 pass; `git apply --check` clean
  on root main 299f5a46).
- Runtime: a carried pull waits, walked past, until its boss can be pulled (alive, out of combat, not immune: the offerings
  gate opened) - `BotDungeonMgr::CarryOf`, `CarryBossReady`, `RouteWalksPast`. Then the route pick opens it and the pull-walk
  lane (`BotPullApproachOrders::MakePlan`) gathers every pull carried into that boss as one chain (chain id boss | 0x80000000),
  the regroup leg walks to a point in front of the boss's body on the puller's side, and the puller pulls the boss (taunt, else
  attack) with the pack alive (`DrawBoss`; rows `pull carry gather|boss_pulled|boss_joined`). The members follow the trail to
  the boss and hold their damage on a carried creature until it stands within 30 yd of the boss (`CarryHoldsDamage`).
- Target lane (`BotAI::PlanTargetOrders`): while the carry boss and carried creatures fight the party, the carried creatures are
  priority adds (after the kill-first ones, the smallest max health first) and the boss a boss unit, so the dealers focus the
  trash and cleave the boss; a carried creature away from the boss (the Tender caster) is the ranged dealers' only.
- The walk's below-sight ranged pull (`PickNextPack`, a creature under the puller's floor out of sight) now walks past what the
  route walks past: it ranged-pulled the carried Curious Yearling 11000567 at +5 before the boss could be pulled.
- Spoiled Supplies (`spell_hoardmonger_spoiled_supplies`): two throws on odd ticks, one on even ticks, distinct random players.

## 3. Check

Builds: 80282ca1888 (carry, Spoiled Supplies; +2 encounter 1, +5/+15/+24 first runs), ba6025bebb0 (below-sight ranged pull
filter; encounters 3-6), 6bceab45ce0 (carry damage hold; encounters 7-9, the final build). `i1903bf.check` -> `check-result.txt`
(4/4 PASS: 3 Hoardmonger kills on the final boot, 9 pile leaps, 5 slams, every kill with 0 deaths).

Carry rows on the final build (telemetry `event` feature `pull` type `carry`):

| party | key | route 14 (into 241812 keys 4) | route 13 (keys 15) | boss pull |
|---|---|---|---|---|
| instance 7 | +15 | `boss_ready` 13:59:48 at 97.6 yd -> `gather` 3 creatures -> `boss_pulled` 14:00:05 at 10.4 yd, `carried_alive 2` | aggroed by proximity at 13:56:07 (`engaged in_pack false`) while the boss waited (immune); killed | encounter 9: kill 125.1 s, 0 deaths; Territorial Matriarch melee 3,335,065 in the fight (dies 14:00:27, 22 s in) |
| instance 6 | +5 | aggroed by proximity at 13:53:20 (`engaged in_pack false`) on the walk to route 13, boss immune; killed | not carried at +5 | encounter 8: kill 60.7 s, boss alone |
| instance 3 (ba6025bebb0) | +5 | `gather` 13:41:22 -> pack died on the walk (13:41:37 `cleared`) -> boss pulled alone 13:41:43 | - | encounter 4: kill 69.7 s, 0 deaths |
| instances 8, 5 | +2 | nothing carried (no `carry` row) | - | encounters 7, 5: 32.4 s, 30.7 s, boss alone |
| instance 9 | +24 | not reached: route pull 10, 8 deaths (as every +24 copy before; `key24-deaths.txt`) | - | - |

Per ability against the pooled reference (`../i1903bc/ref-ability-damage-2-5.txt`, ratio ours/retail):

| fight | kill s (retail) | Ravenous Bellow | Spoiled Supplies hits / dmg | Hearty Bellow | Bonespike Slam hits | melee |
|---|---|---|---|---|---|---|
| +2 enc 1 | 34.5 (42.5) 0.81 | 0.72 | 8 / 0.89 | - | 0 (1) | 2.16 |
| +2 enc 3 | 33.9 0.80 | 0.72 | 6 / 0.63 | - | 0 | 0.63 |
| +2 enc 5 | 30.7 0.72 | 0.73 | 2 / 0.23 | - | 0 | 2.20 |
| +2 enc 7 | 32.4 0.76 | 0.71 | 5 / 0.48 | - | 0 | 0.47 |
| +5 enc 4 | 69.7 (79.3) 0.88 | 0.75 | 9 / 0.50 (18) | 1.00 | 1 (0) | 0.79 |
| +5 enc 8 | 60.7 0.77 | 0.73 | 9 / 0.60 (18) | 0.63 | 0 | 1.35 |

The +2 fights end in 31-35 s: one Spoiled Supplies cast lands (retail +2: one cast at 23.8 s, 9 hits); a cast cut short by the
kill gives the low counts. The +5 reference has two casts (18 hits); ours one in 61-70 s. Encounter 9 (+15) has no reference
level in the pooled table. Encounter reports: `encounter-<n>.txt|json`.

## 4. Still open

- **Proximity aggro breaks the carry**: the route walks past a carried pack (`RouteWalksPast`), but the walk to the next pull
  passes within its aggro radius (+5: route 14 at (4265,-5151) on the way to route 13 at (4307,-5170); +15: route 13 during
  route pulls 10-12). The pack then fights alone before the boss is awake. A fix needs the walk planner to keep a carried,
  waiting pack's aggro radius out of the path, or the route to visit the carried pulls' area only after the boss's offerings.
- **The +4/+5 route 13 question**: at +5 our route still pulls route 13 before the boss (not carried at keys < 15); whether
  retail +4/+5 skip it was not read.
- **+24 never reaches The Hoardmonger** (route pull 10 wipes, every copy). Staging at route pull 13 is not possible with the
  stage tooling: `cleared` kills routes 13/14 too, and the pending route pulls 1-12 draw the party back. The +24 carry of
  routes 13+14 is unexercised; the +15 copy exercised route 14 only (route 13 leaked by proximity).
- Carry damage hold: the +15 Curious Yearling 11000567 died 1 s before the boss pull (within 30 yd), the Matriarch fought
  22 s with the boss; the +24 reference keeps the pack 77 s into the fight. The carried order is by max health, the reference
  kills the Tender last.
- Ravenous Bellow 0.71-0.75 and no Bonespike Slam hit at +2 (retail 1 hit) are unchanged from i1903bc.
- Putrid Burst (1245593) takes 1.0-6.2 M at +5 (encounters 4, 8) and 12.1 M at +15; the +2-+5 reference rows have none: not read this run.
- `tests/game/BotDungeonRoute.cpp` cases are written but not built (`BUILD_TESTING=0` in the slice).
