# Item 613 - Dracthyr start: non-Evoker portal + Evoker scene gate (run 1, 2026-10-18)

Run-1 context for 519: `docs/evidence/dracthyr519/NOTES.md`.

## Done
1. **Portal destination** - `sql/updates/world/master/2026_10_18_02_world_dracthyr_portal_dest.sql`:
   `spell_target_position` 461393 -> map 0 (-8196.3,745.3,78.4,o 4.4611), 464441 -> map 1 (1557.15,-4216.37,54.1,o 3.4479).
2. **Opposite-faction portal** - `BotQuestMgr.cpp` `IsOppositeFactionPortal` (a type-22 GO whose TELEPORT
   destination zone has an AreaTable FactionGroupMask excluding the bot's team is skipped) used by
   `FindObjectiveGameObject` and the new `FindObjectiveGameObject2d`. The run used entry 462394 for the Alliance bot:
   `step 3 (use) used gameobject 'Portal to Stormwind' (entry 462394) at the step point for quest 84424`.
3. **The real non-Evoker blocker was z, not ordering**: the guide point (5811.8,-3032.6) has no z; the top-down
   height probe in `BotGuideMgr::ResolveCoordinate` lands on the War Creche roof, so the bot stood at
   (5811.8,-3032.6,**425.0**) while the portals are at z 210.4 - out of the 15 yd GO search, the use step never fired
   and the guide's map-0 turn-in step then abandoned the route (`cannot travel to map 0 ...`). Fix in
   `UseStepPointGameObject`: the walk target takes the z of the scripted GO found horizontally at the point
   (`FindObjectiveGameObject2d`), and that search also serves as the fallback pick.
4. **Evoker scene: broken link found** - log line per link (bot sessions only):
   `first login: create spell 369728 cast result 0 (in world true)` but no `dracthyr login: room spell` line:
   369728 effect 0 is TELEPORT_UNITS with ImplicitTarget2 106 TARGET_DEST_NEARBY_DB and there was **no
   `spell_target_position` row**, so `Spell::SelectImplicitDestTargets` finishes NO_VALID_TARGETS (Spell.cpp ~1588)
   before `spell_dracthyr_login::HandleTeleport` - no room spell, no scene, for real players too.
   `2026_10_18_03_world_dracthyr_login_dest.sql` adds the four LoginRoomData rooms (369728 eff 0, OrderIndex 0-3)
   and one row for 369744 (TARGET_DEST_DB). After it:
   `dracthyr login: room spell 394281 cast result 0` -> `PLAY_SCENE aura of spell 394281 applies scene 3064` ->
   `SceneMgr: bot 'Scfcbdnpodwy' completes scene instance 1 server-side (no client)`.

## Left
- **Quest 64864 is still not given after the scene**, so the Evoker still waits the 60 s fast-forward (PASS after
  62-63 s, not via `the zone intro gave quest 64864`). Chain per zone_the_forbidden_reach.cpp:32-34: scene complete
  casts STASIS_1 369735 -> triggers 366620 -> ... STASIS_3 366636 "removes 365560, sends first quest (64864)".
  Next: one log line per stasis link (aura apply/periodic/expire of 369735/366620/...), probably a missing
  spell_target_position/script binding or an aura expire that needs time - check which spell never lands.
- The other PLAY_SCENE auras (370345 scene 2889, 367168 2867, 365601 2854) have no scene_template row - ignored.
- The diagnostic log lines (CharacterHandler first-login cast, HandlePlayScene, SceneMgr no-template/no-package,
  forbidden reach room spell) are bot-session-only INFO; keep or trim at review.
- Slice conf only (not in tree): `Bot.AutoLogin.Min/Max = 0` (startcheck bot was logged out at Max 2).

## Acceptance (this run)
- 52/1: `PASS 52/1 bot Scfcbmcbvis after 24s: map 0 (-8138.1, 729.6, 78.6) online`
- 70/8: `PASS 70/8 bot Schaikmhnte after 24s: map 1 (1577.1, -4211.1, 54.2) online`
- 52/13: `PASS 52/13 bot Scfcbdnpodwy after 63s` ; 70/13: `PASS 70/13 bot Schabdufskwr after 62s` (still the 60 s wait)
- xp: `Scfcbmcbvis 10 510`, `Schaikmhnte 10 340` (run-1 style FAILs Scfcbtuqqvo/Scfcblgmlcu/Scfcblvoato 10 0 were pre-fix)
- spell_target_position 461393 map 0, 464441 map 1; ASSERT count 0; `wow-sql-migration check` verdict ok.

- Re-homed at integrate (2026-10-18): portal_dest -> `2026_10_18_02`, login_dest -> `2026_10_18_03` (01 taken by item 697 in bots). The held slice DB applied them under the old names.

## Run 2 (slice dracthyr613b, 2026-10-18) - Evoker intro gives 64864 in ~2.4 s

**Cause.** The stasis chain itself works: scene 3064 (`scene_template` 3064 -> `scene_dracthyr_evoker_intro`)
completes server-side, `OnSceneComplete` casts 369735 (2 s aura, 2 s periodic trigger) -> 366620
(0.5 s aura, 0.5 s trigger) -> 366636, whose EFFECT_1 is `SPELL_EFFECT_QUEST_START` 64864.
`Spell::EffectQuestStart` (SpellEffects.cpp ~:4935) only *adds* the quest when it is auto-accept;
64864's Flags 0x2600008 lack `QUEST_FLAGS_AUTO_ACCEPT` (0x80000), so it sends the quest-details popup.
A player clicks Accept; a bot has no client, so the quest never arrived and the 60 s fast-forward wait ran out.

**Fix.** `spell_dracthyr_stasis_quest_start` (zone_the_forbidden_reach.cpp), bound to 366636 by
`sql/updates/world/master/2026_10_18_04_world_dracthyr_stasis_quest_start.sql`: AfterHit, bot sessions
only, `CanTakeQuest && CanAddQuest` -> `AddQuestAndCheckCompletion` (logs `dracthyr stasis: cannot take
quest` on refusal). Real players unchanged (still the popup).

**Trimmed** run-1 diagnostics: HandlePlayScene INFO and SceneMgr no-template/no-package INFO removed;
the first-login create-spell and the login room-spell lines now log only on a failed cast result.
Kept `SceneMgr: bot '<n>' completes scene instance`.

**Acceptance (binary b0a6a9b8d0a6+, then trim build):**
```
PASS 52/13 bot Scfcbdebuheu after 5s: map 0 (-8196.3, 745.3, 78.4) online
PASS 70/13 bot Schabdpfeoqa after 4s: map 1 (1557.2, -4216.4, 54.1) online
PASS 52/1 bot Scfcbdsjfrz after 14s: map 0 (-8190.8, 743.8, 78.4) online
PASS 70/8 bot Schaiwjqzcn after 14s: map 1 (1562.6, -4214.9, 54.3) online
INFO SceneMgr: bot 'Scfcbdebuheu' completes scene instance 1 server-side (no client)
INFO Bot 'Scfcbdebuheu' start fast-forward: the zone intro gave quest 64864 after 2346 ms on map 2570
INFO SceneMgr: bot 'Schabdpfeoqa' completes scene instance 1 server-side (no client)
INFO Bot 'Schabdpfeoqa' start fast-forward: the zone intro gave quest 64864 after 2479 ms on map 2570
ASSERT count 0; wow-sql-migration check: verdict: ok; run2.check 4/4 PASS
```
Slice conf: `Bot.AutoLogin.Min/Max = 0` (stack configs, not the tree).
Left: nothing for the chain. A generic bot accept in `EffectQuestStart` would cover other non-auto-accept
QUEST_START spells, but was out of this brief's file scope.
