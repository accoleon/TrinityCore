# Item 506 (+522 allied DK): allied death knight starter stall - startcheck proof

Slice `startdk506`, from bots `290a94df7e`. Fix commit `9dc9cd05f3`.

## Cause 1 (fixed): 58877 "Death's Power Grows" has no way to be credited

The brief's lead (a `CanTakeQuest` race-mask skip) is **not** the cause. 58877 is accepted fine (race 29 is bit 28 of
0xFF007800). With `Bot.Questing.Debug = 1` the log reads (fail-before.txt):

```
Bot 'Sccjgdqkrhm' accepted quest 58877 (quest level 10, bot level 10)
step 2 (objective) quest 58877: no scripted gameobject within 60 yd of the objective point for quest 58877 (its MONSTER objective has no spawn, ...)
step 4 (turnin) quest 58877: objectives still pending (objective total 0)
giving up on quest 58877 after 3 rewind(s) with no objective progress (objective total 0): the ledger row is 'objective_no_credit'
step 5 (accept) quest 58902: cannot take the quest: prerequisite quest 58877 not rewarded
has no guide route reachable from map 2297 (level 10); parking
```

58877's only objective is `quest_objectives` 395060: MONSTER 162798 "Fealty sworn" (a `[DNT]` kill-credit, never
spawned). On retail it is credited by `/kneel` before The Lich King (163016). In this DB 163016 had no AIName, no
smart_scripts and no gossip, so **nothing** could credit it, for a player or a bot. That is the live symptom (XP 340, 0
rewarded, parked): the route gives up on 58877, which cascades into skipping 58902/58903.

Fix:
- `sql/updates/world/master/2026_10_16_01_world_allied_dk_kneel_fealty.sql`: 163016 `AIName='SmartAI'`, one
  smart_scripts row (RECEIVE_EMOTE 59 = TEXT_EMOTE_KNEEL, 1 s cooldown -> CALL_KILLEDMONSTER 162798 to the invoker), with a
  condition (type 22, group 1) of 58877 taken. Applied via the updater (`updates` row present).
- `src/server/game/Bots/BotQuestMgr.cpp`: `FindEmoteCreditFor` (anon namespace, next to `FindObjectiveGameObject`) plus
  `BotQuestMgr::CreditEmoteDeliveredObjective` (declared in `BotQuestMgr.h` next to
  `CreditGameObjectDeliveredObjective`). They run in `DoHint` right after the gameobject-delivered fallback. For a
  spawn-less MONSTER objective, they find a creature within 60 yd of the step point whose SmartAI has a RECEIVE_EMOTE row
  ending (directly or through `link`) in CALL_KILLEDMONSTER for that entry. The bot then targets it and sends that emote
  through `WorldSession::HandleTextEmoteOpcode`, the client's own path. If nothing is credited, the step is marked
  `ObjectiveCreditStalled`.

Proof (pass-after.txt):
```
Bot 'Sccjgmwlzjr' credited spawn-less objective of quest 58877 with text emote 59 at 'The Lich King' (entry 163016)
Bot 'Sccjgmwlzjr' turned in quest 58877 (quest level 10, bot level 10, 700 xp)
Bot 'Sccjgmwlzjr' accepted quest 58902 (quest level 10, bot level 10)
```

## Cause 2 (fixed in run 2, see below): 58902 "Speak with Highlord Darion Mograine"

```
step 7 (talk) quest 58902: talk/target step without an npc id
step 8 (use) refused before engaging: target 'Highlord Darion Mograine' (entry 161709) is level 50 ... (Bot.Questing.MaxTargetLevelDelta = 3); giving quest 58902 up for this route (the ledger row is 'step_target_too_high')
```
- 58902 objectives: idx0 MONSTER 162881 "Death Gate used" (flags 2), idx1 TALKTO 167032 Chromie, idx2 MONSTER 161709
  "Speak with Highlord Darion Mograine", idx3 MONSTER 163027 "Listen to your commander" (flags 4).
- Darion 161709 has gossip menu 25082 option 0 "Reporting for duty." and SmartAI: on that gossip select (event 62) ->
  invoker casts 316983, creates conversation 13254, closes gossip. That spell or conversation is presumably what gives
  161709 / 163027.
