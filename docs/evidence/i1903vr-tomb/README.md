# i1903vr: a member held in a Glacial Tomb as Pulverize lands

Den of Nalorakk +21, the ridge pack from the first pull to Sentinel of Winter's. 28 staged fights in two rounds of 14 (8 parties `blood`, 6 `log-22980036`), the stages of i1903vb's rounds c and d under new names.
Both rounds ran on **6ff8ded00c3f**. The branch's later 3fd452599e9 (refused Blessing of Freedom) has passed its unit tests and booted; **no key has been played on it**.
The slice was removed and created again between the rounds (`mplus-run` refuses a second set on played bots), from the same commit.

## Result

| check | result | i1903vb | earlier | |
|---|---|---|---|---|
| deaths, 28 fights, at most 1 | **2**, no wipe | 5 in 28 (p 0.21 Fisher, 0.23 binomial) | 11 in 36 (p 0.033 binomial; 2 against 8 fights with a death 0.095 Fisher) | **missed** |
| held, hit, with an own cast ready that ends the root | 0 (2 held and hit) | 3 (3 held and hit) | | met |
| free dealers over 9 yd at 2.5 s with a Tomb standing, at most 35 % | 6 of 18, 33 % | 15 of 24, 62 % (p 0.059) | logs 3 of 13, 23 % | met, on 18 observations |
| pack, Avatar's first blow to the pack's last death (mean) | 143 s | 155 s | i1903ul 149, logs 178 | see below |
| the same without the Terra Rumbler | 91 s | 96 s | i1903ul 94, logs 88 | |
| server stalls | none, no death or time in one | | | |

The fall from 5 to 2 deaths is **not shown** by 28 fights (p 0.21). The comparison with 11 in 36 pools other builds and whole keys with staged ones.

## What the logs do (18 logs, 30 Tombs that a Pulverize follows)

- **Immunities against a Tomb are rare in the logs** (`tables/root-casts.txt`). Of 22 holds of a Subtlety Rogue within the strike, Cloak of Shadows was pressed in 2 (8.5 and 5.4 s before the landing) and Vanish in 1 (5.8 s).
  No Rogue was still held in the last second and none was hit: the party broke the Tombs. Bladestorm ends the Warrior's hold in 10 of 19 (9.2 to 1.9 s), Spirit Walk 3 Shamans' (2.6 to 2.3 s), Wraith Walk 2 of 3 Frost Death Knights' (2.6, 2.2 s),
  Divine Shield 1 of 6 Holy Paladins' (0.6 s), Dispersion 1 of 2 Shadow Priests' (8.4 s). Others press Blessing of Freedom (2) and heals on a held member; no Protection, no Sacrifice.
  Three presses do not give a second for an immunity: the 3.2 s below come from our own holds.
- **What Cloak is for otherwise** (`tables/cloak-logs.txt`): Rotten Ground 15, Rumbling Ward 12, Echoing Maul 10, Harsh Winter 8 of 94 presses in 17 keys with a Rogue. 8 of 15 Subtlety Rogues press it during the Avatar's life, in Harsh Winter. The gap between two is 200 s in the median
  (120 s at least), the next one after the Avatar's death comes 34 to 741 s later, 110 s in the median. So a Cloak on the ridge is what the logs do too, and those 8 are still recovering as Sentinel of Winter is pulled.
- Ours in 36 whole keys (`tables/cloak-ours.txt`): 263 Cloaks as defensives, 23 against a prison. At Sentinel of Winter's pull 26 of 36 were still recovering, nearly all from a defensive press.
  How long it had stood ready before each press is not read.

## Causes found, in the order of what they explain

1. **An immunity waited for "more than two prisons"** and was never asked again as the strike came. All three dead Rogues of i1903vb had Vanish ready, two Cloak of Shadows too (`tables/held-ready-before.txt`).
   74 of 220 holds ended without a freeing cast. 3.2 s before the landing 19 still stood: 8 of them ended in time by themselves, 11 did not (Rogues 2 and 9); at 4.5 s it is 33 and 11 (`tables/hold-ends.txt`).
2. **The free dealers were not on a slow walk out: the shelter order had sent them away.** Of the 15 free dealers over 9 yd away at 2.5 s, 10 stood there before Pulverize was even begun and 10 were under an open shelter order, some 27 yd off
   (`tables/why-away-before.txt`, `tables/away-orders-before.txt`). The party seeks shelter 6 s before Harsh Winds, and that falls on the first Pulverize. With a seek a Tomb takes 360 k in the sixth second before the landing, without one 690 k (`tables/seeks.txt`).
   `BotShelterOrders::TimeToFree` let a dealer stay only when it could break the prison alone and be back before the wind.
3. **The way out is longer because of the candidate grid**: rings of 9, 12, 15 and 19 yd round the member, 24 angles. Shortest safe walk 11.3 yd (mean), shortest on the grid 12.7, given 13.9 (`tables/grid.txt`). The rest is the cost of the place (victim, front, healer), not `EscapeSpotUsable`:
   the archived escapes planned again with the planner's costs give the place that was given within 0.8 yd of walk (`tables/edge-places.txt`). It explains 2 of the 15 above at most.
