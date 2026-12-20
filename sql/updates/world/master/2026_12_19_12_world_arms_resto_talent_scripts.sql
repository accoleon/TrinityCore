-- Arms Warrior and Restoration Shaman talents of the Den of Nalorakk reference players:
-- Opportunist 444774 buff 456120 spent by Overpower, Executioner 445584 critical effects only with Show No Mercy 444771,
-- Battlefield Commander 424742 on Battle Shout 6673, Culling Cyclone 444778 on Bladestorm strikes 50622,
-- Earthen Harmony 382020 on the Earth Shield heals 379 / 204290.
DELETE FROM `spell_script_names` WHERE (`spell_id`=456120 AND `ScriptName`='spell_warr_opportunist_buff')
    OR (`spell_id`=445584 AND `ScriptName`='spell_warr_executioner_show_no_mercy')
    OR (`spell_id`=6673 AND `ScriptName`='spell_warr_battle_shout_battlefield_commander')
    OR (`spell_id`=50622 AND `ScriptName`='spell_warr_culling_cyclone')
    OR (`spell_id` IN (379,204290) AND `ScriptName`='spell_sha_earthen_harmony');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(456120, 'spell_warr_opportunist_buff'),
(445584, 'spell_warr_executioner_show_no_mercy'),
(6673, 'spell_warr_battle_shout_battlefield_commander'),
(50622, 'spell_warr_culling_cyclone'),
(379, 'spell_sha_earthen_harmony'),
(204290, 'spell_sha_earthen_harmony');

-- Bindings the current client data no longer fits (each failed Validate() or bound a hook to a missing effect at boot):
-- Sweeping Strikes 18765 / 35429 (no proc aura), Rend 394062 / 394063 (not in Improved Whirlwind's class mask),
-- Fresh Meat 215568 (no damage effect for Bloodthirst's heal), Avatar 107574 (its impairing-removal effect is gone).
DELETE FROM `spell_script_names` WHERE (`spell_id` IN (18765,35429) AND `ScriptName`='spell_warr_sweeping_strikes')
    OR (`spell_id` IN (394062,394063) AND `ScriptName`='spell_warr_improved_whirlwind_cleave')
    OR (`spell_id`=215568 AND `ScriptName`='spell_warr_bloodthirst')
    OR (`spell_id`=107574 AND `ScriptName`='spell_warr_avatar');
