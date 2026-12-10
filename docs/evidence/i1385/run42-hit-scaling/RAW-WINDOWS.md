# Raw windows of run 42 (hit scaling; slice slice-i1385-r42)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run42-hit-scaling/`.

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | 26387caa8125d00a4dd01eda74bd13d1 | every boot's bot events. Dummy windows (`bot_hit_stat.py ... "Raider's Training Dummy" <window>`): before the fix `0-1796867280000` (`hd`), after `1796867314773-1796868554141` (`hf`, Hero track `hh`). Raid: encounter 1 (`hs`, from 1796867681774), encounter 2 (`hq`, from 1796869000000) |
| raid-boot-Server.log | 2b69d9ad5df9697bff17d7eddda2d3da | the boot of binary b449854c4e (built with `--force` at the fix commit): dummy after/Hero windows, encounters 1 and 2 |
| raid-boot-Bots.log | 9a6545b9d84e04f3d426d403f9f37f1c | the slice's Bots.log rotations of the session, oldest first |
