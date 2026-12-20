# i1903e - Nalorakk Mythic: the party behind Zul'jarra's barrier, the tank in Forceful Slam (item 1903)

## Mechanism
- Extended: the encounter policy (`encounter` blocks of the dungeon guide -> `BotEncounter::Policy`) with a new generic
  rule `cover ENTRY from CASTER during SPELL stand YD [tank YD] arc ANGLE` (`bot_encounter_cover`): while CASTER casts SPELL
  (or the cover holds SPELL's aura) every member stands behind ENTRY, away from CASTER; tank on the line `tank` yd behind,
  the others `stand` yd behind on +-`arc` in guid order. Executor `BotAI::UpdateEncounterCover` (BotAICover.cpp), its own
  `MoveOwner::Cover` (rank above the hazard escape, below the walk-out; the assist and kick chases are refused while it holds,
  as for the walk-out). Geometry `BotEncounterCover.h` (Catch2 `tests/game/BotEncounterCover.cpp`). Why not the positions
  lane: its stand/spread orders are tied to a no-go disk or an aura bearer; the per-bot walk-out pattern fits a timed window.
- Reused for Forceful Slam: the tank lane's `tank_soak` (`BotTankOrders`) fed by `BotHazard::NotePendingImpact`, which
  `boss_nalorakk_loa_of_war.cpp` CastForcefulSlam now calls (impact at Zul'jarra, the slam's radius, for the victim). The
  same announcement is a ground hazard for the other members.
- Guide block: `den-of-nalorakk.guide.diff`; compiler: `compile_dungeon_guide.py.diff`, `dungeon-guide-README.md.diff`,
  `test_dungeon_guide.py.diff` (all `git apply`-clean on the root repo). Compiled into
  `sql/updates/characters/master/2026_12_19_01_characters_bot_encounter_guides_generated.sql` (applied: `updates` row RELEASED).

## Results (barrier_table.py over Server.log; round1-/round2-barrier-table.txt; telemetry round*-encounter-*-ref.txt)
Round 1 (8adec576c39, copies a/b/c = i1/i2/i3) and round 2 (5d02ccd1fd1, copies d/e/f = i4/i5/i6). Ticks = members
behind / 5 at each of the 3 hits; deaths from telemetry. "ok" = every living member behind on >= 2 of 3 hits.

| copy | Onslaught 1 | 2 | 3 | 4 | Slams hit (1..) | result, time alive |
|---|---|---|---|---|---|---|
| a i1 | 2/5 5 5 ok | 4/5 5 5 ok | 4/5 5 5 ok | - | 1, 5, 1 | kill 99.8 s, no death |
| b i2 | 4/5 5 5 ok | 4 4 4 FAIL (healer) | 4 4 4 FAIL (healer) | 0 1 1 (3 dead) | 1, 5, 1, 0 | wipe, deaths 102-158 s |
| c i3 | 3/5 5 5 ok | 5 5 5 ok | 2 2 2 ok (3 dead) | 1 1 1 ok (4 dead) | 2, 5, 1, 1 | wipe, deaths 57-118 s |
| d i4 | 3/5 5 5 ok | 4/5 5 5 ok | 4 4 4 ok (1 dead) | 0 0 1 | 2, 5, 2, 1 | wipe, deaths 53-118 s |
| e i5 | 4/5 5 5 ok | 5 5 5 ok | 3 1 1 FAIL | 0 0 0 (all dead) | 1, 5, 1, 0 | wipe, deaths 61-102 s |
| f i6 | 3/5 5 5 ok | 3 3 4 FAIL (Saedragliaxf) | 2 2 2 FAIL | 0 0 0 | 1, 5, 2, 0 | wipe, deaths 87-125 s |

i1903b's unshielded party: 12 of 46 ticks with anyone behind, death in 54-91 s. Here Onslaught's share of damage taken is
9-22 %; the deaths are Spectral Slash from the Echoes (35-52 % of damage taken) and Forceful Slam 2.

## Found
1. The cover window opens only when the 7 s cast ends (the aura branch): the members get 1 s before the first hit, so
   hit 1 misses 1-3 melee in every copy. Telemetry: Tretrarreisa cover claim 17:50:49.7, cast start 7 s earlier; round 2
   (cast branch rewritten to take any cast of the spell) unchanged: Saedragliaxd 17:59:09.4, ends 17:59:12.4 with the
   aura. So `GetCurrentSpell(CURRENT_GENERIC_SPELL)` of Nalorakk does not return 1297792 during its cast as read from the
   bot's tick; not resolved (see report Next).
2. Forceful Slam 2 (cycle +43, lands +48) hits all five in all six copies: the members gather at Zul'jarra for the Fury
   of the War God Echo block (Combat.avoid.hazard `block`, aura 1243002) as it lands; the block spot ignores the
   announced impact. Slam 2 killed Saedragliaxd (d) and Tuflashorf (f).
3. A member far out (an Echoing Maul mark carried away) does not reach the slot in the 3 s window (Kukokarnb 26-53 yd out,
   Combat.avoid.hazard block_wait round the Echoes).

`nalorakk-cover.check(.out)` counts raw lines over the whole round 2 boot, including dead-party ticks and the wiped
parties' own re-pulls; the table above is the per-copy verdict.

## Round 3 (d16914d3b79, run_id 8, copies d/e/f = i4/i5/i6; round3-barrier-table.txt, round3-encounter-11..13.txt)
Changes: the cover window opens from the caster's announced cast (`ScriptedCastTimeline::GetUpcomingCasts` lists the rule's
spell due within a 3 s lead; kept per bot until the announced cast's start + cast time + 1.5 s, or the cast / the cover's aura
holds); the charge-block spot (Echo block, aura 1243002) is not taken when it lies inside an announced pending impact
landing within 6 s that is not the member's to soak (the hazard escape keeps the member out). Catch2 `[cover]` 42 assertions
in 5 cases pass.

