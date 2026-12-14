Holy Paladin raid healing, raid finder Nek'zali the Soulcoiler (3470), round 3, slice i1716hp3 (branch slice/i1716hp3).

Changes
- contrib/bots/rotations/native/65_holy.dsl, migration sql/updates/characters/master/2026_12_14_31_characters_bot_rotation_holy_paladin_raid_build_rows.sql
  (adds the `bot_rotation_strategies.boss_melee_from` column idempotently, then the compiled spec 65 row).
- New rotation directive `boss_melee_from <spell>` (compile_dsl.py, dslcheck.py, README.md, CHAR_SEL_BOT_ROTATION_STRATEGIES,
  BotRotationMgr::KeepsMeleeInBossEncounter, BotAI::IsMeleeHealer): a `posture melee` healer keeps its melee posture in a
  boss encounter while it knows the spell. Holy: `boss_melee_from 432459` (Holy Bulwark, taught by Lightsmith's Holy Armaments).
  Gate chosen: the hero-tree spell, because the Lightsmith raid rows already spend on melee-range abilities (Shield of the
  Righteous, Judgment) and the only melee reference is the Lightsmith; Herald bots keep the healer band.

Hero-tree / build gated rows (65_holy.dsl line numbers at fd7c13b3d6)
- Lightsmith only (knows 432459): 9 boss_melee_from; 94 Light of Dawn 5 HP 4 below 80; 97 raid Judgment on cooldown (new);
  98 / 120 Shield of the Righteous; 119 Word of Glory below 60; 141-143 Holy Armaments.
- Herald only (not knows 432459): 81-82 Light of Dawn build (knows Breaking Dawn 387879 or Unending Light 1271221) spends on
  Light of Dawn; 86-88 Eternal Flame build (neither talent) Eternal Flame at 5 HP / below 60, Light of Dawn at 4 below 80;
  92-93 Divine Toll / Holy Shock; 106 party Divine Toll; 157 Light of Dawn build raid Holy Light (no Holy Power gate).
- Build (Herald talents): 110 Infusion of Light Flash of Light skipped by the Light of Dawn build in a raid; 128 Holy Light
  below 60 in a raid only for the Light of Dawn build.
- Beacon of Virtue talent (200025): 132 Beacon of Light row skipped; 136 new Beacon of Virtue row (3 below 80 inside 40 yd).
- Party only now (group_members < 10): the generic Eternal Flame rows, Flash of Light below 90, Holy Light below 75, the tank
  Flash of Light filler.

Reference reads (ref-casts.txt, ref-position.txt, ref-light-of-dawn-repeat.txt; scripts refcasts.py, refpos.py, reftal.py, ss.py)
- Talents (reftal.py, CombatantInfo): Qd8PDF6ZC7MtLWXG#22 (Nahivleln's reference) only: Breaking Dawn, Unending Light, Divine
  Favor, Resplendent Light, Divine Overload, Beacon of Faith. YrXcwT3CxzbGtPQg#1 actor 9 (Getelsith's) only: Beacon of Virtue,
  Glistening Radiance, Pillars of Light, Hammer of Wrath, Ringing of the Heavens.
- Qd8 casts: Light of Dawn at every 3 Holy Power (20), 1 Eternal Flame (cost 0), 6 Holy Light, no Flash of Light.
- YrX actor 9: Eternal Flame mostly at 5 Holy Power on any member, Light of Dawn right after Beacon of Virtue, 6 Flash of Light,
  long idle gaps, no Divine Toll press.
- Lightsmith (YrX actor 13): 21 melee swings and 9 Shield of the Righteous hits on Nek'zali (actor 26); cast positions a median
  10.5 yd from the boss's (combat reach 2.7) against 20.0 yd for the Herald (1 swing, no Shield of the Righteous).

Staging: slice bots.conf Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1, Bot.Rotation.Debug = 1. Copies made with
`stage-library suffix` (cx/p + a,b wave 1; c,d wave 2), one wave file each (wave1.stage, wave2.stage, 832 lines ok).
Wave 1 parked with `bots logout` (100 names) before the SQL restart. Encounters: 1 cx-a, 2 cx-b, 3 p-a, 4 p-b (wave 1,
first edit), 5 cx-c, 6 cx-d, 7 p-d, 8 p-c (wave 2, final). All 25 players, 0 deaths (kills.check, w*-ref-players.txt).
Measurement: gen.sh (telemetry encounter --ref --players --stage, rawheal.py, idle.py, hpsum.py) -> w1-/w2-summary.txt,
w*-rotation-lines.txt; summary.txt has both waves and the medians.

Result (final build, wave 2): spec-sum raw ratio per copy cx-c 0.77, cx-d 0.73, p-c 1.29, p-d 0.98; median 0.875.
Per bot: Nahivleln 0.77 / 0.73; Getelsith 1.33 / 1.08; Vlishougels 1.23 / 0.82.
Vlishougels (melee now): active 91 / 81 percent (round 2: 51-66), Judgment 7.0 / 6.2 per minute (ref 7.7; round 2 0.9-3.8).

Open gaps
- Nahivleln raw 0.73-0.77 once the Flash of Light / Eternal Flame spam is gone. The rest of the gap is healing our server does
  not produce: every reference Light of Dawn and Holy Shock heal repeats about 0.3 s later at 0.20-0.21 of the first hit's raw
  (ref-light-of-dawn-repeat.txt: 20/20 Light of Dawn casts, 49/49 Holy Shock groups) - Second Sunrise 431474 is not scripted
  (DB2: 15 percent chance, 30 percent effectiveness, which does not explain a repeat on every cast); Resplendent Light 392902 is
  not scripted (reference Holy Light 6 hits per cast, ours 1); Sun's Avatar 5.3 k/s and Sun Sear 2.5 k/s reference, none ours.
- Light of Dawn build still casts Light of Dawn 11-12 per minute (ref 6.3) and Judgment 7-9 (ref 3.4): the Holy Power comes
  from Judgment; the reference presses Judgment less.
- Eternal Flame build: Eternal Flame 6.6-7.9 per minute (ref 3.8), Divine Toll 1.8-2.2 (ref 0), Beacon of Virtue 0 (ref 0.8):
  the Beacon of Virtue row's 3-below-80 band rarely holds.
- Lightsmith: Shield of the Righteous 16-18 per minute (ref 5.0), offensive Holy Shock 40-43 casts per pull.
