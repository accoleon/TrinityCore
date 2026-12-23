# i1903nd: the Holy Paladin of our +20 and +24 parties against the logged +24 run

Base c70548b842f. Before = the eight keys of `docs/evidence/i1903mj`; log = nMqTCFLx9XH31vG6#14, the only Den of Nalorakk log with a Holy Paladin and cached healing, so one
player is the source of every figure for this specialization. No key ran on this branch; the changes were checked on training dummies.

## The healing gap is mostly need

| | log +24 | ours, six keys |
|---|---|---|
| members' health lost to damage, % of maximum a second | 21.7 | 8.8 to 12.4 |
| absorbed | 11.0 | 6.3 to 7.2 |
| seconds a minute a member is under 50 % / 35 % | 6.1 / 2.0 | 0.8 to 3.8 / 0.1 to 0.8 |
| raw healing k/s, effective, overheal | 230, 141, 39 % | 254, 94, 63 % |

The raw figure of ours holds the copies of Beacon of Light that slice i1903mw removed. `tables/bands.txt`, `tables/healing-per-spell.txt`.

## Causes and corrections

| ability | log | before | after (dummies) | cause |
|---|---|---|---|---|
| Word of Glory critical share | 43 % of 229 | 0 of 829 | 31 % of 61, 35 % of 79 | `Unit::SpellCritChanceTaken` returned 0 for every spell without a defense type |
| Sacred Weapon, Sacred Word, Radiant Aura, Light of Dawn | 35, 37, 54, 36 % | 0 | 36, 41, 40, 29 % | same |
| Divine Guidance 1310389, Preternatural Antivenom 1305921 | 31, 30 % | 0 | 30, 39 % | same, no coefficient in the client data: named in `SpellMgr.cpp` |
| Greater Judgment 414019, plain / critical / Infusion / both | 21.7 / 42.5 / 74 / 135-143k | 21.7k only | 21 / 41 / 72 / 146k | Infusion of Light's effect 3 and the shield's critical strike had no handler |
| Consecration strikes a Judgment | 13.6 (up to three areas at once) | 8.3 | areas overlap, one paladin 13 | each Judgment removed the last area; 414113 says the limit does not apply |
| Lay on Hands | 4 casts, at 4, 20, 23, 64 % health | 52 casts, 2 at 35 % or less, 86 % overheal | replay: 23 | the row's 25 % was the projected health |
| Judgment with the lowest member at 35-75 % | 2.2 to 3.0 a minute | 5.8 to 6.2 | not measured | the row took it from 35 % on; now 60 % |

The rule for a heal without a defense type - critical only as a direct heal with a coefficient - agrees with the 44 pairs of spell and specialization of the
cached logs (`readers/logs.py`), Restoration Shaman included, but for the two named above and Vampiric Strike 434422 (34 % in the log, 0 ours), which is Blood's and is left.

## Avenging Wrath

It is not held back: 23 to 32 casts in each full key, one every 90 to 120 s, 0.7 to 0.9 a combat minute against 0.63. The `Combat.metrics.aura` rows, which i1903mw's reader
counts, exist for some of the casts only (key aa: 23 casts, 8 or 9 applications). `forced_within_cooldown` holds it for good in ba and bc alone, where the tank
walks between two spawns and the forced pack ahead is never reached.

## The deaths

`tables/deaths.txt`: 18 deaths with a living paladin. Twelve are single hits of 80 to 190 % of maximum health (Poison Spear Volley, Pulverize, Onslaught, The Hoardmonger's
1235125, a Spirit's melee); no heal answers those, and i1903mu corrected most of their causes. The six of ab at 252 to 503 s are Spirits of Hunger with Lay on Hands spent at
100 % (166 s) and 41 %. Aura Mastery at the Glacial Revenant (ac 964 s): the paladin saw neither the member nor the tank (line of sight), shelters 66 yd apart.

## Events to read in the next full keys

`Combat.heal.done` of 85673, 1310389, 1305921, 441590, 447246: `crit` true on about a third. `Combat.damage.taken` `absorbs` 414019 above 25k. `Combat.damage.done` 81297: hits
a Judgment near the log's 82 at equal targets. `Combat.heal.cast` 633: `now_pct` 35 or less, except on the controller's order.
