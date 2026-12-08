# Raw windows (archived outside the tree)

| file | md5 | what |
|---|---|---|
| stacks/evidence-archive-2026-12-07/docs/evidence/i1568/Server.prefix-instrumented.log | 8c979847a0dd0a519e73e27a1750164a | slice-i1568 boot with temporary haste logging, before the fix: Slice and Dice 315496 effect 0 amount recalculated by Swift Slasher grows 112.5 -> 295.3 -> ... -> 83451 (36 CHANGE_AMOUNT lines), m_modAttackSpeedPct down to 0.00092 |
| stacks/evidence-archive-2026-12-07/docs/evidence/i1568/Server.fixed-instrumented.log | f75f1d60eae506557b30f6eff1f7d585 | same logging with the fix: Slice and Dice applied once at amount 80 (50 base + 30 Haste%), no CHANGE_AMOUNT, m_modAttackSpeedPct 0.342-0.427 |
