--
-- Frost mage (local): bind the 12.1 Icicles / Freezing / Shatter scripts
-- (roadmap item 2, stages C and D).
--
-- The core binds a spell script by *name* through this table (`spell_script_names`),
-- not by the `RegisterSpellScript(...)` call alone, so a script that has no row
-- here is registered and never runs. These three are the new ones in
-- `src/server/scripts/Spells/spell_mage.cpp`:
--
--   1246832 Icicles (the talent's passive, a PERIODIC_DUMMY tick) -> the aura
--           script that stacks 205473 and, at five, swaps it for the transform
--           1222865. Stage C's generator; without it nothing ticks.
--   199786  Glacial Spike -> the speller that pays out 228600 and leaves 3 x
--           1221389 Freezing. Its only client-data effect is a DUMMY, so the
--           damage is the server's to deal.
--   1246769 Shatter (the specialization's own passive, `ProcTypeMask` 0x10000 =
--           `PROC_FLAG_DEAL_HARMFUL_SPELL`) -> the aura script that puts the
--           first 1221389 on a Frostbolt hit. Stage D's applier.
--
-- (`228598` Ice Lance and `228354` Flurry already have their rows, which is why
-- stage D's consumption and its mastery half could go into the scripts those
-- rows bind instead of new ones.)
--
-- The existing rows for the same ids are removed first (the table's key is
-- spell id + script name, so a re-run is clean and a replaced script name
-- cannot survive).
--
-- The id is dated a day ahead on purpose: the updater's id is `YYYY_MM_DD_NN`
-- (dev-loop.sh's preflight reads the first 13 characters, so a 3-digit number
-- such as `_110_` parses as `_11_` and the file is refused as archived), the
-- 2026_09_29 world stream is at 97 and 98/99 belong to the entrance slices -
-- so a free, newer id on this stream today is the next day's `_00_`.
--
DELETE FROM `spell_script_names`
  WHERE `spell_id` = 1246832 AND `ScriptName` = 'spell_mage_icicles';
DELETE FROM `spell_script_names`
  WHERE `spell_id` = 199786 AND `ScriptName` = 'spell_mage_glacial_spike';
DELETE FROM `spell_script_names`
  WHERE `spell_id` = 1246769 AND `ScriptName` = 'spell_mage_shatter';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
  (1246832, 'spell_mage_icicles'),
  (199786,  'spell_mage_glacial_spike'),
  (1246769, 'spell_mage_shatter');
