-- The Venomous Abyss: The Coiled Altar (DungeonEncounter 3429) and Ula'tek (3492) run their own scripts. Zul'jan and Hex
-- Lord Malacrass share boss_coiled_altar, which reads the creature entry. Gore Rattle (259555), Ula'tek's tail, is the
-- second creature of encounter 3492 and is placed beside Ula'tek; the scripted adds are hostile.

UPDATE `creature_template` SET `faction`=16, `ScriptName`='npc_venomous_abyss_timed_add' WHERE `entry` IN (260474, 261218, 261915, 263535, 264045, 267679, 268164, 269200);
