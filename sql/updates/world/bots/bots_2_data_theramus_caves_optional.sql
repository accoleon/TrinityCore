-- Quest 65899 "Find Theramus": the per-cave hidden objectives are optional (retail completes on "Theramus found" alone).

UPDATE `quest_objectives` SET `Flags`=28 WHERE `ID` IN (423527, 423528, 427060);
