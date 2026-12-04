-- Training Wings 70061: the Ruby Whelplings 193979 in the training grounds (Waking Shores) are chosen by a click.
-- The click casts Summon Ruby Whelp 382680 on the clicker: its effects credit 193979 ("Ruby Whelpling chosen",
-- objective 429779) and 193978, and its linked-summon aura triggers 382681, which summons the whelp 186771.
-- The click is offered while 70061 is in the log and objective 429779 has no credit.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 16777216 WHERE `entry` = 193979;

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 193979;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(193979, 382680, 3, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 193979;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 193979, 382680, 0, 0, 47, 0, 70061, 8, 0, 0, 0, 0, '', 'Ruby Whelpling spellclick: quest 70061 Training Wings incomplete'),
(18, 193979, 382680, 0, 0, 48, 0, 429779, 0, 0, 0, 0, 0, '', 'Ruby Whelpling spellclick: Ruby Whelpling chosen 193979 not credited');
