# Run 58: Fury rage, Elemental Blast hits, Windwalker Fists of Fury (slice i1385-r58)

`bots.conf`: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`, `Bot.Debug.SpellHits = 1`, `Bot.Debug.CombatMetrics = 1`,
`Bot.Raid.PartiesPerWing = 3` (`reload config`) so the three rosters pulled at once in three instances.

## Staging
- Fury Hrwarr: retail Nek'zali raid finder Fury players wear two two-handers (Titan's Grip), `wcl-72-weapons.txt`. The run 51
  roster's crafted one-hander 237839 + shield 237831 are replaced by 268213 + 280799, Hero track 334 (bonus 6652/13334/12854),
  the pair several of those players wear. `.bots give` puts 280799 in slot 16 (character_inventory after `saveall`), and off-hand
  swings land: 345 off / 340 main white swings for Hrwarrma in the first window. The rest of the roster's weapons fit their specs.
- `scripts/make_stages.py ../run57-dmg-gaps/wing1-kz.stage . mp,mq,mr m`: `wing1-{mp,mq,mr}.stage` (run 57 Hero roster under fresh
  suffixes, Fury weapons fixed), `release-*.stage`, `dummy.stage` (3 Fury, 3 Elemental, 3 Windwalker, run 57 dummy spots).
  `stage-library check`: only the acknowledged finder `role` finding.

## Causes and fixes (dummy: `dummy-windows.txt`, `fury-rage.txt`)
| gap | cause | fix | dummy before -> after |
|---|---|---|---|
| Fury auto attack rage | `CalcMeleeAttackRageGain` truncated speed x 1.75 to whole rage (3.6 s: 6.3 -> 6, off hand 3.15 -> 3); War Machine 262231's three aura-213 effects (Arms 10, Fury 20, Protection 50) all applied | `Unit.cpp`: rage kept in tenths; `spell_warr_war_machine_rage` zeroes the other specializations' effects | auto rage per swing 9.1-9.4 -> 6.9-7.2 |
| Recklessness "+50% all Rage" | already applied: aura 213 for auto attacks, and its aura-108 PointsIndex modifiers on Raging Blow/Crushing Blow/Bloodthirst/Execute/Bladestorm/Odyn's Fury energizes (Crushing Blow 18 rage = 12 x 1.5, Bloodbath 12 = 8 x 1.5) | none | - |
| Rampaging Berserker 1269309 | Recklessness's EFFECT_13 (Rampage cost) and EFFECT_14 (damage) carry no amount; the talent's -15 Rage / +5% never applied | `spell_warr_recklessness_rampaging_berserker` | - |
| Imminent Demise 445606 | stacks were added, never spent by Bladestorm | `spell_warr_bladestorm_imminent_demise`: one extra 50622 strike per stack, spread over the channel | Bladestorm strikes 11-12 -> 15-18 per 180 s |
| Fury result | | | Rampage 15-16 -> 17.3-19.0/min, dps 74-76k -> 94-101k (retail Rampage 27.4/min) |
| Elemental Blast Overload 120588 | it has a 2 s cast time (CastingTimeIndex 5) and no cast-while-casting attribute; the mastery script cast it untriggered: it failed or started a cast bar that blocked the shaman | Overloads cast with `TRIGGERED_IGNORE_CAST_TIME / IGNORE_CAST_IN_PROGRESS / IGNORE_GCD` | 120588 2-7 -> 16-18 hits; casts 44 -> 60/min |
| Feedback Loop 1270064 | no script ("Overloads have a 25% chance to cause an additional Overload. This effect cannot chain.") | one extra roll per Overload proc | LB Overloads per Lightning Bolt 0.90 -> 1.17 (retail 1.33-1.45) |
| Power of the Maelstrom 191861 / Fusion of Elements 462840 | no script: Lightning Bolt / Chain Lightning never granted 191877, so Lava Burst never fired Fusion of Elements' 40% Elemental Blast (retail: the extra 117014 hits after `removebuff 191877`, `wcl-262-blast-per-cast.txt`) | `spell_sha_power_of_the_maelstrom` (spell_proc once per cast), `spell_sha_power_of_the_maelstrom_consumed` (one stack per Lava Burst, fires 117014 at 40%; 168534 gets `PROC_ATTR_TRIGGERED_CAN_PROC` so it overloads) | Elemental Blast hits 14-16 per 14-16 casts -> 31-39 per 20-22 casts; with Overloads 1.0-1.1 -> 2.3-2.6 per cast (retail 3.3); dps 52-61k -> 90-98k |
| Windwalker Fists of Fury | Xuen's Battlegear 392993 (both builds; `talents-269-bot-vs-wcl.txt`) had no script: critical Rising Sun Kicks -4 s, Spinning Crane Kick -0.5 s per target (max 2.5 s). Heart of the Jade Serpent fires on the dummy (443421 applied on Whirling Dragon Punch, 57 lines for Andersma). The rotation gated Fists of Fury on chi >= 3 and Rising Sun Kick on chi >= 2, above their real cost under Harmonic Combo / Zenith | `spell_monk_xuens_battlegear_*`; `dsl/native/269_windwalker.dsl` gates both on `affordable()` (characters migration) | Fists of Fury ~14 -> 21-22 per 200 s (4.5 -> 6.5/min; retail 8.2), dps 48-60k -> 75k |

Blackout Kick is not spent ahead of Fists of Fury: its rules sit below Fists of Fury's; Blackout Kick 36-38 per 180 s on the
dummy (retail 7.4/min) is the fallback when Fists of Fury and Rising Sun Kick are on cooldown.

## Pulls (organic, three fresh rosters in parallel, binary 096abad10d)
| encounter | roster | kill | deaths | Fury vs_ref | Elemental vs_ref | Windwalker vs_ref |
|---|---|---|---|---|---|---|
| 1 | mp | 256.4 s | 0 | 1.85 | 0.66 | 0.43 |
| 2 | mq | 234.7 s | 0 | 1.83 | 0.66 | 0.58 |
| 3 | mr | 256.8 s | 0 | 1.03 | 0.59 | 0.53 |

Median 256.4 s (target 235 s; run 57 239.3 s). Raid damage per second 1.36 / 1.43 / 1.34 M (run 57 1.42 M): the fixed specs
gained (Fury +15%, Elemental +13% in two pulls) but the other specs varied by more (Arcane 92-127k, Balance Wgdruid 49-68k,
Hrwarrmr active 57% in pull 3). Reports: `pull-encounter-{1,2,3}.txt|json`.

## Left
- Fury Rampage 17-19/min against 27.4: retail Slayers swing 95-100 times a minute (`wcl-72-weapons.txt` gear, `wcl-72-buffs.txt`:
  Recklessness up 61%, Frenzy 99%, Enrage 95%, Wild Strikes 92%, haste rating 1058-1147); the bot swings 58-62 a minute
  (haste rating 696, `.bots stats`). The roster's gear is not a retail Fury's.
- Elemental Blast 2.3-2.6 hits per cast against 3.3.
- Windwalker in the raid: active 72-84%, 37-45 casts a minute.
