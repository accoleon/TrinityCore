# item 501 - Alliance race/class bot pool

- SQL: sql/updates/world/master/2026_10_13_01_world_void_elf_demon_hunter_create_info.sql (race 29 class 12 copied from race 4 class 12: playercreateinfo, _action, _item (0 rows), plus cast_spell 196030 mask 1<<28). Applied via the updater (`updates` row read back).
- C++: BotPoolMgr::AlliancePairs/GetCoverage/EnsureMinimumRoster (Bot.AutoLogin.CoverCombinations); `.bots coverage` in BotCommands.cpp. Pandaren (race 25) has no NameGen rows -> names borrowed from ChrRaces.NeutralRaceID.
- Conf: Bot.AutoLogin.CoverCombinations documented in configs/bots.d/bots.conf (slice copy; the root conf is the orchestrator's). worldserver.conf.dist carries no Bot.* keys.
- Acceptance run (Min 136 / Max 140): Bots.log "Bot pool covers 136/136 Alliance race/class combination(s)"; `.bots list`: 140 online, 164 rostered; 137 distinct race/class pairs in roster (136 + 1 pre-existing test bot); RestartCount 0 after ~5 min; docker stats worldserver CPU 40.9%, 16.5 GiB.
- Start maps of the 164 roster bots (characters.map): 0:54, 1:10, 2694:9, 2739:9, 530:9, 2081:9, 1643:9, 654:8, 1860:8, 2268:7, 1865:7, 2297:6, 2785:6, 609:6, 1481:2, others 1 each. Logging in worked for all 140 online; questing quality not assessed.
- First run created only 127/136 (Pandaren name failure) - fixed with the neutral-race name fallback.
- Not exercised: world update-diff lines (none found in Server.log at this log level), long-run stability beyond 5 min.
