# Run 41: 12.1 class set bonuses (Affliction, Beast Mastery, Marksmanship, Survival, Balance, Windwalker, Mistweaver, Vengeance, Discipline, Outlaw)

Slice `slice-i1385-r41`. Code: `spell_warlock.cpp`, `spell_hunter.cpp`, `spell_druid.cpp`, `spell_monk.cpp`, `spell_dh.cpp`,
`spell_priest.cpp`, `spell_rogue.cpp`; `sql/updates/world/master/2026_12_09_25_world_tier_set_12_1_bonuses.sql` (spell_script_names,
spell_proc 1296589 / 1301405 / 1307795); `sql/updates/characters/master/2026_12_09_15_characters_bot_rotation_outlaw_free_dispatch.sql`
(native 260 only, from `dsl/native/260_outlaw.dsl`).

| file | what |
|---|---|
| `make_stages.py` | builds `wing1-tier.stage` from run 35's `wing1-bf.stage` and the dummy stage files |
| `wing1-tier.stage` | corrected wing 1 roster (suffix `tr`): Outlaw wears Chosen Bloodslayer's Hexweave (set 2064: 271510/271508/271513/271509/271511 at the other bots' tier bonus ids) and a main hand (268209); Windwalker agility polearm 268215 and trinket 270164; Restoration shaman 272270 + shield 237831; Holy paladin 237843 + 237831 and trinket 274495; no off-hand line beside a two-hander (Jayson, Wghunt, Korban); one line per slot. Stage: 516 ok, 0 failed |
| `wing1-tier-tq.stage` | the same roster under the suffix `tq` (second organic pull), 541 ok, 0 failed |
| `dummy-before.stage` / `dummy-after.stage` / `dummy-after2.stage` | one bot per 12.1 spec at the lone Raider's Training Dummy (spawn 850249) |
| `dummy-before.txt` / `dummy-after.txt` / `dummy-after2.txt` | `run37-affliction-beast-mastery/dummy_mix_pets.py` over 180 s. Before = commit 06dea546f8's parent scripts (the world migration's rows stay in the DB); after2 is the measured after window (the first after window shows ~70% of its time active) |
| `set-aura-presence.txt` | `.bots aura <bot> <spell>` effect amounts: every 2pc and 4pc aura present |
| `dmgmods.txt` | `.bots dmgmods <bot> <spell>`: the modifier effects that reach each spell |
| `tier.check` / `tier-check.txt` | per-bonus log line counts, 17 pass, 2 fail (Seed of Corruption, Boomstick: not exercised) |
| `pull-encounter-1.*` / `pull-notes-1.txt` | encounter 1 (roster `tr`): wipe at 518.4 s, Uncoiled Rage at 423.3 s after the boss stood at 43.7% entering Stage Two; Stage One 103.7 s |
| `pull-encounter-3.*` / `pull-notes-3.txt` | encounter 3 (roster `tq`, fresh instance 2): kill 379.9 s, 0 deaths, Stage One 103.2 / Intermission 124.5 / Stage Two 152.2 s |
| `vsref_compare.py` / `vsref-run35p10-run41p3.txt` | each player's vs_ref in run 35 pull 10 (427 s) beside run 41 encounter 3 |
| `dsl/` | the rotation DSL tree with `native/260_outlaw.dsl` spending 1301405 first |

## Per bonus

