# i1847b: The Twin Fangs (3421) Noxious Slick layout against retail

Slice i1847b, base `45e920f3a4` (bots tip). No code change: the retail evidence does not support a smaller slick, and it
shows why retail players are rarely caught where it forms. Raw windows: `RAW-WINDOWS.md`. Scripts: `scripts/` (run
`scripts/positions.py OUT.json` first; every other script takes that file).

## Question

i1847a after4: the slick catches 7-22 bots where it forms against retail's 1-3 (12-21 retail players stand in x 648-692,
y -20..20 at 167-168.3 s). Proposed: our 8 impacts per twin of 6 yd cover more ground than retail's.

## Sources and what each says

| source | read | says |
|---|---|---|
| DB2 1308556 Submerge | `wowdb2 spell 1308556` | effect 0 school damage, radius index 29 = 6.0 yd, dest 138; effect 1 create areatrigger 44108 at dest 87. Text: "showering the nearby area with venom that inflicts ... damage to players within 6 yards of each impact and forming a Noxious Slick" (one slick per impact). No count. |
| DB2 1309471 Noxious Slick | `wowdb2 spell 1309471` | duration -1, periodic 1 s, +30% damage taken, aura 260 misc 1634 (screen effect): the aura of the area, no own radius. |
| client areatrigger shape | `wowdb2 tables` | no AreaTriggerCreateProperties / shape table in the client data; no sniffed 44108 row in third-party-cores (`rg 44108` hits only unrelated ids). The area size has no client or sniff source. |
| guide speech (B 426-431 s) | speech.json | "When they both submerge, they cover that part of the platform in Noxious Slick"; third submerge: "the platform will be fully consumed in that noxious slick". |
| guide video frames B 423.5-440 s | archived frames | 423.5 s (BigWigs Vile Flood 5.8, = 162.7 s): no rings. 425.5-426 s (3.8-3.3, = 164.7-165.2 s): the first green-edged impact rings on the platform. 427-428.5 s (2.2-0.8, = 166.3-167.7 s): about a dozen rings in one camera view, overlapping, each about 10-12 yd across against the characters (the 6 yd of the tooltip). 429.5 s (Vile Flood casting): the venom lands in the rings, bubbling. 433-440 s: the corner coated bright green where the rings were, players on the bare platform between and beyond. |
| Warcraft Logs, 10 raid finder fights | `slick-dodge.txt` | players stand still 162.5-165.5 s (median 0.58 yd/s) and move 165.5-168.3 s (median 2.78 yd/s, 160 of 206 over 1 yd/s), while 12-21 stay in the zone: they step out of the rings inside the zone in the ~3 s between the rings showing and the venom landing. |
| Warcraft Logs | `slick-layout.txt`, `slick-fit.txt`, `slick-spread.txt`, `slick-time.txt`, `slick-map.txt` | inside points (slick ticks: the victim's position at the tick; applications with a position sample within 0.25 s): each twin's slick spans x 649-680, y -13..18 (Ithraz's side reaching y -10, Vexhul's y +10), patchy (clean samples between inside points). The best-sampled twins need 5-11 discs of 3-6 yd to hold their inside points (slick_cover.py over the same data; clean-sample timing noise leaves 11-26 points no clean-free disc holds at any radius, so it bounds the count from below, it does not fix the radius). |
| our layout on retail's positions | `slick-sim.txt` | 8 impacts x 6 yd per twin laid at random under retail's positions at the forming strike 90.6 players over the 10 fights; retail's own count is 19-21. The same factor of ~4.5 as the damage, but retail's positions at the forming are taken after the players dodged the rings, so they are not independent of the real layout: the simulation measures the dodge, not the size. |

## Finding

- The radius: 6 yd is the only size in the client data (the impact radius of the same spell, whose text says each impact
  forms the slick), and the video's rings and puddles are of that size. No source gives a smaller area.
- The count: about a dozen overlapping rings in one camera view of the corner (both twins' showers), and 5-11 discs to
  hold one twin's retail inside points: consistent with 8 per twin, not with 1-4.
- Why retail is caught 1-3 at the forming: the rings show ~3 s before the venom lands (164.7-165.2 s -> 168.4 s) and the
  players step out of them (the movement burst 165.5-168.3 s). Our bots get no such cue: `spell_twin_fangs_submerge`
  clears effect 0, `FormSlicks` lays 44108 at 168.3 s, and the bots' walk-out reacts only once inside areatrigger 44108
  (i1847a run 2), so every bot standing on an impact point is struck when it forms.
- Setting `SlickImpacts` / the 44108 radius to the ~1/4.5 coverage that would equal retail's catch (8 x 2.1 yd, 4 x 3 yd,
  1 x 6 yd per twin: `slick-sim.txt`) would contradict DB2's 6 yd, the video's rings and the per-twin spread: a weakening,
  not a correction. Not done.

## What would close the gap

The bots' response to the rings: the Submerge impact points known as a ground hazard from the rings' showing (~2.5 s after
the submerge, ~3 s before `SlickDelay`) so the bots step off them before 168.3 s, as the retail players do. A client-visible
ring at the impact points from that moment (the 1308556 cast at 162.5 s shows nothing a bot reads) is the script side.

## Run 2: the impact rings and the bots' walk-out (build `99a68f0551`)

Change: `boss_twin_fangs::ShowSlickRings` at `SlickRingDelay` 2.5 s after the submerge: each of `_slickPoints` gets
`BotHazard::NotePendingImpact` (Submerge's 6 yd, landing in 3300 ms with the slick) and a custom areatrigger 44108
(`2026_12_17_01_world_twin_fangs_slick_rings.sql`: no action, 6 yd, SpellForVisuals 1308556) for 3.3 s. No DB2 spell or
areatrigger for the rings exists: nothing triggers 1308556, its SpellXSpellVisual 188172 has no missile, Speed and
LaunchDelay are 0, the journal (JournalEncounter 2887) lists no marker spell, the Warcraft Logs enemy casts in 161-170 s
are only Eternal Venom, Sanguine Storm and the Vile Flood begincast, and the effect-179 spells creating areatriggers
44080-44140 belong to other encounters.

Set after5: `twin-fangs-lower-gear.stage` --suffix ja-je on a fresh stack, encounters 1-5 (`after5/`).

| | after4 (i1847a) | after5 | retail |
|---|---|---|---|
| bots struck at the forming (`after5/slick-entries*.txt`) | 10, 19, 22, 22, 7 | 6, 2, 8, 4, 1 | 1-3 |
| slick entries after the forming | 24, 64, 74, 49, 73 | 57, 77, 98, 59, 48 | - |
| slick ticks taken 160-200 s | 29, 37, 27, 22, 18 | 37, 27, 47, 29, 25 | - |
| Submerge+Slick per raid member, median (worst) | 28732 (37918) | 40298 (54205) | 6903 |
| deaths (all / Submerge) | 1 / 0 | 4 / 0 (Eternal Venom 1303196 x2, Deadly Venom 1297338 own, Eternal Venom) | - |

The bots step out of the rings (612 `avoid hazard what=ground spell_id=1308556` rows; Dalithjc enc 3 leaves at
165.1 s), so the catch at the forming falls to retail's range. They leave toward the corner's tip: the escape spot keeps
the victim (the twin at the tip, `limit_yd` 31) and the bots already stand nearer it than retail's players (x at 162 s:
bots median 674.8, 30 of 125 at x >= 680; retail median 661.8, 12 of 221). Retail's players move inward in the ring window
(165.5 -> 168.3 s: median dx -4.6 yd, 127 inward and 19 outward of 189; at x >= 675 21 -> 9). After the emergence the
bots must cross the slicked corner toward Vexhul's home and Ithraz's next corner (`still_boss_home` to (590, 57.8)): the
walk enters the slick, the hazard avoidance turns them back, and `FrontShapeDetour` waits out of the ground at the edge
(Dalithjc enc 3: 8 entries 171.9-174.7 s, then `no_spot` and a walk straight through, 175.7-178.2 s ticks). The ticks
come from those crossings, not from the forming.

Client still: the GM client at (645, 0) in pull 7 shows no distinct ring at the impact points (`client/*-rings-*.png`,
`*-slick*.png`): Submerge's visual 188172 on an areatrigger draws nothing a still shows; the rings need a ground-decal
visual (a DecalPropertiesId or another spell's ring) that is not identified.

abilities-lower-gear.txt: after4 against after5. Worse: Noxious Slick 2.62 -> 3.25 k/s, Eternal Venom 1303196 2.50 -> 7.75
(two deaths to it), Caustic Globule 1290338 11.28 -> 15.85, Caustic Deluge 1289994 0.34 -> 0.52.

## Run 3

### Rings are areatrigger 44108 in a forming state

- The client data holds no AreaTriggerCreateProperties, decal or SpellForVisuals row for 44108, and no ring or marker
  spell (round 1). The guide video shows the first rings at fight 164.7-165.2 s; Warcraft Logs' first 1309471 per fight
  lands at 168.35-169.03 s: 3.3-4 s apart, the venom's flight. Nothing in the data tells a separate ring object from the
  slick, so the rings are taken as the slick's own areatrigger before the venom lands.
- Script (`boss_the_venomous_abyss.cpp`): EVENT_SLICK_RINGS, SlickRingDelay = 2.5 s after the submerge
  (165.0 s) creates the eight 44108 per twin (`ShowSlickRings`) and announces each as a 6 yd impact landing in 3300 ms
  (`NotePendingImpact`); `at_venomous_abyss_ground` holds 44108 in its forming state for `FormingMs` = 3300 ms: a unit
  entering then loses the 1309471 the template action applied, and at the landing every unit inside gets 1309471.
  The custom ring areatrigger and its SQL (`2026_12_17_01_world_twin_fangs_slick_rings.sql`) are gone.
- Client: the 44108 decal (dark purple pools) shows from the forming at 165.0 s (archive `client/20261217-015226-forming-ring.png`)
  and is unchanged at the landing (`client/20261217-015229-landed.png`). No distinct ring visual exists in the data.

### Escape inward, cross once

- The twins carry UNIT_FLAG_NON_ATTACKABLE while submerged, so `GetVictimHold` holds no bot to the submerged twin at the
  corner tip; an announced impact with no victim hold ranks every spot farther than 2 yd from the group centre (members
  within 40 yd) after the spots that are not (`EscapeQuery::HasToward`, `ChooseEscapeSpot`).
- `UpdateCombatHazardAvoidance`: a bot on an encounter walk (`EncounterMoveTo`, its generator active, ordered < 3 s ago)
  standing only in lasting ground areatriggers, whose straight way on to the walk's end leaves them within 20 yd, goes on
  (`avoid hazard what=cross`) instead of escaping back.
- `FrontShapeDetour`: a waypoint round a front shape (Vile Flood) is never inside a ground hazard, and its cost adds 8x
  the yards its two walks cross inside one (`GroundYdOnWalk`).

### after6 (forming 44108, toward-group on every victimless escape, cross once)

`after6/submerge-window.txt`, `after6/slick-entries.txt`, `after6/encounter-N-ref.*`, `abilities-lower-gear.txt`.

| measure (5 pulls) | after4 | after5 | after6 |
|---|---|---|---|
| Submerge+Slick per raid member, median (worst) | 28732 | 40298 (54205) | 30381 (50749) |
| ratio to retail median 6903 | 4.16 | 5.84 | 4.40 |
| bots in a ring at its forming | - | - | 24, 5, 12, 14, 7 (no damage: the forming takes 1309471 back) |
| slick entries after the landing | - | 57, 77, 98, 59, 48 | 156, 10, 160, 188, 124 |
| Caustic Globule 1290338 (vs reference) | 11.28 | 15.85 | 36.11 |
| Eternal Venom 1303196 | 2.50 | 7.75 | 8.51 |
| deaths | 1 | 4 | 30 (27 in pull 2, a wipe after 20 untouched Caustic Globules at 90-103 s) |

- The entries after the landing follow a `hazard` steer leg (65-119 per pull): the escape out of a slick
  (`avoid ground Submerge ring`) and the Vile Flood detour (`encounter front_detour round`) alternate on a slick's rim, the
  detour's waypoint taking the bot back in (Vlaetheikkd, pull 4, 172.0-174.1 s: seven apply/remove pairs at (679,-3)).
- Toward-group on every victimless escape moved the Caustic Globule soak: untouched ruptures per pull 5,1,0,1,7 (after5)
  against 1,20,4,0,10 (after6). It now applies to an announced impact only.

### Eternal Venom 1303196 deaths

Each is the stack cap (11-12 stacks) bursting: the stacks come from Stir the Depths, Corrosive Spit, Caustic Globule
ruptures and contacts, Caustic Deluge and Venomous Emergence; none from Submerge or Noxious Slick (1309471 adds no
stack). after5: Zargomunja (pull 1, 201.9 s: Stir the Depths x2, Caustic Deluge, a globule contact), Brardulja (pull 1,
247.5 s: Caustic Globule ruptures), Telfloseljc (pull 3, 239.6 s). after6: Telfloselkd (pull 4, 240.6 s: Stir the Depths,
Venomous Emergence, Corrosive Spit x3), Varvothkb and Telfloselkb (pull 2, after the wipe's globule ruptures). They come from
the movement only as far as the globule soak moved (after6's toward-group escape); the slick walk-out adds none.

### after7 (build 77851f11ed: detour waypoints round ground hazards, toward-group on announced impacts only)

`after7/submerge-window.txt`, `after7/slick-entries.txt`, `after7/encounter-N-ref.*`, `abilities-lower-gear.txt`.

| measure (5 pulls) | after4 | after5 | after6 | after7 |
|---|---|---|---|---|
| Submerge+Slick per raid member, median (worst) | 28732 | 40298 (54205) | 30381 (50749) | 24514 (57668) |
| per pull | - | - | 29145, 16252, 47197, 30381, 50749 | 24514, 32105, 57668, 10410, 18612 |
| ratio to retail median 6903 (Done-when 0.75-1.33) | 4.16 | 5.84 | 4.40 | 3.55 |
| Submerge deaths | 0 | 0 | 1 | 0 |
| Noxious Slick 1309471 k/s | 2.62 | 3.25 | 3.14 | 2.26 |
| Caustic Globule 1290338 vs reference | 11.28 | 15.85 | 36.11 | 20.49 |
| Eternal Venom 1303196 vs reference | 2.50 | 7.75 | 8.51 | 8.33 |
| deaths (all 1303196 but one 1289201) | 1 | 4 | 30 | 6 |

- Still about 3.5x retail. Pull 3 (worst): the slick entries after the landing follow `avoid ground Submerge ring` (41),
  the Vile Flood detour `round` (19) and `avoid front_arc Vile Flood ring` (13); 48 `no_spot` and 48 `least_bad` in
  160-200 s. The escape out of one slick and the Vile Flood escape/detour still alternate on the rims.
- Not done: Submerge+Slick within 0.75-1.33 of retail; Caustic Globule 1290338 and Eternal Venom 1303196 are worse than after4.

## Run 4

### Caustic Globule 1290338: globules formed under the platform

`globules-before2-after7.txt` (`scripts/globules.py`, `scripts/globule_floor.py`): every untouched rupture (the raid-wide
1290338 and its Eternal Venom stack on all 25) is a globule formed at z 444.8, the venom's bed under the platform's rim:
before2 12/12, after4 4/4, after5 22/22, after6 33/41 (the other 8 in pull 2's wipe), after7 18/18. Most form in the first
deluge (13-18 s) or before the submerge: no round-2 or round-3 change moves them; the count varies with where the deluge
target stands. `CausticSplashPoint` tested the point's collision floor (`UpdateAllowedPositionZ`, the platform), but the
globule's spell 1289993 targets TARGET_DEST_DEST_GROUND, which puts the areatrigger at `GetMapHeight` (the bed below the
rim). The point must now have both on the platform. after8: 260 formed, 0 below the floor, 0 untouched.

### The submerged twins are attackable on retail

`retail-twin-damage-per-second.txt`, `retail-twin-damage-direct-tick.txt` (`scripts/submerged_damage.py`,
`scripts/direct_tick.py`, the 10 raid finder fights): player damage events on both twins never stop between the submerge
(162.5 s) and the emergence; direct hits fall from 83-244 a second (158-162 s) to 6-88 (166-168 s), ticks stay 22-66.
UNIT_FLAG_NON_ATTACKABLE goes; the twins stand UNIT_STAND_STATE_SUBMERGED, and `GetVictimHold` keeps no reach to a
submerged victim, so the ring escape still leans toward the group.

### The rim loop

`ChooseEscapeSpot` gets the Vile Flood arc and every slick together (least_bad lines: `shapes` 29). Every `no_spot` in
after7 pull 3 is `rejected_liquid` (the safe spots past the rim lie in the venom); `least_bad` then finds a spot with score 0
(outside every shape) 3 yd away. The remaining entries come from the encounter walk's Vile Flood detour (`round`, `wait`,
`wait_out_of_ground`) and the slick escape alternating, and from bots stunned in a ring by Eternal Venom 1303196 (Dalithlc,
after7 pull 3: 11 stacks from Stir the Depths at 163.5 s, held 165-171.5 s).

### after8 (build 800d9fd06f)

| measure (5 pulls) | after4 | after7 | after8 |
|---|---|---|---|
| Submerge+Slick per raid member, median (worst) | 28732 | 24514 (57668) | 21058 (40419) |
| per pull | - | 24514, 32105, 57668, 10410, 18612 | 10986, 21058, 30687, 40419, 7143 |
| ratio to retail median 6903 (Done-when 0.75-1.33) | 4.16 | 3.55 | 3.05 |
| Submerge deaths | 0 | 0 | 0 |
| Caustic Globule 1290338 vs reference | 11.28 | 20.49 | none (0 untouched) |
| Eternal Venom 1303196 vs reference | 2.50 (0.76-3.08) | 8.33 | 2.67 (1.04-6.72) |
| Eternal Venom 1290480 | 1.27 | 1.35 | 1.12 |
| Noxious Slick 1309471 k/s | 2.62 | 2.26 | 1.75 |
| deaths | 1 | 6 | 0 |

Remaining slick entries (pulls 3 and 4): the Vile Flood detour `round` 23/16, the slick escape `ring` 21/18,
`wait_out_of_ground` 11 (pull 4); `no_spot` 125/119 in 160-200 s.
