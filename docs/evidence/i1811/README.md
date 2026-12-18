# Item 1811: Spectral Illusion 1250378 procs only from Fade

Slice i1811, binary 26cb3d14a5 (the bots tip), fix = SQL only
(`sql/updates/world/master/2026_12_17_02_world_spectral_illusion_fade.sql`): one `spell_proc` row,
SpellFamilyName 6, SpellFamilyMask0 0x4000 (Fade 586 and 219668 are the only Priest spells carrying that bit),
SpellPhaseMask hit, Chance 100, ProcFlags 0 (DB2's 0x4000 DEAL_HELPFUL_SPELL).

## Staging
- `dummy.stage`: Illusa (raid finder p50 Shadow Priest; loadout re-encoded with Spectral Illusion node 109014 /
  entry 134848 in place of Phantom Reach node 82673) at Raider's Training Dummy spawn 850249; Sapmage (raid finder p50
  Fire Mage, Sapling of the Dawnroot 250259 in trinket2) at spawn 850242. `.bots aura Illusa 1250378` -> present.
- `fade.stage`: Illusa at Dungeoneer's Training Dummy spawn 10001437 (Dornogal), which melees back, so the rotation
  casts Fade.
- Counting: `Logger.spells.aura.effect=1,Server` (`AuraEffect::HandleProcTriggerSpellAuraProc: Triggering spell N from
  aura M proc`), `Bot.Debug.SpellHits = 1` (a training dummy zeroes damage in `DamageTaken`, so `damage.done` is empty;
  `spellhit` carries the pre-zero amount), `Bot.Rotation.Debug = 1`.

## Results (`dummy-before-after.txt`, same stage, same binary, 182 s each)
| | 250373 summons | Illusa damage | Illusa DPS | Illusa active | rotation events |
|---|---|---|---|---|---|
| before (no row) | 2 in window (4 within 4 s of one engage) | 107,200 | 588 | 11 s, then out of combat | 3 |
| after (row) | 0 | 15,289,006 | 83,743 | 181.5 s | 298 |

Before the row the priest stops casting within a second of every engage (no `rotation idle`/`cast` event after the
first cast); the dummy drops combat after 5 s without direct damage and the bot's fight ends `evade`. Fade's own
illusion does not do this (`fade.stage`: Mind Flay 0.2 s after Fade, fight continued until the dummy died). The
cause of the stall under a burst of illusions is not identified (follow-up).

Fade window: 2 Fade casts (`rotation cast_verified` 586 at 1797572451492 and 1797572472826) and 2
`Triggering spell 1250385 from aura 1250378` lines this boot (acceptance.check row 3).

## Retail (Warcraft Logs, raid finder, `wcl-ref casts/events`)
- 3421 kill T39wyHdYvPLpJMRG#49: Priest-Holy#822 3 Fade casts, 3 Spectral Illusion 1250385 casts and summons at the
  same timestamps (137.4, 185.4, 261.1 s), the buff 4 s. Every event of the fight touching the 250373 actor
  (`wcl_actor_events.py`, `wcl-illusion-T39wyHdYvPLpJMRG-49.txt`): only the 3 summons - it casts nothing, takes no
  damage, nothing attacks it. No behaviour to add.
- Shadow priests in the sampled kills (4XywCMHbAdz9fcKr#23: 7 Fades; 3429: 1) do not take the talent; 3420/3470 kills
  show no Spectral Illusion.

## Sapling of the Dawnroot 1250604 (Sapmage, haste 14.02%)
- 1263077 procs: 7 in each 182 s window = 2.30/min; DB2 PPM 2.0 with SpellProcsPerMinuteMod type 1 (haste, param 4
  regen haste, coeff 1) -> 2.0 x 1.14 = 2.28/min. Matches.
- Lightspawn Lasher 254697: 98 melee swings over both windows (block 6, crit 27, normal 65; mean 8.6k-17k). It never
  uses Lightbloom Lashing 1263101 (needs aura 1263087, SPELL_AURA_OVERRIDE_AUTOATTACK_WITH_MELEE_SPELL, which nothing
  applies; 0 `spellhit` rows of 1263101) and has no wither burst on expiry (no such spell in the client data, no
  script). Retail: no 1263077 cast in the sampled raid finder kills (ilvl 108 leveling trinket). Left as follow-up.
