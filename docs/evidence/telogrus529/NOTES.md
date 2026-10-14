# Item 529 run 1 - Telogrus Rift (slice telogrus529, branch slice/telogrus529)

## Built
- C++ `Spell::EffectTeleportToLfgDungeon` (SpellEffects.cpp, handler 227, declared in Spell.h): generic; MiscValueB = LFGDungeons id,
  destination = `lfg_dungeon_template` row, fresh instance for the caster (`TeleportTo({.Location, .LfgDungeonsId})`), no queue.
  Log: `Spell::EffectTeleportToLfgDungeon: Furybot -> LFGDungeons 1616 (map 1622, difficulty 12)`.
  NOTE: MapDifficulty 3885 exists for (1622, 12), so LFGMgr loads dungeon 1616.
- `src/server/scripts/Custom/Scenarios/TelogrusRift.cpp` (registered in Custom/custom_script_loader.cpp):
  `instance_telogrus_rift` (map 1622), `npc_telogrus_umbric` (gossip select -> step 0), `npc_telogrus_alleria`,
  `go_telogrus_void_rift` (GO 415210 -> step 2 + NearTeleport to the next area), and GM test hooks
  `.telogrus enter|speak|use <player>` (console OK; slices have no client).
  Umbric/Alleria are TempSummoned in OnPlayerEnter with Z from the terrain grid (no creature rows). Escort: Umbric leads, a leg starts when a player is within 22 yd.
- Migration `sql/updates/world/master/2026_10_14_05_world_telogrus_rift_scenario.sql` (idempotent): FIX 1 (conditions 26/10150 ElseGroup 1: quest 48962 mask 10),
  scenarios (1622,12,1410,1410), lfg_dungeon_template 1616 (1372.864, 2925, **56** (z guessed from nearby ground 55-57), o 4.712), instance_template 1622,
  Umbric npcflag 1 + gossip menu 90529 (text 32740, option 136659 'What is this place?') + ScriptNames, creature_text for 126646 / 126602 / 130919,
  smart_scripts 130919 id 4 (event 19 accepted quest 48962 -> Talk 0 = BroadcastText 142599 SoundKit 94968).

## Proof (Server.log, Logger.scripts.telogrus / Logger.spells set to 3 in the SLICE configs/worldserver.conf only)
```
Spell::EffectTeleportToLfgDungeon: spell 250798 unitTarget Furybot dungeon 1616
Spell::EffectTeleportToLfgDungeon: Furybot -> LFGDungeons 1616 (map 1622, difficulty 12)
instance_telogrus_rift: player Furybot entered map 1622 instance 1 difficulty 12 scenario yes
instance_telogrus_rift: summoned 126646 at 1372.864 2889.952 57.469048
instance_telogrus_rift: summoned 126602 at 1368 2914 54.87645
instance_telogrus_rift: scenario step 0 (id 3519) completed
instance_telogrus_rift: escort reached path point 0 / 1 / 2
instance_telogrus_rift: scenario step 1 (id 3675) completed
instance_telogrus_rift: escort reached path point 3
instance_telogrus_rift: void portal 1 spawned (alleria 126602)
instance_telogrus_rift: scenario step 2 (id 3490) completed
```
Driven with the bot Furybot via `.telogrus enter/speak/use` + `.bots teleport` (bot AI wanders, so legs were nudged by teleports). NOT verified: client tracker/screenshot,
real gossip click, real GO click, the rift phase visibility (only the condition row was written), the SMSG_SCENARIO_STATE packet (no client).

## Environment gotcha
The slice mounts the LIVE local_sql_fixes/characters, which contained `2026_10_14_04_characters_bot_travel_edges.sql` needing tables from slice/planner521
(`2026_10_14_03_characters_bot_travel_planner.sql`). I copied that file into this tree's sql/updates/characters/master but EXCLUDED it from git
(.git info/exclude) - never commit it. Commit with explicit paths.

