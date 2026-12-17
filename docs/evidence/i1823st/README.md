# Raid members behind the lead: ledges, drop links and the gather hold (raid finder wing 1)

Stage: `docs/reference/wcl/3470-raid-finder-nekzali.stage`, five fresh copies per wave (`stage-library suffix`, one
composed file per wave), each raid walking its guide from Nek'zali the Soulcoiler to The Twin Fangs.
`route_metrics.py <bots-events.sqlite> <suffixes>` reads each raid from the slice's event log: Nek'zali's `pull kill`
to the first `pull engaged` of Vexhul/Ithraz, the lead's `lead regroup` holds, members more than 60 yd from the lead for
more than 15 s (last known position, 1 s grid), and `navlink approach` rows ending `in_mouth` / `navlink cross` refused.

- `baseline-abcde-route.txt` (87d383cb4e, raids a-e; c was stopped by the first rebuild): b held its walk 28.5 s for
  Brebroularxb and Tharmaxb, 76 s at (379, 35, 530): the Writhing Behemoth's knockback (1299461) threw them from
  (350, 28, 517) onto a closed navmesh island (steer `floor_exit` refused, `closed_island`); the follow's stall teleport
  came at 162 s (`baseline-b-unstick-rows.txt`, hold_ms 32507), after its 30 s out-of-combat window.
- `walkcheck-soulcoil-drops.txt`: every Soulcoil Well outer-ledge drop link judged from its own near mouth as a jump
  (what TryNavLinkCross asked of a `drop` hop) is `knee_hit` (the knee ray hits the lip within 0.5 yd); as a deliberate
  drop it is `ok`. So every drop crossing was refused and the follow's approach walked on to the next mouth: the
  `refused reason follow` / `approach in_mouth` loop.
- `fix1-fghij-partial-route.txt` (3a1788090d: stranded stall, gather-hold recovery; stopped by the second rebuild
  before the twins): the knockback ledge members are teleported 7.5 s after their fight (`stalled`, `stranded` true).
- `fix2-klmno-route.txt`, `fix2-klmno-unstick-rows.txt` (6ee3c090bc, the final binary): five raids to the twins.

| raid | build | Nek'zali death to twins | longest regroup hold | > 60 yd for > 15 s | in_mouth / refused |
|---|---|---|---|---|---|
| a | 87d383cb4e | 469.8 s | 6.1 s | 0 | 0 / 0 |
| b | 87d383cb4e | 487.8 s | 28.5 s | 2 (76 s) | 0 / 0 |
| d | 87d383cb4e | 473.5 s | 1.2 s | 0 | 0 / 0 |
| e | 87d383cb4e | 460.0 s | 1.5 s | 0 | 0 / 0 |
| k | 6ee3c090bc | 483.2 s | 6.0 s | 0 | 0 / 0 |
| l | 6ee3c090bc | 482.4 s | 6.0 s | 0 | 0 / 0 |
| m | 6ee3c090bc | 478.4 s | 0.1 s | 0 | 0 / 0 |
| n | 6ee3c090bc | 471.2 s | 6.1 s | 0 | 0 / 0 |
| o | 6ee3c090bc | 467.3 s | 3.5 s | 0 | 0 / 0 |

No raid of the 15 left a member on the Soulcoil ledges after Nek'zali: no dungeon `navlink` row in any, so the drop
crossing itself is shown by the walkcheck reads, not by an organic crossing.

## Round 2: walkable ways off the Tail Whip landings; the teleport as the last resort

The Writhing Behemoth's Tail Whip (1299461) is SpellEffect 144 (knock back to dest) with misc value 75 and base points
300 (speed xy 7.5, speed z 30), radius 8 yd (SpellRadius 14) round the caster, every enemy: the `knockback started` rows
carry exactly those speeds with the Behemoth's position as the origin, so the bots are thrown as retail players standing
in the same place would be. The melee behind it land on the altar's east slopes (off the navmesh), on a closed ledge
island (x 364-377, y 36-52, z 527-533), on a floor island east of the altar (x 367-380, y 24-32, z 517), and four of 39 in
the Deadly Venom pool (liquid 1256, level 501.5) under the altar's edge.

