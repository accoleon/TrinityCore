# item 857 - every quest-starter entry; Trade District Hero's Call Board

Slice `i857`, binary built from the slice commit carrying `BotGuideMgr`/`BotQuestMgr` and
`sql/updates/world/master/2026_11_02_01_world_heros_call_board_trade_district.sql` (`updates` row RELEASED
2026-11-03 03:21:18 UTC). Times are UTC.

## Acceptance

| case | result | read |
|---|---|---|
| 4 load line | pass | Bots.log: `854 gameobject starter(s) (1035 gameobject entries)`, `18508 quest starter(s) (19698 creature entries)`; world DB `COUNT(DISTINCT quest)`/`COUNT(*)` of gameobject_queststarter = 854/1035, creature_queststarter = 18508/19698 |
| 3 creature 12973 | pass | `3408 03:29:40 Berniy Guide quest accepted {"step":603,"quest":12973,"from":"npc","entry":30382,...}` (lowest entry 30107 has no spawn) |
| 2 era counterfactual | pass | Barthilas (`wotlk`, record 7): 0 `accepted` events for 28558 over 03:22:54-03:38:10; the step's refusal: `not_takeable` "the quest's availability conditions are not met" |
| 1 28558 from board 281339 | **fail** | Gerrick (`cata`, record 5) at the board: the step finds 281339 (2 yd) and the core refuses: `no_starter` "only a gameobject_queststarter row (gameobject entry 281339, type 10 - not QUESTGIVER, so the core refuses the interaction)". 0 `no gameobject 206111 within` lines |

## Case 1 blocker

`gameobject_template` 281339 is type 10 (GOOBER, Data10 = spell 261654 "Warboard - Alliance", SPELL_EFFECT_DUMMY),
not type 2 (QUESTGIVER) like 206111/206294. `WorldSession::HandleQuestgiverAcceptQuestOpcode` ->
`Player::CanInteractWithQuestGiver` requires `GetGameObjectIfCanInteractWith(guid, GAMEOBJECT_TYPE_QUESTGIVER)`,
so no player (bot or client) can accept a quest from it whatever `gameobject_queststarter` says. The existing
Ironforge/Darnassus/Exodar starters of 28558 (207320/207321/207322) are type-10 Warboards too.

## Notes

- The brief's `accepted quest N` line does not exist in Bots.log: an accept is the telemetry event
  `Guide.quest.accepted` (`logs/worldserver/bots-events.sqlite`); key rows in `key-events.txt`.
- 12973's ContentTuning 50 has MinLevel 25: at level 10 (the brief's floor) the accept step is skipped as a
  variant (event 3364, `done` in 788 ms with no accept); case 3 was run at level 30.
- `acceptance.check` is the DB/log half of the vplan (`observe i857 check --since-boot`): 10/10 PASS.
