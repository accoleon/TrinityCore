# Run 46: Final Verdict, Agony / Drain Soul and Blessing of the Bronze (slice slice-i1385-r46)

Nek'zali the Soulcoiler (DungeonEncounter 3470), raid finder wing 3316. Reference: run 42's Warcraft Logs table
(`../run42-hit-scaling/wcl-hit-stat-*.txt`, non-crit mean hit / primary stat on Nek'zali) and the encounter report's
cached Warcraft Logs medians (`telemetry ... encounter 1 --wcl --offline`: the live API answered HTTP 429).

| file | what |
|---|---|
| `make_stages.py` | builds both stage files from run 42's `wing1-hero.stage` (Hero upgrade track); Arms slot 13 gets 274493 instead of the second unique-equipped 273796 |
| `dummy.stage` -> `dummy-after.txt` | Retribution, Affliction, Devastation, Arms (suffix `zd`) in one party at the Raider's Training Dummy (spawn 850249), binary 5e59e21d9e |
| `wing1-hero.stage` -> `pull-encounter-1.*`, `raid-pull1-per-hit.txt`, `bronze-midfight.txt` | the raid roster (suffix `zq`), binary 4c628ed48c: kill 263.7 s |
| `dsl/native/1468_preservation.dsl`, `1473_augmentation.dsl` | the Blessing of the Bronze gate (root-repo copies, one rule changed) |
| `wcl_talents.py`, `map_talents.py` -> `wcl-talents-Retribution.txt` | the ten median retail Retribution players' talents, diffed against the bot's |

## Final Verdict 383328

Talents: the bot's `retribution-default` build holds every node the ten median retail players take 6+ of 10 times
(the diff's only misses, Dawnlight, Greater Judgment, Auras of the Resolute and Hammer of Wrath, are granted nodes the bot
carries at rank 0 and has as auras). Spell data: 383328 effect 0 (AP 4.650690), 137027 effect 10 (+5 %) and Mastery:
Highlord's Judgment (bonus coefficient 1.35) equal SimulationCraft's midnight data (client 12.1.7.71319, hotfixes
2026-12-09). Every modifier aura whose class mask reaches Final Verdict (DB2 scan of aura 107/108 and the label auras 218/219)
was read; two retail modifiers were missing on the bot:

1. **Greater Judgment 231663 never applied its debuff.** The talent is a dummy aura ("Judgment causes the target to take 20%
   increased damage from your next Holy Power ability. Multiple applications may overlap."); nothing cast 197277
   (SPELL_AURA_MOD_SPELL_DAMAGE_FROM_CASTER, the spenders' class mask). Expected x1.20 on every spender after a Judgment
   (the bot casts Judgment 60 times to 113 Final Verdicts a pull; Highlord's Wrath 404512 makes each Judgment two
   stacks); observed x1.00. Fix: `spell_pal_greater_judgment_ret` on 20271/406957 applies 197277 (2 stacks with Highlord's
   Wrath); a spell_proc row (PROC_ATTR_USE_STACKS_FOR_CHARGES) spends one stack per spender hit.
2. **Light Within 1261111 did not reach Avenging Wrath.** "Avenging Wrath further increases the damage of Final Verdict and
   Divine Storm by 10%": the wings carry it on effect 11 (aura 108, base 0). Expected x1.10 under Avenging Wrath, observed
   x1.00. Fix: `spell_pal_avenging_wrath_light_within` sets effect 11 from the talent.

| Final Verdict non-crit mean / strength | before (run 42) | after (run 46) | retail | ratio before -> after |
|---|---|---|---|---|
| dummy, Hero track | 11.54 (Gunnarhh) | 14.47 (Gunnarzd, n 27) | - | x1.25 |
| Nek'zali | 13.80 (Gunnarhq) | 17.54 (Gunnarzq, n 33), 17.44 (Beneszq, n 23) | 25.50 | 0.54 -> 0.69 |

Not explained: the remaining ~1.45x. Retail's non-crit hits spread mean/min 1.60 (69084 / 43203), the bot's 1.26
(47788 / 37933): the gap sits in the variable multipliers (wings uptime, Divine Purpose, judgment stacks), not the floor
(retail min / bot min 1.14). No further spell-data modifier on Final Verdict is missing.

## Agony 980 and Drain Soul 198590

3. **Agony did not ramp.** 980 effect 1 is SPELL_AURA_PERIODIC_DUMMY (period 2 s) and the aura stacks to 8 (CumulativeAura);
   nothing added a stack per tick, so a stack came only from a recast (the default reapply), and an Agony that ran out
   restarted at 1: the up-and-down ticks. Retail (tooltip, SimulationCraft `agony_t::tick`): +1 stack per tick, a refresh
   keeps the stacks. Fix: `spell_warl_agony_stacks` (tick adds a stack up to the maximum without touching the duration; a
   recast on the caster's own Agony refreshes with the stacks kept; a new one starts at 1, or Sudden Onset's 3). Dummy
   ticks now 927, 1858, 2845, 3868, 4929, ... 9466 and hold.
4. **Death's Embrace never loaded.** The scripts read 453189, which is not in the 12.x client data (Validate fails at boot:
   `Spell 980 did not pass Validate() function of script spell_warl_deaths_embrace_dots`). The talent is 234876: up to 40%
   below 35% health, scaled by (1 - health / 35) as SimulationCraft computes it. Now on Agony, Corruption, Unstable
   Affliction and Drain Soul.
5. **Impetuous Wrath 1312998 (dummy aura) was unimplemented**: Drain Soul +10 %, +20 % on a target with the caster's Haunt.

| non-crit mean / intellect on Nek'zali | before (run 42 Yveshq) | after (Yveszq / Joelzq) | retail | ratio before -> after |
|---|---|---|---|---|
| Agony 980 | 0.83 | 2.69 / 2.67 | 3.52 | 0.24 -> 0.76 |
| Drain Soul 198590 | 2.11 | 3.15 / 2.64 | 4.72 (3 of 7 players) | 0.45 -> 0.67 / 0.56 |

## Blessing of the Bronze 381748

In this pull every raid member carried its class's Blessing of the Bronze at 3.9 min (`bronze-midfight.txt`, 25 of 25,
caster Kozalzq, Devastation). In run 42 the Devastation evoker also cast 364342 once on arrival (map 3004, every raid member
within 100 yd), so the cast and its TARGET_UNIT_TARGET_ALLY_OR_RAID reach are not the defect. What run 42 does show: the
Preservation and Augmentation rules gate on `own_aura_up(364342)`, the cast id, which is never an aura, so Zeneths
(Preservation) recast it every cooldown for the whole session (44 casts, each `cast_unverified`). Fix: both gate on the
evoker's own 381748, as Devastation does (migration `2026_12_09_18_characters_bot_rotation_evoker_bronze.sql`).
Not reproduced: why Wgwarrhs lacked 381758 in run 42. 381732-381758 carry no SPELL_ATTR3_ALLOW_AURA_WHILE_DEAD, so a death
removes it, and no rule recasts it while the evoker keeps its own 381748; this pull had no deaths, so that stays a hypothesis.

## Pull (binary 4c628ed48c, encounter 1)

Kill 263.7 s (run 42 Hero-track pull: 334.0 s). vs_ref (`pull-encounter-1.txt`): Retribution Gunnarzq 0.84, Beneszq 0.75
(run 42: 0.58, 0.57); Affliction Joelzq 0.79, Yveszq 0.72 (run 42: 0.34, 0.56); Arms Wgwarrzq 0.50; Devastation Kozalzq 0.30.
One pull.
