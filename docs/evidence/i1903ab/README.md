# i1903ab: combined five-spec run (Arms, Restoration, Outlaw, Feral, Brewmaster) through The Hoardmonger (item 1903)

Base: bots cc1b232fe54. Branch slice/i1903ab = i1903y's six unlanded commits (cherry-picked: its i1903w commits are already in
bots), then merges of slice/i1903x (66fcabeba04), slice/i1903aa (a47ad747f2e), slice/i1903z (459decda7ab), all three without
conflicts. Staging: `den-key2.stage` (party +2, i1903y's file as is) and `den-key24.stage` (the same roster with `keystone 586 24`),
one copy each, staged together (`--suffix e`, `--suffix f`); no GM command after the stage. Slice loggers:
`Logger.spells.{rogue,monk,druid,dmgcalc}=2`. Telemetry run_id 6. Raw windows: `RAW-WINDOWS.md`.

## Merge, migrations, boot

- World migrations renamed to free ids: `2026_12_19_13_world_rogue_trickster_scripts.sql` (was _10),
  `2026_12_19_14_world_feral_unseen_predator_frantic_frenzy.sql` (was _12), `2026_12_19_15_world_monk_brewmaster_talent_scripts.sql`
  (was _12); i1903y's `2026_12_19_12_world_arms_resto_talent_scripts.sql` keeps its id. `wow-sql-migration check`: ok.
- `2026_12_18_01_characters_bot_rotation_generated.sql` regenerated from the merged DSL (`compile_dsl.py --migration`, 54 rows;
  `--verify-migrations` ok).
- `boot.check` / `boot-check.txt`: 29/29 PASS - every branch's own boot check on the renamed files, plus no Validate()/effect
  mismatch for any warrior, shaman, rogue, druid or monk script except the three bots already has (`spell_dru_inner_peace` 740,
  `spell_dru_eclipse_aura` 48517/48518; no branch touches them).
- Crash found on the first staged pair (build 00ec60b23b63): SIGSEGV in `ConsumeSupercharge` from a Dispatch
  (`crash-backtrace.txt`). `spell_rog_supercharger::Consume` and `spell_rog_killing_spree_aura::Strike` are called by other
  scripts and read `GetTarget()`, which is null outside an aura hook. Both now use `GetUnitOwner()` (981911f9af4). After it: no
  `won't have effect` line, no crash.

## Keystone preparation (`keystone-rows.txt`, `keystone-lines.txt`)

| party | holder | buffs -> consumables | -> ready | ready check | insert | timer running |
|---|---|---|---|---|---|---|
| e (+2) | 22:14:53.5 | 31.0 s | 56.1 s | 5/5 ready | 22:15:54.7 (+61.2 s) | 22:16:04.7, affixes 165 0 0 0 |
| f (+24) | 22:15:09.7 | 15.6 s | 40.6 s | 5/5 ready | 22:15:55.4 (+45.7 s) | 22:16:05.4, affixes 9 10 147 0 |

All 10 members at the insert: 100% health, Mark of the Wild, Battle Shout, Skyfury, Void-Touched (augment rune), Hearty Well Fed
1233713 (Become Well Fed 1219179 still listed), a flask (Thalassian Resistance: monk, shaman, rogue; Blood Knights: warrior;
Magisters: druid). Affixes: the week is 148 9 10 147; at +24 the bargain is revoked by Xal'atath's Guile (147) and the run has
Tyrannical, Fortified, Guile, the reference's set. Guile is supported (`ChallengeModeRun.cpp` death penalty, 15 s).

Against the reference's buffs (`player_buffs` of the stored 12825 reference): the reference eats a different Hearty Well Fed
(1285644, ours 1233713, whose rating effect 8 reads amount 0 in `bots stats`), carries Warding Incense 1271545 (+5% versatility,
66% uptime on all five; no source found in SpellEffect or ItemEffect triggers) and Bloodlust 7.3%; ours has neither.

## Party f (+24): wiped on its first trash pull (`wipe-f-plus24.txt`)

Route pull 1 (2 Thornclaw Gatherers, 22:16:22) killed both in ~63 s, then the pull gave up `engaged_elsewhere`: 3 Keen-Eyed
Strikers (241816 x2, 245752) engaged from outside the route pull. Deaths: Kukokarnf +66 s (Keen-Eyed Striker, 7% health before),
Viadokf +76 s, Tretrarreisf +87 s (wipe detected), Saedragliaxf, Tuflashorf +88/+89 s. Party stopped (logged out) after the wipe.

- Damage taken in the 89 s: Keen-Eyed Striker melee 8.71M (40 hits; 22 on the tank, 17 on the rogue), Thornclaw Gatherer melee
  8.13M (tank), Razor Dive 1238439 5.76M (19 hits, mean 303k before absorbs; healer 384k mean), Stagger 3.08M.
  Reference, first 130 s of the same +24 key: Razor Dive taken+absorbed median 235k (unmitigated 271k), every melee on the monk.
  Our Razor Dive hit is ~1.3x the reference's.
- Healing: Kukokarnf 4.17M effective in 89 s (47k/s), 7.09M with overheal. Damage done: 105M (1.18M/s; Outlaw 43.7M of it,
  45% Blade Flurry copies).
- Cause: the healer's throughput did not cover the Strikers' extra melee and Razor Dive once they joined, and the rogue/healer
  took Striker damage the reference's tank held. Survival at +24 is the first gap; the +24 Hoardmonger was not reached.

## The Hoardmonger, party e (+2): encounter 1 (`encounter-1.txt`, `encounter-1.json`)

Pull at 22:25:24 = 559 s after the timer (reference: 270 s; i1903n's +2 runs: 672-741 s). Kill 29.7 s, no deaths. There is no
stored Hoardmonger reference (`telemetry encounter 1 --ref`: "no stored reference for encounter 3207"), so the reference is the
Hoardmonger window of Rq8vjW6TXLaMwYPA#1 (+24, 236.4 s, `ref-hoardmonger-window.txt`). A +2 kill and a +24 kill differ in boss
health and damage, so damage per second and damage taken are context only; per hit and casts per minute compare.

| spec | ours dps (+2, 29.7 s) | ref dps on boss / all (+24) | ours main casts/min | ref casts/min |
|---|---|---|---|---|
| Brewmaster | 127,776 | 115,164 / 191,277 | TP 12.1, KS 10.1, BoK 10.1 | TP 11.9, KS 10.4, BoK 11.7 |
| Feral | 295,861 | 227,323 / 448,591 | Shred 22.2, FB 10.1, Ravage 8.1 | Shred 19.3, FB 10.7, Ravage 7.4 |
| Restoration | 17,044 dps, 20,668 hps (99.7% overheal) | 24,196 / 48,657 dps | Riptide 14.1, HW 8.1 | Riptide 6.9, HW 4.3, Chain Heal 9.4 |
| Arms | 181,862 | 259,096 / 442,814 | MS 20.2, OP 10.1, HS 6.1 | MS 19.3, OP 8.1, HS 5.1 |
| Outlaw | 196,172 | 210,758 / 416,974 | Dispatch 12.1, BtE 8.1, PS 12.1, SS 12.1 | Dispatch 10.7, BtE 12.2, PS 19.8, SS 17.0 |

Damage taken on the boss (+2): tank 1.53M, 1.50M absorbed (Stagger); no deaths.

## Per hit before armor (`prehit-e-plus2.txt`, `prehit-f-plus24.txt`; i1903q `prehit_compare.py`)

Ours = median `post` of the `spells.dmgcalc` DmgDone lines (trash and boss) / reference unmitigated median of normal hits on the
boss. Attack power at hit, ours/reference at cast (`ref-ap-at-cast.txt` of i1903q): Brewmaster 5,471/5,733 (0.95), Feral
3,857-4,100/4,028 (0.96-1.02), Restoration spell power 3,753-3,809/3,911 (0.97), Arms 4,456/4,657 (0.96), Outlaw 3,807-3,865/4,080
(0.94). The attack power gap is 4-6%; the rest is the damage done percent and per-spell terms.

- Brewmaster: Aspect of Harmony 0.12, Touch of Death 0.32, Coalescence 0.36, Keg Smash 0.45, Tiger Palm 0.54 (0.81 in f),
  Overwhelming Force 0.56, Special Delivery 0.80, Breath of Fire 0.81, Blackout Kick 0.86, Empty Barrel 0.87, Harmonic Surge 1.12,
  Purified Spirit 3.23.
- Feral: Ravage 0.22 (0.21 in f), Frantic Frenzy bleed 0.30, Ferocious Bite 0.51, Tear 0.69, Unseen Slash bleed 0.74, Primal Wrath
  0.94, Rip/Rake 1.00-1.02, Shred 1.13, Dreadful Wound 1.42.
- Restoration: Lightning Bolt 0.82, Flame Shock 0.83-0.88, Acid Rain 0.93.
- Arms: Deep Wounds 0.22 (our trash ticks against the reference's rolled boss ticks), Perfected Guillotine 0.44, Venomfang 0.53,
  Heroic Strike / Cleave 0.73, Mortal Strike 0.76 (0.88 in f), Overpower 0.86, Execute 0.91, Rend 0.92, Slayer's Strike 0.94,
  Reap the Storm 0.98, Bladestorm 1.01.
- Outlaw: uniform 0.52-0.74: Killing Spree 0.52, Between the Eyes 0.58, Coup de Grace 0.58, Sinister Strike 0.62, Dispatch 0.63,
  Blade Rush 0.66, Unseen Blade / Pistol Shot 0.68, Main Gauche 0.72, Perfected Guillotine 0.74; Blade Flurry copy 22482 0.19.
  Damage share: Blade Flurry 22482 57% (e) / 45% (f) vs 36% in the reference window, Main Gauche 17-24% vs 5.5% (719 hits in e),
  Killing Spree off-hand 57842 absent (reference 4.9%), Between the Eyes 2.4-3.0% vs 6.7%.

## Damage done percent: versatility (stats in `bots-stats-during-run.txt`)

The reference casts' `versatility` field (i1903q `ref-ap-at-cast.txt`) reads as percent x 100 against the reference's own
combatant ratings (Arms 543 rating -> 10.27, Restoration 1209 -> 22.61): Brewmaster 30.46%, Outlaw 27.72%, Restoration 22.61%,
Feral 12.88%, Arms 10.27%. Ours: Brewmaster 13.3-13.7%, Outlaw 11.2-13.7%, Restoration 15.5-23.6%, Feral 5.0-6.1%, Arms 4.9%.
That is a 1.15 (Brewmaster), 1.12-1.15 (Outlaw), 1.07 (Feral), 1.05 (Arms) factor on every hit.

- Gems: the reference Brewmaster wears six Flawless Versatile Garnet 240910 (enchant 8157, crit and versatility, ScalingClass -7,
  MaxLevel 80). `Player::ApplyEnchantment` (Player.cpp:14147-14166) clamps the scaling level to MaxLevel 80: the
  DamageReplaceStat column is 25.2 at 80 against 127.8 at 90, so each gem gives about 12 crit and 5 versatility. Ours: Viadok's gear
  versatility 531 + flask 152 = 683 against the reference's 1,486; crit 815 against 1,154. Unverified: retail's gem amount at 90.
- Rune of the Versatile Warrior 1287770 (82% uptime on the reference Outlaw and Brewmaster), Warding Incense 1271545 (+5%, 66%)
  and the different Well Fed above make up the rest; not measured separately.

## Debug lines (`debug-lines.txt`)

All fire: Killing Spree 51690 (12), Deft Maneuvers 381878 (22), Supercharger 470347 (24), Coup de Grace (11), Unseen Blade (41),
Gravedigger (19), Unseen Predator's Craving (58), Unseen Predator (58), Frantic Frenzy (12), Rip and Tear (94), Tiger's Tenacity
(49), Harmonic Surge 1271011 (31), Aspect of Harmony 450711 (11), Training of Niuzao (93), Purified Spirit (4), Gift of the Ox
(24), Empty Barrel (41), Chi Burst (20), Quick Sip (114). Sweeping Strikes 260708 has no debug line (8 rotation cast rows for
Tretrarreise); Skyfury is on all ten at the insert.

## Top gaps (by damage or survival impact)

1. +24 survival on trash: wipe on route pull 1 (healer 47k/s effective, Keen-Eyed Strikers engaged from outside the pull, Razor
   Dive ~1.3x the reference per hit).
2. Versatility / damage done percent: 1.05-1.15 on every hit of every damage spec; candidates the gem scaling clamp, the rune
   proc, Warding Incense, the Well Fed spell.
3. Outlaw: uniform 0.52-0.74 per hit beyond versatility; Blade Flurry copies at 0.19 of the reference's size and Main Gauche share
   3-4x the reference's; Killing Spree off-hand 57842 missing.
4. Brewmaster: Aspect of Harmony 0.12, Touch of Death 0.32, Coalescence 0.36, Keg Smash 0.45; Purified Spirit 3.23 high.
5. Feral: Ravage 0.21-0.22, Frantic Frenzy bleed 0.30, Ferocious Bite 0.51; Arms: Deep Wounds, Perfected Guillotine 0.44.

## Next

- Store a Hoardmonger reference for `telemetry encounter --ref` (`wcl-ref fetch 3207 --difficulty m+ --keystone 24`, main
  session: it writes docs/reference/wcl).
- The +24 trash wipe: read the pull's `engaged_elsewhere` give-up (which Strikers joined and why) and the healer's cast
  timeline in run_id 6 (archive in RAW-WINDOWS.md) before any spec change; a +24 Hoardmonger needs the party past pull 1.
- Gem scaling: compute enchant 8157 at level 90 against a retail tooltip/SimulationCraft gem value; if retail does not clamp
  at MaxLevel, Brewmaster gains ~800 versatility rating's worth of the gap only partly (the clamp explains crit better than
  versatility).
- Outlaw: Blade Flurry copy size and Main Gauche proc rate; Killing Spree off-hand 57842.
- Brewmaster Aspect of Harmony / Coalescence / Touch of Death, Feral Ravage / Frantic Frenzy formulas against SimulationCraft.
