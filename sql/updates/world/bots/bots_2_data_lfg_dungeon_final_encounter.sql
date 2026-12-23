-- The encounter that finishes an LFGDungeons row whose FinalEncounterID names another one. The Venomous Abyss raid
-- finder wings name their first boss (3316 -> JournalEncounter 2888 Nek'zali, 3317-3319 -> 2874 Entombed Sentinels);
-- each wing finishes on its second boss.

DELETE FROM `lfg_dungeon_final_encounter` WHERE `dungeonId` IN (3316, 3317, 3318, 3319);
INSERT INTO `lfg_dungeon_final_encounter` (`dungeonId`, `dungeonEncounterId`, `comment`) VALUES
(3316, 3421, 'The Venomous Abyss raid finder: The Soulcoilers - The Twin Fangs'),
(3317, 3455, 'The Venomous Abyss raid finder: The Essence of Venom - Vashnik'),
(3318, 3420, 'The Venomous Abyss raid finder: The Serpent Warren - Sszorak'),
(3319, 3492, 'The Venomous Abyss raid finder: The Tomb of Ula\'tek - Ula\'tek');
