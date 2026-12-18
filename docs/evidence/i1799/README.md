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