4. **Blessing of Freedom is refused across the edge of The Winter Squall's ring** (`SPELL_FAILED_VISION_OBSCURED`), and the refusal ended the spell for the whole wave: the Paladin then freed nobody, herself included.
   29 refusals in 92 keys, never given out again; after 9 of them Pulverize hit the target or the Paladin (12 hits) and 4 members died (`tables/refused-freedom.txt`). Found through the death of round a; corrected after round b, **not played**.

## What was changed

| rule | played | seen in the 28 fights |
|---|---|---|
| `BotRootBreak::Caught`: an immunity is pressed 3.2 s before the strike lands on its held owner, however few prisons are left; a prison with 20 % or less left no longer counts as broken in the last 2.6 s | yes | 2 orders at 3.2 s or later (`ra me` 436, `rb qf` 272, both Vanish; neither Rogue was hit), 0 in i1903vb |
| `BotShelterPlan::FreesFromStrike`: a melee dealer stays at the prison of a member in the coming strike, then goes into shelter | yes | writes no row of its own; open shelter orders among the dealers away: 0 of 6, before 10 of 15 |
| `BotPlacePlan`: places on the edge of each round area the member stands in | yes | mean walk out of Pulverize 12.8 yd, before 13.9; shortest safe walk 11.0 and 11.3 |
| `BotRootOrders`: a freeing cast is given only to a member no area's edge bars it from; a refusal for sight or range is asked again (`BotRootBreak::AsksAgain`) | **no** | - |

The edge places change other strikes too. Archived escapes planned again: the place moves over 1 yd for Pulverize 85 %, Frostspike 77 %, Raging Squall 65 %, Cryo Surge 64 %, Rimeshatter 62 %, pools 57 % (`tables/edge-places.txt`). The walk gets 0.5 to 1.2 yd shorter, about 0.15 s.

## The two deaths

Both are Elemental Shamans, killed by Pulverize, held from the Tomb to the landing, by the same chain (`tables/deaths.txt`, `tables/held-ready.txt`):

| | `ra md` Mogrunmd | `rb be` Zuuglorrkbe |
|---|---|---|
| second of the key | 275.4 | 372.5 |
| held for | 7.9 s | 7.7 s |
| health at 5.6 to 0.6 s before | 77, 68, 51, 41, 73, 63 % | 41, 41, 66, 100, 100, 100 % |
| the blow, with absorbs | 659 k | 1002 k |
| yards to tank, healer, Avatar | 20, 19, 4 | 20, 2, 8 |
| Blessing of Freedom | ordered at once, refused (158), not asked again | the same |
| Spirit Walk (60 s) | used 52.6 s before to walk 67 yd | used 27.7 s before to follow 15 yd |
| Astral Shift | 37 s left | 45 s left |
| Lay on Hands / Blessing of Protection / Sacrifice, seconds left | 633: 0, 1022: 192, 6940: 0 | 633: 249, 1022: 71, 6940: 0 |
| Forbearance | none | none |

`ra md` was hit below full health with Lay on Hands ready; `rb be` died from 100 % to one blow of 1002 k. Sacrifice was ready for both: when an external is pressed on a held member is i1903vi's part.
The other two members off the tank that Pulverize hit are Holy Paladins and lived: one freed 2.9 s before (`rb be`), one never held (`rb qf`).

**A correction to this set's own reader.** `heldready.py` first read Spirit Walk as ready for both, because it knew only `cooldown` rows and Spirit Walk writes none. It now counts every use (root order, walk, aura) with the client's cooldown.
By the first reading the second check would have failed; by the corrected one it is met. The three Rogues of i1903vb stay "ready" under both.

## The pack's length

The 181 s against 143 s of the task came from two different ends: whole keys were cut at Sentinel's pull, staged ones counted creatures of the next pack. By equal bounds (`tables/pack-equal-bounds.txt`) i1903vb is at 155 s, i1903ul 149, the logs 178.
In the logs the Terra Rumbler lives longest and is dragged into the next pack. Without it the logs need 88 s, i1903ul 94, i1903vb 96, this set 91. No order of `BotInstanceController` was changed for it.

## Server

No stall of 1000 ms (`mplus-run report`: "none in 14 keys" for both). World tick by minute from the first second in `tables/tick.txt`: median 1 ms in both rounds, p95 38 and 65 ms, max of the samples 65 and 98 ms; longest single update 332 ms (round a) and 808 ms (round b, second minute, before any fight).
The report's table "Seconds out of combat" has a column "server stall" with 23 s a key: it is another measure (a silence of over 3 s in a key's rows out of combat), not a stall by the README's definition.

## Open

- Whether 3fd452599e9 prevents these deaths: not played. In the unit case the Paladin frees another member or herself; the Shaman itself then still needs the party or its own cast.
- Spirit Walk is spent on running (to move 49, soak 39, follow 29, gather 19 times in 56 fights), and 192 of 261 holds of an Elemental met it recovering (after a walk or an earlier Tomb). Not changed.
- All six dealers still away had stayed for the prison and left it 4.0 to 2.7 s before the landing, as Pulverize was cast (2 of 15 in i1903vb): why they leave then is not proven.
- Holy Paladins freed 2 to 5 s before the landing that stand still or walk back in (i1903vb `cg` 366, `da` 357, `yd` 498): cause not proven.
- Damage while the Avatar lives is 2.1 M/s ours, 2.9 M/s in the logs (levels 20 to 24, 9.3 creatures): cause not proven.
- How long Cloak of Shadows had stood ready before each press in our keys: not read.
