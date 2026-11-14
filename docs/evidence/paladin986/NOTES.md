# Item 986 - Faith's Armor 406101
- Script spell_pal_faiths_armor (spell_paladin.cpp): Protection accepts only proc spell 53600, other specs only 85673; the paladin casts 379017 on itself.
- Final boot check (faiths_armor.check): 4 PASS. Warning "Spell 406101 [EffectIndex" count 0; 6 script lines on 53600, buff present each time; no DBErrors line.
- Armor: 1880 -> 1973 (x1.049), not x1.20. 379017 BasePoints 20, base amount 20, aura amount 5: the Protection Paladin passives 1305063 (SPELL_AURA_ADD_FLAT_MODIFIER misc 3 = PointsIndex0, -10) and 462095 (pct -50) reduce effect 0 through WorldObject::ApplyEffectModifiers (20-10=10, x0.5=5). The core applies the spec data as written; the 20% in the tooltip is the unmodified base.
- Only one paladin bot knows 406101 (Andra, Protection); no non-Protection run (85673 gives no line from her, as designed).
