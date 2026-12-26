# i1903ri-ready: raw windows

The wave: twelve parties at +21 from the entrance to second 620, binary `14390d3e90ec`. Raw files in `/home/accoleon/wowmidnight-runtime/evidence/i1903ri-ready/wave/`; `play.log` beside it.

| md5 | file |
|---|---|
| `736e4bd37ca025fbaaf26c1160e6e253` | `bots-events.sqlite.zst` |
| `88a7e19d98b8ea27625ef9a7a36ed95b` | `Bots.log.zst` |
| `86026e4ed242c31d4e140f041a53b0ce` | `Server.log.zst` |
| `bdb4cadbe5525c843f0c2ffd76d05516` | `DBErrors.log.zst` |

`readers/`: `logs.py` (the stored logs), `ready.py` (every death with what stood ready), `reasons.py` (why it was not cast), `presses.py` (presses a minute, health at the press), `side.py` (deaths of the sets that ran at the same time), `sacrifice.py` (a paladin's deaths under its own Blessing of Sacrifice), `stage.py` (writes `set.stage`).
`tables/*-before*` are the older archives, `tables/*-after*` this wave. `offline-tests.txt`, `tidy.txt` and `sql-check.txt` are the checks before the keys.
