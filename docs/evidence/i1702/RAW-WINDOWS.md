# Raw windows for this set

The raw logs stay outside the tree, under `stacks/evidence-archive-2026-12-10/docs/evidence/i1702/`.

| file | md5 | what it covers |
|---|---|---|
| Server-boot1-pulls-1-3.log | 43adea8b8899f35036f42da6d1dade2d | Server.log of the first boot: pa/pb pulls of Entombed Sentinels and The Lost Explorers before the faction and arena fixes (telemetry encounters 1-3) |
| Bots-boot1.log | 940cb76bd86189c5e3a94bafa5edab69 | Bots.log of the first boot |
| Server-boot2-pulls-4-7.log | 5d2c7295cce8243ebfd6f6abb9818adb | Server.log of the second boot: fresh pc/pd pulls of Entombed Sentinels, The Lost Explorers and Sszorak (encounters 4-6), the pc party's fall on the way to Vashnik |
| Bots-boot2.log | e011a042c0cda1a1f552f03c962860a2 | Bots.log of the second boot |
| Server-boot3-pulls-8-10.log | 80d23710c92e374c300fccd8dc6aab76 | Server.log of the third boot (16 yd walk-outs): fresh pe/pf pulls of Entombed Sentinels, The Lost Explorers and Sszorak (encounters 8-10), the pe party's Deadly Venom liquid loop on the way to Vashnik |
| Server-boot4-pull-12.log | a30fbcac63d3577fe4c59e9e52655234 | Server.log of the fourth boot (wing 3317 alone): fresh pg pull of Entombed Sentinels (encounter 12), the pg leader stopped at the Deadly Venom liquid on the way to Vashnik |

The per-bot events are in the slice's `logs/worldserver/bots-events.sqlite` (read with `tools/telemetry/telemetry i1702`).
