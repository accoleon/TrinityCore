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

## Cause 2 (NOT fixed, next run): 58902 "Speak with Highlord Darion Mograine"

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