## Derived ids / coordinates
Map 1622, UiMap 972 (UiMapAssignment 44888). World (x,y) from Zygor via tools/guide-compiler uimap_world; z = terrain grid height.
- Umbric talk 47.83,73.88 -> (1372.864, 2889.952) z 57.47 ; path p1 (1373.012,2850.792) p2 (1349.872,2843.672) p3 (1331.627,2856.577) [step 1 ends at p3]; p4 (1357.585,2838.332)
- void portal 1 (48.97,72.91) -> (1387.252, 2864.587); next area 'Follow the path' (41.30,60.12) -> (1576.970,3035.245)
- repel area (39.30,54.49) -> (1660.482,3079.745); void portal 2 (37.32,49.26) -> (1738.060,3123.800); rift close + Nhr'ghesh (28.92,40.34) -> (1870.373,3310.700)
- void portal 3 (28.89,38.30) -> (1900.633,3311.367); voidforges (29.00,27.81) (2056.235,3308.920), (28.49,21.70) (2146.867,3320.267), (26.21,24.46) (2105.927,3370.997)
- Durzaan (27.90,24.09) -> (2111.415,3333.395); exit rift to Stormwind (27.95,24.50) -> (2105.333,3332.282)
- Criteria (type 92 = game event asset): step0 crit 37328 asset 60172; step1 37282 asset 59980; step2 38503 asset 60584. Steps are completed with SetStepState+CompleteStep (Delve pattern), criteria not fed.
- Creatures: Umbric 126646 (display 79013), Alleria stand-in 126602 (display 78869; alternatives 126302/126321/127619 untested), Durzaan 126470 (130151), Nhr'ghesh 126589, Dark Manifestation 126559.
  GO templates: 415210 'Void Rift' (type 10, used for portals; 415220/415222/415223 same name; 248414 type 5), 279607 'Rift to Stormwind' (type 22, spell 258310).
- BroadcastText (hotfixes.broadcast_text; Text male, Text1 female): 143639 Alleria spire (snd 94967), 143640 up ahead (94936), 143641 I am Alleria (94937), 143642-3 Umbric (94645/6),
  143644 Alleria (94938), 143645-6 Umbric (94647/8), 143647 Alleria careful (94939), 143648/143649 power/get back, 141052 Durzaan arrival (94328), 141055 Umbric transform (94649),
  Durzaan combat 142672 142674 142659 142660 142666 142667 142668 142670, 141057 141059 141062 142691 142696; post fight Umbric 141066 143610 143612 143614 143615; 142599 accept line.

## Next (run 2)
1. REPLACE hand-timed creature_text scene with TrinityCore Conversations built from ConversationLine chains (coordinator finding): meeting 15183->15184->15185->15186->15187->15188->15432->15189 ('Look out!' yell),
   single 15152 ('up ahead'), 15129 (spire), Durzaan chain 14247.. (walk NextConversationLineID). Needs conversation_template + conversation_actors + conversation_line_template rows (see zone_ghostlands.cpp 6467/6469/6470).
   Stage 2 completes when the 'Look out!' line ends; cube explodes (void wave) then Durzaan 14247 chain. Cube object not located yet (find GO/creature by name 'cube').
2. Umbric stands in front of an animated round rift (spawn a visual) at arrival; Alleria walks to him (done: moves to 1366,2896, no visual).
3. Check whether menus 13105/13713/14510 are Umbric's retail menu before keeping new menu 90529.
4. Steps 3-9: Repel the void (area 1577,3035 -> 1660,3079, kill waves, avoid dark orbs), portal 2, close rift (kill Dark Manifestation 126559) + Nhr'ghesh 126589, portal 3, three voidforges (GO), Durzaan 126470 + exit rift GO 279607.
   Portal NPC escort teleports (Umbric/Alleria NearTeleport +3/-2 yards) already in UsePortal1; generalise.
5. Phase 10150 visibility, quest accept hook 142599, and scenario-state tracker need a real client run (--with-client): screenshot of tracker 'Stage 1 / Telogrus Rift / Speak with Umbric.'.
6. Scenario completion: leaving (entry point set by SetBattlegroundEntryPoint in the effect) + quest 48962 objective type 14 (criteria tree 61129) must be fed on scenario complete.
7. Remove the INFO diagnostic line at the top of EffectTeleportToLfgDungeon if noisy.
8. Alleria 'ForceComplete' path used `Complete(step)` which refuses when current step != expected.
