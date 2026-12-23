-- Arcane Salvo, Prismatic Bolt and Arcane Orb (spell_mage.cpp), Malefic Grasp (spell_warlock.cpp), Deep Breath (spell_evoker.cpp).
-- Deep Breath (spell_evoker.cpp): the glide and its breath, Maneuverability's burn.

DELETE FROM `areatrigger_create_properties` WHERE `Id`=1612;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `TimeToTargetScale`, `Speed`, `ShapeData0`, `ShapeData1`, `ScriptName`, `VerifiedBuild`) VALUES
(1612, 0, 6095, 0, 24, 2500, 20, 5, 5, 'at_mage_arcane_orb', 40120);

DELETE FROM `spell_script_names` WHERE `spell_id` IN (153626, 353759, 357210, 1295924, 1295942);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((30451, 'spell_mage_arcane_salvo_grant'), (205180, 'spell_warl_summon_darkglare_malefic_grasp'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(30451, 'spell_mage_arcane_salvo_grant'),
(153626, 'spell_mage_arcane_salvo_grant'),
(205180, 'spell_warl_summon_darkglare_malefic_grasp'),
(353759, 'spell_evo_deep_breath_damage'),
(357210, 'spell_evo_deep_breath'),
(1295924, 'spell_mage_arcane_salvo_grant'),
(1295924, 'spell_mage_prismatic_bolt'),
(1295942, 'spell_mage_prismatic_bolt_override');
