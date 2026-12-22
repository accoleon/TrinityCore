# i1903mc: four unintended pulls and the creatures that join a held pack

Read from the archives of i1903ks (run 4), i1903kt (runs 4-19) and i1903ky (runs 3 and 5). No party ran on these corrections: unit tests
(`BotWayRules`, `BotPickUpRules`, `BotPullChainRules`), `replay.txt` and one boot are their only checks.

## The four cases

| spawn | party | cause | correction | read in the next party run |
|---|---|---|---|---|
| 11000596 | pa | Blade Flurry 13877 strikes with 429951 from its script (`spell_rog_blade_flurry_cast`); `BotDungeonMgr::EnemyAreaRadius` reads only the spell's effects, so `AreaOpenAllowed` was never asked | table `bot_spell_strike_area`, read by `EnemyAreaRadius` and `AreaStrikesAtOnce` | `pull` `open_refused` spell 13877; no `engaged` of a sapped creature |
| 11000518 | pc | `BotWayOrders::Owns` lets a standing creature go after `HOLD_MAX_MS` 6 s (`gave_up` 1.5 s before `engaged`), also where the floor search found no way | `HoldMaxMs`: 30 s in a pocket, searched again every 10 s | `way round` `hold_pocket`; `gave_up` only with `ms` over 30000 |
| 12195065 | pd | the same line before a patrol: all four members `gave_up` 2.3-1.5 s before `engaged` | `HoldMaxMs`: 20 s before a patrol; `too_long` no longer ends a hold at 15 s | `gave_up` with `patrol` true only with `ms` over 20000 |
| 11000593 | nb | `Unit::Update` struck extra swings kept since the wipe: two melee hits of the Rogue on a Starvation Effigy left from that fight, 194 yd away (1.5 s before; the Spirit, its summoner, followed - the link is inferred) | `ExtraAttackRules::Lands`: only on an enemy in melee range | no `engaged` over 60 yd from its victim |

11 of the 17 `gave_up` rows of i1903ky are before a patrol. A 20 s hold can keep a member from the fight: read `way round` `hold` times.
The unit test of 11000596 covers the circle test only; the table's lookup is checked by the boot line `Loaded 2 bot spell strike areas`.

21 of the 31 `area_hit` rows of the three archives are Venomfang Burst 1306639, an item's debuff that bursts 6 s later at its target: no cast to withhold, open.

## Creatures that joined a pack held 2 s or more

`arrivals.py` writes `arrivals.tsv`, `replay.cpp` gives each the order of the rules (`replay.txt`).

| | creatures | order |
|---|---|---|
| on the tank | 86 | none needed |
| Starvation Effigy 245567 on a member (never moves, no swing) | 138 | none; a member no longer walks to the tank from one |
| others on a member | 67 | 35 taunted first, 17 struck beside the tank, 15 the member walks to the tank |

Tank's first hit on the 205 arrivals on members: 180 within 15 s, median 1.0 s, 148 within 3 s. 13 of the 205 swung at a member, 20 swings.
The replay takes one taunt per moment and yards from the nearest recorded place (3 s at most); it does not show the member arrives alive.

- `BotPickUpRules::Before`: the creature about to swing first, then a swing of 40 % of the victim's health, the healer's, the nearest
  (before: the healer's, then the nearest). Read `rotation cast` `what` peel.
- `BotPullChainOrders::HeldToPuller`: at the stand too a member goes to the tank when two creatures are on it or one is over 28 yd from the
  tank; not in a boss encounter. Read `chain` `member_to_puller` with `held` true.
- Stops and roots on the one coming: **not done**.

## After the tank's death

| | i1903ky | i1903ks |
|---|---|---|
| tank deaths with at most one member dead before | 43 | 16 |
| no further death in 30 s | 19 | 8 |
| first further death, median | 1.9 s | 1.5 s |
| tank raised by a player | 3 | 2 |
| tank back from the entrance | 37 | 12 |

In i1903ky the release calls within 1.5 s of such a death with no wipe called (78) all had 0 battle resurrection charges; those with charges were called in a wipe, the two read
with everybody dead. `BotRecoveryRules::DecideDeath` waits when a charge and a carrier are there. Not traced: what spent the charges, who holds or
kites in those seconds, and what the logs' groups do. **No correction here.**
