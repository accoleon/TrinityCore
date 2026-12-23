-- Arms Warrior and Restoration Shaman talents of the Den of Nalorakk reference players:
-- Opportunist 444774 buff 456120 spent by Overpower, Executioner 445584 critical effects only with Show No Mercy 444771,
-- Battlefield Commander 424742 on Battle Shout 6673, Culling Cyclone 444778 on Bladestorm strikes 50622,
-- Earthen Harmony 382020 on the Earth Shield heals 379 / 204290, Whirling Water 453407 spent by Healing Wave,
-- Sweeping Strikes 260708: its stacks on cast and the extra target's damage and stack use on the abilities it affects,
-- Collateral Damage 334779's buff 334783 spent by the Cleave or Whirlwind it raised.
-- Bindings the current client data no longer fits (each failed Validate() or bound a hook to a missing effect at boot):
-- Sweeping Strikes 18765 / 35429 (no proc aura), Rend 394062 / 394063 (not in Improved Whirlwind's class mask),
-- Fresh Meat 215568 (no damage effect for Bloodthirst's heal), Avatar 107574 (its impairing-removal effect is gone).

DELETE FROM `spell_script_names` WHERE `spell_id` IN (379, 6673, 204290, 260708, 334783, 445584, 453407, 456120);
DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((772, 'spell_warr_sweeping_strikes_hit'), (1464, 'spell_warr_sweeping_strikes_hit'), (7384, 'spell_warr_sweeping_strikes_hit'), (12294, 'spell_warr_sweeping_strikes_hit'), (18765, 'spell_warr_sweeping_strikes'), (34428, 'spell_warr_sweeping_strikes_hit'), (35429, 'spell_warr_sweeping_strikes'), (50622, 'spell_warr_culling_cyclone'), (107574, 'spell_warr_avatar'), (202168, 'spell_warr_sweeping_strikes_hit'), (215568, 'spell_warr_bloodthirst'), (260798, 'spell_warr_sweeping_strikes_hit'), (394062, 'spell_warr_improved_whirlwind_cleave'), (394063, 'spell_warr_improved_whirlwind_cleave'), (1269383, 'spell_warr_sweeping_strikes_hit'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(379, 'spell_sha_earthen_harmony'),
(772, 'spell_warr_sweeping_strikes_hit'),
(1464, 'spell_warr_sweeping_strikes_hit'),
(6673, 'spell_warr_battle_shout_battlefield_commander'),
(7384, 'spell_warr_sweeping_strikes_hit'),
(12294, 'spell_warr_sweeping_strikes_hit'),
(34428, 'spell_warr_sweeping_strikes_hit'),
(50622, 'spell_warr_culling_cyclone'),
(202168, 'spell_warr_sweeping_strikes_hit'),
(204290, 'spell_sha_earthen_harmony'),
(260708, 'spell_warr_sweeping_strikes_cast'),
(260798, 'spell_warr_sweeping_strikes_hit'),
(334783, 'spell_warr_collateral_damage_buff'),
(445584, 'spell_warr_executioner_show_no_mercy'),
(453407, 'spell_sha_whirling_water'),
(456120, 'spell_warr_opportunist_buff'),
(1269383, 'spell_warr_sweeping_strikes_hit');
