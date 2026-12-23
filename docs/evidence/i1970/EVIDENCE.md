# A kill row credited by a free gossip option

Stages: `gossip.stage` (Gsfree, Gsdone, Gspaid), then `paid.stage`. Event rows: `events.tsv`. Checks:
`gossip.check`. Raw windows: `RAW-WINDOWS.md`.

| bot | row | result |
|---|---|---|
| Gsfree | zygor 52 (kill) | option 55636 of 193362 picked, objective 0 to 1, row done; 94.0 s open, of which 93.8 s is the mana rest of the freshly created character |
| Gsfree | zygor 53 (talk) | `not_offered`, row done in 0 ms; 70125 rewarded at 193362 (zygor 62) |
| Gsdone | zygor 62 (turn-in) | 70125 rewarded at 187251, the quest's other ender |
| Gspaidc (no objective held), Gspaidd (first held) | zygor 66 (talk rows) | three of the four objectives credited by the priced option through the bound talk row (`kind` `bound_step`), 12 copper each; then `objective_no_credit` |

The guide's zygor 66 holds two talk rows ahead of the kill row, so with the imported guide the kill row is never
opened. `pay-kill-row.stage` ran on the same build after those two talk rows were deleted from the slice's own
`bot_guide_step`: the kill row opens and `CreditGossipObjective` pays the priced option (`kind` `pay`, 2 copper a pick),
Gspaye's total goes 0 to 4
and the quest is turned in; Gspayf's first pick credits nothing and its NPC attacks, and after the fight the next pick is credited. Rows: `pay-events.tsv`.

Other: Gsfree later timed out on the next guide's kill row for 69912 (credit entry 193989, which has no spawn row and
no SmartAI kill-credit row). Gspaid and Gspaidb (level 10) do not exercise anything: zygor 66 applies below level 10.
