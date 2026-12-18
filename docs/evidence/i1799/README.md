# item 1799 - movement abilities on fight walks

## Change
- `BotAI.cpp` `WalkAbilities`: one table with six kinds (forward teleport, self speed, ground speed, target charge,
  point leap, group speed) and a use per row (any bot, melee rows, urgent only). New rows: Charge 100, Wild Charge
  102401 (cast as 49376 in Cat Form, 16979 in Bear Form), Shadowstep 36554, Heroic Leap 6544, Infernal Strike 189110,
  Stampeding Roar 106898 (Cat or Bear Form), Spirit Walk 58875. Divine Steed, Sprint, Tiger Dash and Dash (Cat Form),
  Death's Advance, Fel Rush, Chi Torpedo and Roll moved from urgent-only to ordinary walks of 12 yd or more. Hover,
  Aspect of the Cheetah and Gust of Wind stay urgent-only.
- `UseWalkAbility(x, y, z, why, urgent, target)`: a target walk (the victim) or a point walk. The party tank spends
  only the Tank rows (Charge, Wild Charge, Heroic Leap, Infernal Strike) and only on its approach to its victim, never
  on a hazard escape. Another bot closes only on an enemy already in combat. A global-cooldown row is cast only when
  the victim is out of reach. Landing checks (floor, line of sight, no-go disk, ground hazards, path length) for the
  forward teleports and the leaps; no jump to a victim off the bot's floor (more than 6 yd above or below, or 3 yd over
  its floor); a fixed-length dash is not used on a walk to the victim shorter than the dash.
- Callers added: the melee posture chase (victim 10 yd or more beyond reach), the ranged band approach (10 yd beyond the
  band), and a follow or steer walk in a fight (`UpdateFightWalk`, toward its spline's end).
- `Combat.encounter.walk` event and the `fight_walk` line in `Bots.log`: one per fight walk of 10 yd or more (bot,
  class, spec, role, why, chase, urgent, walk yd, walk s, the rows ready at its start and not used, the rows used).
  Used rows come from every cast of a row's spell (`NoteCastPrepared`), the rotation's own Charge or Heroic Leap
  included. `walk_ability` lines name each table cast.

Spell facts (wowdb2 `spell`): Charge 8-25 yd no global cooldown; Wild Charge 49376/16979 25 yd 15 s; Shadowstep 25 yd,
charges; Heroic Leap 40 yd (jump effect 254, script checks the path); Infernal Strike 30 yd jump; Stampeding Roar
1.5 s global cooldown, 15 yd; Dash and Tiger Dash 1.5 s global cooldown; Sprint, Divine Steed, Death's Advance, Roll,
Spirit Walk no global cooldown. Not added: Grappling Hook 195457 and Blade Rush 271877 (a dummy effect with no script
moving the caster in this core), Shadowstrike from stealth (aura 245623 adds range but no teleport is scripted), Travel
Form and Cat Form shifts.

## Runs (one slice, waves of 2 raids and 3 parties at once)
| run | binary | stages |
|---|---|---|
| 4 | 73e7ce79a8 (event only, old rows) | Nek'zali reference stage x2 (no suffix, B), Den of Nalorakk A/B/C |
| 5 | 1c840431b6 (fix) | Nek'zali x4 (C, D, then E, F), Den of Nalorakk x (A/B/C) |
| 6 | 73e7ce79a8 sources rebuilt (baseline wave 2) | Nek'zali G, H, Den of Nalorakk y |
| 7 | 70be131a4a (fix + off-floor guard + Cat Form speed) | Nek'zali I, J, Den of Nalorakk z |

Every wave's bots were fresh (suffix copies; the previous wave's bots parked with `bots logout`).

## Results
`before-after.md` (per class, pooled), `baseline-tables.md`, `after-tables.md`; Nek'zali pulls against
`3470-raid-finder-nekzali-4XywCMHbAdz9fcKr-15` (reference 204.3 s, band 204.3-255.4 s):

| pull | run | kill time | deaths |
|---|---|---|---|
| 1, 2 | 4 | 227.1, 221.2 s | 0, 0 |
| 30, 31 | 6 | 226.2, 223.4 s | 0, 0 |
| 12, 13, 15, 17 | 5 | 222.6, 222.0, 218.3, 220.3 s | 0 |
| 44, 45 | 7 | 228.4, 216.1 s | 0, 0 |

