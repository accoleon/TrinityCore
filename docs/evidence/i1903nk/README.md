# Blood Death Knight and Holy Paladin: effects that differ from the log, and the Paladin's own defensives at Hearty Bellow

No party ran. "Before" is the recorded +24 keys, "after" is staged tanks and groups of three at dummies and at a creature with raised damage (`effects.stage`, `dummies-lines.txt`), or a calculation, as named.

## Effects

| effect | log | before | after | cause |
|---|---|---|---|---|
| Death Strike heal, mean with overheal | 478k | 304-330k | 431-491k, calculated from the recorded hits (`tables/dsproj.txt`) | the count of the damage taken left out what other absorbs prevented, and whole absorbed hits |
| Vampiric Strike's heal, critical | 38 % | never | 126 of 348 heals (36 %) | no defense type in the client data |
| The Blood is Life's heal 434273 | 18 in the run | 0 | 1-2 a window beside each eruption | not cast |
| Beacon of the Savior, one absorb | 18.7k | 12.5k | 18.2k (consumed) | coefficient |
| Beacon of the Savior, moves | 18 absorbs a minute | 6 | not read | did not follow heals nor leave a full bearer |
| Forge's Reckoning | only in Avenging Wrath | all the time | 513 of 517 hits in it (the last three windows; in the first some casts came before its start) | its aura has no duration and nothing ended it |
| Awakening's gains a minute | 1.9 | 0.46 | not read (no aura rows without a boss) | one roll a cast instead of a hit; the Holy Bulwark half was missing |
| heal runes from the Paladin | 0 of 460 heals | 1.5-2.4 a minute | 0 | the log's Holy paladins get nothing from healing activations |

The task's uptimes have their sides exchanged. In the same window (bosses), log and ours: Holy Bulwark on the tank 19 and 35 (whom the rotation gives it to), Awakening 18 and 3-6,
Versatile Warrior 67 and 85-90, Rune Mastery 55 and 37 (15 % a rune cast on both sides, fewer casts), Visceral Strength 32 and 38. Arcanoweave Insight is 2.0 and 2.3-2.4 gains a minute.
The eruption's 0.68 came from beasts that replaced each other: per own damage it is 0.23 in the log and 0.20-0.21 here.

## Hearty Bellow

- Divine Protection is back after 42 s, the bellows come 40 s apart: the plan placed it on every other one, and between them on the throws 19 s before the next (`tables/bellow-defensives.txt`,
  `bellow-needs.txt`: `498:not_ready(409)` to `not_ready(22950)`). Divine Shield's share of the hit was read as 0, so it was never placed on a bellow. Both logged paladins used it on one.
- Recorded bellow times replayed (`tables/plan.txt`): 3-5 of 6-9 bellows answered before, 5-8 after, none on the throws. This is the plan alone; no key has run it.
- An early use covers the hit and three to six of the ten ticks.
- Some casts 14 s before a bellow come from the health and aura rows of the rotation when the paladin is in danger; those are unchanged.
- Consumables (`tables/consumables.txt`): no healthstone was carried (no Warlock). Each member carried three healing potions; where a row says none, all three were used or the cooldown ran.

## Readers

Each names its arguments in its first line. `effects.py` and `fit.py` read the staged windows. Single strikes: with no health lost and 714k held by Umbilicus Eternus the heal was 19 % of maximum health, twice the minimum; 850k held by the own Blood Shield added nothing.
In `fit.py` the medians per strike mix strikes at the minimum heal; the single strikes are the evidence.
