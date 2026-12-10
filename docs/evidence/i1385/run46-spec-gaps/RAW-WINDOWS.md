# Raw windows of run 46 (spec gaps; slice slice-i1385-r46)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run46-spec-gaps/`.

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | d88486a208732f4e7cd94543e0e898ba | every boot's bot events. Dummy window (`../run42-hit-scaling/bot_hit_stat.py ... "Raider's Training Dummy" 1796872420333-1796872593306`, bots `zd`); raid encounter 1 from 1796872631469 (bots `zq`, victim "Nek'zali the Soulcoiler") |
| dummy-boot-Server.log | 336eaf5cf252460051057b04161c6839 | the boot of binary 5e59e21d9e (core fix): the dummy window |
| raid-boot-Server.log | 0ad1ad4058876faacb03b4a0f1a02137 | the boot of binary 4c628ed48c (core fix + evoker rotations): the raid stage and encounter 1 (`BotEncounterReport: encounter 1 ... closed kill after 263.7 s`) |
| raid-boot-Bots.log | ff2d5db419707c74d75f595f0969981c | the slice's Bots.log rotations of the session, oldest first |