Pooled, baseline runs 4+6 against final run 7: walks with a ready ability and none used 53% -> 16% (Nek'zali), 55% ->
19% (Den of Nalorakk, run 6 against run 7); walk seconds per wave -9% in both; seconds per walk 4.95 -> 4.63 and 5.37
-> 4.79. Per class the walk seconds do not all fall: Nek'zali Demon Hunter +3%, Warrior +2%, Priest +9% (6 walks);
Den of Nalorakk Paladin +2% and the classes with no table row (Hunter, Warlock, Brewmaster Monk) +1 to +4%.

Left unused after the fix (run 7): Fel Rush on Nek'zali (landing refused: line of sight, no-go disk), Roll for the
monks (`move` walks aim at the spline's end, so the line of sight test fails round corners), Wild Charge for the
Guardian tank on dungeon pulls, Charge or Heroic Leap beside the other one for warriors (one walk uses one).

## Den of Nalorakk party A, baseline run 4
Wkadruid (Guardian) pulled The Hoardmonger and then steered `dungeon_navlink_approach` legs toward
(4584.0, -5182.6, 52.4) every tick from (4238, -5283) without reaching it; the party never killed The Hoardmonger in
that run (open items 1855, 1813). Runs 5, 6 and 7 party A finished.

## Falls
Run 5: Wkasubtx Shadowstepped to a Keen-Eyed Striker standing on a perch at z 118.8 over a floor at 91.4 and fell
27 yd (`Travel.steer.fall` drop 27.3), alive. The off-floor guard (run 7) refuses that jump. Run 7's one
`Travel.steer.fall` is Wkafuryz after the Fury rotation's own Heroic Leap row (native line 96) at the same perch; run
4's Wkafury fell there the same way.

# Round 2 (slice i1799r2, from bots 26cb3d14a5)

## Change
- Diagnostic: `fight_walk` (`Combat.encounter.walk`) gains `unused_why`, the reason each ready row stayed unused
  (`UseWalkAbility`'s skip with the walk left at that call; a weak reason - short, range_far, not_applicable - gives
  way to any other), and `calls`, how often the table was asked on the walk (`no_call` = never). The counted fields
  (`ready_unused`, `used`) are computed as in round 1, so round 1's runs stay the baseline.
- Off-floor guard: round 1 refused every jump to a victim more than 6 yd above or below the bot. A victim standing on a
  lower or higher floor (Nek'zali's stairs from z 553 to 540, Den of Nalorakk's ledges) is now charged or teleported
  to (Charge and Wild Charge path themselves, Shadowstep lands on that floor); dashes and leaps rely on their landing
  checks. Only a victim hovering or perched 3 yd or more over the floor under it (floor searched down from its own
  height: the Keen-Eyed Striker, entry 245752, at z 119 over 95) is refused (`off_floor_hover`).
- Dashes and leaps are aimed along the walk's navmesh path (the point the jump's length along it), not straight at
  the walk's end; a leap lands on the path.
- A fixed-length dash is not used on a walk shorter than the dash by more than 5 yd: the path length on a walk to a
  point (round 1 had no guard there), the gap to the melee edge on a walk to the victim (round 1: any shorter walk).
- Every tick of a fight walk asks the table: toward the chased enemy (any layer's chase: the engage, a dungeon pull, a
  restored band, the posture chase), toward the unit followed, or toward the spline's end. Round 1 asked only at the
  posture chase (gap 10 yd or more) and on `move` walks toward the spline's end, so a global cooldown at the moment a
  layer gave its order cost the walk its row, and a follow or another layer's chase asked nothing.
- Speed rows weigh the walk left on the spline when longer than the gap (a chase round the victim to its back).
- The party tank's dungeon pull (`BotDungeonMgr` OpenOn) and chain gather approach spend the tank rows
  (`walk_ability ... why pull ... tank 1`).
- Row minimums: Charge, Wild Charge, Shadowstep 8 yd (Charge's own minimum range); Divine Steed, Sprint, Spirit Walk,
  Tiger Dash, Dash, Death's Advance, Fel Rush, Chi Torpedo, Roll 10 yd (were 12). A walk of 10-12 yd is now owed
  those rows, which makes the after side stricter than round 1's count, never looser.
- `walk_table.py`: `--base-db` (base runs from round 1's archived database) and `--why` (per class reasons).

## Runs (slice i1799r2; every wave fresh bots by suffix, the previous wave parked with `bots logout`)
| run | binary | stages |
|---|---|---|
| 2 | 36186af474 (path aim, tank pull, first diagnostic) | Den A/B/C k, Nek'zali n, p (interrupted by the rebuild) |
| 3 | 36186af474 + reason keeps the most walk | Den q (interrupted), Nek'zali r, s (pulls 3, 4) |
| 4 | 84b671c956 (level guard by path, spline walk left, every chase asks) | Den t (interrupted), Nek'zali u, v (pulls 5, 6) |
| 5, 6 | d46383e1fd | crashed (null victim in the off-floor read on a point walk, fixed in 5840cb045d) |
| 7 | 5840cb045d (charges ignore level) | Den b, Nek'zali c, d, e, f (pulls 7-10) |
| 8 | db26f72edc (point walks ask every tick, dashes and leaps rely on landing checks) | Den g, Nek'zali h, i, j, o (pulls 25-28) |
| 9 | 11003bd404 (final: every walk asks every tick, follow included) | Den a, Nek'zali ka, kb, kc, kd (pulls 42-45) |

The Nek'zali stage needs `Bot.Stage.SkipFinderItemLevel = 1` in the slice's bots.conf (the reference's Guardian at
ilvl 272 is otherwise locked out of finder 3316).

## Round 1's candidate causes
1. **`move` walks aimed at the spline's end - confirmed, fixed.** Round 1 run 7's `move_ability` rows: Roll on `move`
   walks refused `landing_los` 12 times against 23 casts. Dashes and leaps now aim along the navmesh path; run 9 has `Roll:landing_los` on 0 Nek'zali walks.
2. **No dash-longer-than-walk guard on point walks - confirmed, fixed** (path length less 5 yd).
3. **Spirit Walk ahead of Ghost Wolf - refuted.** Ghost Wolf is the third row, Spirit Walk the fourteenth; one walk
   uses one of them and the other reads `sped_up` (speed already 1.5 or more). The shaman's remaining ready-none-used
   walks are `Spirit Walk:short` (no order left 10 yd or more of walk) and `sped_up` from another speed effect already
   on the bot (Stampeding Roar 106898 from the raid's druids, Spirit Wolf 260881/260882), a game state, not a gate.
4. **Guardian pull walk never reaches the posture-chase hook - confirmed, fixed.** `BotDungeonMgr` OpenOn and the
   chain gather install the tank's chase; both now call `UsePullWalkAbility` (`why pull`), and every chase asks the
   table each tick. Final wave: `walk_ability Infernal Strike (189110) ... why pull ... tank 1`, `walk_ability Wild
   Charge (16979) ... tank 1` on chase walks. The Guardian's 10 ready-none-used walks in run 9: `off_floor_hover` 2
   (the perched Keen-Eyed Striker), `range_far` 1, `los` 1, `cast_refused` 1, and `no_call` 5 (14-47 yd walks on which
   no layer asked the table, the same unread movement as the Warrior's below).
5. **Warrior Charge / Heroic Leap and Rogue Shadowstep unused on Den of Nalorakk - confirmed bot-side gate, fixed.**
   The round 1 off-floor guard (|dz| > 6) refused charges and teleports to victims standing on another floor, e.g. run
   3 `Wkasubtq ... why chase yd 34.0 ... ready_unused [Shadowstep] used [Sprint] ... unused_why [Shadowstep:off_floor@29]`,
   `Wkafuryq ... ready_unused [Heroic Leap] used [Charge] ... unused_why [Heroic Leap:off_floor@17]`; on Nek'zali the
   same guard refused every gap closer down the stairs from the entrance (`off_floor_level`, victim 263039 Venomfang
   Assassin at z 540, bot at 553, 44 refusals in run 4). Not bot-side and left alone: Charge's 25 yd range
   (`range_far`, Heroic Leap is used instead on those walks), Charge's line of sight (`los`), the perched Keen-Eyed
   Striker (`off_floor_hover`), and walks on which no order left 8-10 yd to the victim (`short`, `no_call`).

## Falls
Each run 7-9 has one `Travel.steer.fall` (caller `chase_short`, drop 10.6-12.9 yd): Wkafury at the Keen-Eyed Striker
perch about 15 s after staging, as in round 1's baseline run 4 and final run 7. Run 9's fight_walk for it reads
`used [Heroic Leap,Charge]` before any `walk_ability` line of that bot: the rotation's own Heroic Leap and Charge,
no table cast.

## Results (final run 9, binary 11003bd404, against round 1's baseline; `round2-tables.md`)
Nek'zali pulls 42-45 against `3470-raid-finder-nekzali-4XywCMHbAdz9fcKr-15` (band 204.3-255.4 s): 215.0, 220.1,
220.0, 218.3 s, 0 deaths (`round2-nekzali-pull4[2-5].txt`); run 8 pulls 25-28: 219.1, 215.9, 213.2, 219.5 s, 0 deaths.
Den of Nalorakk: every party killed Nalorakk in runs 7, 8 and 9 (encounters 56, 57, 59 in run 9), 0 deaths.

'Ready, none used' (the acceptance share; baseline -> run 9; run 8 in brackets):

| class | Nek'zali | Den of Nalorakk | walk s per wave Nek'zali | walk s per wave Den |
|---|---|---|---|---|
| DeathKnight | 50% -> 17% (8%) | 48% -> 2% (0%) | -9% | -13% |
| DemonHunter | 87% -> 39% (47%) | 52% -> 18% (16%) | -5% | -17% |
| Druid | 26% -> 1% (1%) | 82% -> 19% (13%) | -7% | -8% |
| Monk | 89% -> 34% (34%) | 0% -> 0% (Brewmaster, no row ready) | -16% | +16% |
| Paladin | 0% -> 0% | 77% -> 5% (9%) | -9% | -8% |
| Priest | 7% -> 0% | 9% -> 17% (29%) | -38% | -20% |
| Rogue | 95% -> 33% (24%) | 95% -> 16% (17%) | -16% | -4% |
| Shaman | 82% -> 24% (19%) | 91% -> 0% (0%) | +1% | -7% |
| Warrior | 60% -> 22% (20%) | 44% -> 27% (30%) | -6% | -12% |
| Mage | 25% -> 25% (20%), 6 walks | - | -13% | - |
| Evoker | 0% (Hover is urgent-only) | 0% | +61% (14 -> 23 s, 6 walks) | -21% |
| all | 53% -> 18% (16%) | 55% -> 12% (12%) | -8% | -10% |

Misses and their reasons (`--why`, final run 9):
- Demon Hunter, Nek'zali 39%: `Fel Rush:short` 16 (every order on the walk left under 10 yd: the melee stand's rim
  waypoints round Nek'zali's no-go disk and chases begun within 10 yd of a moving victim; a 15 yd dash there carries
  the bot well past the spot) and `Fel Rush:gcd` 7 (Fel Rush 195072 is in global cooldown category 133 with a 0.5 s
  start recovery; the Havoc rotation keeps that cooldown running). Game limits of the walk's shape and the spell.
- Monk, Nek'zali 34%: `Roll:short` 25 (the same rim and short chase walks), `landing_hazard` 5 and `landing_no_go` 3
  (the roll would land in a ground effect or the disk), `casting` 3 (the Mistweaver's channel).
- Rogue, Nek'zali 33% (run 8: 24%): `Sprint:short` 17 (as above), `Shadowstep:not_applicable` 9 (the walk began as a
  chase and went on as stand orders to a point, where Shadowstep has no target), `range_far` 7 (Shadowstep's 25 yd).
- Warrior, Den of Nalorakk 27% (run 7: 12%, run 8: 30%; 13 of 49 walks): `no_call` on 28-63 yd walks with
  `calls 0`: no layer asked the table on the whole walk. Not read further: the likely movement is a steer or nav-link
  leg (`BotSteer::MoveTo`, a hop) whose spline ends within 10 yd of the bot, which `UpdateFightWalk` does not ask for; `Charge:not_applicable` 5 (a chase continued as point orders). Not a gate in the table; the walk
  is a chain of short legs.
- Walk seconds per class: Shaman Nek'zali +1% (279 -> 281 s; 8 of its ready-none-used walks were already sped up by
  Stampeding Roar or Spirit Wolf), Evoker Nek'zali +61% on 6 walks with no ordinary row, Monk Den +16% (Brewmaster
  tank, no row ready on any walk); every other class with a row falls.

# Round 3 (slice i1799r3, from bots f45e5d3393)

## Change
- Path cost: `UseWalkAbility` reads a row's global cooldown (it needs only the cast spell) before the off-floor read and
  the navmesh path; a fixed-length dash on a walk to the victim is refused as `dash_long` before the path (the gap needs
  none); a `dash_long` refusal on a point walk, which read the path, holds the table for a second as a refused landing
  does. Every path the table reads is now followed by the one-second limit, so a moving bot reads at most one walk path a
  second. `walk_ability` BotPerf timer (`.bots perf`, `Debug.perf.window`): calls, `acted` = calls that read the path.
- `no_call` cause: a fight walk with `calls 0` is one on which no tick had 10 yd or more left. `UpdateFightWalk` now
  names why each moving tick did not ask (`no_ask` on `fight_walk` and `Combat.encounter.walk`): `in_reach` (a chase
  or follow already within melee reach of its target - melee keeping pace with a moving victim, The Hoardmonger walking
  its hoard), `gap_short` (gap and spline both under 10 yd), `leg_short` (a point order, generator 8, whose spline end
  and whose steering target both lie under 10 yd: the melee stand, spacing and follow-stop orders re-issued every few
  yards round a moving victim), `spline_done`, `not_moving` (a moved tick with no moving flag: a knockback). A point walk
  of short legs toward a farther steering target (`BotSteer::GetWalkTarget`: the bot's spline ends at the current leg
  point or the target) now asks toward that target instead of the leg's end.
- Owed rows (decided metric): `UseWalkAbility` records, per walk, the most walk any call had left (to the victim's melee
  edge or the walk's end; toward the victim alone; the spline's walk left), before the casting gate and the one-second
  limit. A row ready at the walk's start is owed when that distance reached its minimum (gap or walk end for a gap
  closer, dash or leap, toward the victim for a charge, the spline's walk left for a speed row). `fight_walk` adds
  `owed [...]`, `max_yd`, `no_ask [...]` and `gen`; the event adds `owed`, `owed_n`, `max_yd`, `max_left_yd`, `no_ask`,
  `no_ask_gen`. `ready_unused` and `used` are computed as before, so round 1's baseline stays comparable.
- Rogue `Shadowstep:not_applicable` (and Warrior `Charge:not_applicable`): a melee bot's walk to a point within its
  victim's melee reach + 2 yd (why `move`, `melee`, `reach`: a chase that a layer goes on with as stand orders) is a walk
  to the victim, so the gap closers apply; not for the tank, an urgent walk, a hazard escape, a soak or a stack walk.
  A charge's landing (behind the victim for Shadowstep, its near side for a charge) inside the fight's no-go disk is
  refused (`landing_no_go`).
- `walk_table.py`: `owed, none used` column (share of the walks of builds that record `owed`), owed-row reasons in
  `--why`, `--no-call` (walks with a ready row and `calls 0`, by `no_ask`).

## Runs (slice i1799r3; fresh bots by suffix, the previous wave parked with `.bots logout` lines in a stage file)
| slice run | binary | stages |
|---|---|---|
| 2 | f45e5d3393 (round 2 final, for the world update comparison) | Nek'zali qa-qd (pulls 1-4: 224.9, 218.9, 213.9, 223.8 s, 0 deaths); Den q cut by the restart |
| 3 | 27873b5810 (round 3) | Nek'zali ra-rd (pulls 5-8), Den of Nalorakk r (parties A/B/C) |

## Results (slice run 3 against round 1's baseline; `round3-tables.md`)
Nek'zali pulls 5-8 against `3470-raid-finder-nekzali-4XywCMHbAdz9fcKr-15` (band 204.3-255.4 s): 226.5, 222.4, 219.4,
221.0 s, 0 deaths (`round3-nekzali-pull[5-8].txt`). Den of Nalorakk: every party killed The Hoardmonger, Sentinel of
Winter and Nalorakk (encounters 19, 20, 22), 0 deaths. The four raids went on to The Twin Fangs after the measured pulls
(encounters 12-15, two wipes); not part of this measure.

| class | Nek'zali owed, none used | ready, none used (base -> r3) | walk s per wave | Den owed, none used | ready, none used (base run 6 -> r3) | walk s per wave (run 6; runs 4+6) |
|---|---|---|---|---|---|---|
| DeathKnight | 0% | 50% -> 11% | -3% | 0% | 48% -> 0% | -26%; -22% |
| DemonHunter | 21% | 87% -> 53% | -6% | 8% | 52% -> 22% | -20%; -4% |
| Druid | 3% | 26% -> 4% | -7% | 9% | 82% -> 15% | -7%; +10% |
| Mage | 0% | 25% -> 8% | -28% | - | - | - |
| Monk | 16% | 89% -> 41% | -25% | 0% (Brewmaster, no row) | 0% -> 0% | +2%; +2% |
| Paladin | 0% (Protection, no row) | 0% -> 0% | +6% | 6% | 77% -> 12% | -12%; -11% |
| Priest | 0% | 7% -> 0% | -53% | 0% | 9% -> 12% | -27%; -20% |
| Rogue | 3% | 95% -> 13% | -39% | 0% | 95% -> 10% | -24%; -7% |
| Shaman | 16% | 82% -> 18% | -11% | 0% | 91% -> 0% | +5%; +7% |
| Warrior | 5% | 60% -> 13% | -12% | 8% | 44% -> 25% | -16%; +20% |
| all | 7% | 53% -> 15% | -14% | 4% | 55% -> 11% | -13%; -1% |

Runs 4+6 for Den of Nalorakk hold fewer walks than a full wave (run 4's party A never killed The Hoardmonger), so the
run 6 column is the comparable one, as in round 2. Classes with no ordinary row (Evoker, Hunter, Warlock, the
Protection Paladin and the Brewmaster) walk +1 to +50% (Evoker Nek'zali 14 -> 21 s on 6-8 walks).

Calls 0: every walk of 10 yd or more with a ready row and `calls 0` reads `in_reach`, `gap_short` or `leg_short` on all
of its ticks: no moment of the walk had 10 yd left. Named movements: a melee bot keeping pace with a moving victim
(`Wkafuryr ... why chase yd 53.1 ... calls 0 ... no_ask [in_reach:635,not_moving:2]`, The Hoardmonger walking its
hoard, the round 2 run 9 walks of 28-63 yd), and a follower walking behind a moving anchor whose follow stop is never
10 yd ahead (`Wkbdiscr ... why move yd 126.9 s 18.50 ... calls 0 ... no_ask [leg_short:1750,not_moving:1] gen 8`; it
used Power Word: Shield (Body and Soul) on the way). Neither owes a row.

Left (game limits, not gates): Demon Hunter Fel Rush `gcd` (Fel Rush is in global cooldown category 133; the Havoc
rotation's casts on the walk, Felblade among them, keep it running) and `landing_no_go`; Monk Roll `landing_no_go`,
`landing_los`, `landing_hazard` (the fixed 15 yd roll would end in Nek'zali's disk, behind a wall or in a ground
effect) and `casting` (Mistweaver channels); Shaman Ghost Wolf and Spirit Walk `sped_up` (Stampeding Roar or Spirit
Wolf already on the bot); Warrior Heroic Leap `landing_los` and Charge `range_far`; `off_floor_hover` at the perched
Keen-Eyed Striker. Rogue `Shadowstep:not_applicable` is gone on Nek'zali (9 walks in round 2 run 9, 0 now): 67 gap closer
casts in run 3 (Shadowstep, Charge, Wild Charge) on point walks beside the victim (`walk_ability Shadowstep (36554) kind target_charge why move walk_yd 25.0`).

Falls: one `Travel.steer.fall` per wave, Wkafury at the Keen-Eyed Striker perch (caller `chase_short`, drop 10.8 yd in
run 3, 12.9 yd in run 2) after the Fury rotation's own Heroic Leap (line 96) right after the table refused the jump
(`off_floor_hover`); no table cast.

World update (`round3-tables.md`, last section): over the 4-raid pull window the worldserver used 148% of a core against
170% on the round-2 binary, world diff mean 1.45 ms against 2.17 ms (max 11 against 28), PathGenerator searches 105.6K
against 124.8K per minute; the table itself ran 316K calls in 5 minutes at 2.3 us mean, 327 of them reading a path.
