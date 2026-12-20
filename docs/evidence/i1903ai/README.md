# i1903ai: combined measurement of the second offline round (i1903ac, ad, ae, af) through The Hoardmonger (item 1903)

Base: bots 4640dc8aab9. Branch slice/i1903ai = the commits of slice/i1903ac (5f02a1cc6b2), slice/i1903ad (61e556ebfcf),
slice/i1903ae (3ae8e9bd462) and slice/i1903af (970e7834880), cherry-picked in that order onto bots (linear; their i1903ab
commits are already in bots). No conflict. Staging: `den-key2.stage` (party a, +2: i1903ac's file with the 295 Thalassian
flask 241320) and `den-key24.stage` (party b, the same roster with `keystone 586 24`), one copy each (`--suffix a`, `--suffix b`),
staged one after the other; no GM command after the stage. Slice loggers: `Logger.spells.{rogue,monk,druid,dmgcalc}=2`.
Telemetry run_id 3. Raw windows: `RAW-WINDOWS.md`.

## Merge, migrations, boot

- The two `2026_12_19_16` world migrations collide: `2026_12_19_17_world_monk_counterstrike_procs.sql` (i1903ae) and
  `2026_12_19_18_world_monk_purified_spirit_single_target.sql` (i1903af), ids from `wow-sql-migration next`; `check`: ok.
- `2026_12_19_13_world_rogue_trickster_scripts.sql` is edited in place by i1903ad (re-applied, hash c659719c...).
- `2026_12_18_01_characters_bot_rotation_generated.sql`: `compile_dsl.py --migration` "already carries the source (54 rows)";
  `--verify-migrations` ok (only i1903af changed the DSL).
- `boot.check` / `boot-check.txt`: 44/44 PASS - i1903ab's, ad's, ae's and af's boot checks on the renamed files. The only
  Validate()/effect-mismatch lines for warrior/shaman/rogue/druid/monk scripts are the three bots already has
  (`spell_dru_inner_peace`, `spell_dru_eclipse_aura` x2).

## Keystone and route (`keystone-lines.txt`)

| party | holder | insert | timer running | route to The Hoardmonger | result |
|---|---|---|---|---|---|
| a (+2) | 23:00:01.6 | 23:01:15.0 (prep 68.4 s) | 23:01:25.1, affixes 165 0 0 0 | 21 pulls, 68 kills, 0 deaths, pull at 23:11:28.3 = 603.2 s | kill 33.4 s, 0 deaths |
| b (+24) | 23:00:18.8 | 23:01:09.6 (prep 45.7 s) | 23:01:19.6, affixes 9 10 147 0 | route pulls 1-4 cleared with 0 deaths, wipe on route pull 5 | stopped (logged out) |

i1903ab: party e pull at 559 s, kill 29.7 s; party f wiped on route pull 1. Reference: pull at 270 s.

## Party b (+24): route pull 1 (`wipe-b-plus24.txt`, `casts-per-minute.txt`, `b-trash-throughput.txt`)

- No `pull add` and no engage of Keen-Eyed Strikers 11000511 / 11000523 / 11000596: the route logged `route_skip` for all three
  at 23:01:37 and none appears again before the wipe. Pull 1 (2 Thornclaw Gatherers) engaged 23:01:46.7, cleared 23:02:37.2
  (50.5 s, 0 deaths; i1903ab: 63 s, then 3 Strikers joined and the party wiped).
