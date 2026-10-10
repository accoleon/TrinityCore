# 435 - BotRotationMgr map corruption under MapUpdate.Threads=4

Cause: BotRotationMgr (singleton) keeps ~15 per-bot std::map/std::set members (_skipLogged, _refusalLogged,
_pendingCasts, _interruptClaims, _derivedSpells, ...) written lazily from UpdateBot via operator[]/insert,
and UpdateBot runs on every map-update thread (BotAI::UpdateAI). No lock existed (grep mutex: none).
The StepsBySpec map itself is only written in Load(). Crash: segfault at 20 in _Rb_tree::_M_get_insert_hint_unique_pos.

Repro (slice, Bot.AutoLogin 20-40 = live, MapUpdate.Threads=4, rev before fix): worldserver segfault
"segfault at 20 ... error 4 in worldserver[15b76bf,...]" 13:43:27 PDT, ~2.5 min after boot, RestartCount 1.
Fix aa96382d6e: std::recursive_mutex _stateMutex, lock_guard at the top of 29 public entry points.
Soak (aa96382d6e, 13:44:00 -> 14:16, 31m54s uptime, 23 bots): pid 1433051 unchanged, RestartCount 0,
no kernel segfault for that pid, 120 "rotation cast verified" lines in Bots.log.
Raw Bots.log: stacks/evidence-archive-2026-10-10/docs/evidence/435-rotation-map-crash/Bots.log md5 452cdea166f053a6ba8357380fd7c3bf
