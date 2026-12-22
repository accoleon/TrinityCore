# Durations that follow haste: SPELL_ATTR8_HASTE_AFFECTS_DURATION (offline)

No party was staged. Retail numbers come from the cached logs of 24 Den of Nalorakk reports; "after" is the rule applied to them,
the offline tests, and a clean boot. No cast of the changed build was observed.

## The rule

The tick count of the unhasted spell stays; the length shrinks with the period: `length = unhasted length / unhasted period x hasted period`.

| question | answer | source |
|---|---|---|
| does haste change the tick count? | no. Bladestorm's buff lasts 8.94 / 8.99 / 9.04 strike distances (p10 / p50 / p90) while the distance is 409 to 536 ms | `lengths.txt` |
| an ability channel? | the same: Spinning Crane Kick four hits, span 3.00 distances at 310-402 ms; Killing Spree 7.00 distances at 290-334 ms | `lengths.txt` |
| an area trigger? | the same: one Blizzard 1248829 (12 s, 1 s) gave 13 hits 581 ms apart, 6,974 ms from the first to the last | read from the logs by hand; the numbers are in the tests |
| a partial last tick? | none from haste. A length that is no whole number of unhasted periods keeps its remainder | arithmetic; SimulationCraft |
| a refresh? | the rules of `../i1903ec` on the hasted length: up to 30 % of it is carried, or it starts at the next tick | SimulationCraft `calculate_dot_refresh_duration`; no refresh of these spells was examined in the logs |
| haste changing while the aura is up? | not shown. No logged Bladestorm has a lasting change of its strike distance; the listed outliers are a late or missing strike. The core keeps the period of the application | `lengths.txt`, end |

SimulationCraft (branch `midnight`, `action_t::composite_dot_duration`) has the same rule: with both duration and ticks hasted,
`round(tick time x haste) x base number of ticks`; with an unhasted tick, the duration alone x haste.
TrinityCore `origin/master` still has the faulty block.

## The fault

- `Spell::DoSpellEffectHit`: `max(origDuration / hasted period, 1) x hasted period`, about the unhasted length with more ticks.
- `WorldObject::ModSpellDurationTime`: a channel with SPELL_ATTR0_IS_ABILITY was not hasted, neither its length nor its period.
- `Aura::RefreshTimers`: an added stack or a script's refresh got the unhasted length.
- The amount of a rolling periodic aura was spread over the unhasted length.

## Reach (`spells.txt`, `spells.py`)

374 spells carry the attribute. With a periodic effect and a hasted period: 52 auras (44 of a class) and 171 channels (92 of a class).

| class (SpellClassSet) | auras | channels |
|---|---|---|
| warrior | 12 | 1 |
| warlock and its pets | 12 | 9 |
| mage | 6 | 10 |
| monk | 4 | 16 |
| hunter | 3 | 7 |
| druid, evoker, rogue | 2 each | 3, 5, 1 |
| priest | 1 | 10 |
| demon hunter, shaman, death knight | 0 | 7, 2, 1 |
| set 227 | 0 | 20 |

Used by our five specs in the logs or in our archives: **Bladestorm 446035 / 227847** (aura), **Killing Spree 51690** and **Spinning Crane Kick
322729** (ability channels). None by Restoration, Feral, a totem, a pet or a trinket (Soulcoiler Ritual Vessel 1291894 is a channel without
a haste attribute). None by a creature: the logs show only class spells with the attribute, and the Den's scripts,
`creature_template_spell` and SmartAI name none (Demolish 436358 stands in a script comment).

## Retail against ours (`lengths.txt`, `ours.txt`)

| spell | retail | ours in i1903df / dg / dj | after |
|---|---|---|---|
| Bladestorm, three Imminent Demise | 10 strikes, first to last 4,488 ms (p50) | first to last 5,651-5,671 ms; 11 strikes the most frequent count | 10 strikes, 9 hasted distances |
| Spinning Crane Kick 322729 | 4 hits, distance 464 ms, 1,384 ms | 4 hits, 500 ms, 1,495 ms (34 casts) | 4 hits, 500 ms x haste factor |
| Killing Spree | 8 pairs, distance 312 ms, 2,184 ms | 8 pairs, 413 ms, 2,894 ms | as i1903dr's script made it: 500 ms x haste factor x Adrenaline Rush |

Bladestorm by the rule at logged distances: 328 ms -> 2,955 (logged 2,954); 464 -> 4,180 (4,182); 518 -> 4,667 (4,659).

