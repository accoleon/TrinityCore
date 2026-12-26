# Route log-23351536 from the entrance to The Hoardmonger: where 163 and 67 seconds go, and three rules

Wave: 12 parties at once on `282a2506614` (`party.stage`, suffixes aa..al, +20, played to second 800). Compared with i1903sx's keys xd, xe, xf
(`be50433b4f6`) and log 23351536 (`readers/`). `mplus-run`'s check of the bots gave no answer (a party was first read after its key had started).

**Result: fail.** Median first blow on The Hoardmonger 353 s (limit 290; before 442; log 237). Two wipes; 8 of 12 parties without a death.

| check | result |
|---|---|
| first blow on The Hoardmonger, median at most 290 s | fail: 353 (321, 335, 339, 341, 346, 352, 355, 386, 404, 475, 517, 602); before 377, 442, 459 (`tables/first-blow.txt`) |
| second gather at most 1.33 of the log's 102 s | fail: 187 s, 1.83 (before 265 s, 2.60) |
| third gather at most 1.33 of the log's 38 s | fail: 61 s, 1.61 (before 105 s, 2.76) |
| no wipe | fail: aa (184-271 s), ad (173-226 s) |
| 11 of 12 without a death | fail: 8 (dead in aa, ad, ag, ak) |

12 keys against 3 before; how much of the difference is spread is not tested.

## Seconds behind the log, before (xe, xf, xd)

| cause | second gather | read from |
|---|---|---|
| the patrolling Spirit of Hunger 11000565 joins (31 M health; the log leaves it alone) and outlives the gather | 25, 37, 32 | `before-creatures.txt` |
| the gather itself takes longer from its stand to its last planned death (log 56 s) | 10, 43, 62 | same; not separated from the Spirit struck beside it and its Effigies |
| the stand is later than the log's 119 s | 11, 13, -8 | `log-creatures.txt`, chain rows |
| the healer drinks at 44 to 56 % mana before the next draw (the log's has 84 % and more and does not wait) | 8, 9, - | `healer_hold` rows |
| members dead or being raised before the party goes on | 0, about 35, about 60 | same |

| cause | third gather | read from |
|---|---|---|
| the pack carried into The Hoardmonger is not drawn while the fight at the last offering lives (`leftover refused`: `fought`) | xf about 45, xd about 40, hidden in xe | `leftover` rows |
| the mage's walk to its urn undone by 26 orders back into the healer's reach | xe 56 | `tables/effects.txt` |
| in xf 45 s of urn errands given and cancelled each second: the carried pack stands in the way | the same 45 | order rows |

The causes overlap, so they do not add up to the medians. The capacity forecast cut neither gather in any of the three keys. The guide's pulls and
stands are the log's.

## Changed

1. `BotPrepOrders` (`BotDungeonPrepRules::LeavesFought`): a next pack carried into its boss is drawn whatever is left of the fight; the forecast's chance of a death still decides.
2. `BotPatrolOrders::StandSpot` (`BotPatrolRules::GoesWithPuller`): while the puller still has creatures to draw, members go on with it instead of standing aside for a patrol.
3. `BotPlaceOrders` (`BotPlacePlan::CountsUnreached`): a ranged member on an errand is not called back into the healer's reach.

## What the wave shows of each (`tables/effects.txt`)

1. The carried pack was drawn beside creatures with 2.7 to 5.9 of a creature's health in all 12 keys (before 0.1 and 0.4 in xf and xe, not drawn at all as one gather in xd). It began at 259 to 314 s in the nine keys that did not lose two or more members before it (before 363, 395).
2. Members sent aside during a draw: 6 in 12 keys (8 in 3 before). The patrol still joined in 8 of 12 (3 of 3 before), so the rule did not reach its aim.
3. Orders back during an errand: 0 (31 in 3 before).

## Deaths to second 800 (`tables/deaths.txt`, `deaths-pressed.txt`)

No defensive the death row lists was ready at any of them; it lists no externals. Feast of Misery 1238725 is the Spirit of Hunger's, Razor Dive 1238439 the Keen-Eyed Striker's.

| key | second | member | killer |
|---|---|---|---|
| aa | 184.1 | Arms | Keen-Eyed Striker, Razor Dive |
| aa | 187.0 | Subtlety | Spirit of Hunger, Feast of Misery |
| aa | 205.9 | Arcane | Spirit of Hunger, Feast of Misery |
| aa | 240.2 | Restoration Shaman | Earthwhisper Tender, Earth Bolt 1241214 |
| aa | 270.5 | Guardian | Spirit of Hunger, melee |
| ad | 173.3 | Arcane | Spirit of Hunger, Feast of Misery |
| ad | 173.6 | Subtlety | Thornclaw Gatherer, Rotten Supplies 1297699 |
| ad | 197.3 | Restoration Shaman | Keen-Eyed Striker, Razor Dive |
| ad | 201.0 | Arms | Spirit of Hunger, Feast of Misery |
| ad | 226.0 | Guardian | Thornclaw Gatherer, melee |
| ad | 624.0 | Arms | The Hoardmonger, Bonespiked 1235405 |
| ag | 158.6 | Arms | Spirit of Hunger, Feast of Misery |
| ag | 180.2 | Subtlety | Spirit of Hunger, Feast of Misery |
| ak | 161.4 | Arms | Keen-Eyed Striker, Razor Dive |

The patrol had joined in aa, ad and ag, with two Spirits of Hunger in the fight; not in ak.

## Open

- **How the patrol joins** (`tables/patrol-joins.txt`, `readers/pj.py`): aa the tank passes 16 yd from it; ad and af the healer walks 45 to 50 yd behind the tank and comes within 14 to 16 yd;
  al a pulled Keen-Eyed Striker 7 yd from it and the healer's 378597 struck it at that moment. ae, ag, ah and ai: it enters combat with every member 22 yd or more away and no blow on it before; the cause is not
  found. The first blow afterwards is the Guardian's Moonfire 164812, 0.1 to 0.9 s later.
- **The sixth offering**: ours takes the barrel 11000479, whose three creatures (54 M) are on no pull of this route. The log shows one berry gather and four begun apple gathers (the Warrior begins twice within 4 s at one place, read here as one), and no cast within 42 yd of 11000479, which
  leaves the two salmon pools, 11000458 and 11000498. At 11000498 a Spirit of Hunger (11000593) stands 4 yd away and the log does not fight it. How its party gets past is unproven; nothing was changed.
- The healer's drinking before the draw, and the longer fight from the stand: not changed.
- **Snow field wipe (xd, 899 s)**: 4 s after a stand of 23 creatures the Guardian loses 2.5 M of 2.3 M maximum health in 2 s, 2.06 M in its last 6 s to Frostbite 1265400 of the Frostfangs, with Survival Instincts
  9 s and Barkskin 14 s from ready after a draw of 57 s. The gather is the log's; not changed (i1903tb works on that field).
- **Stairs**: not read in this run.
- Of the other logs only the offerings, the stealth casts and the places near the spawns were read, not their gathers.

## Checks

1767 unit tests pass in a fresh work directory, with a case for each rule; `tidy gate` 0 new; `wow-sql-migration check` ok (no SQL changed, so no guide patch); 0 FATAL, 0 Missing name.
