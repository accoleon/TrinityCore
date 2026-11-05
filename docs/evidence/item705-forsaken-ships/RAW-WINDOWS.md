# Raw windows (not in the tree)

Archive: `stacks/evidence-archive-2026-11-05/docs/evidence/item705-forsaken-ships/`

| file | md5 | what |
|---|---|---|
| `bots-events.sqlite` | f1beb9f5dde5c53aaa8c0dbae3ef60ab | slice event log, run_id 1-7 (3 = unchanged 9a9927c75952, 5 = 10ebccaefe, 6 = 93574aba49, 7 = 27b1dd0665) |
| `Bots.log.raw` | 62db48855180df37ff820ac47db8b9ab | Bots.log of the final boot (27b1dd0665) and the boots it rolled from |
| `Bots.log.2026-11-05_21-52-43.raw` | 71ca862caa3182b26890d868b76e6038 | Bots.log of the unchanged-build boot (counterfactual) |
| `Server.log.raw` | d590231900769072def7b24fcfaf9c98 | Server.log of the final boot |
| `compile.raw` | e5833ea973184857a28f1bd15667c643 | patched guide compiler + import into the slice DB (per-guide arrive-radius counts) |
| `arrive_radius.tsv` | a275667aa9597d4f7832e8c9d65b365c | every compiled row that gained `arrive_radius` (guide, order, action, quest, radius, Zygor line) - derived guide text, never committed |
