# Raw windows

One wave of 18 keys at +20 (five logged parties and the blood party, three keys each) on f3dd5a22a739, played to second 300. Run 4 of the archive is the set.

| file | md5 |
|---|---|
| `/home/accoleon/wowmidnight-runtime/evidence/i1903nh/bots-events.sqlite.zst` | 0dd16f8157567cf8802d03b56e7b5d04 |
| `/home/accoleon/wowmidnight-runtime/evidence/i1903nh/Bots.log.zst` | cf2749c5ce482940ec2884c05daae46b |
| `/home/accoleon/wowmidnight-runtime/evidence/i1903nh/Server.log.zst` | d183f870390ce9ba287307e804efc8fe |
| `/home/accoleon/wowmidnight-runtime/evidence/i1903nh/DBErrors.log.zst` | af74f38639cb40bb468cf4e15d4d7cc3 |
| `/home/accoleon/wowmidnight-runtime/evidence/i1903nh/six.stage` | 86c7f45b7ac0f4d7338533227c1e2023 |

The readers (`*.py`) read copies in `/tmp/nh`: `ne.sqlite` (i1903ne, run 2), `nd.sqlite` (i1903nd, run 3), unpacked from their archives; `logs.py` and what uses it run with `uv run --with click`.
