-- Hunter: Kill Command (Beast Mastery 34026, Survival 259489) and Wild Thrash 1264359 make the pet cast its spell;
-- Moonlight Chakram 1264949 deals 1266081.
-- Monk: Fists of Fury 113656 deals 117418 over the channel.
-- Moonlight Chakram 1264902 (talent): its DB2 proc options have no class mask, so every cast applied the 1264946
-- override. Only Trueshot 288613 (SpellFamilyFlags[1] 0x200000) and Takedown 1250646 (SpellFamilyFlags[2] 0x100000) do.
-- Evoker Preservation 12.1 Class Set 4pc 1296642: likewise every cast granted Essence Burst 369299; only Verdant
-- Embrace 360995 (SpellFamilyFlags[0] 0x1000000) does.

DELETE FROM `spell_proc` WHERE `SpellId` IN (1264902, 1296642);
INSERT INTO `spell_proc` (`SpellId`, `SpellFamilyName`, `SpellFamilyMask0`, `SpellFamilyMask1`, `SpellFamilyMask2`, `ProcFlags2`, `SpellPhaseMask`, `Chance`, `Cooldown`) VALUES
(1264902, 9, 0, 2097152, 1048576, 4, 1, 100, 1000),
(1296642, 224, 16777216, 0, 0, 4, 1, 100, 0);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (34026, 117418, 1264359, 1264949);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((113656, 'spell_monk_fists_of_fury'), (259489, 'spell_hun_kill_command_survival'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(34026, 'spell_hun_kill_command'),
(113656, 'spell_monk_fists_of_fury'),
(117418, 'spell_monk_fists_of_fury_damage'),
(259489, 'spell_hun_kill_command_survival'),
(1264359, 'spell_hun_wild_thrash'),
(1264949, 'spell_hun_moonlight_chakram');
