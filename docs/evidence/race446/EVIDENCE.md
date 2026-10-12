# Item 446 - bot manager races (BotGearMgr / BotTalentMgr / BotSpecMgr)

Design: one std::mutex per manager (`_stateLock` gear, `_checkedLock` talent, `_lock` spec) over every read/write
of `_nextScanMs/_roleSets`, `_checked`, `_bots/_counts/_nextCheckMs`. Locks are scoped tightly and never held
across a Player/world/other-manager call (gear/talent copy state out, act, write back; talent via an RAII write-back).
Nothing moved to the world thread; no behaviour change, no config.

## Guard
Copy of tools/bot-race-guard/allowlist.txt with the 6 lines below removed:
`tools/bot-race-guard/bot-race-guard --bots-dir <tree>/src/server/game/Bots --allowlist <copy>`
-> `bot-race-guard: ok (81 container members, 22 allowlisted)`, exit 0.

Removed lines (remove from root allowlist after integration):
    BotGearMgr::_nextScanMs  RACY: BotAI::UpdateAI -> BotGearMgr::UpdateBot (StopBot is world-thread LogoutBot)   # StopBot, UpdateBot
    BotGearMgr::_roleSets  RACY: BotAI::UpdateAI -> BotGearMgr::UpdateBot (StopBot is world-thread LogoutBot)   # StopBot, UpdateBot
    BotSpecMgr::_bots  RACY: BotAI::UpdateAI -> BotSpecMgr::UpdateBot -> SyncBot/AssignDamageSpec -> NoteSpec   # NoteSpec
    BotSpecMgr::_counts  RACY: BotAI::UpdateAI -> BotSpecMgr::UpdateBot -> SyncBot/AssignDamageSpec -> NoteSpec   # NoteSpec
    BotSpecMgr::_nextCheckMs  RACY: BotAI::UpdateAI -> BotSpecMgr::UpdateBot -> SyncBot/AssignDamageSpec -> NoteSpec   # StopBot, UpdateBot
    BotTalentMgr::_checked  RACY: BotAI::UpdateAI -> BotTalentMgr::UpdateBot (StopBot is world-thread LogoutBot)   # StopBot, UpdateBot

## Run
Slice race446, 5 bots online (Trailbot 30, Furybot 34, Levelbot 35, Everard 42, Hadrian 34), worldserver up
22:40:18Z -> checked 22:50:26 (about 10 min), docker RestartCount 0.
- Bots.log `keeps item` gear-scan lines (BotGearMgr::UpdateBot path): 121
- talent/spec: no log lines fired (`Applied ... compiled talent` 0, `took damage specialization` 0): the roster bots
  already carry their specs/builds; UpdateBot/SyncBot still run every tick under the locks (no log signal for no-op).
- assert/segfault/fatal grep over Server.log + Bots.log: 0 (observe `ssertion|ASSERT|Segmentation|SIGSEGV` all 0;
  the 2 "crash" hits are spell script names spell_icehowl_massive_crash / crash_lightning).
