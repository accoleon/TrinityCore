# Raw windows of run 48 (a ranged bot standing still at Nek'zali; slice slice-i1385-r48)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run48-stand-stall/`.

| file | md5 | what |
|---|---|---|
| bots-events.sqlite | e17c8e72276e76236eaeed879755d464 | every boot's bot events (one file across boots): encounters 1-8 (`encounter move` rows from binary a08ad14e80 on) |
| Server-diagnostic-boot.log | 3a5151f01b7f1df432b54160953f1bc7 | Server.log of the diagnostic boot (a08ad14e80 built from the uncommitted diagnostic, banner ec9195923585): encounter 1 |
| Bots-diagnostic-boot.log | cf21cff6c59175bcf86b2c87d4dbbe71 | Bots.log of the same boot |
| Server.log.2026-12-10_03-32-44 | a8d727b2853d652b0c5bd49378a37dec | boot of a08ad14e80 with the uncommitted rim-point fix (no pull) |
| Server.log.2026-12-10_03-40-00 | 75cc873a2eb30557aea4b8b2d9e230da | boot of 3fc3cf4fa5: encounters 2, 3 and part of 4 |
| Server.log.2026-12-10_03-49-21 | 87e4159690abec6bfe6667fab8d73026 | the same boot, rotated |
| Server.log.2026-12-10_04-00-59 | 774d6549f2ddc205957bd6eb8a45c77a | the same boot, rotated (encounter 4's end) |
| Server.log.2026-12-10_04-01-26 | e88b397e2672240ff2cc4772a30cfd5d | boot of the uncommitted side memory (no pull) |
| Server.log.2026-12-10_04-01-54 | 0c78b4973ba8eeea71180dc471530bc4 | short boot before the 50dfbfc2c6 one (no pull) |
| Server-final-boot.log | af48f03a7d3e2599c72c34b0a4d03672 | boot of 50dfbfc2c6: encounters 5-8 |
| Bots.log.2026-12-10_03-32-44 | 56581d9706909e25a4c54d3f39580b25 | Bots.log rotations of the same boots, by the same stamps |
| Bots.log.2026-12-10_03-40-00 | 7a6f1127ccac67cddb4604d0a77bf1c4 | |
| Bots.log.2026-12-10_03-49-21 | d31c0e1daedeb0957665273ce5ca9eb6 | |
| Bots.log.2026-12-10_04-00-59 | d08396fb543a241648572bf401b32aea | |
| Bots.log.2026-12-10_04-01-26 | 8f78ab548dff30882bef843276cd92f9 | |
| Bots.log.2026-12-10_04-01-54 | b0f6bc0abdcda769ea9ae6af86182e07 | |
| Bots-final-boot.log | 6c07e6376e77c7e33aac32a7409fba74 | the final boot's current Bots.log |
| stage-qd.out | 676ef6d8c9a232f82e1534ca96480488 | `./stack.sh stage` of `wing1-qd.stage`: 516/516 ok |
| stage-qf.out | 028fb69b676166c77be7c90f0bf14246 | `wing1-qf.stage`: 516/516 ok |
| stage-qg.out | ab11eb68f7cf37f940a2c6bd9fc549a2 | `wing1-qg.stage`: 516/516 ok |
| stage-qh.out | e29aaa3b7648cd52c4e38aa9d00b78aa | `wing1-qh.stage`: 516/516 ok |
