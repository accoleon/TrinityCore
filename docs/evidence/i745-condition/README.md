# Item 745 - one condition table (`bot_condition`), one loader, one evaluator (server side)

Slice `s745`, branch `slice/s745`. Tooling data compiled from `tooling/i745` (worktree `.claude/worktrees/i745`):
`compile_travel.py --out stacks/active/s745/travel` and `compile_guides.py ... --kind routes --sql --out
stacks/active/s745/guide`, applied to the slice `characters` DB with `docker exec -i wow-s745-db mysql ... characters <`.
Bot.Travel.Router = 1 and Bot.Travel.Planner = 1 in the slice's `configs/bots.d/bots.conf`.

## Code walk
- Store + evaluator: `src/server/game/Bots/BotGuideCondition.cpp` `LoadBotConditions` (one SELECT of `bot_condition`,
  both owners, into `[owner][cond_id] -> std::vector<BotGuideStepCondition>`), `FindBotCondition`,
  `EvaluateBotConditionRows(Player*, rows, unknownValue, ownQuest)` (OR of alts of ANDs). Called first in
  `BotMgr::Initialize` (BotMgr.cpp `LoadBotConditions();`), read-only afterwards.
- Travel gates, unknown = false: `BotTravelMgr::EdgeUsable` (BotTravelMgr.cpp, `EvaluateBotConditionRows(bot, *gate,
  /*unknownValue*/ false)`), `BotRouter::GateOk` (BotRouter.cpp, same call); a gate id with no rows = closed.
- Guide steps: `CHAR_SEL_BOT_GUIDE_STEPS` adds only_cond, complete_cond, future; `BotGuideMgr::LoadRouteSteps` copies
  the store's rows into `step.Conditions` with role Only/Complete and one `future` row; `EvaluateBotGuideRole` unchanged.
- New kinds (BotGuideCondition.cpp EvalRaw): phase, spell_known, game_event, ui_map, player_condition,
  world_state_expression; world_phase removed.
- Deleted: BotTravelGateNode, EvalGate/EvalGateState/ParseGateJson + the gate JSON reader, BotPlayerState(+Live); the
  router takes `Player*` (BotQuestMgr::ShadowRoute passes the bot).
- Migration `sql/updates/characters/master/2026_10_20_03_characters_bot_condition.sql`.

## Files
- `acceptance.check` - `tools/observe/observe s745 check --since-boot` acceptance (13 checks).
- `load-lines.txt` - the condition-store, guide census, planner and router load lines + two router shadow lines.
- `db-owner-counts.txt` - `SELECT owner, COUNT(*) FROM bot_condition GROUP BY owner`.
- `console-guide-cond.txt` - `bots guide cond <step> Furybot` on steps using phase / spell_known / player_condition /
  world_state_expression / faction: every row evaluates true/false (none unknown) on the real Player.
