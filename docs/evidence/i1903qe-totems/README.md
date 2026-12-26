# Searing Magma, Volatile Flames and Rotten Ground: how often they strike

Seven +20 logs against 39 full +20 keys (archives pb, pg, pd, pn), then one wave of 16 parties on 983112799597. Commit "Nimble Flurry passes
an enemy area damage does not reach" is later than the wave: not built into the server, not played.

| | log | before | wave |
|---|---|---|---|
| Magma Totem: casts a caster minute | 3.71 | 3.98 | 3.78 |
| Magma Totem: life, median s | 2.13 | 0.43 | 1.01 |
| Searing Magma: strikes a totem | 9.0 | 1.1 | 4.7 |
| Volatile Totem: casts a caster minute | 1.86 | 1.85 | 1.86 |
| Volatile Totem: life, median s | 5.3 | 3 | 7.3 |
| Volatile Flames: strikes a totem | 8.6 | 3.4 | 23.0 |
| Rotten Supplies: hits a Gatherer minute | 3.51 | 3.46 | 3.41 |
| Rotten Ground: ticks a throw | 0.31 | 0.05 | 0.09 |

- Logged area casts placed within 6 yd of a totem strike it 0 times (285 at Magma, 81 at Volatile: `area-casts-near-logs.txt`). Of 1174 waves that
  struck 3 or more creatures round a Magma Totem 65 struck it too, by Aflame, Keg Smash, Rampant Ferocity and the like (`area-strikes-logs.txt`).
  Ours died to area damage.
- The logged Volatile Totems stand on 29 places (`spots.json`, Warcraft Logs coordinates; the world's x is its y, the world's y its -x).
- Rotten Ground is the members' doing: they leave the spot at the hit (`BotHazard::NotePendingImpact`), 6 yd in the first second against 3 yd.
  It costs no damage (`rotten-damage-after-hit.txt`).

## Open
- Volatile Totems far from the tank get no target order for up to 30 s. 32 deaths in 5 fights of Loa Speaker Nanea, 26 of them by Volatile Flames;
  none in 29 fights before (`volatile-each-totem-wave.txt`). Read in the code: she has no `bot_encounter` row, so her fight is planned as trash; a
  kill-first creature more than 8 yd from the tank is `Away` and ranks after her (`BotAITargetOrders.cpp`), and the walk to an `Away` creature is
  given only for one with `CastLossPct` (`BotTargetPlanner.cpp`), which this totem has not. The wave agrees: a dealer holds an order on it in 85 % of
  the samples at 8-12 yd from the tank and in 6-20 % past 24 yd (`tank-distance-orders-wave.txt`). At 0-8 yd it is 25-50 %, which this does not
  explain. No changed build has tested it.
- Nimble Flurry still struck Magma Totems in the wave (`area-strikes-wave.txt`).

The totem parties begin past the Sentinel (`cleared 3207,3208`, `pulls_done`): no totem stands in the first 260 s of a key.
`readers/` read pickles that `dump.py` writes from the Warcraft Logs cache, and unpacked archives, under `/tmp/qe`.
