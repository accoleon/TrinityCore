# Restoration Shaman healing in trash gathers of Den of Nalorakk

An offline analysis with one rotation row changed. No party ran: every effect below comes from a replay of recorded gathers.

Ours: archives i1903dd, df, dg, dj, dn (`RAW-WINDOWS.md`), 107 gathers of 7 and more creatures. Reference: the cached +24
(Warcraft Logs actor events with heals), and casts only for the +25 and the +22. The +23 and the +21 play a Holy Paladin. So **every
healing figure of the reference comes from one kill**, 166 s of it at a loss of 300k/s or more.

## Result

1. Most of the gap 127k/s against 248k/s is need: our healer spends most of a gather with everybody above 80%. At equal loss it is much smaller.
2. The largest part that was ability is already fixed in the merged tree (`../i1903dp`): in the replay, a member dies in 13.2 points
   fewer fights at a loss of 400k/s.
3. One row is changed here: Nature's Swiftness 378081 for an endangered member. Its gain is small, 2.5 points at 400k/s.
4. It saves **none** of the recorded tank deaths and 0-3 (without a potion 2-5) of 146 recorded healer deaths. Healer throughput is not what
   decides these fights: the first death is a burst, 1.5-2.1 s (median) from 80% health to death.

## Equal need (`casts.txt`, `lowest.txt`, `loads.txt`)

Effective k/s (with overhealing), seconds with 7 and more creatures alive and the healer alive:

| health lost by the party a second | reference +24 | ours |
|---|---|---|
| 100-200k | 25 (41), 17 s | 75 (223), 276 s |
| 200-300k | 43 (53), 11 s | 106 (266), 345 s |
| 300-500k | 166 (228), 29 s | 164 (305), 766 s |
| 500k and more | 324 (430), 137 s | 284 (385), 837 s |

| lowest living member | reference: seconds, loss, effective | ours |
|---|---|---|
| 80% and more | 55 s, 595k, 176k | 1309 s, 300k, 83k |
| 60-80% | 78 s, 711k, 233k | 545 s, 558k, 242k |
| 40-60% | 48 s, 587k, 314k | 300 s, 691k, 360k |
| under 40% | 13 s, 921k, 563k | 176 s, 790k, 434k |

Ours is behind above 80%, where the reference casts Healing Wave (14.2 against 4.1 a minute) and we cast Chain Lightning (8.9 against 2.2),
and under 40%, where it presses Nature's Swiftness 9.5 a minute against 2.7 (13 s of reference: two presses).

**Riptide, Unleash Life and Stormstream Totem are not rare in trash**, unlike at The Hoardmonger. Casts a minute at a loss of 500k and more:

| | +24 | +25 | +22 | ours |
|---|---|---|---|---|
| Riptide | 7.0 | 9.3 | 10.8 | 9.0 |
| Unleash Life | 2.2 | 2.1 | 4.6 | 2.4 |
| Stormstream Totem | 0.9 | 3.1 | 1.5 | 1.9 |
| Chain Heal | 11.8 | 22.8 | 20.0 | 10.7 |
| Healing Wave | 11.8 | 7.2 | 1.5 | 6.2 |
| Healing Stream Totem | 4.4 | 7.2 | 3.1 | 2.9 |
| Purify Spirit | 1.8 | 0 | 0 | 5.2 |
| Nature's Swiftness | 0.9 | 0 | 3.1 | 1.4 |
| all | 53 | 63 | 68 | 48 |

Time (`time-use.txt`): ours is casting or in the global cooldown 89% of the time, the references 79, 89 and 87%. Cast times and mana do not explain a gap.

## Causes, by healing a second (`spells.txt`, `amounts.txt`; loss 300k/s and more, effective k/s, reference / ours)

| cause | reference / ours | state |
|---|---|---|
| Healing Tide Totem heals (114942) do not exist | 20.4 / 0 | fixed since, `../i1903dp` |
| Healing Wave: fewer casts (13.4 / 8.2 heals a minute), taken by Purify Spirit and by Chain Lightning | 48.9 / 28.4 | spell choice; no other order gained in the replay |
| Healing Stream Totem | 35.0 / 17.6 | the same amount at equal health; ours lands more on full members |
| Earth Shield never critical, no Earthliving bonus | 14.2 / 6.6 | fixed since, `../i1903dp` |
| Spirit Link's heal 98021 | 9.1 / not in our log | not a proven gap: our event log does not show it |
| Earthliving never critical | 9.5 / 5.3 | fixed since; about 20% at equal health stays unexplained (1-2k/s) |
| Healing Rain 17-20% low | 21.9 / 19.8 | fixed since, `../i1903dp` |
| Rune of Unleashed Fire and of Lingering too large | 2.5 / 6.9 | fixed since, `../i1903el`; this **lowers** our healing |
| Chain Heal, Riptide, Ancestral Awakening | 84 / 86 | equal; ours overheals more (36% against 18%) |

No new wrong core amount was found.

Targets (`choice.txt`): 96 of 797 casts went to a member projected 15 or more points better than the worst one, 43 of them through the role
bonus. Ranking by need alone changes nothing in the replay (`variants.txt`, `base need`), so the ranking stays.

## Change

`contrib/bots/rotations/native/264_restoration.dsl`: Nature's Swiftness, ready, for a member in the existing bands of an endangered member, before the granted
Stormstream Totem. Its older rows stand below that block, whose Healing Wave always takes the global cooldown, so nothing pressed it in
the seconds it helps most. The next Healing Wave is instant and its use grants a Stormstream Totem. The row also reaches The Hoardmonger's healer.
`tests/game/BotRotationDslFiles.cpp` holds the order.

