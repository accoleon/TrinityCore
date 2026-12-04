-- Flowers of our Labor (66827), The Waking Shores: the gathered and offered creatures credit.
--
-- The ported smart_scripts give each gathered creature (Fragrant Dragonflower 191254, Ripened Dragonfruit 191296,
-- Lush Seed Pod 191297) and the Fruit Basket 191281 / Flower Basket 191292 their own kill credit on gossip hello,
-- but the templates carry npcflag 0, so the client's gossip hello is refused and no row ever fires.
-- The LoreWalker TDB templates of the same five entries carry the gossip flag (npcflag 3); this sets its gossip bit.
--
-- Seed Basket 191293 (objective "Lush Seed Pods Offered") has no npcflag and no script in either source: it gets the
-- same gossip flag and gossip-hello kill credit as its two sibling baskets.
--
-- Throw Rake 375570 (Trusty Dragonkin Rake 193826) is a DUMMY on the target with no script: the fruit it hits on the
-- tree falls and is gathered, crediting the thrower and despawning like the gossip path.

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1 WHERE `entry` IN (191254, 191281, 191292, 191293, 191296, 191297);
UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` IN (191293, 191296);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND ((`entryorguid` = 191293 AND `id` = 100) OR (`entryorguid` = 191296 AND `id` IN (102, 103)));
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(191293,0,100,0,'',64,0,100,0,0,0,0,0,0,'',33,191293,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Seed Basket - On gossip hello - Give kill credit Seed Basket (191293) to invoker'),
(191296,0,102,0,'',8,0,100,0,375570,0,0,0,0,'',33,191296,0,0,0,0,0,0,NULL,7,0,0,0,0,NULL,0,0,0,0,'Ripened Dragonfruit - On spellhit Throw Rake (375570) - Give kill credit Ripened Dragonfruit (191296) to invoker'),
(191296,0,103,0,'',8,0,100,0,375570,0,0,0,0,'',41,500,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Ripened Dragonfruit - On spellhit Throw Rake (375570) - Despawn in 0.5 s');
