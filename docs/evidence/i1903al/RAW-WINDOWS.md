# i1903al raw data (outside the tree)

| what | path | md5 |
|---|---|---|
| per-run enemy unit dump of all 54 runs (first combat, first own position, casts, armor sample; `recon.py dump`) | `$RUNTIME_ROOT/evidence/i1903al/units-all.json.zst` | `817388669b054fbe5736f23362e1dbb8` |
| Warcraft Logs responses (fights, masterData, enemy casts with resources, enemy damage done, interrupts, damage taken by enemies with resources, the melee armor sample) | `$RUNTIME_ROOT/cache/warcraftlogs/` (query-hash cache; `recon.py` re-reads it offline) | - |
| our map 2825 `creature` / `creature_formations` / `smart_scripts` snapshots (slice DB, before and after the migrations) | `$RUNTIME_ROOT/evidence/i1903al/our-*.tsv` | - |