## Before and after in the replay (`final.txt`, 24 seeds; `paired.txt`, 40 seeds)

`sim.py` plays the rows of the .dsl file on recorded losses. "Recorded builds" = i1903dj's rows and amounts. Each cell: effective k/s, share of
fights in which a member dies.

| loss | gathers | recorded builds | merged | with the change | reference +24, recorded | ours, recorded |
|---|---|---|---|---|---|---|
| 200k | 7-10 | 76, 2% | 82, 1% | 82, 1% | 24 (1 window) | 96 (59) |
| 300k | 7-10 | 116, 17% | 126, 8% | 127, 8% | 65 (2) | 139 (69) |
| 400k | 7-10 | 146, 57% | 163, 41% | 165, 39% | 103 (2) | 167 (66) |
| 200k | 11-16 | 76 | 79 | 80 | none | 132 (3) |
| 300k | 11-16 | 112 | 120 | 121 | 155 (1) | 155 (5) |
| 400k | 11-16 | 142 | 152 | 158 | 182 (1) | 155 (9) |
| any | 17 and more | no data | no data | no data | none at these losses | none |

The recorded columns are 10 s windows of the given loss +-50k (`loads.txt`). There is **no gather of 17 and more** with 25 s before its first
death, and 11-16 rests on 6-8 gathers. The reference has one to three windows a row, so it is no benchmark at these three losses.

The gain by gather (40 seeds of one gather are one observation; 95% interval over gathers):

| loss | a member dies, recorded > merged | merged > with the change | effective k/s, merged > with the change |
|---|---|---|---|
| 300k | -8.3 [-10.3, -6.4] | -0.9 [-1.5, -0.3] | +0.9 [+0.4, +1.4] |
| 400k | -13.2 [-16.2, -10.3] | -2.5 [-3.5, -1.5] | +2.8 [+1.9, +3.7] |
| 500k | -8.9 [-11.1, -6.8] | -2.6 [-4.0, -1.3] | +3.9 [+2.9, +5.0] |

The interval covers the choice of gathers, not the errors of the replay, and the row is the pick of about 25 variants tried on the same gathers, so
its gain is more likely over- than understated.

| replay of recorded deaths | before | after |
|---|---|---|
| healer, `../i1903es`, 146 deaths, with a potion (`es-replay.txt`) | 51 left | 51 (heal 0.3 or 0.7 s after the need), 48 (1.2 s) |
| the same without a potion | 72 | 70, 70, 67 |
| tank, `../i1903fd`, dd df dg dn, healer in reach / as logged (`tank-replay/`) | 5 / 18 | 5 / 18 |
| tank, dj | 16 / 19 | 16 / 19 |

`HealingSeen` (`capacity.txt`), the best 20 s and the limit `BotGatherCapacity` would learn: recorded gathers give a limit in 1 of 107 (251k). In the replay the median
limit at 300, 400 and 500k is 215, 264, 271k merged and 226, 266, 273k with the change: no real difference. The seed of 245k stays.

## Tried without gain (`variants.txt`, `combos.txt`, `ns-hold.txt`, `greedy.txt`, `sensitivity.txt`)

At 400k, effective k/s against 164-165: targets by need; the spell with the largest value for the next seconds (153-157); Healing Stream Totem as an instant heal in danger; no Ancestral Vigor rows; no Healing
Wave on a dealer; Healing Wave on the tank first; Chain Heal from three injured; no leading Riptide; wider and narrower bands; Unleash Life,
Stormstream, Healing Stream or Riptide saved for danger; five combinations; Nature's Swiftness saved for danger while the other rows keep it for a hurt member (0.4 points of fights). Even a healer that is never idle
reaches only 170, and no dispels 167.

**Open option, not taken**: without the row that presses Nature's Swiftness while the healer stands in the opening, a member dies in 1.5 points
fewer fights at 400k and 0.4 at 500k, and in 0.2-0.3 points more at 300k (`ns-hold.txt`, `ns_nostand`). The reference does press it in the opening, and the gain is
inside what the choice among so many variants can produce.

## What this cannot show

- The replay is below the record: over 107 gathers 117k/s effective against 152k/s, 259 against 316 with overhealing (`validation.txt`). Read its differences, not its levels.
- Recorded losses do not react to the heals: no kiting, no defensive of another member, no changed pull.
- Loads are made by thinning or adding recorded hits, so 400k/s is 400k/s of the recorded kinds of hits.
- The replay assumes the row's cast succeeds. `party-before.txt` counts what bots did; whether the new row fires in time needs a party.
- The commit message of the row gives 38% > 35% at 400k; that was before the rune amount in `sim.py` was corrected. The figures here replace it.

## For one later combined party run

`python3 party.py ARCHIVE.sqlite RUN[,RUN]` on an unpacked archive. Before (`party-before.txt`, dj w5, dn, df):

| number | before | expected with the change |
|---|---|---|
| endangered moments with Nature's Swiftness within 2.5 s | 29 of 201, 10 of 44, 49 of 348 (15%) | higher; its 60 s cooldown caps it, so compare the next row too |
| Nature's Swiftness presses with a member endangered | 33 of 108, 7 of 48, 44 of 260 (20%) | higher |
| Healing Tide 114942 heals | 0 | more than 0 (the fix of i1903dp) |

Deaths and healing a second are **not** a check of this row: 2.5 points of fights is far below what one run can resolve.

## Reproduce

`run.sh` rebuilds every table (about 8 minutes; the sources it needs are in its header). `PYTHONHASHSEED=0` is needed for identical figures. `checks.txt`: build, boot, tests.
