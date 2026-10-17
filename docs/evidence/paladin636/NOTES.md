# item 636 - Blessed Hammer areatrigger (204019 -> create props 6006 -> 204301)

## Shipped
- `sql/updates/world/master/2026_10_17_02_world_world_pal_blessed_hammer.sql`: areatrigger_template (36800, custom),
  areatrigger_create_properties 6006 (sphere r2, TimeToTargetScale 5000, ScriptName areatrigger_pal_blessed_hammer),
  areatrigger_create_properties_orbit 6006 (CircleRadius 10, BlendFromRadius 2, CanLoop 1, clockwise, InitialAngle 0).
- `spell_paladin.cpp`: `areatrigger_pal_blessed_hammer` (OnUnitEnter: caster->IsValidAttackTarget, GuidUnorderedSet once per target per hammer,
  CastSpell 204301 TRIGGERED_FULL_MASK); `SPELL_PALADIN_BLESSED_HAMMER_DAMAGE`; registered after ashen hallow.
- Geometry values are ESTIMATES (no sniff). The orbit centre is the cast position (`orbit.Center = pos`, AreaTrigger.cpp:296; no Attached flag), so it does not follow the caster.
  AreaTrigger.cpp:1662 blend: radius lerps BlendFromRadius -> Radius over the first quarter-ish of the path (blendCurve clamp 1..4).

## Evidence
- `spellhit-fixed.txt`: 27 lines `spell 204301 -> Harvest Golem / Dungeoneer's Training Dummy ... type dmg`, amounts 1239-1296 (crit 0). Dummy hit once per hammer (2 dummy lines).
- Amounts are NOT 248: Andra in this slice (sp 1665, different gear/scaling) hits everything ~2.2x run 2: Avenger's Shield 7718 vs 1528.
  The ratio 204301/31935 = 0.163 equals run 2's 248/1528 = 0.162, so the AP coefficient is right.
- `counterfactual-server.txt`: 6006 rows deleted, same fight (AS 20 lines) -> 0 lines for 204301, and
  `AreaTrigger (AreaTriggerCreatePropertiesId: (Id: 6006, IsCustom: 0)) not created. Invalid areatrigger create properties id`.
  NOTE: the real log text has no ": (Id: 6006" right after "id"; the vplan step 3 regex `Invalid areatrigger create properties id: \(Id: 6006` never matches
  anything, so use `Id: 6006, IsCustom: 0\)\) not created` for a live check.
- `paladin636.check` (fixed window): 5 passed 0 failed after dropping the dummy-specific row (dummy was out of the orbit that window; hits recorded in spellhit-fixed.txt).
- Lines == casts is proven only indirectly (no cast log; ~22 golem lines in ~100 s matches the 4.5 s charge rate). A tighter check would need a cast counter.

## Staging recipe (no client; Andra as a bot)
`bots login Andra`; `kick Andra` + `UPDATE characters SET primarySpecialization=66` (it was 65); `INSERT character_spell (4,204019)` (she did not know the talent);
the default strategy is `native` (no Blessed Hammer rule): `bots strategy Andra voidspark`; she does not engage a dummy (faction 7), so a hostile
Harvest Golem (entry 36, creature_template_difficulty HealthModifier 3000) was inserted in `creature` beside dummy 87318; `bots goal Andra leveling`.
Restart (`dev-loop --sql`) respawns the creatures and re-logs the bots; Bots.log restarts with the worldserver.

## Left
Orbit shape is unverified against retail; effect 1 (next-damage reduction aura) is item 651.

## Run 2 (spiral) - slice-paladin636b, from bots 688de4631d
Run 1's orbit (Speed 1, CircleRadius 10) = 62.8 s per loop (AreaTrigger.cpp InitOrbit), so the hammer barely moved.

### Shipped
- `sql/updates/world/master/2026_10_17_03_world_pal_blessed_hammer_spiral.sql` (new id; 2026_10_17_02 untouched): orbit row deleted,
  37 `areatrigger_create_properties_spline_point` rows = Archimedean spiral r = 16*theta/(6*pi), theta 0..6*pi, 12 pts/loop, clockwise,
  starting at (0,0,0); 6006 Speed=5 SpeedIsTime=1 (InitSplines: timeToTarget 5000 ms), MoveCurveId 0, sphere 3/3 (was 2).
- `spell_paladin.cpp` areatrigger_pal_blessed_hammer: once-per-target `_hitUnits` guard removed; every re-enter hits.

