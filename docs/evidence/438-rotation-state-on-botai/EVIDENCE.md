# Item 438 - BotRotationMgr per-bot state on BotAI

Replaces item 435's stopgap (`aa96382d6e`: one global `std::recursive_mutex _stateMutex`,
29 `lock_guard`s, which serialised all rotation work across the 4 map-update threads).
All 29 lock_guards and the mutex are gone.

## Threading model the change relies on

- `BotRotationMgr::UpdateBot` is called only from `BotAI::UpdateAI` (`BotAI.cpp:439,487`), i.e.
  from the bot's own `Player::Update` on the map-update thread of the map holding the bot.
- World-thread work (session packets incl. GM chat commands, console commands, `BotMgr::Update`
  login/logout/AI attach, LFG) runs in `World::Update` *outside* `MapManager::Update`, which waits
  for every map thread to finish - so a world-thread access is never concurrent with a tick.
- A `BotAI` is reached with `dynamic_cast<BotAI*>(player->GetAI())` (`BotRotationMgr::FindState`).
  `StateFor` returns a per-thread scratch state (reset per call) when the player has no `BotAI`
  (a human, a charmed bot, a generated bot before its AI attach) - never on the tick path.

## Member table

| former member | now lives | lock | why it is safe |
|---|---|---|---|
| `_skipLogged` | `BotRotationState::SkipLogged` on the bot's `BotAI` | none | written only for the bot being ticked (`UpdateBot` diag, `EnsureSpellsKnown`, `TryHealSwap`, `ResolveDerivedSpellId`, `TryResurrectPartyMember`) or by `ApplyRoleSpec(bot)` from that bot's own tick (`BotLfgMgr.cpp:1613`) or the world thread (`:3681`, generator) |
| `_skipLogLevel` | `BotRotationState::SkipLogLevel` | none | `EnsureSpellsKnown(bot)` - own tick (or world thread via `ApplyRoleSpec`) |
| `_refusalLogged` | `BotRotationState::RefusalLogged` | none | `RunDslLadder(bot)` - own tick |
| `_pendingCasts` | `BotRotationState::PendingCasts` | none | queued in `RunDslLadder`, drained in `VerifyPendingCasts`, both own tick |
| `_observedMisses` | `BotRotationState::ObservedMisses` | per-bot `ObservedMissLock` (`std::mutex`) | the one foreign writer: `NoteSpellMiss` from `Spell::TargetInfo::PreprocessTarget` (`Spell.cpp:2793`). That is the caster's spell processing - the caster's map thread in every path traced (its `Spell::update`, its map's delayed-hit events) - but the core does not guarantee it, so a narrow, uncontended per-bot mutex guards it; the read side is `TakeObservedMiss` (own tick) |
| `_nextActionMs` | `BotRotationState::NextActionMs` | none | `UpdateBot` throttle - own tick |
| `_healLog` | `BotRotationState::HealLog` | none | `RunDslLadder` - own tick |
| `_meleePosture` | `BotRotationState::Melee` (`Optional<BotMeleePosture>`) | none | `TrackOutOfMelee` from `UpdateBot` - own tick |
| `_derivedSpells` | `BotRotationState::Derived` | none | per-bot (keyed by the bot, not the spell); `ResolveDerivedSpellId(ctx.Bot)` from the ladder - own tick |
| `_lastSwapCastId`, `_nextSwapMs` | `BotRotationState::LastSwapCastId/NextSwapMs` | none | `TryHealSwap` from `UpdateBot` - own tick |
| `_interruptRank` | `BotRotationMgr` | `_interruptMutex` (`std::mutex`) | cross-bot: `RefreshInterruptRanks` writes every party member's rank from one bot's tick. The ladder lookups (`HasInterruptRung`) run before the lock; only the writes and `GetInterruptRank` take it |
| `_interruptClaims`, `_interruptInjected` | `BotRotationMgr` | `_interruptMutex` | cross-bot by design (one bot claims an enemy cast for the party); the six claim entries each take it once, none calls another |
| `_resurrectSpells` | `BotRotationMgr` | `_resurrectMutex` (`std::mutex`) | not the asker's own state: `ResurrectSpellOf(member)` is asked of other party members, humans included (`BotAI.cpp:2390`, item 251). `GetResurrectSpells` now returns by value; the spellbook scan (which may `LearnSpell`) runs outside the lock |
| `_storedRotation`, `_storedStrategy` | `BotRotationMgr` | `_storedMutex` (`std::shared_mutex`) | read on every tick (`GetRotationSpec`, `ResolveStrategy`) - shared; written by GM `.bots rotation/strategy` and `LoadBotRotation` at login (world thread) - unique. `GetStoredBotStrategy` returns by value |
| `_strategies`, `_strategyOrder`, `_defaultStrategy`, `_classDefaultSpec`, `_loaded` | `BotRotationMgr` | none | built by `Load()`; read-only afterwards |
| `_stateMutex` (item 435) | removed | - | - |

`StopBot(guid)` (logout, world thread) resets the bot's `BotRotationState` if it is still in the
world and erases its `_resurrectSpells`/`_interruptRank` entries under their locks; otherwise the
state dies with the `BotAI`.

GM/console readers of *another* bot's per-bot state run on the world thread, outside the map
update, so they read it without a lock (choice: "world thread only"; no per-bot state mutex
beyond `ObservedMissLock`).

No rotation behaviour change: every field keeps the default the map's `operator[]` produced, and
every `erase` became a reset.

## Acceptance run (slice `slice-rotstate438`, binary `TrinityCore rev. cd5505c415ee`)

Config: the live values - `Bot.AutoLogin.Min = 20`, `Bot.AutoLogin.Max = 40`
(`configs/bots.d/bots.conf:63-64`), `MapUpdate.Threads = 4` (`worldserver.conf:510`);
`./stack.sh status` -> `bots online: 23`.

Soak boot (pid 1607654): started `2026-10-10T22:22:39Z`, still the same pid with
`RestartCount 0` at `2026-10-10T15:53:18-07:00` = **30.6 min** (recorder line:
`2026-10-10T15:53:18-07:00 0 running 2026-10-10T22:22:39.981443051Z 1607654`).

- `journalctl -k --since '2026-10-10 15:13' | grep -i segfault | grep -c 1607654` -> `0`
  (and `grep -ci 'segfault.*worldserver'` -> `0`; the journal is readable: it shows the
  split-lock lines of the same window).
- `grep -c 'rotation cast verified' logs/worldserver/Bots.log` -> `138`, e.g.
  `Bot 'Raiford' rotation cast verified: spell 1719 landed on 'Raiford' (hp 8507 -> 8507, aura applied); site BotRotationMgr.cpp:5713`
- `rotation cast verification FAILED` -> `93` (the item-323 no-effect reporting, unchanged behaviour).

Short boots: see `## Restart boots` below.

## Restart boots

Boot 2 (pid 1657231) ran only ~30 s and does not count. Boots 3-7 were run by a follow-up pass (worldserver
stop/start, db kept up, binary unchanged, `md5 1671dc95652700ee9f1889b917f922c1`). Segfault count is
`journalctl -k --since <start> | grep -i segfault | grep -c <pid>`; uptime is start to the end sample.

| boot | start (UTC) | host pid | bots online (+20 s / end) | uptime | RestartCount | segfaults |
|---|---|---|---|---|---|---|
| 3 | 22:57:49 | 1672996 | 23 / 23 | 187 s | 0 | 0 |
| 4 | 23:01:01 | 1678362 | 23 / 23 | 153 s | 0 | 0 |
| 5 | 23:03:38 | 1681916 | 23 / 23 | 154 s | 0 | 0 |
| 6 | 23:06:16 | 1684809 | 23 / 23 | 154 s | 0 | 0 |
| 7 | 23:08:54 | 1687426 | 23 / 23 | 153 s | 0 | 0 |

The worldserver reaches "World initialized" about 12-20 s after start, so every boot ran >= 2 min after ready.
Raw: `boots-3-7.log` (see `RAW-WINDOWS.md`).

Raw windows: `RAW-WINDOWS.md` (the pid/RestartCount recorder sampled every 20 s).
