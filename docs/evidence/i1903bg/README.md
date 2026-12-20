# i1903bg: guide keystone lust, creature melee, gather stand (item 1903)

Base: bots 3872576aea4 + the i1903be commits (keystone lust order, Bring Me Another, readers), rebased linear.
Staging: `den-key24.stage` (copy of `../i1903ai/den-key24.stage`, +24) and `den-key2.stage` (+2), concurrent copies per wave
(`./stack.sh stage i1903bg <file> --suffix X`), no GM command after the stage. Telemetry: one database, run_id per wave
(`RAW-WINDOWS.md`). Readers: `run_summary.py DB RUN SUFFIX` (lust, gathers, deaths, The Hoardmonger),
`melee_table.py DB[:SUFFIXES]` (creature melee per hit, every Den entry, against the reference), `../i1903bb/ours_table.py DB RUN
SUFFIX` (pull 10 window: targets per volley). Setup check: `setup.check` (5/5 PASS).

| wave | run_id | build | +24 parties | +2 party |
|---|---|---|---|---|
| 1 | 4 | a1b91a9f48e (lust from guide, melee fixes, collapse stand) | a b c | d |
| 2 | 5 | 6af9dfa9637 (stop-then-stand; regression: a gather in regroup ended as `combat`) | e f g (cut before pull 10) | h |
| 3 | 6 | ccdefb867b5 (fix of wave 2) | i j k | l |
| 4 | 7 | b2abd52c23a (short leg holds while fighting; regression: no_join at 85-100 yd) | m n o | p |
| 5 | 8 | 45cbb1ca75d (no_join short bound only in melee reach) | q r s | t |

## 1. Keystone lust from the guide (review finding)

`Bot.Controller.KeystoneLustHealth` is gone (BotConfig.h/.cpp, no conf key). The guide's `lust route N` line (root patch
`root-guide-lust.patch`: compiler `lust` word, `bot_dungeon_lust` table, README grammar, 4 new tests, 121 pass; `git apply
--check` against root main 299f5a46 clean) names a Mythic Keystone route pull; Den of Nalorakk: route pull 7 (Spirit of
Hunger 11000504, the reference Bloodlust at 34.3 s) and route pull 20 (Avatar of Determination pack, 679.7 s); Nalorakk's
(1436.4 s) is the boss pull plan's. Compiled into `2026_12_20_04_characters_bot_dungeon_guide_den_lust.sql` (RELEASED).
`BotInstanceController::LoadKeystoneLust` joins `bot_dungeon_lust` with `bot_dungeon_route_pull` (startup row: 11 spawns,
2 pulls, 1 map); `PlanLustOrders` qualifies a creature by its spawn on a named route pull, the caster-in-reach selection kept.

All 20 parties (16 at +24 incl. wave 2, 4 at +2): the order went to the shaman on Spirit of Hunger 11000504 (route pull 7) and landed 3.0-3.1 s after it joined
the pull (`order ... route_pull 7 victim 245855 spawn 11000504` then `landed`). Pull time from the key start: +24 158-250 s
(reference 28 s first hit, lust 34.3 s), +2 63-98 s. No party reached route pull 20 (all +24 parties wipe at route pull 10
or earlier). No `range` refusal in any party.

## 2. Creature melee per hit (`melee-after-plus24.txt`, before: `melee-before-i1903be-run4.txt`)

Swing before armor = `original + clean` (CleanDamage holds the armor part and the avoided part); reference = unmitigated
amount of non-critical melee, Mother's Wrath 1238053 stacks read from the enemy Buffs events.

| creature | reference (0 stacks) | before (i1903be run 4) | after (+24, 15 parties) |
|---|---|---|---|
| Curious Yearling 241809 | 0.52M | 0.06M (0.11) | 0.50M (0.97) |
| Territorial Matriarch 241808 | 1.72M (all 1.73M) | 1.00M (0.58) | 1.4-1.6M lowest cluster, median 2.25M with stacks |
| Thornclaw Gatherer 241813 | 1.03M | 0.94M | 0.96M (0.93) |
| Earthwhisper Tender 241814 | 1.04M | 0.95M | 0.95M (0.92) |
| Keen-Eyed Striker 241816 | 1.04M | 0.98M | 0.95M (0.92) |
| Spirit of Hunger 245855 | 1.72M | 1.67M | 1.63M (0.94) |

Swing interval 2.00 s on one victim for every entry, as the reference. The other Den entries (Frostfang, Frigid Mauler,
Avatar, Heart of Rage trash, bosses) are listed with their reference values; no +24 party reached them.

- **Curious Yearling: no Challenger's Might.** Its faction 2136 is neutral to all (FactionTemplate EnemyGroup 0), and
  `ChallengeModeRun::ApplyScaling` scaled only factions hostile to players, so the Yearling kept its +2 health and damage at
  +24 (0.50M predicted from DamageModifier 1.43 at the Thornclaw rate; the 8x gap = level multiplier 6.52 x Fortified). Now a
  creature players can attack (not friendly to players, no NON_ATTACKABLE / IMMUNE_TO_PC / UNINTERACTIBLE) is scaled too.
