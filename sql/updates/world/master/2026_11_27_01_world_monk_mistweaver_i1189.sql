-- Item 1189: Mistweaver Monk talents a Mistweaver learns at levels 71-90 from its Zygor build (src/server/scripts/Spells/spell_monk.cpp):
-- the Conduit of the Celestials hero tree and Spiritfont.
-- Celestial Conduit 443028 (1 s tick: heal 443039 on up to 5 injured allies within 20 yd, damage 443038; Path of the Falling Star 1273154;
--   Jade Sanctuary 443059 linger 448508; Unity Within 443589 override 443592 -> 443591, auto-cast at the channel's end), Heart of the Jade
--   Serpent 443294 / Yu'lon's Avatar 1262667 (443421; Flowing Wisdom 1262672 haste), Courage of the White Tiger 443087 / 460127 (Xuen's claw
--   457917 + an ally heal; 460127 on Invoke Yu'lon 322118 / Invoke Chi-Ji 325197), Strength of the Black Ox 443112 (consumed only by
--   Enveloping Mist; 443113 absorbs; Stampede of the Ancients 1262756), Inner Compass 443571, Chi-Ji's Swiftness 443569, Xuen's Guidance
--   442687 (in spell_monk_teachings_of_the_monastery), Spiritfont 1260511 / 1260680 (1260565, Soothing Mist 1260617, Chi Cocoon 1260681),
--   and a log-only script on Rising Sun Kick 185099 for Yu'lon's Knowledge 443625 / Spiritfont 1260677.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_monk_celestial_conduit', 'spell_monk_celestial_conduit_tick', 'spell_monk_unity_within',
    'spell_monk_heart_of_the_jade_serpent', 'spell_monk_heart_of_the_jade_serpent_buff', 'spell_monk_courage_of_the_white_tiger',
    'spell_monk_courage_of_the_white_tiger_claw', 'spell_monk_courage_of_the_white_tiger_invoke', 'spell_monk_strength_of_the_black_ox',
    'spell_monk_strength_of_the_black_ox_absorb', 'spell_monk_inner_compass', 'spell_monk_spiritfont_proc', 'spell_monk_spiritfont_buff',
    'spell_monk_spiritfont_soothing_mist', 'spell_monk_rising_sun_kick_modifiers');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(443028, 'spell_monk_celestial_conduit'),
(443039, 'spell_monk_celestial_conduit_tick'),
(443038, 'spell_monk_celestial_conduit_tick'),
(443591, 'spell_monk_unity_within'),
(443294, 'spell_monk_heart_of_the_jade_serpent'),
(1262667, 'spell_monk_heart_of_the_jade_serpent'),
(443421, 'spell_monk_heart_of_the_jade_serpent_buff'),
(443087, 'spell_monk_courage_of_the_white_tiger'),
(460127, 'spell_monk_courage_of_the_white_tiger'),
(457917, 'spell_monk_courage_of_the_white_tiger_claw'),
(322118, 'spell_monk_courage_of_the_white_tiger_invoke'),
(325197, 'spell_monk_courage_of_the_white_tiger_invoke'),
(443112, 'spell_monk_strength_of_the_black_ox'),
(443113, 'spell_monk_strength_of_the_black_ox_absorb'),
(443571, 'spell_monk_inner_compass'),
(1260511, 'spell_monk_spiritfont_proc'),
(1260680, 'spell_monk_spiritfont_proc'),
(1260565, 'spell_monk_spiritfont_buff'),
(1260617, 'spell_monk_spiritfont_soothing_mist'),
(185099, 'spell_monk_rising_sun_kick_modifiers');

-- Spiritfont 1260680 (proc trigger 1260565, DB2 ProcTypeMask2 0x4 = any successful cast): only Thunder Focus Tea 116680 (class mask
-- word 0 0x80000000, word 1 0x200000) activates it, at the cast phase.
-- Strength of the Black Ox 443112 (an add-percent-modifier aura, which gets no proc entry from its DB2 ProcTypeMask 0x4010 alone): its one
-- charge goes to the Enveloping Mist 124682 cast (class mask word 2 0x8000) that used its cast-time modifier.
DELETE FROM `spell_proc` WHERE `SpellId` IN (1260680, 443112);
INSERT INTO `spell_proc` (`SpellId`, `SchoolMask`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `SpellFamilyMask3`,
    `ProcFlags`, `ProcFlags2`, `SpellTypeMask`, `SpellPhaseMask`, `HitMask`, `AttributesMask`, `DisableEffectsMask`, `ProcsPerMinute`, `Chance`, `Cooldown`, `Charges`) VALUES
(1260680, 0, 53, 0x80000000, 0x200000, 0, 0, 0, 0x4, 7, 1, 0, 0, 0, 0, 0, 0, 0),
(443112, 0, 53, 0, 0, 0x8000, 0, 0x4000, 0, 7, 1, 0, 0x8, 0, 0, 0, 0, 1);
