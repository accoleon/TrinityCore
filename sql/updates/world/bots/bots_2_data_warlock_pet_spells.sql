-- The Felhunter (417) knows Spell Lock 19647. Its SkillLineAbility row teaches it at a character level, but the spell has no
-- SpellLevel in the client data, and the pet level-up list leaves out spells without one.
DELETE FROM `creature_template_spell` WHERE `CreatureID`=417;
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`, `VerifiedBuild`) VALUES
(417, 0, 19647, 0);
