# i1847e: The Twin Fangs (3421) Vile Flood against retail

Slice i1847e from bots c7d9681f0c. Raw windows: `RAW-WINDOWS.md`. Scripts: `scripts/` (`db2raw.py` reads a DB2 table
wowdb2 has no layout for; `retail_flood.py`, `retail_flood_fit.py` fit the retail beam; `flood_window.py` measures ours).

## Retail (sources)

- Cast chain: every emergence casts 1294293 (begincast with no target 168.5 s, cast on Surge and the aura on Vexhul and Surge
  4 s later, removed 14 s after that): `retail-wcl-c8N64-vile-flood.txt` (all event types of 1293749, 1294293, 1294599,
  1294605) and `docs/evidence/i1712/wcl-submerge/results.json` (every enemy cast of 30 fights: 1294293 at every emergence,
  1293749 and 1294599 never). BigWigs (`TwinFangs.lua`: `CastBar(1294293, 18)`, "4s cast + 14s channel as one bar") and DBM
  (`TheTwinFangs.lua`: `NewSpecialWarningDodgeCount(1294293)`) announce 1294293 only, with no direction.
- Visuals (`scripts/db2raw.py` over SpellVisualEvent/SpellVisualKitEffect/SpellVisualKitModelAttach): 1294293's one visual
  181915 plays kit 265933 (model attaches 619989 and 627459 of effect 44777, positioner 347, scales 2.5 and 2.0) from the
  precast start to the precast end (the 4 s cast: the globule ring), kit 265931 (model attach 619988, effect 56000) from the
  channel start to its end, and kit 264779 (one anim effect) from the precast start. 1294599's visual 181992 has one kit
  (264937: one anim effect, AnimKit 36892) and no model attach; 1293749 has no visual. Both directions use the same
  1294293 visual: no direction-specific visual exists in the client data.
- Beam (`retail-flood-fit.txt`, `retail-flood-ticks.txt`: the 1294605 ticks of the 10 raid finder fights in i1847b's
  positions.json, bearing from Vexhul's own position (611.5, -0.3) on its events in the window): direction 7
  counter-clockwise, 3 clockwise; 13.0-14.3 degrees a second (median 13.6, one fight of 1 s excluded) = 190 degrees over
  the 14 s; start bearing = Vexhul's facing at the begincast (+90 degrees in Warcraft Logs' frame, within 0-12 degrees);
  victims within 5.7 yd of the line (90 %) at every distance (a box, not a cone), 22.3-73.5 yd out.
- Damage: per raid member 20558-287399 (median 132651), players hit per sweep 2-17 (median 9.5).

## Mechanic

| | retail | ours before (bots c7d9681f0c) | ours after |
|---|---|---|---|
| cast | 1294293 at Surge, 4 s, aura 14 s | 1294293 at Surge, fails at the end of the 4 s cast (no line of sight to Surge in the venom hole): no aura, no areatrigger, no damage | lands (`disables` 0/1294293/64): aura and areatrigger 42841 at 172.5 s in 5 of 5 pulls |
| 1293749 / 1294599 | never cast (30 fights) | never cast | never cast |
| telegraph | 1294293's precast kit (globule ring) | the same precast kit (the cast starts), then the cast fails | the same, and the channel kit plays |
| Vexhul's point | (611.5, -0.3) | (605.0, 2.0) | (611.5, -0.3) |
| start bearing | Vexhul's facing at the begincast | toward the tank at the channel start | toward the tank at the begincast |
| rotation | 190 degrees in 14 s, random way | 180 degrees, random way | 190 degrees, random way |
| beam | box 12 yd wide, 73.5+ yd long | cone 60 degrees, 52 yd (areatrigger polygon, never laid) | box 12 x 75 yd (polygon 42841) |
| bots' hazard | - | cone 60 degrees + the turn left | cone 30.4 degrees (the box's width at 22 yd) + the turn left, same direction |

## Measures (twin-fangs-lower-gear.stage, 5 concurrent pulls per set, new bots per set)

before = encounters 1-5 (--suffix ba-be, build c7d9681f0c), after = 21-25 (fa-fd, ff; build da5b460837). Encounters 6-10
(cast still failing, stopped by a restart), 11-15 and 16-20 (cast still failing: the line of sight probe) are not measures.

| measure | before | after | retail |
|---|---|---|---|
| Vile Flood per raid member, per pull | 0, 0, 0, 0, 0 | 0, 51529, 0, 89028, 0 | 20558-287399 |
| median (worst) | 0 (0) | 0 (89028) | 132651 |
| players hit per sweep (1294605 victims) | 0, 0, 0, 0, 0 (script's box count 3, 15, 4, 12, 4) | 0, 6, 0, 8, 1 (script's count equal) | 2-17, median 9.5 |
| deaths | 2 (Eternal Venom 1303196 at 240.7 s and 281.0 s) | 0 | - |
| kill median | 301.8 s | 301.9 s | - |

`before/flood-window.txt`, `after/flood-window.txt`; per pull `<set>/encounter-N-ref.txt|json`; every ability against
the reference: `abilities.txt`. Acceptance rows: `vile-flood.check` -> `vile-flood-check.txt` (8 passed).

Other abilities (median ratio to the reference): Sanguine Storm 4.12 -> 2.41, Noxious Slick 1.63 -> 0.79 (k/s), Eternal Venom
1303196 3.09 -> 3.02; Concentrated Spittle 0.14 -> 1.43: Vexhul's lance at a tank out of melee range, 1-10 casts a pull at
57-71 s, 187-196 s and 244-259 s in both sets (before pull 2: 5 casts; after pulls 24-25 at 57-71 s, before any Vile Flood
code runs), so the spread is the tanks' stand, not the flood. Corrosive Spit 0.81 -> 1.03 (before range 0.68-1.81), Clotted
Bolt 0.09 -> 0.18, Congealed Gore 0.33 -> 0.41, Stone Breaker 1289153 0.36 in one after pull; every other ability within 0.1.

The bots are hit less than retail players: they leave the announced sweep (beam + the whole remaining turn, from the
begincast) before the torrent reaches them; retail players stand in the sweep and step behind the beam as it comes.
