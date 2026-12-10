# Raw windows (archived outside the tree)

| file | md5 | what |
|---|---|---|
| `stacks/evidence-archive-2026-12-10/docs/evidence/i1716/dummy-windows-events.sqlite` | 46398e2831d092316e36fdf5b7acdc7a | the slice's `bots-events.sqlite` rows of the nine dummy bots (guids 100-108) from 1796910969070 (the first full window) on, tables `event` and `bot`; `scripts/dummy.py` reads it as it reads the slice's file |
| `stacks/evidence-archive-2026-12-10/docs/evidence/i1716/wcl-cache.tgz` | 57321e36a49bd309a28c1d42092a2893 | the Warcraft Logs v2 responses `scripts/wclspec.py`, `wclraid.py`, `wclprimary.py`, `wclhits.py` read (`i1716-wcl/<sha256>.json`, no credentials) |

Windows (epoch ms, 180 s from each bot's first dummy hit): `dummy-before.txt` 1796910969070, `dummy-after-survival.txt`
1796911459643, `dummy-after.txt` 1796912153446.
