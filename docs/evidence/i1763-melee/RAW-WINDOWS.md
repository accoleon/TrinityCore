# Raw windows (not in the tree)

stacks/evidence-archive-2026-12-12/docs/evidence/i1763-melee/
- bots-events.sqlite (slice i1763m telemetry: encounters 1-3 on rev 3d2598b52c, 4-9 on rev 64c4e5fa87) md5 d7567286082a4a6a4096dc9fee75fd4c
- Server-after-v1.log (rev 3d2598b52c boot: raids a, b = instances i1, i2) md5 4294325448ec6f5a43517f896b830a08
- server-3470-lines-v1.log (its `[3470 t=..]` lines) md5 315f1776014359728195ec9027b79238
- Server-after-v2.log (rev 64c4e5fa87 boot: raids d e f = i12 i13 i14, raids a b re-pulled = i3 i5) md5 ae6026183123343d2ed16e81bd414128
- server-3470-lines-v2.log md5 31e0ad9fed923858d16a7ac82edc2489

Before sets read in place: take 9 = slice i1763t9 logs/worldserver/bots-events.sqlite (MD5 in
$RUNTIME_ROOT/evidence/i1763/take9/MD5.txt); run W = stacks/evidence-archive-2026-12-12/docs/evidence/i1763w/{before,after}/
bots-events.sqlite (md5 in docs/evidence/i1763w-intermission/RAW-WINDOWS.md).

Readers: melee.py <bots-events.sqlite> [encounter ids] (before-melee.txt, after-melee.txt); rim.py <db> <Server.log>
(after-rim.txt); take9-trace.txt and after-fallback-rows.txt are sqlite selects over the databases above.
