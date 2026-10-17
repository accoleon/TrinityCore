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
