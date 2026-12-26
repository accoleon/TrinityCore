# Route `log-22980036` beside `blood`, fourteen +21 keys

Den of Nalorakk, one build (`bots` efecb5d1db14, guide data only), one wave of 14 keys at once, 7 per route, the same five characters' build and gear.
Limit 1920 s. Log 22980036 is a +21 key of the same five specializations: 1518 s, 3 deaths. All tables read the key to its end or second 2000.

## The route

`den-of-nalorakk.guide.patch` adds `named_route 16 log-22980036`: 41 pulls, 7 pull chains, 3 passages, Bloodlust at pulls 9 and 30.
`tables/chains.txt`: no creature that died in the log is off the route, and the pulls stand in the order of the log's first blows.
`tables/log-22980036.txt` holds the log second by second (first blows, casts at the objects, the tank's way).

One difference from the log: pulls 36 and 37 (11000483 and 11000642-645, chain 16360, 46 enemy forces) are fought here. The log's party runs past both:
the Warbringer is struck at 1073 s and dropped by Shadowmeld at 1076 s, the pack is passed under the Shroud (1084 s) that also covers the causeway.
Our Shroud (15 s) does not cover both, and our Death Knight has no Shadowmeld. A passage that holds the Warbringer was tried in the first look:
`passage.means passage=3 means=pull offers=hold:nobody`. From the pack's decision to the causeway's passage the route takes 64 s (median, `Group.pull.capacity` to `Group.passage.means`).

The same route was not played before. Route `wide` is an altered version of it.

## Keys (`tables/keys.txt`)

| key | route | time s | in time | deaths | forces | The Hoardmonger | Sentinel of Winter | Nalorakk |
|---|---|---|---|---|---|---|---|---|
| na | log-22980036 | 1879 | yes | 1 | 825 | 389-627 | 1095-1304 | 1642-1864 |
| nb | log-22980036 | 1721 | yes | 0 | 792 | 311-544 | 988-1195 | 1535-1721 |
| nc | log-22980036 | 1794 | yes | 0 | 799 | 289-518 | 1012-1229 | 1586-1794 |
| nd | log-22980036 | 1985 | no | 3 | 792 | 334-557 | 998-1214 | 1728-1940 |
| ne | log-22980036 | 1762 | yes | 0 | 792 | 307-529 | 956-1172 | 1548-1762 |
| nf | log-22980036 | 1729 | yes | 0 | 792 | 315-548 | 980-1185 | 1531-1729 |
| ng | log-22980036 | 1737 | yes | 0 | 800 | 307-526 | 978-1186 | 1532-1737 |
| ba | blood | 1816 | yes | 0 | 761 | 251-483 | 1026-1237 | 1607-1816 |
| bb | blood | not finished at 2000 | no | 1 | 782 | 354-570 | 1434-1634 | not killed |
| bc | blood | 1782 | yes | 0 | 750 | 205-439 | 988-1191 | 1570-1782 |
| bd | blood | 1916 | yes | 0 | 750 | 225-458 | 1113-1327 | 1705-1916 |
| be | blood | 1833 | yes | 0 | 770 | 312-521 | 1078-1285 | 1623-1833 |
| bf | blood | 1919 | yes | 0 | 775 | 292-514 | 1184-1387 | 1708-1919 |
| bg | blood | 1734 | yes | 0 | 750 | 200-434 | 976-1182 | 1526-1734 |

No wipes. Median time with penalty: `log-22980036` 1762 s (1721-1985), `blood` 1833 s (1734 to over 2000). In time: 6 of 7 each.
Keys with a death: 2 and 1. An exact rank test over the 14 times gives p = 0.21: the times do not separate the routes.

## Seconds beside log 22980036 (`tables/sections.txt`)

Fight / out of combat / total, medians of 7 keys; worst total. No key wiped.

| place | log-22980036 | worst | blood | worst |
|---|---|---|---|---|
| start | 0 / -1 / -1 | -1 | 0 / -1 / -1 | -1 |
| first gather | -11 / -8 / -19 | -10 | -16 / +7 / -10 | +13 |
| second gather | +70 / +26 / +88 | +180 | +1 / -6 / -7 | +115 |
| third gather | -6 / 0 / -6 | +12 | +8 / 0 / +8 | +74 |
| The Hoardmonger | +23 / 0 / +23 | +32 | +26 / 0 / +26 | +28 |
| walk to the valley | 0 / +2 / +2 | +26 | 0 / -3 / -3 | +24 |
| valley | +4 / -6 / -3 | +17 | 0 / +1 / +5 | +8 |
| snow field | -17 / +11 / -9 | +35 | +61 / +58 / +87 | +229 |
| ridge | +39 / +5 / +46 | +86 | +81 / 0 / +81 | +241 |
| Sentinel of Winter | +24 / 0 / +24 | +33 | +21 / 0 / +21 | +28 |
| walk to the stairs | +1 / -29 / -28 | -26 | 0 / -28 / -27 | -26 |
| stairs and causeway | +67 / +33 / +101 | +104 | +62 / +33 / +95 | +108 |
| Loa Speaker Nanea | +40 / -23 / +17 | +192 | +48 / -23 / +25 | +55 |
| Nalorakk | +27 / 0 / +27 | +42 | +29 / 0 / +29 | +32 (6 keys) |
| sum of the medians | **+262** | | **+329** | |

Route `log-22980036` gains 96 s on the snow field and 35 s on the ridge, and loses 95 s between the second gather and The Hoardmonger.

- **Snow field.** Shroud passes the Frostfangs and both Glacial Revenants (12195069, 12195070) in 7 of 7 keys, none awake. `blood` fights there, and its draws wait on
  the two patrols: bb `patrol_pass result=holds wait_s=29`, then `walk_plan result=ended why=timeout` at 986 s, and the revenants join at 1027 s; bd stands 733-833 s without a blow.
- **Second gather to The Hoardmonger** (`tables/hoardmonger.txt`, `tables/gate.txt`): 127 s from the cleared gather to the boss against 56 s.
  `blood`'s helpers empty barrels 11000453 and 11000479 at 72-91 s, on the way to its second gather. On the new route only the berry bush is gathered before the second gather
  is dead; the other five offerings follow one after another. In nb, nc, nd, ne, nf the tank walks to barrel 11000479 and pulls 11000553, 11000558, 11000566, which are not on the
  route and did not die in the log; in na and ng it goes to salmon pool 11000498 and pulls the Spirit of Hunger 11000593. The log's Rogue is 4 yd from barrel 11000453 at 209 s
  and nobody is seen within 25 yd of 11000479 (`tables/logoffer.txt`).
  The log fights pulls 14 and 15 from 199 s, while the offerings are placed (209-226 s); ours are struck at 255-288 s (na 358 s), and The Hoardmonger wakes at 289-389 s against 238 s.

## Where the new route's party does something else than the log (`tables/gathers.txt`)

- **Gathers.** Every first `Group.pull.capacity` decision takes the whole chain (`reason=given`, `parts=1`), in all 7 chains of all 7 keys. No gather is cut by the forecast.
- **Draws that stop at a shelter** (`pull.chain result=stop why=shelter`): chain 16220 in nf 735 s and ng 711 s, chain 16310 in na 939, nd 876, ne 833, nf 831, ng 853 s.
  All creatures but The Winter Squall 12195087 stand in the fight by then; in na and nf it is struck 87 and 83 s after them (1021 s, 911 s).
- **Chain 16310 in nc** is drawn in two parts: ten seconds after the passage ended the two Glacial Revenants it had passed join (808 s), and pull 31 is fought with them.
  Pulls 32-34 are decided at 876 s.
- **Passages.** 1, 2 and 3 are passed in 7 of 7 keys, 1 and 3 under Shroud; no passage was refused.

## First deaths (`tables/deaths.txt`)

| key | second | member | killer | stood ready | yards to healer / tank |
|---|---|---|---|---|---|
| na | 180 | Arms Warrior | Keen-Eyed Striker 241816, Razor Dive 1238439, 6 hits, 0.95 M in 6 s | Blessing of Sacrifice; own Die by the Sword on cooldown | 3 / 7 |
| nd | 1439 | Subtlety Rogue | Volatile Totem 272074, Volatile Flames 1309931, 6 hits, 1.43 M in 6 s | nothing | 4 / 2 |
| nd | 1557 | Subtlety Rogue | Stormbound Mystic 245139 (Lightning Bolt) and Bonded Beasttamer 245145 (Shoot) | Feint, Blessing of Sacrifice (refused: line of sight), Lay on Hands | 131 / 129 |
| bb | 146 | Holy Paladin | Spirit of Hunger 245855, Feast of Misery 1238725, 4 hits, 0.69 M in 6 s | nothing | - / 10 |

- na: the Striker 11000579 was dead at 173.3 s and the pull `cleared` at 174.0 s. Its bleed ran on: seven more ticks of 0.17 M took the Warrior from full health to 0 by 179.8 s.
  The Paladin, 3 yd away, landed no heal between 172.1 and 179.8 s (`rotation.fight_end` 174.0 s; Flash of Light on another member at 179.8 s). Recovery held the tank 23 s, then the Spirit of Hunger 11000565 came
  on its patrol and was fought to 258 s, with three of the six offerings still to gather at its start; the boss started at 389 s.
- nd: the Rogue was raised at 1441.6 s and fell again 0.3 s later in the same Volatile Flames. The run's recovery released the corpse (`death.held rule=RecoveryRelease`), so it
  ran back from the entrance alone, woke Nalorakk's carried pack (`pull.carry result=woken`) at 1552 s and fell the third time. Second 1573-1700 passes without a fight. That is the +192 s
  at Nanea and the late key.

## Going on for +21

The times and deaths of these 14 keys do not choose a route. The places do say what each one lacks: the new route is ahead by 139 s of the medians' sum from The Hoardmonger on and
72 s behind before it, at a place that guide lines and the gate's choice of offerings decide.

## Files

- `set.stage`, `look.stage`, `look-stairs.stage`: the parties. `route-rows.check`: the route's rows on the server.
- `readers/`: `common`, `deaths`, `keys`, `changes` and `sections` are the earlier sets' readers; `gathers` reads every chain of both routes; `gate`, `hoardmonger`, `logoffer`, `logway` are new.
- `tables/report.md`: `mplus-run report` beside the last `blood` set at +21.
