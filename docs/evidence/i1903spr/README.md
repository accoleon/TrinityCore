# i1903spr: the deaths outside The Hoardmonger in Den of Nalorakk +22 (offline)

Archive `zbl.sqlite` (14 keys, read only); reference log 26218741; b f j n are its party. No server ran: the build and the pure unit cases
are the only checks of the code. Tables by `tools/mplus-compare` (align, survival, healer, uses, taken, kills, abilities).

## Causes corrected

| # | where seen | cause | change |
|---|---|---|---|
| 1 | key n 88-90 s, key f 189-197 s | `FallsPastHealing` read the blow orders, whose `Short` covers a member's next deadly tick only: Razor Dive and Feast of Misery together never looked unhealable, and Healing Tide was ordered with the shaman at 6 % (key n) | `BotBlowHeal::OutlivesAll`: every certain beat of the next 12 s on every member against one heal after the other, group heals counted on all they reach |
| 2 | same | the healer's own order counted that one tick too, so a single heal always filled it | the order's blow is the whole train from the deadly tick on (`TrainOf`), less the healing between |
| 3 | key n 40.5-60.8 s, key f 18.7 s | above key level 21 the stand stays open up to 30 s when the tank steps over 8 yd off its point, and the members are walked back to that point meanwhile | `BotPullChainRules::CollapseSpent`: after 8 s of closing the members fight; the next pull's timing and packs carried to a boss are unchanged |
| 4 | key f 1775.8-1798.3 s | the Arms Warrior leapt to a caster, landed in the edge of the arena's door (4954.7, -4848.0), 5.3 yd off its middle; `DoorShutsBetween` took 5 yd round the middle as the sill, so the tank read `door_ready`, pulled, and the door shut the Warrior out, away from Zul'jarra's barrier | the sill is 5 yd deep and as wide as the door (10 yd to either side) |

## First gather, log against ours

| | log | b | f | j | n |
|---|---|---|---|---|---|
| stand open (s) | - | 5.4 | 18.7 | 1.5 | 28.3 |
| party damage 15-88 s (M) | - | 211 | 313 | 342 | 242 |

Damage taken by a member other than the tank is no higher than the log's (1.7-2.8 M against 1.3-3.7 M before absorbs); healing is
185k/s against 260k/s. In the 29 s after the first hit on the Spirit of Hunger the Outlaw Rogue of key n does 5.9 M, the log's 47.8 M.
The Starvation Effigy is a `kill_first` creature of the guide: the Arms Warrior's casts at it follow that order.

Feast of Misery (cast 1238687) has no PreventionType: no kick stops it.

## Tank, key n against the others

9-13 creatures strike it in every key, 10-13.5 M a 10 s; first uses (s):

| | n | b | f | j |
|---|---|---|---|---|
| Celestial Infusion | 26 | 28 | 23 | 22 |
| Niuzao, Purifying Brew | 33 | 43 | 27 | 29 |
| Fortifying Brew | 63 | 52 | 66 | 64 |

The tank of key n dies 10 s after its healer: pack size and cooldowns are not the cause.

## Single deaths

| key | hit | reading |
|---|---|---|
| f 1798 | Overwhelming Onslaught 1297793, 1217k | cause 4: the four behind the barrier took 155-371k of the same hit |
| j 1731 | Echoing Maul 1242887, 1028k of 986k health | size right (Arms, a hit: log 805k, ours 934k); it bore the mark and stood apart. Die by the Sword was used 67 s before. Not changed |
| l 585 | Earth Bolt 1241214 twice, 584k and 563k in 1.0 s | two Tenders cast at the shaman, one kick order at a time, both casts landed. Interrupts of the Tender in b f j n 79 %, log 82 %. Not changed |
| d 1519 | Volatile Flames 1309931, 278k | three totems alive up to 9 s (all waves: 3.8 s mean). Arms and Assassination walked 32 yd in 3.8 s: Charge and Shadowstep were refused `landing_ground`. Not changed |
