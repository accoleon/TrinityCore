-- Nek'zali the Soulcoiler (DungeonEncounter 3470), Possession Barrage (1284103): the echo the client draws for the
-- missile visual 187203 (SpellVisualMissile 29491) is SpellVisualEffectName 57087, the spectral Amani (creature display
-- 143697) at scale 4.3 with alpha 1.0, so it draws opaque. The echoes are pale and translucent: the spirits of the same
-- cast's kit 257711 (SpellVisualKitModelAttach 631186-631193, SpellVisualEffectName 56706, display 142077, scale 4.3) are
-- drawn at alpha 0.33. This row is the client's 57087 with that alpha; every other column is the client's.
DELETE FROM `spell_visual_effect_name` WHERE `ID`=57087;
INSERT INTO `spell_visual_effect_name` (`ID`,`ModelFileDataID`,`BaseMissileSpeed`,`Scale`,`MinAllowedScale`,`MaxAllowedScale`,`Alpha`,`Flags`,`TextureFileDataID`,`EffectRadius`,`Type`,`GenericID`,`RibbonQualityID`,`DissolveEffectID`,`ModelPosition`,`Unknown901`,`Unknown1100`,`VerifiedBuild`) VALUES
(57087,0,0,4.3,2.15,6.45,0.33,0,0,0,2,143697,0,0,-1,0,0,69497);

DELETE FROM `hotfix_data` WHERE `Id`=1763001;
INSERT INTO `hotfix_data` (`Id`,`UniqueId`,`TableHash`,`RecordId`,`Status`,`VerifiedBuild`) VALUES
(1763001,1763001,48336690,57087,1,69497);
