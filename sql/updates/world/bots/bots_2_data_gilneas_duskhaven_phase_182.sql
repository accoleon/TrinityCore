-- Duskhaven: phase 182 (Phase - Quest Zone-Specific 07, spell 68482) holds Prince Liam Greymane 36140
-- (14336 ender, 14347/14348/14366 giver) and the invasion the next quests fight (Forsaken Invader
-- 34511, Forsaken Footsoldier 36236, Captain Anson 36397 / Morris 36399, Dark Ranger Thyala 36312),
-- but no spell_area row gave it, so a player never saw them.
-- Granted once 14321 "Invasion" is rewarded (RoleplayCore npc_gwen_armstead_34571::OnQuestReward
-- AddAura 68482). It ends with 14386, the quest phase 183 (68483) starts at (derived: the phase's
-- objectives all belong to 14347..14386; same end as phase 181's row).
-- Forsaken Invader 34511 (14347 "Hold the Line", 10 kills) respawns in 60 s, not 7200 s
-- (LoA-Pandaria v1.0.4 creature rows 34511: spawntimesecs 60).

UPDATE `creature` SET `spawntimesecs`=60 WHERE `guid` IN (255619, 255621, 255631, 255636, 255657, 255658, 255659, 255661, 255662, 255663, 255666, 255668, 255669, 255750, 255751, 255753, 255754, 255757, 255759, 255760, 255761, 255763);

DELETE FROM `spell_area` WHERE `spell`=68482;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_end`, `aura_spell`, `racemask`, `gender`) VALUES
(68482, 4714, 14321, 14386, 0, 0, 2),
(68482, 4755, 14321, 14386, 0, 0, 2);
