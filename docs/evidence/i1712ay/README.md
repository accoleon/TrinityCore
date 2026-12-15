# Item 1712: The Twin Fangs (3421, raid finder) positioning rows of i1712ax

Slice `i1712ay`. Each wave: `stage-library compose` of `3421-raid-finder-twin-fangs.stage`,
`3421-raid-finder-twin-fangs-YrXcwT3CxzbGtPQg-6.stage`, `3421-raid-finder-twin-fangs.stage` (three concurrent raids,
`worldstate 31740 5`). The YrXc raid (Rilaglou/Haethal) is read against its own reference; the others against vNkX.

| wave | build | encounters (raid) |
|---|---|---|
| before | 9c73ec3868 (bots tip, with i1712av's cleave spot liquid skip) | 1 vNkX, 2 vNkX, 3 YrXc |
| after | 3cf33259c1 | 4 vNkX, 5 vNkX, 6 YrXc |

Files: `before-pullN` / `after-pullN` `.txt|.json` (`telemetry encounter N --ref`), `pulls-summary.txt`,
`venom_ticks.py` (Deadly Venom ticks per role and per episode with the move events before it), `boss-lines.txt`
(Spittle, Clotted Bolt, Stone Breaker hits and shatters per instance), `after.check`, `RAW-WINDOWS.md`.
