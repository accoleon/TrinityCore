# Item 255 — the tank strategy A/B on measured threat (native vs voidspark)

Slice `strategy255`, branch `slice/strategy255`. Stormwind Stockade (LFG dungeon 12, map 34).
Party: Trailbot W30 (Tank, guid 6), Hadrian P28 (Healer), Kuthbert W26, Thibault W26, Jeremiah W28; Chromie `cata`.
Instrument: the item-221 logger, `Bot.Debug.CombatMetrics = 1`.
Window: **150 s from the run's own `pull 1 of the run` line** (the ARM-RECIPE window) — because the
native arm does not reach `EndRun` in budget (post-guide-end stall; the run summary needs
`Bot.Dungeon.CompletionGraceSeconds=300` past the guide end or a party exit).
Metric: the 15 s `combatmetrics threat:` blocks — absolute per-bot threat, so both the holder share
and the tank's share of the party's absolute threat are measured.

## Per-run
| run | arm | valid | pulls | kills | deaths | wipes | snaps | tank holder share | tank threat share | tank threat | party threat |
|---|---|---|---|---|---|---|---|---|---|---|---|
| A1 | native | yes | 4 | 20 | 2 | 0 | 63 | 0.651 | 0.764 | 2.66943e+06 | 3.49323e+06 |
| B1 | voidspark | yes | 5 | 16 | 4 | 1 | 94 | 0.596 | 0.754 | 3.35539e+06 | 4.44777e+06 |
| A2 | native | no | 1 | 0 | 3 | 1 | 20 | 0.550 | 0.564 | 83061.5 | 147294 |
| B2 | voidspark | no | 2 | 15 | 0 | 0 | 14 | 0.071 | 0.099 | 87220.5 | 879469 |
| A3 | native | yes | 4 | 28 | 4 | 1 | 69 | 0.623 | 0.594 | 1.84509e+06 | 3.10551e+06 |
| B3 | voidspark | no | 1 | 0 | 0 | 0 | 0 | NA | NA | 0 | 0 |
| A4 | native | yes | 3 | 12 | 8 | 4 | 109 | 0.486 | 0.743 | 1.35179e+06 | 1.81911e+06 |
| B4 | voidspark | yes | 4 | 24 | 0 | 0 | 48 | 0.729 | 0.727 | 2.15551e+06 | 2.96666e+06 |
| A5 | native | no | 1 | 1 | 3 | 1 | 29 | 0.379 | 0.495 | 198711 | 401715 |
| B5 | voidspark | yes | 4 | 24 | 1 | 0 | 96 | 0.885 | 0.658 | 2.64472e+06 | 4.02194e+06 |
| A6 | native | yes | 5 | 22 | 0 | 0 | 33 | 0.788 | 0.793 | 1.03909e+06 | 1.31007e+06 |
| B6 | voidspark | yes | 4 | 23 | 0 | 0 | 65 | 0.862 | 0.737 | 2.79662e+06 | 3.79365e+06 |

## Verdicts per metric (median over valid runs per arm)
| metric | native | voidspark | verdict |
|---|---|---|---|
| pulls | 4.000 | 4.000 | voidspark +0.0% vs native |
| kills | 21.000 | 23.500 | voidspark +11.9% vs native |
| deaths | 3.000 | 0.500 | voidspark -83.3% vs native |
| wipes | 0.500 | 0.000 | voidspark -100.0% vs native |
| threat_snaps | 66.000 | 79.500 | voidspark +20.5% vs native |
| tank_holder_share | 0.637 | 0.795 | voidspark +24.8% vs native |
| tank_threat_share | 0.754 | 0.732 | voidspark -2.9% vs native |
| tank_threat_total | 1598440.000 | 2720670.000 | voidspark +70.2% vs native |
| party_threat_total | 2462310.000 | 3907795.000 | voidspark +58.7% vs native |

## Reading (n = 4 per arm, uncontrolled content)

- Only the two **normalised** rows compare like-for-like, and they point opposite ways:
  `tank_holder_share` **+24.8%** (the enemy picks the tank on more snapshots) while
  `tank_threat_share` is **flat at -2.9%**. The defensible statement is *voidspark leaves the tank's
  share of the party's absolute threat unchanged while making it the enemy's chosen target more often* —
  neither "voidspark raises the tank's threat" nor any single-row comparison.
- `tank_threat_total` (+70%) and `party_threat_total` (+59%) are **volume artifacts, not strategy
  effects**: the window is a fixed 150 s and the voidspark windows hold more combat (kills 23.5 vs 21,
  blocks 79.5 vs 66), so raw sums scale with enemy volume.
- `deaths`/`wipes` are **descriptive only** — 4 independent LFG runs per arm, and Stockade content
  drives them (native A4 took 8 deaths / 4 wipes yet still logged a 0.743 tank threat share). n = 4 of
  uncontrolled content cannot carry "voidspark keeps the party alive".

n valid native = 4; n valid voidspark = 4.
Per-run raw windows: `runs/<id>/raw.txt` (holder census + verbatim threat blocks).
Runner: `run_ab.sh` (this directory) — one invocation produced the whole table above; the runs are
chronological A1, B1, A2, B2, A3, B3, then A4, B4, A5, B5, A6, B6. `MIN_SNAPS=15 MIN_PULLS=2`
decide validity; a run is called with `FRESH=1` to start a table from scratch.
