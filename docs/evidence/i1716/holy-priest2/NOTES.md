Holy Priest round 2 (item 1716), slice i1716pr2. Reference: Priest-Holy 1 of YrXcwT3CxzbGtPQg#1 (raw 253.1 k/s,
effective 88.6 k/s over 156.1 s). Rosters ../remeasure7/p.stage and q.stage with --suffix copies (stage-library suffix),
four concurrent raid finder Nek'zali (3470) raids per wave; bots.conf: Bot.Stage.SkipFinderItemLevel = 1,
Bot.Raid.Enabled = 1, Bot.Rotation.Debug = 1. Each wave's bots were logged out (park-waveN.stage) before the next.

Per-ability tables: waveN-priest.txt (priest.py: raw = amount + overheal + absorbs; reference = the Warcraft Logs Healing
table of the player, plus its heal events for the per-heal and per-tick numbers). Wave 3 also has <copy>-ref-players.txt
(telemetry encounter --ref --players --stage) and <copy>-rawheal.json/.txt (../remeasure7/rawheal.py).

## Causes found in the reference log

1. Prayer of Mending. Warcraft Logs' "Prayer of Mending" row (guid 33110, composite, 255 hits) is two spells: 33110
   (176 heals, 13.8 k raw per heal, 2.43 M raw) and Prompt Prognosis 1246798 (17 heals, one per Prayer of Mending cast,
   199 k raw per heal, 3.38 M raw = 21.7 k/s). Our 33110 was already 12.0-13.1 k raw per heal (0.9 of the reference);
   1246798 was never cast. Prompt Prognosis 1246799 (Oracle, node 94673, in the staged build) reads
   $?a137032[Penance's first bolt][$@spelldesc1246798 "Casting Prayer of Mending heals your target for $s1"];
   only the Discipline half was scripted. 1246798: effect 0 heal, SP coefficient 12.22; the Holy Priest aura 137031
   effect 18 adds +55 % by label 7100 (`bots dmgmods Flolarsiarpe 1246798` lists it: HealingAndDamage pct 2.989).
   Stacks: retail's 33110 heal does not rise with stacks (event amounts flat per bounce); our per-bounce amount matches.
2. Renew. The reference casts no Renew: its 61 applications are Holy Word: Serenity / Ultimate Serenity with Lasting
   Words (32, 4-5 per Serenity) and Light's Resurgence on Prayer of Mending heals (the rest). Durations 8.4 s (Lasting
   Words 6 s x 1.4), 16.8 s (12 s x 1.4), 21.0 s (15 s x 1.4) and 27-52 s (added onto a running Renew): Preemptive Care's
   +40 % (effect 1) applies, its flat +4 s (effect 0, the Discipline Atonement text) does not, and Lasting Words adds its
   seconds to the Renew already there. Ours: spell_pri_lasting_words cast Renew with SPELLVALUE_DURATION 6000/12000,
   which skips the duration modifiers and replaces (shortens) a running Renew; the flat +4 s applied to every Renew.
   Ticks: reference 614 over 156 s (3.93/s, 13.1 k raw per tick, 30 % crits); ours 1.7-2.2/s before.
3. Smite. Reference: 17 Benediction + 9 Flash Heal + 8 Serenity + 17 Prayer of Mending, 11 Smite. Ours (round 1 and
   wave 1): 39-49 Smite, 1-4 Flash Heal, 7-11 Benediction, 4-8 Serenity. Each Flash Heal / Benediction cuts Serenity by
   6 s (Serendipity), so Smite displaced the Flash Heals that keep Serenity (its Benediction, Ultimate Serenity and five
   Lasting Words Renews) coming. The Flash Heal rule's target_hp_pct is the projected health of the member (heal
   prediction, BotRotationMgr.cpp G_TargetHpPct), which six healers keep at 90+ percent.
4. Boot errors: spell_pri_eternal_sanctity (1215245 is now one effect, aura 219 label 3635 duration +12 s on Apotheosis:
   data only, the script row is removed); spell_pri_guardian_spirit (47788 effect 1 is now SPELL_EFFECT_DUMMY 40 = heal
   percent, the death prevention is effect 2 SPELL_AURA_SCHOOL_ABSORB_OVERKILL; the script now binds effect 2 and heals
   for effect 1 percent).

