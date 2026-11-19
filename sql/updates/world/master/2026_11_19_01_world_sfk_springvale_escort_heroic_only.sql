-- Shadowfang Keep: Commander Springvale's Wailing Guardsman 50613 and Tormented Officer 50615 escort is heroic only (JournalEncounterSection 2142/2146 DifficultyMask 2)
UPDATE `creature` SET `spawnDifficulties`='2' WHERE `guid` IN (371127,371129) AND `id` IN (50613,50615) AND `map`=33;
