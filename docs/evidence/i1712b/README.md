# item 1712: The Twin Fangs 3421 raid finder, raid damage

Stage: `twin-fangs.stage` (= docs/reference/wcl/3421-raid-finder-twin-fangs-9YMvchz32nfwg7qX-6.stage), four concurrent copies
per wave by `--suffix`, fresh roster each wave, auto strategy. Default reference vNkXcCVTYx2p8BZD#1 (`*-ref.txt`),
9YMvchz32nfwg7qX#6 beside it (`*-ref-9YMv.txt`).

| set | build | encounters | rosters |
|---|---|---|---|
| `before/` | e6a34f09e2 (bots tip) | 1-4 | ba bb bc bd |
| `after/` | d54ca47eb6 (boss split + cleave spot) | 5-8 | ab ac ad ae |
| `after2/` | f44efc565a (+ cleave spot out of front arcs) | 9-12 | af ag ah ai |

- `twin_split.py`: damage per twin per bot, share of twin damage on spells landing on both twins within 1 s, bot distance
  to each twin centre and their midpoint. `twin-split.txt` (before and after), `twin-split-after2.txt`.
- `compare-1-5.txt`: `telemetry encounter 1,5 --compare`.
- `unit-tests.txt`: [bottarget] (two new cases), [botposition], whole suite.
- `RAW-WINDOWS.md`.

Rebased onto bots 5d9d914d03 (twins' melee, Spittle/Clotted Bolt, Hatchlings behind the twins removed), focus kept on the
first engaged boss (4e92424db1): `rebased/` encounters 13-14 Nek'zali 3470 (stage `nekzali.stage`, rosters na nb; orders in
`rebased/nekzali-orders.txt`), 15-16 Twin Fangs (aj ak). `twin-split-rebased.txt`, `tank-range.txt` (`tank_range.py`: each
tank's time beyond 30.8 yd of the twin it last swung at), `unit-tests-rebased.txt`.
