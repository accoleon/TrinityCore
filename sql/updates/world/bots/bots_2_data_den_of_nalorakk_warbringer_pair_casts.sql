-- Den of Nalorakk: the two Grizzled Warbringers 245146 of the pack before Loa Speaker Nanea (spawns 11000482 and 11000486) do not cast together.
-- Primal Echo 1246957 hits every player at once. In stored Mythic Keystone logs the second one's comes about 6 s after the first one's, or 11 s, and
-- both repeat every 23.1 s; Poison Spear Volley 1246986 follows a Warbringer's own Primal Echo by about 3 s. The rows of the entry stay for the single one.

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `id`=2 AND `link`=0 AND `entryorguid` IN (-11000486, -11000482);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param3`, `target_type`, `comment`) VALUES
(-11000486, 0, 2, 0, 2000, 2000, 2000, 2000, 86, 1311572, 29, 2, 'Grizzled Warbringer - In Combat - Rider Casts \'Melee\' on Victim'),
(-11000482, 0, 2, 0, 2000, 2000, 2000, 2000, 86, 1311572, 29, 2, 'Grizzled Warbringer - In Combat - Rider Casts \'Melee\' on Victim');
