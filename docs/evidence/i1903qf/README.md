# Eight Den of Nalorakk keys at +20 after the change to defensive orders

Worldserver revision d85c81026091, party `blood` (`blood.stage`), eight keys at once, one wave. Readers are in `readers/`, their output in `tables/`; the archive is named in `RAW-WINDOWS.md`.

| key | time (limit 1920 s) | deaths | forces |
|---|---|---|---|
| aa | 1764 s | 1 | 750 |
| ab | 1779 s | 0 | 736 |
| ac | 1669 s | 0 | 744 |
| ad | 1649 s | 1 | 750 |
| ae | 1801 s | 2 | 750 |
| af | given up at 1266 s | 5 | 566 |
| ag | 1699 s | 0 | 736 |
| ah | 1709 s | 0 | 750 |

Seven of eight timed, four of eight without a death: the check (8 of 8 timed, no death) fails.

## Deaths (`tables/deaths.txt`, `tables/healer-distance.txt`)

Maximum health is that at death beside the median of the key. "Ready" is what the server listed as ready within 4 s after the hit; where it wrote no list the column says so.

| key, second | who | last hit | maximum health | healer | ready and unused |
|---|---|---|---|---|---|
| aa 1360.6 | Holy Paladin | Poison Spear Volley 1247030, 100 % | 963020 of 964280 | - | no list |
| ad 145.5 | Arms | Rotten Ground 1297701, 41 % and 36 % in one millisecond | 996820 of 1000300 | 0 yd | no list |
| ae 805.6 | Arms | Cryo Surge 1239871, two streams, 9 to 18 % a tick | 996820 of 998080 | 69 yd | Lay on Hands |
| ae 1693.4 | Arms | Spectral Slash 1255577, 92, 79, 90, 100 % every 2 s | 996820 of 998080 | 30 yd | no list |
| af 1014.3 | Arms | Rumbling Ward 1296519 after Cryo Surge | 996820 of 998080 | 69 yd | Sacrifice, Protection, Lay on Hands |
| af 1017.8 | Elemental | 1252825 after Cryo Surge | 1040900 of 1042240 | 118 yd | Sacrifice, Protection, Lay on Hands |
| af 1021.9 | Blood | swings | 2260773 of 1755859 | 118 yd | Dancing Rune Weapon; Sacrifice, Protection, Lay on Hands |
| af 1082.4 | Subtlety | Pulverize 1240280, 83 % | 908640 of 909800 | 15 yd | none |
| af 1120.0 | Subtlety | Cryo Surge | 908640 of 909800 | 54 yd | none |

No death came with lowered maximum health.

### The healer in another shelter than the tank (ae 805.6, af 1014 to 1022)

The tank and the healer were given shelters over 30 yd apart in 2 of 58 cycles of the ridge's hazard (`tables/shelters.txt`), and members died in both.

- af, 991.80 s: the tank took shelter 10, 80 yd on, with 17 s to the wind. The healer's own pick then left it for shelter 8 (`via: idle`): `BotShelterOrders.cpp` `Pick` lets the healer reject the tank's shelter for creatures not yet in the fight (`BotShelterPlan::Choose`), while the tank's question whether the healer comes along (`healerComes`) asks only for the length of the walk. Sacrifice was refused with `SPELL_FAILED_LINE_OF_SIGHT` at 1012.62 and 1016.45 s.
- ae, 798.79 s: tank and healer each took their own nearest shelter (9 and 8, 69 yd apart) 5.8 s before the wind. That no shared one was in reach of both follows from the code (`via: healer` was not taken), not from a row.

Five logged parties on the same ridge (`tables/logs-healer-distance.txt`): the healer is over 45 yd from the tank for 3 s or more once, for 6 s; the other four never. In the two earlier sets the healer was over 40 yd from the dead member in 0 of 10 (i1903pb) and 8 of 25 deaths (i1903pd).

### aa 1360.6

The healer stood clear of the spear's circle and held for it (`strike_hold`, 5.5 yd at 1360.134 s), and was 3.98 yd from it at 1360.484 s, 0.15 s before it struck (radius 4 yd). `take_spot_behind` had started a chase at 1360.123 s; that this chase moved it is likely, not shown. In this wave 14 of 402 holds ended back inside the circle before the strike and one member was hit; i1903pb 23 of 614 and i1903pd 22 of 481, none hit (`tables/strike-hold.txt`).

### ad 145.5

Two ticks of Rotten Ground fell in one millisecond at the end of a stop of the whole world of 1130 ms at 143.5 s. The wave has 68 gaps of 250 ms and more, 66 of them in its first 330 s; i1903pb, i1903pd and i1903px have 2, 0 and 2 (`tables/stalls.txt`). `tidy gate` of this slice ran with eight jobs from before the wave's start until about 350 s into it, beside builds of other slices. It is the likely cause, not shown to be the only one. The first 350 s of every key here ran under that load.

### ae 1693.4

Spectral Slash hit the Arms Warrior six times, 2 s apart, for 26, 73, 91, 78, 89 and 100 % of maximum health. Echo contact is not traced further here.

## The changed rules

| | i1903px | this wave |
|---|---|---|
| accepted orders for a killing hit, fired | 470 | 498 |
| of them over 120 ms late | 93 | 22 |
| of them over 500 ms late | 62 | 11 |
| expired | 2 | 0 |
| orders closed by another spell | 6 | 2 |

`tables/before-orders.txt`, `tables/after-orders.txt`. The two sets differ in parties and length, so the counts are not rates of one party.

- The two orders closed by another spell (`tables/closed.txt`): ae 917.98 s, projected health 47 %, not deadly; aa 515.61 s, Icebound Fortitude closed by Vampiric Blood at a projected -1.9 %. The rule closes only when the projection plus what the spell takes off is above 10 %, but the closing row does not carry that worth, so the archive does not show it for this one. The tank lived, lowest 65 % in the next 3 s.
- 20 orders stayed open after another defensive (`tables/rows.txt`): 19 were then answered by their own spell, 18 within 0.03 s and one after 3.38 s; one was cancelled as no longer needed.
- Held orders now give their reason: a cast in progress 34, the global cooldown 4, refused 4.
- The tank now sometimes spends Icebound Fortitude and Vampiric Blood within 0.03 s of each other.
- Alter Time: `blood` has no Mage, so the change to the return is covered by the unit case only.
- Razor Dives of two Strikers: 50 gaps, none under 3.5 s (`tables/dives.txt`).

## Other checks

Unit tests `tables/tests.txt`, tidy gate `tables/tidy.txt` (0 new), `wow-sql-migration check` verdict ok, 0 pending.