Channels take `Spell::handle_immediate` and `ModSpellDurationTime`, which multiplies length and period by one factor; those without
the ability attribute already followed the rule.

## The change

| commit | what |
|---|---|
| Haste shortens an aura ... | `PeriodicTickMath::HastedDuration`; `Aura::CalcHastedDuration`, used at the hit, at a refresh and by rolling amounts; `AuraEffect::GetUnhastedPeriod` |
| Haste shortens the ability channels ... | `ModSpellDurationTime` hastes an ability channel that has the attribute; Killing Spree's script no longer hastes its own period |
| Bladestorm's script ... | sets only the period of Imminent Demise's strikes; the length is the core's |

Bladestorm keeps i1903ej's strike counts (7, 8, 9, 10 with 0-3 stacks); its length differs by at most about 5 ms.

Scripts searched for compensation (`ModHaste`, `ModSpellHaste`, `ModCastingSpeed`, `SetMaxDuration`, tick counts, and SQL that names these spells):
only `spell_warr_bladestorm_imminent_demise` and `spell_rog_killing_spree_aura` made up for the fault. No damage per tick was found tuned to it.

## Expected change per spec (estimates)

| spec | against `slice/i1903ej` + `slice/i1903dr` | against the archives |
|---|---|---|
| Arms | none | Bladestorm (11.6-12.1 % of the damage, `bladestorm-share.txt`) loses one to two of its about eleven strikes, 1-2 % of the damage, and frees about 1.1 s a cast for other abilities |
| Outlaw | none | i1903dr's change |
| Brewmaster | the channel is shorter by the monk's haste, the same four hits; it is 0.2 % of the damage or less | same |
| Restoration, Feral | none, healing included | none |

Other specs, not measured: Windwalker and Mistweaver Spinning Crane Kick, Barrage 120360 and Demolish get shorter channels.

## Found and not changed

- **66 channels with a hasted period and without the attribute** (Void Torrent 263165, Fel Devastation 212084): the core shortens them; by the
  attribute and SimulationCraft their length stays and they tick more often. None is in these logs, and a channel's partial last tick is
  not settled (`../i1903ec`).
- **39 channels with the attribute and no hasted period**, the Evoker's empowered spells among them: the core does not haste them. The
  hold time that `Aura::CalcMaxDuration` adds must stay out of the haste when this is changed.
- **Area triggers and persistent area auras** with the attribute (Blizzard, Rain of Fire's ground effect) keep their unhasted length;
  `areatrigger_mage_blizzard` also ticks at an unhasted 1 s.

## For the later combined party run

`DB` is its telemetry database.

| number | before | expected | command |
|---|---|---|---|
| Bladestorm, first to last strike p50 | 5.65-5.67 s | about 4.5 s; span / period 9.0 with three stacks | `python3 ours.py DB` |
| Bladestorm, strikes per cast | mean 10.4-10.7, up to 15 | 10 the most frequent, none above 10 | `python3 bladestorm-share.py DB` |
| Spinning Crane Kick, hit distance p50 | 500 ms | below 500 ms, span / period 3.0, four hits | `python3 ours.py DB` |
| Killing Spree, strike distance p50; span / period | 413 ms; 6.97-6.98 | about 310 ms as in the reference; 7. Far below that, haste counts twice | `python3 ours.py DB` |

## Checks (source at 3d51b4c882d1)

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903er` | builds, boots, running revision equals the source |
| `tests/run-offline-tests.sh` | 737469 assertions in 401 cases pass, 3 cases new |
| `wow-sql-migration check` | ok, 0 pending; no migration added |
| `boot.check`; `../i1903dr/boot.check`, `../i1903eb/mitigation.check`, `../i1903ee/hit-sizes.check` | 5/5; 10/10, 8/8, 4/4 |
| `../i1903ej/boot.check` | 6/7: it names Anger Management's migration `2026_12_21_07`, which i1903ea renamed to `2026_12_21_13` (checked by i1903dr's) |
| `DBErrors.log` and failed `Validate()` against i1903ea's boot of 7c077dcad29 | no new line; the same 53 |
| `compile_dsl.py --verify-migrations` / `--check-spells` | all 54 rows / 13 no-owner findings, as before |

Merge: `slice/i1903ej` conflicted in `71_arms.dsl` and the generated rotation SQL. i1903ea's `distance <= 0` of the pack Execute is kept, i1903ej's
place of Mortal Strike taken, and the SQL regenerated.
