# i1763x raw windows

Archived outside the tree under `stacks/evidence-archive-2026-12-12/docs/evidence/i1763x/`, cited by path + md5.

| name | archived path | md5 | lines | bytes |
|---|---|---|---|---|
| stage-control-d.out | stacks/evidence-archive-2026-12-12/docs/evidence/i1763x/stage-control-d.out | 7c04c49aea11b01520b15afa07c42da2 | 33 | 5150 |
| stage-finder-role-g.out | stacks/evidence-archive-2026-12-12/docs/evidence/i1763x/stage-finder-role-g.out | faf11cddc78ae4255493bb3d7a660cb5 | 32 | 4710 |
| bots-log-staged-and-hororrg.log | stacks/evidence-archive-2026-12-12/docs/evidence/i1763x/bots-log-staged-and-hororrg.log | 06509169d9c1abd58ee9c90ce2c7dfdf | 85 | 21067 |
| server-log-encounter-1.log | stacks/evidence-archive-2026-12-12/docs/evidence/i1763x/server-log-encounter-1.log | 8c73b2f7d04b397a918f274227d458fa | 2 | 399 |
| bots-events.sqlite | stacks/evidence-archive-2026-12-12/docs/evidence/i1763x/bots-events.sqlite | 58992dc1fb21bd80d443909a3d2b79af | - | 50769920 |

- stage-control-d.out: the stage run of `nekzali-control.stage` with suffix d (exit 1: the raid line refused by the role check).
- stage-finder-role-g.out: the stage run of `nekzali-finder-role.stage` with suffix g (exit 0, 177/177 lines ok).
- bots-log-staged-and-hororrg.log: Bots.log since boot, the `Staged group` lines and every `Bot 'Hororrg'` line.
- server-log-encounter-1.log: Server.log, the encounter 1 open and close lines.
- bots-events.sqlite: the slice's bot event log (sqlite `.backup`); run 2 is the boot of these tests.

Tree files of the set (md5 at commit):

```
87cd2e4b42dffdd15827f860049962d7  encounter-1-ref.json
cfbebf8d92456fbe09fd39c04edd4be5  encounter-1-ref.txt
9412bce5a80b7c474b8bde3d92376790  encounter-1-roles.txt
cdd1369f9e480e17f73323dfbf620a0c  finder-role.check
1b64b8381e25dbdca96d0f7885764346  finder-role.check.out
161c14da4de593154b60e6560bd038ae  lfg-roles-g.txt
75d133e9c6783b8c83c1c818bff59648  nekzali-control.stage
ed8b3729ef648f585189c6a4674c4d94  nekzali-finder-role.stage
```