- Purified Spirit 450820 damage (telemetry): Viadokb 41 ticks on 9 units, every one an engaged pull enemy (Gatherers of pulls
  1-3, Striker 11000500 of pull 3's pack, Earthwhisper Tender, Spirit of Hunger, one Starvation Effigy); no tick on an idle unit.
  Debug line `Purified Spirit 450820: Viadokb expels ... on N enemies` 8 lines, N 1-2.
- Healer casts, route pull 1 (50.5 s) against i1903af section 4 (reference 62 s / i1903ab 62 s):

| spell | ai b | i1903ab f | reference |
|---|---|---|---|
| Chain Heal 1064 | 0 | 0 | 12 |
| Healing Wave 77472 | 15 | 3 + 3 Healing Surge | 11 |
| Riptide 61295 | 7 | 10 | 9 |
| damage: Flame Shock, Lightning Bolt, Chain Lightning | 2, 2, 1 | 8 CL, 5 LB, 5 FS, 3 LvB | 1 |

  Over pulls 1-5 (362 s): Healing Wave 75, Riptide 49, Chain Heal 3, Flame Shock 14, Chain Lightning 11, Lightning Bolt 9.
  The damage casts fell from 21 to 5; Chain Heal still almost never fires.

## Party b (+24): the wipe on route pull 5 (`wipe-b-plus24.txt`)

Route pull 5: Spirit of Hunger 245855 (11000504) with 2 Earthwhisper Tenders and a Thornclaw Gatherer, pulled 23:05:54.9.
Deaths: Tretrarreisb and Saedragliaxb 23:06:38.9 (+44 s), Kukokarnb 23:07:29.5 (+95 s, wipe detected), Viadokb 23:07:43.6,
Tuflashorb 23:07:48.7; every killer is Spirit of Hunger.

- Damage taken in the 114 s: Spirit of Hunger Feast of Misery 1238725 15.0M on all five (76 hits, mean original 233-289k),
  Spirit of Hunger melee 4.37M + 15.06M absorbed on the tank (36 hits, mean original 540k), Earthwhisper Tender melee 2.73M +
  12.14M absorbed, Thornclaw Gatherer melee 1.74M + 7.32M absorbed, Stagger 13.4M.
- Maximum health falls in steps: Viadokb 1.46M -> 333k, Tuflashorb 1.09M -> 435k, Kukokarnb 1.04M -> 573k. Starvation Effigy
  245567 (summoned by Spirit of Hunger every 23.5-26.5 s) casts Insatiable Hunger 1238801 every 6-6.5 s (SpellEffect aura 133
  MOD_INCREASE_HEALTH_PERCENT -15 per stack, radius index 48, 25 s, dispel type curse; telemetry `dispel/applied` on all five).
  Effigies lived 8 s, 6 s, 21 s; the fourth (23:07:24) was never killed.
- No dispel: no cast of Purify Spirit 77130 by Kukokarnb (or Remove Corruption by Tuflashorb) in the whole run, and no refusal
  or `dispel` line in Bots.log. The rotation has `when knows(77130) and ready(77130) and in_combat and dispel_magic_curse` high
  in 264_restoration.dsl (line 47); why it never matched (knows, the target picker, or a held aura) is not read.
- Throughput in pull 5: healer 156.7k/s effective (23.8% overheal), tank taken 104.6k/s + 328.9k/s absorbed.

## The Hoardmonger, party a (+2): encounter 1 (`encounter-1.txt`, `encounter-1.json`)

Kill 33.4 s, no deaths. Damage taken: tank 1.51M, 1.40M absorbed; Bonespike Slam 1235129 hit the three damage dealers once each
(1.32M, max 454k) - none in i1903ab's kill. There is still no stored Hoardmonger reference (`telemetry encounter --ref`), so the
reference is the Hoardmonger window of Rq8vjW6TXLaMwYPA#1 (+24, 236.4 s, `../i1903ab/ref-hoardmonger-window.txt`): damage per
second is context only; per hit and casts per minute compare.

| spec | ai a dps (33.4 s) | i1903ab e dps (29.7 s) | ref dps boss / all (+24) | ai casts/min | i1903ab casts/min | ref casts/min |
|---|---|---|---|---|---|---|
| Brewmaster | 83,123 | 127,776 | 115,164 / 191,277 | TP 16.2, KS 10.8, BoK 10.8, BoF 9.0 | TP 12.1, KS 10.1, BoK 10.1 | TP 11.9, KS 10.4, BoK 11.7, BoF 10.2 |
| Feral | 265,318 | 295,861 | 227,323 / 448,591 | Shred 21.6, FB 10.8, Ravage 5.4 | Shred 22.2, FB 10.1, Ravage 8.1 | Shred 19.3, FB 10.7, Ravage 7.4 |
| Restoration | 11,233 dps, 24,246 hps (85.3% overheal) | 17,044 dps, 20,668 hps (99.7%) | 24,196 / 48,657 dps | HW 10.8, Riptide 10.8, Chain Heal 1 cast | Riptide 14.1, HW 8.1 | CH 9.4, Riptide 6.9, HW 4.3 |
| Arms | 193,370 | 181,862 | 259,096 / 442,814 | Execute 14.4, MS 10.8, OP 10.8, HS 5.4 | MS 20.2, OP 10.1, HS 6.1 | MS 19.3, Execute 14.2, OP 8.1, HS 5.1 |
| Outlaw | 174,759 | 196,172 | 210,758 / 416,974 | SS 14.4, Dispatch 10.8, BtE 7.2, PS 5.4 | Dispatch 12.1, BtE 8.1, PS 12.1, SS 12.1 | PS 19.8, SS 17.0, BtE 12.2, Dispatch 10.7 |

Brewmaster's drop: Touch of Death landed as the finisher (158k on a boss at 0.7%; i1903ab 513k, the 35% branch), Purified
Spirit 450820 no tick on the boss (i1903ab 184k, the area copies), Coalescence 107k (253k). Outlaw: Main Gauche 23 hits / 601k
(i1903ab 62 / 1.80M), Killing Spree 57841 17 / 57842 17 hits.

## Per hit before armor, boss only (`prehit-a-plus2.txt`, `prehit-b-plus24.txt`; `prehit_boss.py`)

`prehit_boss.py` keeps a `DmgDone` line only when the next line is the `DmgTaken` line of the same spell (the hit landed; the
aura-application estimates of `CalculateEstimatedAmount` have none) and splits by victim: The Hoardmonger (241812) against
the reference's normal hits on actor 28, and every victim (pooled, as i1903ab). Party b never reached the boss: pooled only.

| spec | ability | ai boss | ai pooled (a / b) | i1903ab pooled (e) |
|---|---|---|---|---|
| Brewmaster | Tiger Palm | 0.46 (n 9) | 0.52 / 0.52 | 0.54 |
| | Keg Smash | 0.89 | 0.41 / 0.45 | 0.45 |
| | Blackout Kick / Breath of Fire / Empty Barrel | 0.99 / 0.91 / 1.05 | 0.84 / 0.79 / 0.83 | 0.86 / 0.81 / 0.87 |
| | Coalescence | 0.41 | 0.31 / 0.43 | 0.36 |
| | Aspect of Harmony | 0.04 (n 14) | 0.05 / 0.33 | 0.12 |
| | Purified Spirit | - | 0.28 / 1.54 | 3.23 |
| | Harmonic Surge | 0.99 | 1.82 / 0.89 | 1.12 |
| Feral | Shred / Rip / Rake dot | 1.45 / 1.23 / 1.45 | 1.12 / 0.97 / 0.89 | 1.13 / 1.00 / 1.02 |
| | Ravage / Ferocious Bite | 0.39 / 0.45 | 0.19 / 0.47 | 0.22 / 0.51 |
| | Dreadful Wound / Tear | 1.70 / 1.59 | 1.41 / 1.09 | 1.42 / 0.69 |
| | Frantic Frenzy dot | 0.40 | 0.28 / 0.31 | 0.30 |
| Restoration | Flame Shock dot / Acid Rain | 0.88 / 0.93 | 0.88 / 0.93 | 0.83-0.88 / 0.93 |
| Arms | Mortal Strike / Overpower / Execute | 0.82 / 0.98 / 0.97 | 0.83 / 0.79 / 0.93 | 0.76 / 0.86 / 0.91 |
| | Deep Wounds / Perfected Guillotine / Venomfang | 0.25 / 0.44 / 0.53 | 0.22 / 0.60 / 0.53 | 0.22 / 0.44 / 0.53 |
| | Heroic Strike / Cleave | 0.63 / 0.61 | 0.62 / 0.68 | 0.73 |
| Outlaw | Sinister Strike / Dispatch / Between the Eyes | 0.67 / 0.75 / 0.69 | 0.61 / 0.61 / 0.55 | 0.62 / 0.63 / 0.58 |
| | Pistol Shot / Unseen Blade / Main Gauche | 0.71 / 0.70 / 0.71 | 0.65 / 0.69 / 0.71 | 0.68 / 0.68 / 0.72 |
| | Killing Spree 57841 / 57842 | 0.46 / 0.46 | 0.48 / 0.48 | 0.52 / absent |
| | Blade Flurry copy 22482 | - | 0.71 / 0.73 | 0.19 |

Boss-only moves Keg Smash (0.45 -> 0.89), Ravage (0.19 -> 0.39) and Blackout Kick/Breath of Fire/Empty Barrel (to 0.91-1.05)
into or toward band, as i1903ae predicted. Still low on the boss: Aspect of Harmony 0.04, Coalescence 0.41, Tiger Palm 0.46,
Ravage 0.39, Ferocious Bite 0.45 (Energy term after the log), Frantic Frenzy 0.40, Deep Wounds 0.25, Outlaw 0.46-0.75
everywhere. High: Feral Shred/Rake/Rip/Dreadful Wound/Tear 1.23-1.70 on the boss.

## Debug lines (`debug-lines.txt`) and the round's mechanics

- `Blade Flurry 13877:` 817 lines (a 307, b 510). The copy is 1.095x its source hit before armor (median, both parties; p10 0.88,
  p90 1.39); reference 0.360 / 0.477 / 0.522 (i1903ad). The line reads `x36%` (not 28) and `label x2.00-3.00`: Deft Maneuvers
  381878 EFFECT_0 (SpellEffect 1012996, aura 218 on label 2941, +100) is one of the label 2941 modifiers the copy multiplies by.
  Sources: melee swings 426, Main Gauche 131, then Outlaw abilities; no poison or proc copies.
- Killing Spree: 51690 17 lines; 57841 / 57842 strikes in pairs (telemetry: a 66 / 65, b 54 / 54; on the boss 17 / 17).
- Main Gauche 86392: a 173 hits (boss 23), b 159 (i1903ab e: 719 in 236 s, 62 on the boss).
- Counterstrike 383800 on Tiger Palm (dmgcalc mods of landed Tiger Palms): a 37/66 (56%), on the boss 4/9; b 48/75 (64%);
  i1903ab 25/50; reference 43/47.
- Leech 143924 heals (telemetry, effective / raw): Viadoka 917k / 2.26M, Viadokb 2.63M / 3.51M, Saedragliax a/b 729k / 738k,
  Tretrarreis a/b 488k / 540k, Tuflashor a/b 103k / 293k, Kukokarn a/b 34k / 139k. One heal per damage event (Saedragliaxa
  326 in the 33.4 s kill). The reference window file has damage events only: no reference Leech count.
- No `won't have effect` line; the other debug lines of i1903ab all fire (counts in the file).

## Top gaps (ranked by survival, then damage)

1. +24 survival on route pull 5: Insatiable Hunger 1238801 (curse, -15% maximum health per stack) is never dispelled - Purify
   Spirit 77130 is never cast and no refusal is logged - and the Starvation Effigies live 6-21 s; maximum health falls to
   23-55% and Feast of Misery kills. Likely cause: the Restoration dispel row's condition (`knows(77130)` or
   `dispel_magic_curse`) never matches; unread.