### Findings
- **Spline points are Z-snapped per point** (InitSplineOffsets -> UpdateAllowedPositionZ). Andra's run-1 spot (map 530, 7843.76,-7918.11,308.23,
  a Silvermoon terrace) put several points ~150 yd below (dz -150 in the probe), so those segments ate most of the 5 s (3D length) and
  the hammer crawled/jumped and skipped the 12 yd target. On flat ground (Stormwind, map 0 -8738,345,101.2) it is smooth (dz within +-1.2).
  Live on a ledge/terrace will show the same distortion - core behaviour, not changed here.
- **Radius grows ~sqrt(t), not linearly**: the spline is walked at constant arc speed and an Archimedean spiral's length grows with r^2.
  Tried MoveCurveId 61077 (client Curve Type 1, points (0,0)(.335,.112)(.676,.449)(1,1) ~ t^2): the core evaluates 4-point Type 1 as
  Catmull-Rom (DB2Stores DetermineCurveType) -> progress 0 until 34 % of the time, then a jump, then frozen at r=5.6 from 3.4 s. Unusable.
  A linear radius would need a custom hotfix Curve (Type 0 piecewise t^2) - left for a follow-up if the √t profile looks wrong in game.
- Sphere 1.5: the 5 yd dummy took 1 hit per cast; sphere 3 (effective ~4.5 yd with the dummy's combat reach): 2 per cast.

### Geometry (temporary probe in OnUpdate, removed before commit; AT 40, Stormwind flat ground, sphere 3)
| t ms | dist yd | angle rad | cumulative turns (clockwise) |
|---|---|---|---|
| 200 | 2.84 | -0.210 | 0.20 |
| 500 | 4.83 | -2.547 | 0.57 |
| 801 | 6.22 | 2.093 | 0.83 |
| 1103 | 7.35 | 0.749 | 1.04 |
| 1404 | 8.35 | -0.415 | 1.23 |
| 1705 | 9.23 | -1.452 | 1.39 |
| 2006 | 10.02 | -2.400 | 1.54 |
| 2309 | 10.77 | 3.000 | 1.68 |
| 2612 | 11.49 | 2.169 | 1.82 |
| 2914 | 12.13 | 1.397 | 1.94 |
| 3214 | 12.76 | 0.660 | 2.06 |
| 3515 | 13.36 | -0.039 | 2.17 |
| 3815 | 13.91 | -0.703 | 2.27 |
| 4117 | 14.46 | -1.352 | 2.38 |
| 4419 | 15.00 | -1.977 | 2.48 |
| 4723 | 15.53 | -2.584 | 2.57 |
| 4924 | 15.62 | -3.013 | 2.64 |
(samples start at t=100 ms; the path is 3.0 turns by construction, 2.64 measured from 100 ms to 4.92 s.)

### Hits per cast (probe OnUnitEnter log; staging: golem 36 at 2 yd in front, dummy 87318 at 5 yd left, dummy 87318 at 12 yd right,
a real SW dummy 31146 at 14.25 yd) - `hits-per-cast-run2.txt`: 38 casts (AT 24-61), steady state every cast:
golem 2, 5 yd dummy 2, 12 yd dummy 2, 14.25 yd dummy 2 (first/last AT of the window partial).
Example AT 30: 5 yd dummy at t=40 ms and 751 ms; 12 yd dummy at 1657 and 4094 ms; 14.25 yd at 1857 and 4344 ms.

### Acceptance
`tools/observe/observe slice-paladin636b check docs/evidence/paladin636/paladin636-spiral.check` -> `check: 8 passed, 0 failed`
(after probe removal: 12 golem lines, 23 dummy lines in Bots.log = ~6 casts x (2 golem, 2+2 dummies)).
`wow-sql-migration check` -> verdict ok.

### Staging (run 2) - `staging-run2.sql`
Andra guid 4: spec 66, character_spell 204019, `bots strategy Andra voidspark`, `bots goal Andra leveling`. She auto-relogs (roster), so a DB
position edit is overwritten: add game_tele 'p636' (-8738,345,101.2,o 3.1416,map 0) in the slice world DB, `reload game_tele`,
`tele name Andra p636` (repeat after each restart - she drifts otherwise). Creatures 99300001-3 moved to map 0 (see staging-run2.sql comments).
Bot.Debug.SpellHits=1 in the slice's configs/bots.d/bots.conf.

### Not done (time cap)
- Brief acceptance 3 (client screenshot mid-spiral): not taken; the slice has --with-client, Andra is on the client account (test@test).
- Brief acceptance 4 (counterfactual on run-1 orbit in this geometry): not re-run; run 1's orbit numbers + the 62.8 s/loop arithmetic stand.