## Changes per build
- 67e48862c8 (wave 1): Prompt Prognosis heal; Preemptive Care flat seconds for Discipline only (spell_pri_preemptive_care);
  Guardian Spirit on effect 2; Eternal Sanctity row removed; Serenity on any member at 90 percent in combat.
- 5894c6df79 (wave 2): Lasting Words adds its modified seconds to a running Renew (else applies one of that length);
  Light's Resurgence Renew fully triggered; Flash Heal at 90 percent with half the mana.
- 0ef183f71f (wave 3, final): Flash Heal at 95 percent with half the mana.

## Results (raw healing per second against the reference player; all copies 25 players, 0 deaths)
| wave | copy | enc | kill s | raw k/s | ratio | eff ratio | 33110 k/heal | 1246798 k/heal | Renew ticks/s | Smite | Flash+Bened. | Serenity |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | p-a | 1 | 139.4 | 213.6 | 0.84 | 0.91 | 12.3 | 124.4 | 2.05 | 47 | 10 | 5 |
| 1 | p-c | 2 | 137.4 | 211.2 | 0.83 | 0.92 | 12.1 | 124.3 | 2.17 | 39 | 10 | 7 |
| 1 | q-d | 3 | 137.9 | 208.0 | 0.82 | 0.80 | 12.0 | 121.5 | 2.18 | 42 | 8 | 7 |
| 1 | q-b | 4 | 144.8 | 201.9 | 0.80 | 0.94 | 12.3 | 105.4 | 1.68 | 45 | 12 | 6 |
| 2 | p-e | 7 | 141.8 | 242.0 | 0.96 | 1.05 | 13.1 | 120.7 | 2.72 | 45 | 13 | 7 |
| 2 | q-f | 5 | 139.2 | 199.9 | 0.79 | 0.84 | 12.1 | 111.9 | 1.95 | 49 | 11 | 6 |
| 2 | p-g | 6 | 139.9 | 205.5 | 0.81 | 0.79 | 12.7 | 118.1 | 2.14 | 46 | 10 | 5 |
| 2 | q-h | 8 | 144.1 | 236.5 | 0.93 | 0.86 | 13.1 | 119.8 | 2.76 | 48 | 12 | 6 |
| 3 | p-i | 9 | 148.1 | 288.1 | 1.14 | 1.19 | 12.4 | 113.2 | 3.17 | 29 | 48 | 7 |
| 3 | q-j | 10 | 148.5 | 427.4 | 1.69 | 2.09 | 12.6 | 114.8 | 3.34 | 21 | 60 | 12 |
| 3 | p-k | 11 | 137.3 | 256.7 | 1.01 | 1.03 | 11.9 | 113.5 | 2.08 | 28 | 33 | 8 |
| 3 | q-m | 12 | 147.8 | 282.5 | 1.12 | 1.01 | 12.4 | 109.8 | 2.73 | 33 | 33 | 8 |
| ref | | | 156.1 | 253.1 | | | 13.8 | 199.0 | 3.93 | 11 | 26 | 8 |

Medians: wave 1 0.83, wave 2 0.87, wave 3 (final build) 1.13 (worst 1.69 high, 1.01 low). Prayer of Mending as
Warcraft Logs groups it (33110 + 1246798): wave 3 30.1-33.1 k/s vs 41.7. Renew raw wave 3: see wave3-priest.txt.

## Open
- q-j (encounter 10, 19 targets) is 1.69: effective 2.09 of the reference; the raid took more damage in that pull
  (19 targets against 4-11 in the others), and the priest spent 30 Flash Heals and 30 Benedictions; mana ended at 57.6 %.
- Prompt Prognosis 110-124 k raw per heal vs 199 k (reference non-crits 120-181 k, 5 of 17 crits at 286-372 k);
  `bots dmgmods` shows the +55 % label modifier applied, SP 3214, so the gap is not a missing modifier; not traced further.
- Renew ticks 2.1-3.3/s vs 3.93/s; Light's Resurgence (12 % per 33110 heal) and Lasting Words now match the reference's
  sources and durations by code reading; per-application counts are not in the bot event log (no aura events).
- Benediction rule (Flash Heal upgraded at 90 percent) and Divine Hymn (one cast per pull, high raw and near-zero
  effective; the reference casts none) are unchanged.
