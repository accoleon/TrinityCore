# i1903gb: Nalorakk 246404, the tank's plan over the whole fight

Den of Nalorakk (map 2825), last boss, Brewmaster tank. Offline run: nothing here was measured in a fight on the server.

## Result

1. At our healing x1.0, x0.85 and x0.7, the corrected replay loses the tank in at most 0.5% of fights at +20, +22 and +24 **as our route plays the boss**. The "every fight loses the tank at 90-100 s" of `../i1903fh` came from the reference's hits, which include route pull 26 (Bonded Beasttamers, Loyal Saberfangs, Stormbound Mystic) fought on top of the boss. Our guide does not carry that pack.
2. With that pack on the tank, +24 loses the tank in 97-99.5% of fights at the second Forceful Slam (53 s): both Celestial Infusion charges and both Purifying Brew charges were already spent, Fortifying Brew had gone out at the first Slam.
3. The tank's rotation now knows when the next heavy boss cast at it lands (`tank_hit_ms`), holds Celestial Infusion for it and keeps a Purifying Brew charge. With the pack: 0%, 0% and 1.5% at x1.0, x0.85, x0.7.
4. Found on the way, from the code: a boss cast at its victim left the cooldown board when its cast **started**. Forceful Slam casts for 5 s and the external lane asks 2 s ahead, so no external was ever asked for it that way. The hit now stays on the board until it lands.

## The replay

`replay.py` (method in its head) corrects i1903fh's: our Brewmaster (`tank.py`) in place of the reference's logged tank hits, Fortifying Brew as `../i1903fr` made it, Rallying Cry 17%, one Frenzied Regeneration charge, `../i1903ft`'s defensive plan. `final.py`, 200 draws a row on a seed the choice did not use (`final.txt`):

| fights lost / tank lost | healing | before | after |
|---|---|---|---|
| +20, +22, our route or with the pack | x1.0, 0.85, 0.7 | 0 / 0 | 0 / 0 |
| +24, our route | x1.0, 0.85 | 0 / 0 | 0 / 0 |
| +24, our route | x0.7 | 2.5% / 0.5% | 2.5% / 0.5% |
| +24, with the pack | x1.0 | 97% / 97% | 0 / 0 |
| +24, with the pack | x0.85 | 99.5% / 99.5% | 0 / 0 |
| +24, with the pack | x0.7 | 99% / 99% | 3.5% / 1.5% |

**On our route the change gains nothing measurable**: the tank's lowest health is the same (median 27-28% at +24). At +20 with the pack its median low is worse, 49% to 40% at x1.0 (no death).

The reference tanks (`ref_tank.py`, `ref-tank.txt`): five cached kills, +21 to +25 (Blood, three Guardians, one Brewmaster); the +20 kill has no boss pull in its record. The +24 Brewmaster casts Celestial Infusion 4-6 s before every Slam, and Fortifying Brew at 91 and 218 s, just before the Slams at 93 and 223 s.

## On logged fights

The three logged +24 Brewmasters' own hits, 18 cells each (hits x0.85-1.1, healing x1.0-0.7), cells in which the tank dies (`final.txt`):

| boss | reference log (rules chosen on it) | second (held out) | third (held out) |
|---|---|---|---|
| Nalorakk | 16 to 8 | 12 to 7 | **9 to 11** |
| The Hoardmonger 241812 | 8 to 8 | 2 to 2 | 3 to 3 |
| Sentinel of Winter 244100 | 6 to 6 | 2 to 2 | 5 to 5 |

One of the two held-out logs gets worse. The two other bosses cannot change here: none of the logged hits of the casts `logs.py` lists for them (1234681, 1235125, 1235658) reaches the 90% threshold. On the server the threshold reads the spell's learned or data damage, which was not compared.

**The tank model is harsher than the logs.** With the logged casts and heals it still kills 3 of 9 tanks that lived (`check-model.txt`); with our rules, 7 of 9. `logs.py`, `grid.py` and `final.py` therefore add 100k healing a second under 85% health to the logged fights, the figure `../i1903fd` calibrated. Read these as a comparison of rules, not as death rates.

## Changes