- The bot never selects that gossip option. Step 6 (`talk` npc 161709) only records the NPC (`BotQuestMgr.cpp` ~4425,
  the `Talk` case). Step 7 (`talk` with quest 58902, no npc) does nothing. Then step 8 (`use 58902 obj 3`) resolves the
  MONSTER objective 161709 as a *kill target* and `RefuseTargetAboveBot` gives the quest up.
- A fix would add a gossip-select credit: for a MONSTER objective whose entry is a spawned NPC carrying SmartAI
  `SMART_EVENT_GOSSIP_SELECT` rows, open gossip and select that option (like `CreditGossipObjective`'s
  `HandleGossipSelectOptionOpcode` at ~8602, but not limited to priced options). Call it from the Talk case when
  `!step.NpcId && step.QuestId` using `state.LastInteractNpcId`, and/or before `RefuseTargetAboveBot` for a non-hostile
  NPC objective. After that, the conversation credit (163027), the Death Gate (162881, step 4 `use` at 529.9,-2124.8)
  and Chromie in Stormwind still need verifying.

## Runs (all `--within 300`)
| file | command | exit | duration |
|---|---|---|---|
| fail-before.txt | race 29 class 6 -> map 0 near -8196,745 quest 58902 | 1 | 296 s |
| pass-after.txt | same, after the fix | 1 (58877 now done, stalls at 58902) | 297 s |
| horde.txt | race 27 class 6 -> map 1 near 1557,-4216 quest 58903 | 1 (same cause 2: 58877 done, 58903 refused at Darion) | 298 s |

## Slice setup needed for startcheck (and startcheck bugs; startcheck itself not edited)
- **Bot pool cap logs the startcheck bot out.** `BotPoolMgr.cpp:490` "is online beyond Bot.AutoLogin.Max = N; logging
  it out". The pool's desired set is the first `min(Max, enabled)` roster rows in guid order, and a freshly created bot
  has the highest guid. The slice roster has 154 enabled rows, so raising Max alone did not help (Max=6 logged it out
  too). Workaround used: slice-only `UPDATE character_bot_roster ... SET enabled=0` for all but the 2 lowest guids,
  plus `Bot.AutoLogin.Max = 6` in the slice `configs/bots.d/bots.conf`. **startcheck should hold its bot**
  (`SetBotHeld`) or warn about this. Its first two runs reported `parked` for a bot that was actually logged out.
- startcheck prints `| (log read failed rc 1)` on every run: its Bots.log/Server.log read fails, so the FAIL never
  carries the park/travel lines. The excerpts in the evidence files were added by hand from the slice Bots.log.
- startcheck's "parked" state is reported even for the logged-out bot (run 1/2), which is misleading.
- The step distance log `guide point (428, -2123) is 841 yd away` at step 0 is the 3D distance to a z=0 guide point
  (bot z=840.9). It is cosmetic, because the step still arrives (the next step says 0 yd).

## Run 2 (dispatch, same slice): causes 2-4 fixed, both factions pass

Causes found and fixed (all in `src/server/game/Bots/BotQuestMgr.{cpp,h}` unless noted):

2. **Darion gossip never picked.** The guide's `talk 58902 obj 1 "with Highlord Darion Mograine"` has no npc id. New
   `BotQuestMgr::CreditGossipSelectObjective` (next to `CreditEmoteDeliveredObjective`), called from the `Talk` case when
   `!step.NpcId && step.QuestId`. It walks to within 10 yd of the step point. It then picks the friendly gossip NPC within
   30 yd whose SmartAI has `SMART_EVENT_GOSSIP_SELECT` rows (the NPC named in `npc_name` wins), using the anon-namespace
   `GetSmartGossipSelects`. It opens the gossip through `HandleGossipHelloOpcode` and selects the offered option that
   matches a (menu, OrderIndex) row through `HandleGossipSelectOptionOpcode`. Throttling reuses
   `PaidGossipAttempts/LastPaidGossipMs`. The NPC's own script then credits 161709 (conversation 13254
   `OnCreate`). 163027 "Listen to your commander" is **optional** (flags 4), so it needs no conversation-line emulation.
   It is also credited by the Death Gate spell 317309 (effect 90).
   The first version walked only to 30 yd: the bot stood 29 yd from the point and Darion was at 30.7 yd, so the search
   missed him. That is why the walk threshold is 10 yd.
   `GetStepTargetLevel` now skips a spawned candidate the bot cannot attack (`!IsValidAttackTarget`), so
   `RefuseTargetAboveBot` no longer refuses a friendly MONSTER-objective NPC (the old `step_target_too_high`).
