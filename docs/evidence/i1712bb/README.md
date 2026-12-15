# Item 1712: Perfected Guillotine proc rate on Unholy, Protection Shield Slam critical strikes (The Twin Fangs 3421, raid finder)

Slice `i1712bb`, base bots 71026709e1. Each wave: three concurrent raid finder raids from
`docs/reference/wcl/3421-raid-finder-twin-fangs.stage` (`stage-library compose`, `finder 3316`, `cleared 3470`,
`worldstate 31740 5`), auto strategy.

| wave | build | pulls | excluded |
|---|---|---|---|
| before | 71026709e1 (base) | 1 2 3 | |
| mid | Protection Shield Block rule + `spells.ppm` trace | 7 8 9 | 4-6: parked raids back after the restart (item 1830) |
| after | 94ad0b121f (+ Essence of the Blood Queen) | 13 14 15 | 10-12: same |

Between waves the 75 bots were logged out one by one (`park.stage`); after each restart all 75 were online again, in
their finished raid finder instances, and re-pulled (encounters 4-6, 10-12). They were removed with `reset.stage`
(`.bots delete`, the `deleted` confirmation line never appears) and the wave re-created fresh from the stage file.

## Perfected Guillotine (trinket 270173, aura 1291728, SpellProcsPerMinute 44: 3.0, haste mod Param 4 = ModHasteRegen)

Trace: `ppm_trace.py` over the `PPM proc` debug lines (`ppm-mid.txt`, `ppm-after.txt`).
The hypothesis that a haste aura counts twice in ModHasteRegen does not hold: each haste handler applies its amount
once. Unholy's ModHasteRegen fell to 0.35-0.46 (PPM 6.5-8.6) while Essence of the Blood Queen 433925 was stacked:
its effect 0 (SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE, base 10, 5 stacks) is haste in tenths of a percent
("Haste by ${$s1/10}.1%"), and the core applied 10% per stack (up to 50%, 90% with Gift of the San'layn).
Fix: `spell_dk_essence_of_the_blood_queen` divides the amount by 10 (after the spell modifiers, before the stacks).

| per wearer | retail (vNkX) procs/min | mid: PPM mean, procs/min | after: PPM mean, procs/min |
|---|---|---|---|
| Unholy (Perfected) | 5.2 | 5.44-5.65, 6.4 / 6.9 / 8.2 | 4.02-4.42, 4.1 / 4.7 / 6.7 |
| Retribution set (Perfected) | 4.5 | 4.61-4.73, 3.8 / 4.2 / 5.0 | 4.42-4.62, 4.4 / 4.5 / 5.5 |
| Retribution trinket only (Guillotine) | 4.5 | 4.64-4.89, 3.5 / 4.1 / 5.2 | 4.51-4.66, 5.3 / 5.8 / 6.7 |
| Arms (Perfected) | 4.5 | 4.22-4.31, 4.1 / 5.4 / 6.4 | 4.07-4.41, 4.1 / 4.2 / 5.8 |

Hits per wearer: `guillotine-before.txt`, `guillotine-mid.txt`, `guillotine-after.txt`.

## Shield Slam 23922 (Protection)

Retail (`wcl-ref` cache of vNkX events, hitType): Warrior-Protection#15 40 hits, 58% crit, 82.1k per hit; #22 43 hits,
53% crit, 86.1k per hit. The crit multiplier, as the median of amount/unmitigatedAmount on crits over non-crits, is
2.13 / 2.10, not 2.6-2.8 (that figure was the ratio of the crit and non-crit clusters, which mixes Violent Outburst,
Shield Block and Avatar hits). Ours is 2.0 x Crushing Force 382764 effect 5 (+5%) = 2.05; no crit damage modifier is
missing. Retail melee crit is 28-29%; Shield Slam's extra comes from Shield Block 132404 effect 3 (flat crit chance for
Shield Slam), raised to 20 by Phalanx 1269313 effect 1; ours applies it (aura rows `amount3 20`). The gap was the
Shield Block uptime of the Protection warrior off the tank seat (Gelchanes, `finder_role dps`): 17-19% (retail 94.4%),
because the rotation raised Shield Block only against a melee attacker. Fix: native/73_protection.dsl raises it also in
melee reach of its own target, and from 3 s left. `shield_slam.py` per pull: `shield-slam-{before,mid,after}.txt`.

| | before (1-3) | mid (7-9) | after (13-15) | retail |
|---|---|---|---|---|
| Gelchanes crit % / per hit k / Shield Block up % | 37 45 19 / 55 61 48 / 19 19 17 | 58 42 51 / 87 78 85 / 86 90 89 | 54 53 26 / 86 96 61 / 85 85 91 | 58 / 82.1 / 94.4 |
| Dalith crit % / per hit k / Shield Block up % | 44 42 45 / 63 66 75 / 86 82 78 | 51 45 51 / 82 73 72 / 82 82 85 | 36 34 45 / 67 66 76 / 82 81 87 | 53 / 86.1 / 90.5 |
| Avatar up % (Gelchanes / Dalith) | 33-36 / 39-44 | 32-38 / 42-43 | 31-35 / 42-43 | 36.2 / 52.6 |

## Per pull (`pulls.txt`, `spec-dps.txt`, `*-encN.txt|json` = `telemetry encounter N --ref`)

Kill time s / raid k/s (ratio to vNkX 3418.1) / deaths: before 169.5 / 3235 (0.95) / 0, 165.9 / 3306 (0.97) / 0,
183.5 / 2988 (0.87) / 0; mid 190.1 / 2885 (0.84) / 0, 189.5 / 2895 (0.85) / 0, 186.4 / 2942 (0.86) / 0; after
191.2 / 2868 (0.84) / 0, 187.3 / 2928 (0.86) / 1, 175.5 / 3125 (0.91) / 0. Unholy 108-126k -> 91-97k (vNkX 131.5k).
