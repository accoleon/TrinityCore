-- Item 1025: 13085 Vaelen Has Returned follows 12951 Let the Baron Know (retail: 12951 is turned in at Baron Sliver right
-- before 13085 is accepted from him). 13084 stays out of the chain (2026_11_12_05_world_guide_ender_spawns_breadcrumbs.sql, section 5).
INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`) VALUES (13085,12951)
ON DUPLICATE KEY UPDATE `PrevQuestID` = VALUES(`PrevQuestID`);
