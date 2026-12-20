-- Den of Nalorakk (map 2825): Keen-Eyed Striker 241816/245752 Razor Dive 1238440 picks a random player other than its top
-- threat (SMART_TARGET_HOSTILE_RANDOM_NOT_TOP, playerOnly): the reference Rq8vjW6TXLaMwYPA#1 logs 21 casts, every one on a
-- player and none on the tank, while the threat list also holds Invoke Niuzao's ox 73967 and the shaman's totems.
UPDATE `smart_scripts` SET `target_param2`=1 WHERE `entryorguid` IN (241816,245752) AND `source_type`=0 AND `id`=0 AND `action_type`=11 AND `action_param1`=1238440 AND `target_type`=6;
