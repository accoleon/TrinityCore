-- Arms: Overwhelming Blades 444772 (Bladestorm strikes and Reap the Storm apply Overwhelmed 445836), Master of Warfare 1269307
-- (Heroic Strike grants Heroic Might 1292058). Retribution, Herald of the Sun: Endless Gleam 1263787 (Divine Storm and the
-- Verdicts extend Dawnlight), Walk Into Light 1263782 (Hammer of Wrath during the wings casts Blade of Justice; the wings grant
-- Holy Power and Blessing of An'she), Blessing of An'she 445200 (periodic proc of 445206).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warr_overwhelming_blades','spell_warr_heroic_might','spell_pal_endless_gleam',
    'spell_pal_walk_into_light_hammer','spell_pal_walk_into_light_wings','spell_pal_blessing_of_anshe');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(50622,'spell_warr_overwhelming_blades'),
(446005,'spell_warr_overwhelming_blades'),
(1269383,'spell_warr_heroic_might'),
(53385,'spell_pal_endless_gleam'),
(383328,'spell_pal_endless_gleam'),
(85256,'spell_pal_endless_gleam'),
(24275,'spell_pal_walk_into_light_hammer'),
(31884,'spell_pal_walk_into_light_wings'),
(231895,'spell_pal_walk_into_light_wings'),
(445200,'spell_pal_blessing_of_anshe');

-- Executioner's Precision 386634: Execute 163201 (SpellClassMask word 2 0x4000) as well as Massacre's Execute 281000 (0x40000).
-- Blessing of An'she 445200: its client data procs on dealt periodic damage and healing at 2 procs per minute; the aura has no
-- proc-capable effect, so the row makes it proc.
DELETE FROM `spell_proc` WHERE `SpellId` IN (386634,445200);
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(386634,0,4,0x0,0x0,0x44000,0x0,0x0,0x0,0x0,0x2,0x0,0x0,0,0,0,0,0),
(445200,0,0,0x0,0x0,0x0,0x0,0x240000,0x0,0x3,0x2,0x0,0x0,0,0,0,0,0);
