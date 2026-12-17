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
