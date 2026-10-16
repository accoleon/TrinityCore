# Item 573 run 2 - 500-bot LFG soak (stress573b)

Verdict: NOT ACCEPTED on one criterion only. 0 restarts, 0 coredumps, 0 segfaults, 0 ASSERTION FAILED, 0 FreezeDetector over
13:28:00-13:50 PDT (~22 min, MapUpdate.Threads=4, 504 bots at level 40, 2 more minutes of phase 1 before). All three fixes
(577 TeleportTo, 578 channel lock, 566 MMapData mutex) were in the tree; no AcknowledgeTeleport stopgap. But map 1458
(Neltharion's Lair, LFG 1206) never reached >=10 instances: it sat at 5 instances / 2-3 populated (10 players) the whole run.
The other three maps held >=10 populated instances for the whole soak after ramp (2520: 37-40, 1477: 25-39, 2521: 10-22 populated).

## Harness
- tree commits: 7aa01ca2f1 + 86ac4f23ff (cherry-picks of cb890b10d6, 57f1047f13), be5ef95818 `.bots dungeon count`
  (BotCommands.cpp HandleBotsDungeonCommand: walks sMapMgr->DoForAllMaps for 2520/2521/1477/1458, prints
  `map <id>: <n> instances, <p> players (<k> populated)`; answers in <1 s with 500 bots - the monitor got it every 60 s).
- Config: slice bots.conf AutoLogin 500/500, Test.Race=4/Class=5/Gender=1 cycling (run 1), DungeonId `2362 2361 1193 1206`,
  QueueWithoutPlayer=1; worldserver.conf MapUpdate.Threads=4. 504 characters, all set to level 40 by SQL while the worldserver
  was stopped (classes: 207 warrior, 183 priest, rest mixed).
- Phase 1 (PartiesPerDungeon=25, 13:18-13:27): 2520 37 inst/180 pl, 2521 up to 60 inst (26 populated), 1477 25 inst, 1458 4 inst.
  Restarted (docker restart, RestartCount unaffected) with PartiesPerDungeon=14 hoping to feed 1206; phase 2 (13:28-13:50) behaved the same.
- Why 1206 starves (unproven): it is last in the DungeonId list, earlier dungeons take the tank/healer slots; the log shows bots
  queued for 1206 with `No compatible dungeons` against bots queued for 2361. Likely a role-pool starvation of the harness quota, not a core bug.
  Next run: rotate the dungeon order per refill or reserve tank/healer slots per dungeon.

## Measurements
- Update time diff (server info): 1 ms median, spikes 10-12 ms; ramp 8 ms. (timeline.txt)
- Peak worldserver RSS: 18.16 GB (phase 2); steady 15-17 GB.
- perf (non-root, `-e task-clock -F 199 -p <pid>`; only that event opens: perf_event_paranoid=2 so no kernel samples, no -g,
  ptrace_scope=1 blocked gdb entirely, sudo needs a password). 120 s flat profile at 37/25/39 populated instances:
  libc pthread_mutex_lock 0.63% (phase 1: 0.55%), all symbols matching mutex 0.96%, "lock" 2.06%, MMAP::MMapManager functions
  0.06% (phase 1: 0.05%). dso split: worldserver 86%, libstdc++ 10.6% (mostly std::_Rb_tree_increment 9%), libc 2.9%.
  Caveat: worldserver symbol names in perf-top.txt come from nm vs PIE offsets and may be shifted; the libc/libstdc++ names are exact.
  Kernel futex wait time (blocked threads) is NOT visible with user-only sampling; threadstate.txt (6 samples of
  /proc/<pid>/task/*/wchan) shows 13-15 of 21 threads in futex_wait (includes idle pool threads), 3-4 running.
- Timeline: timeline.txt (phase 2, 1 row per ~62 s), timeline-phase1-parties25.txt. Raw perf data + Server logs in the archive (RAW-WINDOWS.md).
