-- Before the fix: run 9 raid (stacks/evidence-archive-2026-12-08/docs/evidence/i1385/run9/bots-events.sqlite).
.headers on
.mode column
SELECT '== hunter rows for spell 0 (melee) and 75 (Auto Shot) per encounter' AS q;
SELECT p.encounter, p.name, p.spec, s.spell, s.hits, s.amount FROM encounter_spell s JOIN encounter_player p USING(encounter,guid)
WHERE p.class=3 AND s.source_entry=0 AND s.spell IN (0,75) ORDER BY 1,2;
SELECT '== Auto Shot 75 damage events from any bot in run 9' AS q;
SELECT count(*) AS n FROM event WHERE feature='damage' AND json_extract(payload,'$.spell')=75;
