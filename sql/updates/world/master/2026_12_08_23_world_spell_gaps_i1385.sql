-- Hunter: Kill Command (Beast Mastery 34026, Survival 259489) and Wild Thrash 1264359 make the pet cast its spell;
-- Moonlight Chakram 1264949 deals 1266081.
-- Monk: Fists of Fury 113656 deals 117418 over the channel.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_hun_kill_command','spell_hun_kill_command_survival',
    'spell_hun_wild_thrash','spell_hun_moonlight_chakram','spell_monk_fists_of_fury','spell_monk_fists_of_fury_damage');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(34026,'spell_hun_kill_command'),
(259489,'spell_hun_kill_command_survival'),
(1264359,'spell_hun_wild_thrash'),
(1264949,'spell_hun_moonlight_chakram'),
(113656,'spell_monk_fists_of_fury'),
(117418,'spell_monk_fists_of_fury_damage');

-- Moonlight Chakram 1264902 (talent): its DB2 proc options have no class mask, so every cast applied the 1264946
-- override. Only Trueshot 288613 (SpellFamilyFlags[1] 0x200000) and Takedown 1250646 (SpellFamilyFlags[2] 0x100000) do.
-- Evoker Preservation 12.1 Class Set 4pc 1296642: likewise every cast granted Essence Burst 369299; only Verdant
-- Embrace 360995 (SpellFamilyFlags[0] 0x1000000) does.
DELETE FROM `spell_proc` WHERE `SpellId` IN (1264902,1296642);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(1264902,0,9,0x0,0x200000,0x100000,0x0,0x0,0x4,0x0,0x1,0x0,0x0,0x0,0,100,1000,0),
(1296642,0,224,0x1000000,0x0,0x0,0x0,0x0,0x4,0x0,0x1,0x0,0x0,0x0,0,100,0,0);
