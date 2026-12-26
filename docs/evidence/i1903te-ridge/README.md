# From the first ridge blow to Sentinel of Winter, route `blood` at +21, 14 parties

Wave played on commit c1c63a3fd5a (i1903ta 5ba57c6ad08 + i1903sp's code + one new rule). Result: **fail**. `after-wave-jail-wait.patch` came after the wave:
not compiled, not played, not in the tree. The other commits of the branch hold evidence only.

| check | wanted | this wave | i1903sp |
|---|---|---|---|
| parties without a death | 13 of 14 | 10 (8 deaths in ec, ee, ei, em) | 8 |
| wipes | 0 | 0 | 2 |
| party damage a second, mean of keys | 1.7 M | 1.31 M (without a death 1.33) | 1.19 (1.38) |
| median, first ridge blow to Sentinel's pull | 145 s | 197 s (without a death 182) | 198 (167) |
| nobody in a shelter out of heal reach of its fighting tank | 0 | 2 (ec 261, ee 262; both died) | - |
| no Cryo Surge over 4 hits below 60 % health | 0 | 5 keys (ee, ef, eh, ei, em) | - |

Every cooldown line was set 75 s later than i1903sp's (205 s of walk instead of 130), so fewer cooldowns were ready than in its wave. The two waves differ in this, in the base
and in two rules not played before: a difference between them is not the effect of one change. `tables/wave.txt` comes from `readers/check.py`, which gives i1903sp's own numbers on its archive.

## Statements of the task that do not hold

1. **The pack does not stand wider and the blows do not miss.** From the tank's stand until fewer than three live, an area blow strikes 98 % of the living creatures with Blood Boil on both sides,
   94 to 89 % with Bladestorm, 95 to 94 % with Consecration (`blows-reach.txt`, log to i1903sp). At the same number
   alive ours still deal less (`damage-by-creatures-alive.txt`, i1903sp against the two logs): 9 to 11 alive 2.9 M a second against 3.3 and 4.9, 6 to 8 alive 1.6 against 2.0, 3 to 5 alive 0.8 against
   1.5 and 2.1, 1 to 2 alive 0.5 against 0.4 and 0.5. With equal reach that is rate and burst: Bladestorm strikes 29 times a minute against 34, Earthquake 49 against 56, Black Powder 20 against 23. The low creatures a blow is an average over a stretch that is longer at its thin ends, and log 26968381 has 11 to 16 alive.
2. **The clocks start at different places.** The logged tank passes the Frigid Maulers without a blow: its first blow falls 5 to 6 s before its stand, ours 15 to 20 s (`marks.txt`). 13 s of the difference are no loss.
3. **A second member "bearing" a surge is mostly one struck by its burst.** Cryo Surge 1239860 is a debuff on one member whose burst 1239871 strikes all round it. Of 81 debuffs in 18 logs 8 overlap another.

## Where the seconds are (`deficit.txt`; log 22980036 at +21 against i1903sp's five keys with one gather at the stand and no death)

| stretch | log | ours |
|---|---|---|
| first blow to the stand | 6 | 19 |
| stand to fewer than three alive | 59 | 65 |
| Avatar of Determination alone | 6 | 30 |
| its death to the next pack's first blow | 5 | 20 |
| to Sentinel's pull | 31 | 22 |

- Ours deal 49 M in the first 20 s from the stand against 70 M: the wind's shelter falls there and the large cooldowns come at 7 to 8 s against 3 to 5 s (`wind-damage.txt`, `cooldowns-from-stand.txt`). What the shelter holds back is not traced.
- The Avatar alone: in the log it has lost 92 % of its health when the others are dead, in ours 60 to 90 % (`creature-deaths.txt`). Our dealers strike it by the controller's focus order once The Winter Squall is dead. Why it lags is open.
- Asked for the next pack, the controller answered `jailer` until the Avatar's death in every key (`leave-refusals.txt`); the logged tanks set out at 0 to 4 % of its health (`leaving.txt`).

## Changed: the puller sets out as the jailer falls

At 5 % of its health a jailer no longer keeps the next pull from the fight, and the last creature may live on if the others are dead in 4 s (2 s before). Played: eh, ei, ej, ek and en went over to the next pull at 4.6 to 5.5 % of the Avatar's health,
ec at 5.1 %, eg walked on at 6.0 %. In ec, eg, eh, ej and en the next pack's first blow came 1 to 9 s after the Avatar's death (17 s median before).

## Found in the wave: the wait before the first blow makes the gather leave The Winter Squall (`squall-left.txt`)

`BotPullJail::Decide` leaves a further leg when the gather's waits reach 35 s. That count includes the waits before the first creature fought. A party that waited 35 s there leaves the Squall as soon as the Avatar fights.
- Count at 35.0 to 35.2 s: ten keys here, four of i1903sp (pb, ph, pk, pm: its two wipes among them).
- In ea, eb, ed, ei, ek, el the pack was then fought near (4488, -5345). The Squall's wind went on; in ea, eb and ed the next pull was refused as `ends_wind` or `shelter` for 80 to 90 s after the Avatar's death.
- The patch counts the waits from the first contact (`ContactHeldMs`, which exists already). Its effect is a forecast, not a measurement.

## Cryo Surge (`surges-logs.txt`, `surges-ours.txt`)

- All five players' dispel, debuff and cast events of 18 logs: 81 debuffs, 65 ended by the healer's dispel (Purify Spirit, Cleanse, Purify), 6 beside an own cast (Cloak of Shadows 3, Divine Shield 1; the rest by chance), 10 with nothing seen.
  Of the 8 that overlap: 5 dispels, 1 Cloak of Shadows, 2 nothing seen. The logs hold no further answer to the second one.
- Ours: 9 to 10 debuffs a key against 4.5. Over 4 s: 21 of 135 in i1903sp, 19 of 145 here. The healer's Cleanse had gone to another member less than 8 s before in most.
- Cloak of Shadows is known to the planner; it was ready in 2 of the 7 long ones on a Rogue in i1903sp. So no order was changed.

## Deaths (`deaths-ready.txt`, `wave.txt`; seconds from the first ridge blow)

| key | s | member | killer | ready |
|---|---|---|---|---|
| ec | 33 | Subtlety | Glacial Tomb | Blessing of Sacrifice, Blessing of Protection, Lay on Hands; 36 yd from the healer, on the way to a shelter |
| ec | 72 | Arms | Harsh Winter | Lay on Hands |
| ec | 88 | Elemental | Cryo Surge | nothing |
| ee | 44 | Elemental | Glacial Tomb | nothing; in a shelter 53 yd from the tank, 44 from the healer |
| ee | 70 | Arms | Cryo Surge | nothing |
| ei | 36 | Elemental | Cryo Surge, 10 hits; Cleanse went to the Arms Warrior as it began | Blessing of Sacrifice, Lay on Hands (Blessing of Protection does not stop it); healer 8 yd off |
| em | 69 | Arms | Glacial Tomb | nothing |
| em | 92 | Elemental | Pulverize | nothing |

The rule `StaysBesideTank` did not reach ec and ee: both members were 40 to 46 yd from the tank when their shelter was chosen, so they were not in its reach.

## Open

- The shelter of a member already out of its tank's reach; why ready externals were held (i1903si's subject); the Avatar's slower loss; the damage in the wind.
- No guide change is proposed, so the set holds no guide patch.

`readers/` need the unpacked archives and logs in the work directory named in `base.py`; `ends.py` runs from a directory of its own, `deaths.py` with `common.py`.
