# Item 509 - kill credit index (slice-killcredit)

Change: GetKillCreditCreatures no longer runs `SELECT entry FROM creature_template WHERE KillCredit1 = X OR KillCredit2 = X`;
it reads GetKillCreditIndex() (built once from sObjectMgr->GetCreatureTemplates(), KillCredit[0..MAX_KILL_CREDIT), sorted unique)
and its per-credit cache sits behind a std::mutex (index built before the lock; GetPhasedSpawnInfo has its own mutex and never
calls back, so no deadlock). SyncKillCredit / sync_db_kill_credit removed from BotPerf.

## Equivalence (slice world DB before the change vs index log, throwaway log removed before commit)
- 43024: DB 669,670,672,781,782,783,784,1059,42858 == index 669,670,672,781,782,783,784,1059,42858
- 43754: DB 212,889,891,892,1251,1487 == index 212,889,891,892,1251,1487
- 44032: DB 3,210,570,604,948 == index 3,210,570,604,948
- Boot line, once: "Bot kill credit index built: 2800 credit entries in 8236 us"

## Soak (Bot.Perf.Enable=1, 150 bots rostered/online at start, ~18 min uptime)
- BOTPERF rows named sync_db_kill_credit: 0
- ERROR lines: 600, all startup/data kinds (areatrigger props, VMAP, unknown spell, perks program); 0 ASSERT, 0 segfault; RestartCount 0
- quest_update_bot per 60 s window (bots online at the window, p99_us, max_us):
  - bots=100 calls=571825 p99_us=128 max_us=69399
  - bots=94 calls=566992 p99_us=128 max_us=2081
  - bots=79 calls=522531 p99_us=128 max_us=2001
  - bots=74 calls=452013 p99_us=128 max_us=1596
  - bots=72 calls=431604 p99_us=128 max_us=2335
  - bots=71 calls=420656 p99_us=64 max_us=1707
  - bots=65 calls=392993 p99_us=128 max_us=3473
  - bots=60 calls=368804 p99_us=128 max_us=1738
  - bots=57 calls=334170 p99_us=128 max_us=1553
  - bots=51 calls=316551 p99_us=128 max_us=1315
  - bots=50 calls=293762 p99_us=128 max_us=1788
  - bots=49 calls=287751 p99_us=128 max_us=1674
  - bots=48 calls=285267 p99_us=64 max_us=1642
  - bots=48 calls=283488 p99_us=128 max_us=720
  - bots=48 calls=280690 p99_us=64 max_us=1509
  - bots=45 calls=273454 p99_us=128 max_us=943
  - bots=46 calls=273767 p99_us=128 max_us=1428
  - bots=46 calls=270693 p99_us=128 max_us=1434
- Baseline n150 (perf-509-scale/n150.txt, 150 bots): p99=64 us, max 47-138 ms per window.

## Caveat: the 150-bot population did not hold for 15 min
Online fell 150 -> ~46 over the run. bots-events.sqlite: 282 non-shutdown Pool.logout rows (step_relog 140, step_stopped 100,
route_stopped 42) vs fewer re-logins; e.g. guid 146 logged out step_stopped at 22:38:14 and was never logged in again.
The logout source is BotQuestMgr.cpp:5094/7514 (_pendingLogouts), unrelated to kill credit; the n150 baseline sampled only 6 min
and did not reach it. Max in the later windows (<=3.5 ms) therefore comes from fewer bots and is not comparable to the baseline;
only the first window (100 bots, max 69 ms, p99 128 us) is at load.
