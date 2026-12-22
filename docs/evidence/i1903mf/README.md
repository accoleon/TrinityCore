# Worn gear effects and healing taken: the reference group's five players

Reference: Warcraft Logs `nMqTCFLx9XH31vG6#14` (Den of Nalorakk +24). Ours after: the same five bots at 5, then 3, Cleave Training
Dummies (225982) for 3.9 minutes of combat on one build, no keystone (`gear-values.txt`, `debug-lines.txt`, reader `gear-values.py`).
Ours before: telemetry of earlier boss fights with the same group, or the code path. Values are noncritical. Rates are per combat minute;
ours after are small samples (9 to 17 procs per wearer). Log hits are before armor and boss mitigation, ours after it.

## Corrected

| effect | item or enchant | log | ours before | ours after | shown by |
|---|---|---|---|---|---|
| Rite of the Hash'ey 1297654 -> 1297663 / 1297655 / 1297664 / 1297665 | enchant 8689 (Holy, Arms, Elemental, both Rogue weapons) | 2.9 to 3.5 procs/min, 15 s; the log holds no rating | buff with rating 0 | rating 70, Rogue 143 (two weapons, one proc aura); 2.6 to 4.4 procs/min | `debug-lines.txt`; `bots stats` read the aura at 143 |
| Hunter's Ritual Stone 1295897 -> 1295898 to 1295901 | Rogue off hand, bonus 13771 | 79 procs, 2.8/min, 24/22/17/16 by stat | no server code | 9 procs, 2.3/min, rating 52 | `debug-lines.txt` |
| Rune of Lynxlike Reflexes 1279605 -> 1287978 | Death Knight's Folio | 53 procs, 10 s, 30 s cooldown | buff with rating 0 | 7 procs, rating 138 | `debug-lines.txt` |
| Venomfang Burst 1306639, tank share 0.66 | Death Knight, Arms main hand | 1890 and 2790, ratio 0.68 | about 2730 for the Death Knight | median 1781 and 2652, ratio 0.67 | `gear-values.txt` |
| Venomfang tick 1306635, tank share 0.66 | same | median 720 and 1075, ratio 0.67 | no share | median 737 and 1023 (stacks differ), ratio 0.72 | `gear-values.txt` |
| Zul'jin's Guillotine Technique, tank and healer share 0.66 | Arms (a damage dealer: no change) | not worn by a tank or healer | no share | code only | tooltip and SimulationCraft |
| Rune of Unleashed Fire 1286970 | Folio, all five | 2745 without Overload | 3008 | 2749 (Rogue), 2805 (Elemental, own Versatility) lowest | `gear-values.txt` |
| Rune of Lingering 1287663 | Folio, all five | 343 | 376 | 343 | `gear-values.txt` |
| Rune of Lingering heal 1287665 | Folio | 720 | higher by the same 9.6 % | 720 | `gear-values.txt` |

The last three follow from one constant, the Folio's item level for damage and healing (295 -> 289).

## Healing taken

Ticks of 1287665 (fixed amount) on the Death Knight in the log: 720 to 721 without a bonus (2 ticks), 1008 to 1009 under Vampiric Blood
(2), 1059 under Vampiric Blood and Sanguine Ground (4). 720 x 1.40 x 1.05 = 1058; the sum gives 1044, the largest alone 1008. So
**positive bonuses of different spells multiply**. On our build one tick on the Death Knight is 1058, others 755 (Sanguine Ground alone;
the log has 755 to 756). One spell from several casters still counts once.

The logged Frenzied Regeneration tick (9.9 % of maximum health: 8 x 1.20 x 1.04 = 9.98, sum 9.92) does not separate product from sum by itself.

**Negative auras are unchanged** (largest only): no logged heal in this data lies under two of them.

Healing changes in the reference group: the Death Knight only (Vampiric Blood 55233 up 40 %, Sanguine Ground 391459 up 77 % of the run). The
other four have no `SPELL_AURA_MOD_HEALING_PCT` aura with an amount in the log.

## A tank's ready own heal

`EffectiveRecoveryMs` counts a charge spell by its hasted recovery divided by its charges, and a cast's later heals logged under the cast's
own spell (a heal over time) add to that cast. Covered by cases in `tests/game/BotTankRules.cpp`, compiled alone against a small stand-in
for Catch2 (8 cases, 36 checks, 0 failed); no Guardian was staged. Death Strike heals under another spell and has no charges: it was still
the own heal in 119 projections of the dummy fight, 10.6 to 21.8 % of maximum health.

## Checked, no change

| effect | log | ours | state |
|---|---|---|---|
| Void Eruption 1310209 | about 5240 (Arms) | 5195 | ok |
| Venomcursed stat buffs | 2.07/min | 2.0/min (earlier waves) | ok |
| Arcanoweave Insight | 3.73/min | 3.7/min (earlier waves) | ok |
| Breath of Corruption | 18920 | 18346 (earlier waves) | ok |
| Health potion | 417 to 482 thousand | 432 to 494 thousand (earlier waves) | ok |
| Gebbo's Bottomless Bag, seashell bleed 1292299 | 2077 before armor | 1902 to 1914 after armor | fires |
| Preternatural Antivenom 1305921 | 181 heals | 2 heals, 3321 and 15985 | fires; amount not comparable at dummies |
| Self-Mending 1287908 | 5763 to 6047 | 6532, one heal | ok, one sample |
| Voracious Heart of Ula'tek | on its 90 s cooldown | median gap 90 s (earlier waves) | ok |
| Damage potions | about every 300 s | rows keep them for Bloodlust and stands | not re-measured |
| Inferno 1325140 / 1325540; Empowered Hex of Leeching (enchant 7961) | no event | nobody wears them | not applicable |
| Empowered Blessing of Speed, Empowered Rune of Avoidance, Falco Strikes | no event | outdoors or delves only | not applicable |

## Open

- **Warding Incense 1271545**: party-wide 5 % Versatility for 10 minutes, used twice in the log. The item that casts it was not found in the
  client data, so the stage cannot carry it.
- **Stage file**: the Death Knight's `runes` line lacks 1279605, which the log shows. The run used an own copy with it added.
- **Unleashed Fire**: about a third of the logged Death Knight activations show no hit; the reason is unknown.
- **Soulcoiler Ritual Vessel**: the logged Paladin uses it about every 120 s; ours was rarer in boss fights of an earlier build. Not re-measured.
- The ratings of the Rites and the Ritual Stone come from the DB2 scaling; no log value confirms them.
