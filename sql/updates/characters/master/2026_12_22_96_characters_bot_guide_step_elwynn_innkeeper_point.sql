-- The imported RestedXP Elwynn Forest starting guides carry a point on another
-- continent for the steps around the Goldshire innkeeper: the addon gives the
-- innkeeper step a wrong point, and the point-less steps before it take that point
-- as their fallback. These rows take the innkeeper's point in Goldshire. Other
-- guides have legitimate steps at the replaced point, so the guide name is matched.
UPDATE `bot_guide_step`
   SET `map_id` = 0, `area_id` = 12, `loc_uimap` = 37, `x` = 43.77, `y` = 65.80,
       `world_x` = -9462.6, `world_y` = 16.233
 WHERE `source` = 'rxp' AND `guide` LIKE 'RestedXP %ac) Elwynn Forest 1%'
   AND `map_id` = 1 AND `loc_uimap` = 57;
