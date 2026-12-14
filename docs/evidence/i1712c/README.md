# item 1712: The Twin Fangs (3421) raid finder abilities against the reference kills

Stage: `docs/reference/wcl/3421-raid-finder-twin-fangs.stage` composed three times (`stage-library compose`), three
concurrent raids per side, fresh roster per wave (names respelled per wave), `cleared 3470`, auto strategy.

| set | build | encounters | kill s |
|---|---|---|---|
| `before/` | e6a34f09e2 (bots tip) | 1-3 | 243.5, 264.1, 238.1 |
| `after/` | af4566adf8 (globules, venom per stack, Stone Breaker fallback, Coiling Ichor 7 + Congealed Gore, swing 2.75 s, lances) | 4-6 | 253.0, 263.0, 300.1 |
| `after2/` | 2c04a1c364 (+ raid finder DamageModifier 33, the two Hatchlings behind the twins removed) | 7-9 | 253.0, 277.4, 254.0 |

- `encounter-N-ref.txt/.json`: `telemetry encounter N --ref` against the default reference vNkXcCVTYx2p8BZD#1;
  `before/encounter-N-ref-9YMv.*` against 9YMvchz32nfwg7qX#6.
- `boss-casts.txt` (`casts.py`): every boss-script cast line per pull, time from the pull (cast begin for spells with a cast time).
- `setup.check`: the slice world DB carries the migration.
- `RAW-WINDOWS.md`.
