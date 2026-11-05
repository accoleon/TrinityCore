-- 36140 Prince Liam Greymane (Duskhaven, 14336 ender, 14347 starter/ender): the Forsaken Invaders around his
-- post killed him and his 2 h respawn left both quests without an ender.
-- CREATURE_STATIC_FLAG_UNKILLABLE (0x8) and the AI that keeps creature damage off him.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 8 WHERE `Entry` = 36140;
UPDATE `creature_template` SET `ScriptName` = 'npc_prince_liam_greymane_duskhaven' WHERE `entry` = 36140;
