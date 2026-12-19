# i1902a: a five-bot party starts a +2 Den of Nalorakk keystone (item 1902)

## Mechanism

- **How a bot gets its keystone**: the stage property `keystone <MapChallengeMode id | map id> <level>` (bot block).
  It runs `MythicPlusMgr::GiveKeystone`, the path `.mythicplus key` now shares: the Mythic Keystone (item 180653) the
  bot holds is rewritten, or one is stored in its bags, and `MythicPlusMgr::SetKeystone` writes the dungeon, the level
  and the week's affixes of that level into its item modifiers (the same call the end-of-run upgrade and the over-time
  downgrade make). The stage file is the party's one setup surface, so the key is part of the staged state and needs no
  extra GM line; a bot reward path would need a finished run first.
- **The keystone start** (`BotDungeonMgr::UpdateKeystone`, `BotDungeonMgrPrep.cpp`), per member, before the run's
  first pull, on Mythic difficulty (23) only:
  1. holder: the member whose keystone's MapChallengeMode is this map (the highest level when several are);
     Font of Power: the nearest gameobject of type 49 (GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE) within 150 yd;
  2. gather: the puller and the holder walk to the Font; the party follows the puller;
  3. the group leader starts a ready check (`HandleDoReadyCheckOpcode`); each member answers from its own session
     (`HandleReadyCheckResponseOpcode`);
  4. the leader's countdown (`Group::StartCountdown` + SMSG_START_TIMER, 5 s, as the pre-pull's);
  5. the holder inserts the keystone through `WorldSession::HandleStartChallengeMode` (CMSG_START_CHALLENGE_MODE:
     its bag, slot and the Font's guid);
  6. the party holds through the challenge mode's own 10 s countdown and goes on once its timer runs.
  Each step writes a `Group.run.keystone` row (`result` holder, gathering, ready_check, ready, countdown, insert,
  running, skipped).
- The retail order (reference video 2942510403 at fight time -2 s to +6 s): the tank's ready check, the key holder's
  pull timer, the insert, the start teleport (a loading screen), the 10 s countdown.

## Font of Power and MapChallengeMode

- No gameobject of type 49 was spawned on map 2825 (template 246779 'Font of Power' type 49 exists; its spawns were
  maps 1763, 2526, 2515, 2830, 1594, 1762). No retail point is published (Wowhead's object page does not list Den of
  Nalorakk). Placed at 4417.0 -4919.4 17.7, 6.5 yd from the Instance Portal (gameobject 11000010) towards the first
  pack, spawn difficulties 8 and 23: `2026_12_18_01_world_den_of_nalorakk_font_of_power.sql`. The position is an
  approximation.
- `instance 2825 mythic` had no map entrance (`areatrigger_map_entrance`); `2026_12_18_02_world_den_of_nalorakk_map_entrance.sql`
  adds world_safe_locs 912190, which is also where `InstanceMap::StartChallengeMode` puts the party at the start.
- MapChallengeMode 586 'Den of Nalorakk': MapID 2825, CriteriaCount1 1920 (the timer, 1920 s; raider.io
  keystone_time_ms 1920999), CriteriaCount2 1536 (+2), CriteriaCount3 1152 (+3). The challenge scenario is
  `scenarios` (2825, 8) -> 3371; its Enemy Forces total is 729 (the reference run's 729).
- DisplaySeason 37 pool: 588 399 250 249 584 585 586 587; on a +2 the week's affixes are 165 (Lindormi's Guidance) only.

## Files

- `den-key2.stage`: the reference party (`12825-dungeon-mythic-plus-den-of-nalorakk.stage`) with `keystone 586 2` on
  Kukokarn and `instance 2825 mythic`; staged twice, `--suffix A` and `--suffix B`.
- `setup.check`, `keystone-start.check`: the acceptance checks.
- `RAW-WINDOWS.md`: the bot-events archive.

## Runs (one slice boot, telemetry run_id 3; two parties staged at once, fresh instances 1 and 2)

| | A (instance 1) | B (instance 2) |
|---|---|---|
| holder picked -> ready check -> countdown -> insert | 0.2 s -> 0.01 s -> 5.0 s | 0.15 s -> 0.01 s -> 5.0 s |
| challenge mode | 586 +2, affixes 165 0 0 0, countdown 10 s, limit 1920 s | same |
| first pull (Keen-Eyed Striker) after the timer start | 68.8 s, killed 80.9 s | 69.0 s, killed 81.0 s |
| Enemy Forces after the first kill | 21/729 at 113 s | 7/729 at 95 s (one kill: Keen-Eyed Striker) |
| The Hoardmonger pull / Sentinel of Winter / Nalorakk (s after the timer start) | 812.3 / 1409.4 / 1681.7 | 851.1 / 1416.2 / 1685.6 |
| completed | 1816.9 s, in time, 1 death (Saedragliaxa, 0 s: Lindormi's Guidance) | 1774.7 s, in time, 0 deaths |
| kills / Enemy Forces at the last reading | 157 / 890/729 at 1622 s | 157 / 883/729 at 1604 s |
| keystone after the run | Kukokarna 586 +2 -> 249 +3 | Kukokarnb 586 +2 -> 250 +3 |

Retail reference 26582959 (+24): The Hoardmonger at 270.0 s, Sentinel of Winter 918.8 s, Nalorakk 1422.9 s, clear
1638.1 s, 729 Enemy Forces.

## Gaps left for the +2 timing work

- The party clears every pack (157 kills, about 122% Enemy Forces): the guide has no Mythic+ route (the reference's
  route_key PJQtgX6 pulls 729). The Hoardmonger is reached 540-580 s after the reference.
- The first pull is 69 s after the timer: the guide walks from the entrance up to Keen-Eyed Striker; the reference
  fights the Gulplings and Fetid Roaches beside the start.
- The first-gather holds of the puller (`ConjureHolds`, `EntryQuestHolds`) stand down until the keystone phase ends,
  so a table or soulwell placed before the key would be waited for after the timer starts; `HealerReadyHolds` runs
  between pulls on the timer.
- The Font of Power position is an approximation (no published retail point).
- Bots answer the ready check on their next tick (about 10 ms); the reference party's check took a few seconds.
