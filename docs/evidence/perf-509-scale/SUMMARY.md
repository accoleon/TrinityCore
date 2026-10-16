# Item 509 scaling curve (slice perfscale509, bots tip 1fc58d719c)

Counts reached: 150, 304, 468. 500/1000/2000 NOT reached (see Limits). Medians over 6 BOTPERF windows (60 s) per count;
raw in `n150.txt`, `n304.txt`, `n468.txt` (BOTPERF lines + per-minute `server info`, `docker stats`, `top -H`);
login storms in `storm-n500-attempt1.txt` (->304) and `storm-n468.txt`.

| N online | windows | quest_update_bot calls/s | mean us | p99 us | core % | bot_mgr_update calls/s | mean us | p99 us | core % | worst max_us (timer) | cache_mutex_wait p99/max us | Update diff med/max ms | container CPU % med | MEM GiB |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 150 | 6 | 13423 | 2.3 | 64 | 3.02 | 645 | 20.3 | 128 | 1.31 | 137601 (quest_update_bot) | 2 / 3129 | 1 / 2 | 119 | 24.4-24.6 |
| 304 | 6 | 27807 | 1.8 | 32 | 4.95 | 494 | 48.4 | 256 | 2.36 | 228485 (quest_update_bot) | 2 / 10397 | 1 / 1 | 132 | 25.8-27.8 |
| 468 | 6 | 41613 | 1.4 | 32 | 5.87 | 384 | 86.3 | 512 | 3.32 | 130249 (quest_update_bot) | 2 / 2312 | 1 / 14 | 148 | 25.5-27.4 |

| sync_db_* timer (median over windows that had calls) | N=150 | N=304 | N=468 |
|---|---|---|---|
| sync_db_kill_credit mean us / max us (windows with calls) | 27329 / 32219 (4) | 26520 / 82642 (3) | 25867 / 26493 (1) |
| sync_db_phased_spawn_count mean us / max us (windows) | 514 / 1232 (6) | 666 / 9512 (6) | 454 / 603 (6) |
| sync_db_phased_spawn_phases mean us / max us (windows) | 64 / 87 (1) | 214 / 1166 (1) | 57 / 84 (1) |

Login storm: 150 from empty boot ~3 min (150 online at uptime 3m16s; creation of 150 bots included). 150->304: 176 s to 304
(plateau, +55 s grace). 304->468: ~220 s, 164 more created. Each creation is synchronous at startup (BotPoolMgr::EnsureMinimumRoster).
Memory at 150 bots is already 24 GiB (static framework indexes dominate: ~+1-3 GiB for +318 bots).

## Growth
- Linear: quest_update_bot calls/s (~89/bot/s) and its core% (~1.25% of a core per 100 bots); bot count; MEM (slowly, ~+4-9 MiB/bot).
- Faster than linear: `bot_mgr_update` mean us (20 -> 48 -> 86 for 150/304/468 = ~quadratic per call; calls/s falls 645->494->384 because the
  scheduling tick stretches), core% 1.3 -> 2.4 -> 3.3 (still ~linear in total as calls drop).
- Rare stalls (not scaling-clean): quest_update_bot max 130-228 ms and bot_mgr_update max 17-26 ms in single windows at every N; the
  sync_db_kill_credit ~26 ms (blocking DB call on map thread) is flat per call, 82 ms worst at 304.
- First sign of saturation: none by the brief's criteria. Update time diff median 1 ms; max 14 ms at 468. Container CPU 119->148% (map threads ~25-30% each in top -H); no pegged thread, no crash.
- Extrapolation to 5000 (labelled extrapolation): quest_update_bot ~5000 x 89 = ~445k calls/s, ~63% of one core; bot_mgr_update mean ~ quadratic -> ~1 ms/call, would approach several % of a core; update diff likely still < 50 ms unless stalls compound. Needs measuring.

## Limits (counts not reached)
- 500/1000/2000 unreachable by config only: pool creation uses `Bot.Test.Race/Gender` (fixed, Human/Class 1) and runs out of NameGen names:
  Bots.log `Bot pool cannot reach Bot.AutoLogin.Min = 500: no free random name for race 1 gender 0` at 304 online (~164 + 140 names per race/gender);
  switching `Bot.Test.Gender=1` gave 164 more and stopped at 468 online for the same reason. Each further step needs another race/gender
  pair and a restart (~4 min each) - ~10 more restarts for 2000, beyond the 50-minute cap. No code change was made.
- `Bot.AutoLogin.CoverCombinations=1` covered 136/136 Alliance combos at 164 roster entries first.
- Recommendation for a follow-up: rotate `Bot.Test.Race` across races in a scripted restart loop, or an item to make EnsureMinimumRoster cycle race/gender when names run out.
- All bots are class 1 (warrior) beyond the first 136 combos, so rotation load past 136 is not class-diverse.
