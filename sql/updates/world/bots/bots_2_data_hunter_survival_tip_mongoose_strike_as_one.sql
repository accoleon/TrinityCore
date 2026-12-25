-- Survival: Kill Command grants Tip of the Spear 260286 (one stack, plus Primal Surge's effect 0); Raptor Strike adds a
-- Mongoose Fury 259388 stack and Mongoose Rounds adds one per Boomstick blast; spending a Tip stack makes the pet Strike
-- as One 1251779 (the talent's 700 ms proc recovery). Raptor Swipe 1262293, the upgraded Raptor Strike, runs Raptor Strike's script.
-- Tip of the Spear: one stack per hunter spell its damage modifier changed (PROC_ATTR_TRIGGERED_CAN_PROC | REQ_SPELLMOD |
-- USE_STACKS_FOR_CHARGES), on the hit, the DB2 proc flags; the old row matched only Raptor Strike's and Mongoose Bite's flags.

UPDATE `spell_proc` SET `SpellFamilyMask2`=0, `SpellFamilyMask3`=0, `AttributesMask`=26 WHERE `SpellId`=260286;

DELETE FROM `spell_script_names` WHERE `spell_id`=260286;
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((186270, 'spell_hun_raptor_strike_mongoose_fury'), (1262293, 'spell_hun_raptor_strike_mongoose_fury'), (259489, 'spell_hun_kill_command_tip_of_the_spear'), (1261193, 'spell_hun_boomstick_mongoose_rounds'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(186270, 'spell_hun_raptor_strike_mongoose_fury'),
(1262293, 'spell_hun_raptor_strike_mongoose_fury'),
(259489, 'spell_hun_kill_command_tip_of_the_spear'),
(260286, 'spell_hun_tip_of_the_spear'),
(1261193, 'spell_hun_boomstick_mongoose_rounds');
