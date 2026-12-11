# Raw windows for item 1716 round 5 (slice i1716i)

Archived under `/home/accoleon/wowmidnight-runtime/stacks/evidence-archive-2026-12-10/docs/evidence/i1716i`.
The slice's telemetry file `stacks/active/i1716i/logs/worldserver/bots-events.sqlite` holds every pull's rows
(encounters 1, 2, 3 in `telemetry i1716i encounters`).

| file | md5 | what |
|---|---|---|
| Server.log.pull1 | e8381aa8da69005eefe18dc07112fd6e | boot with the first build: trash windows 1-3, pull 1 boss windows 4-7 |
| Server.log.pull3 | 4410d294a0b5d362f25e230d197e5f29 | final build: trash window 1, pull 3 boss windows 2-5 |
| Bots.log.pull3 | b985054dd468e5f8423bc9ddf5d80b97 | final build boot |
| Server.log.crashloop-2026-12-11_00-04-22 | 596cfa3773d017b985f490626d5e62a3 | one restart of the crash loop on a broken SQL edit; pull 2's Server.log was lost to that loop's rotation |

`form-windows.py <bot> <Server.log>` prints each Void Metamorphosis window: length, souls harvested in the form and
soul fragments by source (`form-windows-pull1.txt`, `form-windows-pull3.txt`).
