# Damage specs below their Warcraft Logs raid finder median: Survival and Beast Mastery scripts (slice i1716)

`bots.conf`: `Bot.Debug.SpellHits = 1`, `Bot.Debug.CombatMetrics = 1` (read at boot only: `BotMgr` -> `BotCombatMetrics::Load`),
then `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`, `Bot.Raid.PartiesPerWing = 3` for the pulls.

## Staging
- `dummy-ub.stage` (`scripts/dummy_stage.py`): one bot per spec from `i1385/run59-gear/wing1-sj.stage` (its gear block, the
  spec's default build), suffix ub, all on the Raider's Training Dummy spawn 850249. A created bot plays intro movie 21; the
  `.bots target` line ran during it (`SPELL_FAILED_STUNNED`), the bots then sat in combat with no target: `dummy-ub-target.stage`
  re-targets them, and later windows restage `dummy-ub.stage` onto the existing bots (no movie).
- Raid: `wing1-u{c,d,e}.stage` (wing1-sj under fresh suffixes); Kevynue shared game account 109 with Fanleyue (item 1715) and
  could not log in: `wing1-uf.stage` stages the same bot as Kevynuf.

## Measuring
- `scripts/dummy.py`: 180 s from each bot's first dummy hit, damage by caster and spell (own hits, periodic ticks, pets and
  guardians), white swings, casts, refusals. Pet melee was not in the event log: `Combat.damage.pet_white` (new, `BotAI::NoteWhiteHitDone`)
  logs a bot's pet or guardian swing on the owner (docs/bot-events.md needs the row).
- `scripts/wclraid.py` -> `wcl/3470-raid-reference.txt`: the encounter report's reference method (every player of the spec in
  40 Nek'zali raid finder kills) with casts per minute. `scripts/wclspec.py` -> `wcl/3470-<spec>.txt`: the 10 ranked players
  nearest the ranked median, per ability share, dps and casts. `scripts/wclhits.py`: hit sizes. `scripts/wclprimary.py`:
  logged primary stats (the Survival roster player's fight: retail agility 2664, the bot 2499 - attack power is not the gap).

## Causes found and fixed
| spec | cause | fix |
|---|---|---|
| Survival | Raptor Strike hit for 19 k normal against retail 55 k (white swings 0.76 of retail): Mongoose Fury 259388 (+10% Raptor Strike per stack, 20 stacks, 8 s) was never applied - SimulationCraft triggers it on every Raptor Strike, untalented, and Mongoose Rounds adds a stack per Boomstick blast | `spell_hun_raptor_strike_mongoose_fury` (186270), `spell_hun_boomstick_mongoose_rounds` (1261193) |
| Survival | Tip of the Spear 260286 never applied (no Kill Command grant); its `spell_proc` row matched only Raptor Strike's and Mongoose Bite's old flags | `spell_hun_kill_command_tip_of_the_spear` (259489: 1 stack + Primal Surge effect 0); `spell_proc` 260286 any hunter spell its modifier changed, one stack each (0x1A) |
| Survival | Strike As One 1251779 never fired (retail 13.3% of Survival damage) | `spell_hun_tip_of_the_spear` (260286 proc): the pet strikes the target of the ability that spent the stack, once per the talent's 700 ms proc recovery |
| Beast Mastery | focus-starved (Kill Command and Cobra Shot refused `SPELL_FAILED_NO_POWER` 19/32 times per 180 s); Barbed Shot 4.0 casts/min against retail 10.3: Barbed Scales 469880 (Cobra Shot -2 s Barbed Shot recharge) and Scent of Blood 193532 (Bestial Wrath restores a Barbed Shot charge) had no script | `spell_hun_barbed_scales`, `spell_hun_bestial_wrath_scent_of_blood` |

Dummy (`dummy-summary.txt`; windows `dummy-before.txt`, `dummy-after-survival.txt`, `dummy-after.txt`):
- Survival 35.3 k -> 47.9 k (the first window ran 0.86 of the later ones for every unchanged spec: 41.0 k -> 47.9 k, 1.17).
  Raptor Strike 24 k -> 43 k per hit, Strike As One 13.3% (retail 13.3%), Raptor Strike 19.7 casts/min (retail 19.3).
- Beast Mastery 58.2 k -> 72.0 k (1.24): Barbed Shot 12 -> 22 casts per 180 s (7.3/min, retail 10.3).

## Found, not fixed
- Unholy (dummy 27 k; Nek'zali raid sample median 91 k): Putrefy 1247378 is a DUMMY effect with no script (retail 7.3%);
  Lord of the Dead 1292072 (retail 12.9%) never summoned; Dark Transformation's Blightfall 1271967 refused by `strike_hazard` on
  the dummy every time (the other Raider's Training Dummies 25 yd away). SimulationCraft's Midnight Unholy (lesser ghouls that
  putrefy) is a larger port.
- Survival: Sanctified Armaments 1253831 (Raptor Strike / Wildfire Bomb residual DoT 1253836, retail ticks 135-186 per kill),
  Lunar Storm 1253733 and Takedown's damage 1253859 never land on the dummy.
- Beast Mastery: Barbed Shot still 7.3/min against 10.3; Kill Command 10/min against 17.5.
- Marksmanship, Arms, Balance, Windwalker: not investigated in this run (time).
- Fury: the Nek'zali raid sample median is 66.7 k at item level 314 (n 29); the encounter report's 10-21 player samples
  give 68.8-93.0 k: the swing of its vs_ref follows the small reference sample.

## Pulls (organic raid finder runs, three fresh rosters in parallel, binary 9fd9c546e0)
Nek'zali: encounters 1-3, kills 203.5 / 205 / 204 s (`pull-3470-e1.txt|json`). The Twin Fangs (`pull-3421-e{4,5,6}.txt|json`,
`scripts/raidshare.py` -> `raid-share.txt`):

| encounter | roster | kill | deaths | raid / summed medians | Survival | Unholy | Beast Mastery | Marksmanship | Arms | Balance | Windwalker | Fury | Retribution |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 4 | uc | 304.7 s | 0 | 0.58 | 0.38 | 0.22 | 0.40 | 0.41 | 0.37 | 0.71 / 0.68 | 0.28 | 2.38 | 0.59 / 0.56 |
| 5 | ud | 316.3 s | 3 | 0.55 | 0.38 | 0.33 | 0.46 | 0.43 | 0.43 | 0.74 / 0.69 | 0.23 | 1.18 | 0.64 / 0.51 |
| 6 | ue (+ Kevynuf) | 297.7 s | 0 | 0.59 | 0.42 | 0.33 | 0.41 | 0.39 | 0.38 | 0.77 / 0.75 | 0.52 | 1.95 | 0.66 / 0.61 |

Median 304.7 s against the 259 s target; item 1712's pulls 15-17 on the same roster were 330.4 / 306.5 / 295.8 s at 0.52-0.58
(Survival 0.18-0.27, Beast Mastery 0.33-0.34). Encounter 5's three deaths are Hrwarrud, Gunnarud and Wghuntud.

Acceptance: the dummy band (0.8-1.25 of the scaled median) is not reached by Survival (0.28-0.29), Unholy, Beast Mastery,
Arms, Balance or Windwalker; the kill time stays above 259 s: fail.
