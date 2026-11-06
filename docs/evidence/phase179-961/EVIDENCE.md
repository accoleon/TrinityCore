# Item 961: phase 179 for 14222 Last Stand (slice `slice-i961`)

## 1. Does turning 14221 in give 76642 (phase 179)? Yes, for the client and for a bot

- Client (Mabel, Worgen druid, GM): `.quest add 14221`, `.quest complete 14221`, `/target Mabel`,
  `.quest reward 14221` typed in its own chat (Player::RewardQuest -> SendQuestUpdate).
  - `client-reward.test`: before the reward `a == false` (req=1), after `r == true` (req=3), `a == true` (req=4).
    Its last line (nameplate count) errored on `namePlateUnitToken` (nil). The file now holds the
    `nameplateN` scan. It was not re-run, because 14221 is already rewarded on Mabel.
  - `client-see.test` (run-test exit 0): `a == true` (req=10); `/target Frenzied Stalker` gives
    target `'Frenzied Stalker'` (req=11); nameplate scan `n == 1` (req=13) after the camera turns.
- Bot (fresh `Vpwolf`, guid 44, level 6): the bot turned 14221 in itself (telemetry
  `Guide.quest.turned_in step 113 quest 14221 at (-1617.0,1499.0)`). It then held 76642
  (`.bots aura Vpwolf 76642` -> `aura 76642 Hideous Bite Wound: present`) and opened the kill step with
  `Bot 'Vpwolf' kill step 115 (step_order 44, quest 14222) opens: 0 alive creature entry 35627 within 45 yd, phases [179,]`.
- Core read: `Player::SendQuestUpdate` casts 76642 on the reward. `UpdateAreaDependentAuras` /
  `UpdateZoneDependentAuras` recast it on a zone change, and `ResurrectPlayer` -> `UpdateZone` recasts it
  after a death. `PhaseShift` phase refs are refcounted. No core or data defect was found on the reward path,
  so no fix was made in the core or the data.

## 2. Why the kill step leaves Crowley

`smart_scripts` 41015 id 0: `Northgate Rebel - Out of Combat - Attack Frenzied Stalker` (9 rebels within
45 yd of Crowley, phase 179). 35627 enrages at 30% (`Frenzied Stalker becomes enraged!` floods the
client's chat). The rebels kill the near stalkers as they respawn (120 s), so at step open the bot's
phase-scoped 45-yd search found **0 alive** stalkers. `BotTargetMgr` `Fightable` does not skip a stalker
whose victim is an NPC. The bot fought the one near stalker it found and then took the far group:

| credit | pos | yd from Crowley |
|---|---|---|
| 1 | (-1603.9, 1513.2) | 21.8 |
| 2-4 | (-1567.3, 1551.3) | 74.6 |
| 5 | (-1558.1, 1551.7) | 81.6 |
| 6-8 | (-1558.6, 1551.5) | 81.1 |

Run 1 (guid 42, chain rewarded at level 9): credits 1-5 at 3-23 yd from Crowley, 6-8 at 72 yd.

## 3. Staging findings (for the vplan)

- The earlier chain (the guide's turn-ins up to step_order 42, 32 quests) must be rewarded with
  `.bots quest <bot> reward <q>`. `.character level 6` must come after them, because the rewards level the bot.
- `.bots teleport Vpwolf -1619.6 1498.1` (2D) lands at z 16.6 and the bot falls to z 10.7 into the water
  under the cathedral (`swimming 1`), where its turn-in step stays `travelling` for 3 min. With
  `.bots teleport Vpwolf -1617.0 1499.0 32.9` (Crowley's floor) the turn-in followed within seconds.

`bot.check` (observe check --since-boot): 4 passed, 0 failed.
