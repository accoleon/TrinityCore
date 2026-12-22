# Player spells that do not do what the client data says

Slice `i1903gc`: bots with 22c3b493b8c (`slice/i1903ea`) and abe245061b4 (`slice/i1903fr`) merged. No party was staged. Log readings: `logs.txt`; measured values: `checks.txt`;
staged bots: `*.stage`; readers: `readers/`. Upstream TrinityCore has no fix for any of these. Scripts are in `src/server/scripts/Spells/`.

## Fixed

| spell | client data, tooltip, log | cause here | fix | measured / expected |
|---|---|---|---|---|
| Rewind 363534 | 30% of the damage of the last 5 s, x3 outside a raid, in 5 ticks; hits that took no health left out; a floor of the spell power part | no script for the damage part | `spell_evo_rewind` (`spell_evoker.cpp`), record `DamageTakenHistory.h` filled in `Unit::DealDamage` | tick 57909 / 57909; floor 3966 / 3966 |
| Desperate Prayer 19236 | heal of 25% (35% with a talent) of the maximum before the raise; health rises by the heal only; +10 s with Desperate Measures | healed from the raised maximum, and the raise scaled the health as well | `spell_pri_desperate_prayer` and `_aura` | 238865 / 238865 |
| Mantra of Tenacity 451029 | Fortifying Brew: Chi Cocoon 451299 (Brewmaster), Stagger (Mistweaver) | no script | `spell_monk.cpp`, 120954 and `spell_monk_mantra_of_tenacity_chi_cocoon` | absorb 225243 / 225236; Stagger not measured |
| Vampiric Embrace 15286 | every 500 ms 40% of the single-target Shadow damage heals one ally, the priest included | scripts bound to an effect that moved; a condition row took the priest out | both scripts rewritten; the row deleted | 0.399 / 0.400 |
| Vampiric Blood 55233 | maximum and current health +30% | the script filled an effect that moved | `spell_dk.cpp:2658` | 446760 / 446760 |
| Fire Breath 357209 | each rank above the first deals 3 ticks at once | the script did not load; loaded, it multiplied the ticks by the caster's modifiers twice (upstream has the same) | `spell_evoker.cpp:1176` | rank 2: 3 ticks + 25463; the first hit alone is 20815 to 28907 |
| Shadowburn 17877 | the refund sits on the debuff 1311913 | bound to an effect that moved | `spell_warl_shadowburn_aura` | not measured: the target died, the refund was not read |
| Mastery: Chaotic Energies 77220 | damage up to the mastery's percent, half of it random | the script served an absorb that is gone | `Unit::SpellDamagePctDone` | not separated from other modifiers |
| Living Bomb 217694, 44461 | the explosion hits the bombed target too | effects moved | `spell_mage.cpp:3437` | 4 of 4 targets |
| Ray of Frost 205021 | one Freezing a tick; 269748 only with Crystalline Refraction | effect moved | `spell_mage.cpp:3694` | 8 ticks; Freezing stacks not read |
| Scouring Flame, Permeating Chill, Golden Path 377129 | - | effect, label or spell moved | script or its row | they load; effect not read |
| Tranquility, Luminous Barrier, Revival | the effect that held the bonus outside a raid now holds the target cap 5 | the script read the cap as the bonus | rows deleted | Tranquility 21017 to 23272 a target, undoubled; the other two not read |

Gone from the game, script and rows removed: Crystalline Reflection 373457, Inner Peace 197073. Call of Ysera 373834 is a passive spell modifier now and needs no script.
Flow of Chi 450569 was right: 450572 (-5% damage taken) stands between 35 and 90% health.

## Rows and plans that read a changed value

- **Rewind** heals damage already taken, so it must follow the damage. New gate `party_taken_pct(ms)` (`BotRotationMgr::PartyTakenPct`). In `1468_preservation.dsl` a party casts it at
  `party_taken_pct(5000) >= 260` (logged casts: 281 to 417). A raid casts it with five members at 70% or less. Its rows on projected deadly hits, projected loss and the planned raid window are gone, so the cooldown
  planner no longer assigns it before a hit. The 260 is a choice just under the lowest of four logged casts; no party run has tried it.
- **Desperate Prayer** rows and `BotExternalPlan` read health percent only; read, not changed.

## Scripts that still fail to load, player class spells

None costs a player healing or survival except Health Funnel and Devour Magic's heal.

| spell | effect |
|---|---|
| `spell_gen_trigger_exclude_*` on 172, 1454, 2823, 31790, 77606, 100780, 100784, 121471, 146739, 194834, 205523, 212284, 213398, 213831 and others | none: the client data has no exclude aura for them any more |
| 755 Health Funnel | the pet is not healed and the warlock pays nothing: a periodic dummy without a handler. No class owns the spell in the data |
| 19505, 67518 Devour Magic | the dispel works, the Felhunter's heal does not |
| 6358 Seduction, 366222 Summon Sayaad | a glyph or a choice of demon that is gone |
| 603 Doom | not in a specialization's talent tree |
| 234153, 324540 Death's Embrace; 368847 Snapfire; 205029 Flame On; 204074 Righteous Protector; 372119 Dream of Cenarius; 48517, 48518 Eclipse; 410939 Ethereal Blink | the client data's own modifiers or procs do it |
| 343294 Soul Reaper (two scripts), 47496, 32863, 120644 Halo, 114871 Holy Prism (its beam only) | served an effect the spell no longer has |
| 375994, 389718, 390693, 410530 | old talents or set bonuses; the `spell_proc` rows of the first three are stale |
| 21562 Power Word: Fortitude | a highlight only |

The other failing names belong to creatures, items and events.

## Left

- Shadowburn's +50% critical chance below 20% health is not in its tooltip; left as it was.
- Lit Fuse (Living Bomb) has no script.
- Other spells with a percent of maximum health scale the current health with it (`SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT`); only Desperate Prayer was compared with a log.
- Vampiric Embrace counts an area spell only when the area lies around its target. That rule fits one logged run; the client data does not state it.

## Merge notes

- `2026_12_21_22_world_defensive_cooldowns.sql` is i1903fr's file under a new id. The rotation SQL is generated: run `compile_dsl.py --migration` after a merge.
- `Bot.Dungeon.OverlapPullYards = 80` and `Bot.Dungeon.WalkOnLeftoverSeconds = 4` (from `slice/i1903ea`) are in the slice's `bots.conf`.