- `tank_hit_ms(N)` (rotation gate): ms until the next boss cast at the bot as its victim lands with N% of its maximum health or more, before absorbs, Stagger and passing reductions; from the bosses' pending events and declared casts, for any tank and boss with a guide policy.
- `BotDefensivePlan::KeepLandingHits`, `NextTankHitMs`: the board's tank hits carry their damage and stay until they land. Victim casts without follow-up hit rows are on the board too, not asked externals for (`AskExternal`).
- `268_brewmaster.dsl`: Celestial Infusion in the last 5 s before a 90% hit; otherwise only with both charges, at 40% health or less, or with no such hit within 25 s. In the last 3 s the last Purifying Brew charge is kept, unless at 40% health.
- From the merge: an aura nobody removes releases a defensive kept for a later burst (`DefensiveHeldForWindow`).

`BotTankOrders` holds no defensives and `BotExternalPlan` no damage sizes, so nothing existed twice.

**Tried and not taken** (`grid.txt`): Fortifying Brew placed from the last Slam back, or at low health only: 2 of 24 cells better on the first two logs, up to 5 points higher lows with the pack, but 5% against 2% tank deaths with the pack at +25. Within the draws' spread, so its rule is unchanged. The Celestial Infusion lead matters: 9 s ahead loses 100% with the pack at +25, the built rule (5 s) 7-8%.

**Not done**: healing potion, Healthstone and Spirit Link Totem are not placed by this plan (potion stays at 25% health; the replay has no Healthstone). Only the Brewmaster's rows use the gate. The other tanks' walls already go out by defensive order; their short mitigation was not modelled.

## What is left

- +24 at x0.7, our route: 2.5-3% of fights lost, first deaths spread over all members at 130, 150 and 190-200 s. The second Fury of the War God (124-136 s) has no raid cooldown. Healing Tide Totem at 59 and 189 s instead of 43 and 183 s gives 1.5% against 3.0% of 400 (`raidgap.txt`), 6 fights against 12: not enough to change the plan.
- With the pack at +24 x0.7: 1.5% tank deaths near 60 s, Stagger and Saberfang swings, everything spent.
- +26: at x0.85 and x0.7 the Shaman or Rogue dies first in every fight (`choose.py`). Not worked on.

## What it cannot show

- Whether the gate reads as intended in a fight: it was compiled, booted and unit tested as pure rules, never evaluated against a live boss.
- Real healing with the pack: those rows use fixed healing rates taken from the logged Brewmaster fights.
- What the externals now asked for Forceful Slam do to the healer's other casts; the replay has no external on the tank.
- At low keys the Slam is under 90% of health (42% in the `i1903j` archive), so the hold is off there and a low-key run cannot test it.

## For the later party run (+20 or higher)

`DB` = the run's event archive, `RUN` its id.

| number | command | expected |
|---|---|---|
| Slam casts | `sqlite3 DB "select t from event where feature='timeline' and type='enemy_cast_begin' and run_id=RUN and payload like '%1297797%'"` | 23, 48, 88, 113, 153, 178, 218 s after the pull |
| Celestial Infusion | `sqlite3 DB "select t from event where feature='metrics' and type='aura' and run_id=RUN and payload like '%\"what\":\"apply\"%' and payload like '%1241059%'"` | one 0-5 s after each Slam cast begins, or already standing |
| the Slam on the external lane | `sqlite3 DB "select t,payload from event where feature='controller' and type='external_plan' and run_id=RUN and payload like '%1297797%'"` | a row for each Slam |
| tank's lowest health | `min(hp/max_hp)` over its `damage`/`taken` rows | about 50%, 40%, 28% at +20, +22, +24 |

## Running the scripts

`norm.py` and its inputs in `/tmp/i1903fd` as `../i1903fd/README.md` says, then `PYTHONPATH=/tmp/i1903fd python3 final.py 200` (also `grid.py`, `logs.py`, `check_model.py`, `raidgap.py 400`, `choose.py 100`). `ref_tank.py`: `uv run --with click --with rich --with zstandard python i1903gb/ref_tank.py` from `docs/evidence`. Checks: `checks.txt`.
