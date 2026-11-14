# Item 645 - Glory of the Vanguard 1267203 (Protection apex)
Fix boot, three staged Protection bots (Gloryvan, Gloryvb, Gloryvc), loggers spells.paladin=2, spells.aura.effect.nospell=3.
- proc lines 54, all Judgment 275779; granted 8 (15%); non-Judgment ids 0; nospell WARN for 1267203/1268810/1269179: 0.
- bolts 50 (44 under Sentinel 389539 wings, no stack used; 6 consumed one stack of 1268810); primary bolt damage == floor(1.5 x shield damage) on 30 clean pairs,
  secondaries == floor(primary amount / 2); line candidates 17 IN, 157 OUT (perpendicular distance and limit in each line).
- Holy Power gain 3 per bolt: 1267211 eff1 base 1, TraitDefinitionEffectPoints curve 94971/98689 = rank 1 -> 1, rank 2 -> 3 (Set), not 2.
- Valor 1269179 (CumulativeAura 5 in DB2 would stack the amount to +300%): refreshed, not stacked; Shield of the Righteous 687 -> 1374 on the primary (28), Blaze of Glory casts 28, hits 0-4, primary excluded (0 primary hits).
- Triggered Divine Toll Judgments may proc (AttributesMask 0x2), as Sanctification.
- Bolt 1269175 gets SPELL_ATTR2_ALLOW_DEAD_TARGET (as 429826): the shield may kill the primary first; such bolts deal 0.
