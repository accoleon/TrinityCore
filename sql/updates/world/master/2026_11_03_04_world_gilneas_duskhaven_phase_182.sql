-- Duskhaven: phase 182 (Phase - Quest Zone-Specific 07, spell 68482) holds Prince Liam Greymane 36140
-- (14336 ender, 14347/14348/14366 giver) and the invasion the next quests fight (Forsaken Invader
-- 34511, Forsaken Footsoldier 36236, Captain Anson 36397 / Morris 36399, Dark Ranger Thyala 36312),
-- but no spell_area row gave it, so a player never saw them.
-- Granted once 14321 "Invasion" is rewarded (RoleplayCore npc_gwen_armstead_34571::OnQuestReward
-- AddAura 68482). It ends with 14386, the quest phase 183 (68483) starts at (derived: the phase's
-- objectives all belong to 14347..14386; same end as phase 181's row).
DELETE FROM `spell_area` WHERE `spell`=68482 AND `area` IN (4714,4755);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`gender`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(68482,4714,14321,14386,0,0,2,3,64,11),
(68482,4755,14321,14386,0,0,2,3,64,11);

-- Forsaken Invader 34511 (14347 "Hold the Line", 10 kills) respawns in 60 s, not 7200 s
-- (LoA-Pandaria v1.0.4 creature rows 34511: spawntimesecs 60).
UPDATE `creature` SET `spawntimesecs`=60 WHERE `id`=34511 AND `map`=654;
