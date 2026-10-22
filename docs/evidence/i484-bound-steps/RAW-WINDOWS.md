# Item 484 - raw windows (not in the tree)

Slice `i484`, boot of 2026-10-22 01:16:45 UTC (the restart after the new routes were imported).

| file | md5 | what |
|---|---|---|
| `stacks/evidence-archive-20261021/docs/evidence/i484-bound-steps/Bots.log` | `b294ba1af0c5f7cf80c235485c6fb8b5` | the boot's whole Bots.log at 01:28 UTC |
| `stacks/evidence-archive-20261021/docs/evidence/i484-bound-steps/northshire-bots-26391-26389.log` | `4cb1311513d9a771e3b316f716bb69c3` | Abelard/Draven/Artim/Aimery/Phillip lines on 26391/26389, bound steps, item 58362 |

`acceptance.check` in this set is the acceptance (`tools/observe/observe i484 check --since-boot <file>`).

## Round 2 (binary 52c894c89f)

| file | md5 | what |
|---|---|---|
| `stacks/evidence-archive-20261021/docs/evidence/i484-bound-steps/r2-Bots.conversion-boot-old-routes.log` | `85e7ebfee5918938e7106973be9b3d8f` | the boot on live's (old) routes: `Bot route cursor: ... index N -> Zygor step S` per bot, then the bots resuming on the old routes |
| `stacks/evidence-archive-20261021/docs/evidence/i484-bound-steps/r2-Bots.final-boot-new-routes.log` | `40478e3aa7df6be694ba5f68a81615e2` | the boot on the new routes: resume lines, 26391/26389, zero 191763 uses |
| `stacks/evidence-archive-20261021/docs/evidence/i484-bound-steps/cursor-before.tsv` | `81c5ba50b465af3038a9afeba699e2d5` | each bot's old index -> row of the old routes (SQL, the runtime's filter) |
| `stacks/evidence-archive-20261021/docs/evidence/i484-bound-steps/cursor-expected.tsv` | `8bf0bc3ab7008e82a39ca6563b44c923` | the step's first row in the new routes |

Checks (final boot, `observe i484 check --since-boot`): `acceptance.check` 9/9, `item-aim.check` 5/5,
`cursor-step-order.check` 10/10.
