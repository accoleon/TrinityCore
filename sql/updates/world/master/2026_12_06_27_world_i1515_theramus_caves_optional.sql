-- Quest 65899 "Find Theramus": the per-cave hidden objectives are optional (retail completes on "Theramus found" alone).
UPDATE `quest_objectives` SET `Flags` = `Flags` | 4 WHERE `ID` IN (427060, 423527, 423528);