- `navlinks-blood-altar-report.txt` (dev-tools/nav-links on the migration) and `walkcheck-blood-altar-links.txt`
  (`.bots walkcheck ... drop` from the landing spots): the links of
  `sql/updates/characters/master/2026_12_16_08_characters_bot_nav_link_venomous_abyss_blood_altar_knockback.sql`.
  Their far mouths reach the raid's floor (nav-links NORMAL from (358.4, 6.7, 516.4)). `flood.py`: the navmesh island
  flood used to find the islands (the pool's islands at z 501-507 are closed; the nearest floor is 13.9 yd above them).
- `r2a-qrstu-route.txt` (059ba7fec4, first link set, stopped before the twins): the links were crossed (`altar nav-link
  crossings`), but the 10 s cut teleport took members at landings no link covered.
- `r2b-vwxyz-route.txt` (666306acef, the final binary): the check's five raids.

Result of the check (`r2b-vwxyz-route.txt`, raids v-z 150-240 s past Nek'zali, stopped there at the run's time budget):
the altar links were crossed in v, w, x, y (`altar nav-link crossings`: links 255, 256, 259, 260, 262 from the slopes and
the island) and v had no teleport. Four `cut` teleports remain at the altar, one per raid in w, x, y, z: two from the
Deadly Venom pool (346, 33, 502) and (350, 46, 503), which has no way up, and two from new landing spots on the west
side (342, 47, 523) and (341, 43, 518), which no link covers. Each of those members held the walk 11-15 s until the
15 s teleport. In w, Brebroularxw stood at (362.5, 40.1, 535.7), 2.6 yd from the (361.1, 41.0, 533.7) mouth (radius
2.5), for about 75 s while the lead held: no stall or cut teleport fired. It left later in combat by the steer
`floor_exit` and link 262 (`r2b-brebroularxw-ledge-rows.txt`).

## Round 3: Tail Whip placement, west rock links, the stuck approach, the walk hold

Tail Whip (spell 1299461) is a full circle, not a rear arc: no `SpellTargetRestrictions` row (no cone angle),
SpellEffect 144 (knock back to dest) with ImplicitTarget 18 (`TARGET_DEST_CASTER`) and 16 (enemies in the area), radius
index 14 = 8 yd. The Writhing Behemoth (261488, SmartAI) casts it from `smart_scripts` event 0. Every unit within 8 yd is
thrown away from the Behemoth by 23.3 yd (speed xy 7.5, speed z 30, a ballistic flight). The fix is the generic one for a
radial knockback: `BotAI::PickMeleeDpsAngle` reads the victim's SmartAI and creature spells for a knock-back around the
caster, and picks the melee spot whose throw lands on the victim's floor (within 4 yd of its z, out of a harmful liquid)
and walks back to the spot (`knock_landing` rows, `knock_yd`, `knock_refused`, `knock_kept`; `r3-rf-knock-spot-rows.txt`).
In all five raids the melee took the 90-degree side, three spots behind it refused for their landing.

- West landings: links 279 (rock island (339, 40.5, 518.5) to the floor (336, 30, 520.5)) and 280 (rock slope
  (341.5, 44.6, 522.8) to link 279's mouth), walkcheck `drop` ok from (341, 43, 518), (340, 44, 519.2), (342, 42, 518.5)
  and (342, 47, 523); `navlinks-blood-altar-report-r3.txt`. The (361.1, 41.0, 533.7) link's radius is 3.
- Brebroularxw (round 2, 92 s at (362.5, 40.1, 535.7)): the chain approach to link 255 (120 s hold) returned true every
  tick while the steer refused every leg (`walk_reject below_ground`, `floor_exit refused`), and the follow layer reset
  its cut hold on each true return. A held approach to a walk, drop or jump link that does not gain 1 yd on its mouth
  within 6 s is released (`approach released why=no_progress`) with the link on a 120 s cooldown.
- `GatherHold`: the walk hold leaves out of its question a member out of combat, beyond the gather radius, holding no
  approach, whose own path to the lead does not reach it (`lead regroup state=walk_past`).

`r3-rfghij-route.txt` (52c78e1af7, five fresh raids rf-rj staged together from the Nek'zali reference, all to The Twin
Fangs' engage): route times 476.4, 481.5, 486.7, 486.2, 480.2 s (median 481.5, worst 486.7; round 1 467.3-483.2, baseline
460.0-487.8). 45 Tail Whip knockbacks, all 45 landing on the floor; 0 teleports in any raid from its first row on; longest
regroup hold 4.6 s; no member more than 60 yd back for more than 15 s; no approach in_mouth loop, no refused crossing; no
`no_progress` release was needed. One `walk_past` (rj, Saeleitourj on the ledge at (149, -17, 532) after Nek'zali), which
walked back on its own.
