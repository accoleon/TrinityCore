# Raw windows (i1778a)

Raw files are in the evidence archive `/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-12/docs/evidence/i1778a/<run>/`. Each `<run>/pulls.txt` regenerates from the cut sqlite with `python3 -I docs/evidence/i1778a/scripts/dispel_pulls.py /home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-12/docs/evidence/i1778a/<run>/bots-events.sqlite <run> --since-ms <start>`.

```
c9c137073549d77d55e6ba31c3874f02  before-obs/bots-events.sqlite
59b222507b99f9895aa6a4f18fe82114  before-obs/Server.log
7fcbb475dafd0f2fc3712e7b62c7a65e  before-obs-repeat/bots-events.sqlite
cba5920068edc9dbbcf8f58b8badb5ca  before-obs-repeat/Server.log
a749ca687792525480758e99fc9dbe43  after/bots-events.sqlite
524ea992137a7778f9f1ccd11f2940f1  after/Server.log
9f57ea2ef2948c4cd829957ad2205d17  after3/bots-events.sqlite
318ceafd538d432805dba51c56b234fa  after3/Server.log
d9824c3bfb8eb58bcb0e93aba36c1dd5  after4/bots-events.sqlite
bbe6c1edfad262ea2d5a74979d28d186  after4/Server.log
cc571120e4a38bc6482a7b3bb0fdc95e  after5/bots-events.sqlite
76f123583711c9ce3765789d67f025e9  after5/Server.log
```

Start (ms since epoch) per run: before-obs 1797136911810, before-obs-repeat 1797139502490, after (da000b336f) 1797138020101, after3 (da000b336f) 1797138803276, after4 (fixes, 8 commits: a81b4174fe) 1797140600605, after5 (same binary) 1797141186494.
before-obs-run1 (an obs build with a per-effect application-id defect) is not evidence and has been removed from the tree.
