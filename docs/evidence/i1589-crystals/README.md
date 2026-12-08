# Crystals in the Water (66147): click step on Conspicuous Crystal 376335

Two staged runs (task `## Staging` block), each a fresh `.bots create <name> 1 2` paladin at level 51
(Retribution, spec 70), Zygor step 264 (index 488), quest 66147 accepted, teleported to (-4060, 4377, 44).

| run | bot | step open | step done | ms | Items.loot.looted 192203 | deaths during the step |
|---|---|---|---|---|---|---|
| 1 | Crystrc | 00:57:25 PST | 01:08:24 PST | 659264 | 4 | 3 |
| 2 | Crystrd | 01:11:11 PST | 01:15:39 PST | 268133 | 4 | 3 |

- `run1-Crystrc.txt`, `run2-Crystrd.txt`: telemetry rows (logs/worldserver/bots-events.sqlite) for the step:
  `Guide.interact.click` lock_key casts, `cast_interrupted`, `Items.loot.looted ... via lock_key`,
  objective 423969 0->4, `Guide.step.done` step 488, `Combat.death.died`, the trip closed by the approach pick.
- `crystal-data.check`: the personal-loot migration read back (`observe slice-i1589 check`).
- Raw per-bot event dumps: see `RAW-WINDOWS.md`.

The staged character wears item level 1 starter armour (slots 4-9: 187722-187727) and the provisioned
NPE Weapon 2H Mace 182565 (item level 155): 13563 max health against Brinetooth Gnashers of 17249.
