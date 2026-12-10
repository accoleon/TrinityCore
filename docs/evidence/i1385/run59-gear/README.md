# Run 59: retail secondary stats, Fury attack speed, Windwalker and Elemental in the raid (slice i1385-r59)

`bots.conf`: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`, `Bot.Debug.SpellHits = 1`, `Bot.Debug.CombatMetrics = 1`,
`Bot.Raid.PartiesPerWing = 3`.

## 1. Roster gear against retail
- `scripts/wclstats.py` (PER=20): per spec, 20 Nek'zali (3470) raid finder players in the item level band 325-331 from
  rankings pages 1-2 (spread over the band), their combatantInfo ratings, the median, and the player whose ratings sit
  nearest it (max relative deviation). `wcl-stats.json`, `wcl-median.md`.
- `scripts/make_stages.py`: run 58's roster (names, races, specs) with each bot in that player's whole loadout (item ids,
  bonus ids, enchants, gems). `wing1.stage` (suffix sm), `wing1-{sj,sk,sl}.stage` (pulls), `stats-*.stage` (reads).
  Fury keeps two two-handers (268213 + 237846). `stage-library check`: only the acknowledged finder `role` finding.
- Stats read with `.bots stats` (`bots-stats-raw.txt` before/first read, `bots-stats-sj.txt` after); `scripts/statcmp.py
  --base` subtracts the rating auras the reading carried (Venomcursed procs). `stats-before-sa.txt` (run 58 gear: max
  deviation 21-210% per spec) -> `stats-after-sj.txt` (7-43%).
- Cause found: crafted items (bonus lists 8790-8793, ItemBonus type 25 `ITEM_BONUS_MODIFIED_CRAFTING_STAT`, NYI) kept their
  template stat slots `ITEM_MOD_MODIFIED_CRAFTING_STAT_1/2` (24/25), which `Player::_ApplyItemBonuses` ignores: every
  crafted item gave no secondary stat. Fix `Item.cpp`: the bonus row (OrderIndex 0 -> slot 1, 1 -> slot 2) names the
  real stat; the crafting stat modifiers fill an unresolved slot. Arms (3 crafted pieces): crit 1115 -> 1319, haste 450 -> 654.
- Left: the same loadout does not reproduce the chosen player's logged ratings (`stats-before-after.txt` vs
  `wcl-median.md`); the logged ratings carry the procs up at the pull (Venomcursed, Rite of the Hash'ey's four Rites, Rune of
  Burning Haste: `wcl-72-haste-buffs.txt`). Rite of the Hash'ey (weapon enchant 8689, most of the roster) applies its four
  Rite auras permanently at amount 0 on the server; retail procs one at a time (uptime 8-36% each) - not scripted here.

## 2. Fury attack speed (`wcl-72-swings.txt`, `wcl-72-haste-buffs.txt`, `fury-dummy.txt`, `pull-fury-ww-ele.txt`)
Retail Slayer Fury: 88-102 white swings/min, Rampage 24.5-28.1/min. Auras sampled on the bot with `.bots stats` (now lists
aura types 193/319/138): Frenzy stacks (4-12%), Enrage, Wild Strikes, Surge of Adrenaline all apply. Missing:
| gap | fix |
|---|---|
| Berserker Stance 386196 (retail 100%: +15% auto-attack damage, +3% speed) never cast | Fury rotation rule (`dsl/native/72_fury.dsl` -> `2026_12_10_01_characters_bot_rotation_fury_berserker_stance.sql`) |
| Violent Euphoria 1270717 (retail 20-23%: 15% haste 8 s after Bladestorm) had no script | `spell_warr_bladestorm_violent_euphoria` on Bladestorm's casting lock (EFFECT_2) removal; at EFFECT_0 the cast returned 215 CANT_DO_THAT_RIGHT_NOW |
| Skyfury 462854 (shaman raid buff): its 20% "strike again" on auto attacks had no proc | `spell_sha_skyfury` + `spell_proc` (ProcFlags 0x4, Chance 20, Cooldown 100) |
Raid result: 69-76 swings/min (run 58: 58-62), main hand 41-45 vs off 28-31 (Skyfury's extra swings), Rampage 18-21/min.

## 3. Windwalker in the raid (`pull-fury-ww-ele.txt`)
Active 78-88%, 44.7-48.4 casts/min (run 58: 72-84%, 37-45). Cast gaps over 2 s (pull 4): 78 s of 210; about 37 s walking to
the encounter's add assignments (Restless Amani, Echo of Jawae 45-55 yd away, `SPELL_FAILED_OUT_OF_RANGE` refusals), about
17 s in melee with nothing affordable (energy/Chi). Not fixed: the rotation has no gap closer (Roll, Flying Serpent Kick).

## 4. Elemental Blast (`pull-elemental-blast.txt`)
2.45-2.59 hits per landed cast (117014 1.32-1.59, Overload 120588 1.00-1.14 per cast; 0.86 Overloads per 117014 hit against
retail 1.23-1.55 in `run58-gaps/wcl-262-overloads-per-hit.txt`). Not closed; the bot's gear mastery is 855 against the 983 median.

## Pulls (organic, three fresh rosters in parallel, final code e4545fa41b)
| encounter | roster | kill | deaths | Fury vs_ref | Elemental vs_ref | Windwalker vs_ref |
|---|---|---|---|---|---|---|
| 7 | sj | 209.6 s | 0 | 1.87 | 0.74 | 0.69 |
| 8 | sl | 205.9 s | 0 | 2.02 | 0.87 | 0.77 |
| 9 | sk | 208.3 s | 0 | 1.75 | 0.87 | 0.76 |
Median 208.3 s (target 235 s; run 58 256.4 s), no deaths, no wipes. Reports: `pull-encounter-{7,8,9}.txt|json`.
Encounters 4-6 (rosters sc/sd/se re-pulled after a restart, Violent Euphoria not yet firing): 210.1 / 217.3 / 221.1 s.
