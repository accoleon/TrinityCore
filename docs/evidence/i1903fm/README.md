# i1903fm: one rule for a member's damage reductions in every estimate of a hit

Base: d09744a58cb (`slice/i1903ea`, tenth merge round). Offline only: no party was staged.

## The rule

`BotTakenCurve.h` (`BotTakenRule`, `BotTakenCurve`; no units, tested offline) and `BotTakenDamage.cpp` (reads the auras):

1. **Kept amount** = the hit before the victim's *passing* damage taken auras: `landed / share now`.
2. **Estimate** = kept amount x the share left by the auras that still stand when the hit is taken.

- **Passing** is every aura that is not a passive spell. A stance or an area's aura has no known end and stands at any time asked.
- **What the member always has is counted once.** Passives, armor, block, the Versatility rating and the Avoidance rating stay in the
  amount: as landed for a learned hit, computed for the member for a hit read from spell data. They are in no share.
- **Which auras bear on a hit is the core's answer, not a list.** The aura products of `Unit::SpellDamageBonusTaken`,
  `MeleeDamageBonusTaken` and `CalculateAOEAvoidance` are now functions of their own (`SpellTakenAuraMultiplier`,
  `MeleeTakenAuraMultiplier`, `AOEAvoidanceAuraMultiplier`) with an optional filter. The core and the estimate call the same ones, so
  school masks, mechanics, labels, caster-specific auras, periodic-only auras, Cheat Death and Feint's area avoidance follow the core.