3. **Death Gate (162881) never used.** `DoUse` only uses quest items. New `BotQuestMgr::UseStepPointGameObject` (called
   in `DoUse` after `TryUseQuestItemOnObjective`, when there is no guide item) applies to a quest with a spawn-less
   MONSTER objective. It walks to within 15 yd of the step point, finds the scripted gameobject there
   (`FindObjectiveGameObject`), walks into interaction range and calls `go->Use(bot)`. It then waits (while casting or
   teleporting, at most 10 s) for the objective total to rise. State: `GoUseBefore/GoUseEntry/GoUseMs`, cleared in
   `Advance`. `GameObjectIsScripted` now also accepts `GAMEOBJECT_TYPE_SPELLCASTER` with a spell (Death Gate 341833 casts
   317309 -> 316990 selector -> 316999/317000 teleport, which credits 162881). The spell teleports the bot to
   Stormwind/Orgrimmar, so the route tick now ends a credited in-flight use **before** the off-map check
   (`StepTargetMap != bot map`). Without that, step 8 (map 2297) would abandon the guide after the teleport.
4. **Horde Chromie had no spawn.** 167032 was spawned only in Stormwind. New migration
   `sql/updates/world/master/2026_10_16_02_world_allied_dk_chromie_orgrimmar.sql` adds guid 8000930 on map 1 at the guide
   point 1557.15,-4216.37,54.1, applied by the updater (`updates` row RELEASED). The Alliance Chromie TALKTO is credited
   by the existing `CreditTalkToObjective`, now also called for the npc-less talk step.

Bot log, Alliance pass (bot Sccjgdhibyy):
```
credited spawn-less objective of quest 58877 with text emote 59 at 'The Lich King' (entry 163016)
turned in quest 58877 (quest level 10, bot level 10, 700 xp)
accepted quest 58902 (quest level 10, bot level 10)
picked gossip menu 25082 option 0 of 'Highlord Darion Mograine' (entry 161709) for quest 58902 (objective total 0 -> 1)
step 8 (use) used gameobject 'Death Gate' (entry 341833) at the step point for quest 58902
step 8 (use) credited quest 58902 by using gameobject entry 341833
talked to 'Chromie' (entry 167032) for quest 58902
turned in quest 58902 (quest level 10, bot level 10, 700 xp)
```
Horde pass (bot Scchgyttjuy) shows the same eight lines with 58903. Before the Chromie spawn it read
`no creature 167032 within 400 yd to talk to for quest 58903` -> `objectives still pending (objective total 3)`.

| file | command | exit | duration |
|---|---|---|---|
| pass-after.txt | race 29 class 6 -> map 0 near -8196,745 quest 58902 `--within 300 --poll 2` | 0 | 49 s |
| horde.txt | race 27 class 6 -> map 1 near 1557,-4216 quest 58903 `--within 300 --poll 2` | 0 | 36 s |

**`--poll 2` is needed (a startcheck limitation):** with the default 10 s poll an Alliance run reported FAIL. In that run
the bot had turned in 58902 at Chromie, then flown on to the next guide (Tiragarde Sound, -8344,642, 180 yd away > the
120 yd radius) between two polls. startcheck has no "quest rewarded" pass condition, so the position window is all it
sees. Suggestion: pass when `--quest` is rewarded.

### Left / follow-ups
- After the starter the Alliance bot picks `Tiragarde Sound` and refuses 46727 (target Anduin, level 50 ->
  `step_target_too_high`). That is a friendly NPC objective resolved through `step.NpcId`, which the new
  `IsValidAttackTarget` skip only covers on the no-npc-id path. Not in this item's scope.
- startcheck bugs still open: `| (log read failed rc 1)`, the pool cap logging out the fresh bot (slice roster workaround),
  and no quest-rewarded pass condition.
- Guid 8000930 is taken from the 8000xxx range next to the Stormwind Chromie (max was 8000929). Re-check for a collision
  at integration.
