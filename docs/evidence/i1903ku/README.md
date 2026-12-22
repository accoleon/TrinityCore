# Subtlety Rogue and Elemental Shaman of the +24 reference nMqTCFLx9XH31vG6#14

`table.md` (written by `make_table.py`) lists every entry of both loadouts. Most rows are read or probed, not fought: "read" means the
data or script was read, "probe" that a stat or spell number changed when the talent was unlearned (`talent-probe.diff.txt`, test code).

## Damage on dummies, k per second, 1 / 3 / 6 / 10 enemies

Two copies each, 100 s (the first line 120 s), no flask, food or rune, against SimulationCraft midnight with the same gear and talents.

| | Subtlety | Elemental |
|---|---|---|
| SimulationCraft | 200 / 364 / 668 / 939 | 172 / 337 / 734 / 1000 |
| before | 22 / 29 / 38 / 52 | 151 / 235 / 496 / 726 |
| corrected code, old rows | 151 / 229 / 425 / 603 | 190 / 294 / 556 / 658 |
| corrected code, new rows | 168 / 330 / 616 / 885 | 191 / 362 / 730 / 925 |
| the final build | 166 / 355 / 609 / 876 | 217 / 373 / 757 / 912 |

In the two middle lines the Shaman's Gebbo's Bottomless Bag 1292291 gave wrong amounts (integers read as decimals, some not a number); the
error was the same for both, so the comparison of the rows stands. `bag-amounts.txt` has the amounts of the final build.

SimulationCraft gives the primal elementals about 7 times the log's Meteor and Fire Blast; ours match the log, so its Elemental total is
too high by that part. Elemental at one enemy is above SimulationCraft and was not explained.

## Glacial Tomb

`tomb-staged.txt`: eight bots beside an Avatar of Determination 241869. The tomb outside its dungeon has 1,095 health and died at once, so
a test build (not committed) gave it 2 billion. All eight ended their tomb with Cloak of Shadows 31224 or Spirit Walk 58875, 1.8 to 3.3 s
before Pulverize 1240280. **All eight then stayed where they stood and were hit.** In the log the Shaman used Spirit Walk in one tomb and
the Rogue Cloak in another; the party's damage broke the rest. Both spells come back too late for a second tomb 17 to 24 s after the first.

## Healing Surge, Cleanse Spirit, Wind Shear in the twelve keys (`ksread.py` on the archive of i1903ks)

- Healing Surge: 367 heals of 116k on average, 11.5 percent of the Shaman's health; the log has two in the run. The row now asks for a party
  without a living healer. Not run in a key.
- Cleanse Spirit: all 290 removed Insatiable Hunger 1238801. In the log the curse ran its full 25 s on all four members who are not the tank,
  twice. The order comes from the shared dispel planner; it is unchanged.
- Wind Shear: the parties interrupted 0.40 of the casts begun, the log 0.34. The casters with a share of 0 stand in stretches no party reached.