- **The time asked** is when the core takes the reduction: the end of the cast for a direct hit (`EffectSchoolDMG` runs at launch, not
  at a missile's impact), the tick's time for a tick, the swing's time for a swing.
- **Absorbed and immune hits.** An absorb is no reduction: a hit counts before it. A direct hit absorbed in full never reaches the
  writer (`DealDamage` returns first) and is not learned; a periodic tick absorbed in full is learned at its size. An immune or
  resisted hit is no hit and teaches nothing. A share of 0 teaches nothing.

## Readers and writers

Paths are in `src/server/game/Bots/`.

| reader or writer | source of the number | passing reductions before | passing reductions now | time asked |
|---|---|---|---|---|
| `BotHealPredict::OnEnemySpellHit`, `OnEnemyDamage` (writers) | landed hit, tick or swing | left in the stored amount | divided out | as it lands |
| `EstimateHitDamage`, learned | `BotLearnedDamage` | not counted | counted | argument `inMs` |
| `EstimateHitDamage`, spell data | `DamageTakenBy` | counted if standing now | counted if standing then | argument `inMs` |
| cast bar and predicted cast (`BotRotationMgrHealProject.cpp`) | `EstimateHitDamage` | as above | counted | end of the cast; each tick |
| hostile periodic (`HostilePeriodicTick`) | aura's own amount or the triggered hit | aura amount: now; learned: no | counted | each tick |
| percent-of-health and leech ticks | aura's own amount | not counted | counted, as the core does | each tick |
| swings, no timeline | `UnreducedSwingDamage` | not counted, nor the permanent ones | counted | each swing |
| timeline casts and swings (`BotRotationMgrTimelineBuild.cpp`) | learned cast, hit or swing; spell data | learned: no; spell data: now | counted | `LaunchMs`, each tick or swing |
| `projected_loss_pct`, `projected_hp_pct`, `incoming_pct` | the rows above plus the loss rate | mixed | counted; the loss rate is health really lost | within the look-ahead |
| `self_deadly`, `deadly_by_ability` (`BotTimeline::Evaluate`) | timeline entries and claims | mixed; a claim on a standing aura was taken off again | counted once (`ExternalClaim::Auras`) | each hit |
| `party_hit_ms` | timeline entries | mixed | none, on purpose: how hard the cast hits the party | - |
| planner windows (`BotRotationMgrCooldownOrders.cpp`) | learned cast or hit, declared share | learned: no; spell data: now, for a window far ahead | counted | the window's hits |
| `DefensiveHeldForWindow` | the window's weight | the weigher's | the asking bot's own | the window's hits |
| planned area hits (`BotRotationMgrResourceOrders.cpp`) | learned cast or hit | not counted | counted per member | the landing |
| `BotGatherCapacity` | its own `bot_gather_incoming`, health dealt per attacker | as they averaged | unchanged | - |

`BotCooldownPlan::DeclaredDamage` applied a script's declared share only to a hit read from spell data, because a learned hit already held
it. The store no longer holds it, so the share now applies to both.

## Stored rows

No migration. `2026_12_21_07_characters_bot_enemy_spell_damage_keystone.sql`, already in the base, drops the difficulty 8 rows once. If that
file has already run on a database where parties then played on the older code, the rows they wrote hold the old meaning.
Rows of other difficulties (992 of difficulty 0 and 84 of difficulty 1 here) stay usable. They are low by whatever passing auras stood as
they were learned, and the 1/20 moving average fades that: 36% of the bias is left after 20 hits, 5% after 60.

The hardest hit of a cast (`HitSpell`) is kept in memory only. After a restart a scripted cast whose damage comes from another spell uses
its own school and area flags until its first cast has closed.

## Compensations for the old gap

- Potion row of `264_restoration.dsl`: the base had already corrected the condition. Its comment is corrected here.
- `DeclaredDamage`'s exception for learned hits: removed (above).
- A claimed protection whose aura already stood when the list was built was taken off twice: fixed.
- `not has_aura(...)` in the defensive rows says "one defensive at a time". It is a choice, not a compensation, and is unchanged.
- No row has a larger threshold while a reduction stands.

## Before and after, on the archives

`readers/extract.py` reads every hit; `readers/rule.py` lets each run learn its own hits in order, by the old and the new rule.
These are replays of the *rule*, not of the C++. Five archives: dd, df, dg, dn together, and dj held out. Full output: `replay-rule.txt`.

**Estimate over the hit that landed**, median, and the share of hits judged over 1.3 times their size:

| while a reduction stands | dd-dn before | dd-dn after | dj before | dj after |
|---|---|---|---|---|
| healer | 1.64 (87%) | 1.09 (6%) | 1.45 (71%) | 1.09 (8%) |
| Feral | 1.30 (49%) | 0.97 (6%) | 1.33 (53%) | 0.99 (12%) |
| Outlaw | 1.18 (24%) | 0.99 (2%) | 1.48 (60%) | 1.01 (2%) |
| Arms | 1.18 (20%) | 0.92 (7%) | 1.09 (15%) | 0.99 (1%) |

**2.5 s windows judged deadly** (under 10% health left), wrongly deadly / missed:

| | dd-dn before | dd-dn after | dj before | dj after |
|---|---|---|---|---|
| healer, a reduction stands | 164 / 2 | 14 / 7 | 18 / 2 | 2 / 1 |
| Feral, a reduction stands | 130 / 2 | 7 / 16 | 10 / 0 | 0 / 1 |
| Outlaw, a reduction stands | 135 / 11 | 18 / 32 | 80 / 7 | 3 / 24 |
| Arms, a reduction stands | 97 / 13 | 16 / 46 | 14 / 5 | 3 / 4 |
| healer, none stands | 84 / 142 | 188 / 37 | 39 / 107 | 86 / 34 |
| Feral, none stands | 36 / 228 | 65 / 129 | 3 / 112 | 11 / 50 |
| Outlaw, none stands | 23 / 198 | 43 / 93 | 3 / 30 | 4 / 7 |
| Arms, none stands | 21 / 559 | 29 / 369 | 4 / 146 | 7 / 88 |
| tank, none stands | 147 / 215 | 164 / 182 | 17 / 49 | 23 / 42 |

It cuts both ways. Under a reduction, false alarms nearly vanish and some more deadly windows are missed (Outlaw and Arms most). With none
standing, deadly windows are found that the old store hid, at the price of more false alarms. For the healer with none standing on dd-dn
that is a trade, not a gain: 105 fewer missed, 104 more false.

**A second protection while another stands.** In dj the Outlaw cast 146 with a hit following. 72 of them were judged deadly by the old
rule only and were not deadly; those are the ones the rule saves. The other parties show almost none (Outlaw 14, Arms 22, Feral 3 on dd-dn;
Feral 23 in dj, not deadly under either rule, so cast for another reason).

**Healer deaths and the potion** (`replay-potion.txt`, `readers/potion.py` on i1903es's replay):

| | recorded | left | potions | with Astral Shift standing | of those, the shift alone was enough |
|---|---|---|---|---|---|
| dd-dn before | 146 | 52 | 83 | 12 | 8 |
| dd-dn after | 146 | 52 | 81 | 10 | 6 |
| dj before | 54 | 2 | 32 | 0 | 0 |
| dj after | 54 | 2 | 32 | 0 | 0 |

The rule saves two potions and no healer death.

**Tank.** i1903fd's `final.py` gives its stored output unchanged (`tank-as-modelled.txt`): its plan never reads a standing reduction, so it
cannot show this rule. It assumes Fortifying Brew takes 20% off, which the next section contradicts.

## Fortifying Brew lowers no damage on this server (found, not fixed)

115203 has two dummy effects, and nothing casts its aura 120954: no script, no `spell_linked_spell` row, no client or hotfix effect that
triggers it. No logged hit names 120954. `fortifying-brew.txt` divides each tank hit by its size before the tank: under the brew over without
it is 1.00 for all twelve largest sources (1.012 at most). The Territorial Matriarch's plain sizes give 0.80, but that is her enrage, which the
division takes out. As far as damage taken goes, the bots spend it for nothing.

i1903fd's replay with the brew at no reduction (`tank-inert.txt`), "after (both)": 8 deaths instead of 5 on dd-dn and 21 instead of 16 on
dj with the healer in reach; 23 instead of 18 and 23 instead of 19 with the healer as logged. That run's gain from the brew row needs the aura.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903fm` | builds (incremental on the base's build), boots, running revision = b1cd8095aa9 |
| `tests/run-offline-tests.sh`, objects deleted first | all pass, 738034 assertions in 481 cases |
| `[BotTakenCurve]` | 7 cases: stored under a reduction and asked without; the reverse; one that ends before the hit; permanent ones once; an increase and a full reduction; several hits; the keystone share apart |
| `DBErrors.log` against the base's boot | no new line |
| failed `Validate()` lines | 53, as the base |
| `wow-sql-migration check` | ok, 0 pending |
| `bot-state-teardown.py --ref slice/i1903fm` | 0 findings |
| `bot-event-log-schema.py --ref slice/i1903fm` | unchanged (v8) |
| `compile_dsl.py --verify-migrations`, `--check-spells` | 54 rows; 13 no-owner findings, as the base |
| `rotation-dsl-tree`, `dslcheck-pool`, `dslcheck-siblings`, `dslview-kits` | pass |
| `../i1903ea/tenth-round.check` | 4 of 5; `Missing name` finds `Bot.Dungeon.WalkOnLeftoverSeconds` and `Bot.Dungeon.OverlapPullYards`, both missing on the base's boot too |

## What this cannot show

- That the C++ behaves as the replay: no party ran. The unit-reading half (`BotTakenDamage.cpp`) is only compiled and booted.
- What a bot does instead of the saved defensive, and any death that follows from it.
- `rule.py` takes each reduction's length and size from a table of nine spells; the C++ asks the core.
- Not in the curve: temporary armor, block and dodge, Versatility auras, flat damage taken auras, and general "deals less damage" debuffs on
  the caster. They stay in the amount as it landed. An aura that breaks on damage is gone before the writer reads.
- A missile's hit is taken at launch and learned at impact: an aura that starts or ends in its flight is divided out wrongly.
- `BotTimeline::Evaluate` counts a claim's `Absorb` and the standing absorb both. That is older and unchanged.

## For the next combined party run

`bots-events.sqlite` is the run's archive, unpacked; `NEW` any name.

```
mkdir -p /tmp/i1903fm; cd docs/evidence/i1903fm/readers
python3 extract.py NEW /path/bots-events.sqlite; python3 rule.py NEW; python3 brew.py NEW
```

| number | here | expected |
|---|---|---|
| "second: deadly before yes, after no, real no" | 72 (Outlaw, dj) | near 0: the bots no longer cast these |
| estimate over the landed hit while a reduction stands, column "after" | 0.92-1.09 | the same |
| `learn_cast` events with `unreduced` above `total` | the field is new | present for casts taken under a defensive, equal otherwise |
| deaths by a hit while a defensive was ready | - | not higher: the check on the extra missed windows |
| Fortifying Brew ratio (`brew.py`, last column) | 1.00 | 1.00 until 120954 is applied, then 0.80 |

## Merge notes

`BotRotationMgrCooldown.cpp` (i1903fj) and `BotGatherCapacity.cpp` (i1903fi) are **not edited**. Signatures others may call:

- `EstimateHitDamage` takes `inMs` after `learned`; `DamageTakenBy` returns the amount before passing auras.
- `DeclaredDamage` lost its `learned` argument.
- `BotTimeline::Target` needs `HitUnreduced`, `TotalUnreduced` and `Taken` beside `HitDamage` and `Total`: a new writer that fills only the
  old two is read as no damage.
- A new `ExternalClaim` for a protection fills `Auras`, or it is counted twice when its aura already stands.
- The rotation SQL is generated: regenerate it with `compile_dsl.py --migration` after a merge.
