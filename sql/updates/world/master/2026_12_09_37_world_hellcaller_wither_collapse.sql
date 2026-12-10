-- Hellcaller (warlock hero tree): Blackened Soul's Wither stack on Unstable Affliction 1259790, a refreshed Wither 445468 keeping its
-- stacks, Seeds of Their Demise's collapse check on the Wither tick 445474, the collapse 445731 and its Blackened Soul damage 445736
-- (Mark of Xavius per stack), Malevolence 442726's stacks and damage 446285, Devil Fruit 1266805.
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_warl_blackened_soul_unstable_affliction','spell_warl_wither_refresh',
    'spell_warl_wither_seeds_of_their_demise','spell_warl_blackened_soul_collapse','spell_warl_blackened_soul_damage','spell_warl_malevolence',
    'spell_warl_devil_fruit');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1259790,'spell_warl_blackened_soul_unstable_affliction'),
(445468,'spell_warl_wither_refresh'),
(445474,'spell_warl_wither_seeds_of_their_demise'),
(445731,'spell_warl_blackened_soul_collapse'),
(445736,'spell_warl_blackened_soul_damage'),
(442726,'spell_warl_malevolence'),
(1266805,'spell_warl_devil_fruit');
