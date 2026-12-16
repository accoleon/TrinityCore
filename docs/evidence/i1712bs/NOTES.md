# i1712bs - Ravenous Feast damage 0.30 of the reference: cause and fix

## What the 0.30 compared
`telemetry encounter N --ref` row 1290662 compares **damage taken per second over the kill** (ours 10.2-10.9 k/s
over 165-170 s vs vNkX 33.9 k/s over 160.2 s), i.e. the kill's total. Per strike (retail): one fixed pool split
evenly among the players hit, then armor/absorbs per player. Retail strikes per cast 3 (6 per kill, 9 in c8N6);
ours 3 (6 per kill). Players per strike: vNkX 10-14, other raid finder kills 4-16; ours 12-19.

## Pool per strike (players hit x the largest unmitigatedAmount) - `retail-feast-pools.txt`, `feast_pool.py`
| difficulty | raid size | pool | / (base points x CreatureSpellDamage per point) |
|---|---|---|---|
| raid finder (CT 7360: 308506.66 x 0.709 x 1.532 = 3351/pt) | 25 | 1,553,168 (4 kills) | 180 x 3351 x **2.575** |
| raid finder | 25 | 1,478,610 (vA1k, c8N6 casts 1-2) | 2.575 x 0.952 |
| normal (CT 7359: x0.822 x1.733 = 4394.7/pt) | 10 | 791,052 | 180 x 4394.7 x **1.000** |
| normal | 16 / 17 / 19 / 21 / 24 | 1,289,421 / 1,306,599 / 1,538,603 / 1,622,896 / 1,860,120 | 1.630 / 1.652 (=1.735 x0.952) / 1.945 / 2.052 (=2.155 x0.952) / 2.352 (=2.470 x0.952) |
| heroic (CT 7363: x2.003 = 6179.4/pt) | 13 / 26 | 2,193,990 / 4,471,404 | 270 x 6179.4 x **1.315** / **2.680** |
| mythic (CT 7362: x1.173 x2.303 = 8334.2/pt) | 20 fixed | 4,403,380 | 555 x 8334.2 x 0.952 (no group factor) |

Every flex value is `1 + 0.105 x (players - 10)` (Difficulty MinPlayers 10), alone or x0.952 (a modifier on some kills,
not the group size; both raid finder kills with it have a Rogue). The core already applies this factor to flex boss
health (`InstanceMap::GetGroupSizeHealthFactor`). Other twin spells do not scale: Toxic Fumes 12 -> 40,212,
Stone Breaker 40 -> 134,038, Caustic Globule 30 -> 100,529, Corrosive Spit 55 -> 184,303 at 25 players (3351/pt).
Ours before: 180 x 3351 = 603,180 per strike (Server.log share x players: 13 x 32,130 = 417,690 after armor) = 0.388 of retail.

Ruled out: Eternal Venom consumption adds no damage (the pool is the same on strikes 2-3, which consume nothing);
Feasted 1310096 has 0 base points outside Heroic/Mythic; strike count (3) and period match; split divisor counts players only (i1712bq).
No tooltip number exists (research run: Wowhead lists 180/270/555 only, no hotfix for Feast).

## Fix (0a9dd0e412)
`spell_ithraz_ravenous_feast_strike::StrikeDamage` multiplies 1290662 effect 0 by the flex factor on a difficulty with
MinPlayers < MaxPlayers (raid finder, Normal, Heroic), players = the map's non-GM players clamped to Min..Max.
Server.log after: `split among 13 (strike 1553170)`.

## After wave (0a9dd0e412, fresh roster twin-fangs-3x-fresh.stage, 3 concurrent raid finder raids)
| pull | kill s | deaths | Feast k/s (ref 33.9) | ratio | hits (ref 74) |
|---|---|---|---|---|---|
| before i1712bq 4 / 5 / 6 (bf589536b4) | 170.1 / 165.5 / 168.7 | 0 / 0 / 0 | 10.4 / 10.9 / 10.2 | 0.31 / 0.32 / 0.30 | 87 / - / - |
| after 1 | 169.6 | 0 | 26.3 | 0.78 | 87 |
| after 2 | 177.3 | 0 | 24.0 | 0.71 | 76 |
| after 3 | 184.2 | 0 | 24.6 | 0.73 | 96 |

Per strike taken before absorbs (`after-feast-strikes.txt`): ours 0.69-0.79 M; vNkX cast 1 0.78 / 0.82 / 0.78 M
(amount + absorbed). The remaining per-second gap: vNkX's Vexhul died at 144.5 s, so its second Feast ran under
Uncoiled Wrath 1308711 (3-4 stacks, pool x1.3 / x1.4: 0.94-1.10 M per strike); our kills (170-184 s) have both twins
alive at the second Feast and last longer. Expected ratio with equal strikes: 2/2.37 x 160/177 = 0.76.
