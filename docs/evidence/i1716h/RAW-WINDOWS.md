# Raw windows for item 1716 round 5 (slice i1716h)

Archived under `/home/accoleon/wowmidnight-runtime/stacks/evidence-archive-2026-12-10/docs/evidence/i1716h`
(copied at 16:02 PST after pull 2; the worldserver boot of 15:42 PST holds encounter 2, the boot of 15:24 PST encounter 1 -
both in the telemetry file below).

| file | md5 |
|---|---|
| Server.log | c3a0dabdcbde87a88f3f7e72421404d2 |
| Bots.log | bda36d830864700600f0f1e2c2835bde |
| bots-events.sqlite | f7385fb971ddf3c1c4da032a5e6a82d2 |

Encounter 1 (pull 1, before: rev 629204fce3, roster suffix b) and encounter 2 (pull 2, after: rev 63c7693bc2, roster suffix c).

## Pulls 3-6 (encounters 3-6 of the bots-events DB, plus the 16:36:51 PST worldserver segfault)

Archive: `/home/accoleon/wowmidnight-runtime/stacks/evidence-archive-2026-12-10/docs/evidence/i1716h/final/`

| file | md5 | covers |
|---|---|---|
| bots-events.sqlite | 484c6416f0946ce75add12be2e01ce97 | encounters 1-6 (pulls 1-6), all spellhit/cast events |
| Server.log.2026-12-11_00-37-07 | 2b2ed5ea8e031ceaaf11a75a7583b9e3 | boot of rev 59785e503e7b through pull 5 up to the segfault |
| Server.log | f7e7cfb7bf7cd8ff07f317c218b8cc69 | the restart after the segfault, pull 6 |
| Bots.log.2026-12-11_00-15-21 | aeb6b80a021d9119f87f2f226edaf251 | pull 3 (rev 560a484fdf) |
| Bots.log.2026-12-11_00-25-39 | ba53d7f2daa505aa6bb47eeb4496a1c1 | pull 4 (rev ac96a809b3) |
| Bots.log.2026-12-11_00-37-07 | f926a9714cf2a9949448d19f130d4905 | pull 5 (rev 59785e503e) |
| Bots.log | df6bcfab19c49a61e4e0747a3f13e28e | pull 6 (rev 59785e503e) |
| kernel-segfault.txt | 85e3d3da0589fffb01685becb962a474 | the kernel line: worldserver segfault at e78, Unit::GetAuraApplication with a null Unit |
