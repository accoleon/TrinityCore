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
| A2 | native | yes | 1 | 0 | 3 | 1 | 20 | 0.550 | 0.564 | 83061.5 | 147294 |
| B2 | voidspark | yes | 2 | 15 | 0 | 0 | 14 | 0.071 | 0.099 | 87220.5 | 879469 |
| A3 | native | yes | 4 | 28 | 4 | 1 | 69 | 0.623 | 0.594 | 1.84509e+06 | 3.10551e+06 |
| B3 | voidspark | yes | 1 | 0 | 0 | 0 | 0 | NA | NA | 0 | 0 |

## Verdicts per metric (median over valid runs per arm)
| metric | native | voidspark | verdict |
|---|---|---|---|
| pulls | NA | NA | n/a |
| kills | NA | NA | n/a |
| deaths | NA | NA | n/a |
| wipes | NA | NA | n/a |
| threat_snaps | NA | NA | n/a |
| tank_holder_share | NA | NA | n/a |
| tank_threat_share | NA | NA | n/a |
| tank_threat_total | NA | NA | n/a |
| party_threat_total | NA | NA | n/a |

n native = 3; n voidspark = 3.
Per-run raw windows: `runs/<id>/raw.txt` (holder census + verbatim threat blocks).
