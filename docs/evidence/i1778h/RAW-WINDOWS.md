# Raw windows (i1778h)

Raw files are in the evidence archive `/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-17/docs/evidence/i1778h/`
(the slice's `bots-events.sqlite` as one `.backup`, zstd; its `Server.log`), taken after the last after2 pull.

```
67f478e320fbfa0b6518864e39580b2e  bots-events.sqlite.zst
ac99de95027466c093f8d0c286f17ded  Server.log
```

Windows (ms since epoch): before 1797493446587-1797494352718 (fb96f23bef), after 1797494352718-1797494956840
(a90c3624e3), after2 from 1797494956840 (a90c3624e3). Regenerate (from the decompressed sqlite):

```
python3 -I scripts/dispel_pulls.py <sqlite> before --since-ms 1797493446587 --until-ms 1797494352718
python3 -I scripts/dispel_pulls.py <sqlite> after  --since-ms 1797494352718 --until-ms 1797494956840
python3 -I scripts/dispel_pulls.py <sqlite> after2 --since-ms 1797494956840
python3 -I scripts/poison_bolt.py <sqlite> before=1797493446587:1797494352718 after=1797494352718:1797494956840 after2=1797494956840:1797499999999
python3 -I scripts/ref_dispels.py reference
```
