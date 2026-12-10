-- Affliction: Agony's Soul Shards 980, Corruption's Nightfall 146739, Haunt's Nightfall with Sataiel's Volition 48181,
-- Unstable Affliction's Succulent Soul 1259790, Soul Anathema on Demonic Soul 449801 and Wicked Reaping 449826,
-- Demoniac's Fervor on Demonic Soul 449801, Wicked Reaping from Drain Soul 198590 and Malefic Grasp 1261153 with Nightfall,
-- the Desperate Soul summon 254505. Beast Mastery: Bestial Wrath 19574 (the pet's strike and Bloodshed).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warl_agony_soul_shard','spell_warl_corruption_nightfall',
    'spell_warl_haunt_sataiels_volition','spell_warl_unstable_affliction_succulent_soul','spell_warl_soul_anathema','spell_warl_demoniacs_fervor',
    'spell_warl_wicked_reaping_channel','spell_hun_bestial_wrath');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(980,'spell_warl_agony_soul_shard'),
(146739,'spell_warl_corruption_nightfall'),
(48181,'spell_warl_haunt_sataiels_volition'),
(1259790,'spell_warl_unstable_affliction_succulent_soul'),
(449801,'spell_warl_soul_anathema'),
(449826,'spell_warl_soul_anathema'),
(449801,'spell_warl_demoniacs_fervor'),
(198590,'spell_warl_wicked_reaping_channel'),
(1261153,'spell_warl_wicked_reaping_channel'),
(19574,'spell_hun_bestial_wrath');

UPDATE `creature_template` SET `ScriptName`='npc_warl_desperate_soul' WHERE `entry`=254505;

-- Nightfall 264571: its one charge drops when Shadow Bolt, Drain Soul or Malefic Grasp uses its modifiers, not on any cast.
DELETE FROM `spell_proc` WHERE `SpellId`=264571;
INSERT INTO `spell_proc` (`SpellId`,`SchoolMask`,`SpellFamilyName`,`SpellFamilyMask0`,`SpellFamilyMask1`,`SpellFamilyMask2`,`SpellFamilyMask3`,`ProcFlags`,`ProcFlags2`,`SpellTypeMask`,`SpellPhaseMask`,`HitMask`,`AttributesMask`,`DisableEffectsMask`,`ProcsPerMinute`,`Chance`,`Cooldown`,`Charges`) VALUES
(264571,0,5,0x00800001,0,0,0,0,0x4,0,0x1,0,0x8,0,0,0,0,0);
