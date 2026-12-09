-- Arcane Salvo, Prismatic Bolt and Arcane Orb (spell_mage.cpp), Malefic Grasp (spell_warlock.cpp), Deep Breath (spell_evoker.cpp).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_mage_arcane_salvo_grant','spell_mage_prismatic_bolt','spell_mage_prismatic_bolt_override','spell_warl_summon_darkglare_malefic_grasp');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(30451,'spell_mage_arcane_salvo_grant'),
(153626,'spell_mage_arcane_salvo_grant'),
(1295924,'spell_mage_arcane_salvo_grant'),
(1295924,'spell_mage_prismatic_bolt'),
(1295942,'spell_mage_prismatic_bolt_override'),
(205180,'spell_warl_summon_darkglare_malefic_grasp');

UPDATE `areatrigger_create_properties` SET `ScriptName`='at_mage_arcane_orb' WHERE `Id`=1612 AND `IsCustom`=0;

-- Deep Breath (spell_evoker.cpp): the glide and its breath, Maneuverability's burn.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_evo_deep_breath','spell_evo_deep_breath_damage');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(357210,'spell_evo_deep_breath'),
(353759,'spell_evo_deep_breath_damage');

