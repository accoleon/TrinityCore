-- Retribution strikes on several enemies. Judgment 20271 and Hammer of Wrath 24275: Blessed Champion's area; Hammer of Wrath applies Greater
-- Judgment and deals Vengeful Wrath's damage. Blade of Justice 184575 casts Consecrated Blade's Consecration. Wake of Ashes 255937, 405345
-- and 405350 deals less to secondary targets under Seething Flames. Divine Protection 403876 casts Shield of Vengeance.

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((20271, 'spell_pal_blessed_champion_area'), (24275, 'spell_pal_blessed_champion_area'), (24275, 'spell_pal_greater_judgment_ret'), (24275, 'spell_pal_vengeful_wrath'), (184575, 'spell_pal_consecrated_blade'), (255937, 'spell_pal_seething_flames'), (403876, 'spell_pal_divine_protection_shield_of_vengeance'), (405345, 'spell_pal_seething_flames'), (405350, 'spell_pal_seething_flames'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(20271, 'spell_pal_blessed_champion_area'),
(24275, 'spell_pal_blessed_champion_area'),
(24275, 'spell_pal_greater_judgment_ret'),
(24275, 'spell_pal_vengeful_wrath'),
(184575, 'spell_pal_consecrated_blade'),
(255937, 'spell_pal_seething_flames'),
(403876, 'spell_pal_divine_protection_shield_of_vengeance'),
(405345, 'spell_pal_seething_flames'),
(405350, 'spell_pal_seething_flames');
