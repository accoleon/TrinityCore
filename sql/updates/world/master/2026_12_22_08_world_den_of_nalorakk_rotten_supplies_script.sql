-- Den of Nalorakk: Thornclaw Gatherer 241813 Rotten Supplies 1297699 hits a player other than its top threat. In 12 stored
-- Mythic+ runs (wcl-ref events --ability 1297699) the tanks took 6 of 547 hits (a random player of five would take about 110),
-- so the Rotten Ground 1297700 it leaves lands under the damage dealers and the healer, not under the tank's stack.
-- spell_den_of_nalorakk_rotten_supplies draws the player (docs/evidence/i1903gl/rule_fit.txt). The SmartAI target is the
-- Gatherer's victim, so the throw is not held back while only the tank is on the threat list.
-- First throw: 5.5 / 8.5 / 10.1 s (tenth, median, ninetieth) after a Gatherer's first damage in eight stored runs.
UPDATE `smart_scripts` SET `target_type`=2, `target_param1`=0, `target_param2`=0, `event_param1`=5000, `event_param2`=9500,
    `comment`='Thornclaw Gatherer - In Combat - Cast ''Rotten Supplies'' (spell script: a player other than the top threat; mythic+ logs: first 5.5-10.1 s, repeat 17.0-18.2 s, tanks 6 of 547 hits in 12 runs)'
    WHERE `entryorguid`=241813 AND `source_type`=0 AND `id`=0 AND `action_param1`=1297699;

-- The hit leaves Rotten Ground 1297700 where the player stood, 1.0 s later (the logs' first application of the pool on its own
-- victim: 1.01-1.11 s after the hit): the script casts it, not the SmartAI hit event.
DELETE FROM `smart_scripts` WHERE `entryorguid`=241813 AND `source_type`=0 AND `id`=1 AND `action_param1`=1297700;

DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_den_of_nalorakk_rotten_supplies','spell_den_of_nalorakk_rotten_ground');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1297699,'spell_den_of_nalorakk_rotten_supplies'),
(1297700,'spell_den_of_nalorakk_rotten_ground');

-- A player inside several pools carries one Rotten Ground 1297701, whoever threw them: in eight stored runs two pools never
-- tick on one member together (0 of 110 ticks, 18 times two were applied within 0.8 s). SPELL_GROUP_STACK_RULE_EXCLUSIVE = 1.
DELETE FROM `spell_group` WHERE `id`=1297701;
INSERT INTO `spell_group` (`id`,`spell_id`) VALUES (1297701,1297701);
DELETE FROM `spell_group_stack_rules` WHERE `group_id`=1297701;
INSERT INTO `spell_group_stack_rules` (`group_id`,`stack_rule`) VALUES (1297701,1);
