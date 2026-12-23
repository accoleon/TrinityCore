-- Dancing Rune Weapon: swings at its owner's target
UPDATE `creature_template` SET `ScriptName`='npc_dk_dancing_rune_weapon', `AIName`='' WHERE `entry`=27893;

-- the Blood Beast comes with the cast Dancing Rune Weapon 49028, not with every parry buff 81256
DELETE FROM `spell_script_names` WHERE `spell_id`=81256 AND `ScriptName`='spell_dk_dancing_rune_weapon_blood_beast';
