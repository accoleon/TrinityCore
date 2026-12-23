# A kill row credited by a free gossip option

Stages: `gossip.stage` (Gsfree, Gsdone, Gspaid), then `paid.stage`. Event rows: `events.tsv`. Checks:
`gossip.check`. Raw windows: `RAW-WINDOWS.md`.

| bot | row | result |
|---|---|---|
| Gsfree | zygor 52 (kill) | option 55636 of 193362 picked, objective 0 to 1, row done; 94.0 s open, of which 93.8 s is the mana rest of the freshly created character |
| Gsfree | zygor 53 (talk) | `not_offered`, row done in 0 ms; 70125 rewarded at 193362 (zygor 62) |
| Gsdone | zygor 62 (turn-in) | 70125 rewarded at 187251, the quest's other ender |
| Gspaidc (no objective held), Gspaidd (first held) | zygor 66 (talk rows) | three of the four objectives credited by the priced option through the bound talk row (`kind` `bound_step`), 12 copper each; then `objective_no_credit` |

Not observed: the priced pick of `CreditGossipObjective` (`kind` `pay`). The guide's zygor 66 holds two talk rows
ahead of the kill row, and the bot stays on the talk row, so the kill row is never opened.

Other: Gsfree later timed out on the next guide's kill row for 69912 (credit entry 193989, which has no spawn row and
no SmartAI kill-credit row). Gspaid and Gspaidb (level 10) do not exercise anything: zygor 66 applies below level 10.
