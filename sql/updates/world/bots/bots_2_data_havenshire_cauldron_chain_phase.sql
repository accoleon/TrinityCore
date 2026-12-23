-- Empty Cauldron (190937) and Iron Chain (190938), the chests of quest 12716 The Plaguebringer's Request, share the
-- Plague Cauldron's (190936) phase group 378 (phases 171, 172, 175, 176): a player phased into 171 by spell 52597
-- cannot see an unphased spawn.

UPDATE `gameobject` SET `PhaseGroup`=378 WHERE `guid` IN (66377, 66378);
