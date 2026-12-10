# Raw windows of run 40 (Retribution paladin, Arms warrior, 12.1 class sets; slice i1385ra)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run40-retribution-arms/`.

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | d89b2185a70f2b095bf6e2fd3225dca6 | every boot's bot events: the dummy windows (`dummy_mix.py`) and the encounter report tables (encounters 1-5) |
| boot-wipe-Server.log | e2f2887560098766a4d9ee2b5084e541 | binary ed1e3405ef, the `ga` raid: encounter 1 (wipe 9:10) and 2 (ended by the restart) |
| boot-logout-crash-Server.log | 5d82d2e3a8f32d597c510e0d14380c3d | binary 2af27dd5d9+ (b05ccb60a7's tree): the boot that died in `Unit::RemoveFromWorld` under `BotMgr::LogoutBot` while the stage file logged the `gc` roster out of its raid instance |
| boot-kill-Server.log | f221d4a84965edca0578073c26f00208 | the same binary, the `gd` raid: encounter 5, Nek'zali kill in 349.3 s, the class set and Master of Warfare trace lines |
| boot-kill-Bots.log | 4f232a9633f62fb434f66651e172d2bb | that boot's bot lines |
| boot-verify-Server.log | 584b25b8f633cad2a2d0c84f5e90c88d | binary c4792eeac8: `class-set-procs.check.out`, `dummy-after-arbiter.txt` |
