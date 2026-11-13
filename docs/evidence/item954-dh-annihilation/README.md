# item 954 - Havoc Annihilation 201427 deals no strike damage

Slice `slice-i954`. Bot Elrond (guid 45, Demon Hunter, Havoc 577), `.bots goal none`, `.character level`,
`.bots spec havoc`, `.bots teleport` onto the Webwood Spider (1986) spawns in Shadowglen (map 1) one after
the other (`fights.sh`); the spider's aggro starts each fight. `Bot.Debug.SpellHits = 1`,
`Bot.Rotation.Debug = 1`. Oracle: `count.py` - per accepted rotation cast, a `spellhit:` of the strike
spell on the cast's target, amount > 0, within 1 s (same or next log second).

Demon's Bite is measured at level 24: at 25+ the Havoc talent build has Demon Blades 203555, which is
162243's `ExcludeCasterAuraSpell` (SpellAuraRestrictions 10575), so every 344859 attempt is refused with
SPELL_FAILED_CASTER_AURASTATE at 35 (the rotation line `577_havoc.dsl:54` has no `not knows(203555)` gate).

## Baseline (bots tip ed3f229e44)

| level | cast | casts | strike spellhit <= 1 s | miss records | verifier verified / unverified |
|---|---|---|---|---|---|
| 35 | Annihilation 162794 -> 201427 (227518 / 201428) | 19 | 0 / 0 | 0 | 6 / 13 |
| 35 | Chaos Strike 162794 (222031) | 21 | 21 | 0 | 20 / 1 |
| 24 | Annihilation | 6 | 0 / 0 | 0 | 2 / 4 |
| 24 | Demon's Bite 344859 -> 162243 | 32 | 32 | 0 | 32 / 0 |

The 8 "verified" Annihilations moved health through melee swings inside the 300 ms read; no `spellhit`
of 227518 or 201428 exists anywhere in the baseline log.

## After the fix (fc1cb431bd)

| level | cast | casts | 227518 / 162243 spellhit <= 1 s | 201428 spellhit | miss records | verifier verified / unverified |
|---|---|---|---|---|---|---|
| 35 (boot 1) | Annihilation | 18 | 18 | 17 | 0 | 18 / 0 |
| 35 (boot 2) | Annihilation | 15 | 15 | 15 | 0 | 15 / 0 |
| 24 (boot 2) | Annihilation | 8 | 8 | 7 | 0 | 8 / 0 |
| 24 (boot 2) | Demon's Bite | 22 | 22 | - | 0 | 22 / 0 |

The two Annihilations without a 201428 line are the main-hand strike killing the spider (hp 123 -> 0)
before the 300 ms off-hand. No dodge/parry/miss record on 227518, 201428 or 162243 in any window (only
SPELL_MISS_BLOCK partial blocks on Chaos Strike's 222031/199547, which still dealt damage), so the
verifier's `TakeObservedMiss` was left alone.

Files: `baseline-level35.out`, `baseline-level24.out`, `after-level35.out`, `after-level35-boot2.out`,
`after-level24.out` (count.py tables with per-cast detail), `acceptance.check` / `acceptance.out`
(`observe check --since-boot`, boot 2), `fights.sh`, `count.py`, `RAW-WINDOWS.md`.