| spec | bonus | present | modifier reaches | scripted | seen |
|---|---|---|---|---|---|
| Affliction | 2pc 1296568 | yes | Corruption 146739 eff 0/3, Agony 980 eff 1/2 | data | dmgmods |
| Affliction | 4pc 1296569 | yes | 1305774 reaches Corruption, Agony | `spell_warl_unstable_affliction_tier_set`, `spell_warl_seed_of_corruption_tier_set` | Unstable Empowerment stack lines; Seed never cast (rotation: 3+ targets within 10 yd) |
| Beast Mastery | 2pc 1296631 | yes | - | `spell_hun_barbed_shot` (extra Stomp at 50%) | `Barbed Shot: pet extra Stomp at 50%`; dummy Stomp hits 13 -> 20 |
| Beast Mastery | 4pc 1296632 | yes | - | `spell_hun_stomp_tier_set`, `spell_hun_cobra_shot_tier_set` | `Stomp hit ... Cobra Fang N stacks`, `Cobra Shot consumed`; dummy Cobra Shot 759k -> 939k |
| Marksmanship | 2pc 1296633 | yes | Explosive Shot 212431 duration +1000 ms, damage eff 1/2 (not 212680, which records no damage) | data | dmgmods |
| Marksmanship | 4pc 1296634 | yes | Aimed Shot 19434, Rapid Fire 257045 | `spell_hun_explosive_shot` (each burst -500 ms on both) | `Explosive Shot burst: ... -500 ms` |
| Survival | 2pc 1296636 | yes | Mongoose Fury 259388 points 2/3 | data | no Mongoose Fury: the build has no Mongoose Bite 259387 |
| Survival | 4pc 1296635 | yes | Mongoose Fury points 0-3 | `spell_hun_boomstick_tier_set` | not seen: no Mongoose Fury up |
| Balance | 2pc 1296603 | yes | Starsurge 78674 | `spell_dru_starfall_tier_set` (1301742 on every enemy in 40 yd in combat) | `Starfall struck N enemies` (raid); 1301742 hits in the encounter report |
| Balance | 4pc 1296604 | yes | 1301768 reaches Starfire 194153 (dmgmods: amount 5 at the moment read) | `spell_dru_eclipse_tier_set`, `spell_dru_akilzons_clarity` | `Akil'zon's Clarity 10%`; `.bots aura` stacks 7 / eff 0=7 |
| Windwalker | 2pc 1296621 | yes | - | `spell_monk_fists_of_fury` (opening 117418 at 50%) | `Fists of Fury opening strike ... at 50%` |
| Windwalker | 4pc 1296624 | yes | 1297033 reaches Rising Sun Kick 185099 | `spell_monk_windwalker_tier_set_4pc`, `..._rising_sun_kick_tier_set`, `..._spinning_crane_kick_tier_set`, `..._channel_tier_set` | `Rising Sun Kick consumed 6 stacks`, `Spinning Crane Kick consumed` |
| Mistweaver | 2pc 1296619 | yes | label modifier reaches 185099 | data | dmgmods |
| Mistweaver | 4pc 1296620 | yes | 1296687 (charge + cost) | `spell_monk_mistweaver_tier_set_4pc` | `granted the free kick` / `consumed the free kick` |
| Vengeance | 2pc 1296613 | yes | Sigil of Flame 204598 periodic +50% | `spell_dh_soul_cleave_tier_set` | `Soul Cleave: Sigil of Flame ... 7690 ms -> 9690 ms` |
| Vengeance | 4pc 1296614 | yes | - | `spell_dh_vengeance_tier_set_4pc` | dummy non-crit mean: Sigil of Spite 33896 -> 71003, Immolation Aura 962 -> 1382 |
| Discipline | 2pc 1296577 | yes | Penance damage 47666 | `spell_pri_penance_tier_set` | `Penance: Mind Blast cooldown -2000 ms` |
| Discipline | 4pc 1296578 | yes | 1307795 bonus coefficient on Power Word: Shield (spell_proc: one charge spent by it) | `spell_pri_mind_blast_tier_set` | `Mind Blast: next Power Word: Shield empowered`; `.bots aura` 1307795 present, then absent |
| Outlaw | 2pc 1296588 | yes | Dispatch 2098 | data | dmgmods |
| Outlaw | 4pc 1296589 | yes | 1301405 (spell_proc: Sinister Strike / Ambush, 20%; Dispatch spends it) | `spell_rog_outlaw_tier_set_4pc`, `spell_rog_finisher_combo_point_damage`, rotation | `granted a free Dispatch` 47, `free Dispatch at 7 combo points` 46 |

## Dummy, 180 s (before -> after2)

| spec | before | after | change |
|---|---|---|---|
| Affliction | 67740 | 74595 | +10.1% |
| Balance | 53920 | 52285 | -3.0% (no Starfall single-target; Starfire mean shifts with Eclipse uptime) |
| Beast Mastery | 35906 | 34763 | -3.2% (Cobra Shot +24%; the pet's Kill Command hits 71 -> 53) |
| Marksmanship | 49081 | 51717 | +5.4% |
| Survival | 22239 | 23240 | +4.5% (no bonus engages: noise) |
| Windwalker | 53779 | 60214 | +12.0% |
| Mistweaver | 19379 | 24889 | +28.4% |
| Vengeance | 10364 | 10245 | -1.1% |
| Discipline | 13906 | 14336 | +3.1% |
| Outlaw | no dummy hits (Maddoxtb never engaged) | 38751 | - |
