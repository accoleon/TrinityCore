# Nested loot reference closure (GetItemSourceCreatures / ResolveBotLootIds)

Probe: `bots itemsrc467 <idfile> <outfile>` (temporary, commit be229c737e, removed in the last commit) wrote, for each
`ids.txt` item, `<item> <withoutQuest> <count> <creature entries>`. before.txt = unfixed code, after.txt = the closure
over parent references. Both compared with an independent SQL oracle (expected-before/expected-after, raw files archived).

Result: before.txt vs expected-before.txt: 0 differing lines. after.txt vs expected-after.txt: 2 differing lines (both
item 14495): the oracle lists creature 1045 via 1045 > 24739 > 24709 > item 14495, but reference_loot_template Entry 24709
Item 14495 is rejected by the loader (DBErrors.log: "Table 'reference_loot_template' Entry 24709 ItemType 0 Item 14495:
item does not exist - skipped"), so the core never rolls it and the closure correctly returns 0 creatures.

| category | items | keys changed | creatures added | creatures removed |
|---|---|---|---|---|
| gain-quest | 6 | 6 | 312 | 0 |
| lose | 18 | 18 | 261 | 5132 |
| zero2some | 20 | 19 | 850 | 0 |
| depth3 | 10 | 10 | 425 | 0 |
| gain | 27 | 27 | 1016 | 0 |
| control-1level | 10 | 0 | 0 | 0 |
| nonexistent (99999999) | 1 | 0 | 0 | 0 |

(Counts are for withoutQuest=0; withoutQuest=1 lines are in the raw files.) The lose items are reference ids themselves; the old
literal clause matched a reference id against item rows. spot-added.txt / spot-lose.txt hold the SQL chains.
