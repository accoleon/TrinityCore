# Item 645 - Glory of the Vanguard 1267203 (Protection apex)
Fix boot, three staged Protection bots (Gloryvan, Gloryvb, Gloryvc), loggers spells.paladin=2, spells.aura.effect.nospell=3.
- proc lines 54, all Judgment 275779; granted 8 (15%); non-Judgment ids 0; nospell WARN for 1267203/1268810/1269179: 0.
- bolts 50 (44 under Sentinel 389539 wings, no stack used; 6 consumed one stack of 1268810); primary bolt damage == floor(1.5 x shield damage) on 30 clean pairs,
  secondaries == floor(primary amount / 2); line candidates 17 IN, 157 OUT (perpendicular distance and limit in each line).
- Holy Power gain 3 per bolt: 1267211 eff1 base 1, TraitDefinitionEffectPoints curve 94971/98689 = rank 1 -> 1, rank 2 -> 3 (Set), not 2.
- Valor 1269179 (CumulativeAura 5 in DB2 would stack the amount to +300%): refreshed, not stacked; Shield of the Righteous 687 -> 1374 on the primary (28), Blaze of Glory casts 28, hits 0-4, primary excluded (0 primary hits).
- Triggered Divine Toll Judgments may proc (AttributesMask 0x2), as Sanctification.
- Bolt 1269175 gets SPELL_ATTR2_ALLOW_DEAD_TARGET (as 429826): the shield may kill the primary first; such bolts deal 0.

## Re-run at e0cc424e61 (one bot, Gloryvan, 5 golems per cycle, 5 cycles)
- procs 55, other id 0, granted 11; nospell WARN for 1267203/1268810/1269179: 0.
- bolts scheduled 24 (6 wings false = stack consumed, 18 wings true). Bolts with a live primary hit line: 17; bolt damage == floor(1.5 x the
  core `GCDiag as-damage 31935` line) on 17 of 17 (wings true 12/12, wings false 5/5). The other 7 had no primary hit line (primary dead before +300 ms).
- Valor stacks 1 x16, 2 x3, 3 x3; Shield of the Righteous primary bonus 100% x13, 300% x2 (3 stacks); Blaze of Glory casts 15 (hits 0-4, primary true 0).
- Divine Toll: the earlier "0 casts" was a grep miss. `Divine Toll 375576 cast` 7, `Divine Toll 386731 cast` 21 (Divine Resonance shields), and
  `Avenger's Shield from Divine Resonance 386731, no bolt` 21 (0 stacks consumed by those). Rotation line 37 is overridden to Hammer of Light 427453 when it is ready (`cast_refused SPELL_FAILED_NO_POWER ... "cost":"9:3"` at Holy Power 2).
