-- Making a Mountain Out of a Gnoll Hill: the Purified Slime beside the Brackenhide camp is ridden by spell click
-- (Summon and Maintain Riding Slime: the linked summon of the ridden slime, which seats its summoner). The click is the
-- quest's talk-to objective. The ridden slime's bar is Lunge: its landing destroys the Decay Totems and strikes the
-- gnolls around them. The ride ends once the quest is complete at the hilltop, or when its rider leaves it.
-- The slime to click
-- The ridden slime: a ground vehicle its rider steers, Lunge on its bar. Summon Riding Slime's effect value is the ride
-- spell that seats its summoner.
-- The quest ends the ride once it is complete
-- The ridden slime is not killed under its rider by the camp's gnolls

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=18 AND `SourceGroup`=189840 AND `SourceEntry`=368330;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(18, 189840, 368330, 0, 0, 47, 0, 65594, 8, 0, '', 'Purified Slime - Summon and Maintain Riding Slime - only while Making a Mountain Out of a Gnoll Hill is incomplete');

UPDATE `creature_template` SET `ScriptName`='npc_azure_span_riding_slime' WHERE `entry`=185762;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=185762;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `CreatureDifficultyID`, `StaticFlags1`, `VerifiedBuild`) VALUES
(185762, 0, 2153, 9, 5, 5, 210021, 8, 47213),
(185762, 1, 2153, 9, 5, 5, 210021, 8, 46924);

DELETE FROM `creature_template_spell` WHERE `CreatureID`=185762;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`) VALUES
(185762, 0, 373617);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=189840;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(189840, 368330, 3);

UPDATE `quest_template_addon` SET `ScriptName`='quest_azure_span_making_a_mountain' WHERE `ID`=65594;

DELETE FROM `spell_script_names` WHERE `spell_id`=373617;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(373617, 'spell_azure_span_slime_lunge');

DELETE FROM `summon_properties_addon` WHERE `SummonPropertiesId`=5307;
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`, `EffectValueType`) VALUES
(5307, 4);
