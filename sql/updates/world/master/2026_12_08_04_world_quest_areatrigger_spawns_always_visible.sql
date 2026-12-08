-- The quest-objective areatrigger spawns placed at the guide's points carry no phase. A player in a normal (non-cosmetic)
-- phase of the area, such as the phase a quest in progress applies there, does not share the unphased default, so the
-- trigger never finds that player and its AREA_TRIGGER_ENTER objective is never credited. The trigger credits only a
-- player holding the objective, so it is visible to every phase.
UPDATE `areatrigger` SET `PhaseUseFlags`=1 WHERE `IsCustom`=1 AND `PhaseId`=0 AND `PhaseGroup`=0 AND `Comment` LIKE '%(guide row %)';
