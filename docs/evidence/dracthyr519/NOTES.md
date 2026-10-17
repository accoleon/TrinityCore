# Item 519 - Dracthyr bot starts (slice-dracthyr519, run 1, 2026-10-16)

## Result
| case | startcheck | DB row (name level xp map) |
|---|---|---|
| 1. 52/13 Evoker Alliance | PASS run 1 (`Scfcbdnjudst after 61s: map 0 (-8196.3, 745.3, 78.4)`); run 2 FAIL (`Scfcbdsqzxet` landed, flew off to (-8733,675) before the 10 s poll) | Scfcbdnjudst 13 8140 1643 / Scfcbdsqzxet 13 6880 0 |
| 2. 70/13 Evoker Horde | PASS (`Schabdakeuar after 62s: map 1 (1558.7, -4221.8, 53.7)`) | Schabdakeuar 13 5980 1 |
| 3. 52/1 non-Evoker | FAIL: parked at map 2785 (5811.8,-3032.6) = the portal | Scfcbhsyavc 10 0 2785 |
| 4. 70/8 non-Evoker | FAIL: same | Schainiigfu 10 0 2785 |
| 6. rewarded 64864+65100 | guid 173/174/176 -> 2 each | |
| 7. 29/1 Void Elf | PASS (`Sccjbjguisk after 6s: map 0 (-8161.8, 792.0, 75.4)`) | Sccjbjguisk 10 2820 |
| 8. ASSERT count | 0 | |

## What was changed (tree)
- `SceneMgr.{h,cpp}` `PlaySceneByTemplate`: a bot session's scene instance is queued; new `SceneMgr::Update()`
  (called from `Player::Update` after the PlayerScript hook) completes it via `OnSceneComplete` next tick.
  Logs `SceneMgr: bot '<n>' completes scene instance N server-side` (category bots).
- `zone_the_forbidden_reach.cpp`: `player_dracthyr_non_evoker_start` (PlayerScript::OnLogin) gives 84423 on
  map 2785 while it is NONE and neither 84423 nor 84424 is rewarded (players and bots; covers parked bots on
  their next login). Works: the guide logs `skipped 1 already-satisfied step(s), now at 2/6`.
  How retail delivers it is NOT proven: no ItemSparse.StartQuestID and no SPELL_EFFECT_QUEST_START
  (`wowdb2 quest 84423`), Flags 0x2100008 (PLAYER_CAST_ACCEPT|SHARABLE|REMOVE_SURPLUS_ITEMS) with no source
  spell, QuestLineXQuest line 5676 (84423 order 0, 84424 order 1). A login script is the fallback.
- `BotQuestMgr::TryStartFastForward` (called before `EnsureStarted` in the per-tick quest update):
  `Bot.StartFastForward.{Map,Quests,Alliance,Horde,WaitSeconds}` (slice `configs/bots.d/bots.conf`, block in
  `bots.conf.block.txt` here - the main session ports it to the live conf). Waits for quest[0] or WaitSeconds,
  then AddQuest/CompleteQuest/RewardQuest each quest, closes a route chosen on the start map as `reselect`,
  deletes the `character_bot_route` cursor, teleports. Log: `start fast-forward: map 2570 is not questable for
  bots; rewarded 30/30 quest(s) (level 10 -> 13, xp 5440), teleporting to ...`.
- `BotQuestMgr::GetStepTargetLevel`: friendly creatures are dropped from the level-guard candidates. Before:
  `step 3 (use) refused before engaging: target 'Scalecommander Emberthal' (entry 229075) is level 80` (84424's
  talk objective counted as a monster). After: no refusal.

## What is left
1. **Scene gate did not fire for the Evoker.** No `SceneMgr: bot` line and no `the zone intro gave quest 64864`
   line: the fast-forward ran only after its 60 s wait. The 369728 login cast does run (aura 97709 present) but the
   bot's MAP CHANGE origin is the create spot (5828,-2983,251), not a login room (rooms in
   `LoginRoomData`, zone_the_forbidden_reach.cpp:54) - so the room teleport / movie-room spell 394245.. (which
   plays the scene) likely never reached the bot. Check: does SPELL_DRACTHYR_MOVIE_ROOM_0x play a scene or a movie
   (a movie needs CMSG_COMPLETE_MOVIE -> `HandleCompleteMovie` MiscHandler.cpp:795; a bot has no client for that
   either), and does a bot near-teleport from a login cast land. The Evoker cases pass anyway via the timeout.
2. **Non-Evoker portal**: after accepting 84424 the `use` step (5811.8,-3032.6, objective "Use the Portal", kill
   credit 229085) does not take the bot to map 0; next it logs `cannot travel to map 0 for guide ...Non-Evoker
   Dracthyr Starter ... no travel mode crosses` and parks. Find the portal (creature/GO near 5812,-3033 on 2785,
   its npc_spellclick / gossip / areatrigger) and how the `use` step clicks it.
3. Case 1 flake: startcheck polls every 10 s; the bot flies off Chromie's spot to its next guide within that.
   Use `--poll 2` or accept the `start fast-forward` log line as the landing evidence.
