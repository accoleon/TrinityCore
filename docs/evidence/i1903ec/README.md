# Periodic effects: the partial last tick and the period at a refresh (offline)

Logs: `Rq8vjW6TXLaMwYPA#1` and the 23 other Den of Nalorakk reports in the Warcraft Logs cache, 2.8 million events.
No party was staged; every "after" value is arithmetic on logged periods and durations.

## The rule

| question | retail | evidence |
|---|---|---|
| last tick at expiry | yes, within 60 ms of the removal, at the elapsed share of the period | `auras.txt`: Earthliving 314 of 314, Riptide 132 of 132, Rake 155 of 156, Frantic Frenzy 168 of 168 |
| its size | share x a full tick; it can be critical | `lastticks.txt`, `fit` = size over share: Blood Plague 1.00, Deep Wounds 1.03, Rake 0.99, Rip 0.99, Riptide 1.00, Earthliving 1.00, Thrash 192090 1.00 |
| creature casts | the same | Toxic Spores 1234846 39 partial ticks, fit 1.00; Razor Dive 1238439 10, fit 1.02; Primal Echo 1246957 4 of 4, fit 1.01 |
| effects without haste scaling | the same, when a refresh or a changed duration leaves a remainder | Dreadful Wound 441812 149 partial ticks, fit 1.00; Venomfang 1306635 362, fit 0.98 |
| removed by dispel or death | no partial tick | Glacial Torment 1235549: 27 of 28 dispels without a tick, and the one tick is a whole one; Toxic Spores 0 of 6; deaths: no partial tick beyond single coincidences |
| the running period at a refresh | always kept: the next tick keeps its time | `auras.txt`, `refresh` rows: 2934 kept, 7 restarted, 46 other, with or without the pandemic attribute |
| the duration at a refresh, with `SPELL_ATTR13_PERIODIC_REFRESH_EXTENDS_DURATION` | the new duration + the time left, at most 30 % | `refresh.txt`: Rake 12000 -> up to 15600, Riptide 18000 -> 23400, Earthliving 9000 -> 11700 |
| without it, aura does not stack | the new duration **from the next tick** | Tear 391356 87 of 87, Deep Wounds, Frantic Frenzy 176 of 179, Rune of Lingering, Unseen Slash, Refreshing Drink |
| without it, aura stacks | the new duration from the refresh, so a remainder and a partial tick | Toxic Spores, Razor Dive, 1255577 |

No spell attribute switches the partial tick on or off. The pandemic attribute and the stack limit separate the refresh cases.
SimulationCraft agrees: `last_tick_factor` = min(1, time left / period); `DOT_REFRESH_PANDEMIC`; `DOT_REFRESH_DURATION` (next tick +
full duration).

## The change

- `PeriodicTickMath.h`: the clock (ticks left, share, pandemic duration), tested in `tests/game/PeriodicTickMath.cpp`.
- `AuraEffect::Update`: when the duration runs out, one tick at the elapsed share through the normal tick path; the share scales the
  amount after the done and taken bonuses and before the critical roll, armour and absorbs. An update runs a periodic effect
  only to the end of the aura, so the share does not depend on the update length. A share below 1 % (a rounded period) is no tick.
- `GetTotalTicks` is the ticks done plus the ticks the clock has left, no longer maximum duration / period.
- `Aura::CalcRefreshedDuration`: the refresh rules above. The core read the time left after the refresh had already reset it, so
  **every pandemic refresh got the whole 30 %**; it now gets the time that was left. This shortens late refreshes.
- Rolling periodic auras spread their remaining damage over the ticks the refreshed aura has, shares included (SimulationCraft's
  formula; the logs were not used to check amounts).
- The bots' heal and damage projections count the partial tick (`LastTickShareWithin`).

Covered: PERIODIC_DAMAGE, PERIODIC_HEAL and PERIODIC_LEECH applied to a unit by APPLY_AURA, not channelled.

**PERIODIC_DUMMY is not covered.** Healing Tide Totem 108280 (`spell_sha_healing_tide_totem` of `slice/i1903dp`, effect 1 is PERIODIC_DUMMY)
keeps its own last pulse, which comes once; the script needs no edit. The timer it reads now stops at the expiry, so its share is
exact. The core cannot scale a script's or a triggered spell's effect.

Left out, not settled by these logs: channels (Ray of Frost 9 runs, Font of Venomous Rage 7, no clear partial tick), trigger spells, percent
damage and healing, energize, area and dynamic object auras, and the refresh of a non-stacking aura with
`SPELL_ATTR5_EXTRA_INITIAL_PERIOD` and no pandemic attribute (still restarts its period).

## One application, in whole ticks (`table.txt`)

| spell | case | reference | before | after |
|---|---|---|---|---|
| Rip 1079 | fresh | 9.00 | 8.52 | 8.88 |
| Rake 155722 | fresh | 7.17 | 6.83 | 7.18 |
| Rake 155722 | refreshed once | 12.69 | 12.18 | 12.78 |
| Frantic Frenzy 1244079 | refreshed once | 5.82 | 4.50 | 5.81 |
| Tear 391356 | refreshed once | 7.96 | 7.00 | 8.00 |
| Deep Wounds 262115 | refreshed once | 10.71 | 9.68 | 10.76 |
| Riptide 61295 | fresh | 7.05 | 6.46 | 7.08 |
| Riptide 61295 | refreshed once | 12.63 | 11.80 | 12.61 |
| Earthliving 382024 | fresh | 5.30 | 5.08 | 5.32 |
| Earthliving 382024 | refreshed once | 8.98 | 8.15 | 8.96 |
| Toxic Spores 1234846 | refreshed once | 8.30 | 7.91 | 8.51 |
| Hearty Bellow, Glacial Torment | fresh | 10.00, 9.00 | 10.00, 9.00 | 10.00, 8.99 |

Thrash 405233 is not in these logs; Thrash 192090 stands in for it.

## Scripts to change with this branch

| script | why | edit |
|---|---|---|
| `spell_dru_frantic_frenzy_strike` 1244079 (`slice/i1903ds`) | adds the next tick and a period on top of the core's | remove the class and its registration |
| `spell_dru_rip_and_tear` -> Tear 391356 | spreads old + new damage over 4 ticks; a refreshed Tear has 5 | divide by `tearTicks + 1` when `old` exists |
| the Wildshape Mastery heal in `spell_dru_wildshape_mastery_bear` | the same | divide by `ticks + 1` when `running` exists |
| `ApplyResidualPeriodic` (`spell_monk.cpp`), Purified Spirit 450820 only | the same | divide by `ticks + 1` when `running` exists |

Already wrong before this branch, not changed: `spell_dh_burning_blades_devourer` adds the running remainder to 1245654, which is a rolling
periodic aura and adds it again.

## For the combined party run

- Rake, Riptide, Earthliving: the last tick at expiry, at the elapsed share; mean ticks per fresh application at the reference's
  haste 7.2, 7.1, 5.3.
- A late Rake refresh (1 s left) runs 13 s, not 15.6 s.
- Toxic Spores and Razor Dive: a partial tick only after a refresh. Hearty Bellow stays at 10 ticks.

## Check

The build is clean and the slice boots. `tests/run-offline-tests.sh`: all 342 test cases pass, 9 of them new (`[PeriodicTickMath]`).
The slice's `DBErrors.log` holds no line that live's lacks, creature ids aside.

## Files

`load.py` reads the cache into `ev.pickle` (evidence archive, `RAW-WINDOWS.md`); `lastticks.py`, `auras.py`, `refresh.py`, `table.py` and
`dbinfo.py` read that file and write the `.txt` of the same name.
