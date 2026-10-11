# Item 441(c) - BotArchaeologyMgr::_states lock (slice-arch441)

Fix: `_stateMutex` (std::mutex) guards `_states`; taken in `StopBot()` and twice in `UpdateBot()` (copy the
bot's State out, run the tick body `UpdateBotImpl` on the local copy, write it back). The lock is NOT held
across the body because the body calls `CastSpell` (survey/solve -> spell_archaeology -> Player::HandleArchaeology*)
and `sBotLootMgr->LootGameObject`: arbitrary core code that must not run under a mutex shared by all map
threads. A plain std::mutex is therefore enough (no re-entry possible: nothing runs under it but the map
access). A bot is only updated by its own map thread, so the copy/write-back loses no update.

Guard: `bot-race-guard --bots-dir <tree>/src/server/game/Bots` -> `bot-race-guard: ok (81 container members, 32 allowlisted)`, rc=0.

Live: slice boot, skill 794 inserted by SQL while parked (guids 6, 7), Trailbot on map 1, Furybot on map 0
(separate map threads), both `.bots goal <n> archaeology`; worldserver up 34 min, no restart, no deadlock
(console answers, map threads advance). Furybot went quiet after survey #2 / find #1 (no archaeology tick
output; position static, log full of gear-keep lines) - not a lock symptom (the lock is never held across
the body), noted for item 441(a)/(b) triage.

## Bots.log excerpt
```
Bot 'Furybot' archaeology: heading to dig site 15 (nearest of its own, 2196 yd away)
Bot 'Trailbot' archaeology: heading to dig site 469 (nearest of its own, 3235 yd away)
Bot 'Furybot' archaeology: survey #1 in site 15 at (-691, -1829), cast result 0
Bot 'Furybot' archaeology: survey #2 in site 15 at (-744, -1656), cast result 0
Bot 'Furybot' archaeology: find looted (#1), currency 384 0 -> 8
Bot 'Trailbot' archaeology: survey #1 in site 469 at (4505, -3241), cast result 0
Bot 'Trailbot' archaeology: survey #2 in site 469 at (4570, -3374), cast result 91
Bot 'Trailbot' archaeology: survey #3 in site 469 at (4570, -3374), cast result 0
Bot 'Trailbot' archaeology: find looted (#1), currency 394 0 -> 9
Bot 'Trailbot' archaeology: survey #4 in site 469 at (4687, -3196), cast result 0
Bot 'Trailbot' archaeology: find looted (#2), currency 394 9 -> 17
```