2. Outlaw Blade Flurry copy 1.095x its source before armor against the reference's 0.36-0.52 (about 2.1-3x): `x36%` instead
   of 28 and Deft Maneuvers' +100 on label 2941 (meant for Blade Flurry's own strike) applied to the copy in
   `spell_rog_blade_flurry` (spell_rogue.cpp:354-358).
3. Outlaw per hit 0.46-0.75 on the boss on every ability (Killing Spree 0.46, Sinister Strike 0.67, Between the Eyes 0.69);
   versatility no longer explains it (the Blade Flurry line reads versatility 28.4, reference 27.7). Likely a shared Outlaw
   term (weapon damage, Roll the Bones / mastery / label modifiers); unread.
4. Brewmaster: Aspect of Harmony 0.04 and Coalescence 0.41 on the boss, Tiger Palm 0.46 with Counterstrike on 44-64% of Tiger
   Palms (reference 91%); the boss dps fell from 127.8k to 83.1k (Touch of Death timing, no Purified Spirit copies).
5. Restoration party healing: Chain Heal 0 in pull 1 and 3 in 362 s (reference 12 in the first pull); Healing Wave carries it.
   Arms Deep Wounds 0.25 and Feral Ravage/Ferocious Bite/Frantic Frenzy 0.39-0.45 on the boss stay low; Feral Shred/Rake/Rip/
   Dreadful Wound/Tear are 1.23-1.70 high.
