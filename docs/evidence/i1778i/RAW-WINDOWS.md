# Raw windows (i1778i)

Raw file in the evidence archive `/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-17/docs/evidence/i1778i/`
(the slice's `bots-events.sqlite` as one `.backup`, zstd), taken after the last Twin Fangs kill:

```
0ea645b4a9738bb30c77fce998ba641c  bots-events.sqlite.zst
```

Whole file = the after side (rev 9111a26fed87, raids pa-pj; pull 1 is the first boot's raid, interrupted by the dev-loop
restart and excluded). The before is i1778h's archive (`i1778h/RAW-WINDOWS.md`, md5 67f478e3 window 1797493446587-1797494352718). Regenerate:

```
python3 -I scripts/rend_dispels.py <sqlite> after --since-ms 0 --verbose
python3 -I ../i1778h/scripts/dispel_pulls.py <sqlite> after --since-ms 0
python3 -I scripts/rend_dispels.py <i1778h sqlite> before --since-ms 1797493446587 --until-ms 1797494352718 --verbose
```