- **Territorial Matriarch: DamageModifier 1.71 -> 4.48** (Mythic and Keystone rows,
  `2026_12_20_12_world_den_of_nalorakk_matriarch_damage_modifier.sql`). i1903p derived 1.71 from our swing at DamageModifier 1
  sampled with Mother's Wrath stacks (128620 against 48-50k for every other creature); the reference swing 220578 (+2 scale)
  equals the Spirit of Hunger's (229558, DamageModifier 4.63), median over Thornclaw/Tender/Striker/Spirit = 4.48.
  `matriarch-hist-plus24.txt`: the no-stack cluster is 1.4-1.6M (0.9 of the reference, as the rest), +50% per stack above.
  Our median carries more stacks than the reference's (115 of 133 reference swings at 0 stacks): the reference also kills
  the Yearlings first (Mother's Wrath stacks 1-4 at 45-54 s, 141-150 s) but kills the stacked Matriarch 1-15 s after
  (`removebuff` times); ours live longer (the known damage gap).
- The remaining 0.92-0.97 on every entry is uniform (not a creature term).

## 3. Gather stand-and-collapse

`BotPullApproachOrders`: after the last leg (or when the gather stops), the puller walks back to the members' wait point and
stands (`Collapse`); the gather ends once 80% of the creatures fighting the party stand within 8 yd of it, or after 8 s.
The 45 s bound and the tank-health stop no longer end the chain mid-walk: they stop the drawing (`stop` row), and the puller
regroups and stands. While the drawn creatures fight the puller, a leg with no way round, or a creature that does not join
while the puller is in its melee reach, is left after 2.5 s (10 s before: wave 3 party k spent 30 of 45 s holding).

Reference (`../i1903d/ref-units.jsonl`): route pull 10 stacks 5 units within 5.4-7.6 yd (115-118 s); route pull 10+11 at
127-130 s: 9-10 units, median 5.8-6.0 yd from the centre, 80% within 9.6 yd; pull 12 is fought apart. 18 s of gather.

| party | chain 21 end | stand: fighting / within 8 yd (start -> end) | tank at stand | outcome |
|---|---|---|---|---|
| a (w1, no stop) | tank_health 21.8 s | - | 40% | wipe 593 s |
| b (w1) | tank_health 38.6 s | - | 42% | wipe 582 s |
| c (w1) | tank_health 36.2 s | - | 44% | wipe 718 s |
| k (w3) | stop timeout 45.1 s | 8 / 1 at start (healer died 4 s later) | 62% | wipe 645 s |
| n (w4) | stop tank_health 25.2 s | regroup, no stand row (tank died) | 44% | wipe 539 s |
| o (w4) | regroup 29.6 s | tank died in the walk back | 45% | wipe 606 s |
| q (w5) | gathered 39.1 s | 12 / 3 -> 12 / 10 in 2.9 s | 87% -> 73% | tank dead 3 s later (732 s) |
| r (w5) | none (tank died in the gather, 33 s) | - | - | wipe 578 s |
| s (w5) | stand at 41.8 s | 12 / 6 at start | 66% | tank dead 3.4 s later (637 s) |

The +2 copies: d (w1) chain 11 stand 8 s, 5 -> 1 fighting; l (w3) chain 51 14 / 11 -> collapsed in 1.2 s; p (w4) chain 21
collapsed 3 / 3 after 7.4 s; t (w5) chain 21 pack dead in the walk back.

Pull 10 window (`ours_table.py`, `wave*-table-*.txt`), targets per volley: before (i1903be run 4) Bladestorm 2.9-3.0, Cleave
2.0-3.8, Acid Rain 3.0; after: Keg Smash 2.5-5.2, Bladestorm/Whirlwind 50622 1.2-7.0, Cleave 845 1.0-4.3, Ravage 441591
1.0-9.0 (q 6.3, s 9.0 from the stand), Thrash 4.4. The reference 10-15. The window includes the walk, so the stand's
volleys are a few of them.

The pack does close on the puller (q: 10 of 12 within 8 yd in 2.9 s), but the +24 tank dies within 3-4 s of the stand in
every party that reaches it: 12 creatures on the Brewmaster at the reference's per-hit (now including the Matriarch's and
the Yearlings') are beyond its sustain. The far creature at every stand start is an Earthwhisper Tender 241814 (27-67 yd):
it closes or dies within the 8 s; a line-of-sight stand point was not built.

## Times and deaths

The Hoardmonger (+2 regression copies): d pulled 632.8 s, kill 33.9 s; l 593.4 s, 33.3 s; p 563.5 s, 34.4 s; t 561.9 s,
37.0 s; no deaths in any +2 copy (i1903ai +2 kill 33.4 s). No +24 party reached The Hoardmonger (reference 270 s): deaths per
+24 party over its run 7-16 (`wave*-summary-*.txt`); 4 of the 12 +24 parties of waves 1, 3, 4, 5 wipe before route pull 10
(c, j, k, q) and the others lose members there (route pull 5 Territorial Matriarch with stacks on the tank, wave 3 i: 12.5M in 57 s; route pull 7/8 Spirit of Hunger with
Earthwhisper Tenders, k: 13.9M + 9.0M on the tank in 44 s).

## Open

- The +24 tank's sustain against 10-15 creatures (reference 958k/s taken, survives): unchanged here, it decides route pull 10.
- Matriarch kill speed with Mother's Wrath stacks (the damage gap).
- Route speed: the Spirit pull at 158-250 s against the reference 28 s.
- The gather's first leg is 95-115 yd from the commit point (10-13 s walk in every party).
- `ours_table.py` attributes Blade Flurry 22482 at 500-2800 hits per window (present since i1903bb), not checked here.
