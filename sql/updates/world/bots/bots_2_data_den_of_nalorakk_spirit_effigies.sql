-- Den of Nalorakk (map 2825), every difficulty: the Starvation Effigies 245567 of a Spirit of Hunger 245855 go when it dies or its fight
-- ends (Warcraft Logs: every effigy still standing at its Spirit's death stops being hit and casting within a second of it). Its SmartAI rows
-- stay, the script adds to them.

UPDATE `creature_template` SET `AIName`='SmartAI', `CreatureImmunitiesId`=-172, `ScriptName`='npc_den_of_nalorakk_spirit_of_hunger' WHERE `entry`=245855;
