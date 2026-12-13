# i1763-enh5: Enhancement (spec 263) in raid finder Nek'zali

Builds (slice i1763enh5, base bots 932d00bf64):

| build | change | kills (encounter id in this slice's event log, bot) |
|---|---|---|
| bd4521edc6 | one Crash Lightning 195592 discharge per hit scaled by running applications; 137041 effect 9 (cooldown by haste) limited to Lava Lash | 1 (Brebroularxa), 2 (Brebroularxb) |
| 890a166e42 + 022c020633 | Surging Elements 382042 proc effect disabled (haste only from Sundering); Thorim's Invocation on Stormstrike and Crash Lightning during Doom Winds / Ascendance | 3 (Brebroularxc), 4 (Brebroularxd) |
| db723bb2e2 | attack totem waits base cast time x owner casting speed (no effect: the totem's own cast stayed 2 s) | 5 (Brebroularxe), 6 (Brebroularxf) |
| baff01aa8c | attack totem casts at the owner's casting speed | 7 (Brebroularxg), 9 (Brebroularxi; encounter 8 is raid g's The Twin Fangs) |

Files:
- `kill-N-spell-mix.txt`: `killmix.py <sqlite> N <bot>` (per-spell damage, M/min, hits/min beside the retail Enhancement
  player of YrXcwT3CxzbGtPQg#1, 156.1 s; rotation casts per minute).
- `kill-N-msw.txt`: `msw.py <sqlite> N <bot>` (Maelstrom Weapon 344179 gains per minute by source from
  encounter_aura.sources, full spends, spender rates).
- `retail-msw.txt`: `retail-msw.py` over the cached Warcraft Logs events of the same retail player (gains attributed to
  the player's events at the same millisecond, stacks at each spend).
- `encounter-N-ref.txt/.json`: `tools/telemetry/telemetry i1763enh5 encounter N --ref [--json]`.
- `enh-fix.check`: the scripts', proc row's and migrations' read-back (`observe i1763enh5 check`).
- `teardown-*.stage`: the `.bots delete` sets run before each worldserver restart so no raid stayed in an instance.
- `enh-solo-target.stage`: the solo staging (from i1763-enh3).
