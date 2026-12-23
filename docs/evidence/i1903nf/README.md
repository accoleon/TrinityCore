# Den of Nalorakk: Warding Incense, party buffs and three gear effects

Reference: Warcraft Logs nMqTCFLx9XH31vG6#14. Ours before: the event archive of set i1903mj; dummies of set i1903mx.
Raw files: `RAW-WINDOWS.md`. In the event archive run 2 is the dummy fight, run 3 the key +24 up to the incense, run 4 the dummy fight on the
final build.

| file | content |
|---|---|
| `den-meta-key20.stage`, `den-meta-key24.stage` | corrected copies of the group's stage files |
| `dummies.stage` | the same group at open-world training dummies |
| `readers/` | `auras.py DB`, `gear.py DB [ids]`, `dkap.py DB`, `folio.py DIR` |
| `tables/auras-all.txt`, `gear.txt`, `dkap.txt`, `folio-logs.txt` | the earlier keys and ten logs |
| `tables/after-boon-auras.txt` | incense orders and the tracked auras after the change |
| `tables/after-gear.txt` | non-critical hits after the change, with and without the incense |

## Warding Incense

The use already accepts form or skill (`BotBoonOrders.cpp`, `BoonMeets`); the group had neither. With `skill 2906 100/100` on the Holy Paladin
and the Subtlety Rogue the incense went onto all five. The Rogue's first cast failed 1.1 s into its 4 s when Rotten Supplies 1297699
hit it; three further orders were cancelled (`window_closed`), and the Paladin burned it about four minutes into the key. The log's Rogue
finished at 35.8 s. The second incense was not observed: the party was deleted after the first.

## Buffs

Vampiric Speed 434029: triggered only with Death's Advance (run 3). The filter (four allies, never the death knight) did not run in run 3: its
hook named the wrong target type and was not attached. The final build attaches it without an error, but no cast of Death's Advance has
been seen on that build. Tricks of the Trade 1224098 leaves the tank together with the rogue's own aura.

## Rune hits, non-critical

| effect | rating versatility only | with the incense | expected with the incense |
|---|---|---|---|
| Unleashed Fire 1286970, Overload | 5490 | 5755 Blood, 5759 Arms, 5726 Holy | 5490 x (1 + all) / (1 + rating) |
| Unleashed Fire 1286970 | 2745 | 2877-2880 | the same factor |
| Lingering 1287663 | 343 (Blood 360, Incite Terror) | 360 (Holy 358, Blood 377) | the same factor |
| Venomfang 1306635 / 1306639, Blood | 678-686 / 1781-1802 | 719 / 1889 | 663 / 1740 x (1 + all) |