| copy | Onslaught 1 | 2 | 3 | 4 | Slams hit (1..4) | result, time alive |
|---|---|---|---|---|---|---|
| d i4 | 5 5 5 ok | 5 5 5 ok | 5 5 5 ok | 5 5 5 ok | 2, 1, 1, 1 | kill 142.0 s, no death |
| e i5 | 5 5 5 ok | 5 5 5 ok | 5 5 5 ok | 4 4 4 FAIL (Kukokarne never behind) | 1, 2, 1, 1 | kill 130.7 s, 2 deaths (Spectral Slash 114 s, 125 s) |
| f i6 | 5 5 5 ok | 5 5 5 ok | 5 5 5 ok | 5 5 5 ok | 2, 1, 4, 1 | kill 133.0 s, no death |

Onslaught: 11 of 12 pass (round 2: 10 of 17 with the wiped re-pulls; the 6 first-pull Onslaughts 1-3 of d/e/f were 5 ok/1 FAIL
per copy at best). Slam 2 hits the tank alone in d and f, tank plus the healer in e; Slam 3 in f hits 4 (fail: the only slam with more
than one other). Slam 1 hits the tank plus one melee in d and f. Kills 3 of 3 (round 2: 0 of 3), Spectral Slash deaths 2 of 15 member-pulls.

## Next
- Slam 1 and 3 hit one extra member in some copies (the member that stands where the tank soak impact is announced, `i6` slam 3
  hit 4): the barrier-spot / Echo-block check covers only the charge-block spot; read the `Combat.avoid.hazard` lines at i6 +93 s.
- Onslaught 4 in e: Kukokarne (healer) never behind for 3 ticks; read its `Bot cover:` and heal-position lines near +103 s.
- The main session applies `den-of-nalorakk.guide.diff` and the compiler diffs to the root repo at landing; the slice's migration
  `2026_12_19_02_characters_bot_encounter_guides_generated.sql` is the compiled result (root guide hashes match).
